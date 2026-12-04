"""Archive a run and replay all comparison cells from original profiler totals."""

import argparse
import json
import io
import lzma
from pathlib import Path
from hashlib import sha256
import re
import subprocess
import tempfile
from zipfile import ZipFile

from study import (
    GEOMETRIES,
    MODELS,
    PEERS,
    compare,
    control_ok,
    eligible,
    fixtures,
    ratio,
    select,
    summary,
    verdicts,
)
from build import digest


def code_shape(exe):
    text = subprocess.check_output(
        ["objdump", "-d", "--disassemble=main", exe], text=True
    )
    return {op: len(re.findall(r"\b" + op + r"\b", text)) for op in ("mulpd", "addpd")}


def pack(root, archive):
    result = json.loads((root / "results.json").read_bytes())
    work = root / "work"
    buffer = io.BytesIO()
    with ZipFile(buffer, "w") as z:
        z.write(root / "results.json", "results.json")
        z.writestr(
            "code-shape.json",
            json.dumps(
                {a: code_shape(work / a) for a in result["native"]}, sort_keys=True
            ),
        )
        for name in (
            "graph.json",
            "input.txt",
            "oracle.stdout",
            "pgo-training.txt",
            "build.log",
        ):
            z.write(work / name, name)
        for p in sorted(work.glob("*")):
            if p.name in result["artifacts"] and p.suffix in (
                ".short",
                ".cpp",
                ".cc",
                ".c",
            ):
                z.write(p, "sources/" + p.name)
        for stage in ("search", "confirm"):
            for p in sorted((work / stage).rglob("*.cg")):
                z.write(p, str(p.relative_to(work)))

    with archive.open("xb") as out:
        out.write(lzma.compress(buffer.getvalue()))


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def replay(archive, solver):
    with ZipFile(io.BytesIO(lzma.decompress(archive.read_bytes()))) as z:
        require(len(set(z.namelist())) == len(z.namelist()), "duplicate archive member")
        result = json.loads(z.read("results.json"))
        require(
            result["schema"] == "shorthand.veda.native_campaign.v1",
            "wrong report schema",
        )
        for f, key in [
            ("input.txt", "input_sha256"),
            ("graph.json", "graph_sha256"),
            ("oracle.stdout", "oracle_sha256"),
            ("pgo-training.txt", "training_input_sha256"),
        ]:
            require(sha256(z.read(f)).hexdigest() == result[key], f"hash mismatch: {f}")
        if result["workload"] in ("optdigits", "mlp"):
            with tempfile.TemporaryDirectory() as tmp:
                regenerated = Path(tmp) / "w"
                fixtures(regenerated, result["workload"], result["passes"])
                for f in ("input.txt", "graph.json", "oracle.stdout"):
                    require(
                        z.read(f) == (regenerated / f).read_bytes(),
                        "workload reproduction failed",
                    )
        elif result["workload"] == "external":
            from fixtures import external_fixture

            with tempfile.TemporaryDirectory() as tmp:
                bundle = Path(tmp)
                for f in ("graph.json", "input.txt", "oracle.stdout"):
                    (bundle / f).write_bytes(z.read(f))
                external_fixture(bundle / "verified", bundle, result["passes"])
        else:
            raise ValueError("unknown workload")
        graph = json.loads(z.read("graph.json"))
        require(
            result["rows"] == graph["rows"]
            and result["task_count"] == graph["rows"] * result["passes"],
            "incorrect functional unit",
        )
        expected_sources = {
            "sources/" + p
            for p in result["artifacts"]
            if Path(p).suffix in (".short", ".cpp", ".cc", ".c")
        }
        require(
            expected_sources == {p for p in z.namelist() if p.startswith("sources/")},
            "missing source",
        )
        for p in z.namelist():
            if p.startswith("sources/"):
                require(
                    sha256(z.read(p)).hexdigest() == result["artifacts"][p[8:]],
                    "changed source",
                )
        require(result["models_sha256"] == digest(MODELS), "different cost model")
        models = json.loads(MODELS.read_bytes())
        candidates = [
            "sh-materialized",
            "sh-fused",
            "sh-tiled",
            "sh-tiled-direct",
            "sh-tiled-direct-lean",
        ]
        peers = list(PEERS)
        extra = []
        if result["workload"] == "optdigits":
            peers += ["standard-c11", "standard-cpp17", "frozen-c11", "frozen-cpp17"]
            extra = ["sh-original", "frozen-shorthand"]
        native = result["native"]
        require(
            set(native) == set(candidates + peers + extra), "incomplete native matrix"
        )
        budget = result["budget"]
        require(
            budget["max_p99_ns"] > 0
            and budget["max_rss_kib"] > 0
            and result["features"] == models["features"],
            "invalid budget or features",
        )

        def eligible_native(entries):
            for m in entries.values():
                ns = m["elapsed_ns"]
                require(
                    len(ns) >= 100
                    and all(type(n) is int and n > 0 for n in ns)
                    and m["p99_ns"] == sorted(ns)[(99 * len(ns) + 99) // 100 - 1]
                    and m["peak_rss_kib"] > 0,
                    "invalid native observations",
                )

        eligible_native(native)

        def traces(stage, arms, reference):
            rows = result["search" if stage == "search" else "confirmation"]
            keys = {
                (a, g, r) for a in arms + ["repeat"] for g in GEOMETRIES for r in (0, 1)
            }
            for obs in rows:
                arm, g, r = obs["arm"], obs["geometry"], obs["repeat"]
                require((arm, g, r) in keys, "unexpected or duplicate trace")
                keys.remove((arm, g, r))
                raw = z.read(f"{stage}/{g}/{r}/{arm}.cg")
                exe = reference if arm == "repeat" else arm
                lines = raw.decode().splitlines()
                commands = [line[5:] for line in lines if line.startswith("cmd: ")]
                require(
                    len(commands) == 1 and Path(commands[0]).name == exe,
                    "profile executable mismatch",
                )
                require(
                    sha256(raw).hexdigest() == obs["profile_sha256"]
                    and summary(lines, GEOMETRIES[g]) == obs["events"]
                    and obs["binary_sha256"] == result["artifacts"][exe]
                    and obs["stdout_sha256"] == result["oracle_sha256"],
                    "trace receipt mismatch",
                )
            require(not keys, "missing captures")
            return rows

        search = traces("search", list(native), candidates[0])
        scores = {a: compare(solver, search, a, peers, models) for a in candidates}
        feasible = [
            a
            for a in candidates
            if eligible(native, a, budget["max_p99_ns"], budget["max_rss_kib"])
        ]
        chosen, history = select(scores, feasible)
        require(
            scores == result["search_bounds"]
            and chosen == result["chosen"]
            and history == result["search_feedback"],
            "search mismatch",
        )
        bounds = []
        qualified = False
        outcome = "no_feasible_plan"
        if chosen:
            final = traces("confirm", [chosen, *peers], chosen)
            bounds = compare(solver, final, chosen, peers, models)
            nm = result["confirmation_native"]
            require(set(nm) == set([chosen, *peers]), "missing confirmation timings")
            eligible_native(nm)
            qualified = (
                control_ok(search, candidates[0], models)
                and control_ok(final, chosen, models)
                and eligible(nm, chosen, budget["max_p99_ns"], budget["max_rss_kib"])
            )
            outcome = (
                "control_or_budget_failed"
                if not qualified
                else (
                    "bounded_model_advantage"
                    if all(ratio(c) < 1 for c in bounds)
                    else "no_dominance"
                )
            )
        if not chosen:
            require(
                not result["confirmation"] and not result["confirmation_native"],
                "unexpected confirmation",
            )
        accepted = outcome == "bounded_model_advantage"
        require(
            bounds == result["confirmation_bounds"]
            and qualified == result["controls_and_budgets_pass"]
            and outcome == result["outcome"]
            and result["selected_executable"] == (chosen if accepted else None)
            and verdicts(bounds, qualified) == result["peer_verdicts"]
            and result["physical_energy_claim"] is False
            and result["joules_per_inference"] is None,
            "confirmation or claim mismatch",
        )
        return result


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="action", required=True)
    save = sub.add_parser("pack")
    save.add_argument("run", type=Path)
    save.add_argument("archive", type=Path)
    load = sub.add_parser("replay")
    load.add_argument("archive", type=Path)
    load.add_argument("--solver", type=Path, required=True)
    a = p.parse_args()
    if a.action == "pack":
        pack(a.run, a.archive)
    else:
        print(replay(a.archive, a.solver.resolve())["outcome"])
