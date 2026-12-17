"""Rigorous mathematical, statistical, and physics-protocol tests for PACE."""

from __future__ import annotations

import json
import os
import random
import subprocess
import sys
import tempfile
import unittest
from fractions import Fraction
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))

from pace.abba import evaluate_abba_campaign  # noqa: E402
from pace.calibrate import (  # noqa: E402
    fit_conformal_pace,
    fit_thermodynamic_nnls,
    predict_conformal_pace,
    project_monotone_nonnegative,
)
from pace.polytope import (  # noqa: E402
    DEFAULT_THERMODYNAMIC_HULL,
    build_thermodynamic_box_constraints,
    exact_polytope_dominance,
    solve_polytope_extremum,
)
from physics_bench.models import FEATURES, exact_dominance_interval  # noqa: E402


class PacePolytopeTests(unittest.TestCase):
    def _solver(self) -> str:
        solver = os.environ.get("VEDA_SOLVER")
        if not solver or not Path(solver).is_file():
            self.skipTest("VEDA_SOLVER not configured")
        return solver

    def test_200_randomized_polytopes_primal_dual_and_sampling(self) -> None:
        solver = self._solver()
        rng = random.Random(20261215)
        for trial in range(200):
            n = rng.randint(2, 6)
            lo = [Fraction(rng.randint(1, 10)) for _ in range(n)]
            hi = [lo[j] + Fraction(rng.randint(2, 15)) for j in range(n)]
            # Interior point m guarantees feasibility under all generated constraints
            mid = [lo[j] + (hi[j] - lo[j]) * Fraction(rng.randint(1, 3), 4) for j in range(n)]

            C: list[list[Fraction]] = []
            d: list[Fraction] = []
            for j in range(n):
                r_hi = [Fraction(0)] * n
                r_hi[j] = Fraction(1)
                C.append(r_hi)
                d.append(hi[j])
                r_lo = [Fraction(0)] * n
                r_lo[j] = Fraction(-1)
                C.append(r_lo)
                d.append(-lo[j])

            # Add thermodynamic monotone chains + random linear coupling inequalities satisfied by mid
            for j in range(n - 1):
                if rng.random() < 0.5:
                    row = [Fraction(0)] * n
                    row[j] = Fraction(1)
                    row[j + 1] = Fraction(-1)
                    if mid[j] <= mid[j + 1]:
                        C.append(row)
                        d.append(Fraction(0))
            for _ in range(3):
                row = [Fraction(rng.randint(-3, 4)) for _ in range(n)]
                lhs_mid = sum(row[j] * mid[j] for j in range(n))
                slack = Fraction(rng.randint(0, 8))
                C.append(row)
                d.append(lhs_mid + slack)

            a = [Fraction(rng.randint(0, 30)) for _ in range(n)]
            b = [Fraction(rng.randint(1, 20)) for _ in range(n)]
            alpha = Fraction(rng.randint(-5, 10)) if trial % 3 == 0 else Fraction(0)
            beta = Fraction(rng.randint(0, 5))

            res_max = solve_polytope_extremum(solver, True, a, b, C, d, alpha=alpha, beta=beta)
            res_min = solve_polytope_extremum(solver, False, a, b, C, d, alpha=alpha, beta=beta)
            self.assertTrue(res_max["primal_dual_verified"])
            self.assertTrue(res_min["primal_dual_verified"])
            r_max = Fraction(res_max["ratio"])
            r_min = Fraction(res_min["ratio"])
            self.assertLessEqual(r_min, r_max)

            # Check feasible midpoint lies inside [r_min, r_max]
            r_mid = (sum(a[j] * mid[j] for j in range(n)) + alpha) / (
                sum(b[j] * mid[j] for j in range(n)) + beta
            )
            self.assertLessEqual(r_min, r_mid)
            self.assertLessEqual(r_mid, r_max)

            # Random feasible convex combinations of (mid, w_min, w_max) must lie in [r_min, r_max]
            w_min = [Fraction(x) for x in res_min["weights"]]
            w_max = [Fraction(x) for x in res_max["weights"]]
            t1 = Fraction(rng.randint(1, 5), 10)
            t2 = Fraction(rng.randint(1, 4), 10)
            t0 = 1 - t1 - t2
            w_mix = [t0 * mid[j] + t1 * w_min[j] + t2 * w_max[j] for j in range(n)]
            r_mix = (sum(a[j] * w_mix[j] for j in range(n)) + alpha) / (
                sum(b[j] * w_mix[j] for j in range(n)) + beta
            )
            self.assertLessEqual(r_min, r_mix)
            self.assertLessEqual(r_mix, r_max)

    def test_thermodynamic_polytope_tighter_than_unconstrained_box_and_hull_quasilinearity(self) -> None:
        solver = self._solver()
        cand = [{
            "duration_ns": 2_000_000,
            "Ir": 12_000_000,
            "Dr": 4_000_000,
            "Dw": 1_500_000,
            "I1mr": 200,
            "D1mr": 800,
            "D1mw": 300,
            "ILmr": 10,
            "DLmr": 100,
            "DLmw": 50,
            "Bc": 2_000_000,
            "Bi": 50_000,
            "Bcm": 5_000,
            "Bim": 200,
        }]
        base = [{
            "duration_ns": 5_000_000,
            "Ir": 30_000_000,
            "Dr": 10_000_000,
            "Dw": 4_000_000,
            "I1mr": 1_000,
            "D1mr": 3_000,
            "D1mw": 1_200,
            "ILmr": 100,
            "DLmr": 1_500,
            "DLmw": 600,
            "Bc": 6_000_000,
            "Bi": 200_000,
            "Bcm": 25_000,
            "Bim": 2_000,
        }]

        box_7nm = exact_dominance_interval(solver, "desktop-7nm-e3", cand, base)
        poly_7nm = exact_polytope_dominance(solver, "desktop-7nm-thermo-e3", cand, base)
        self.assertEqual(poly_7nm["schema"], "shorthand.pace.polytope_dominance.v1")
        self.assertEqual(poly_7nm["evidence_class"], "E3")
        self.assertFalse(poly_7nm["physical_energy_measured"])
        self.assertFalse(poly_7nm["claim_authorized"])
        self.assertTrue(poly_7nm["strict_polytope_dominance"])
        self.assertEqual(Fraction(poly_7nm["max_ratio_exact"]), Fraction(box_7nm["max_ratio_exact"]))

        hull = exact_polytope_dominance(solver, DEFAULT_THERMODYNAMIC_HULL, cand, base)
        self.assertTrue(hull["strict_polytope_dominance"])

        # Verify quasilinearity on the convex hull conv(desktop-7nm U server-22nm)
        w1 = [Fraction(x) for x in hull["per_family_certificates"]["desktop-7nm-thermo-e3"]["max_certificate"]["weights"]]
        w2 = [Fraction(x) for x in hull["per_family_certificates"]["server-22nm-thermo-e3"]["max_certificate"]["weights"]]
        theta = Fraction(3, 7)
        w_hull = [theta * a + (1 - theta) * b for a, b in zip(w1, w2)]
        u_lo, u_hi = Fraction(19, 20), Fraction(21, 20)
        num_mix = sum(Fraction(cand[0][f]) * u_hi * w_hull[j] for j, f in enumerate(FEATURES))
        den_mix = sum(Fraction(base[0][f]) * u_lo * w_hull[j] for j, f in enumerate(FEATURES))
        mix_ratio = num_mix / den_mix
        self.assertLessEqual(mix_ratio, Fraction(hull["max_ratio_exact"]))

    def test_polytope_rejects_infeasible_or_negative_denominator(self) -> None:
        solver = self._solver()
        # Infeasible: w0 >= 5 and w0 <= 3
        with self.assertRaises(ValueError):
            solve_polytope_extremum(
                solver,
                True,
                [Fraction(1), Fraction(1)],
                [Fraction(1), Fraction(1)],
                [[Fraction(1), Fraction(0)], [Fraction(-1), Fraction(0)]],
                [Fraction(3), Fraction(-5)],
            )
        # Negative denominator weight
        with self.assertRaises(ValueError):
            solve_polytope_extremum(
                solver,
                True,
                [Fraction(1), Fraction(1)],
                [Fraction(-1), Fraction(1)],
                [[Fraction(1), Fraction(0)]],
                [Fraction(3)],
            )


class PaceCalibrationAndMicrokernelTests(unittest.TestCase):
    def test_pava_projection_exact_on_weighted_violations(self) -> None:
        feats = ("duration_ns", "Ir", "I1mr", "ILmr")
        chains = (("Ir", "I1mr", "ILmr"),)
        # Violation: Ir=100 > I1mr=20 > ILmr=10 -> must pool to (130/3)
        proj = project_monotone_nonnegative([5.0, 100.0, 20.0, 10.0], chains=chains, features=feats)
        self.assertAlmostEqual(proj[0], 5.0)
        self.assertAlmostEqual(proj[1], 130.0 / 3.0, places=9)
        self.assertAlmostEqual(proj[2], 130.0 / 3.0, places=9)
        self.assertAlmostEqual(proj[3], 130.0 / 3.0, places=9)

        # Negative prefix clamps to 0.0 without perturbing strictly higher block
        proj2 = project_monotone_nonnegative([-4.0, -5.0, 2.0, 10.0], chains=chains, features=feats)
        self.assertAlmostEqual(proj2[0], 0.0)
        self.assertAlmostEqual(proj2[1], 0.0)
        self.assertAlmostEqual(proj2[2], 2.0)
        self.assertAlmostEqual(proj2[3], 10.0)

    def test_thermodynamic_nnls_orthogonal_recovery_and_kkt_residual(self) -> None:
        feats = ("duration_ns", "Ir", "I1mr", "ILmr")
        chains = (("Ir", "I1mr", "ILmr"),)
        true_w = [8000.0, 20.0, 200.0, 3000.0]
        rng = random.Random(99)

        # Orthogonal basis blocks spanning orders of magnitude in scale
        X: list[list[float]] = []
        y: list[float] = []
        basis_profiles = [
            (2.0e6, 1.0e5, 10.0, 1.0),    # idle-like
            (1.0e6, 5.0e7, 50.0, 2.0),    # alu-like
            (1.5e6, 2.0e6, 8.0e5, 20.0),  # l1/l2-miss-like
            (3.0e6, 1.0e6, 5.0e5, 2.0e5), # dram-like
        ]
        for _ in range(8):
            for base_row in basis_profiles:
                scale = rng.uniform(0.7, 1.4)
                row = [v * scale for v in base_row]
                e = sum(a * b for a, b in zip(row, true_w))
                X.append(row)
                y.append(e)

        res = fit_thermodynamic_nnls(X, y, features=feats, chains=chains, l2=0.0)
        self.assertTrue(res["thermodynamic_valid"])
        self.assertLess(res["kkt_residual"], 1e-8)
        self.assertLess(res["condition_number"], 20.0)
        for name, target in zip(feats, true_w):
            rel_err = abs(res["weights"][name] - target) / target
            self.assertLess(rel_err, 1e-4, msg=f"recovered weight error too high for {name}")

    def test_split_conformal_coverage_and_voltage_scaling(self) -> None:
        feats = ("duration_ns", "Ir", "I1mr", "ILmr")
        true_w = [7000.0, 22.0, 220.0, 3200.0]
        rng = random.Random(12345)

        def draw(v_ratio: float | None = None):
            vr = v_ratio if v_ratio is not None else rng.uniform(0.85, 1.15)
            obs = {
                "duration_ns": rng.uniform(1e6, 8e6),
                "Ir": rng.uniform(5e6, 5e7),
                "I1mr": rng.uniform(1e4, 4e5),
                "ILmr": rng.uniform(500.0, 5e4),
            }
            obs = {k: round(v) for k, v in obs.items()}
            v2 = vr * vr
            clean = true_w[0] * obs["duration_ns"] + v2 * (
                true_w[1] * obs["Ir"] + true_w[2] * obs["I1mr"] + true_w[3] * obs["ILmr"]
            )
            noisy = max(0.0, clean * (1.0 + rng.gauss(0.0, 0.025)))
            return obs, noisy, vr

        train = [draw() for _ in range(60)]
        calib = [draw() for _ in range(120)]
        model = fit_conformal_pace(train, calib, features=feats, alpha=0.05)
        self.assertEqual(model["evidence_class"], "E3")
        self.assertFalse(model["physical_energy_measured"])
        self.assertFalse(model["claim_authorized"])
        self.assertLessEqual(model["weights"]["Ir"], model["weights"]["I1mr"])
        self.assertLessEqual(model["weights"]["I1mr"], model["weights"]["ILmr"])

        # Nominal 95% coverage across 400 held-out exchangeable draws -> require >= 93%
        covered = 0
        n_test = 400
        for _ in range(n_test):
            obs, y_true, vr = draw()
            est, lo, hi = predict_conformal_pace(model, obs, voltage_ratio=vr)
            self.assertLessEqual(lo, est)
            self.assertLessEqual(est, hi)
            if lo <= y_true <= hi:
                covered += 1
        self.assertGreaterEqual(covered, 372)  # 93% empirical check on 95% nominal

    def test_microkernels_compile_and_execute_all_basis_arms(self) -> None:
        src = HERE / "microkernels.c"
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "microkernels"
            subprocess.run(
                ["cc", "-std=c11", "-O3", "-Wall", "-Wextra", "-Werror", str(src), "-o", str(exe)],
                check=True,
            )
            iters = {
                "idle": "2000",
                "alu_reg": "20000",
                "l1_hit": "20000",
                "l2_hit": "20000",
                "llc_hit": "20000",
                "dram_stream": "20000",
                "branch_miss": "20000",
            }
            for kernel, count in iters.items():
                proc = subprocess.run([str(exe), kernel, count], check=True, text=True, capture_output=True)
                data = json.loads(proc.stdout.strip())
                self.assertEqual(data["kernel"], kernel)
                self.assertGreater(data["elapsed_ns"], 0)
                if kernel != "idle":
                    self.assertGreater(data["checksum"], 0)


class PaceAbbaProtocolTests(unittest.TestCase):
    def test_abba_cancels_20pct_linear_thermal_drift(self) -> None:
        true_a = 100.0
        true_b = 125.0  # true ratio A / B = 0.8000
        # Inject strong +20% linear thermal drift factor (1 + delta * k) within each 4-sample block (k=0,1,2,3)
        delta = 0.20 / 3.0
        aa_blocks = []
        cmp_blocks = []
        for b_idx in range(10):
            block_scale = 1.0 + 0.015 * b_idx
            aa_blocks.append((
                true_a * block_scale * (1.0 + 0.0 * delta),
                true_a * block_scale * (1.0 + 1.0 * delta),
                true_a * block_scale * (1.0 + 2.0 * delta),
                true_a * block_scale * (1.0 + 3.0 * delta),
            ))
            if b_idx % 2 == 0:
                cmp_blocks.append({
                    "pattern": "ABBA",
                    "samples": [
                        true_a * block_scale * (1.0 + 0.0 * delta),
                        true_b * block_scale * (1.0 + 1.0 * delta),
                        true_b * block_scale * (1.0 + 2.0 * delta),
                        true_a * block_scale * (1.0 + 3.0 * delta),
                    ],
                })
            else:
                cmp_blocks.append({
                    "pattern": "BAAB",
                    "samples": [
                        true_b * block_scale * (1.0 + 0.0 * delta),
                        true_a * block_scale * (1.0 + 1.0 * delta),
                        true_a * block_scale * (1.0 + 2.0 * delta),
                        true_b * block_scale * (1.0 + 3.0 * delta),
                    ],
                })

        res = evaluate_abba_campaign(aa_blocks, cmp_blocks, aa_tolerance=0.02, thermal_drift_c_per_min=0.2)
        self.assertEqual(res["status"], "verified_measurements_only")
        self.assertTrue(res["null_control_passed"])
        self.assertTrue(res["thermal_stable"])
        self.assertFalse(res["claim_authorized"])
        self.assertLess(abs(res["pooled_ratio"] - 0.80), 1e-6)
        self.assertTrue(res["strict_ci_below_one"])

        # Also verify exact additive linear leakage drift cancellation on mean_paired_diff (A - B = -25.0)
        slope_add = 20.0 / 3.0
        add_aa = []
        add_cmp = []
        for b_idx in range(10):
            base_off = 1.5 * b_idx
            add_aa.append((
                true_a + base_off + 0.0 * slope_add,
                true_a + base_off + 1.0 * slope_add,
                true_a + base_off + 2.0 * slope_add,
                true_a + base_off + 3.0 * slope_add,
            ))
            if b_idx % 2 == 0:
                add_cmp.append({
                    "pattern": "ABBA",
                    "samples": [
                        true_a + base_off + 0.0 * slope_add,
                        true_b + base_off + 1.0 * slope_add,
                        true_b + base_off + 2.0 * slope_add,
                        true_a + base_off + 3.0 * slope_add,
                    ],
                })
            else:
                add_cmp.append({
                    "pattern": "BAAB",
                    "samples": [
                        true_b + base_off + 0.0 * slope_add,
                        true_a + base_off + 1.0 * slope_add,
                        true_a + base_off + 2.0 * slope_add,
                        true_b + base_off + 3.0 * slope_add,
                    ],
                })
        res_add = evaluate_abba_campaign(add_aa, add_cmp, aa_tolerance=0.02, thermal_drift_c_per_min=0.2)
        self.assertLess(abs(res_add["mean_paired_diff"] - (-25.0)), 1e-9)

    def test_aa_null_control_and_thermal_drift_reject_fail_closed(self) -> None:
        # AA deviation > 2% (3.5%) must fail closed
        bad_aa = [(100.0, 103.5), (100.0, 103.5)]
        cmp_blocks = [{"pattern": "ABBA", "samples": [80.0, 100.0, 100.0, 80.0]}]
        rej = evaluate_abba_campaign(bad_aa, cmp_blocks, aa_tolerance=0.02, thermal_drift_c_per_min=0.1)
        self.assertEqual(rej["status"], "rejected_null_control")
        self.assertFalse(rej["null_control_passed"])
        self.assertFalse(rej["claim_authorized"])

        # Thermal instability > 0.5 C/min must fail closed
        good_aa = [(100.0, 100.2, 100.2, 100.0)]
        rej_th = evaluate_abba_campaign(good_aa, cmp_blocks, thermal_drift_c_per_min=0.75)
        self.assertEqual(rej_th["status"], "rejected_thermal_drift")
        self.assertFalse(rej_th["thermal_stable"])
        self.assertFalse(rej_th["claim_authorized"])


if __name__ == "__main__":
    unittest.main()
