"""Trace-backed fixture exercises the reader and tests isolation of held-out data."""
from pathlib import Path
import random
import tempfile
import unittest
import reference_v2 as v
from veda.collect import EVENTS
from wall_meter.campaign import WALL


SCOPE = dict(boundary=WALL, geometry="small", unit="one prediction", processor="fixture",
             error_budget=0.05, absolute_error_budget=0.10, transfer=False)


def synthetic_session(root, i, family):
    name = f"test{i}"
    root = root / name
    root.mkdir()
    rng = random.Random(i)
    start = 10_000_000 + 100_000_000*i
    end = start + (len(v.PRIMARY)+1)*8_000_000
    (root / "input").write_text(f"1\n{i}\n")
    (root / "oracle").write_text("0\n0\n")
    (root / "certificate").write_text("test only")
    r = dict(session=name, family=family, host="mock", processor="fixture", scope=SCOPE,
             instrument="simulated", unit="J", valid_from_us=1, valid_to_us=10**14, tasks=1,
             cpu=0, launches=1, ppm=1000, pattern="ABBA", calibration=v.digest(root / "certificate"),
             input=v.digest(root / "input"), oracle=v.digest(root / "oracle"), programs={}, windows=[])
    for arm in v.ARMS:
        if "tiled" in arm:
            # Independent files with redundant activity columns.
            rng = random.Random(i)
        (root / arm).write_text("fixture " + arm)
        (root / (arm + ".stdout")).write_text("0\n0\n")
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
    v.write(root / "telemetry.json", [[t, 45, 2500, 0, False] for t in range(start, end+1, 4000000)])
    v.write(root / "setup.json", {k:x for k,x in r.items()
                                  if k not in ("windows","programs","oracle","input","calibration")})
    v.write(root / "profiles.json", dict(setup=v.digest(root/"setup.json"), programs=r["programs"]))
    v.write(root / "native.json", r)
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
            v.write(path, v.design(root, dict(scope=SCOPE, partitions=parts)))
            result = v.run_validation(root, v.digest(path), v.pin(root))
            self.assertEqual(set(result["models"]), {"full","time","events"})
            self.assertEqual(len(result["models"]["full"]["observations"]), 3*len(v.PRIMARY))
            self.assertFalse(result["physical_energy_measured"])
            self.assertFalse(result["claim_authorized"])
            self.assertFalse(result["meets_screening_criteria"])
            self.assertEqual(len(result["frozen_e3"]["observations"]), 3*len(v.PRIMARY))
            self.assertFalse(result["frozen_e3"]["claim_authorized"])
            # Two fitting sessions have only ten distinct vectors for 14 coefficients.
            parts["fit"].pop()
            v.write(path, v.design(root, dict(scope=SCOPE, partitions=parts)))
            with self.assertRaisesRegex(ValueError, "unidentified"):
                v.run_validation(root, v.digest(path), v.pin(root))
            parts["fit"].append("test2")
            v.write(path, v.design(root, dict(scope=SCOPE, partitions=parts)))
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

    def test_work_is_derived_and_matches_all_logs(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            root = base / synthetic_session(base, 0, "x")
            for file, field in (("reference.json","tasks"), ("native.json","tasks"),
                                ("profiles.json","setup"), ("setup.json","tasks")):
                path = root / file
                raw = v.read(path)
                v.write(path, dict(raw, **{field:10}))
                with self.assertRaises(ValueError):
                    v.reference(root, SCOPE)
                v.write(path, raw)
            raw = v.read(root/"reference.json")
            raw["tasks"] *= 10
            for window in raw["windows"]:
                window["completed"] *= 10
            v.write(root/"reference.json", raw)
            with self.assertRaisesRegex(ValueError, "unbound"):
                v.reference(root, SCOPE)
            (root/"oracle").write_text("1\n2\n")
            with self.assertRaisesRegex(ValueError, "checksum"):
                v.prepared(root)

    def test_absolute_scale_and_abstentions(self):
        # An exactly linear synthetic law lets the ratio model win over both
        # simpler predictors. Scale changes cancel out of every ratio.
        rng = random.Random(246)
        def datum(factor):
            x = {k:rng.randint(10,180)*factor for k in v.FEATURES}
            y = (x["duration_ns"]*14 + sum(x.values()))*0.0001
            return dict(x=x, joules=[y,y], tasks=1)
        groups = dict(fit=[], calibration=[], holdout=[])
        for i in range(30):
            name = "fit" if i < 8 else "calibration" if i < 27 else "holdout"
            row = dict(host="lab", processor="fixture", session=f"run{i}", family=name+str(i%3),
                       meter=f"trace{i}", input=f"input{i}", profiles=[str(i)+p for p in v.ARMS],
                       start=100*i+1, end=100*i+55, pairs={})
            for p in v.PRIMARY:
                sh = datum(4 if name == "holdout" else 1)
                if name == "calibration":
                    sh["joules"][1] *= 1.005
                row["pairs"][p] = {"shorthand":sh, p:datum(1)}
            groups[name].append(row)
        r = v.validate(groups,SCOPE)
        self.assertTrue(r["absolute_screen_passed"])
        self.assertEqual(r["models"]["full"]["abstentions"],3*len(v.PRIMARY))
        self.assertFalse(r["meets_screening_criteria"])
        for row in groups["holdout"]:
            for p, pair in row["pairs"].items():
                pair["shorthand"], pair[p] = pair[p], pair["shorthand"]
        r = v.validate(groups,SCOPE)
        self.assertTrue(r["meets_screening_criteria"])
        self.assertFalse(r["claim_authorized"])
        for row in groups["holdout"]:
            for pair in row["pairs"].values():
                for item in pair.values():
                    item["joules"] = [100*x for x in item["joules"]]
        r = v.validate(groups,SCOPE)
        self.assertTrue(r["comparative_screen_passed"])
        self.assertFalse(r["absolute_screen_passed"])
        self.assertFalse(r["meets_screening_criteria"])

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
        self.assertEqual(v.evaluate([row], weights, q)["abstentions"], len(v.PRIMARY))
