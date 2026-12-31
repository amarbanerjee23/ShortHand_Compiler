#!/usr/bin/env python3
"""Deterministic 60-seed differential AST fuzzer across Interpreter, lli, and -O3 native."""

from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT_DIR = Path(__file__).resolve().parents[2]
FUZZ_CASES = 60


def find_compiler() -> Path:
    env_bin = os.environ.get("SHORTHAND_BIN") or os.environ.get("SHORTHAND_COMPILER")
    if env_bin:
        return Path(env_bin)
    candidates = [
        ROOT_DIR / "build" / ("short_hand.exe" if sys.platform.startswith("win") else "short_hand"),
        ROOT_DIR / "build-ci" / ("short_hand.exe" if sys.platform.startswith("win") else "short_hand"),
    ]
    for c in candidates:
        if c.is_file():
            return c
    raise FileNotFoundError("Could not locate short_hand binary; set SHORTHAND_BIN.")


def find_runtime_lib(compiler_bin: Path) -> Path | None:
    env_lib = os.environ.get("SHORTHAND_RUNTIME_LIB")
    if env_lib and Path(env_lib).is_file():
        return Path(env_lib)
    for parent in [compiler_bin.parent, ROOT_DIR / "build"]:
        for name in ("libshorthand_runtime.a", "shorthand_runtime.lib"):
            cand = parent / name
            if cand.is_file():
                return cand
    return None


def find_lli() -> str | None:
    found = shutil.which("lli")
    if found:
        return found
    for cand in (
        "/usr/lib/llvm-18/bin/lli",
        "/opt/homebrew/opt/llvm/bin/lli",
        "/usr/local/opt/llvm/bin/lli",
    ):
        if Path(cand).is_file():
            return cand
    return None


def generate_random_program(seed: int) -> str:
    """Generate a deterministic, UB-free, type-safe ShortHand program."""
    rng = random.Random(20261215 + seed)
    bucket = seed % 4

    if bucket == 0:
        # Bucket 0: Integer expressions, nested loops, branches, break/continue, bounded arrays
        n_iters = rng.randint(5, 11)
        arr_sz = 12
        lines = [
            f"int i, j, acc, tmp, step_s, flag_cnt, arr[{arr_sz}];",
            "bool b;",
            f"loop i = 0, 1, {arr_sz} {{ arr[i] = {rng.randint(-15, 25)} + i * {rng.randint(1, 4)}; }}",
            f"acc = {rng.randint(-20, 20)}; flag_cnt = 0; step_s = 0;",
            f"loop i = 0, 1, {n_iters} {{",
        ]
        for k in range(3):
            op = rng.choice(["+", "-", "*"])
            c1 = rng.randint(-12, 12)
            div = rng.randint(2, 7)
            idx_expr = f"(i * {rng.randint(1, 5)} + {rng.randint(0, 7)}) % {arr_sz}"
            rhs = f"(arr[{idx_expr}] {op} {c1})"
            if k == 1:
                rhs = f"({rhs} / {div}) + ({rhs} % {div})"
            lines.append(f"  tmp = {rhs};")
            lines.append(f"  b = (tmp > {rng.randint(-10, 10)}) && (i != {rng.randint(0, 15)});")
            lines.append("  if b { flag_cnt = flag_cnt + 1; acc = acc + tmp; } else { acc = acc - tmp; }")
            lines.append(f"  arr[({idx_expr})] = arr[({idx_expr})] + tmp % 5;")
        lines.extend([
            "  loop j = 4, -1, 0 {",
            "    if j == 2 { continue; }",
            "    if j == 0 && (i % 3 == 1) { break; }",
            "    step_s = step_s + j * 2 + arr[j];",
            "  }",
            "}",
            'print "b0", acc, flag_cnt, step_s, arr[0], arr[5], arr[11];',
        ])
        return "\n".join(lines) + "\n"

    if bucket == 1:
        # Bucket 1: Shared globals + user functions + main-only localized arrays + mixed buffered printing
        arr_sz = 10
        dyn_n = rng.randint(4, 8)
        mul_c = rng.randint(2, 5)
        bias_f = rng.choice([-1.25, -0.5, 0.25, 0.75, 1.5])
        lines = [
            f"int i, g_sum, m_scalar, m_arr[{arr_sz}], g_arr[6];",
            f"double f_acc, dstep, f_shared[4], m_farr[{arr_sz}];",
            "bool ok;",
            "def int combine(int v; double dv; int k;) {",
            "  int idx;",
            "  idx = ((k % 6) + 6) % 6;",
            "  g_sum = g_sum + v * 2;",
            "  g_arr[idx] = g_arr[idx] + v - k;",
            "  f_shared[idx % 4] = f_shared[idx % 4] + 0.125 * dv;",
            "  if v % 3 == 0 { print \"fn-hit\", idx, g_arr[idx], v > 0; }",
            "  return g_arr[idx] + g_sum;",
            "};",
            "def double step_rec(int depth;) {",
            "  if depth <= 0 { return 1.25; }",
            "  return 0.5 * step_rec(depth - 1) + 0.25;",
            "};",
            "g_sum = 7; m_scalar = 3; f_acc = 0.0; ok = true;",
            "loop i = 0, 1, 6 { g_arr[i] = i - 2; }",
            "dstep = 0.5;",
            "loop i = 0, 1, 4 { f_shared[i] = dstep; dstep = dstep + 0.25; }",
            f"dstep = {bias_f};",
            f"loop i = 0, 1, {arr_sz} {{",
            f"  m_arr[i] = ((i * {mul_c} + {rng.randint(1, 9)}) % 17) - 8;",
            "  m_farr[i] = dstep;",
            "  dstep = dstep + 0.25;",
            "  if dstep > 1.5 { dstep = -1.25; }",
            "}",
            f"loop i = 0, 1, {dyn_n} {{",
            f"  m_scalar = m_scalar + combine(m_arr[(i + {rng.randint(0, 5)}) % {arr_sz}], m_farr[i], i + 1);",
            "  f_acc = f_acc + m_farr[i] + f_shared[i % 4];",
            "  ok = (ok == false) || (m_scalar > 0);",
            "  print i, m_scalar, ok;",
            "}",
            f"f_acc = f_acc + step_rec({rng.randint(2, 5)});",
            'print "b1", m_scalar, g_sum, f_acc, ok, m_arr[0], m_arr[9], g_arr[0], f_shared[3];',
        ]
        return "\n".join(lines) + "\n"

    if bucket == 2:
        # Bucket 2: Constant-packed row-major & col-major SIMD unroll-and-jam reductions
        m = rng.choice([2, 3, 4, 5, 6, 7, 9, 13, 17])
        k = rng.choice([3, 4, 6, 8, 11])
        layout_row = rng.choice([True, False])
        use_relu = rng.choice([True, False])
        dyadic = [-1.0, -0.75, -0.5, -0.25, 0.0, 0.125, 0.25, 0.5, 0.75, 1.0]

        lines = [
            "int c, i, best;",
            "double acc, maximum;",
            f"double w[{m * k}], b[{m}], x[{k}], out[{m}];",
        ]
        w_vals = [rng.choice(dyadic) for _ in range(m * k)]
        b_vals = [rng.choice(dyadic) for _ in range(m)]
        x_vals = [rng.choice(dyadic) for _ in range(k)]

        for idx, val in enumerate(w_vals):
            lines.append(f"w[{idx}] = {val};")
        for idx, val in enumerate(b_vals):
            lines.append(f"b[{idx}] = {val};")
        for idx, val in enumerate(x_vals):
            lines.append(f"x[{idx}] = {val};")

        idx_expr = f"c * {k} + i" if layout_row else f"i * {m} + c"
        if use_relu:
            lines.extend([
                f"loop c = 0, 1, {m} {{",
                "  acc = b[c];",
                f"  loop i = 0, 1, {k} {{ acc = acc + x[i] * w[{idx_expr}]; }}",
                "  if acc < 0.0 { acc = 0.0; }",
                "  out[c] = acc;",
                "}",
                f'print "b2-relu", {m}, {k}, c, i, acc, out[0], out[{m - 1}];',
            ])
        else:
            lines.extend([
                "best = 0; maximum = -1000000.0;",
                f"loop c = 0, 1, {m} {{",
                "  acc = b[c];",
                f"  loop i = 0, 1, {k} {{ acc = acc + x[i] * w[{idx_expr}]; }}",
                "  if acc > maximum { maximum = acc; best = c; }",
                "}",
                f'print "b2-argmax", {m}, {k}, c, i, best, acc, maximum;',
            ])
        return "\n".join(lines) + "\n"

    # Bucket 3: Dynamically written weights + two sequential reductions + buffered print stress
    m1 = rng.choice([3, 5, 8])
    m2 = rng.choice([2, 4, 6])
    k1 = rng.choice([4, 6])
    w1_start = rng.choice([-1.0, -0.75, -0.5])
    w2_start = rng.choice([-0.75, -0.5, -0.25])
    x_start = rng.choice([-1.0, -0.5, 0.0])
    lines = [
        "int c, i, r, best;",
        "double acc, maximum, step_d;",
        f"double w1[{m1 * k1}], w2[{m2 * m1}], x[{k1}], h[{m1}];",
        f"step_d = {w1_start};",
        f"loop i = 0, 1, {m1 * k1} {{ w1[i] = step_d; step_d = step_d + 0.25; if step_d > 1.0 {{ step_d = -1.0; }} }}",
        f"step_d = {w2_start};",
        f"loop i = 0, 1, {m2 * m1} {{ w2[i] = step_d; step_d = step_d + 0.25; if step_d > 0.75 {{ step_d = -0.75; }} }}",
        f"step_d = {x_start};",
        f"loop i = 0, 1, {k1} {{ x[i] = step_d; step_d = step_d + 0.5; if step_d > 1.0 {{ step_d = -1.0; }} }}",
        "loop r = 0, 1, 2 {",
        "  step_d = -0.25;",
        f"  loop c = 0, 1, {m1} {{",
        "    acc = step_d;",
        f"    loop i = 0, 1, {k1} {{ acc = acc + x[i] * w1[c * {k1} + i]; }}",
        "    if acc < 0.0 { acc = 0.0; }",
        "    h[c] = acc;",
        "    step_d = step_d + 0.125;",
        "  }",
        "  best = 0; maximum = -1000000.0;",
        f"  loop c = 0, 1, {m2} {{",
        "    acc = -0.25;",
        f"    loop i = 0, 1, {m1} {{ acc = acc + h[i] * w2[i * {m2} + c]; }}",
        "    if acc > maximum { maximum = acc; best = c; }",
        "  }",
        "  print r, best, maximum, h[0], acc;",
        "  x[0] = x[0] + 0.25;",
        "}",
    ]
    return "\n".join(lines) + "\n"


class DifferentialFuzzerTests(unittest.TestCase):
    def test_60_seeded_programs_3way_parity(self) -> None:
        compiler_bin = find_compiler()
        runtime_lib = find_runtime_lib(compiler_bin)
        lli_bin = find_lli()
        exe_suffix = ".exe" if sys.platform.startswith("win") else ""

        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)

            def check_seed(seed: int) -> tuple[int, str | None]:
                case_dir = tmp_path / f"seed_{seed:02d}"
                case_dir.mkdir(parents=True, exist_ok=True)
                src = case_dir / f"fuzz_{seed:02d}.short"
                src.write_text(generate_random_program(seed), encoding="utf-8")

                interp = subprocess.run(
                    [str(compiler_bin), str(src), "run"],
                    cwd=str(case_dir),
                    capture_output=True,
                    timeout=15,
                    check=False,
                )
                if interp.returncode != 0:
                    return seed, f"interpreter failed ({interp.returncode}): {interp.stderr.decode('utf-8', 'replace')}"

                env = os.environ.copy()
                if runtime_lib is not None:
                    env["SHORTHAND_RUNTIME_LIB"] = str(runtime_lib)
                env["SHORTHAND_OPT_LEVEL"] = "3"
                comp_nat = subprocess.run(
                    [str(compiler_bin), str(src), "compile-native"],
                    cwd=str(case_dir),
                    env=env,
                    capture_output=True,
                    timeout=30,
                    check=False,
                )
                if comp_nat.returncode != 0:
                    return seed, f"compile-native failed ({comp_nat.returncode}): {comp_nat.stderr.decode('utf-8', 'replace')}"

                nat_exe = case_dir / f"fuzz_{seed:02d}{exe_suffix}"
                nat_run = subprocess.run(
                    [str(nat_exe)],
                    cwd=str(case_dir),
                    capture_output=True,
                    timeout=15,
                    check=False,
                )
                if nat_run.returncode != 0:
                    return seed, f"native failed ({nat_run.returncode}): {nat_run.stderr.decode('utf-8', 'replace')}"
                interp_out = interp.stdout.replace(b"\r\n", b"\n")
                nat_out = nat_run.stdout.replace(b"\r\n", b"\n")
                if interp_out != nat_out:
                    return seed, f"interp != native-O3 stdout mismatch:\nINTERP:\n{interp.stdout!r}\nNATIVE:\n{nat_run.stdout!r}"

                if lli_bin is not None:
                    comp_bc = subprocess.run(
                        [str(compiler_bin), str(src), "compile-bc"],
                        cwd=str(case_dir),
                        capture_output=True,
                        timeout=20,
                        check=False,
                    )
                    if comp_bc.returncode != 0:
                        return seed, f"compile-bc failed ({comp_bc.returncode}): {comp_bc.stderr.decode('utf-8', 'replace')}"
                    lli_run = subprocess.run(
                        [lli_bin, f"fuzz_{seed:02d}.bc"],
                        cwd=str(case_dir),
                        capture_output=True,
                        timeout=15,
                        check=False,
                    )
                    if lli_run.returncode != 0:
                        return seed, f"lli failed ({lli_run.returncode}): {lli_run.stderr.decode('utf-8', 'replace')}"
                    if interp_out != lli_run.stdout.replace(b"\r\n", b"\n"):
                        return seed, f"interp != lli stdout mismatch:\nINTERP:\n{interp.stdout!r}\nLLI:\n{lli_run.stdout!r}"

                return seed, None

            workers = min(4, os.cpu_count() or 2)
            with ThreadPoolExecutor(max_workers=workers) as pool:
                results = list(pool.map(check_seed, range(FUZZ_CASES)))

            failures = [f"seed={s}: {err}" for s, err in results if err is not None]
            self.assertEqual(failures, [], "Differential fuzzer failures:\n" + "\n".join(failures))


if __name__ == "__main__":
    unittest.main()
