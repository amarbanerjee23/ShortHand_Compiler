"""Build once, freeze, execute and replay the native FP64 confirmation matrix.

Replay reads raw records and recomputes certificates. It never runs submitted
executables. All quantities here are software observations or conditional E3.
"""
import argparse
import json
import os
from pathlib import Path
import random
import re
import statistics
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from physics_bench import study, trained
from physics_bench.models import PHYSICAL_BOX_FAMILIES, exact_dominance_interval
from pace.polytope import DEFAULT_THERMODYNAMIC_HULL, exact_polytope_dominance
from veda.collect import GEOMETRIES, summary
from source_workload import prepare
from wall_meter.workload import oracle

# Share the original VEDA-CC builders, including their profile generation and use.
sys.path.insert(0, str(HERE.parent / "veda_cc"))
from build import build_blas, digest, profile_build, run
from native import expert
from plans import source

LOADS = (1, 5, 20, 50)
WORKLOADS = ("optdigits", "mlp")
ORIGINAL = ("gcc-cpp17", "clang-cpp17", "gcc-cpp17-pgo", "clang-cpp17-pgo")
PRIMARY = ORIGINAL + ("gcc-cpp17-tiled-pgo", "clang-cpp17-tiled-pgo")
EXTRA = ("gcc-c11-pgo", "clang-c11-pgo", "openblas-c11")
STRICT = ["-O3", "-march=x86-64", "-mtune=generic", "-fno-fast-math", "-ffp-contract=off"]
THREADS = dict(OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1", MKL_NUM_THREADS="1",
               OPENBLAS_CORETYPE="Core2")
REPEATS = 6
SEED = 261217
SCHEMA = "shorthand.native.confirmation.v2"


def check(ok, message):
    if not ok:
        raise ValueError(message)


def write(path, obj):
    path.write_text(json.dumps(obj, sort_keys=True, allow_nan=False, indent=2) + "\n")


def read(path):
    def unique(pairs):
        check(len(dict(pairs)) == len(pairs), "duplicate JSON key")
        return dict(pairs)
    return json.loads(path.read_bytes(), object_pairs_hook=unique)


def spec():
    return dict(scenarios=[key for _,_,key in cell_ids()], geometries=GEOMETRIES,
                trained_floor=trained.QUALITY_FLOOR, original=list(ORIGINAL),
                primary=list(PRIMARY), additional=list(EXTRA), flags=STRICT, threads=THREADS,
                repeats=REPEATS, seed=SEED, candidate="compile-native O3", precision="FP64",
                boundary="fresh process with input, output and verification",
                timing="all observed native durations, componentwise extrema",
                profiles="Cachegrind, separate from native duration", evidence_class="E3",
                families=list(PHYSICAL_BOX_FAMILIES), hull=list(DEFAULT_THERMODYNAMIC_HULL),
                model_sha256=digest(HERE / "models.py"),
                polytope_sha256=digest(HERE.parent / "pace/polytope.py"))


def controls(workload):
    if workload == "trained":
        return []
    names = ["c11_clang", "c11_transposed_fma_clang"]
    if workload == "optdigits":
        names.extend(["c11_gcc", "cpp17_clang", "cpp17_gcc", "cpp17_transposed_fma_clang"])
    return names


def cell_ids():
    for workload in WORKLOADS:
        for passes in LOADS:
            yield workload, passes, f"{workload}-{passes}"
    yield "trained", 1, "trained-1"


def fixture(root, workload, passes):
    """Convert the exact benchmark model to the feature-major VEDA-CC layout."""
    if workload == "trained":
        check(passes == 1, "unregistered load")
        root.mkdir()
        graph, data, out, quality = trained.fixture()
        write(root / "model.json", graph)
        write(root / "graph.json", graph)
        write(root / "quality.json", quality)
        (root / "input.txt").write_bytes(data)
        (root / "oracle.stdout").write_bytes(out)
        return graph, graph, data, out
    if workload == "optdigits":
        prepare(root, passes)
        m = read(root / "model.json")
        data, out = (root / "input.txt").read_bytes(), oracle(root)[1]
        layers = [dict(weights=m["weights"], bias=m["bias"], relu=False)]
        rows, divisor = 1797, 16
    else:
        root.mkdir()
        m = study.build_mlp_workload()
        data, out = study.oracle_mlp(m, passes)
        layers = []
        for layer, (n, k) in enumerate(((32, 64), (16, 32), (10, 16)), 1):
            raw = m[f"w{layer}"]
            weights = [raw[c * k + i] for i in range(k) for c in range(n)]
            layers.append(dict(weights=weights, bias=m[f"b{layer}"], relu=layer < 3))
        rows, divisor = m["rows"], 1
        write(root / "model.json", m)
        (root / "input.txt").write_bytes(data)
    (root / "oracle.stdout").write_bytes(out)
    graph = dict(schema="shorthand.veda.dense.v1", layers=layers,
                 inputs=64, rows=rows, divisor=divisor)
    write(root / "graph.json", graph)
    return m, graph, data, out


def training_input(g, passes, seed):
    rng = random.Random(seed)
    def token():
        if g["divisor"] == 16:
            return str(rng.randrange(17))
        return f"{rng.uniform(-0.5, 0.5):.4f}"
    lines = [" ".join(token() for _ in range(g["inputs"])) for _ in range(g["rows"])]
    return (str(passes) + "\n" + "\n".join(lines) + "\n").encode()


def launch(exe, data, expected):
    start = time.perf_counter_ns()
    actual = subprocess.check_output([exe], input=data, timeout=90)
    check(actual == expected, f"{exe.name} output or checksum mismatch")
    return time.perf_counter_ns() - start


def tuned_pair(root, g, passes, vendor, training, tuning):
    cc = {"gcc": "g++", "clang": "clang++"}[vendor]
    name = vendor + "-cpp17"
    args = [cc, "-std=c++17", *STRICT]
    parsers = {}
    for parser in ("integer", "from_chars"):
        path = root / (name + "-" + parser)
        src = path.with_suffix(".cpp")
        src.write_text(expert(g, passes, from_chars=parser == "from_chars"))
        run([*args, src, "-o", path], root, name)
        parsers[parser] = path
    expected = subprocess.check_output([parsers["integer"]], input=tuning, timeout=60)
    times = {k: [] for k in parsers}
    for order in study.balanced_orders(parsers, 4):
        for k in order:
            times[k].append(launch(parsers[k], tuning, expected))
    choice = min(sorted(times), key=lambda k: statistics.median(times[k]))
    src = parsers[choice].with_suffix(".cpp")
    parsers[choice].rename(root / name)
    profile_build(root, vendor, name + "-pgo", args + ["-flto"], src, training)
    tiled = root / (name + "-tiled.cpp")
    tiled.write_text(expert(g, passes, from_chars=choice == "from_chars", tiled=True))
    profile_build(root, vendor, name + "-tiled-pgo", args + ["-flto"], tiled, training)
    return dict(parser=choice, tuning_ns=times, source=src.name)


def build_cell(root, workload, passes, compiler):
    root.mkdir()
    model, g, data, expected = fixture(root / "fixture", workload, passes)
    if workload == "trained":
        src = root / "trained.short"
        src.write_text(source(g, "tiled", passes))
        run([compiler, src, "compile-native", "-mcpu=x86-64", "-ffp-contract=off"], root, "shorthand",
            env=dict(os.environ, SHORTHAND_OPT_LEVEL="3"))
        arms = {"shorthand":root / "trained"}
    elif workload == "optdigits":
        arms = study.compile_matched_arms(root / "original", model, passes, compiler)
    else:
        arms = study.compile_mlp_arms(root / "original", model, compiler)
    check(set(arms) == {"shorthand", *controls(workload)}, "incomplete original arms")
    training = training_input(g, passes, 311)
    tuning = training_input(g, passes, 312)
    check(len({data, training, tuning}) == 3, "training leakage")
    (root / "training.txt").write_bytes(training)
    (root / "tuning.txt").write_bytes(tuning)
    choices = {}
    for vendor in ("gcc", "clang"):
        choices[vendor] = tuned_pair(root, g, passes, vendor, training, tuning)
        name = vendor + "-c11-pgo"
        src = root / (name + ".c")
        src.write_text(expert(g, passes))
        profile_build(root, vendor, name, [vendor, "-std=c11", "-D_GNU_SOURCE",
                                           *STRICT, "-flto"], src, training)
    blas = build_blas(root, g, passes, STRICT)
    arms.update({name: root / name for name in PRIMARY + EXTRA})
    arms["repeat"] = arms["shorthand"]
    binaries = {}
    for arm, path in arms.items():
        asm = subprocess.check_output(["objdump", "-d", path], text=True)
        (root / (arm + ".asm")).write_text(asm)
        fused = len(re.findall(r"\bvfn?m(?:add|sub)\w+", asm))
        if arm in (*PRIMARY, "shorthand"):
            check(not fused, "contraction in strict arm")
        binaries[arm] = dict(path=str(path.relative_to(root)), sha256=digest(path),
                             packed_fp64=len(re.findall(r"\bv?(?:add|mul)pd\b", asm)),
                             fused_instructions=fused)
    return dict(binaries=binaries, choices=choices, openblas=blas,
                verified_predictions=g["rows"] * passes, builds=inventory(root))


def inventory(root):
    files = {}
    for p in sorted(root.rglob("*")):
        check(not p.is_symlink(), "unexpected symlink")
        if p.is_file():
            files[str(p.relative_to(root))] = digest(p)
    return files


def record(root, frozen, seed):
    root.mkdir()
    build = root.parent / "build"
    data = (build / "fixture/input.txt").read_bytes()
    expected = (build / "fixture/oracle.stdout").read_bytes()
    arms = {key: build / row["path"] for key, row in frozen["binaries"].items()}
    for path in arms.values():
        launch(path, data, expected)
    timings = []
    for order in study.balanced_orders(arms, REPEATS, seed):
        for arm in order:
            timings.append([arm, launch(arms[arm], data, expected)])
    write(root / "timings.json", timings)
    for geometry in GEOMETRIES:
        for arm, path in arms.items():
            study.capture_cachegrind_events(path, data, expected, geometry,
                                            retain=root / f"{geometry}-{arm}.cg")


def verify_build(root, workload, passes, frozen):
    check(inventory(root) == frozen["builds"], "build digest mismatch")
    with tempfile.TemporaryDirectory() as tmp:
        fixture_dir = Path(tmp) / "fixture"
        _, graph, data, expected = fixture(fixture_dir, workload, passes)
        check(inventory(root / "fixture") == inventory(fixture_dir), "fixture changed")
    check(frozen["verified_predictions"] == graph["rows"] * passes, "wrong work count")
    for file, seed in (("training", 311), ("tuning", 312)):
        check((root / (file + ".txt")).read_bytes() == training_input(graph, passes, seed),
              "wrong training or tuning inputs")
    binaries = frozen["binaries"]
    required = {"shorthand", "repeat", *PRIMARY, *EXTRA, *controls(workload)}
    check(set(binaries) == required, "missing or unknown arm")
    check(binaries["repeat"] == binaries["shorthand"], "A/A binary changed")
    for arm, meta in binaries.items():
        check(meta["sha256"] == frozen["builds"].get(meta["path"]), "binary substitution")
        if arm in PRIMARY + EXTRA:
            check(meta["path"] == arm, "renamed peer")
        if arm.endswith("-pgo"):
            check(any(k.startswith(f"pgo-{arm}/") and k.endswith((".gcda", ".profdata"))
                      for k in frozen["builds"]), "missing PGO training")
    if workload == "trained":
        check((root / "trained.short").read_text() == source(graph, "tiled", passes),
              "changed trained program")
    for vendor in ("gcc", "clang"):
        choice = frozen["choices"][vendor]
        times = choice["tuning_ns"]
        check(set(times) == {"integer", "from_chars"} and all(
            len(ts) == 4 and all(type(t) is int and t > 0 for t in ts) for ts in times.values()
        ), "missing parser trials")
        parser = min(sorted(times), key=lambda k: statistics.median(times[k]))
        check(choice["parser"] == parser and choice["source"] == f"{vendor}-cpp17-{parser}.cpp"
              and (root / choice["source"]).read_text() == expert(
                  graph, passes, from_chars=parser == "from_chars"), "parser choice mismatch")
        tiled = root / (vendor + "-cpp17-tiled.cpp")
        check(tiled.read_text() == expert(graph, passes, from_chars=parser=="from_chars", tiled=True),
              "changed tiled C++ program")
    return expected


def verify_times(arms, timings, seed):
    orders = study.balanced_orders(arms, REPEATS, seed)
    check([a for a, _ in timings] == [a for order in orders for a in order],
          "timing schedule incomplete or unbalanced")
    check(all(type(t) is int and t > 0 for _, t in timings), "invalid duration")
    return {arm: [t for a, t in timings if a == arm] for arm in arms}


def analyze_cell(cell, workload, passes, frozen, seed, solver):
    expected = verify_build(cell / "build", workload, passes, frozen)
    root = cell / "observations"
    arms = frozen["binaries"]
    timings = verify_times(arms, read(root / "timings.json"), seed)
    comparisons = {}
    for geometry, settings in GEOMETRIES.items():
        observations = {}
        for arm in arms:
            profile = root / f"{geometry}-{arm}.cg"
            check(profile.with_suffix(".stdout").read_bytes() == expected, "unverified capture")
            lines = profile.read_text(errors="replace").splitlines()
            commands = [l[5:].strip() for l in lines if l.startswith("cmd: ")]
            check(len(commands) == 1 and commands[0].endswith("/build/" + arms[arm]["path"]),
                  "profile for wrong executable")
            events = summary(lines, settings)
            observations[arm] = [dict(events, duration_ns=t) for t in timings[arm]]
        candidate = observations["shorthand"] + observations["repeat"]
        for peer in sorted(set(arms) - {"shorthand", "repeat"}):
            baseline = observations[peer]
            boxes = {f: exact_dominance_interval(solver, f, candidate, baseline)
                     for f in PHYSICAL_BOX_FAMILIES}
            hull = exact_polytope_dominance(solver, DEFAULT_THERMODYNAMIC_HULL, candidate, baseline)
            comparisons[f"{geometry}/{peer}"] = dict(
                primary=peer in PRIMARY, boxes=boxes, hull=hull,
                arithmetic=("library" if peer == "openblas-c11" else
                            "contraction allowed" if "fma" in peer else "strict"))
    return dict(comparisons=comparisons,
                median_ns={k: statistics.median(v) for k, v in timings.items()},
                repeat_over_original=statistics.median(timings["repeat"]) /
                                     statistics.median(timings["shorthand"]))


def analyze(root, solver, revision, frozen_sha):
    manifest = root / "manifest.json"
    check(digest(manifest) == frozen_sha, "changed confirmation manifest")
    frozen = read(manifest)
    check(frozen["spec"] == spec() and frozen["revision"] == revision and
          frozen["schema"] == SCHEMA and frozen["cpu"], "unexpected campaign")
    check(set(frozen["cells"]) == {k for _, _, k in cell_ids()}, "incomplete cells")
    results = {}
    for i, (workload, passes, key) in enumerate(cell_ids()):
        results[key] = analyze_cell(root / key, workload, passes, frozen["cells"][key], SEED+i, solver)
    return dict(schema=SCHEMA, revision=revision, evidence_class="E3", claim_authorized=False,
                physical_energy_measured=False, physical_status="unavailable", cells=results,
                manifest_sha256=frozen_sha, success=True)


def audit_matrix(report, revision):
    check(report["schema"] == SCHEMA and report["revision"] == revision and
          report["claim_authorized"] is False and report["physical_energy_measured"] is False
          and report["evidence_class"] == "E3" and report["physical_status"] == "unavailable"
          and report["success"] is True, "invalid software receipt")
    check(set(report["cells"]) == {k for _, _, k in cell_ids()}, "incomplete workloads")
    for workload, _, key in cell_ids():
        peers = set(PRIMARY + EXTRA) | set(controls(workload))
        rows = report["cells"][key]["comparisons"]
        check(set(rows) == {f"{geo}/{p}" for geo in GEOMETRIES for p in peers}, "incomplete matrix")
        for name, row in rows.items():
            check(row["primary"] is (name.split("/")[1] in PRIMARY)
                  and set(row["boxes"]) == set(PHYSICAL_BOX_FAMILIES)
                  and row["hull"]["primal_dual_verified"] is True, "incomplete certificates")
            for cert in [*row["boxes"].values(), row["hull"]]:
                check(cert["claim_authorized"] is False and cert["physical_energy_measured"] is False
                      and cert["max_witness"] and cert["min_witness"], "missing witness")


def render(report):
    from fractions import Fraction
    lines = ["# Native confirmation", "", "Conditional E3 model costs. Physical energy unavailable.",
             "", "Each row uses the largest upper ratio over six optimized C++ peers, both"
             " cache geometries and both model families. Timings use the full observed range.",
             "", "| Workload | Largest upper ratio | Limiting control | All below one |",
             "|---|---:|---|---|"]
    for _, _, key in cell_ids():
        rows = report["cells"][key]["comparisons"]
        worst, peer = max((Fraction(box["max_ratio_exact"]), name)
                          for name, row in rows.items() if row["primary"]
                          for box in [*row["boxes"].values(), row["hull"]])
        lines.append(f"| {key} | {float(worst):.6f} | {peer} | {worst < 1} |")
    return "\n".join(lines) + "\n"


def collect(root, compiler, solver, revision):
    root.mkdir(parents=True)
    os.environ.update(THREADS)
    cpu = min(os.sched_getaffinity(0))
    os.sched_setaffinity(0, {cpu})
    versions = {k: subprocess.check_output([k, "--version"], text=True).splitlines()[0]
                for k in ("gcc", "g++", "clang", "clang++", "valgrind", "llvm-profdata")}
    frozen = dict(schema=SCHEMA, spec=spec(), revision=revision, compiler_sha256=digest(compiler),
                  versions=versions, cpu=subprocess.check_output(["lscpu"], text=True),
                  affinity=cpu, cells={})
    for workload, passes, key in cell_ids():
        print("Building", key, flush=True)
        (root / key).mkdir()
        frozen["cells"][key] = build_cell(root / key / "build", workload, passes, compiler)
    write(root / "manifest.json", frozen)
    pin = digest(root / "manifest.json")
    print("Frozen SHA-256", pin, flush=True)
    for i, (_, _, key) in enumerate(cell_ids()):
        print("Capturing", key, flush=True)
        record(root / key / "observations", frozen["cells"][key], SEED+i)
    report = analyze(root, solver, revision, pin)
    audit_matrix(report, revision)
    write(root / "report.json", report)
    (root / "RESULTS.md").write_text(render(report))
    write(root / "index.json", inventory(root))


def verify_index(root, revision):
    check(root.is_dir() and not root.is_symlink(), "missing confirmation archive")
    expected = inventory(root)
    expected.pop("index.json", None)
    check(expected == read(root / "index.json"), "corrupt or incomplete archive")
    report = read(root / "report.json")
    check(digest(root / "manifest.json") == report["manifest_sha256"], "manifest mismatch")
    audit_matrix(report, revision)
    frozen = read(root / "manifest.json")
    check(frozen["spec"] == spec() and frozen["revision"] == revision and
          frozen["schema"] == SCHEMA, "invalid frozen study")
    check((root / "RESULTS.md").read_text() == render(report), "stale result summary")
    for workload, _, key in cell_ids():
        binaries = frozen["cells"][key]["binaries"]
        check(set(binaries) == {"shorthand", "repeat", *PRIMARY, *EXTRA, *controls(workload)},
              "missing peer")
        check(f"{key}/observations/timings.json" in expected, "missing timing data")
        for arm, meta in binaries.items():
            check(expected.get(f"{key}/build/{meta['path']}") == meta["sha256"], "binary digest")
            for geo in GEOMETRIES:
                for ext in ("cg", "stdout"):
                    check(f"{key}/observations/{geo}-{arm}.{ext}" in expected, "missing raw data")
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["collect", "replay"])
    parser.add_argument("directory", type=Path)
    parser.add_argument("--compiler", type=Path)
    parser.add_argument("--index-sha256", help="independently recorded archive index digest")
    parser.add_argument("--solver", type=Path, required=True)
    parser.add_argument("--revision", required=True)
    args = parser.parse_args()
    out = args.directory.resolve()
    if args.mode == "collect":
        collect(out, args.compiler.resolve(), args.solver.resolve(), args.revision)
    else:
        if args.index_sha256:
            check(digest(out / "index.json") == args.index_sha256, "changed archive index")
        saved = verify_index(out, args.revision)
        rebuilt = analyze(out, args.solver.resolve(), args.revision, saved["manifest_sha256"])
        check(rebuilt == saved and render(rebuilt) == (out / "RESULTS.md").read_text(),
              "replay mismatch")
        print(render(rebuilt))
