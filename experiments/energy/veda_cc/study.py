#!/usr/bin/env python3
"""Build, profile, select and independently repeat a strict FP64 Shorthand plan."""

import argparse
import json
import math
import os
import platform
from pathlib import Path
import random
import shutil
import subprocess
import sys
import time
from fractions import Fraction
from hashlib import sha256

from build import build, digest, PEERS
from fixtures import fixtures, external_fixture, HERE

sys.path.insert(0, str(HERE.parent / "veda"))
from analyze import interval
from collect import GEOMETRIES, summary
from attribution import hotspots

MODELS = HERE.parent / "veda/models.json"


def observe(exe, data, oracle, prefix=()):
    start = time.monotonic_ns()
    result = subprocess.run(
        [*prefix, exe],
        input=data,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=300,
    )
    elapsed = time.monotonic_ns() - start
    if result.returncode or result.stdout != oracle:
        raise ValueError(
            f"{exe.name} failed parity or execution: {result.stderr[-300:]!r}"
        )
    return elapsed


def profiles(root, stage, arms, data, expected, rng):
    schedule = [(g, r, arm) for g in GEOMETRIES for r in range(2) for arm in arms]
    rng.shuffle(schedule)
    rows = []
    for g, repeat, arm in schedule:
        folder = root / stage / g / str(repeat)
        folder.mkdir(parents=True, exist_ok=True)
        cg = folder / (arm + ".cg")
        exe = root / arms[arm]
        observe(
            exe,
            data,
            expected,
            [
                "valgrind",
                "--tool=cachegrind",
                "--cache-sim=yes",
                "--branch-sim=yes",
                *GEOMETRIES[g],
                f"--cachegrind-out-file={cg}",
            ],
        )
        events = summary(cg.read_text().splitlines(), GEOMETRIES[g])
        rows.append(
            dict(
                arm=arm,
                geometry=g,
                repeat=repeat,
                events=events,
                profile_sha256=digest(cg),
                binary_sha256=digest(exe),
                stdout_sha256=sha256(expected).hexdigest(),
                hotspots=hotspots(cg, events),
            )
        )
    return rows


def envelopes(rows, arm, g):
    selected = [r for r in rows if r["arm"] == arm and r["geometry"] == g]
    if len(selected) != 2 or {r["repeat"] for r in selected} != {0, 1}:
        raise ValueError("missing paired captures")
    if len({(r["binary_sha256"], r["stdout_sha256"]) for r in selected}) != 1:
        raise ValueError("input identity changed")
    return [r["events"] for r in selected]


def control_ok(rows, reference, models):
    identities = {
        (r["binary_sha256"], r["stdout_sha256"])
        for r in rows
        if r["arm"] in (reference, "repeat")
    }
    if len(identities) != 1:
        return False
    for g in GEOMETRIES:
        a, b = (envelopes(rows, arm, g) for arm in (reference, "repeat"))
        if any(
            max(min(x[f] for x in v) for v in (a, b))
            > min(max(x[f] for x in v) for v in (a, b))
            for f in models["features"]
        ):
            return False
    return True


def compare(solver, rows, arm, peers, models):
    cells = []
    for peer in peers:
        for g in GEOMETRIES:
            a, b = (envelopes(rows, name, g) for name in (arm, peer))
            for family in models["families"]:
                bound = interval(solver, models["features"], family, a, b)["max"]
                cells.append(dict(peer=peer, geometry=g, family=family["id"], **bound))
    return cells


def ratio(c):
    return math.inf if c["ratio"] == "unbounded" else Fraction(c["ratio"])


def select(scores, feasible):
    """Exact constraint generation on the finite profiled plan catalog.

    Each active cell supplies a lower bound on a plan's worst ratio. Stop
    when the restricted optimum also attains its full adversarial bound.
    """
    if not feasible:
        return None, []

    def key(cell):
        return (cell["peer"], cell["geometry"], cell["family"])

    table = {a: {key(c): c for c in scores[a]} for a in feasible}
    cells = list(table[feasible[0]])
    if not cells or any(
        set(t) != set(cells) or len(t) != len(scores[a]) for a, t in table.items()
    ):
        raise ValueError("candidate lacks a complete comparison matrix")
    active = [cells[0]]
    history = []
    while True:

        def restricted(a):
            return max(ratio(table[a][c]) for c in active)

        best = min(feasible, key=restricted)
        bound = restricted(best)
        worst = max(table[best].values(), key=ratio)
        history.append(
            dict(
                candidate=best,
                restricted_ratio="unbounded" if bound == math.inf else str(bound),
                witness=worst,
                active_cells=len(active),
            )
        )
        if ratio(worst) == bound:
            return best, history
        active.append(key(worst))


def verdicts(cells, qualified):
    return {
        p: dict(
            worst_ratio=max((c for c in cells if c["peer"] == p), key=ratio)["ratio"],
            bounded_advantage=qualified
            and all(ratio(c) < 1 for c in cells if c["peer"] == p),
        )
        for p in sorted({c["peer"] for c in cells})
    }


def timing(root, arms, data, oracle, trials, rng):
    results = {a: [] for a in arms}
    rss = {}
    for a in arms:
        observe(root / a, data, oracle)
        memfile = root / (a + ".rss")
        observe(
            root / a,
            data,
            oracle,
            [shutil.which("time") or "/usr/bin/time", "-f", "%M", "-o", memfile],
        )
        rss[a] = int(memfile.read_text())
        if rss[a] <= 0:
            raise ValueError("missing process peak RSS")
    for _ in range(trials):
        order = list(arms)
        rng.shuffle(order)
        for a in order:
            results[a].append(observe(root / a, data, oracle))
    return {
        a: dict(
            elapsed_ns=vals,
            p99_ns=sorted(vals)[math.ceil(0.99 * len(vals)) - 1],
            peak_rss_kib=rss[a],
        )
        for a, vals in results.items()
    }


def eligible(metrics, name, max_ns, max_kib):
    return (
        metrics[name]["p99_ns"] <= max_ns and metrics[name]["peak_rss_kib"] <= max_kib
    )


def execute(root, compiler, solver, name, passes, trials, max_ns, max_kib, bundle=None):
    if trials < 100 or max_ns <= 0 or max_kib <= 0:
        raise ValueError(
            "requires positive budgets and at least 100 native samples per plan"
        )
    os.environ["OPENBLAS_NUM_THREADS"] = "1"
    os.environ["OMP_NUM_THREADS"] = "1"
    rng = random.Random(611)
    root.mkdir(parents=True, exist_ok=False)
    work = root / "work"
    g = (
        external_fixture(work, bundle, passes)
        if bundle
        else fixtures(work, name, passes)
    )
    models = json.loads(MODELS.read_bytes())
    inputs = (work / "input.txt").read_bytes()
    expected = (work / "oracle.stdout").read_bytes()
    candidates, controls, versions = build(
        work, g, passes, compiler, name == "optdigits"
    )
    legacy = [
        n
        for n in controls
        if n in ("frozen-c11", "frozen-cpp17", "standard-c11", "standard-cpp17")
    ]
    peers = [*PEERS, *legacy]
    arms = candidates + controls
    measures = timing(work, arms, inputs, expected, trials, rng)
    mapping = {arm: arm for arm in arms}
    mapping["repeat"] = candidates[0]
    search = profiles(work, "search", mapping, inputs, expected, rng)
    scores = {arm: compare(solver, search, arm, peers, models) for arm in candidates}
    viable = [arm for arm in candidates if eligible(measures, arm, max_ns, max_kib)]
    chosen, feedback = select(scores, viable)
    validation = []
    bounds = []
    verified = False
    outcome = "no_feasible_plan"
    confirmed = {}
    if chosen:
        # Freeze the choice before fresh captures. Keep unfavourable native arms.
        verify_arms = [chosen, *peers]
        confirmed = timing(work, verify_arms, inputs, expected, trials, rng)
        validation = profiles(
            work,
            "confirm",
            {**{a: a for a in verify_arms}, "repeat": chosen},
            inputs,
            expected,
            rng,
        )
        bounds = compare(solver, validation, chosen, peers, models)
        verified = (
            control_ok(search, candidates[0], models)
            and control_ok(validation, chosen, models)
            and eligible(confirmed, chosen, max_ns, max_kib)
        )
        outcome = (
            "control_or_budget_failed"
            if not verified
            else (
                "bounded_model_advantage"
                if all(ratio(c) < 1 for c in bounds)
                else "no_dominance"
            )
        )
    accepted = outcome == "bounded_model_advantage"
    if accepted:
        shutil.copy2(work / chosen, root / "selected")
    cpu = next(
        (
            line.partition(":")[2].strip()
            for line in Path("/proc/cpuinfo").read_text().splitlines()
            if line.startswith("model name")
        ),
        "unknown",
    )
    host = dict(
        platform=platform.platform(),
        cpu=cpu,
        affinity=sorted(os.sched_getaffinity(0)),
        openblas_threads=1,
    )
    result = dict(
        host=host,
        schema="shorthand.veda.native_campaign.v1",
        workload=name,
        passes=passes,
        rows=g["rows"],
        task_count=passes * g["rows"],
        contract="exact ordered predictions and cumulative checksum",
        budget=dict(max_p99_ns=max_ns, max_rss_kib=max_kib),
        features=models["features"],
        models_sha256=digest(MODELS),
        compiler_sha256=digest(Path(compiler)),
        versions=versions,
        graph_sha256=digest(work / "graph.json"),
        input_sha256=sha256(inputs).hexdigest(),
        oracle_sha256=sha256(expected).hexdigest(),
        training_input_sha256=digest(work / "pgo-training.txt"),
        artifacts={
            p.name: digest(p)
            for p in sorted(work.iterdir())
            if p.is_file()
            and (
                p.name in arms
                or p.suffix in (".short", ".ir", ".ll", ".cpp", ".c", ".cc")
            )
        },
        native=measures,
        confirmation_native=confirmed,
        search=search,
        confirmation=validation,
        search_bounds=scores,
        search_feedback=feedback,
        confirmation_bounds=bounds,
        peer_verdicts=verdicts(bounds, verified),
        chosen=chosen,
        outcome=outcome,
        controls_and_budgets_pass=verified,
        selected_executable=chosen if accepted else None,
        physical_energy_claim=False,
        joules_per_inference=None,
    )
    (root / "results.json").write_text(
        json.dumps(result, sort_keys=True, separators=(",", ":")) + "\n"
    )
    return result


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("directory", type=Path)
    p.add_argument("--compiler", required=True, type=Path)
    p.add_argument("--solver", required=True, type=Path)
    group = p.add_mutually_exclusive_group(required=True)
    group.add_argument("--workload", choices=("optdigits", "mlp"))
    group.add_argument(
        "--bundle", type=Path, help="custom graph.json, input.txt and oracle.stdout"
    )
    p.add_argument("--passes", type=int, required=True)
    p.add_argument("--native-trials", type=int, default=100)
    p.add_argument("--max-p99-ms", type=int, required=True)
    p.add_argument("--max-rss-kib", type=int, required=True)
    a = p.parse_args()
    print(
        execute(
            a.directory.resolve(),
            a.compiler.resolve(),
            a.solver.resolve(),
            a.workload or "external",
            a.passes,
            a.native_trials,
            a.max_p99_ms * 1000000,
            a.max_rss_kib,
            a.bundle,
        )["outcome"]
    )
