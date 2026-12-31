#!/usr/bin/env python3
"""Parity and codegen verification for step-4 tiled <2 x double> SIMD lowering and fast numeric parsing."""

from __future__ import annotations

import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path


def run(cmd: list[str], cwd: Path, stdin: str = "", env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    merged_env = os.environ.copy()
    if env:
        merged_env.update(env)
    return subprocess.run(cmd, cwd=cwd, input=stdin, text=True, capture_output=True, check=True, env=merged_env, timeout=60)


def main() -> int:
    root = Path(__file__).resolve().parents[2]
    compiler = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else (root / "build/short_hand").resolve()
    if not compiler.is_file():
        raise FileNotFoundError(f"compiler binary not found: {compiler}")

    with tempfile.TemporaryDirectory(prefix="sh-step4-simd-") as tmp:
        work = Path(tmp)

        # 1. Step-4 tiled ReLU + Argmax matching trained.short pattern vs interpreter reference.
        tiled_src = work / "step4_tiled.short"
        tiled_src.write_text(
            """float x[8];
float w0[64];
float b0[8];
float h[8];
float w1[32];
float b1[4];
int col, k, best, ki;
float acc0, acc1, acc2, acc3, maximum, v, fk, fw;
fk = 0.0;
k = 0; loop k = 0, 1, 8 {
    read v;
    x[k] = v;
    b0[k] = 0.05 * fk - 0.15;
    fk = fk + 1.0;
}
fw = -2.0;
k = 0; loop k = 0, 1, 64 {
    w0[k] = fw * 0.125;
    fw = fw + 1.0;
    if fw > 4.0 { fw = -3.0; }
}
fk = 0.0;
k = 0; loop k = 0, 1, 4 {
    b1[k] = 0.01 * fk;
    fk = fk + 1.0;
}
fw = -1.5;
k = 0; loop k = 0, 1, 32 {
    w1[k] = fw * 0.25;
    fw = fw + 0.5;
    if fw > 2.0 { fw = -1.5; }
}
col = 0; loop col = 0, 4, 8 {
    acc0 = b0[col + 0];
    acc1 = b0[col + 1];
    acc2 = b0[col + 2];
    acc3 = b0[col + 3];
    k = 0; loop k = 0, 1, 8 {
        acc0 = acc0 + x[k] * w0[k * 8 + col + 0];
        acc1 = acc1 + x[k] * w0[k * 8 + col + 1];
        acc2 = acc2 + x[k] * w0[k * 8 + col + 2];
        acc3 = acc3 + x[k] * w0[k * 8 + col + 3];
    }
    if acc0 < 0.0 { acc0 = 0.0; }
    h[col + 0] = acc0;
    if acc1 < 0.0 { acc1 = 0.0; }
    h[col + 1] = acc1;
    if acc2 < 0.0 { acc2 = 0.0; }
    h[col + 2] = acc2;
    if acc3 < 0.0 { acc3 = 0.0; }
    h[col + 3] = acc3;
}
best = 0; maximum = 0.0;
col = 0; loop col = 0, 4, 4 {
    acc0 = b1[col + 0];
    acc1 = b1[col + 1];
    acc2 = b1[col + 2];
    acc3 = b1[col + 3];
    k = 0; loop k = 0, 1, 8 {
        acc0 = acc0 + h[k] * w1[k * 4 + col + 0];
        acc1 = acc1 + h[k] * w1[k * 4 + col + 1];
        acc2 = acc2 + h[k] * w1[k * 4 + col + 2];
        acc3 = acc3 + h[k] * w1[k * 4 + col + 3];
    }
    if col + 0 == 0 { maximum = acc0; }
    if acc0 > maximum { maximum = acc0; best = col + 0; }
    if col + 1 == 0 { maximum = acc1; }
    if acc1 > maximum { maximum = acc1; best = col + 1; }
    if col + 2 == 0 { maximum = acc2; }
    if acc2 > maximum { maximum = acc2; best = col + 2; }
    if col + 3 == 0 { maximum = acc3; }
    if acc3 > maximum { maximum = acc3; best = col + 3; }
}
k = 0; loop k = 0, 1, 8 { print h[k]; }
print best;
""",
            encoding="utf-8",
        )
        # Edge inputs mixing fast 1-digit, 2-digit, negative, decimal, scientific, and EOF boundary.
        stdin_cases = [
            "0 5 12 9 16 1 8 15\n",
            "  -3.5   0.0001   42   1e-2  99  -0  7  1000",
        ]
        run([str(compiler), str(tiled_src), "compile-native", "-mcpu=x86-64", "-ffp-contract=off"], work, env={"SHORTHAND_OPT_LEVEL": "3"})
        exe = work / "step4_tiled"
        asm = run(["objdump", "-d", str(exe)], work).stdout
        assert re.search(r"\b(?:v?(?:add|mul)pd)\b", asm), "expected SSE2/AVX packed_fp64 instructions from tryEmitStep4TiledSimd"
        assert not re.search(r"\bvfn?m(?:add|sub)\w+", asm), "unexpected FMA contraction in strict binary"
        ir_ll = run(["llvm-dis", str(work / "step4_tiled.bc"), "-o", "-"], work).stdout
        assert "<2 x double>" in ir_ll, "expected <2 x double> vector IR in step4_tiled.bc"

        for inp in stdin_cases:
            interp_out = run([str(compiler), str(tiled_src), "run"], work, stdin=inp).stdout
            native_out = run([str(exe)], work, stdin=inp).stdout
            assert native_out == interp_out, f"mismatch for {inp!r}:\nnative={native_out!r}\ninterp={interp_out!r}"

    print("PASS step4 <2 x double> SIMD lowering parity, strict IEEE-754 non-FMA, and parser edge cases")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
