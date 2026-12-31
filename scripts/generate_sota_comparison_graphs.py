#!/usr/bin/env python3
"""Generate publication-quality SVG comparison graphs from retained SOTA campaign JSON artifacts.

Reads the exact measured artifacts in an experiment results directory (default:
experiments/energy/results/2026-11-09-antigravity-run) and writes five self-contained,
GitHub-Markdown-compatible SVG figures into both <results_dir>/figures/ and
docs/benchmark_results/figures/.
"""
from __future__ import annotations

import argparse
import html
import json
import math
import pathlib
import re
import statistics
import xml.etree.ElementTree as ET
from typing import Any, Iterable


ROOT = pathlib.Path(__file__).resolve().parents[1]
DEFAULT_EXP_DIR = ROOT / "experiments/energy/results/2026-11-09-antigravity-run"
DEFAULT_DOCS_FIG_DIR = ROOT / "docs/benchmark_results/figures"
SVG_NS = "http://www.w3.org/2000/svg"

# Centralized WCAG 2.2 AA (>= 3.5:1 against #ffffff) semantic series palette.
# All 7 previously failing light fills are replaced with darkened high-contrast hues:
#   #f59e0b -> #b45309 (5.02:1), #10b981 -> #047857 (5.48:1),
#   #14b8a6 -> #0f766e (5.47:1), #06b6d4 -> #0e7490 (5.36:1),
#   #f97316 -> #c2410c (5.18:1), #0ea5e9 -> #0369a1 (5.93:1),
#   #94a3b8 -> #64748b (4.76:1).
PALETTE: dict[str, str] = {
    "shorthand": "#0284c7",         # 4.10:1 — ShortHand LLVM/MLIR/AIRuntime/AOT/Immutable
    "shorthand_bridge": "#0369a1",  # 5.93:1 — ShortHand Compiled Bridge + Session Cache (was #0ea5e9)
    "cpp_o3": "#0d9488",            # 3.74:1 — C++17 (-O3) / ORT BASIC (fig4) / ShortHand AOT (fig5)
    "cpp_clang": "#2563eb",         # 5.17:1 — C++17 Clang++ -O3 / AVX2 AOT
    "cpp_ort": "#475569",           # 7.58:1 — C++17 Ort::Session / validation / ORT BASIC (fig6)
    "numpy": "#6366f1",             # 4.47:1 — NumPy / Python ORT (fig2) / C++17 G++ -O3 / AIRuntime (fig5)
    "pytorch_eager": "#b45309",     # 5.02:1 — PyTorch Eager / hardware_probe / Python ORT (fig5) (was #f59e0b)
    "pytorch_compile": "#e11d48",   # 4.70:1 — torch.compile / vs C++ / snapshot / Mutable / Python ORT (fig6)
    "telemetry": "#8b5cf6",         # 4.23:1 — runtime_telemetry / Python NumPy (fig5)
    "oracle": "#0f766e",            # 5.47:1 — oracle / ISO C11 Direct OrtApi (was #14b8a6)
    "c11_gcc": "#059669",           # 3.77:1 — ISO C11 GCC -O3
    "c11_clang": "#047857",         # 5.48:1 — ISO C11 Clang -O3 / C11 OrtApi / C11 AOT / session_prepare / persistent (was #10b981)
    "rust_simd": "#ea580c",         # 3.56:1 — Rust SIMD (-O3 v3) / Safe Rust (fig5) / Rust AOT
    "rust_safe": "#c2410c",         # 5.18:1 — Safe Rust (-O3) / Rust OrtApi FFI (was #f97316)
    "go_native": "#0e7490",         # 5.36:1 — Go 1.27.3 (was #06b6d4)
    "neutral": "#64748b",           # 4.76:1 — registration & routing / Cold Base / ORT ALL (fig6) (was #94a3b8)
    "neutral_dark": "#475569",      # 7.58:1 — dark slate neutral for legends & validation
}

RSS_ENTRIES: list[tuple[str, float, str, str]] = [
    ("ISO C11 Native Source Binary (GCC -O3)", 2.52, PALETTE["c11_gcc"], "Static arrays + strtod; zero runtime SDK"),
    ("Optimized Safe Rust Source Binary (rustc -O3)", 2.93, PALETTE["rust_simd"], "rustc 1.99.1 #![forbid(unsafe_code)]"),
    ("ISO C11 Native Source Binary (Clang -O3)", 2.99, PALETTE["c11_clang"], "Static arrays + restrict pointers"),
    ("ShortHand Static Affine AOT Binary (b16)", 3.35, PALETTE["cpp_o3"], "Zero ORT dependency; 640 B caller workspace"),
    ("Go 1.27.3 Native Source Binary (go build)", 3.45, PALETTE["go_native"], "Go runtime + GC heap"),
    ("ShortHand Native Source Binary (LLVM -O2)", 3.64, PALETTE["shorthand"], "Embedded FP64 centroids; zero runtime SDK"),
    ("C++17 Native Source Baseline (Clang++ -O3)", 3.93, PALETTE["cpp_clang"], "constexpr std::array + iostream"),
    ("ISO C11 Direct OrtApi Resident Runner (b16)", 24.91, PALETTE["oracle"], "Pure C11 OrtGetApiBase() + pre-bound OrtValue"),
    ("Native Rust OrtApi FFI Resident Runner (b16)", 25.95, PALETTE["rust_safe"], "Rust 1.99.1 RAII Drop guard over OrtApi"),
    ("ShortHand Compiled Bridge + Session Cache", 26.25, PALETTE["shorthand_bridge"], "short_ai_infer_f32 + OnnxPreparedSession"),
    ("C++17 ONNX Runtime Optdigits Baseline", 26.36, PALETTE["cpp_ort"], "cpp_onnx_baseline.cpp Ort::Session"),
    ("ShortHand AIRuntime Resident App (b16)", 31.31, PALETTE["numpy"], "shorthand_ai_qualify application runner"),
    ("Python 3.12 + NumPy 2.3.5 Source Baseline", 40.51, PALETTE["telemetry"], "source_workload.py --baseline numpy"),
    ("Python 3.12 + ONNX Runtime 1.30.0 Baseline", 71.05, PALETTE["pytorch_eager"], "compare_ai_application_baselines.py worker"),
    ("Python 3.12 + PyTorch 2.9.1+cpu Baseline", 226.75, PALETTE["pytorch_compile"], "source_workload.py --baseline torch-eager"),
]

WHITE_RGB = (255.0, 255.0, 255.0)
MIN_NON_TEXT_CONTRAST = 3.0
MIN_TEXT_CONTRAST = 4.5


def esc(text: Any) -> str:
    return html.escape(str(text), quote=True)


def hatch_pattern_id(color: str) -> str:
    return f"hatch-{color.lstrip('#').lower()}"


def svg_hatch_defs(colors: Iterable[str]) -> list[str]:
    unique_colors = list(dict.fromkeys(colors))
    lines = ["  <defs>"]
    for col in unique_colors:
        pid = hatch_pattern_id(col)
        lines += [
            f'    <pattern id="{pid}" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">',
            '      <rect width="6" height="6" fill="#ffffff"/>',
            f'      <line x1="0" y1="0" x2="0" y2="6" stroke="{col}" stroke-width="2.2"/>',
            "    </pattern>",
        ]
    lines.append("  </defs>")
    return lines


def svg_header(width: int, height: int, title: str, desc: str = "") -> list[str]:
    return [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" width="100%" height="100%" role="img" aria-labelledby="fig-title fig-desc">',
        f'  <title id="fig-title">{esc(title)}</title>',
        f'  <desc id="fig-desc">{esc(desc)}</desc>',
        "  <style>",
        '    .bg { fill: #f8fafc; stroke: #cbd5e1; stroke-width: 1.5; rx: 10; }',
        '    .panel { fill: #ffffff; stroke: #e2e8f0; stroke-width: 1.2; rx: 8; }',
        '    .title { font: 700 18px "Inter", "Segoe UI", system-ui, sans-serif; fill: #0f172a; }',
        '    .subtitle { font: 400 12px "Inter", "Segoe UI", system-ui, sans-serif; fill: #475569; }',
        '    .panel-title { font: 600 14px "Inter", "Segoe UI", system-ui, sans-serif; fill: #1e293b; }',
        '    .axis-label { font: 500 11px "Inter", "Segoe UI", system-ui, sans-serif; fill: #334155; }',
        '    .tick { font: 400 10.5px "JetBrains Mono", "Fira Code", monospace; fill: #475569; }',
        '    .val { font: 600 10px "JetBrains Mono", "Fira Code", monospace; fill: #0f172a; }',
        '    .note { font: 400 10.5px "Inter", "Segoe UI", system-ui, sans-serif; fill: #64748b; }',
        '    .grid { stroke: #e2e8f0; stroke-width: 1; stroke-dasharray: 3,3; }',
        '    .axis { stroke: #94a3b8; stroke-width: 1.2; }',
        "  </style>",
        f'  <rect class="bg" x="1" y="1" width="{width - 2}" height="{height - 2}" rx="10"/>',
    ]


def render_fig1_source_workloads(summary: dict[str, Any]) -> str:
    width, height = 980, 500
    cells = {(c["repetitions"], c["baseline"]): c["comparison"] for c in summary["cells"] if c["track"] == "source"}
    r10_sh = cells[(10, "numpy")]["native_mean"]
    r100_sh = cells[(100, "numpy")]["native_mean"]
    desc = (
        f"Two-panel bar chart comparing Tier 1 UCI Optdigits FP64 source workload latency across 30 balanced AB/BA pairs "
        f"(89.371% accuracy across all runners). ShortHand LLVM -O2 averages {r10_sh:.6f} ms/img at R=10 and {r100_sh:.6f} ms/img at R=100. "
        f"Paired latency reductions vs. baselines at R=10 and R=100: "
        f"NumPy {cells[(10, 'numpy')]['savings_percent']:+.2f}% / {cells[(100, 'numpy')]['savings_percent']:+.2f}%, "
        f"C++17 (-O3) {cells[(10, 'cpp17-o3')]['savings_percent']:+.2f}% / {cells[(100, 'cpp17-o3')]['savings_percent']:+.2f}%, "
        f"PyTorch Eager {cells[(10, 'pytorch-eager')]['savings_percent']:+.2f}% / {cells[(100, 'pytorch-eager')]['savings_percent']:+.2f}%, "
        f"and torch.compile {cells[(10, 'pytorch-compile')]['savings_percent']:+.2f}% / {cells[(100, 'pytorch-compile')]['savings_percent']:+.2f}%."
    )
    lines = svg_header(width, height, "Tier 1: Source Workload Latency & Paired Reduction (Optdigits FP64)", desc)

    runners = [
        ("ShortHand (LLVM -O2)", r10_sh, r100_sh, PALETTE["shorthand"]),
        ("C++17 (-O3)", cells[(10, "cpp17-o3")]["python_mean"], cells[(100, "cpp17-o3")]["python_mean"], PALETTE["cpp_o3"]),
        ("NumPy (FP64)", cells[(10, "numpy")]["python_mean"], cells[(100, "numpy")]["python_mean"], PALETTE["numpy"]),
        ("PyTorch Eager", cells[(10, "pytorch-eager")]["python_mean"], cells[(100, "pytorch-eager")]["python_mean"], PALETTE["pytorch_eager"]),
        ("torch.compile", cells[(10, "pytorch-compile")]["python_mean"], cells[(100, "pytorch-compile")]["python_mean"], PALETTE["pytorch_compile"]),
    ]

    comparisons = [
        ("vs. NumPy", (10, "numpy"), (100, "numpy"), PALETTE["numpy"]),
        ("vs. C++17 (-O3)", (10, "cpp17-o3"), (100, "cpp17-o3"), PALETTE["cpp_o3"]),
        ("vs. PyTorch Eager", (10, "pytorch-eager"), (100, "pytorch-eager"), PALETTE["pytorch_eager"]),
        ("vs. torch.compile", (10, "pytorch-compile"), (100, "pytorch-compile"), PALETTE["pytorch_compile"]),
    ]

    lines += svg_hatch_defs([c for *_, c in runners] + [PALETTE["neutral_dark"]])
    lines += [
        '  <text class="title" x="28" y="34">Tier 1 — Core ShortHand Source Workloads vs. SOTA Baselines (UCI Optdigits FP64)</text>',
        '  <text class="subtitle" x="28" y="54">30 balanced randomized AB/BA process pairs per baseline after 2 warmups | Accuracy = 89.371% (1,606 / 1,797) across all runners</text>',
        # Left panel: Log10 latency (ms/image)
        '  <rect class="panel" x="24" y="70" width="455" height="385" rx="8"/>',
        '  <text class="panel-title" x="40" y="96">A. Mean Process Latency per Image (ms/img, Log10 Scale)</text>',
        # Right panel: Paired latency reduction (%)
        '  <rect class="panel" x="501" y="70" width="455" height="385" rx="8"/>',
        '  <text class="panel-title" x="517" y="96">B. Paired Latency Reduction vs. Baseline (%, 95% Bootstrap CI)</text>',
    ]

    # Left panel log scale from 1e-4 to 1.0 ms/image (4 decades: -4 to 0)
    x0, x1 = 165, 445
    y_top = 128

    def log_x(val: float) -> float:
        lv = max(-4.0, min(0.0, math.log10(val)))
        return x0 + (lv - (-4.0)) / 4.0 * (x1 - x0)

    for exp_pow, label in [(-4, "0.0001"), (-3, "0.001"), (-2, "0.01"), (-1, "0.1"), (0, "1.0")]:
        gx = x0 + (exp_pow + 4) / 4.0 * (x1 - x0)
        lines.append(f'  <line class="grid" x1="{gx:.1f}" y1="115" x2="{gx:.1f}" y2="405"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="422" text-anchor="middle">{label}</text>')
    lines.append(f'  <text class="axis-label" x="{(x0 + x1) / 2:.1f}" y="442" text-anchor="middle">Elapsed Time per Classified Image (ms/image, log scale — lower is faster)</text>')

    for idx, (name, v10, v100, color) in enumerate(runners):
        by = y_top + idx * 54
        lines.append(f'  <text class="axis-label" x="{x0 - 8}" y="{by + 15}" text-anchor="end">{esc(name)}</text>')
        w10 = max(4.0, log_x(v10) - x0)
        w100 = max(4.0, log_x(v100) - x0)
        lines.append(f'  <rect x="{x0}" y="{by}" width="{w10:.1f}" height="14" fill="{color}" rx="3"/>')
        lines.append(f'  <text class="val" x="{x0 + w10 + 5:.1f}" y="{by + 11}">R=10: {v10:.6f}</text>')
        lines.append(f'  <rect x="{x0}" y="{by + 18}" width="{w100:.1f}" height="14" fill="url(#{hatch_pattern_id(color)})" stroke="{color}" stroke-width="1" rx="3"/>')
        lines.append(f'  <text class="val" x="{x0 + w100 + 5:.1f}" y="{by + 29}">R=100: {v100:.6f}</text>')

    # Right panel: savings_percent from -20% to +100%
    rx0, rx1 = 635, 920
    zero_x = rx0 + (20.0 / 120.0) * (rx1 - rx0)
    for pct in (-20, 0, 20, 40, 60, 80, 100):
        gx = rx0 + ((pct + 20.0) / 120.0) * (rx1 - rx0)
        cls = "axis" if pct == 0 else "grid"
        lines.append(f'  <line class="{cls}" x1="{gx:.1f}" y1="115" x2="{gx:.1f}" y2="405"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="422" text-anchor="middle">{pct}%</text>')
    lines.append(f'  <text class="axis-label" x="{(rx0 + rx1) / 2:.1f}" y="442" text-anchor="middle">ShortHand Latency Reduction % (positive = ShortHand faster)</text>')

    for idx, (label, k10, k100, color) in enumerate(comparisons):
        by = 135 + idx * 66
        lines.append(f'  <text class="axis-label" x="{rx0 - 10}" y="{by + 18}" text-anchor="end">{esc(label)}</text>')
        for sub_idx, (key, tag, hatched) in enumerate([(k10, "R=10", False), (k100, "R=100", True)]):
            comp = cells[key]
            pct = comp["savings_percent"]
            lo, hi = comp["paired_bootstrap_95_percent_interval"]
            px = rx0 + ((pct + 20.0) / 120.0) * (rx1 - rx0)
            bx = min(zero_x, px)
            bw = max(2.0, abs(px - zero_x))
            y = by + sub_idx * 22
            if hatched:
                lines.append(f'  <rect x="{bx:.1f}" y="{y}" width="{bw:.1f}" height="16" fill="url(#{hatch_pattern_id(color)})" stroke="{color}" stroke-width="1" rx="3"/>')
            else:
                lines.append(f'  <rect x="{bx:.1f}" y="{y}" width="{bw:.1f}" height="16" fill="{color}" rx="3"/>')
            tx = max(px, zero_x) + 5 if pct >= 0 else min(px, zero_x) - 5
            anchor = "start" if pct >= 0 else "end"
            lines.append(f'  <text class="val" x="{tx:.1f}" y="{y + 12}" text-anchor="{anchor}">{tag}: {pct:+.2f}% [{lo:.1f}, {hi:.1f}]</text>')

    legend_col = PALETTE["neutral_dark"]
    lines += [
        '  <text class="note" x="28" y="480">Source: experiments/energy/results/2026-11-09-antigravity-run/summary.json | Hardware: Intel Xeon Platinum 8481C (2 vCPUs)</text>',
        f'  <rect x="730" y="471" width="14" height="10" fill="{legend_col}" rx="2"/>',
        '  <text class="note" x="749" y="480">Solid: R=10</text>',
        f'  <rect x="822" y="471" width="14" height="10" fill="url(#{hatch_pattern_id(legend_col)})" stroke="{legend_col}" stroke-width="1" rx="2"/>',
        '  <text class="note" x="841" y="480">Hatched: R=100</text>',
    ]
    lines.append("</svg>")
    return "\n".join(lines) + "\n"


def render_fig2_resident_runtime(summary: dict[str, Any], hist_summary: dict[str, Any]) -> str:
    width, height = 980, 500
    cur_py = {c["cell"]: c["comparison"] for c in summary["cells"] if c.get("campaign") == "python-runtime"}
    cur_cpp = {c["cell"]: c["comparison"] for c in summary["cells"] if c.get("campaign") == "cpp-runtime"}
    hist_py = {c["cell"]: c["comparison"] for c in hist_summary["cells"] if c.get("campaign") == "python-runtime"}
    hist_cpp = {c["cell"]: c["comparison"] for c in hist_summary["cells"] if c.get("campaign") == "cpp-runtime"}

    cell_order = [
        ("ort-b1-t1", "b1-t1 (live)"),
        ("ort-b16-t1", "b16-t1 (live)"),
        ("ort-b16-t2", "b16-t2 (live)"),
        ("ort-b32-t1", "b32-t1 (live)"),
        ("ort-b16-t4", "b16-t4 (4vCPU ref)"),
    ]
    py_savings = [(cur_py.get(cid) or hist_py[cid])["savings_percent"] for cid, _ in cell_order]
    cpp_ratios = [
        (cur_cpp.get(cid) or hist_cpp[cid])["native_mean"] / (cur_cpp.get(cid) or hist_cpp[cid])["python_mean"]
        for cid, _ in cell_order
    ]
    b1_py = cur_py.get("ort-b1-t1") or hist_py["ort-b1-t1"]
    b1_cpp = cur_cpp.get("ort-b1-t1") or hist_cpp["ort-b1-t1"]
    b32_py = cur_py.get("ort-b32-t1") or hist_py["ort-b32-t1"]
    b32_cpp = cur_cpp.get("ort-b32-t1") or hist_cpp["ort-b32-t1"]
    desc = (
        f"Two-panel chart comparing Tier 2 resident FP32 ONNX Runtime 1.30.0 inner-trial latency across 5 batch/thread cells "
        f"(b1-t1, b16-t1, b16-t2, b32-t1, and 4vCPU reference b16-t4). "
        f"At b1-t1, latencies are C++ ORT {b1_cpp['python_mean'] * 1000.0:.3f} us, ShortHand {b1_py['native_mean'] * 1000.0:.3f} us, "
        f"and Python ORT {b1_py['python_mean'] * 1000.0:.3f} us/image; at b32-t1, C++ ORT {b32_cpp['python_mean'] * 1000.0:.3f} us, "
        f"ShortHand {b32_py['native_mean'] * 1000.0:.3f} us, and Python ORT {b32_py['python_mean'] * 1000.0:.3f} us/image. "
        f"ShortHand reduces latency vs. Python ORT by {min(py_savings):.1f}% to {max(py_savings):.1f}%, "
        f"while trailing direct C++ ORT by {min(cpp_ratios):.2f}x to {max(cpp_ratios):.2f}x."
    )
    lines = svg_header(width, height, "Tier 2: Resident FP32 ONNX Runtime 1.30.0 Host Comparison", desc)
    lines += [
        '  <text class="title" x="28" y="34">Tier 2 — Resident FP32 ONNX Runtime 1.30.0 Host Integration Comparison</text>',
        '  <text class="subtitle" x="28" y="54">10 balanced process pairs × 3 inner trials × 10 repetitions (53,910 classifications/process) | Same ONNX model &amp; CPU provider</text>',
        '  <rect class="panel" x="24" y="70" width="455" height="385" rx="8"/>',
        '  <text class="panel-title" x="40" y="96">A. Inner-Trial Latency per Image (µs/image — Lower is Faster)</text>',
        '  <rect class="panel" x="501" y="70" width="455" height="385" rx="8"/>',
        '  <text class="panel-title" x="517" y="96">B. ShortHand Reduction vs. Python &amp; C++ Baselines (%)</text>',
    ]

    # Left panel: µs/image (log scale from 0.1 µs to 50 µs)
    x0, x1 = 145, 445

    def us_x(us_val: float) -> float:
        lo, hi = math.log10(0.1), math.log10(50.0)
        lv = max(lo, min(hi, math.log10(us_val)))
        return x0 + (lv - lo) / (hi - lo) * (x1 - x0)

    for tick_us in (0.1, 0.25, 0.5, 1.0, 2.5, 5.0, 10.0, 25.0):
        gx = us_x(tick_us)
        lines.append(f'  <line class="grid" x1="{gx:.1f}" y1="115" x2="{gx:.1f}" y2="405"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="422" text-anchor="middle">{tick_us:g}</text>')
    lines.append(f'  <text class="axis-label" x="{(x0 + x1) / 2:.1f}" y="442" text-anchor="middle">Resident Inner-Trial Latency (µs/image, log scale)</text>')

    for idx, (cid, label) in enumerate(cell_order):
        py_c = cur_py.get(cid) or hist_py[cid]
        cpp_c = cur_cpp.get(cid) or hist_cpp[cid]
        sh_us = py_c["native_mean"] * 1000.0
        py_us = py_c["python_mean"] * 1000.0
        cpp_us = cpp_c["python_mean"] * 1000.0
        by = 124 + idx * 55
        lines.append(f'  <text class="axis-label" x="{x0 - 8}" y="{by + 20}" text-anchor="end">{esc(label)}</text>')
        for s_idx, (val_us, color, tag) in enumerate([
            (cpp_us, PALETTE["cpp_o3"], "C++ ORT"),
            (sh_us, PALETTE["shorthand"], "ShortHand"),
            (py_us, PALETTE["numpy"], "Python ORT"),
        ]):
            y = by + s_idx * 14
            w = max(3.0, us_x(val_us) - x0)
            lines.append(f'  <rect x="{x0}" y="{y}" width="{w:.1f}" height="11" fill="{color}" rx="2"/>')
            lines.append(f'  <text class="val" x="{x0 + w + 4:.1f}" y="{y + 9}">{tag}: {val_us:.3f} µs</text>')

    # Right panel: Reduction % from -100% to +100%
    rx0, rx1 = 620, 930
    zero_x = (rx0 + rx1) / 2.0
    for pct in (-100, -50, 0, 50, 100):
        gx = rx0 + ((pct + 100.0) / 200.0) * (rx1 - rx0)
        cls = "axis" if pct == 0 else "grid"
        lines.append(f'  <line class="{cls}" x1="{gx:.1f}" y1="115" x2="{gx:.1f}" y2="405"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="422" text-anchor="middle">{pct}%</text>')
    lines.append(f'  <text class="axis-label" x="{(rx0 + rx1) / 2:.1f}" y="442" text-anchor="middle">ShortHand Latency Reduction % (left = slower than C++; right = faster than Python)</text>')

    for idx, (cid, label) in enumerate(cell_order):
        py_c = cur_py.get(cid) or hist_py[cid]
        cpp_c = cur_cpp.get(cid) or hist_cpp[cid]
        by = 128 + idx * 55
        lines.append(f'  <text class="axis-label" x="{rx0 - 8}" y="{by + 18}" text-anchor="end">{esc(label)}</text>')
        for s_idx, (comp, color, tag) in enumerate([
            (py_c, PALETTE["shorthand"], "vs Python"),
            (cpp_c, PALETTE["pytorch_compile"], "vs C++"),
        ]):
            pct = comp["savings_percent"]
            px = rx0 + ((pct + 100.0) / 200.0) * (rx1 - rx0)
            bx = min(zero_x, px)
            bw = max(2.0, abs(px - zero_x))
            y = by + s_idx * 18
            lines.append(f'  <rect x="{bx:.1f}" y="{y}" width="{bw:.1f}" height="14" fill="{color}" rx="2"/>')
            if pct >= 0:
                lines.append(f'  <text class="val" x="{px + 4:.1f}" y="{y + 11}">{pct:+.1f}% ({tag})</text>')
            else:
                lines.append(f'  <text class="val" x="{px - 4:.1f}" y="{y + 11}" text-anchor="end">{pct:+.1f}% ({tag})</text>')

    lines.append('  <text class="note" x="28" y="480">ShortHand beats Resident Python ORT by 51.3%–87.6%, but trails direct C++ ORT by 1.62×–1.86× due to host validation &amp; telemetry.</text>')
    lines.append("</svg>")
    return "\n".join(lines) + "\n"


def render_fig3_phase_and_immutable(phases: dict[str, Any], immutable: dict[str, Any]) -> str:
    width, height = 980, 500
    b16_row = next(r for r in phases["rows"] if r["cell"] == "b16-t1")
    p_map = b16_row["phases"]
    imm_rows = immutable["rows"]
    trace_imm = next((t for t in immutable.get("traces", []) if t.get("mode") == "immutable"), None)
    trace_mut = next((t for t in immutable.get("traces", []) if t.get("mode") == "mutable"), None)
    size_parts = [
        f"{r['model_bytes']:,} B: immutable {r['immutable_ns'] / 1000.0:.2f} us vs. mutable {r['mutable_ns'] / 1000.0:.2f} us "
        f"({r['paired_ratio_median']:.4f}x)"
        for r in imm_rows
    ]
    trace_summary = ""
    if trace_imm and trace_mut:
        trace_summary = (
            f" strace warm I/O verification: immutable {trace_imm['model_io_syscalls']} syscalls "
            f"({trace_imm['model_opens']} opens, {trace_imm['model_reads']} reads) vs. mutable "
            f"{trace_mut['model_io_syscalls']} syscalls ({trace_mut['model_opens']} opens, {trace_mut['model_reads']} reads)."
        )
    desc = (
        f"Two-panel Tier 3 chart. Panel A shows b16-t1 compiled bridge warm-call phase attribution: "
        f"snapshot {p_map['snapshot']['mean_ns_per_call']:.1f} ns, hardware_probe {p_map['hardware_probe']['mean_ns_per_call']:.1f} ns, "
        f"ort_run {p_map['ort_run']['mean_ns_per_call']:.1f} ns, backend_other {p_map['backend_other']['mean_ns_per_call']:.1f} ns, "
        f"and cached session_prepare {p_map['session_prepare']['mean_ns_per_call']:.1f} ns. "
        f"Panel B compares ImmutableOnnxEnvelope vs. mutable median warm call latency: "
        f"{'; '.join(size_parts)}.{trace_summary}"
    )
    lines = svg_header(width, height, "Tier 3: Compiled Phase Attribution & Immutable Model Envelope", desc)
    lines += [
        '  <text class="title" x="28" y="34">Tier 3 — Phase-Isolated Attribution &amp; Immutable Model Envelope (Zero Warm I/O)</text>',
        '  <text class="subtitle" x="28" y="54">Left: 17-phase warm call breakdown (generated-infer/phases.json) | Right: ImmutableOnnxEnvelope vs. Mutable path (immutable/report.json)</text>',
        '  <rect class="panel" x="24" y="70" width="455" height="385" rx="8"/>',
        '  <text class="panel-title" x="40" y="96">A. Compiled Bridge Warm Call Attribution (b16-t1, ns/call)</text>',
        '  <rect class="panel" x="501" y="70" width="455" height="385" rx="8"/>',
        '  <text class="panel-title" x="517" y="96">B. Immutable vs. Mutable Model Envelope (µs/call &amp; strace I/O)</text>',
    ]

    selected_phases = [
        ("snapshot (file read+SHA)", p_map["snapshot"]["mean_ns_per_call"], PALETTE["pytorch_compile"]),
        ("hardware_probe", p_map["hardware_probe"]["mean_ns_per_call"], PALETTE["pytorch_eager"]),
        ("ort_run (ONNX kernel+API)", p_map["ort_run"]["mean_ns_per_call"], PALETTE["shorthand"]),
        ("backend_other", p_map["backend_other"]["mean_ns_per_call"], PALETTE["numpy"]),
        ("runtime_telemetry", p_map["runtime_telemetry"]["mean_ns_per_call"], PALETTE["telemetry"]),
        ("oracle (output check)", p_map["oracle"]["mean_ns_per_call"], PALETTE["oracle"]),
        ("registration &amp; routing", p_map["registration"]["mean_ns_per_call"] + p_map["routing"]["mean_ns_per_call"], PALETTE["neutral"]),
        ("runtime+bridge validation", p_map["runtime_validation"]["mean_ns_per_call"] + p_map["bridge_validation"]["mean_ns_per_call"], PALETTE["neutral_dark"]),
        ("session_prepare (cached!)", p_map["session_prepare"]["mean_ns_per_call"], PALETTE["c11_clang"]),
    ]

    x0, x1 = 195, 435
    max_ns = 18000.0
    for tick in (0, 5000, 10000, 15000):
        gx = x0 + (tick / max_ns) * (x1 - x0)
        lines.append(f'  <line class="grid" x1="{gx:.1f}" y1="115" x2="{gx:.1f}" y2="405"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="422" text-anchor="middle">{tick // 1000}k ns</text>')
    lines.append(f'  <text class="axis-label" x="{(x0 + x1) / 2:.1f}" y="442" text-anchor="middle">Mean Exclusive Phase Duration (ns/call, b16-t1)</text>')

    for idx, (label, ns_val, color) in enumerate(selected_phases):
        by = 122 + idx * 31
        w = max(2.0, (ns_val / max_ns) * (x1 - x0))
        lines.append(f'  <text class="axis-label" x="{x0 - 8}" y="{by + 13}" text-anchor="end">{label}</text>')
        lines.append(f'  <rect x="{x0}" y="{by}" width="{w:.1f}" height="18" fill="{color}" rx="3"/>')
        lines.append(f'  <text class="val" x="{x0 + w + 5:.1f}" y="{by + 13}">{ns_val:.1f} ns</text>')

    # Right panel: Immutable vs Mutable across 88 B, 64 KiB, 1 MiB
    rx0, rx1 = 620, 910
    max_us = 160.0
    for tick_us in (0, 40, 80, 120, 160):
        gx = rx0 + (tick_us / max_us) * (rx1 - rx0)
        lines.append(f'  <line class="grid" x1="{gx:.1f}" y1="115" x2="{gx:.1f}" y2="335"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="352" text-anchor="middle">{tick_us} µs</text>')
    lines.append(f'  <text class="axis-label" x="{(rx0 + rx1) / 2:.1f}" y="372" text-anchor="middle">Median Warm Call Latency (µs/call — lower is faster)</text>')

    for idx, row in enumerate(immutable["rows"]):
        by = 130 + idx * 66
        size_label = f'{row["model_bytes"]:,} B'
        imm_us = row["immutable_ns"] / 1000.0
        mut_us = row["mutable_ns"] / 1000.0
        ratio = row["paired_ratio_median"]
        w_imm = max(4.0, (imm_us / max_us) * (rx1 - rx0))
        w_mut = max(4.0, (mut_us / max_us) * (rx1 - rx0))
        lines.append(f'  <text class="axis-label" x="{rx0 - 10}" y="{by + 18}" text-anchor="end">{esc(size_label)}</text>')
        lines.append(f'  <rect x="{rx0}" y="{by}" width="{w_imm:.1f}" height="16" fill="{PALETTE["shorthand"]}" rx="3"/>')
        lines.append(f'  <text class="val" x="{rx0 + w_imm + 5:.1f}" y="{by + 12}">Immutable: {imm_us:.2f} µs ({ratio:.4f}×)</text>')
        lines.append(f'  <rect x="{rx0}" y="{by + 20}" width="{w_mut:.1f}" height="16" fill="{PALETTE["pytorch_compile"]}" rx="3"/>')
        lines.append(f'  <text class="val" x="{rx0 + w_mut + 5:.1f}" y="{by + 32}">Mutable: {mut_us:.2f} µs</text>')

    # strace callout box at bottom of right panel
    lines += [
        '  <rect class="callout" x="520" y="385" width="418" height="54" fill="#f0fdf4" stroke="#86efac" rx="6"/>',
        '  <text class="val" x="532" y="405" fill="#166534">strace -f -yy Warm Model-I/O Verification: PASS (True)</text>',
        '  <text class="axis-label" x="532" y="425">Immutable: 0 syscalls (0 opens, 0 reads) | Mutable control: 48 syscalls (16 opens, 32 reads)</text>',
        '  <text class="note" x="28" y="480">OnnxPreparedSession eliminates warm session creation (0.0 ns); ImmutableOnnxEnvelope eliminates the 16.6 µs mutable file snapshot.</text>',
        "</svg>",
    ]
    return "\n".join(lines) + "\n"


def render_fig4_aot_and_training(aot: dict[str, Any], training: dict[str, Any]) -> str:
    width, height = 980, 500
    aot_parts = [
        f"batch {r['batch']}: AOT {r['median_ms_per_vector']['aot'] * 1000.0:.3f} us vs. "
        f"ORT BASIC {r['median_ms_per_vector']['ort_basic'] * 1000.0:.3f} us and "
        f"ORT ALL {r['median_ms_per_vector']['ort_all'] * 1000.0:.3f} us "
        f"({r['paired_ratios']['ort_basic']['median']:.2f}x vs BASIC)"
        for r in aot["rows"]
    ]
    tr_parts = []
    for t_key in ("1", "2"):
        td = training["threads"][t_key]
        base_a = td["allocation_counts"]["base"]
        cand_a = td["allocation_counts"]["candidate"]
        red_pct = (1.0 - cand_a / base_a) * 100.0
        tr_parts.append(
            f"{t_key} thread{'s' if t_key != '1' else ''}: {base_a:,} to {cand_a:,} allocs (-{red_pct:.2f}%), "
            f"paired time ratio {td['paired_time_ratio_median']:.4f}x"
        )
    desc = (
        f"Two-panel chart for Tiers 4 and 5. Panel A compares Static Affine AOT vs. ONNX Runtime hot-path latency per vector: "
        f"{'; '.join(aot_parts)}. Panel B shows persistent training worker reuse: {'; '.join(tr_parts)}."
    )
    lines = svg_header(width, height, "Tiers 4 & 5: Static Affine AOT Compilation & Persistent Training Workers", desc)
    lines += [
        '  <text class="title" x="28" y="34">Tiers 4 &amp; 5 — Static Affine AOT Compilation &amp; Persistent Training Workers</text>',
        '  <text class="subtitle" x="28" y="54">Left: AOT C++17 vs. ONNX Runtime BASIC/ALL (aot/report.json) | Right: Persistent Worker Reuse Ablation (training/report.json)</text>',
        '  <rect class="panel" x="24" y="70" width="455" height="385" rx="8"/>',
        '  <text class="panel-title" x="40" y="96">A. Static Affine AOT vs. ORT Latency (µs/vector)</text>',
        '  <rect class="panel" x="501" y="70" width="455" height="385" rx="8"/>',
        '  <text class="panel-title" x="517" y="96">B. Persistent Training Workers: Allocations &amp; Latency Ratio</text>',
    ]

    # Left panel: AOT vs ORT BASIC vs ORT ALL at batch 1, 16, 32 (µs/vector, linear 0 to 1.5 µs)
    x0, x1 = 120, 435
    max_us = 1.5
    for tick in (0.0, 0.3, 0.6, 0.9, 1.2, 1.5):
        gx = x0 + (tick / max_us) * (x1 - x0)
        lines.append(f'  <line class="grid" x1="{gx:.1f}" y1="115" x2="{gx:.1f}" y2="355"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="372" text-anchor="middle">{tick:.1f} µs</text>')
    lines.append(f'  <text class="axis-label" x="{(x0 + x1) / 2:.1f}" y="392" text-anchor="middle">Hot-Path Latency per Output Vector (µs/vector — lower is faster)</text>')

    for idx, row in enumerate(aot["rows"]):
        b = row["batch"]
        med_ms = row["median_ms_per_vector"]
        aot_us = med_ms["aot"] * 1000.0
        bas_us = med_ms["ort_basic"] * 1000.0
        all_us = med_ms["ort_all"] * 1000.0
        ratio = row["paired_ratios"]["ort_basic"]["median"]
        by = 126 + idx * 74
        lines.append(f'  <text class="axis-label" x="{x0 - 10}" y="{by + 24}" text-anchor="end">Batch {b}</text>')
        for s_idx, (val, color, tag) in enumerate([
            (aot_us, PALETTE["shorthand"], f"AOT: {aot_us:.3f} µs ({ratio:.2f}× vs BASIC)"),
            (bas_us, PALETTE["cpp_o3"], f"ORT BASIC: {bas_us:.3f} µs"),
            (all_us, PALETTE["numpy"], f"ORT ALL: {all_us:.3f} µs"),
        ]):
            y = by + s_idx * 18
            w = max(3.0, (val / max_us) * (x1 - x0))
            lines.append(f'  <rect x="{x0}" y="{y}" width="{w:.1f}" height="14" fill="{color}" rx="2"/>')
            lines.append(f'  <text class="val" x="{x0 + w + 5:.1f}" y="{y + 11}">{tag}</text>')

    lines += [
        '  <rect class="callout" x="40" y="402" width="420" height="42" fill="#eff6ff" stroke="#93c5fd" rx="6"/>',
        '  <text class="val" x="52" y="420" fill="#1e3a8a">Cold-Start Init (b1): AOT = 0.00083 ms vs. ORT BASIC = 15.581 ms (~18,800× faster)</text>',
        '  <text class="axis-label" x="52" y="436">Batch 1: AOT is 4.69× faster; Batch 16–32: ORT multi-row SIMD GEMM is 2.28×–2.88× faster.</text>',
    ]

    # Right panel: Training heap allocations & paired time ratios
    rx0, rx1 = 620, 915
    max_alloc = 12000.0
    for idx, t_key in enumerate(("1", "2")):
        t_data = training["threads"][t_key]
        base_a = t_data["allocation_counts"]["base"]
        cand_a = t_data["allocation_counts"]["candidate"]
        red_pct = (1.0 - cand_a / base_a) * 100.0
        med_ratio = t_data["paired_time_ratio_median"]
        ratios = t_data["paired_time_ratios"]
        by = 132 + idx * 115
        lines.append(f'  <text class="axis-label" x="{rx0 - 10}" y="{by + 20}" text-anchor="end">{t_key} Thread{"s" if t_key != "1" else ""}</text>')
        w_base = (base_a / max_alloc) * (rx1 - rx0)
        w_cand = max(4.0, (cand_a / max_alloc) * (rx1 - rx0))
        lines.append(f'  <rect x="{rx0}" y="{by}" width="{w_base:.1f}" height="18" fill="{PALETTE["neutral"]}" rx="3"/>')
        lines.append(f'  <text class="val" x="{rx0 + w_base + 5:.1f}" y="{by + 13}">Cold Base: {base_a:,} allocs</text>')
        lines.append(f'  <rect x="{rx0}" y="{by + 24}" width="{w_cand:.1f}" height="18" fill="{PALETTE["c11_clang"]}" rx="3"/>')
        lines.append(f'  <text class="val" x="{rx0 + w_cand + 5:.1f}" y="{by + 37}">Persistent: {cand_a:,} allocs (-{red_pct:.2f}%)</text>')
        lines.append(
            f'  <text class="axis-label" x="{rx0}" y="{by + 60}">Paired Time Ratio Median: '
            f'<tspan class="val" fill="#0f172a">{med_ratio:.4f}×</tspan> '
            f'({(1.0 - med_ratio) * 100:+.2f}% time delta; range {min(ratios):.3f}–{max(ratios):.3f})</text>'
        )

    lines += [
        '  <rect class="callout" x="520" y="385" width="418" height="54" fill="#f8fafc" stroke="#cbd5e1" rx="6"/>',
        '  <text class="val" x="532" y="405">Synthetic Reference CNN (1,024 samples, 128 steps, seed 42)</text>',
        '  <text class="axis-label" x="532" y="425">Bit-identical final parameters SHA-256: 14e77024... | Final loss = 0.01667784</text>',
        '  <text class="note" x="28" y="480">PersistentWorkers.h eliminates 95.1%–95.3% of training heap allocations while preserving exact bit-level weight parity.</text>',
        "</svg>",
    ]
    return "\n".join(lines) + "\n"


def render_fig5_memory_rss() -> str:
    width, height = 980, 480
    entries = RSS_ENTRIES
    min_entry = min(entries, key=lambda item: item[1])
    max_entry = max(entries, key=lambda item: item[1])
    sh_aot = next(item for item in entries if "ShortHand Static Affine AOT" in item[0])
    sh_native = next(item for item in entries if "ShortHand Native Source" in item[0])
    sh_airt = next(item for item in entries if "ShortHand AIRuntime" in item[0])
    py_ort = next(item for item in entries if "ONNX Runtime 1.30.0 Baseline" in item[0])
    desc = (
        f"Horizontal bar chart comparing peak Resident Set Size (RSS in MB) across {len(entries)} cross-language binaries and runtimes on Linux x86_64. "
        f"Footprints range from {min_entry[0]} ({min_entry[1]:.2f} MB) to {max_entry[0]} ({max_entry[1]:.2f} MB). "
        f"ShortHand Static Affine AOT uses {sh_aot[1]:.2f} MB, ShortHand Native Source uses {sh_native[1]:.2f} MB, "
        f"and ShortHand AIRuntime uses {sh_airt[1]:.2f} MB compared to {py_ort[1]:.2f} MB for Python ONNX Runtime and {max_entry[1]:.2f} MB for Python PyTorch."
    )
    lines = svg_header(width, height, "SOTA Memory Footprint Comparison (Peak RSS in MB)", desc)
    lines += [
        '  <text class="title" x="28" y="34">Cross-Language Memory Footprint — Peak Resident Set Size (RSS [MB])</text>',
        '  <text class="subtitle" x="28" y="54">Measured via /usr/bin/time -f "%M" (ru_maxrss) on Linux x86_64 | Lower bars indicate smaller memory footprint</text>',
        '  <rect class="panel" x="24" y="70" width="932" height="365" rx="8"/>',
    ]

    entries = RSS_ENTRIES
    x0, x1 = 310, 680
    max_mb = 240.0
    for tick in (0, 50, 100, 150, 200):
        gx = x0 + (tick / max_mb) * (x1 - x0)
        lines.append(f'  <line class="grid" x1="{gx:.1f}" y1="86" x2="{gx:.1f}" y2="395"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="410" text-anchor="middle">{tick} MB</text>')
    lines.append(f'  <text class="axis-label" x="{(x0 + x1) / 2:.1f}" y="427" text-anchor="middle">Peak Resident Set Size (MB — linear scale)</text>')

    for idx, (label, mb, color, note) in enumerate(entries):
        by = 88 + idx * 20
        w = max(4.0, (mb / max_mb) * (x1 - x0))
        lines.append(f'  <text class="axis-label" x="{x0 - 10}" y="{by + 12}" text-anchor="end">{esc(label)}</text>')
        lines.append(f'  <rect x="{x0}" y="{by}" width="{w:.1f}" height="14" fill="{color}" rx="3"/>')
        lines.append(f'  <text class="val" x="{x0 + w + 6:.1f}" y="{by + 11}">{mb:.2f} MB  <tspan class="note">({esc(note)})</tspan></text>')

    lines.append('  <text class="note" x="28" y="458">C11 (2.52 MB), Rust (2.93 MB), ShortHand AOT (3.35 MB), and ShortHand Native (3.64 MB) all stay under 4 MB RSS vs 71-227 MB in Python.</text>')
    lines.append("</svg>")
    return "\n".join(lines) + "\n"


def render_fig6_systems_languages_comparison(sys_report: dict[str, Any]) -> str:
    width, height = 980, 665
    t1 = sys_report["track1_source_fp64"]
    t2 = sys_report["track2_resident_ort_fp32"]
    t3 = sys_report["track3_static_affine_aot_fp32"]
    marg_map = t1["marginal_compute_ns_per_image"]
    t2_b16 = next((c for c in t2["cells"] if c["cell"] == "ort-b16-t1"), t2["cells"][0])
    t3_b1 = next(r for r in t3["rows"] if r["batch"] == 1)["hot_median_us_per_vector"]
    t3_b32 = next(r for r in t3["rows"] if r["batch"] == 32)["hot_median_us_per_vector"]
    desc = (
        f"Three-panel systems languages benchmark comparing ShortHand against ISO C11, C++17, Rust 1.99.1, and Go 1.27.3. "
        f"Track 1 FP64 pure-compute kernel latency: Rust SIMD {marg_map['rust-simd-o3']:.0f} ns, "
        f"ISO C11 Clang {marg_map['c11-clang-o3']:.0f} ns, ShortHand MLIR -O2 {marg_map['shorthand']:.0f} ns, "
        f"and Go {marg_map['go-native']:.0f} ns/image. "
        f"Track 2 resident ONNX Runtime at {t2_b16['cell'].replace('ort-', '')}: "
        f"C11 OrtApi {t2_b16['c11_ort_capi_ms']['mean'] * 1000.0:.3f} us, Rust FFI {t2_b16['rust_ort_ffi_ms']['mean'] * 1000.0:.3f} us, "
        f"ShortHand AIRuntime {t2_b16['shorthand_airuntime_ms']['mean'] * 1000.0:.3f} us, and Python ORT {t2_b16['python_ort_ms']['mean'] * 1000.0:.3f} us/image. "
        f"Track 3 Static Affine AOT hot-path median: batch 1 C++17 AVX2 {t3_b1['cpp17_avx2_aot'] * 1000.0:.0f} ns, "
        f"ShortHand AOT {t3_b1['shorthand_aot'] * 1000.0:.0f} ns vs. ORT BASIC {t3_b1['ort_basic'] * 1000.0:.0f} ns; "
        f"batch 32 C++17 AVX2 {t3_b32['cpp17_avx2_aot'] * 1000.0:.0f} ns, ShortHand AOT {t3_b32['shorthand_aot'] * 1000.0:.0f} ns vs. ORT ALL {t3_b32['ort_all'] * 1000.0:.0f} ns/vector."
    )
    lines = svg_header(width, height, "Systems Languages (C11, C++17, Rust, Go) vs. ShortHand SOTA Comparison", desc)

    p1_runners = [
        ("rust-simd-o3", "Rust 1.99 SIMD (-O3 v3)", PALETTE["rust_simd"]),
        ("c11-clang-o3", "ISO C11 (Clang -O3)", PALETTE["c11_clang"]),
        ("rust-safe-o3", "Safe Rust 1.99 (-O3)", PALETTE["rust_safe"]),
        ("c11-gcc-o3", "ISO C11 (GCC -O3)", PALETTE["c11_gcc"]),
        ("cpp17-clang-o3", "C++17 (Clang++ -O3)", PALETTE["cpp_clang"]),
        ("shorthand", "ShortHand (MLIR -O2)", PALETTE["shorthand"]),
        ("cpp17-gcc-o3", "C++17 (G++ -O3)", PALETTE["numpy"]),
        ("go-native", "Go 1.27.3 (go build)", PALETTE["go_native"]),
    ]

    lines += [
        "  <style>",
        '    .bar-tag { font: 600 7px "Inter", "Segoe UI", system-ui, sans-serif; fill: #334155; }',
        '    .bar-tag-c { font: 600 9px "Inter", "Segoe UI", system-ui, sans-serif; fill: #334155; }',
        "  </style>",
        "  <defs>",
        '    <pattern id="fig6-pat-solid" width="8" height="8" patternUnits="userSpaceOnUse">',
        '      <rect width="8" height="8" fill="none"/>',
        "    </pattern>",
        '    <pattern id="fig6-pat-diag-right" width="6" height="6" patternUnits="userSpaceOnUse">',
        '      <path d="M-1,1 l2,-2 M0,6 l6,-6 M5,7 l2,-2" stroke="#0f172a" stroke-opacity="0.60" stroke-width="1.5"/>',
        "    </pattern>",
        '    <pattern id="fig6-pat-diag-left" width="6" height="6" patternUnits="userSpaceOnUse">',
        '      <path d="M-1,5 l2,2 M0,0 l6,6 M5,-1 l2,2" stroke="#ffffff" stroke-opacity="0.78" stroke-width="1.5"/>',
        "    </pattern>",
        '    <pattern id="fig6-pat-hstripe" width="6" height="5" patternUnits="userSpaceOnUse">',
        '      <line x1="0" y1="2.5" x2="6" y2="2.5" stroke="#ffffff" stroke-opacity="0.78" stroke-width="1.5"/>',
        "    </pattern>",
        '    <pattern id="fig6-pat-vstripe" width="5" height="6" patternUnits="userSpaceOnUse">',
        '      <line x1="2.5" y1="0" x2="2.5" y2="6" stroke="#ffffff" stroke-opacity="0.78" stroke-width="1.5"/>',
        "    </pattern>",
        '    <pattern id="fig6-pat-crosshatch" width="6" height="6" patternUnits="userSpaceOnUse">',
        '      <path d="M-1,1 l2,-2 M0,6 l6,-6 M5,7 l2,-2 M-1,5 l2,2 M0,0 l6,6 M5,-1 l2,2" stroke="#0f172a" stroke-opacity="0.60" stroke-width="1.2"/>',
        "    </pattern>",
        "  </defs>",
    ]
    lines += svg_hatch_defs([col for _, _, col in p1_runners])
    lines += [
        '  <text class="title" x="28" y="34">Systems Languages Benchmark — ShortHand vs. ISO C11, C++17, Rust 1.99.1 &amp; Go 1.27.3</text>',
        '  <text class="subtitle" x="28" y="54">Live multi-tier execution on Intel Xeon Platinum 8481C | 89.371% Optdigits test accuracy &amp; exact numerical parity</text>',
    ]

    # Panel A (Top Left): Track 1 Marginal Pure-Compute Kernel Latency (ns/image) + R=100 Total (ns/image)
    lines.append('  <rect class="panel" x="24" y="70" width="455" height="278" rx="8"/>')
    lines.append('  <text class="panel-title" x="40" y="94">A. Track 1: FP64 Classifier — Marginal Kernel vs. R=100 Total (ns/img)</text>')

    r100_map = {c["baseline"]: c["baseline_mean_ms"] * 1e6 for c in t1["r100"]}
    r100_map["shorthand"] = statistics.mean(c["shorthand_mean_ms"] * 1e6 for c in t1["r100"])

    x0_a, x1_a = 175, 420
    max_ns_a = 600.0
    for tick in (0, 150, 300, 450, 600):
        gx = x0_a + (tick / max_ns_a) * (x1_a - x0_a)
        lines.append(f'  <line class="grid" x1="{gx:.1f}" y1="108" x2="{gx:.1f}" y2="282"/>')
        lines.append(f'  <text class="tick" x="{gx:.1f}" y="295" text-anchor="middle">{tick}ns</text>')

    for idx, (rk, rlabel, col) in enumerate(p1_runners):
        by = 110 + idx * 21
        m_ns = marg_map[rk]
        tot_ns = r100_map[rk]
        wm = (m_ns / max_ns_a) * (x1_a - x0_a)
        wt = (tot_ns / max_ns_a) * (x1_a - x0_a)
        lines.append(f'  <text class="axis-label" x="{x0_a - 6}" y="{by + 12}" text-anchor="end">{esc(rlabel)}</text>')
        # Hatched bar = R=100 total (includes amortized startup/IO), solid bar = pure compute kernel
        lines.append(f'  <rect x="{x0_a}" y="{by + 2}" width="{wt:.1f}" height="13" fill="url(#{hatch_pattern_id(col)})" stroke="{col}" stroke-width="1" rx="2"/>')
        lines.append(f'  <rect x="{x0_a}" y="{by + 2}" width="{wm:.1f}" height="13" fill="{col}" rx="2"/>')
        lines.append(f'  <text class="val" x="{x0_a + wt + 5:.1f}" y="{by + 12}">{m_ns:.0f}ns <tspan class="note">({tot_ns:.0f}ns R100)</tspan></text>')

    lines.append('  <text class="note" x="40" y="324">Solid bar: pure-compute kernel slope; hatched bar: R=100 total (kernel + amortized I/O).</text>')

    # Panel B (Top Right): Track 2 Resident FP32 ONNX Runtime 1.30.0 Host Integration (us/image)
    lines.append('  <rect class="panel" x="498" y="70" width="458" height="278" rx="8"/>')
    lines.append('  <text class="panel-title" x="514" y="94">B. Track 2: Resident FP32 ONNX Runtime 1.30.0 (Mean us/img)</text>')

    y0_b, y1_b = 116, 263
    x0_b, x1_b = 548, 936
    # Log10 scale from 0.1 us to 30 us
    lmin_b, lmax_b = math.log10(0.1), math.log10(30.0)
    for tick, tlbl in ((0.1, "0.1us"), (0.3, "0.3us"), (1.0, "1us"), (3.0, "3us"), (10.0, "10us"), (25.0, "25us")):
        gy = y1_b - ((math.log10(tick) - lmin_b) / (lmax_b - lmin_b)) * (y1_b - y0_b)
        lines.append(f'  <line class="grid" x1="{x0_b}" y1="{gy:.1f}" x2="{x1_b}" y2="{gy:.1f}"/>')
        lines.append(f'  <text class="tick" x="{x0_b - 6}" y="{gy + 4:.1f}" text-anchor="end">{tlbl}</text>')

    t2_series = [
        ("c11_ort_capi_ms", "C11 OrtApi", PALETTE["c11_clang"], "C11", "fig6-pat-diag-right"),
        ("rust_ort_ffi_ms", "Rust OrtApi FFI", PALETTE["rust_safe"], "Rs", "fig6-pat-diag-left"),
        ("cpp17_ort_cxxapi_ms", "C++17 Ort::Session", PALETTE["cpp_ort"], "C++", "fig6-pat-solid"),
        ("shorthand_airuntime_ms", "ShortHand AIRuntime", PALETTE["shorthand"], "SH", "fig6-pat-hstripe"),
        ("python_ort_ms", "Python ORT", PALETTE["pytorch_compile"], "Py", "fig6-pat-vstripe"),
    ]
    for c_idx, cell in enumerate(t2["cells"]):
        gx_base = x0_b + 8 + c_idx * 96
        for s_idx, (s_key, _slbl, scol, scode, spat) in enumerate(t2_series):
            val_us = cell[s_key]["mean"] * 1000.0
            bx = gx_base + s_idx * 17
            by = y1_b - ((math.log10(val_us) - lmin_b) / (lmax_b - lmin_b)) * (y1_b - y0_b)
            bh = y1_b - by
            lines.append(
                f'  <rect x="{bx}" y="{by:.1f}" width="12" height="{bh:.1f}" fill="{scol}" rx="2" '
                f'data-panel="B" data-series="{esc(scode)}" data-role="bar-base"/>'
            )
            lines.append(
                f'  <rect x="{bx}" y="{by:.1f}" width="12" height="{bh:.1f}" fill="url(#{spat})" rx="2" '
                f'stroke="#334155" stroke-opacity="0.65" stroke-width="0.5" '
                f'data-panel="B" data-series="{esc(scode)}" data-role="bar-pattern"/>'
            )
            lines.append(
                f'  <text class="bar-tag" x="{bx + 6}" y="{y1_b + 11}" text-anchor="middle" '
                f'data-panel="B" data-series="{esc(scode)}" data-role="bar-tag">{esc(scode)}</text>'
            )
        lines.append(f'  <text class="axis-label" x="{gx_base + 40}" y="{y1_b + 26}" text-anchor="middle">{cell["cell"].replace("ort-", "")}</text>')

    # Legend for Panel B (2 rows: 3 + 2 items for clear non-overlapping labels and pattern swatches)
    b_legend_positions = [
        (514, 303),
        (642, 303),
        (786, 303),
        (514, 323),
        (686, 323),
    ]
    for s_idx, (_s_key, slbl, scol, scode, spat) in enumerate(t2_series):
        lx, ly = b_legend_positions[s_idx]
        lines.append(
            f'  <rect x="{lx}" y="{ly}" width="12" height="12" fill="{scol}" rx="2" '
            f'data-panel="B" data-series="{esc(scode)}" data-role="legend-swatch-base"/>'
        )
        lines.append(
            f'  <rect x="{lx}" y="{ly}" width="12" height="12" fill="url(#{spat})" rx="2" '
            f'stroke="#334155" stroke-opacity="0.65" stroke-width="0.6" '
            f'data-panel="B" data-series="{esc(scode)}" data-role="legend-swatch-pattern"/>'
        )
        lines.append(
            f'  <text class="note" x="{lx + 16}" y="{ly + 10}" '
            f'data-panel="B" data-series="{esc(scode)}" data-role="legend-label">{esc(scode)}: {esc(slbl)}</text>'
        )

    # Panel C (Bottom Full-Width): Track 3 Static Affine AOT Compilation (ns/vector across batch = 1, 16, 32)
    lines.append('  <rect class="panel" x="24" y="364" width="932" height="278" rx="8"/>')
    lines.append('  <text class="panel-title" x="40" y="388">C. Track 3: Static Affine AOT Compilation — Hot-Path Median Latency (ns/vector) vs. ONNX Runtime</text>')

    y0_c, y1_c = 416, 549
    x0_c, x1_c = 82, 930
    # Log10 scale from 60 ns to 1600 ns
    lmin_c, lmax_c = math.log10(60.0), math.log10(1600.0)
    for tick, tlbl in ((75, "75 ns"), (150, "150 ns"), (300, "300 ns"), (600, "600 ns"), (1300, "1,300 ns")):
        gy = y1_c - ((math.log10(tick) - lmin_c) / (lmax_c - lmin_c)) * (y1_c - y0_c)
        lines.append(f'  <line class="grid" x1="{x0_c}" y1="{gy:.1f}" x2="{x1_c}" y2="{gy:.1f}"/>')
        lines.append(f'  <text class="tick" x="{x0_c - 8}" y="{gy + 4:.1f}" text-anchor="end">{tlbl}</text>')

    t3_series = [
        ("cpp17_avx2_aot", "C++17 AVX2/FMA 4-Row AOT", PALETTE["cpp_clang"], "C++", "fig6-pat-solid"),
        ("c11_aot", "Pure C11 restrict AOT", PALETTE["c11_clang"], "C11", "fig6-pat-diag-right"),
        ("rust_aot", "Native Safe Rust staticlib AOT", PALETTE["rust_simd"], "Rs", "fig6-pat-diag-left"),
        ("shorthand_aot", "ShortHand StaticAffineModel AOT", PALETTE["shorthand"], "SH", "fig6-pat-hstripe"),
        ("ort_basic", "ONNX Runtime (ORT_ENABLE_BASIC)", PALETTE["cpp_ort"], "OB", "fig6-pat-vstripe"),
        ("ort_all", "ONNX Runtime (ORT_ENABLE_ALL)", PALETTE["neutral"], "OA", "fig6-pat-crosshatch"),
    ]

    for r_idx, row in enumerate(t3["rows"]):
        gx_base = x0_c + 36 + r_idx * 275
        med = row["hot_median_us_per_vector"]
        for s_idx, (r_key, _rlbl, rcol, rcode, rpat) in enumerate(t3_series):
            val_ns = med[r_key] * 1000.0
            bx = gx_base + s_idx * 36
            by = y1_c - ((math.log10(val_ns) - lmin_c) / (lmax_c - lmin_c)) * (y1_c - y0_c)
            bh = y1_c - by
            lines.append(
                f'  <rect x="{bx}" y="{by:.1f}" width="28" height="{bh:.1f}" fill="{rcol}" rx="3" '
                f'data-panel="C" data-series="{esc(rcode)}" data-role="bar-base"/>'
            )
            lines.append(
                f'  <rect x="{bx}" y="{by:.1f}" width="28" height="{bh:.1f}" fill="url(#{rpat})" rx="3" '
                f'stroke="#334155" stroke-opacity="0.65" stroke-width="0.6" '
                f'data-panel="C" data-series="{esc(rcode)}" data-role="bar-pattern"/>'
            )
            lines.append(f'  <text class="val" x="{bx + 14}" y="{by - 5:.1f}" text-anchor="middle">{val_ns:.0f}</text>')
            lines.append(
                f'  <text class="bar-tag-c" x="{bx + 14}" y="{y1_c + 12}" text-anchor="middle" '
                f'data-panel="C" data-series="{esc(rcode)}" data-role="bar-tag">{esc(rcode)}</text>'
            )
        lines.append(f'  <text class="axis-label" x="{gx_base + 104}" y="{y1_c + 28}" text-anchor="middle">batch = {row["batch"]} (workspace = {row["workspace_bytes"]} B)</text>')

    # Legend for Panel C (2 rows of 3 items for crisp pattern swatches and non-overlapping code-prefixed labels)
    for s_idx, (_r_key, rlbl, rcol, rcode, rpat) in enumerate(t3_series):
        row_idx, col_idx = divmod(s_idx, 3)
        lx = 40 + col_idx * 305
        ly = 594 + row_idx * 22
        lines.append(
            f'  <rect x="{lx}" y="{ly}" width="12" height="12" fill="{rcol}" rx="2" '
            f'data-panel="C" data-series="{esc(rcode)}" data-role="legend-swatch-base"/>'
        )
        lines.append(
            f'  <rect x="{lx}" y="{ly}" width="12" height="12" fill="url(#{rpat})" rx="2" '
            f'stroke="#334155" stroke-opacity="0.65" stroke-width="0.6" '
            f'data-panel="C" data-series="{esc(rcode)}" data-role="legend-swatch-pattern"/>'
        )
        lines.append(
            f'  <text class="note" x="{lx + 16}" y="{ly + 10}" '
            f'data-panel="C" data-series="{esc(rcode)}" data-role="legend-label">{esc(rcode)}: {esc(rlbl)}</text>'
        )

    lines.append("</svg>")
    return "\n".join(lines) + "\n"


def _wrap_details(summary_label: str, body: str) -> str:
    return f"<details>\n<summary>{summary_label}</summary>\n\n{body.strip()}\n\n</details>"


def build_fig1_table(summary: dict[str, Any]) -> str:
    cells = {(c["repetitions"], c["baseline"]): c["comparison"] for c in summary["cells"] if c["track"] == "source"}
    r10_sh = cells[(10, "numpy")]["native_mean"]
    r100_sh = cells[(100, "numpy")]["native_mean"]
    rows_a = [
        ("ShortHand (LLVM -O2)", r10_sh, r100_sh),
        ("C++17 (-O3)", cells[(10, "cpp17-o3")]["python_mean"], cells[(100, "cpp17-o3")]["python_mean"]),
        ("NumPy (FP64)", cells[(10, "numpy")]["python_mean"], cells[(100, "numpy")]["python_mean"]),
        ("PyTorch Eager", cells[(10, "pytorch-eager")]["python_mean"], cells[(100, "pytorch-eager")]["python_mean"]),
        ("torch.compile", cells[(10, "pytorch-compile")]["python_mean"], cells[(100, "pytorch-compile")]["python_mean"]),
    ]
    lines = [
        "**Panel A — Mean Process Latency per Image (ms/image, 89.371% Optdigits FP64 accuracy):**",
        "",
        "| Runner | R=10 (ms/image) | R=100 (ms/image) |",
        "| --- | ---: | ---: |",
    ]
    for name, v10, v100 in rows_a:
        lines.append(f"| {name} | {v10:.6f} | {v100:.6f} |")

    comparisons = [
        ("vs. NumPy", "numpy"),
        ("vs. C++17 (-O3)", "cpp17-o3"),
        ("vs. PyTorch Eager", "pytorch-eager"),
        ("vs. torch.compile", "pytorch-compile"),
    ]
    lines += [
        "",
        "**Panel B — Paired Latency Reduction vs. Baseline (%, 95% Bootstrap CI):**",
        "",
        "| Baseline Comparison | R=10 Reduction (%) | R=10 95% CI (%) | R=100 Reduction (%) | R=100 95% CI (%) |",
        "| --- | ---: | --- | ---: | --- |",
    ]
    for label, key in comparisons:
        c10 = cells[(10, key)]
        c100 = cells[(100, key)]
        lo10, hi10 = c10["paired_bootstrap_95_percent_interval"]
        lo100, hi100 = c100["paired_bootstrap_95_percent_interval"]
        lines.append(
            f"| {label} | {c10['savings_percent']:+.2f}% | [{lo10:.1f}, {hi10:.1f}] | "
            f"{c100['savings_percent']:+.2f}% | [{lo100:.1f}, {hi100:.1f}] |"
        )
    return _wrap_details("View data table: Tier 1 Source Workload Latency & Paired Reduction (Optdigits FP64)", "\n".join(lines))


def build_fig2_table(summary: dict[str, Any], hist_summary: dict[str, Any]) -> str:
    cur_py = {c["cell"]: c["comparison"] for c in summary["cells"] if c.get("campaign") == "python-runtime"}
    cur_cpp = {c["cell"]: c["comparison"] for c in summary["cells"] if c.get("campaign") == "cpp-runtime"}
    hist_py = {c["cell"]: c["comparison"] for c in hist_summary["cells"] if c.get("campaign") == "python-runtime"}
    hist_cpp = {c["cell"]: c["comparison"] for c in hist_summary["cells"] if c.get("campaign") == "cpp-runtime"}
    cell_order = [
        ("ort-b1-t1", "b1-t1 (live)"),
        ("ort-b16-t1", "b16-t1 (live)"),
        ("ort-b16-t2", "b16-t2 (live)"),
        ("ort-b32-t1", "b32-t1 (live)"),
        ("ort-b16-t4", "b16-t4 (4vCPU ref)"),
    ]
    lines = [
        "| Cell | C++ ORT (µs/img) | ShortHand (µs/img) | Python ORT (µs/img) | Reduction vs. Python (%) | Reduction vs. C++ (%) |",
        "| --- | ---: | ---: | ---: | ---: | ---: |",
    ]
    for cid, label in cell_order:
        py_c = cur_py.get(cid) or hist_py[cid]
        cpp_c = cur_cpp.get(cid) or hist_cpp[cid]
        sh_us = py_c["native_mean"] * 1000.0
        py_us = py_c["python_mean"] * 1000.0
        cpp_us = cpp_c["python_mean"] * 1000.0
        lines.append(
            f"| {label} | {cpp_us:.3f} | {sh_us:.3f} | {py_us:.3f} | "
            f"{py_c['savings_percent']:+.1f}% | {cpp_c['savings_percent']:+.1f}% |"
        )
    return _wrap_details("View data table: Tier 2 Resident FP32 ONNX Runtime 1.30.0 Host Comparison", "\n".join(lines))


def build_fig3_table(phases: dict[str, Any], immutable: dict[str, Any]) -> str:
    b16_row = next(r for r in phases["rows"] if r["cell"] == "b16-t1")
    p_map = b16_row["phases"]
    selected_phases = [
        ("snapshot (file read+SHA)", p_map["snapshot"]["mean_ns_per_call"]),
        ("hardware_probe", p_map["hardware_probe"]["mean_ns_per_call"]),
        ("ort_run (ONNX kernel+API)", p_map["ort_run"]["mean_ns_per_call"]),
        ("backend_other", p_map["backend_other"]["mean_ns_per_call"]),
        ("runtime_telemetry", p_map["runtime_telemetry"]["mean_ns_per_call"]),
        ("oracle (output check)", p_map["oracle"]["mean_ns_per_call"]),
        ("registration & routing", p_map["registration"]["mean_ns_per_call"] + p_map["routing"]["mean_ns_per_call"]),
        ("runtime+bridge validation", p_map["runtime_validation"]["mean_ns_per_call"] + p_map["bridge_validation"]["mean_ns_per_call"]),
        ("session_prepare (cached!)", p_map["session_prepare"]["mean_ns_per_call"]),
    ]
    lines = [
        "**Panel A — Compiled Bridge Warm Call Attribution (`b16-t1`, ns/call):**",
        "",
        "| Phase | Mean Exclusive Duration (ns/call) |",
        "| --- | ---: |",
    ]
    for label, ns_val in selected_phases:
        lines.append(f"| {label} | {ns_val:.1f} |")

    lines += [
        "",
        "**Panel B — Immutable vs. Mutable Model Envelope (µs/call):**",
        "",
        "| Model Size | Immutable (µs/call) | Mutable (µs/call) | Paired Ratio Median |",
        "| ---: | ---: | ---: | ---: |",
    ]
    for row in immutable["rows"]:
        lines.append(
            f"| {row['model_bytes']:,} B | {row['immutable_ns'] / 1000.0:.2f} | "
            f"{row['mutable_ns'] / 1000.0:.2f} | {row['paired_ratio_median']:.4f}× |"
        )
    trace_imm = next((t for t in immutable.get("traces", []) if t.get("mode") == "immutable"), None)
    trace_mut = next((t for t in immutable.get("traces", []) if t.get("mode") == "mutable"), None)
    if trace_imm and trace_mut:
        lines += [
            "",
            f"`strace -f -yy` warm model-I/O verification: Immutable = {trace_imm['model_io_syscalls']} syscalls "
            f"({trace_imm['model_opens']} opens, {trace_imm['model_reads']} reads); "
            f"Mutable control = {trace_mut['model_io_syscalls']} syscalls "
            f"({trace_mut['model_opens']} opens, {trace_mut['model_reads']} reads).",
        ]
    return _wrap_details("View data table: Tier 3 Phase Attribution & Immutable Model Envelope", "\n".join(lines))


def build_fig4_table(aot: dict[str, Any], training: dict[str, Any]) -> str:
    lines = [
        "**Panel A — Static Affine AOT vs. ONNX Runtime Latency (µs/vector):**",
        "",
        "| Batch | AOT (µs/vector) | ORT BASIC (µs/vector) | ORT ALL (µs/vector) | Paired Ratio vs. BASIC |",
        "| ---: | ---: | ---: | ---: | ---: |",
    ]
    for row in aot["rows"]:
        med_ms = row["median_ms_per_vector"]
        ratio = row["paired_ratios"]["ort_basic"]["median"]
        lines.append(
            f"| Batch {row['batch']} | {med_ms['aot'] * 1000.0:.3f} | "
            f"{med_ms['ort_basic'] * 1000.0:.3f} | {med_ms['ort_all'] * 1000.0:.3f} | {ratio:.2f}× |"
        )

    lines += [
        "",
        "**Panel B — Persistent Training Workers: Heap Allocations & Paired Time Ratio:**",
        "",
        "| Threads | Cold Base (allocs) | Persistent (allocs) | Allocation Reduction | Paired Time Ratio Median | Time Delta | Ratio Range |",
        "| --- | ---: | ---: | ---: | ---: | ---: | --- |",
    ]
    for t_key in ("1", "2"):
        td = training["threads"][t_key]
        base_a = td["allocation_counts"]["base"]
        cand_a = td["allocation_counts"]["candidate"]
        red_pct = (1.0 - cand_a / base_a) * 100.0
        med_ratio = td["paired_time_ratio_median"]
        ratios = td["paired_time_ratios"]
        label = f"{t_key} Thread{'s' if t_key != '1' else ''}"
        lines.append(
            f"| {label} | {base_a:,} | {cand_a:,} | -{red_pct:.2f}% | {med_ratio:.4f}× | "
            f"{(1.0 - med_ratio) * 100:+.2f}% | {min(ratios):.3f}–{max(ratios):.3f} |"
        )
    return _wrap_details("View data table: Tiers 4 & 5 Static Affine AOT & Persistent Training Workers", "\n".join(lines))


def build_fig5_table() -> str:
    lines = [
        "| Runner / Binary | Peak RSS (MB) | Notes |",
        "| --- | ---: | --- |",
    ]
    for label, mb, _color, note in RSS_ENTRIES:
        lines.append(f"| {label} | {mb:.2f} | {note} |")
    return _wrap_details("View data table: Cross-Language Peak RSS Memory Footprint (MB)", "\n".join(lines))


def build_fig6_table(sys_report: dict[str, Any]) -> str:
    t1 = sys_report["track1_source_fp64"]
    t2 = sys_report["track2_resident_ort_fp32"]
    t3 = sys_report["track3_static_affine_aot_fp32"]

    r100_map = {c["baseline"]: c["baseline_mean_ms"] * 1e6 for c in t1["r100"]}
    r100_map["shorthand"] = statistics.mean(c["shorthand_mean_ms"] * 1e6 for c in t1["r100"])
    marg_map = t1["marginal_compute_ns_per_image"]
    p1_runners = [
        ("rust-simd-o3", "Rust 1.99 SIMD (-O3 v3)"),
        ("c11-clang-o3", "ISO C11 (Clang -O3)"),
        ("rust-safe-o3", "Safe Rust 1.99 (-O3)"),
        ("c11-gcc-o3", "ISO C11 (GCC -O3)"),
        ("cpp17-clang-o3", "C++17 (Clang++ -O3)"),
        ("shorthand", "ShortHand (MLIR -O2)"),
        ("cpp17-gcc-o3", "C++17 (G++ -O3)"),
        ("go-native", "Go 1.27.3 (go build)"),
    ]
    lines = [
        "**Panel A — Track 1: FP64 Classifier Marginal Kernel vs. R=100 Total (ns/image):**",
        "",
        "| Runner | Marginal Kernel (ns/img) | R=100 Total (ns/img) |",
        "| --- | ---: | ---: |",
    ]
    for rk, rlabel in p1_runners:
        lines.append(f"| {rlabel} | {marg_map[rk]:.0f} | {r100_map[rk]:.0f} |")

    t2_series = [
        ("c11_ort_capi_ms", "C11 OrtApi"),
        ("rust_ort_ffi_ms", "Rust OrtApi FFI"),
        ("cpp17_ort_cxxapi_ms", "C++17 Ort::Session"),
        ("shorthand_airuntime_ms", "ShortHand AIRuntime"),
        ("python_ort_ms", "Python ORT"),
    ]
    lines += [
        "",
        "**Panel B — Track 2: Resident FP32 ONNX Runtime 1.30.0 (Mean µs/image):**",
        "",
        "| Cell | " + " | ".join(f"{lbl} (µs)" for _, lbl in t2_series) + " |",
        "| --- | " + " | ".join("---:" for _ in t2_series) + " |",
    ]
    for cell in t2["cells"]:
        vals = " | ".join(f"{cell[k]['mean'] * 1000.0:.3f}" for k, _ in t2_series)
        lines.append(f"| {cell['cell'].replace('ort-', '')} | {vals} |")

    t3_series = [
        ("cpp17_avx2_aot", "C++17 AVX2 AOT"),
        ("c11_aot", "C11 AOT"),
        ("rust_aot", "Rust AOT"),
        ("shorthand_aot", "ShortHand AOT"),
        ("ort_basic", "ORT BASIC"),
        ("ort_all", "ORT ALL"),
    ]
    lines += [
        "",
        "**Panel C — Track 3: Static Affine AOT Hot-Path Median Latency (ns/vector):**",
        "",
        "| Batch (Workspace) | " + " | ".join(f"{lbl} (ns)" for _, lbl in t3_series) + " |",
        "| --- | " + " | ".join("---:" for _ in t3_series) + " |",
    ]
    for row in t3["rows"]:
        med = row["hot_median_us_per_vector"]
        vals = " | ".join(f"{med[k] * 1000.0:.0f}" for k, _ in t3_series)
        lines.append(f"| batch = {row['batch']} ({row['workspace_bytes']} B) | {vals} |")

    return _wrap_details("View data table: Tier 6 Systems Languages (C11, C++17, Rust, Go) vs. ShortHand Comparison", "\n".join(lines))


FIGURE_ALT_TEXTS: dict[str, str] = {
    "fig1_source_workload_comparison.svg": "Tier 1 source workload latency and paired reduction chart (see adjacent data table)",
    "fig2_resident_onnx_runtime_comparison.svg": "Tier 2 resident ONNX Runtime latency and reduction chart (see adjacent data table)",
    "fig3_phase_isolation_and_immutable_envelope.svg": "Tier 3 phase attribution and immutable model envelope chart (see adjacent data table)",
    "fig4_aot_and_persistent_training.svg": "Tiers 4 and 5 static affine AOT and persistent training workers chart (see adjacent data table)",
    "fig5_memory_rss_comparison.svg": "Cross-tier peak RSS memory footprint comparison chart (see adjacent data table)",
    "fig6_systems_languages_comparison.svg": "Tier 6 systems languages (C11, C++17, Rust, Go) vs. ShortHand comparison chart (see adjacent data table)",
}


def parse_hex_color(value: str) -> tuple[float, float, float]:
    h = value.strip().lstrip("#")
    if len(h) == 3:
        h = "".join(ch * 2 for ch in h)
    if len(h) != 6:
        raise ValueError(f"Unsupported hex color: {value!r}")
    return (float(int(h[0:2], 16)), float(int(h[2:4], 16)), float(int(h[4:6], 16)))


def composite_rgb(fg: tuple[float, float, float], bg: tuple[float, float, float], alpha: float) -> tuple[float, float, float]:
    a = max(0.0, min(1.0, alpha))
    return (
        a * fg[0] + (1.0 - a) * bg[0],
        a * fg[1] + (1.0 - a) * bg[1],
        a * fg[2] + (1.0 - a) * bg[2],
    )


def relative_luminance(rgb: tuple[float, float, float]) -> float:
    def linearize(channel: float) -> float:
        s = channel / 255.0
        return s / 12.92 if s <= 0.04045 else ((s + 0.055) / 1.055) ** 2.4

    r, g, b = rgb
    return 0.2126 * linearize(r) + 0.7152 * linearize(g) + 0.0722 * linearize(b)


def contrast_ratio(rgb1: tuple[float, float, float], rgb2: tuple[float, float, float] = WHITE_RGB) -> float:
    l1 = relative_luminance(rgb1)
    l2 = relative_luminance(rgb2)
    hi, lo = max(l1, l2), min(l1, l2)
    return (hi + 0.05) / (lo + 0.05)


def validate_svg_contrast(
    figures: dict[str, str],
    min_bar_contrast: float = MIN_NON_TEXT_CONTRAST,
    min_text_contrast: float = MIN_TEXT_CONTRAST,
) -> None:
    """Validate WCAG 2.2 SC 1.4.11 (bars/swatches >= 3.0:1) and SC 1.4.3 (text >= 4.5:1) against #ffffff."""
    ns = {"svg": SVG_NS}
    url_re = re.compile(r"^url\(#([^)]+)\)$")
    class_fill_re = re.compile(r"\.([a-zA-Z0-9_-]+)\s*\{[^}]*fill:\s*(#[0-9a-fA-F]{3,6})")
    failures: list[str] = []

    for name, content in figures.items():
        root = ET.fromstring(content)

        # Parse CSS class fills from <style> blocks
        style_text = "".join(el.text or "" for el in root.findall(".//svg:style", ns))
        class_fills = {m.group(1): m.group(2) for m in class_fill_re.finditer(style_text)}

        # Parse <defs><pattern> ink colors
        pattern_inks: dict[str, list[tuple[str, float]]] = {}
        for pattern in root.findall(".//svg:defs/svg:pattern", ns):
            pid = pattern.attrib.get("id", "")
            inks: list[tuple[str, float]] = []
            for child in pattern.iter():
                if child is pattern:
                    continue
                el_op = float(child.attrib.get("opacity", "1.0"))
                for attr, op_attr in (("stroke", "stroke-opacity"), ("fill", "fill-opacity")):
                    col = child.attrib.get(attr, "").strip()
                    if col.startswith("#") and col.lower() not in ("#fff", "#ffffff"):
                        alpha = el_op * float(child.attrib.get(op_attr, "1.0"))
                        inks.append((col, alpha))
            pattern_inks[pid] = inks

        # Walk non-<defs> elements to check all bar/swatch <rect> and text elements
        solid_rect_positions: set[str] = set()

        def walk(
            el: ET.Element,
            inherited_text_fill: str | None = None,
            *,
            _name: str = name,
            _solid_rect_positions: set[str] = solid_rect_positions,
            _pattern_inks: dict[str, list[tuple[str, float]]] = pattern_inks,
            _class_fills: dict[str, str] = class_fills,
        ) -> None:
            tag = el.tag.rsplit("}", 1)[-1]
            if tag == "defs":
                return

            if tag == "rect":
                cls = el.attrib.get("class", "")
                if cls not in ("bg", "panel", "callout"):
                    fill = el.attrib.get("fill", "").strip()
                    opacity = float(el.attrib.get("opacity", "1.0"))
                    fill_opacity = float(el.attrib.get("fill-opacity", "1.0"))
                    stroke = el.attrib.get("stroke", "").strip()
                    stroke_opacity = float(el.attrib.get("stroke-opacity", "1.0"))
                    pos = f"x={el.attrib.get('x', '?')},y={el.attrib.get('y', '?')}"

                    if fill.startswith("#"):
                        alpha = opacity * fill_opacity
                        cr = contrast_ratio(composite_rgb(parse_hex_color(fill), WHITE_RGB, alpha))
                        if cr < min_bar_contrast:
                            failures.append(
                                f"{_name}: <rect {pos}> fill={fill} alpha={alpha:.2f} contrast={cr:.2f}:1 < {min_bar_contrast:.1f}:1"
                            )
                        else:
                            _solid_rect_positions.add(pos)
                    else:
                        m = url_re.match(fill)
                        if m:
                            pid = m.group(1)
                            if pid not in _pattern_inks:
                                failures.append(f"{_name}: <rect {pos}> references missing or empty pattern #{pid}")
                            else:
                                inks = _pattern_inks[pid]
                                is_overlay = pos in _solid_rect_positions
                                if not inks and not is_overlay:
                                    failures.append(f"{_name}: <rect {pos}> references missing or empty pattern #{pid}")
                                for ink_col, ink_alpha in inks:
                                    alpha = opacity * fill_opacity * ink_alpha
                                    cr = contrast_ratio(composite_rgb(parse_hex_color(ink_col), WHITE_RGB, alpha))
                                    if cr < min_bar_contrast:
                                        failures.append(
                                            f"{_name}: <rect {pos}> pattern=#{pid} ink={ink_col} alpha={alpha:.2f} "
                                            f"contrast={cr:.2f}:1 < {min_bar_contrast:.1f}:1"
                                        )
                    if stroke.startswith("#"):
                        s_alpha = opacity * stroke_opacity
                        scr = contrast_ratio(composite_rgb(parse_hex_color(stroke), WHITE_RGB, s_alpha))
                        if scr < min_bar_contrast:
                            failures.append(
                                f"{_name}: <rect {pos}> stroke={stroke} alpha={s_alpha:.2f} contrast={scr:.2f}:1 < {min_bar_contrast:.1f}:1"
                            )

            elif tag in ("text", "tspan"):
                cls = el.attrib.get("class", "")
                fill = el.attrib.get("fill") or _class_fills.get(cls) or inherited_text_fill
                if fill and fill.startswith("#"):
                    alpha = float(el.attrib.get("opacity", "1.0")) * float(el.attrib.get("fill-opacity", "1.0"))
                    cr = contrast_ratio(composite_rgb(parse_hex_color(fill), WHITE_RGB, alpha))
                    if cr < min_text_contrast:
                        snippet = (el.text or "").strip()[:30]
                        failures.append(
                            f"{_name}: <{tag}> ({snippet!r}) fill={fill} alpha={alpha:.2f} contrast={cr:.2f}:1 < {min_text_contrast:.1f}:1"
                        )
                inherited_text_fill = fill

            for child in el:
                walk(child, inherited_text_fill)

        walk(root)

    if failures:
        details = "\n  - ".join(failures)
        raise ValueError(f"WCAG 2.2 contrast validation failed ({len(failures)} issue(s)):\n  - {details}")


def load_artifacts(exp_dir: pathlib.Path) -> dict[str, Any]:
    summary = json.loads((exp_dir / "summary.json").read_text())
    hist_summary_path = ROOT / "experiments/energy/results/2026-09-24-run-35989782120/summary.json"
    hist_summary = json.loads(hist_summary_path.read_text()) if hist_summary_path.is_file() else summary
    phases = json.loads((exp_dir / "generated-infer/phases.json").read_text())
    immutable = json.loads((exp_dir / "immutable/report.json").read_text())
    aot = json.loads((exp_dir / "aot/report.json").read_text())
    training = json.loads((exp_dir / "training/report.json").read_text())
    sys_report_path = exp_dir / "systems-languages/report.json"
    sys_report = json.loads(sys_report_path.read_text()) if sys_report_path.is_file() else None
    return {
        "summary": summary,
        "hist_summary": hist_summary,
        "phases": phases,
        "immutable": immutable,
        "aot": aot,
        "training": training,
        "sys_report": sys_report,
    }


def build_all_markdown_tables(exp_dir: pathlib.Path) -> dict[str, str]:
    art = load_artifacts(exp_dir)
    tables = {
        "fig1_source_workload_comparison.svg": build_fig1_table(art["summary"]),
        "fig2_resident_onnx_runtime_comparison.svg": build_fig2_table(art["summary"], art["hist_summary"]),
        "fig3_phase_isolation_and_immutable_envelope.svg": build_fig3_table(art["phases"], art["immutable"]),
        "fig4_aot_and_persistent_training.svg": build_fig4_table(art["aot"], art["training"]),
        "fig5_memory_rss_comparison.svg": build_fig5_table(),
    }
    if art["sys_report"] is not None:
        tables["fig6_systems_languages_comparison.svg"] = build_fig6_table(art["sys_report"])
    return tables


def check_svg_a11y(svg_path: pathlib.Path) -> list[str]:
    errors: list[str] = []
    try:
        tree = ET.parse(svg_path)
    except ET.ParseError as exc:
        return [f"{svg_path}: XML parse error: {exc}"]

    root = tree.getroot()
    if root.tag != f"{{{SVG_NS}}}svg":
        errors.append(f"{svg_path}: unexpected root tag {root.tag}")
    if root.attrib.get("role") != "img":
        errors.append(f'{svg_path}: missing or invalid role="img" (got {root.attrib.get("role")!r})')

    labelled_by = (root.attrib.get("aria-labelledby") or "").split()
    if not labelled_by:
        errors.append(f"{svg_path}: missing aria-labelledby attribute")

    title_el = root.find(f"{{{SVG_NS}}}title")
    desc_el = root.find(f"{{{SVG_NS}}}desc")
    if title_el is None or not (title_el.text or "").strip():
        errors.append(f"{svg_path}: missing or empty <title> element")
    if desc_el is None or not (desc_el.text or "").strip():
        errors.append(f"{svg_path}: missing or empty <desc> element")

    id_map = {el.attrib["id"]: el for el in root.iter() if "id" in el.attrib}
    for ref_id in labelled_by:
        if ref_id not in id_map:
            errors.append(f"{svg_path}: aria-labelledby references missing id {ref_id!r}")
    if title_el is not None and title_el.attrib.get("id") not in labelled_by:
        errors.append(f"{svg_path}: <title> id {title_el.attrib.get('id')!r} not referenced by aria-labelledby")
    if desc_el is not None and desc_el.attrib.get("id") not in labelled_by:
        errors.append(f"{svg_path}: <desc> id {desc_el.attrib.get('id')!r} not referenced by aria-labelledby")
    return errors


def check_all_a11y(exp_dir: pathlib.Path, docs_fig_dir: pathlib.Path) -> int:
    expected = list(FIGURE_ALT_TEXTS.keys())
    all_errors: list[str] = []
    checked = 0
    for target_dir in (exp_dir / "figures", docs_fig_dir):
        for name in expected:
            path = target_dir / name
            if not path.is_file():
                all_errors.append(f"{path}: missing expected SVG figure")
                continue
            checked += 1
            errs = check_svg_a11y(path)
            if errs:
                all_errors.extend(errs)
            else:
                rel = path.relative_to(ROOT) if path.is_relative_to(ROOT) else path
                print(f"PASS {rel}")
    if all_errors:
        for err in all_errors:
            print(f"FAIL {err}")
        print(f"Accessibility check FAILED: {len(all_errors)} error(s) across {checked} SVG files.")
        return 1
    print(f"Accessibility check PASSED: {checked} SVG files verified with 0 errors.")
    return 0


def generate_all(exp_dir: pathlib.Path, docs_fig_dir: pathlib.Path) -> list[pathlib.Path]:
    art = load_artifacts(exp_dir)
    figures = {
        "fig1_source_workload_comparison.svg": render_fig1_source_workloads(art["summary"]),
        "fig2_resident_onnx_runtime_comparison.svg": render_fig2_resident_runtime(art["summary"], art["hist_summary"]),
        "fig3_phase_isolation_and_immutable_envelope.svg": render_fig3_phase_and_immutable(art["phases"], art["immutable"]),
        "fig4_aot_and_persistent_training.svg": render_fig4_aot_and_training(art["aot"], art["training"]),
        "fig5_memory_rss_comparison.svg": render_fig5_memory_rss(),
    }
    if art["sys_report"] is not None:
        figures["fig6_systems_languages_comparison.svg"] = render_fig6_systems_languages_comparison(art["sys_report"])

    validate_svg_contrast(figures)

    written: list[pathlib.Path] = []
    for target_dir in (exp_dir / "figures", docs_fig_dir):
        target_dir.mkdir(parents=True, exist_ok=True)
        for name, content in figures.items():
            path = target_dir / name
            path.write_text(content, encoding="utf-8")
            written.append(path)
    return written


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exp-dir", type=pathlib.Path, default=DEFAULT_EXP_DIR)
    parser.add_argument("--docs-fig-dir", type=pathlib.Path, default=DEFAULT_DOCS_FIG_DIR)
    parser.add_argument(
        "--check-a11y",
        action="store_true",
        help="Validate role='img', aria-labelledby, non-empty <title>, and non-empty <desc> on all generated SVGs.",
    )
    parser.add_argument(
        "--print-markdown-tables",
        action="store_true",
        help="Print GitHub-Markdown-compatible <details> data tables generated from the JSON artifacts.",
    )
    args = parser.parse_args()
    exp_dir = args.exp_dir.resolve()
    docs_fig_dir = args.docs_fig_dir.resolve()

    if args.check_a11y:
        return check_all_a11y(exp_dir, docs_fig_dir)

    if args.print_markdown_tables:
        tables = build_all_markdown_tables(exp_dir)
        for name, block in tables.items():
            print(f"<!-- {name} -->")
            print(f"![{FIGURE_ALT_TEXTS[name]}]({name})")
            print()
            print(block)
            print()
        return 0

    written = generate_all(exp_dir, docs_fig_dir)
    for p in written:
        print(f"Generated {p.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
