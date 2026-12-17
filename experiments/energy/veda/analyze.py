#!/usr/bin/env python3
"""Replay native timings and issue exact, model-scoped Optdigits certificates."""
import argparse
import json
import subprocess
import tempfile
from decimal import Decimal
from fractions import Fraction as F
from pathlib import Path
from zipfile import ZipFile

if __package__:
    from .collect import EVENTS, GEOMETRIES, HERE, summary, workload
else:
    from collect import EVENTS, GEOMETRIES, HERE, summary, workload

NATIVE = HERE.parent / "results/2026-11-29-native-inference.json"
PEERS = ("c11", "cpp17", "rust", "go", "python_numpy")
DIGEST = workload.digest


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def rational(x):
    require(type(x) in (int, str, Decimal), "expected exact number")
    return F(x)


def timings(native, contracts):
    require(native["schema"] == "shorthand.native_inference_comparison.v1"
            and native["output_parity"] == "pass", "native output parity required")
    cells = {}
    for row in native["latency"]:
        peer, passes = row["baseline"], row["repetitions"]
        require(peer in PEERS and passes in contracts and (peer, passes) not in cells, "invalid cell")
        count, accuracy, model, inputs, expected, output = contracts[passes]
        hashes = native["artifacts_sha256"]
        prefix = f"r{passes}/"
        require(hashes[prefix + "model.json"] == model and hashes[prefix + "input.txt"] == inputs
                and hashes[prefix + "expected.json"] == expected, "native workload mismatch")
        require(row["completed_predictions"] == count and row["accuracy"] == accuracy, "quality mismatch")
        pairs = row["paired_elapsed_ms"]
        require(len(pairs) == native["pairs_per_cell"] and len(pairs) >= 2, "missing timing pairs")
        a, b = [], []
        for block, pair in enumerate(pairs):
            require(set(pair) == {"shorthand", peer}, "unmatched pair")
            for name in pair:
                require(hashes[f"{prefix}{peer}-{block:02}-{name}.stdout"] == output, "output mismatch")
            a.append(rational(pair["shorthand"]))
            b.append(rational(pair[peer]))
        require(min(a + b) > 0, "nonpositive timing")
        ratios = [y / x for x, y in zip(a, b)]
        cells[peer, passes] = dict(baseline=peer, passes=passes, completed_predictions=count,
            paired_blocks=len(pairs), pooled_break_even_power_ratio=str(sum(b) / sum(a)),
            observed_pair_threshold_range=[str(min(ratios)), str(max(ratios))],
            evidence_level="VEDA-1")
    require(set(cells) == {(p, n) for p in PEERS for n in contracts}, "missing timing cell")
    return list(cells.values())


def contract(directory, passes):
    workload.prepare(directory, passes)
    count, output = workload.oracle(directory)
    oracle = json.loads((directory / "expected.json").read_bytes(), parse_float=Decimal)
    return (count, oracle["accuracy"], *(DIGEST((directory / f).read_bytes())
            for f in ("model.json", "input.txt", "expected.json")), DIGEST(output))


def vectors(capture, archive, verified):
    count, accuracy, model, inputs, _, output = verified
    require(capture["schema"] == "shorthand.veda.capture.v1"
            and capture["geometries"] == GEOMETRIES and capture["threads"] == workload.THREADS
            and capture["capsule_sha256"] == DIGEST((workload.CAPSULE / "manifest.json").read_bytes())
            and capture["model_sha256"] == model and capture["input_sha256"] == inputs
            and capture["oracle_sha256"] == output and capture["completed_predictions"] == count
            and capture["accuracy"] == accuracy, "capture contract mismatch")
    traces = {}
    names = set()
    with ZipFile(archive) as raw:
        for obs in capture["observations"]:
            g, arm, repeat = obs["geometry"], obs["arm"], obs["repeat"]
            require(g in GEOMETRIES and arm in workload.ARMS and type(repeat) is int
                    and repeat in (0, 1) and (g, arm, repeat) not in traces, "invalid trace identity")
            name = f"{g}-{repeat}-{arm}.cg"
            stdout = name[:-3] + ".stdout"
            names.update((name, stdout))
            data = raw.read(name)
            require(DIGEST(data) == obs["trace_sha256"] and DIGEST(raw.read(stdout)) == obs["output_sha256"] == output,
                    "trace or output hash mismatch")
            events = summary(data.decode().splitlines(), GEOMETRIES[g])
            require(events == obs["events"], "trace summary mismatch")
            traces[g, arm, repeat] = events
        require(len(raw.namelist()) == len(names) and set(raw.namelist()) == names, "unexpected trace")
    require(len(traces) == len(GEOMETRIES) * len(workload.ARMS) * 2, "missing trace")
    return traces


def extreme(executable, mode, maximize, a, b, bounds, err):
    """Check the C++ answer independently using the linear optimality condition."""
    sense = "max" if maximize else "min"
    rows = [f"{len(a)} {err} {err}"]
    rows.extend(f"{ai} {bi} {lo} {hi}" for ai, bi, (lo, hi) in zip(a, b, bounds))
    result = subprocess.run([executable, mode, sense], input="\n".join(rows), text=True,
                            capture_output=True)
    require(result.returncode == 0, result.stderr.strip())
    if result.stdout.strip() == "unbounded":
        require(mode == "cone" and maximize and any(b) and any(x and not y for x, y in zip(a, b)),
                "invalid unbounded result")
        # Finite admissible counterexample, plus a ray along which R grows without bound.
        j = next(i for i, y in enumerate(b) if y)
        i = next(i for i, (x, y) in enumerate(zip(a, b)) if x and not y)
        w = [F(0)] * len(a)
        w[j], w[i] = 1, max(F(1), (b[j] - a[j]) / a[i])
        return dict(ratio="unbounded", weights=list(map(str, w)), unbounded_ray_index=i)
    ratio, *weights = map(F, result.stdout.split())
    require(len(weights) == len(a) and min(weights) >= 0, "bad witness")
    delta = err if maximize else -err
    numerator = sum(x * w for x, w in zip(a, weights)) + delta
    denominator = sum(y * w for y, w in zip(b, weights)) - delta
    require(denominator > 0 and numerator >= 0 and numerator == ratio * denominator,
            "witness does not attain reported bound")
    slopes = [x - ratio * y for x, y in zip(a, b)]
    if mode == "cone":
        require((max(slopes) <= 0 if maximize else min(slopes) >= 0), "invalid cone bound")
    else:
        require(all(lo <= w <= hi for w, (lo, hi) in zip(weights, bounds)), "witness outside box")
        select = max if maximize else min
        residual = sum(select(d * lo, d * hi) for d, (lo, hi) in zip(slopes, bounds))
        require(residual + delta * (1 + ratio) == 0, "invalid box optimality certificate")
    return dict(ratio=str(ratio), weights=list(map(str, weights)))


def interval(executable, features, family, candidate, baseline):
    mode = family["mode"]
    fields = {"id", "mode", "relative_error", "absolute_error"}
    require(mode in ("box", "cone") and set(family) == (fields | {"bounds"} if mode == "box" else fields),
            "unsupported model constraints")
    relative, absolute = map(rational, (family["relative_error"], family["absolute_error"]))
    require(0 <= relative < 1 and absolute >= 0, "invalid error bounds")
    bounds = [(0, 0)] * len(features)
    if mode == "box":
        require(set(family["bounds"]) == set(features), "missing coefficient")
        bounds = [tuple(map(rational, family["bounds"][f])) for f in features]
        require(all(0 <= lo <= hi for lo, hi in bounds), "invalid coefficient box")
    else:
        require(absolute == 0, "absolute residual with arbitrary coefficient scale")
    endpoints = {}
    for maximize in (False, True):
        left, right = (max, min) if maximize else (min, max)
        sign = 1 if maximize else -1
        a = [left(row[f] for row in candidate) * (1 + sign * relative) for f in features]
        b = [right(row[f] for row in baseline) * (1 - sign * relative) for f in features]
        endpoints["max" if maximize else "min"] = extreme(executable, mode, maximize, a, b, bounds, absolute)
    return endpoints


def analyze(executable, native_path, models_path, capture_path, archive):
    load = lambda p: json.loads(p.read_bytes(), parse_float=Decimal)
    native, models, capture = map(load, (native_path, models_path, capture_path))
    features, families = models["features"], models["families"]
    require(set(models) == {"schema", "provenance", "features", "families"}
            and models["schema"] == "shorthand.veda.models.v1" and models["provenance"]
            and sorted(features) == sorted(EVENTS) and families
            and len({f["id"] for f in families}) == len(families), "invalid model declaration")
    with tempfile.TemporaryDirectory() as tmp:
        contracts = {n: contract(Path(tmp) / str(n), n) for n in (1, 20)}
    thresholds = timings(native, contracts)
    traces = vectors(capture, archive, contracts[1])
    # Check repeatability before applying model-error allowances.
    control_passed = True
    for g in GEOMETRIES:
        for f in features:
            original = [traces[g, "shorthand", r][f] for r in (0, 1)]
            repeat = [traces[g, "shorthand_repeat", r][f] for r in (0, 1)]
            if max(min(original), min(repeat)) > min(max(original), max(repeat)):
                control_passed = False
    comparisons = []
    for peer in ("shorthand_repeat", *PEERS):
        cells = []
        for g in GEOMETRIES:
            a = [traces[g, "shorthand", r] for r in (0, 1)]
            b = [traces[g, peer, r] for r in (0, 1)]
            for family in families:
                cells.append(dict(geometry=g, family=family["id"],
                                  **interval(executable, features, family, a, b)))
        worst = max(cells, key=lambda c: (c["max"]["ratio"] == "unbounded",
                         F(c["max"]["ratio"]) if c["max"]["ratio"] != "unbounded" else 0))
        upper = worst["max"]["ratio"]
        lower_saving = None if upper == "unbounded" else 1 - F(upper)
        certified = peer != "shorthand_repeat" and control_passed and lower_saving is not None and lower_saving > 0
        comparisons.append(dict(baseline=peer, cells=cells, worst_geometry=worst["geometry"],
            worst_family=worst["family"], worst_ratio=upper,
            minimum_saving_fraction=None if lower_saving is None else str(lower_saving),
            bounded_model_advantage=certified, evidence_level="VEDA-2" if certified else "VEDA-1"))
    return dict(schema="shorthand.veda.report.v1", feature_order=features,
                functional_unit="one fresh process completing 1797 verified Optdigits predictions for profiles",
                input_hashes={k: DIGEST(p.read_bytes()) for k, p in
                    (("native", native_path), ("models", models_path), ("capture", capture_path), ("profiles", archive))},
                native_revision=native["revision"], identical_binary_control_passed=control_passed,
                break_even=thresholds, comparisons=comparisons, measured_joules_per_prediction=None,
                physical_savings_claim=False, independently_validated_prediction=False)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--solver", type=Path, required=True)
    p.add_argument("--native", type=Path, default=NATIVE)
    p.add_argument("--models", type=Path, default=HERE / "models.json")
    p.add_argument("--capture", type=Path, default=HERE / "results/capture.json")
    p.add_argument("--profiles", type=Path, default=HERE / "results/profiles.zip")
    args = p.parse_args()
    print(json.dumps(analyze(args.solver.resolve(), args.native, args.models, args.capture, args.profiles),
                     indent=2, sort_keys=True))
