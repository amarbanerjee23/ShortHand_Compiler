"""Regressions from the energy claim audit."""
import json
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from pace.abba import evaluate_abba_campaign
from pace.calibrate import fit_conformal_pace
from pace.polytope import DEFAULT_THERMODYNAMIC_HULL, exact_polytope_dominance
from physics_bench.models import (
    FEATURES, conformal_index, energy_pj_bounds, exact_dominance_interval,
    fit_conformal_e3, predict_conformal_e3,
)
from source_workload import prepare


class EvidenceIntegrity(unittest.TestCase):
    def test_incomplete_and_coerced_records(self):
        good = dict.fromkeys(FEATURES, 1)
        box = "desktop-7nm-e3"
        bad = [dict(good, duration_ns=0), dict(good, extra=0)]
        for field in FEATURES:
            bad.append({k: v for k, v in good.items() if k != field})
            bad.extend({**good, field: v} for v in (-1, 0.5, True, "1", None))
        for row in bad:
            with self.assertRaises(ValueError):
                energy_pj_bounds(row, box)
            for solver, model in ((exact_dominance_interval, box),
                                  (exact_polytope_dominance, DEFAULT_THERMODYNAMIC_HULL)):
                for a, b in ((row, good), (good, row)):
                    with self.assertRaises(ValueError):
                        solver("must-not-execute", model, [a], [b])
            with self.assertRaises(ValueError):
                predict_conformal_e3({"features": FEATURES}, row)

    def test_rank_and_provenance(self):
        obs = dict.fromkeys(FEATURES, 1)
        self.assertEqual(conformal_index(19, 0.05), 18)
        for fit, row in ((fit_conformal_e3, (obs, 1)), (fit_conformal_pace, (obs, 1, 1))):
            with self.assertRaisesRegex(ValueError, "insufficient"):
                fit([row] * 6, [row] * 18)
            with self.assertRaises(ValueError):
                fit([({}, *row[1:])] * 6, [row] * 19)
        with self.assertRaisesRegex(ValueError, "authenticate"):
            fit_conformal_pace([row] * 6, [row] * 19, measured_hardware_backing=True)

    def test_no_cancelling_controls_or_unobserved_stability(self):
        blocks = [dict(pattern=p, samples=[1, 1, 1, 1]) for p in ("ABBA", "BAAB")] * 2
        controls = [(1, 1)] * 2
        for drift in (None, math.nan, math.inf):
            result = evaluate_abba_campaign(controls, blocks, thermal_drift_c_per_min=drift)
            self.assertFalse(result["thermal_stable"])
        result = evaluate_abba_campaign([(120, 100), (80, 100)], blocks, thermal_drift_c_per_min=0)
        self.assertFalse(result["null_control_passed"])
        self.assertAlmostEqual(result["aa_max_deviation"], 0.2)
        for subset in (blocks[:1], [blocks[0]] * 4):
            result = evaluate_abba_campaign(controls, subset, thermal_drift_c_per_min=0)
            self.assertNotIn("ci95_high", result)

    def test_optdigits_parameter_bits_and_scores(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "fp64"
            prepare(root, 1)
            model = json.loads((root / "model.json").read_bytes())
            params = model["weights"] + model["bias"]
            source = (root / "classifier.short").read_text()
            values = re.findall(r"^(?:weights|bias)\[\d+\] = (.+);$", source, re.M)
            self.assertEqual(len(values), 650)
            self.assertEqual([float(v).hex() for v in values], [v.hex() for v in params])
            compiler = os.environ.get("SHORTHAND_COMPILER")
            if not compiler:
                return
            # Separate diagnostic build. The timed build keeps its original output contract.
            dump = "loop i = 0, 1, 640 { print weights[i]; } loop i = 0, 1, 10 { print bias[i]; } "
            source = source.replace("read repeats;", dump + "read repeats;")
            source = source.replace("if score > maximum", "print score; if score > maximum")
            probe = root / "probe.short"
            probe.write_text(source)
            subprocess.run([compiler, probe, "compile-native"], cwd=root,
                           check=True, env=dict(os.environ, SHORTHAND_OPT_LEVEL="3"))
            data = (root / "input.txt").read_bytes()
            output = subprocess.check_output([root / "probe"], input=data, timeout=60).splitlines()
            self.assertEqual([float(v).hex() for v in output[:650]], [v.hex() for v in params])
            scores = []
            for line in data.splitlines()[1:]:
                row = list(map(float, line.split()))
                for c in range(10):
                    score = model["bias"][c]
                    for k, x in enumerate(row):
                        score += x / 16 * model["weights"][k * 10 + c]
                    scores.append(score)
            got_scores = list(map(float, output[650:650 + len(scores)]))
            self.assertEqual(len(got_scores), len(scores))
            for got, ref in zip(got_scores, scores, strict=True):
                self.assertTrue(
                    math.isclose(got, ref, rel_tol=1e-12, abs_tol=1e-12),
                    f"score mismatch: got={got!r} ref={ref!r}",
                )
            expected = json.loads((root / "expected.json").read_bytes())
            self.assertEqual(list(map(int, output[650 + len(scores):])),
                             expected["predictions"] + [expected["checksum"]])
