"""Trace-backed fixture exercises the reader and tests isolation of held-out data."""
from pathlib import Path
import random
import tempfile
import unittest
import reference_v2 as v
from veda.collect import EVENTS
from wall_meter.campaign import WALL


SCOPE = dict(boundary=WALL, geometry="small", unit="one prediction", processor="fixture",
             error_budget=0.05, transfer=False)


def synthetic_session(root, i, family):
    name = f"test{i}"
    root = root / name
    root.mkdir()
    rng = random.Random(i)
    start = 10_000_000 + 100_000_000*i
    end = start + 40_000_000
    (root / "input").write_text(f"data {i}")
    (root / "oracle").write_text("oracle")
    (root / "certificate").write_text("test only")
    r = dict(session=name, family=family, host="mock", processor="fixture", scope=SCOPE,
             instrument="simulated", unit="J", valid_from_us=1, valid_to_us=10**14, tasks=1,
             launches=1, ppm=1000, pattern="ABBA", calibration=v.digest(root / "certificate"),
             input=v.digest(root / "input"), oracle=v.digest(root / "oracle"), programs={}, windows=[])
    for arm in v.ARMS:
        (root / arm).write_text("fixture " + arm)
        (root / (arm + ".stdout")).write_text("oracle")
        lines = ["desc: I1 cache: 16384 B, 64 B, 4-way associative",
                 "desc: D1 cache: 16384 B, 64 B, 4-way associative",
                 "desc: LL cache: 262144 B, 64 B, 8-way associative",
                 "cmd: " + arm, "events: " + " ".join(EVENTS),
                 "summary: " + " ".join(str(rng.randrange(100, 10000)) for _ in EVENTS)]
        profile = root / (arm + ".cg")
        profile.write_text("\n".join(lines))
        exe = v.digest(root / arm)
        r["programs"][arm] = dict(executable=exe, profile_executable=exe, profile_input=r["input"],
                                  profile_host="mock", activity=v.digest(profile))
    order = ["shorthand"]*4 + [a for p in v.PRIMARY for a in ["shorthand",p,p,"shorthand"]]
    for j, arm in enumerate(order):
        t = start + j*2_000_000
        r["windows"].append(dict(arm=arm, executable=r["programs"][arm]["executable"], completed=1,
                                 input=r["input"], output=r["oracle"], start=t, end=t+2_000_000,
                                 duration_ns=2_000_000_000))
    v.write(root / "measurements.json", [[v.DOMAINS[WALL], t, WALL, 1000, "uJ"]
                                         for t in range(start-10000, end+20000, 10000)])
    v.write(root / "telemetry.json", [[t, 45, 2500, 0, False] for t in range(start, end+1, 5000000)])
    r["meter"] = v.digest(root / "measurements.json")
    v.write(root / "reference.json", r)
    return name


class IndependentReference(unittest.TestCase):
    def test_raw_trace_validation_and_leakage(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            parts = dict(fit=[], calibration=[], holdout=[])
            for i in range(25):
                part = "fit" if i < 3 else "calibration" if i < 22 else "holdout"
                parts[part].append(synthetic_session(root, i, part+str(i%3)))
            path = root / "design.json"
            v.write(path, dict(schema=v.SCHEMA, scope=SCOPE, partitions=parts))
            result = v.run_validation(root, v.digest(path), v.pin(root))
            self.assertEqual(set(result["models"]), {"full","time","events"})
            self.assertEqual(len(result["models"]["full"]["observations"]), 12)
            self.assertFalse(result["physical_energy_measured"])
            self.assertFalse(result["claim_authorized"])
            self.assertFalse(result["meets_screening_criteria"])
            ref = root / "test24/reference.json"
            raw = v.read(ref)
            for key, changed in (("family", "fit0"), ("host", "other")):
                v.write(ref, dict(raw, **{key: changed}))
                with self.assertRaises(ValueError):
                    v.run_validation(root, v.digest(path), v.pin(root))
            v.write(ref, raw)
            (root / "test24/shorthand.cg").write_text("incomplete")
            with self.assertRaisesRegex(ValueError, "unmatched profile"):
                v.reference(root / "test24", SCOPE)

    def test_score_worst_peer_per_session(self):
        def arm(t, energy):
            return dict(x={"duration_ns": t}, joules=[energy]*2, tasks=1)
        row = dict(session="s", family="x", pairs={
            key: {"shorthand": arm(1, 3 if key == v.PRIMARY[-1] else 1), key: arm(2, 2)}
            for key in v.PRIMARY})
        weights = {"duration_ns": 1}
        with self.assertRaises(ValueError):
            v.calibrate([row]*18, weights)
        q = v.calibrate([row]*19, weights)
        self.assertAlmostEqual(v.math.exp(q), 3)
        self.assertEqual(v.evaluate([row], weights, 0)["false_wins"], 1)
        self.assertEqual(v.evaluate([row], weights, q)["abstentions"], 4)
