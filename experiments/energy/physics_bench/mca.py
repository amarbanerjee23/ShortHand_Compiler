"""Static microarchitectural kernel throughput and IPC analysis via llvm-mca."""

from __future__ import annotations

import re
import shutil
import subprocess
from pathlib import Path
from typing import Any


def find_llvm_mca() -> str | None:
    for candidate in ("llvm-mca-18", "llvm-mca"):
        found = shutil.which(candidate)
        if found:
            return found
    return None


def analyze_asm(asm_text: str, mcpu: str = "x86-64-v3", iterations: int = 100) -> dict[str, Any]:
    """Run llvm-mca on x86-64 assembly text and parse Cycles, Total uOps, IPC, and Block RThroughput."""
    mca = find_llvm_mca()
    if not mca:
        raise RuntimeError("llvm-mca not found in PATH")

    proc = subprocess.run(
        [mca, f"-mcpu={mcpu}", f"-iterations={iterations}", "-timeline=false"],
        input=asm_text,
        text=True,
        capture_output=True,
    )
    if proc.returncode != 0:
        raise RuntimeError(f"llvm-mca failed ({proc.returncode}): {proc.stderr.strip()}")

    out = proc.stdout
    def grab(pattern: str) -> float:
        m = re.search(pattern, out)
        if not m:
            raise ValueError(f"failed to parse `{pattern}` from llvm-mca output")
        return float(m.group(1))

    return {
        "schema": "shorthand.physics_bench.mca.v1",
        "mcpu": mcpu,
        "iterations": iterations,
        "total_cycles": int(grab(r"Total Cycles:\s+(\d+)")),
        "total_uops": int(grab(r"Total uOps:\s+(\d+)")),
        "ipc": grab(r"IPC:\s+([0-9]+(?:\.[0-9]+)?)"),
        "uops_per_cycle": grab(r"uOps Per Cycle:\s+([0-9]+(?:\.[0-9]+)?)"),
        "block_rthroughput": grab(r"Block RThroughput:\s+([0-9]+(?:\.[0-9]+)?)"),
    }


def extract_function_asm_from_s(asm_path: str | Path, symbol: str = "main") -> str:
    """Extract a single function's assembly instructions from a .s file for llvm-mca."""
    lines = Path(asm_path).read_text(encoding="utf-8", errors="replace").splitlines()
    in_fn = False
    collected: list[str] = []
    label_re = re.compile(rf"^{re.escape(symbol)}:\s*(#.*)?$")
    end_re = re.compile(rf"^\s*\.size\s+{re.escape(symbol)},")
    next_global_re = re.compile(r"^[A-Za-z_.$][A-Za-z0-9_.$]*:\s*$")

    for line in lines:
        stripped = line.strip()
        if not in_fn:
            if label_re.match(stripped):
                in_fn = True
            continue
        if end_re.match(line):
            break
        if next_global_re.match(stripped) and not stripped.startswith("."):
            break
        if not stripped or stripped.startswith(".") or stripped.startswith("#") or stripped.endswith(":"):
            continue
        collected.append(line)
    if not collected:
        raise ValueError(f"no instructions found for symbol `{symbol}` in {asm_path}")
    return "\n".join(collected) + "\n"
