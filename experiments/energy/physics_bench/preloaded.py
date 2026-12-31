"""Separate preloaded diagnostic. Marker timings never enter the energy model."""
import argparse
import os
from pathlib import Path
import select
import statistics
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from physics_bench.confirmation import (
    REPEATS, STRICT, THREADS, check, digest, inventory, read, study, verify_times, write,
)

SEED = 512
NAMES = ("shorthand", "gcc", "clang")
SCHEMA = "shorthand.native.preloaded.v1"


def insert_markers(source, shorthand):
    if shorthand:
        start, end = "loop iteration =", "loop row = 0, 1, 1797 { print"
        marker = "print 77.0;\n"
    else:
        start, end = "for(int t=0;", "for(int i=0;i<1797;++i) printf"
        marker = 'puts("77");\n'
    check(source.count(start) == source.count(end) == 1, "changed kernel markers")
    return source.replace(start, marker + start).replace(end, marker + end)


def observe(exe, data, oracle):
    # Count receipt-to-receipt time. Equal marker costs and scheduling jitter
    # remain. File stdin removes pipe backpressure from preloading.
    with data.open("rb") as inp, subprocess.Popen(
        ["stdbuf", "-o0", exe], stdin=inp, stdout=subprocess.PIPE, bufsize=0,
    ) as proc:
        try:
            stamps = []
            for _ in range(2):
                check(select.select([proc.stdout], [], [], 30)[0], "kernel marker timeout")
                check(proc.stdout.readline() == b"77\n", "missing kernel marker")
                stamps.append(time.monotonic_ns())
            stdout, _ = proc.communicate(timeout=30)
            check(proc.returncode == 0 and stdout == oracle, "preloaded output mismatch")
            return stamps[1]-stamps[0]
        finally:
            if proc.poll() is None:
                proc.kill()


def collect(bundle, output, compiler, revision):
    output.mkdir()
    os.environ.update(THREADS)
    cpu = min(os.sched_getaffinity(0))
    os.sched_setaffinity(0, {cpu})
    manifest = read(bundle / "manifest.json")
    check(manifest["revision"] == revision, "different native revision")
    sources = bundle / "optdigits-50/build"
    selected = manifest["cells"]["optdigits-50"]["choices"]
    fixture = sources / "fixture"
    data, expected = fixture / "input.txt", (fixture / "oracle.stdout").read_bytes()
    for name in NAMES:
        if name == "shorthand":
            src = output / "shorthand.short"
            src.write_text(insert_markers((fixture / "classifier.short").read_text(), True))
            subprocess.run([compiler, src, "compile-native", "-mcpu=x86-64", "-ffp-contract=off"], cwd=output,
                           env=dict(os.environ, SHORTHAND_OPT_LEVEL="3"), check=True)
        else:
            src = output / (name+".cpp")
            src.write_text(insert_markers((sources / selected[name]["source"]).read_text(), False))
            cc = "g++" if name == "gcc" else "clang++"
            subprocess.run([cc, "-std=c++17", *STRICT, src, "-o", output / name], check=True)
    builds = inventory(output)
    for name in NAMES:
        observe(output / name, data, expected)
    trials = [[name, observe(output / name, data, expected)]
              for order in study.balanced_orders(NAMES, REPEATS, SEED) for name in order]
    times = verify_times(NAMES, trials, SEED)
    write(output / "report.json", dict(
        schema=SCHEMA, revision=revision, cpu=cpu, trials=trials, builds=builds,
        median_ns={k: statistics.median(v) for k, v in times.items()},
        verified_predictions=50*1797, output_sha256=digest(fixture / "oracle.stdout"),
        input_sha256=digest(data), success=True, claim_authorized=False,
        scope="preloaded Optdigits, normalization through checksum, includes marker overhead"))


def verify(output, revision):
    report = read(output / "report.json")
    check(report["schema"] == SCHEMA and report["revision"] == revision and
          report["claim_authorized"] is False and report["success"] is True
          and report["verified_predictions"] == 50*1797, "bad diagnostic contract")
    times = verify_times(NAMES, report["trials"], SEED)
    builds = inventory(output)
    builds.pop("report.json")
    check(report["builds"] == builds and set(NAMES) <= builds.keys()
          and report["median_ns"] == {k: statistics.median(v) for k, v in times.items()},
          "preloaded evidence changed")
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bundle", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--revision", required=True)
    args = parser.parse_args()
    collect(args.bundle.resolve(), args.output.resolve(), args.compiler.resolve(), args.revision)
    print(verify(args.output, args.revision)["median_ns"])
