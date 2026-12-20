"""Cross-check frozen coefficients independently of the native solver."""
import itertools
import math
import random
import sys
import unittest
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from physics_bench import frozen as f
from pace.calibrate import evaluate_calibration_condition_number as condition


class FrozenModel(unittest.TestCase):
    def test_rank_and_condition(self):
        rng = random.Random(90210)
        x = [[rng.randint(1000,10000) for _ in range(13)] for _ in range(24)]
        self.assertLess(condition(x), 100)
        for row in x:
            row.append(row[-1]+row[-2])
        self.assertTrue(math.isinf(condition(x)))
        x[0][-1] += 1e-5
        self.assertGreater(condition(x), 1e6)
        self.assertTrue(math.isinf(condition(x[:10])))
        self.assertEqual(condition([[1,0],[0,10000]]), 1)

    def test_exact_maximum_against_every_corner(self):
        rng = random.Random(107)
        a, b = [{k:rng.randint(1,1000) for k in f.FEATURES} for _ in range(2)]
        a["DLmw"] = b["Bim"] = 0
        f.check_hull()
        for name, family in f.PHYSICAL_BOX_FAMILIES.items():
            bounds = family["bounds_pj"]
            def dot(v,w):
                return sum(v[k]*cost for k,cost in zip(f.FEATURES,w))
            worst = max(Fraction(dot(a,w),dot(b,w)) for w in
                        itertools.product(*(bounds[k] for k in f.FEATURES)))
            self.assertEqual(f.upper(a,b,name), worst*21/19)
            self.assertEqual(f.upper(b,b,name), Fraction(21,19))

    def test_historical_positive_and_negative_decisions(self):
        from physics_bench import reproducibility as r
        runs = r.historical()
        self.assertEqual([runs[k]["strict_wins"] for k in sorted(runs)], [39,34,16])
        self.assertEqual(sum(v["timing_only_agreement"] for v in runs.values()), 191)
        self.assertEqual(runs["50296142896"]["passed"], [])
        cells = r.c.read(r.ARCHIVE)["50296142896"]["cells"]
        cells["optdigits-1"]["times"]["shorthand"][0] *= 10
        with self.assertRaisesRegex(ValueError, "upper bound"):
            r.evaluate(cells, r.c.ORIGINAL, r.ORIGINAL_KEYS)

    def test_reproducibility_requires_independent_evidence(self):
        from physics_bench.reproducibility import consensus
        a = dict(index="a", timings=["t1"], compiler="c", cpu="A", expanded=dict(passed=["x","y"]))
        b = dict(index="b", timings=["t2"], compiler="c", cpu="B", expanded=dict(passed=["x"]))
        self.assertEqual(consensus([a,b])["repeated_scenarios"], ["x"])
        self.assertFalse(consensus([a,b])["claim_authorized"])
        for invalid in ([a], [a,a], [a,dict(b,timings=a["timings"])], [a,dict(b,compiler="other")]):
            with self.assertRaises(ValueError):
                consensus(invalid)
