"""Metering v2. Execution requires a pinned local capsule. Import never runs its binaries."""
import argparse
import hashlib
import math
import os
from pathlib import Path
import random
import shutil
import statistics
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from physics_bench.confirmation import (
    PRIMARY, THREADS, LOADS, check, digest, inventory, read, spec, verify_build, verify_index, write,
)
from wall_meter.analyze import CLOCK_MARGIN_US, DOMAINS, PACKAGE, Trace, WALL
from wall_meter.workload import invoke

from workloads import EXTRA_WORKLOAD_FAMILIES, cpp_source, fixture as extra_fixture, short_source

ARMS = ("shorthand", *PRIMARY)
VERSION = "shorthand.meter.native.v2.1"
ROWS = 1797
WORKLOAD_ROWS = {
    "optdigits": ROWS,
    "mlp": 256,
    "trained": ROWS,
    "signal_cnn1d": 360,
    "vector_retrieval": 128,
    "quant_conv_patch": 256,
}
AA = "identical"
RESAMPLES = 20000


def pin(directory):
    """Canonical digest over relative paths and raw file digests, including calibration."""
    import json
    return hashlib.sha256(json.dumps(inventory(directory), sort_keys=True).encode()).hexdigest()


def integer(x, lo=1):
    return type(x) is int and x >= lo


def number(x):
    return type(x) in (float, int) and math.isfinite(x)


def validate_design(m):
    check(m["schema"] == VERSION and integer(m["passes"]) and m["passes"] in LOADS
          and integer(m["rows"]) and m["rows"] == WORKLOAD_ROWS.get(m["workload"])
          and (m["workload"] != "trained" or m["passes"] == 1)
          and set(m["binaries"]) == set(ARMS), "bad capsule")
    check(integer(m["launches"]) and integer(m["cpu"], 0)
          and m["window_s"] in (30, 60), "bad launch contract")
    check(all(isinstance(m[k], str) and m[k].strip()
              for k in ("host", "cpu_model", "instrument", "revision")), "missing host metadata")
    check(set(m["ppm"]) in ({WALL}, {WALL, PACKAGE}) and
          all(integer(v) and v < 1_000_000 for v in m["ppm"].values()), "invalid calibration")
    check(integer(m["valid_from_us"]) and m["valid_from_us"] < m["valid_to_us"]
          and integer(m["valid_to_us"]), "bad calibration dates")


def freeze(bundle, hardware, certificate, output, revision, workload="optdigits", passes=1):
    """Freeze a single reviewed comparison. Each workload and load needs its own pilot."""
    verified = verify_index(bundle, revision)
    metadata = read(bundle / "manifest.json")
    check(metadata["spec"] == spec(), "different protocol")
    check(workload in WORKLOAD_ROWS and integer(passes) and passes in LOADS, "invalid comparison")
    key = f"{workload}-{passes}"
    check(key in metadata["cells"], "unregistered scenario")
    cell = metadata["cells"][key]
    build = bundle / key / "build"
    verify_build(build, workload, passes, cell)
    check(cell["verified_predictions"] == WORKLOAD_ROWS[workload] * passes, "wrong work")
    check(certificate.stat().st_size > 0, "empty calibration certificate")
    output.mkdir()
    m = read(hardware)
    check(set(m) == {"host", "cpu", "cpu_model", "instrument", "ppm", "launches",
                     "window_s", "valid_from_us", "valid_to_us"}, "wrong hardware fields")
    m.update(schema=VERSION, revision=revision, workload=workload, passes=passes,
             rows=WORKLOAD_ROWS[workload], binaries={},
             source_manifest=verified["manifest_sha256"], calibration=digest(certificate))
    shutil.copyfile(certificate, output / "calibration")
    for arm in ARMS:
        row = cell["binaries"][arm]
        shutil.copyfile(build / row["path"], output / arm)
        (output / arm).chmod(0o555)
        m["binaries"][arm] = row["sha256"]
    for name in ("input.txt", "model.json", "oracle.stdout"):
        shutil.copyfile(build / "fixture" / name, output / name)
        m[name] = digest(output / name)
    validate_design(m)
    write(output / "design.json", m)
    return pin(output)


def open_capsule(root, expected):
    check(pin(root) == expected, "capsule pin mismatch")
    m = read(root / "design.json")
    validate_design(m)
    for name in ("input.txt", "model.json", "oracle.stdout", "calibration"):
        check(digest(root / name) == m[name], "capsule data mismatch")
    for arm in ARMS:
        check(digest(root / arm) == m["binaries"][arm], "binary mismatch")
    return m


def schedule(index):
    if index == 0:
        return [(AA, "AAAA")] * 4
    rng = random.Random(261217 + (index - 1) // 2)
    peers = list(PRIMARY)
    rng.shuffle(peers)
    blocks = [(peer, "ABBA" if (i + index) % 2 else "BAAB") for i, peer in enumerate(peers)]
    if index % 2 == 0:
        blocks.reverse()
    half = len(peers)//2 + 1
    blocks.insert(rng.randrange(half), (AA, "AAAA"))
    blocks.insert(rng.randrange(half, 2*half), (AA, "AAAA"))
    return blocks


def order(index):
    return ["shorthand" if a == "A" else peer for peer, letters in schedule(index) for a in letters]


def identity(m, arm):
    n = m["launches"]
    return dict(arm=arm, executable=m["binaries"][arm], input_sha256=m["input.txt"],
                output_sha256=m["oracle.stdout"], completed=m["rows"]*m["passes"]*n, launches=n, cpu=m["cpu"])


def execute(root, m, expected, index, destination):
    """Use a fixed number of complete, verified processes. No synthetic energy source."""
    check(integer(index, 0), "invalid session index")
    model = next(line.split(":", 1)[1].strip() for line in Path("/proc/cpuinfo").read_text().splitlines()
                 if line.startswith("model name"))
    check(model == m["cpu_model"], "wrong processor")
    os.environ.update(THREADS)
    os.sched_setaffinity(0, {m["cpu"]})
    destination.mkdir()
    answer = (root / "oracle.stdout").read_bytes()
    records = []
    for arm in order(index):
        argv = [str(root / arm)]
        check(digest(root / arm) == m["binaries"][arm], "binary changed")
        invoke(argv, root / "input.txt", answer)
        start = time.time_ns() // 1000
        tick = time.monotonic_ns()
        for _ in range(m["launches"]):
            invoke(argv, root / "input.txt", answer)
        elapsed = (time.monotonic_ns() - tick) // 1000
        end = time.time_ns() // 1000
        records.append(dict(identity(m, arm), start=start, end=end, elapsed=elapsed))
        write(destination / "windows.json", dict(capsule=expected, index=index, windows=records))
    check(pin(root) == expected, "capsule changed during execution")


def telemetry(samples, start, end):
    """Lab rows contain Unix microseconds, degrees C, MHz, background % and throttle state."""
    check(len(samples) >= 2 and samples[0][0] <= start < end <= samples[-1][0],
          "missing thermal coverage")
    previous = None
    for t, temp, mhz, background, throttled in samples:
        check(integer(t) and (previous is None or 0 < t-previous <= 5_000_000)
              and number(temp) and 0 < temp < 120 and number(mhz) and mhz > 0
              and number(background) and 0 <= background <= 5 and throttled is False,
              "telemetry gap, background load or throttling")
        previous = t
    minutes = (samples[-1][0] - samples[0][0]) / 60_000_000
    temps = [s[1] for s in samples]
    check(abs(temps[-1]-temps[0])/minutes <= 0.5 and max(temps)-min(temps) <= 5,
          "thermal instability")


def evaluate_session(m, expected, directory, index):
    log = read(directory / "windows.json")
    info = read(directory / "instrument.json")
    check(log["capsule"] == expected and log["index"] == index and
          set(info) == {"session", "host", "cpu_model", "instrument", "calibration", "index"}
          and all(info[k] == m[k] for k in ("host", "cpu_model", "instrument", "calibration"))
          and info["index"] == index and isinstance(info["session"], str) and info["session"].strip(),
          "wrong machine, sensor, calibration or session")
    records = log["windows"]
    check([w["arm"] for w in records] == order(index), "incomplete or reordered session")
    start, end = records[0]["start"], records[-1]["end"]
    check(m["valid_from_us"] <= start < end <= m["valid_to_us"], "calibration expired")
    telemetry(read(directory / "telemetry.json"), start, end)
    rows = read(directory / "measurements.json")
    check({row[2] for row in rows} == set(m["ppm"]), "wrong sensor set")
    traces = {metric: Trace(rows, metric) for metric in m["ppm"]}
    values = {metric: [] for metric in traces}
    previous = start
    for w in records:
        check(w == dict(identity(m, w["arm"]), start=w["start"], end=w["end"], elapsed=w["elapsed"])
              and all(integer(w[k], 0) for k in ("start", "end", "elapsed", "cpu", "completed", "launches"))
              and previous <= w["start"] < w["end"]
              and w["elapsed"] >= m["window_s"]*1_000_000
              and abs(w["end"]-w["start"]-w["elapsed"]) <= CLOCK_MARGIN_US,
              "invalid work, clock alignment or overlapping windows")
        previous = w["end"]
        for metric, trace in traces.items():
            lo, hi = trace.bounds(w["start"], w["end"], CLOCK_MARGIN_US, min_full=10)
            check(0 < lo <= hi, "empty energy interval")
            values[metric].append((lo, hi))
    result = {}
    for metric, windows in values.items():
        controls, pairs = [], {}
        for b, (peer, sequence) in enumerate(schedule(index)):
            sample = windows[b*4:b*4+4]
            a, b_pair = [sample[0], sample[3]], [sample[1], sample[2]]
            if sequence == "BAAB":
                a, b_pair = b_pair, a
            al, ah = map(sum, zip(*a))
            bl, bh = map(sum, zip(*b_pair))
            if peer == AA:
                # Common sensor scale cancels in A/A. Check each block, never just the pool.
                center = (al+ah)/(bl+bh)
                check(0.95 <= al/bh <= ah/bl <= 1.05 and 0.98 <= center <= 1.02,
                      "failed identical-binary control")
                controls.append(center)
            else:
                pairs[peer] = [al, ah, bl, bh]
        result[metric] = dict(controls=controls, pairs=pairs)
    return dict(session=info["session"], start=start, end=end, channels=result,
                raw_sha256=pin(directory), measurements=digest(directory / "measurements.json"))


def lock_pilot(m, capsule_pin, pilot, expected_raw, sessions, precision):
    check(pin(pilot) == expected_raw, "pilot trace pin mismatch")
    qualified = evaluate_session(m, capsule_pin, pilot, 0)
    check(number(precision) and 0 < precision < 1, "invalid planning precision")
    # A/A dispersion is a planning proxy only. Independent session variance can be larger.
    noise = max(statistics.stdev(row["controls"]) for row in qualified["channels"].values())
    minimum = max(20, math.ceil((3*noise/precision)**2))
    check(integer(sessions) and sessions >= minimum and sessions % 2 == 0,
          f"need an even number of independent sessions, at least {minimum}")
    return dict(schema=VERSION, capsule=capsule_pin, pilot=qualified, sessions=sessions,
                precision=precision, minimum=minimum, resamples=RESAMPLES,
                peers=list(PRIMARY), familywise_alpha=0.05)


def interval(pairs, ppm, comparisons, count, *, orders):
    """Paired percentile bootstrap of ratio of totals, resampling complete sessions."""
    check(len(pairs) >= 20 and len(pairs) % 2 == 0, "insufficient sessions")
    check(len(orders) == len(pairs) and set(orders) == {"ABBA", "BAAB"}
          and orders.count("ABBA") == len(pairs)//2, "unbalanced session orders")
    check(all(len(row) == 4 and all(integer(x) for x in row)
              and row[0] <= row[1] and row[2] <= row[3] for row in pairs), "bad paired bounds")
    # Peer positions are shuffled. Parity of the session index does not encode order.
    strata = [[row for row, observed in zip(pairs, orders) if observed == label]
              for label in ("ABBA", "BAAB")]
    rng = random.Random(731941)
    upper = []
    for _ in range(RESAMPLES):
        rows = [row for group in strata for row in rng.choices(group, k=len(group))]
        upper.append(sum(p[1] for p in rows) / sum(p[2] for p in rows))
    q = sorted(upper)[math.ceil((RESAMPLES+1)*(1-0.05/comparisons))-1]
    delta = ppm / 1_000_000
    bound = q*(1+delta)/(1-delta)
    al, ah, bl, bh = map(sum, zip(*pairs))
    scale = 1_000_000 * count * 2 * len(pairs)
    return dict(upper95=bound, allocation_ratio=[al/bh, ah/bl],
                shorthand_j_per_prediction=[al*(1-delta)/scale, ah*(1+delta)/scale],
                peer_j_per_prediction=[bl*(1-delta)/scale, bh*(1+delta)/scale])


def freeze_extra_family(compiler, hardware, certificate, output, revision, workload, passes=1):
    """Build and freeze a self-contained physical-campaign capsule for a WS2 workload family."""
    check(workload in EXTRA_WORKLOAD_FAMILIES and integer(passes) and passes in LOADS, "invalid extra workload")
    check(certificate.stat().st_size > 0, "empty calibration certificate")
    output.mkdir()
    m = read(hardware)
    check(set(m) == {"host", "cpu", "cpu_model", "instrument", "ppm", "launches",
                     "window_s", "valid_from_us", "valid_to_us"}, "wrong hardware fields")
    build = output / "_build"
    build.mkdir()
    spec_obj, _, expected, _ = extra_fixture(build / "fixture", workload, passes=passes)
    sh_src = build / f"{workload}.short"
    sh_src.write_text(short_source(workload), encoding="utf-8")
    subprocess.run([str(compiler), str(sh_src), "compile-native"], cwd=build, check=True,
                   capture_output=True, text=True, timeout=60)
    (build / workload).rename(output / "shorthand")
    cpp_src = build / f"{workload}.cpp"
    cpp_src.write_text(cpp_source(workload), encoding="utf-8")
    strict = ["-O3", "-fno-math-errno", "-ffp-contract=off", "-flto"]
    for peer in PRIMARY:
        cc = "g++" if peer.startswith("gcc") else "clang++"
        subprocess.run([cc, "-std=c++17", *strict, str(cpp_src), "-o", str(output / peer)],
                       check=True, capture_output=True, text=True, timeout=60)
    binaries = {}
    for arm in ARMS:
        p = output / arm
        p.chmod(0o555)
        actual = subprocess.check_output([str(p)], input=(build / "fixture/input.txt").read_bytes(), timeout=60)
        check(actual == expected, f"{arm} output mismatch for {workload}")
        binaries[arm] = digest(p)
    shutil.copyfile(certificate, output / "calibration")
    shutil.copyfile(build / "fixture/input.txt", output / "input.txt")
    shutil.copyfile(build / "fixture/spec.json", output / "model.json")
    shutil.copyfile(build / "fixture/oracle.stdout", output / "oracle.stdout")
    shutil.rmtree(build)
    m.update(schema=VERSION, revision=revision, workload=workload, passes=passes,
             rows=WORKLOAD_ROWS[workload], binaries=binaries,
             source_manifest=digest(output / "model.json"), calibration=digest(certificate),
             **{"input.txt": digest(output / "input.txt"),
                "model.json": digest(output / "model.json"),
                "oracle.stdout": digest(output / "oracle.stdout")})
    validate_design(m)
    write(output / "design.json", m)
    return pin(output)


def replay(m, capsule_pin, lock, raw, expected_raw, total_families=1):
    check(integer(total_families), "invalid family count")
    check(pin(raw) == expected_raw, "independent lab digest mismatch")
    check(lock == lock_pilot(m, capsule_pin, raw / "pilot", lock["pilot"]["raw_sha256"],
                             lock["sessions"], lock["precision"]), "pilot or lock changed")
    prior = lock["pilot"]
    ids, traces = {prior["session"]}, {prior["measurements"]}
    sessions = []
    check({p.name for p in raw.iterdir()} == {"pilot", *(str(i+1) for i in range(lock["sessions"]))},
          "incomplete campaign or extra session")
    for i in range(1, lock["sessions"]+1):
        current = evaluate_session(m, capsule_pin, raw / str(i), i)
        check(current["start"] > prior["end"] and current["session"] not in ids and
              current["measurements"] not in traces, "overlap or reused trace")
        ids.add(current["session"])
        traces.add(current["measurements"])
        sessions.append(current)
        prior = current
    channels = {}
    bonferroni_m = len(PRIMARY) * len(m["ppm"]) * total_families
    for sensor, ppm in m["ppm"].items():
        peers = {peer: interval([s["channels"][sensor]["pairs"][peer] for s in sessions],
                                ppm, bonferroni_m,
                                m["rows"]*m["passes"]*m["launches"],
                                orders=[dict(schedule(i))[peer] for i in range(1, len(sessions)+1)])
                 for peer in PRIMARY}
        worst = max(p["upper95"] for p in peers.values())
        channels[sensor] = dict(peers=peers, largest_upper95=worst, bonferroni_m=bonferroni_m,
                                decision=("at_least_10_percent" if worst <= 0.90 else
                                          "lower" if worst < 1 else "inconclusive"))
    return dict(schema=VERSION, capsule=capsule_pin, trace_sha256=expected_raw,
                workload=m["workload"], passes=m["passes"],
                verified_predictions_per_launch=m["rows"]*m["passes"],
                total_families=total_families,
                status="requires_independent_review", sessions=sessions, channels=channels,
                method="stratified paired session bootstrap, one-sided Bonferroni, approximate",
                claim_authorized=False, publication_authorized=False)


def replay_suite(entries):
    """Replay multiple family capsules under joint Bonferroni family-wise error control."""
    check(bool(entries), "empty family suite")
    total_families = len({e["design"]["workload"] for e in entries})
    reports = []
    worst_upper = 0.0
    for e in entries:
        rep = replay(e["design"], e["capsule_pin"], e["lock"], e["raw"], e["expected_raw"],
                     total_families=total_families)
        reports.append(rep)
        for ch in rep["channels"].values():
            worst_upper = max(worst_upper, ch["largest_upper95"])
    decision = ("at_least_10_percent" if worst_upper <= 0.90 else
                "lower" if worst_upper < 1.0 else "inconclusive")
    return dict(schema=VERSION, families=total_families, reports=reports,
                largest_upper95=worst_upper, joint_decision=decision,
                claim_authorized=False, publication_authorized=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("digest").add_argument("directory", type=Path)
    f = commands.add_parser("freeze")
    f.add_argument("bundle", type=Path)
    f.add_argument("hardware", type=Path)
    f.add_argument("certificate", type=Path)
    f.add_argument("capsule", type=Path)
    f.add_argument("--revision", required=True)
    f.add_argument("--workload", choices=WORKLOAD_ROWS, default="optdigits")
    f.add_argument("--passes", choices=LOADS, type=int, default=1)
    for cmd in ("pilot", "lock", "run", "replay"):
        sub = commands.add_parser(cmd)
        sub.add_argument("capsule", type=Path)
        sub.add_argument("--pin", required=True)
        sub.add_argument("output", type=Path)
        if cmd in ("replay", "lock"):
            sub.add_argument("--raw", type=Path, required=True)
            sub.add_argument("--raw-pin", required=True)
        if cmd in ("replay", "run"):
            sub.add_argument("--lock", type=Path, required=True)
            sub.add_argument("--lock-pin", required=True)
        if cmd == "run":
            sub.add_argument("--session", type=int, required=True)
        if cmd == "lock":
            sub.add_argument("--sessions", type=int, required=True)
            sub.add_argument("--precision", type=float, required=True)
    a = parser.parse_args()
    if a.command == "digest":
        print(pin(a.directory) if a.directory.is_dir() else digest(a.directory))
        return
    if a.command == "freeze":
        print(freeze(a.bundle, a.hardware, a.certificate, a.capsule, a.revision, a.workload, a.passes))
        return
    root = a.capsule.resolve()
    m = open_capsule(root, a.pin)
    check(not a.output.exists() and root not in a.output.resolve().parents, "use a fresh output")
    if a.command == "pilot":
        execute(root, m, a.pin, 0, a.output)
        return
    if a.command == "lock":
        write(a.output, lock_pilot(m, a.pin, a.raw, a.raw_pin, a.sessions, a.precision))
        print(digest(a.output))
        return
    check(digest(a.lock) == a.lock_pin, "wrong lock")
    lock = read(a.lock)
    check(lock["schema"] == VERSION and lock["capsule"] == a.pin, "wrong campaign")
    if a.command == "run":
        check(1 <= a.session <= lock["sessions"], "unplanned session")
        execute(root, m, a.pin, a.session, a.output)
    else:
        try:
            write(a.output, replay(m, a.pin, lock, a.raw, a.raw_pin))
        except (ValueError, OSError, KeyError, TypeError, IndexError) as exc:
            write(a.output, dict(schema=VERSION, status="invalid", reason=str(exc),
                                 claim_authorized=False, publication_authorized=False))
            raise


if __name__ == "__main__":
    main()
