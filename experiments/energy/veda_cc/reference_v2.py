"""Independent, trace-backed validation of the 14-coordinate predictor.

A trusted lab supplies separately pinned directories for fit, calibration and
holdout. This reader never executes the files in those directories.
"""
import argparse
import math
import os
import time
from pathlib import Path
import re
import statistics
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from physics_bench import frozen, models
from physics_bench.models import FEATURES, conformal_index, validate_observation
from physics_bench.confirmation import PRIMARY, check, digest, read, write
from pace.calibrate import fit_thermodynamic_nnls
from veda.collect import GEOMETRIES, summary
from wall_meter.campaign import ARMS, CLOCK_MARGIN_US, DOMAINS, Trace, integer, pin, telemetry
from wall_meter.workload import invoke
from physics_bench.study import capture_cachegrind_events
from physics_bench.confirmation import THREADS

SCHEMA = "shorthand.veda.reference_model.v2.1"
BASES = {"full": FEATURES, "time": ("duration_ns",), "events": FEATURES[1:]}


def prepared(root):
    """Hash the independent pre-run contract. Derive work from the oracle and input."""
    setup = read(root / "setup.json")
    check(not set(setup).intersection({"windows","programs","input","oracle","meter","calibration"}),
          "unexpected generated fields in setup")
    data = (root / "input").read_bytes().splitlines()
    oracle = (root / "oracle").read_bytes().splitlines()
    check(len(data) >= 2 and len(data) == len(oracle) and data[0].isdigit()
          and all(line.split() for line in data[1:]) and all(v.isdigit() for v in oracle),
          "expected pass count, input rows, ordered predictions and checksum")
    passes = int(data[0])
    check(passes > 0 and sum(map(int, oracle[:-1])) * passes == int(oracle[-1]),
          "invalid oracle checksum")
    check(integer(setup["tasks"]) and setup["tasks"] == passes*(len(oracle)-1)
          and integer(setup["launches"]) and integer(setup["cpu"], 0), "wrong verified work")
    return {name:digest(root/name) for name in ("setup.json","input","oracle","certificate",*ARMS)}


def design(root, plan):
    """Run before profiling, with reviewed inputs, binaries and setup in place."""
    ids = [sid for group in plan["partitions"].values() for sid in group]
    check(len(set(ids)) == len(ids) and all(re.fullmatch(r"[A-Za-z0-9_-]+", i) for i in ids),
          "invalid session identifiers")
    return dict(plan, schema=SCHEMA, model_sha256=digest(Path(models.__file__)),
                evaluator_sha256=digest(Path(frozen.__file__)),
                prepared={sid:prepared(root/sid) for sid in ids})


def run_session(root, expected_pin, mode):
    """On a reviewed lab host, run the prepared executables in two separate phases."""
    check(pin(root) == expected_pin, "wrong prepared session")
    prepared(root)
    r = read(root / "setup.json")
    cpu_model = next(line.split(":", 1)[1].strip() for line in
                     Path("/proc/cpuinfo").read_text().splitlines() if line.startswith("model name"))
    check(r["host"] == os.uname().nodename and r["processor"] == cpu_model, "wrong capture host")
    check(mode in ("profile", "native") and r["pattern"] in ("ABBA", "BAAB")
          and integer(r["cpu"], 0) and integer(r["tasks"]) and integer(r["launches"]),
          "bad session protocol")
    os.sched_setaffinity(0, {r["cpu"]})
    os.environ.update(THREADS)
    data, answer = (root / "input").read_bytes(), (root / "oracle").read_bytes()
    if mode == "profile":
        programs = {}
        for arm in ARMS:
            exe = root / arm
            capture_cachegrind_events(exe, data, answer, r["scope"]["geometry"],
                                      retain=root / (arm+".cg"))
            programs[arm] = dict(executable=digest(exe), profile_executable=digest(exe),
                                 profile_input=digest(root / "input"), profile_host=r["host"],
                                 activity=digest(root / (arm+".cg")))
        write(root / "profiles.json", dict(setup=digest(root / "setup.json"), programs=programs))
        print(pin(root))
        return
    profiles = read(root / "profiles.json")
    check(profiles["setup"] == digest(root / "setup.json"), "changed session")
    r.update(input=digest(root / "input"), oracle=digest(root / "oracle"),
             calibration=digest(root / "certificate"), programs=profiles["programs"], windows=[])
    order = ["shorthand"] * 4 + ["shorthand" if a == "A" else peer
                                 for peer in PRIMARY for a in r["pattern"]]
    for arm in order:
        exe = root / arm
        check(digest(exe) == r["programs"][arm]["executable"], "changed executable")
        invoke([str(exe)], root / "input", answer)
        start, mono = time.time_ns()//1000, time.monotonic_ns()
        for _ in range(r["launches"]):
            invoke([str(exe)], root / "input", answer)
        elapsed = time.monotonic_ns() - mono
        r["windows"].append(dict(arm=arm, input=r["input"], output=r["oracle"],
                                 completed=r["launches"]*r["tasks"], start=start,
                                 end=time.time_ns()//1000, duration_ns=elapsed, executable=digest(exe)))
    write(root / "native.json", r)


def seal(root):
    """Bind the final lab export to the native log after the instrument has stopped."""
    r = read(root / "native.json")
    r["meter"] = digest(root / "measurements.json")
    write(root / "reference.json", r)
    reference(root, r["scope"])
    print(pin(root))


def reference(root, scope):
    """One session, one workload, all peers. Native energy and profiling runs are separate."""
    files = prepared(root)
    setup = read(root / "setup.json")
    profiles = read(root / "profiles.json")
    native = read(root / "native.json")
    r = read(root / "reference.json")
    check(profiles["setup"] == files["setup.json"]
          and native == dict(setup, input=files["input"], oracle=files["oracle"],
                             calibration=files["certificate"], programs=profiles["programs"],
                             windows=native["windows"])
          and r == dict(native, meter=digest(root/"measurements.json")), "unbound reference log")
    check(r["scope"] == scope and all(isinstance(r[k], str) and r[k].strip()
          for k in ("session", "family", "instrument", "processor", "host")), "reference mismatch")
    check(integer(r["tasks"]) and integer(r["launches"]) and
          integer(r["ppm"]) and r["ppm"] < 1_000_000, "invalid quantities")
    check(digest(root / "certificate") == r["calibration"] and (root / "certificate").stat().st_size,
          "missing calibration")
    check(digest(root / "input") == r["input"] and digest(root / "oracle") == r["oracle"]
          and (root / "oracle").stat().st_size, "input or oracle mismatch")
    meter = root / "measurements.json"
    check(digest(meter) == r["meter"], "missing or different raw meter trace")
    trace = Trace(read(meter), scope["boundary"])
    check(set(r["programs"]) == set(ARMS) and len({p["executable"] for p in r["programs"].values()})
          == len(ARMS), "missing or duplicated peer binary")
    # Four masked A/A windows, then one balanced ABBA or BAAB block per peer.
    pattern = r["pattern"]
    check(pattern in ("ABBA", "BAAB"), "wrong block order")
    windows = r["windows"]
    order = ["shorthand"] * 4 + ["shorthand" if a == "A" else peer for peer in PRIMARY for a in pattern]
    check([w["arm"] for w in windows] == order, "missing measurement windows")
    start, end = windows[0]["start"], windows[-1]["end"]
    telemetry(read(root / "telemetry.json"), start, end)
    check(integer(r["valid_from_us"]) and integer(r["valid_to_us"])
          and r["valid_from_us"] <= start < end <= r["valid_to_us"], "expired calibration")
    previous = start
    readings = []
    for w in windows:
        arm = w["arm"]
        check(all(integer(w[k]) for k in ("start", "end", "duration_ns", "completed"))
              and previous <= w["start"] < w["end"] and w["completed"] == r["tasks"]*r["launches"]
              and w["executable"] == r["programs"][arm]["executable"]
              and w["input"] == r["input"] and w["output"] == r["oracle"]
              and abs(w["duration_ns"]/1000 - (w["end"]-w["start"])) <= CLOCK_MARGIN_US,
              "invalid native measurement window")
        previous = w["end"]
        lo, hi = trace.bounds(w["start"], w["end"], CLOCK_MARGIN_US, min_full=10)
        check(0 < lo <= hi, "invalid reference energy")
        readings.append((lo, hi))
    a, b, c, d = readings[:4]
    lo = (a[0]+d[0])/(b[1]+c[1])
    hi = (a[1]+d[1])/(b[0]+c[0])
    check(0.95 <= lo <= hi <= 1.05 and 0.98 <= sum(a+d)/sum(b+c) <= 1.02, "failed A/A")
    events, captures = {}, []
    for arm, p in r["programs"].items():
        profile = root / (arm + ".cg")
        check(digest(profile) == p["activity"] and digest(root / arm) == p["executable"]
              and digest(root / (arm + ".stdout")) == r["oracle"]
              and p["profile_input"] == r["input"] and p["profile_executable"] == p["executable"]
              and p["profile_host"] == r["host"], "unmatched profile")
        lines = profile.read_text(errors="replace").splitlines()
        cmd = [line[5:].strip() for line in lines if line.startswith("cmd: ")]
        check(len(cmd) == 1 and Path(cmd[0]).name == arm, "wrong profiled executable")
        events[arm] = summary(lines, GEOMETRIES[scope["geometry"]])
        captures.append(p["activity"])
    pairs = {}
    margin = r["ppm"]/1e6
    for j, peer in enumerate(PRIMARY):
        pair = {}
        for arm in ("shorthand", peer):
            idx = [i for i in range(4+4*j, 8+4*j) if order[i] == arm]
            x = {k: n * len(idx)*r["launches"] for k, n in events[arm].items()}
            x["duration_ns"] = sum(windows[i]["duration_ns"] for i in idx)
            validate_observation(x)
            low = sum(readings[i][0] for i in idx)*(1-margin)/1e6
            high = sum(readings[i][1] for i in idx)*(1+margin)/1e6
            pair[arm] = dict(x=x, joules=[low, high], tasks=len(idx)*r["launches"]*r["tasks"])
        pairs[peer] = pair
    return dict(session=r["session"], processor=r["processor"], family=r["family"],
                host=r["host"], start=start, end=end, input=r["input"], meter=r["meter"],
                profiles=captures, pairs=pairs)


def check_split(groups, scope):
    check(set(groups) == {"fit", "calibration", "holdout"}, "unknown partition")
    seen, previous, families, inputs, processors = set(), {}, set(), set(), set()
    for name in ("fit", "calibration", "holdout"):
        group = groups[name]
        check(group, "empty partition")
        for row in sorted(group, key=lambda r: r["start"]):
            identifiers = [row["session"], row["meter"], *row["profiles"]]
            check(len(set(identifiers)) == len(identifiers) and not seen.intersection(identifiers),
                  "reused session or trace")
            seen.update(identifiers)
            check(previous.get(row["host"], -1) < row["start"], "overlapping or out-of-order sessions")
            previous[row["host"]] = row["end"]
            check(row["family"] not in families and row["input"] not in inputs, "held-out data leakage")
            if scope["transfer"]:
                check(row["processor"] not in processors, "processor leakage")
            else:
                check(row["processor"] == scope["processor"], "wrong processor")
        families.update(r["family"] for r in group)
        inputs.update(r["input"] for r in group)
        processors.update(r["processor"] for r in group)
    conformal_index(len(groups["calibration"]), 0.05)
    hold = groups["holdout"]
    check(len(hold) >= 3 and len({r["family"] for r in hold}) >= 3
          and all(set(r["pairs"]) == set(PRIMARY) for r in hold), "insufficient holdout")


def fit(rows, features):
    examples = [item for session in rows for pair in session["pairs"].values() for item in pair.values()]
    X = [[item["x"][f] for f in features] for item in examples]
    check(len(X) >= len(features), "underdetermined design")
    target = [statistics.mean(item["joules"]) for item in examples]
    result = fit_thermodynamic_nnls(X, target, features=features, l2=0)
    check(math.isfinite(result["condition_number"]) and result["condition_number"] <= 1e6
          and result["kkt_residual"] <= 1e-6, "unidentified or unconverged model")
    return result


def predictions(row, weights):
    for peer, pair in row["pairs"].items():
        a, b = pair["shorthand"], pair[peer]
        def estimate(item):
            y = sum(w*item["x"][k] for k, w in weights.items())
            check(math.isfinite(y) and y > 0, "undefined prediction")
            return y
        check(a["tasks"] == b["tasks"] and integer(a["tasks"]), "unequal work")
        x, y = estimate(a), estimate(b)
        al, ah = a["joules"]
        bl, bh = b["joules"]
        yield dict(peer=peer, predicted=x/y, lower=al/bh, upper=ah/bl,
                   predicted_j_per_task=[x/a["tasks"], y/b["tasks"]],
                   observed_j_per_task=[[v/a["tasks"] for v in a["joules"]],
                                        [v/b["tasks"] for v in b["joules"]]])


def calibrate(rows, weights):
    errors = sorted(max(math.log(p["upper"]/p["predicted"]) for p in predictions(row, weights))
                    for row in rows)
    return max(0, errors[conformal_index(len(errors), 0.05)])


def evaluate(rows, weights, q):
    trials, coverage = [], []
    for row in rows:
        covered = True
        for p in predictions(row, weights):
            upper = p["predicted"] * math.exp(q)
            covered &= upper >= p["upper"]
            errors = [max(abs(estimate/v - 1) for v in observed)
                      for estimate, observed in zip(p["predicted_j_per_task"], p["observed_j_per_task"])]
            trials.append(dict(p, joules_relative_errors=errors, session=row["session"], family=row["family"],
                               predicted_upper=upper, false_win=upper < 1 <= p["lower"],
                               unverified_win=upper < 1 <= p["upper"], abstain=upper >= 1,
                               ratio_error=max(abs(p[k]/p["predicted"]-1) for k in ("lower","upper"))))
        coverage.append(covered)
    return dict(session_coverage=statistics.mean(coverage), observations=trials,
                mean_ratio_error=statistics.mean(t["ratio_error"] for t in trials),
                mean_joules_relative_error=statistics.mean(
                    e for t in trials for e in t["joules_relative_errors"]),
                decision_rate=statistics.mean(not t["abstain"] for t in trials),
                measured_outcomes={k:sum(t["upper"] < 1 if k == "win" else t["lower"] > 1
                                         if k == "loss" else t["lower"] <= 1 <= t["upper"]
                                         for t in trials) for k in ("win","loss","overlap")},
                false_wins=sum(t["false_win"] for t in trials),
                unverified_wins=sum(t["unverified_win"] for t in trials),
                abstentions=sum(t["abstain"] for t in trials))


def validate(groups, scope):
    check_split(groups, scope)
    models = {}
    for name, features in BASES.items():
        model = fit(groups["fit"], features)
        q = calibrate(groups["calibration"], model["weights"])
        results = evaluate(groups["holdout"], model["weights"], q)
        models[name] = dict(model=model, log_allowance=q, **results)
    full = models["full"]
    fixed = frozen.score(groups["holdout"])
    absolute = full["mean_joules_relative_error"] <= scope.get("absolute_error_budget", scope["error_budget"])
    comparative = (full["decision_rate"] > 0 and full["session_coverage"] >= 0.95 and not full["unverified_wins"]
              and full["mean_ratio_error"] <= scope["error_budget"]
              and full["mean_ratio_error"] < min(models[k]["mean_ratio_error"] for k in ("time","events")))
    return dict(schema=SCHEMA, scope=scope, models=models, frozen_e3=fixed,
                absolute_screen_passed=absolute, comparative_screen_passed=comparative,
                meets_screening_criteria=absolute and comparative,
                evidence_class="E3", physical_energy_measured=False, claim_authorized=False)


def run_validation(root, expected_design, expected_trace):
    design_path = root / "design.json"
    check(digest(design_path) == expected_design and pin(root) == expected_trace, "untrusted dataset")
    plan = read(design_path)
    check(plan == design(root, plan), "changed pre-run contract or fixed model")
    scope = plan["scope"]
    check(plan["schema"] == SCHEMA and scope["boundary"] in DOMAINS and
          scope["geometry"] in GEOMETRIES and scope["unit"] == "one prediction" and scope["processor"] and
          type(scope["transfer"]) is bool and 0 < scope["error_budget"] < 1
          and 0 < scope["absolute_error_budget"] < 1, "bad scope")
    groups = {}
    for key, ids in plan["partitions"].items():
        check(isinstance(ids, list) and all(re.fullmatch(r"[A-Za-z0-9_-]+", i) for i in ids),
              "invalid session IDs")
        groups[key] = [reference(root / sid, scope) for sid in ids]
        check([r["session"] for r in groups[key]] == ids, "session substitution")
    return dict(validate(groups, scope), design_sha256=expected_design, evidence_sha256=expected_trace)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    if sys.argv[1:2] == ["design"]:
        p.add_argument("mode")
        p.add_argument("root", type=Path)
        a = p.parse_args()
        dest = a.root / "design.json"
        check(not dest.exists(), "design already exists")
        write(dest, design(a.root, read(a.root / "plan.json")))
        print(digest(dest))
        return
    if sys.argv[1:2] in (["profile"], ["native"], ["seal"]):
        p.add_argument("mode")
        p.add_argument("root", type=Path)
        if sys.argv[1] != "seal":
            p.add_argument("--pin", required=True)
        a = p.parse_args()
        if a.mode == "seal":
            return seal(a.root.resolve())
        return run_session(a.root.resolve(), a.pin, a.mode)
    p.add_argument("root", type=Path)
    p.add_argument("--design-sha256", required=True)
    p.add_argument("--trace-sha256", required=True)
    p.add_argument("--output", type=Path, required=True)
    a = p.parse_args()
    write(a.output, run_validation(a.root, a.design_sha256, a.trace_sha256))


if __name__ == "__main__":
    main()
