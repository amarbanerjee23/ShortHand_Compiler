"""Matched Clang/GCC C11 and C++17 (from_chars) Optdigits baselines, marginal slope regression, and E3 study runner."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from physics_bench.mca import analyze_asm, extract_function_asm_from_s, find_llvm_mca
from physics_bench.models import energy_pj_bounds, exact_dominance_interval
from source_workload import prepare
from veda.collect import GEOMETRIES, summary as parse_cachegrind_summary
from wall_meter.workload import oracle


def _c_array_double(values: list[float]) -> str:
    return ", ".join(repr(float(v)) for v in values)


def emit_matched_c11_source(model: dict[str, Any]) -> str:
    """Emit matched C11 using fread + strtod (no stdio-lock overhead)."""
    weights = model["weights"]
    bias = model["bias"]
    return f"""#include <stdio.h>
#include <stdlib.h>

static const double WEIGHTS[640] = {{{_c_array_double(weights)}}};
static const double BIAS[10] = {{{_c_array_double(bias)}}};
static double IMAGES[1797 * 64];
static int PREDS[1797];

int main(void) {{
    size_t cap = 1 << 20, len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return 1;
    for (;;) {{
        if (len + (1 << 16) > cap) {{
            cap *= 2;
            char *nb = (char *)realloc(buf, cap);
            if (!nb) {{ free(buf); return 1; }}
            buf = nb;
        }}
        size_t n = fread(buf + len, 1, cap - len - 1, stdin);
        len += n;
        if (n == 0) break;
    }}
    buf[len] = '\\0';
    char *end = NULL;
    long passes = strtol(buf, &end, 10);
    const char *p = end;
    for (int i = 0; i < 1797 * 64; ++i) {{
        IMAGES[i] = strtod(p, &end) / 16.0;
        p = end;
    }}
    free(buf);

    int checksum = 0;
    for (long pass = 0; pass < passes; ++pass) {{
        int shift = (int)(pass % 1797);
        for (int idx = 0; idx < 1797; ++idx) {{
            int row = (idx + shift) % 1797;
            const double *x = &IMAGES[row * 64];
            double best_score = 0.0;
            int best_cls = 0;
            for (int c = 0; c < 10; ++c) {{
                double acc = BIAS[c];
                for (int k = 0; k < 64; ++k) acc += x[k] * WEIGHTS[k * 10 + c];
                if (c == 0 || acc > best_score) {{
                    best_score = acc;
                    best_cls = c;
                }}
            }}
            PREDS[idx] = best_cls;
            checksum += best_cls;
        }}
    }}
    for (int row = 0; row < 1797; ++row) printf("%d\\n", PREDS[row]);
    printf("%d\\n", checksum);
    return 0;
}}
"""


def emit_matched_cpp17_source(model: dict[str, Any]) -> str:
    """Emit matched idiomatic C++17 using fread + std::from_chars (not slow iostream)."""
    weights = model["weights"]
    bias = model["bias"]
    return f"""#include <array>
#include <charconv>
#include <cstdio>
#include <vector>

static constexpr std::array<double, 640> WEIGHTS = {{{_c_array_double(weights)}}};
static constexpr std::array<double, 10> BIAS = {{{_c_array_double(bias)}}};

int main() {{
    std::vector<char> buf;
    char chunk[65536];
    while (true) {{
        std::size_t n = std::fread(chunk, 1, sizeof(chunk), stdin);
        if (n == 0) break;
        buf.insert(buf.end(), chunk, chunk + n);
    }}
    const char *p = buf.data();
    const char *end = p + buf.size();
    while (p < end && (*p == ' ' || *p == '\\n' || *p == '\\r' || *p == '\\t')) ++p;
    long passes = 0;
    p = std::from_chars(p, end, passes).ptr;

    std::vector<double> images(1797 * 64, 0.0);
    for (int i = 0; i < 1797 * 64; ++i) {{
        while (p < end && (*p == ' ' || *p == '\\n' || *p == '\\r' || *p == '\\t')) ++p;
        auto res = std::from_chars(p, end, images[i]);
        images[i] /= 16.0;
        p = res.ptr;
    }}

    std::array<int, 1797> preds{{}};
    int checksum = 0;
    for (long pass = 0; pass < passes; ++pass) {{
        int shift = static_cast<int>(pass % 1797);
        for (int idx = 0; idx < 1797; ++idx) {{
            int row = (idx + shift) % 1797;
            const double *x = &images[row * 64];
            double best_score = 0.0;
            int best_cls = 0;
            for (int c = 0; c < 10; ++c) {{
                double acc = BIAS[c];
                for (int k = 0; k < 64; ++k) acc += x[k] * WEIGHTS[k * 10 + c];
                if (c == 0 || acc > best_score) {{
                    best_score = acc;
                    best_cls = c;
                }}
            }}
            preds[idx] = best_cls;
            checksum += best_cls;
        }}
    }}
    for (int row = 0; row < 1797; ++row) std::printf("%d\\n", preds[row]);
    std::printf("%d\\n", checksum);
    return 0;
}}
"""


def fit_marginal_slope(points: list[tuple[int, float]]) -> dict[str, float]:
    """Fit y(p) = intercept + slope * p by OLS across >= 2 distinct pass counts."""
    if len(points) < 2:
        raise ValueError("marginal slope regression requires >= 2 (passes, value) points")
    xs = [float(p) for p, _ in points]
    ys = [float(v) for _, v in points]
    if len(set(xs)) < 2:
        raise ValueError("marginal slope regression requires >= 2 distinct pass counts")
    mx = sum(xs) / len(xs)
    my = sum(ys) / len(ys)
    sxx = sum((x - mx) ** 2 for x in xs)
    sxy = sum((x - mx) * (y - my) for x, y in zip(xs, ys))
    slope = sxy / sxx
    intercept = my - slope * mx
    return {"intercept_startup_io": intercept, "slope_per_pass": slope}


def compile_matched_arms(
    workdir: Path,
    model: dict[str, Any],
    passes: int,
    compiler_bin: str | Path | None = None,
) -> dict[str, Path]:
    """Compile matched C11 and C++17 (Clang & GCC) and optional ShortHand binary for Optdigits."""
    workdir.mkdir(parents=True, exist_ok=True)
    c_src = workdir / f"c11_{passes}.c"
    cpp_src = workdir / f"cpp17_{passes}.cpp"
    c_src.write_text(emit_matched_c11_source(model), encoding="utf-8")
    cpp_src.write_text(emit_matched_cpp17_source(model), encoding="utf-8")

    arms: dict[str, Path] = {}
    clang_c = workdir / f"c11_clang_{passes}"
    gcc_c = workdir / f"c11_gcc_{passes}"
    clang_cpp = workdir / f"cpp17_clang_{passes}"
    gcc_cpp = workdir / f"cpp17_gcc_{passes}"

    subprocess.run(
        ["clang", "-std=c11", "-O3", "-fno-fast-math", "-ffp-contract=off", str(c_src), "-o", str(clang_c)],
        check=True,
    )
    subprocess.run(
        ["gcc", "-std=c11", "-O3", "-fno-fast-math", "-ffp-contract=off", str(c_src), "-o", str(gcc_c)],
        check=True,
    )
    subprocess.run(
        ["clang++", "-std=c++17", "-O3", "-fno-fast-math", "-ffp-contract=off", str(cpp_src), "-o", str(clang_cpp)],
        check=True,
    )
    subprocess.run(
        ["g++", "-std=c++17", "-O3", "-fno-fast-math", "-ffp-contract=off", str(cpp_src), "-o", str(gcc_cpp)],
        check=True,
    )
    arms["c11_clang"] = clang_c
    arms["c11_gcc"] = gcc_c
    arms["cpp17_clang"] = clang_cpp
    arms["cpp17_gcc"] = gcc_cpp

    if compiler_bin:
        sh_dir = workdir / f"sh_{passes}"
        prepare(sh_dir, passes)
        sh_src = sh_dir / "classifier.short"
        env = os.environ.copy()
        env["SHORTHAND_OPT_LEVEL"] = "3"
        subprocess.run(
            [str(compiler_bin), str(sh_src), "compile-native"],
            cwd=str(sh_dir),
            env=env,
            check=True,
            capture_output=True,
        )
        arms["shorthand"] = sh_dir / "classifier"
    return arms


def run_verified_timings(
    arms: dict[str, Path],
    stdin_bytes: bytes,
    expected_stdout: bytes,
    repeats: int = 5,
) -> dict[str, dict[str, Any]]:
    """Run each compiled arm `repeats` times, verifying byte-for-byte oracle parity."""
    results: dict[str, dict[str, Any]] = {}
    for name, exe in arms.items():
        durations_ms: list[float] = []
        for _ in range(repeats):
            t0 = time.perf_counter_ns()
            proc = subprocess.run([str(exe)], input=stdin_bytes, capture_output=True)
            t1 = time.perf_counter_ns()
            if proc.returncode != 0:
                raise RuntimeError(f"{name} exited with {proc.returncode}: {proc.stderr.decode(errors='replace')}")
            if proc.stdout != expected_stdout:
                raise AssertionError(f"{name} output mismatch against oracle")
            durations_ms.append((t1 - t0) / 1e6)
        results[name] = {
            "median_ms": statistics.median(durations_ms),
            "min_ms": min(durations_ms),
            "max_ms": max(durations_ms),
            "samples_ms": durations_ms,
            "sha256": hashlib.sha256(exe.read_bytes()).hexdigest(),
        }
    return results


def capture_cachegrind_events(
    exe: Path,
    stdin_bytes: bytes,
    expected_stdout: bytes,
    geometry_name: str = "small",
    valgrind_exe: str | None = None,
) -> dict[str, int]:
    """Run one verified Cachegrind capture and return the 13 microarchitectural event counts."""
    valgrind = valgrind_exe or shutil.which("valgrind")
    if not valgrind:
        raise RuntimeError("valgrind not found in PATH")
    if geometry_name not in GEOMETRIES:
        raise ValueError(f"unknown Cachegrind geometry: {geometry_name}")
    settings = GEOMETRIES[geometry_name]
    with tempfile.TemporaryDirectory() as tmp:
        cg_out = Path(tmp) / "cachegrind.out"
        cmd = [
            valgrind,
            "--tool=cachegrind",
            "--cache-sim=yes",
            "--branch-sim=yes",
            f"--cachegrind-out-file={cg_out}",
            *settings,
            str(exe),
        ]
        proc = subprocess.run(cmd, input=stdin_bytes, capture_output=True)
        if proc.returncode != 0:
            raise RuntimeError(f"cachegrind failed ({proc.returncode}): {proc.stderr.decode(errors='replace')}")
        if proc.stdout != expected_stdout:
            raise AssertionError(f"{exe.name} output mismatch under Cachegrind")
        lines = cg_out.read_text(encoding="utf-8", errors="replace").splitlines()
    return parse_cachegrind_summary(lines, settings)


def run_mca_comparison(
    workdir: Path,
    model: dict[str, Any],
    mcpu: str = "x86-64-v3",
    iterations: int = 50,
) -> dict[str, Any]:
    """Compare static microarchitectural kernel throughput of matched C11 and C++17 arms via llvm-mca."""
    mca = find_llvm_mca()
    if not mca or platform.machine() not in ("x86_64", "AMD64"):
        return {"available": False, "reason": "llvm-mca or x86_64 host unavailable"}

    workdir.mkdir(parents=True, exist_ok=True)
    c_src = workdir / "mca_c11.c"
    cpp_src = workdir / "mca_cpp17.cpp"
    c_asm = workdir / "mca_c11.s"
    cpp_asm = workdir / "mca_cpp17.s"
    c_src.write_text(emit_matched_c11_source(model), encoding="utf-8")
    cpp_src.write_text(emit_matched_cpp17_source(model), encoding="utf-8")

    subprocess.run(
        ["clang", "-std=c11", "-O3", f"-march={mcpu}", "-fno-fast-math", "-ffp-contract=off", "-S", str(c_src), "-o", str(c_asm)],
        check=True,
    )
    subprocess.run(
        ["clang++", "-std=c++17", "-O3", f"-march={mcpu}", "-fno-fast-math", "-ffp-contract=off", "-S", str(cpp_src), "-o", str(cpp_asm)],
        check=True,
    )

    c_metrics = analyze_asm(extract_function_asm_from_s(c_asm, "main"), mcpu=mcpu, iterations=iterations)
    cpp_metrics = analyze_asm(extract_function_asm_from_s(cpp_asm, "main"), mcpu=mcpu, iterations=iterations)
    return {
        "available": True,
        "mcpu": mcpu,
        "iterations": iterations,
        "arms": {
            "c11_clang": c_metrics,
            "cpp17_clang": cpp_metrics,
        },
        "cpp17_over_c11_ratios": {
            "total_cycles": cpp_metrics["total_cycles"] / c_metrics["total_cycles"],
            "total_uops": cpp_metrics["total_uops"] / c_metrics["total_uops"],
            "ipc": cpp_metrics["ipc"] / c_metrics["ipc"],
            "block_rthroughput": cpp_metrics["block_rthroughput"] / c_metrics["block_rthroughput"],
        },
    }


def run_comparative_sweep(
    workdir: Path,
    passes: list[int] | None = None,
    repeats: int = 3,
    compiler_bin: str | Path | None = None,
    solver_exe: str | Path | None = None,
    families: tuple[str, ...] = ("desktop-7nm-e3", "server-22nm-e3"),
    geometry: str = "small",
    baselines: tuple[str, ...] = ("c11_clang", "cpp17_clang"),
    with_cachegrind: bool = True,
    with_mca: bool = True,
) -> dict[str, Any]:
    """Run a multi-pass comparative E3 ratio sweep across physical box families."""
    pass_list = list(passes or [1, 5, 20, 50])
    prep_dir = workdir / "fixture"
    prepare(prep_dir, 1)
    model = json.loads((prep_dir / "model.json").read_text(encoding="utf-8"))

    by_pass: dict[int, dict[str, Any]] = {}
    observations_by_pass: dict[int, dict[str, dict[str, int]]] = {}
    e3_bounds_by_pass: dict[int, dict[str, dict[str, list[float]]]] = {}
    dominance_by_pass: dict[int, dict[str, dict[str, dict[str, Any]]]] = {}

    valgrind = shutil.which("valgrind") if with_cachegrind else None
    solver_path = str(solver_exe) if solver_exe and Path(solver_exe).is_file() else None

    for p in pass_list:
        p_dir = workdir / f"p{p}"
        prepare(p_dir / "oracle", p)
        p_stdin = (p_dir / "oracle" / "input.txt").read_bytes()
        expected = oracle(p_dir / "oracle")[1]
        arms = compile_matched_arms(p_dir / "bin", model, p, compiler_bin)
        timings = run_verified_timings(arms, p_stdin, expected, repeats=repeats)
        by_pass[p] = timings

        if valgrind:
            cg_arms = [a for a in ("shorthand", *baselines) if a in arms]
            obs_map: dict[str, dict[str, int]] = {}
            bounds_map: dict[str, dict[str, list[float]]] = {}
            for arm_name in cg_arms:
                ev = capture_cachegrind_events(arms[arm_name], p_stdin, expected, geometry_name=geometry, valgrind_exe=valgrind)
                ev["duration_ns"] = int(round(timings[arm_name]["median_ms"] * 1_000_000.0))
                obs_map[arm_name] = ev
                bounds_map[arm_name] = {}
                for fam in families:
                    lo, hi = energy_pj_bounds(ev, fam)
                    bounds_map[arm_name][fam] = [float(lo) / 1e6, float(hi) / 1e6]  # uJ
            observations_by_pass[p] = obs_map
            e3_bounds_by_pass[p] = bounds_map

            if solver_path and "shorthand" in obs_map:
                dom_fam: dict[str, dict[str, Any]] = {}
                for fam in families:
                    dom_fam[fam] = {}
                    for base_name in baselines:
                        if base_name not in obs_map:
                            continue
                        dom = exact_dominance_interval(solver_path, fam, [obs_map["shorthand"]], [obs_map[base_name]])
                        dom_fam[fam][base_name] = {
                            "min_ratio": dom["min_ratio"],
                            "max_ratio": dom["max_ratio"],
                            "min_ratio_exact": dom["min_ratio_exact"],
                            "max_ratio_exact": dom["max_ratio_exact"],
                            "strict_e3_dominance": dom["strict_e3_dominance"],
                        }
                dominance_by_pass[p] = dom_fam

    slopes: dict[str, dict[str, float]] = {}
    if len(pass_list) >= 2:
        arm_names = list(by_pass[pass_list[0]].keys())
        for arm in arm_names:
            pts = [(p, by_pass[p][arm]["median_ms"]) for p in pass_list]
            slopes[arm] = fit_marginal_slope(pts)

    mca_report = run_mca_comparison(workdir / "mca", model) if with_mca else {"available": False}

    return {
        "schema": "shorthand.physics_bench.comparative_sweep.v1",
        "evidence_class": "E3",
        "physical_energy_measured": False,
        "claim_authorized": False,
        "geometry": geometry,
        "families": list(families),
        "passes": pass_list,
        "by_pass": by_pass,
        "marginal_slope_ms": slopes,
        "observations_by_pass": observations_by_pass,
        "e3_bounds_uJ_by_pass": e3_bounds_by_pass,
        "dominance_by_pass": dominance_by_pass,
        "mca_comparison": mca_report,
    }


def format_sweep_markdown(report: dict[str, Any]) -> str:
    """Format a comparative E3 sweep report into a concise Markdown summary."""
    lines = [
        "### Physics-Bench Comparative E3 Sweep",
        "",
        f"- `evidence_class`: `{report['evidence_class']}` | `physical_energy_measured`: `{report['physical_energy_measured']}` | `claim_authorized`: `{report['claim_authorized']}`",
        f"- Cachegrind geometry: `{report['geometry']}` | Families: `{', '.join(report['families'])}`",
        "",
        "#### Marginal-Slope Timing Decomposition (`y(p) = startup_io + p * slope`)",
        "",
        "| Arm | Startup + I/O (ms) | Slope (ms/pass) |",
        "| --- | ---: | ---: |",
    ]
    for arm, vals in report.get("marginal_slope_ms", {}).items():
        lines.append(f"| `{arm}` | {vals['intercept_startup_io']:.3f} | {vals['slope_per_pass']:.3f} |")

    dom_by_pass = report.get("dominance_by_pass", {})
    if dom_by_pass:
        lines.extend([
            "",
            "#### Multi-Pass Exact `E3` Dominance Ratios (`ShortHand / Baseline`, `< 1.0` = Strict E3 Dominance)",
            "",
            "| Passes | Family | Baseline | Min Ratio | Max Ratio | Strict E3 Dominance |",
            "| ---: | --- | --- | ---: | ---: | :---: |",
        ])
        for p in report["passes"]:
            fam_map = dom_by_pass.get(p, dom_by_pass.get(str(p), {}))
            for fam, base_map in fam_map.items():
                for base_name, d in base_map.items():
                    lines.append(
                        f"| {p} | `{fam}` | `{base_name}` | {d['min_ratio']:.4f} | {d['max_ratio']:.4f} | `{d['strict_e3_dominance']}` |"
                    )

    mca = report.get("mca_comparison", {})
    if mca.get("available"):
        lines.extend([
            "",
            f"#### Static `llvm-mca` Kernel Comparison (`{mca['mcpu']}`)",
            "",
            "| Arm | Total Cycles | Total uOps | IPC | Block RThroughput |",
            "| --- | ---: | ---: | ---: | ---: |",
        ])
        for arm, m in mca.get("arms", {}).items():
            lines.append(
                f"| `{arm}` | {m['total_cycles']} | {m['total_uops']} | {m['ipc']:.2f} | {m['block_rthroughput']:.2f} |"
            )

    return "\n".join(lines) + "\n"


def main() -> None:
    parser = argparse.ArgumentParser(description="Meter-free matched C/C++ marginal-slope & E3 comparative sweep")
    parser.add_argument("workdir", type=Path)
    parser.add_argument("--compiler", type=Path, default=None)
    parser.add_argument("--solver", type=Path, default=None)
    parser.add_argument("--passes", type=int, nargs="+", default=[1, 5, 20])
    parser.add_argument("--repeats", type=int, default=5)
    parser.add_argument("--families", nargs="+", default=["desktop-7nm-e3", "server-22nm-e3"])
    parser.add_argument("--geometry", default="small", choices=sorted(GEOMETRIES.keys()))
    parser.add_argument("--sweep", action="store_true", help="Run full multi-pass Cachegrind + E3 dominance + llvm-mca sweep")
    parser.add_argument("--json-out", type=Path, default=None)
    parser.add_argument("--markdown-out", type=Path, default=None)
    args = parser.parse_args()

    if args.sweep:
        report = run_comparative_sweep(
            args.workdir,
            passes=args.passes,
            repeats=args.repeats,
            compiler_bin=args.compiler,
            solver_exe=args.solver,
            families=tuple(args.families),
            geometry=args.geometry,
        )
    else:
        prep_dir = args.workdir / "fixture"
        prepare(prep_dir, 1)
        model = json.loads((prep_dir / "model.json").read_text(encoding="utf-8"))

        by_pass: dict[int, dict[str, Any]] = {}
        for p in args.passes:
            p_dir = args.workdir / f"p{p}"
            prepare(p_dir / "oracle", p)
            p_stdin = (p_dir / "oracle" / "input.txt").read_bytes()
            expected = oracle(p_dir / "oracle")[1]
            arms = compile_matched_arms(p_dir / "bin", model, p, args.compiler)
            by_pass[p] = run_verified_timings(arms, p_stdin, expected, repeats=args.repeats)

        slopes: dict[str, dict[str, float]] = {}
        if len(args.passes) >= 2:
            arm_names = list(by_pass[args.passes[0]].keys())
            for arm in arm_names:
                pts = [(p, by_pass[p][arm]["median_ms"]) for p in args.passes]
                slopes[arm] = fit_marginal_slope(pts)

        report = {
            "schema": "shorthand.physics_bench.study.v1",
            "evidence_class": "E3",
            "physical_energy_measured": False,
            "claim_authorized": False,
            "passes": args.passes,
            "by_pass": by_pass,
            "marginal_slope_ms": slopes,
        }

    payload = json.dumps(report, indent=2)
    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(payload + "\n", encoding="utf-8")
    if args.markdown_out and args.sweep:
        args.markdown_out.parent.mkdir(parents=True, exist_ok=True)
        args.markdown_out.write_text(format_sweep_markdown(report), encoding="utf-8")
    print(payload)


if __name__ == "__main__":
    main()
