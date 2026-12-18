"""Unit and integration tests for physics_bench (E3 physical bounds, conformal calibration, llvm-mca, matched C/C++)."""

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

from physics_bench.mca import analyze_asm, extract_function_asm_from_s, find_llvm_mca
from physics_bench.models import (
    FEATURES,
    energy_pj_bounds,
    exact_dominance_interval,
    fit_conformal_e3,
    predict_conformal_e3,
)
from physics_bench.study import (
    compile_matched_arms,
    fit_marginal_slope,
    format_sweep_markdown,
    run_comparative_sweep,
    run_verified_timings,
)
from source_workload import prepare
from wall_meter.workload import oracle


class PhysicsModelsTests(unittest.TestCase):
    def test_energy_pj_bounds_includes_static_and_dynamic(self) -> None:
        obs = {
            **dict.fromkeys(FEATURES, 0),
            "duration_ns": 1_000_000,  # 1 ms -> 4..12 mJ = 4e9..1.2e10 pJ static
            "Ir": 1_000_000,
            "DLmr": 1_000,
        }
        lo, hi = energy_pj_bounds(obs, "desktop-7nm-e3")
        self.assertGreater(lo, 0)
        self.assertGreater(hi, lo)
        with self.assertRaises(ValueError):
            energy_pj_bounds({"Ir": -1}, "desktop-7nm-e3")

    def test_exact_dominance_with_gmp_solver(self) -> None:
        solver = os.environ.get("VEDA_SOLVER")
        if not solver or not Path(solver).is_file():
            self.skipTest("VEDA_SOLVER not configured")

        cand = [{**dict.fromkeys(FEATURES, 0), "duration_ns": 2_000_000, "Ir": 10_000_000, "Dr": 3_000_000, "DLmr": 500}]
        base = [{**dict.fromkeys(FEATURES, 0), "duration_ns": 5_000_000, "Ir": 25_000_000, "Dr": 8_000_000, "DLmr": 4_000}]
        res = exact_dominance_interval(solver, "desktop-7nm-e3", cand, base)
        self.assertEqual(res["evidence_class"], "E3")
        self.assertFalse(res["physical_energy_measured"])
        self.assertFalse(res["claim_authorized"])
        self.assertTrue(res["strict_e3_dominance"])
        self.assertLess(Fraction(res["max_ratio_exact"]), 1)

        # If candidate has higher duration_ns, static power defeats dominance
        slower_cand = [{**dict.fromkeys(FEATURES, 0), "duration_ns": 20_000_000, "Ir": 10_000_000, "Dr": 3_000_000, "DLmr": 500}]
        res2 = exact_dominance_interval(solver, "server-22nm-e3", slower_cand, base)
        self.assertFalse(res2["strict_e3_dominance"])
        self.assertGreaterEqual(Fraction(res2["max_ratio_exact"]), 1)

    def test_split_conformal_e3_coverage_and_validation(self) -> None:
        rng = random.Random(42)

        def make_row() -> tuple[dict[str, float], float]:
            dur = rng.uniform(1e6, 1e7)
            ir = rng.uniform(1e6, 5e7)
            dlmr = rng.uniform(100.0, 2e4)
            obs = {"duration_ns": round(dur), "Ir": round(ir), "DLmr": round(dlmr)}
            # True synthetic energy (pJ) with bounded noise
            true_pj = 8000.0 * dur + 20.0 * ir + 3000.0 * dlmr + rng.uniform(-5e7, 5e7)
            return obs, max(0.0, true_pj)

        train = [make_row() for _ in range(30)]
        calib = [make_row() for _ in range(25)]
        model = fit_conformal_e3(train, calib, features=("duration_ns", "Ir", "DLmr"), alpha=0.10)
        self.assertEqual(model["evidence_class"], "E3")
        self.assertFalse(model["physical_energy_measured"])
        self.assertFalse(model["claim_authorized"])

        covered = 0
        for _ in range(50):
            obs, target = make_row()
            est, lo, hi = predict_conformal_e3(model, obs)
            self.assertLessEqual(lo, est)
            self.assertLessEqual(est, hi)
            if lo <= target <= hi:
                covered += 1
        self.assertGreaterEqual(covered, 40)  # >= 80% on 50 draws for 90% nominal

        with self.assertRaises(ValueError):
            fit_conformal_e3(train[:3], calib)
        with self.assertRaises(ValueError):
            fit_conformal_e3(train + [({"Ir": 1.0}, -5.0)], calib)


class McaAndMatchedBenchmarkTests(unittest.TestCase):
    def test_llvm_mca_on_compiled_kernel(self) -> None:
        if not find_llvm_mca():
            self.skipTest("llvm-mca not installed")
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / "kernel.c"
            asm = Path(tmp) / "kernel.s"
            src.write_text(
                "double dot64(const double *a, const double *b) {\n"
                "  double s = 0.0;\n"
                "  for (int i = 0; i < 64; ++i) s += a[i] * b[i];\n"
                "  return s;\n"
                "}\n",
                encoding="utf-8",
            )
            subprocess.run(["clang", "-O3", "-march=x86-64-v3", "-S", str(src), "-o", str(asm)], check=True)
            fn_asm = extract_function_asm_from_s(asm, "dot64")
            metrics = analyze_asm(fn_asm, mcpu="x86-64-v3", iterations=50)
            self.assertGreater(metrics["total_cycles"], 0)
            self.assertGreater(metrics["total_uops"], 0)
            self.assertGreater(metrics["ipc"], 0.0)
            self.assertGreater(metrics["block_rthroughput"], 0.0)

    def test_matched_c11_cpp17_oracle_parity_and_marginal_slope(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            prepare(root / "p1", 1)
            prepare(root / "p5", 5)
            model = json.loads((root / "p1" / "model.json").read_text(encoding="utf-8"))
            stdin1 = (root / "p1" / "input.txt").read_bytes()
            stdin5 = (root / "p5" / "input.txt").read_bytes()
            exp1 = oracle(root / "p1")[1]
            exp5 = oracle(root / "p5")[1]

            compiler = os.environ.get("SHORTHAND_COMPILER")
            arms1 = compile_matched_arms(root / "bin1", model, 1, compiler)
            arms5 = compile_matched_arms(root / "bin5", model, 5, compiler)

            self.assertIn("c11_transposed_fma_clang", arms1)
            self.assertIn("cpp17_transposed_fma_clang", arms1)

            res1 = run_verified_timings(arms1, stdin1, exp1, repeats=2)
            res5 = run_verified_timings(arms5, stdin5, exp5, repeats=2)

            for arm in arms1:
                self.assertIn(arm, res1)
                self.assertIn(arm, res5)
                slope = fit_marginal_slope([(1, res1[arm]["median_ms"]), (5, res5[arm]["median_ms"])])
                self.assertGreater(slope["intercept_startup_io"], -1.0)
                self.assertIn("slope_per_pass", slope)

    def test_multi_pass_dominance_crossover_across_families(self) -> None:
        solver = os.environ.get("VEDA_SOLVER")
        if not solver or not Path(solver).is_file():
            self.skipTest("VEDA_SOLVER not configured")

        # Synthetic startup advantage (1 pass) that reverses at p=20, 50 due to higher per-pass slope.
        ratios_by_pass = {}
        for p in (1, 5, 20, 50):
            cand = [{**dict.fromkeys(FEATURES, 0), "duration_ns": int((7.8 + 1.50 * p) * 1e6), "Ir": 18_000_000 + 8_000_000 * p, "DLmr": 20_000 + 200 * p}]
            base = [{**dict.fromkeys(FEATURES, 0), "duration_ns": int((9.5 + 1.15 * p) * 1e6), "Ir": 35_000_000 + 6_500_000 * p, "DLmr": 20_000 + 180 * p}]
            ratios_by_pass[p] = {
                fam: exact_dominance_interval(solver, fam, cand, base)
                for fam in ("desktop-7nm-e3", "server-22nm-e3")
            }

        for fam in ("desktop-7nm-e3", "server-22nm-e3"):
            self.assertTrue(ratios_by_pass[1][fam]["strict_e3_dominance"])
            self.assertFalse(ratios_by_pass[50][fam]["strict_e3_dominance"])
            self.assertGreater(ratios_by_pass[50][fam]["max_ratio"], 1.0)

    def test_comparative_sweep_and_markdown_report(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report = run_comparative_sweep(
                Path(tmp),
                passes=[1, 5],
                repeats=1,
                compiler_bin=os.environ.get("SHORTHAND_COMPILER"),
                solver_exe=os.environ.get("VEDA_SOLVER"),
                with_cachegrind=False,
                with_mca=bool(find_llvm_mca()),
            )
            self.assertEqual(report["schema"], "shorthand.physics_bench.comparative_sweep.v1")
            self.assertEqual(report["evidence_class"], "E3")
            self.assertFalse(report["physical_energy_measured"])
            self.assertFalse(report["claim_authorized"])
            self.assertIn("c11_clang", report["marginal_slope_ms"])
            self.assertIn("cpp17_clang", report["marginal_slope_ms"])
            self.assertIn("c11_transposed_fma_clang", report["marginal_slope_ms"])
            self.assertIn("cpp17_transposed_fma_clang", report["marginal_slope_ms"])
            self.assertIn("pace_polytope_dominance_by_pass", report)

            report["pace_polytope_dominance_by_pass"] = {
                5: {
                    "c11_transposed_fma_clang": {
                        "min_ratio": 0.85,
                        "max_ratio": 0.95,
                        "primal_dual_verified": True,
                        "strict_polytope_dominance": True,
                    }
                }
            }
            md = format_sweep_markdown(report)
            self.assertIn("Marginal-Slope Timing Decomposition", md)
            self.assertIn("c11_transposed_fma_clang", md)
            self.assertIn("Multi-SKU Certified PACE Thermodynamic Polytope Dominance", md)

    def test_mlp_workload_benchmark_and_pace_polytope(self) -> None:
        from pace.polytope import DEFAULT_THERMODYNAMIC_HULL, exact_polytope_dominance
        from physics_bench.study import run_mlp_workload_benchmark

        with tempfile.TemporaryDirectory() as tmp:
            mlp_report = run_mlp_workload_benchmark(
                Path(tmp),
                passes=2,
                repeats=1,
                compiler_bin=os.environ.get("SHORTHAND_COMPILER"),
            )
            self.assertEqual(mlp_report["schema"], "shorthand.physics_bench.mlp.v1")
            self.assertEqual(mlp_report["evidence_class"], "E3")
            self.assertFalse(mlp_report["physical_energy_measured"])
            self.assertFalse(mlp_report["claim_authorized"])
            self.assertIn("c11_clang", mlp_report["arms"])
            self.assertIn("c11_transposed_fma_clang", mlp_report["arms"])
            if os.environ.get("SHORTHAND_COMPILER"):
                self.assertIn("shorthand", mlp_report["arms"])

            solver = os.environ.get("VEDA_SOLVER")
            if solver and Path(solver).is_file():
                base_ev = {
                    "Ir": 1000,
                    "Dr": 500,
                    "Dw": 200,
                    "I1mr": 2,
                    "D1mr": 10,
                    "D1mw": 5,
                    "ILmr": 1,
                    "DLmr": 2,
                    "DLmw": 1,
                    "Bc": 100,
                    "Bcm": 5,
                    "Bi": 0,
                    "Bim": 0,
                    "duration_ns": 1000,
                }
                cand_ev = {k: (v // 2 if k != "Bi" and k != "Bim" else v) for k, v in base_ev.items()}
                dom = exact_polytope_dominance(solver, DEFAULT_THERMODYNAMIC_HULL, [cand_ev], [base_ev])
                self.assertTrue(dom["primal_dual_verified"])
                self.assertTrue(dom["strict_polytope_dominance"])
                self.assertGreater(dom["min_ratio"], 0.4)
                self.assertLessEqual(dom["min_ratio"], 0.5)
                self.assertGreaterEqual(dom["max_ratio"], 0.5)
                self.assertLess(dom["max_ratio"], 1.0)


if __name__ == "__main__":
    unittest.main()
