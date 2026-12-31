#!/usr/bin/env python3
"""Verification tests for the three non-Optdigits standard AI workload families."""

from __future__ import annotations

import os
import platform
import shlex
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE.parent))

from workloads import (
    EXTRA_WORKLOAD_FAMILIES,
    QUALITY_FLOORS,
    cpp_source,
    fixture,
    short_source,
    verify_quality,
)

IS_WINDOWS = platform.system() == "Windows" or platform.system().startswith(("MINGW", "MSYS", "CYGWIN"))
EXE_SUFFIX = ".exe" if IS_WINDOWS else ""


def _find_compiler() -> Path:
    env_bin = os.environ.get("SHORTHAND_COMPILER_BIN")
    if env_bin and Path(env_bin).is_file():
        return Path(env_bin).resolve()
    for candidate in (
        ROOT / ("build/short_hand" + EXE_SUFFIX),
        ROOT / ("build-mlir-source/short_hand" + EXE_SUFFIX),
    ):
        if candidate.is_file():
            return candidate
    raise FileNotFoundError("no built short_hand compiler binary found")


class MultiFamilyWorkloadsTest(unittest.TestCase):
    def test_three_families_compile_match_cpp_and_pass_quality_floors(self) -> None:
        compiler = _find_compiler()
        cxx_cmd = shlex.split(os.environ.get("CXX", "clang++" if IS_WINDOWS else "g++"))
        compile_env = dict(os.environ)
        if IS_WINDOWS and "SHORTHAND_NATIVE_LINKER" not in compile_env:
            compile_env["SHORTHAND_NATIVE_LINKER"] = cxx_cmd[0]
        with tempfile.TemporaryDirectory(prefix="sh-workloads-") as tmp:
            work = Path(tmp)
            for family in EXTRA_WORKLOAD_FAMILIES:
                fdir = work / family
                spec, data, expected_out, quality = fixture(fdir, family, passes=2)
                self.assertEqual(spec["id"], family)
                for k, floor in QUALITY_FLOORS[family].items():
                    self.assertGreaterEqual(quality[k], floor, f"{family}.{k}")

                # Compile and execute ShortHand native binary.
                sh_src = fdir / f"{family}.short"
                sh_src.write_text(short_source(family), encoding="utf-8")
                sh_compile = subprocess.run(
                    [str(compiler), str(sh_src), "compile-native"],
                    cwd=fdir,
                    env=compile_env,
                    capture_output=True,
                    text=True,
                    timeout=60,
                    check=False,
                )
                if sh_compile.returncode != 0:
                    self.fail(
                        f"{family} compile-native failed (rc={sh_compile.returncode}):\n"
                        f"stdout:\n{sh_compile.stdout[-2000:]}\n"
                        f"stderr:\n{sh_compile.stderr[-2000:]}"
                    )
                sh_exe = fdir / (family + EXE_SUFFIX)
                sh_out = subprocess.check_output([str(sh_exe)], input=data, timeout=60)
                if IS_WINDOWS:
                    sh_out = sh_out.replace(b"\r\n", b"\n")
                verify_quality(family, sh_out, expected_out, quality)

                # Compile and execute strict C++17 baseline (-O3 -fno-math-errno -ffp-contract=off).
                cpp_file = fdir / f"{family}.cpp"
                cpp_file.write_text(cpp_source(family), encoding="utf-8")
                cpp_exe = fdir / (f"{family}_cpp17" + EXE_SUFFIX)
                cpp_compile = subprocess.run(
                    [*cxx_cmd, "-std=c++17", "-O3", "-fno-math-errno", "-ffp-contract=off", str(cpp_file), "-o", str(cpp_exe)],
                    capture_output=True,
                    text=True,
                    timeout=60,
                    check=False,
                )
                if cpp_compile.returncode != 0:
                    self.fail(
                        f"{family} {cxx_cmd[0]} compile failed (rc={cpp_compile.returncode}):\n"
                        f"stdout:\n{cpp_compile.stdout[-2000:]}\n"
                        f"stderr:\n{cpp_compile.stderr[-2000:]}"
                    )
                cpp_out = subprocess.check_output([str(cpp_exe)], input=data, timeout=60)
                if IS_WINDOWS:
                    cpp_out = cpp_out.replace(b"\r\n", b"\n")
                verify_quality(family, cpp_out, expected_out, quality)

                # Quality gate fails closed on corrupted predictions.
                with self.assertRaises(AssertionError):
                    verify_quality(family, b"0\n", expected_out, quality)

    def test_numpy_vector_retrieval_parity_if_available(self) -> None:
        try:
            import numpy as np  # type: ignore
        except ImportError:
            self.skipTest("numpy not installed in active interpreter")
        with tempfile.TemporaryDirectory(prefix="sh-np-vr-") as tmp:
            _, data, expected_out, quality = fixture(Path(tmp), "vector_retrieval", passes=1)
            toks = data.decode().split()[1:]
            arr = np.array([float(x) for x in toks], dtype=np.float64)
            corpus = arr[: 1024 * 32].reshape(1024, 32)
            queries = arr[1024 * 32 :].reshape(128, 32)
            scores = queries @ corpus.T
            top5_rows = [np.argsort(-scores[i], kind="mergesort")[:5].tolist() for i in range(128)]
            expected_rows = [[int(x) for x in line.split()] for line in expected_out.decode().splitlines()[:-1]]
            self.assertEqual(top5_rows, expected_rows)
            self.assertGreaterEqual(quality["recall_at_5"], 0.99)

    def test_tampered_quality_fails_floor(self) -> None:
        with self.assertRaises(AssertionError):
            verify_quality("signal_cnn1d", b"ok", b"ok", {"accuracy": 0.50, "macro_f1": 0.50})


if __name__ == "__main__":
    unittest.main()
