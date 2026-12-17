#!/usr/bin/env python3
"""Render the retained per-run test and benchmark results as Markdown.

The report is generated inside the evidence workflow before finalization, so the
same artifact contains the measurements, test markers, and the integrity index
for that exact revision. It never turns unavailable energy into zero.
"""
from __future__ import annotations

import argparse
import json
import os
import pathlib
import event_diagnostics
from typing import Any


def read_json(path: pathlib.Path) -> dict[str, Any]:
    value = json.loads(path.read_text())
    if not isinstance(value, dict):
        raise ValueError(f"expected JSON object: {path}")
    return value


def read_text(path: pathlib.Path) -> str:
    if not path.is_file() or not path.stat().st_size:
        raise ValueError(f"missing or empty test log: {path}")
    return path.read_text(errors="replace")


def fmt(value: Any, digits: int = 3) -> str:
    if value is None:
        return "unavailable"
    if not isinstance(value, (int, float)) or isinstance(value, bool):
        return "invalid"
    return f"{value:.{digits}f}"


def render(profile: pathlib.Path, run_url: str = "") -> str:
    evidence = read_json(profile / "run-evidence.json")
    generated = read_json(profile / "generated-infer/report.json")
    phases = read_json(profile / "generated-infer/phases.json")
    events = event_diagnostics.validate_report(read_json(profile / "generated-infer/events.json"))
    resident = read_json(profile / "pr-runtime-delta/summary.json")
    energy = read_json(profile / "ci-energy/summary.json")
    required = ("cache-tests.txt", "workspace-tests.txt", "application-tests.txt",
                "prepared-sanitizers.txt", "evidence-tests.txt", "phase-tests.txt")
    logs = {name: read_text(profile / name) for name in required}
    if generated.get("success") is not True or resident.get("success") is not True:
        raise ValueError("successful benchmark reports are required")
    if (phases.get("success") is not True or phases.get("instrumented") is not True
            or any(phases.get(k) is not False for k in ('latency_claim_authorized', 'energy_claim_authorized'))):
        raise ValueError("separate diagnostic profile with claims disabled is required")
    if any(generated.get(key) is not False for key in ("latency_claim_authorized", "energy_claim_authorized")):
        raise ValueError("generated report must keep reduction claims disabled")
    if any(resident.get(key) is not False for key in
           ("production_claim", "comparative_energy_claim", "latency_claim_eligible",
            "measured_energy_available")):
        raise ValueError("resident report must keep claims disabled")
    if energy.get("available") is False and any(energy.get(k) is not None for k in
                                                 ("hardware_measured_joules", "joules_per_task",
                                                  "average_component_watts")):
        raise ValueError("unavailable energy cannot contain numeric measurements")

    lines = [
        "# Testing and benchmark results",
        "",
        "This report is generated from the exact retained artifacts for one CI run. "
        "It is descriptive evidence; it does not authorize a language-wide latency, power, or energy claim.",
        "",
        f"- Revision: `{evidence.get('revision', 'unknown')}`",
        f"- Comparison base: `{resident.get('base_sha', 'unknown')}` (the exact selected Git revision; it may already include session reuse)",
        f"- Collection status: **{evidence.get('status', 'unknown')}**",
        f"- Missing evidence at render time: `{', '.join(evidence.get('missing', [])) or 'none'}`",
    ]
    if run_url:
        lines.append(f"- CI run: [{run_url}]({run_url})")
    lines += [
        "",
        "## Test coverage",
        "",
        "| Area | Retained log | Required result |",
        "|---|---|---|",
        "| Real ONNX cache and lifecycle | `cache-tests.txt` | cache reuse, invalidation, boundaries, external-weight recovery, concurrency and soak markers |",
        "| Resident workspace | `workspace-tests.txt` | correctness, rollback, padding and 2,000-call alternating full/tail soak |",
        "| Real-digit application | `application-tests.txt` | held-out application correctness and quality gate |",
        "| Sanitizers | `prepared-sanitizers.txt` | instrumented prepared cache/workspace ASan/LSan/UBSan pass |",
        "| Evidence integrity | `evidence-tests.txt` | malformed samples, tampering, unsafe paths, meter failures and claim gating |",
        "| Compiled phase diagnostics | `phase-tests.txt` | cold/warm/reset, rejected calls, output rollback, policy, thread isolation, exception unwind; production archive has no profiling symbols |",
        "| PMU diagnostics | `evidence-tests.txt`, `generated-infer/events.json` | fault-injected lifecycle, sanitizers, scope/scheduling, unavailable counts and separate workload captures |",
        "",
        "The cache test includes 2,000 sequential calls, 4,000 concurrent calls while 64 resets/re-registrations run, 65,536 and 65,537-float bridge requests, 16 MiB and 16 MiB+1 model snapshots, external-weight deletion/recovery, invalid argument matrices, output canaries and aliasing checks.",
        "",
        "## Compiled generated workload",
        "",
        "Synthetic zero-input FP32 MatMul+Add probe; one thread; 16 timed blocks per runner/cell after warmup. It verifies output numerically against the pinned ORT oracle and does not measure digit accuracy.",
        "",
        "| Cell | Head mean ms/vector | Head/base | Head/ORT BASIC | Head/ORT ALL | ORT ALL/BASIC |",
        "|---|---:|---:|---:|---:|---:|",
    ]
    for row in generated["rows"]:
        lines.append(f"| {row['cell']} | {fmt(row['observations']['head']['mean_ms_per_vector'], 6)} | "
                     f"{fmt(row.get('head_base_ratio'), 4)} | {fmt(row['head_direct_ratio'], 3)} | "
                     f"{fmt(row['head_direct_all_ratio'], 3)} | {fmt(row['direct_all_basic_ratio'], 4)} |")
    lines += ["", "A head/base ratio below 1 means the head runtime was faster than the selected base revision for that probe. The base may already reuse sessions. A head/direct ratio above 1 means it remained slower than that direct prepared C++/ORT control.",
              "", "BASIC and ALL controls use the same FP32 model, one intra/inter thread, sequential execution, spinning disabled, preallocated buffers and independent numerical verification. ALL is one tuning candidate; it is not an assertion of optimal tuning.",
              "", "## Compiled phase diagnostics", "",
              "A separate instrumented archive measures 64 warm calls per cell. Phases are exclusive, include clock overhead, and sum to the instrumented total. They are excluded from all latency ratios and energy runs.", "",
              "| Cell | Instrumented mean ns/call | Clock-pair median ns | Largest exclusive phases |",
              "|---|---:|---:|---|"]
    for row in phases['rows']:
        ranked = sorted(row['phases'].items(), key=lambda p: p[1]['mean_ns_per_call'], reverse=True)[:3]
        top = '; '.join(f"{name}: {fmt(p['fraction_of_instrumented_total'] * 100, 1)}%" for name, p in ranked)
        lines.append(f"| {row['cell']} | {fmt(row['mean_instrumented_ns_per_call'], 1)} | {fmt(row['clock_pair_median_ns'], 1)} | {top} |")
    lines += ["", "## Diagnostic performance events", "",
              "These are separate instrumented executions. Events cover calling-thread user-space only; workers and kernel are excluded. "
              "Counters have independent enable/disable windows. Raw counts, IDs and enabled/running times are retained; no scaled totals or joules are inferred. "
              "Cold execution and warm batches remain separate, and the empty observer control is retained without subtraction. Generic cache misses are not labelled LLC misses.", "",
              "| Cell | Cold counters available | Warm counters available | Unavailable reasons |", "|---|---:|---:|---|"]
    for row in events['rows']:
        sample = row['sample']
        cold = sample['cold_boundary']['events']
        warm = [event for block in sample['warm_blocks'] for event in block['events']]
        reasons = sorted({f"{e['reason']} (errno {e['errno']})" for e in cold + warm if not e['available']})
        lines.append(f"| {row['cell']} | {sum(e['available'] for e in cold)}/{len(cold)} | "
                     f"{sum(e['available'] for e in warm)}/{len(warm)} | {'; '.join(reasons) or 'none'} |")
    lines += [
        "",
        "## Resident real-digit workload",
        "",
        "All 1,797 held-out Optdigits images were checked for prediction, top-k, numerical and quality parity. Each cell contains six balanced paired blocks; the reduction is the median of paired reductions.",
        "",
        "| Cell | Head median µs/image | Base median µs/image | Paired median reduction | Paired ratio range |",
        "|---|---:|---:|---:|---|",
    ]
    for row in resident["cells"]:
        lines.append(f"| {row['cell']} | {fmt(row['head_median_us_per_image'], 6)} | "
                     f"{fmt(row['base_median_us_per_image'], 6)} | {fmt(row['paired_delta_percent_median'], 2)}% | "
                     f"{fmt(row['paired_ratio_min'], 4)}–{fmt(row['paired_ratio_max'], 4)} |")
    lines += [
        "",
        "Individual paired blocks can regress. Hosted-runner timings are descriptive and do not establish a confidence-bound performance claim.",
        "",
        "## Energy and power",
        "",
    ]
    if energy.get("available") is False:
        lines += [
            "Energy measurement was unavailable for this run: " + str(energy.get("reason", "no reason recorded")) + ".",
            "Joules, joules per task and watts are therefore `null`/unavailable. Latency is not converted into energy, and no energy or power saving is reported.",
        ]
    else:
        lines += [
            f"Measured energy class: `{energy.get('evidence_class', 'unknown')}`.",
            f"Hardware joules: `{energy.get('hardware_measured_joules', 'unavailable')}`; joules/task: `{energy.get('joules_per_task', 'unavailable')}`; average component watts: `{energy.get('average_component_watts', 'unavailable')}`.",
        ]
    lines += [
        "",
        "## Reproduction and evidence boundaries",
        "",
        "The workflow retains source, model, dataset, compiler, SDK, binary and command hashes, raw stdout/stderr, reports, and an evidence index. Replay checks the manifest digest, every indexed file hash, safe relative paths, observation cardinality, numeric types, and the no-claim contract.",
        "",
        "The compiled lane is a runtime-overhead experiment. The resident lane is the real-digit application comparison. These measurements do not prove lower average power, lower joules/task, superiority to optimized C++/ORT, or a language-wide result. Archive the retained CI bundle before its 90-day retention expires if the result must remain citable.",
        "",
    ]
    if (profile / "native-replay.json").exists():
        from physics_bench.confirmation import render as native_summary
        result = read_json(profile / "confirmation/report.json")
        kernel = read_json(profile / "preloaded/report.json")
        lines += ["", native_summary(result).replace("# Native confirmation","## Native confirmation"),
                  "Preloaded Optdigits diagnostic for 50 passes, including marker overhead", "",
                  "| Implementation | Median ms |", "|---|---:|"]
        lines += [f"| {name} | {ns / 1e6:.4f} |" for name, ns in kernel["median_ns"].items()]
        lines += ["", "The diagnostic excludes loading. The resident ONNX campaign and training "
                  "reports use separate scopes. Physical savings remain unverified.", ""]
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--profile-dir", type=pathlib.Path, required=True)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--run-url", default="")
    args = parser.parse_args()
    run_url = args.run_url or os.environ.get("GITHUB_RUN_URL", "")
    args.output.write_text(render(args.profile_dir, run_url))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
