#!/usr/bin/env python3
"""Capture verified fresh-process Optdigits profiles in two Cachegrind geometries."""
import argparse
import json
import lzma
import os
import platform
import subprocess
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from wall_meter import workload

# Cache size in bytes, associativity, line size in bytes. Explicit on every run.
GEOMETRIES = {
    "small": ["--I1=16384,4,64", "--D1=16384,4,64", "--LL=262144,8,64"],
    "large": ["--I1=32768,8,64", "--D1=32768,8,64", "--LL=8388608,16,64"],
}
EVENTS = "Ir I1mr ILmr Dr D1mr DLmr Dw D1mw DLmw Bc Bcm Bi Bim".split()


def summary(lines, settings):
    headers, totals = [], []
    descriptions = []
    for line in lines:
        key, _, values = line.partition(":")
        if key == "events":
            headers.append(values.split())
        elif key == "summary":
            totals.append(values.split())
        elif key == "desc":
            descriptions.append(" ".join(values.split()))
    for setting in settings:
        cache, geometry = setting[2:].split("=")
        size, ways, line = geometry.split(",")
        if f"{cache} cache: {size} B, {line} B, {ways}-way associative" not in descriptions:
            raise ValueError("trace cache geometry mismatch")
    if (len(headers) != 1 or sorted(headers[0]) != sorted(EVENTS)
            or len(totals) != 1 or len(totals[0]) != len(EVENTS)
            or any(not x.isascii() or not x.isdigit() for x in totals[0])):
        raise ValueError("incomplete Cachegrind event vector")
    result = dict(zip(headers[0], map(int, totals[0])))
    if result["Ir"] <= 0:
        raise ValueError("empty trace")
    return result


def capture(root, valgrind):
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        raise ValueError("Optdigits capsule requires x86-64 Linux")
    root.mkdir(parents=True, exist_ok=False)
    directory = root / "1"
    workload.prepare(directory, 1)
    count, expected = workload.oracle(directory)
    manifest = json.loads((workload.CAPSULE / "manifest.json").read_text())
    digest = workload.digest
    if digest((directory / "model.json").read_bytes()) != manifest["model_sha256"]:
        raise ValueError("capsule weights differ from regenerated model")
    for arm, info in manifest["targets"].items():
        data = lzma.decompress((workload.CAPSULE / (arm + ".xz")).read_bytes())
        if digest(data) != info["elf_sha256"]:
            raise ValueError(f"invalid capsule for {arm}")
        path = root / arm
        path.write_bytes(data)
        path.chmod(0o555)
    env = dict(os.environ, **workload.THREADS, PYTHONDONTWRITEBYTECODE="1")
    # Warm Python imports outside the instrumented runs to avoid first-use cache creation.
    py = workload.command(root, "python_numpy", 1)
    np_version = subprocess.check_output([sys.executable, "-c", "import numpy; print(numpy.__version__)"],
                                         text=True, env=env).strip()
    input_bytes = (directory / "input.txt").read_bytes()
    if subprocess.check_output(py, input=input_bytes, env=env) != expected:
        raise ValueError("native Python parity failure")
    report = dict(schema="shorthand.veda.capture.v1", geometries=GEOMETRIES,
                  capsule_sha256=digest((workload.CAPSULE / "manifest.json").read_bytes()),
                  model_sha256=manifest["model_sha256"], input_sha256=digest(input_bytes),
                  oracle_sha256=digest(expected), completed_predictions=count,
                  accuracy=json.loads((directory / "expected.json").read_text())["accuracy"],
                  python=sys.version.split()[0], numpy=np_version, platform=platform.platform(),
                  python_executable_sha256=digest(Path(sys.executable).read_bytes()),
                  threads=workload.THREADS,
                  cachegrind=subprocess.check_output([valgrind, "--version"], text=True).strip(),
                  observations=[])
    for geometry, settings in GEOMETRIES.items():
        for repeat in range(2):
            arms = workload.ARMS if repeat == 0 else reversed(workload.ARMS)
            for arm in arms:
                path = root / f"{geometry}-{repeat}-{arm}.cg"
                cmd = [valgrind, "--tool=cachegrind", "--cache-sim=yes", "--branch-sim=yes",
                       *settings, f"--cachegrind-out-file={path}", *workload.command(root, arm, 1)]
                with path.with_suffix(".log").open("wb") as log:
                    out = subprocess.run(cmd, input=input_bytes, stdout=subprocess.PIPE, stderr=log,
                                         env=env, timeout=360, check=True).stdout
                if out != expected:
                    raise ValueError(f"instrumented output mismatch: {arm}")
                path.with_suffix(".stdout").write_bytes(out)
                report["observations"].append(dict(geometry=geometry, repeat=repeat, arm=arm,
                    events=summary(path.read_text().splitlines(), settings), trace_sha256=digest(path.read_bytes()), output_sha256=digest(out)))
    (root / "capture.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n")

    pack(root)


def pack(root):
    with ZipFile(root / "profiles.zip", "w", compression=ZIP_DEFLATED) as archive:
        for path in sorted([*root.glob("*.cg"), *root.glob("*.stdout")]):
            archive.write(path, path.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--valgrind", default="valgrind")
    args = parser.parse_args()
    capture(args.directory.resolve(), args.valgrind)
