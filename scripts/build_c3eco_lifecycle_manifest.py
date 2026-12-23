#!/usr/bin/env python3
"""E4: Automated lifecycle/carbon provenance manifest builder for ShortHand vs C++17 workloads.

Measures real host artifact footprint, peak RSS, and wall time on candidate hardware.
Never fabricates physical Joules (`evidence_status` stays `E3_candidate_no_physical_energy`
and `claim_authorized` stays False unless verified lab physical meter inputs are attached).
"""

from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import os
import platform
import resource
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from typing import Any

ROOT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT_DIR / "experiments/energy"))

from pace import hardware_probe as hp
from workloads import EXTRA_WORKLOAD_FAMILIES, cpp_source, fixture, short_source


def _sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def _measure_binary(exe: Path, stdin_bytes: bytes, expected_stdout: bytes) -> dict[str, Any]:
    t0 = time.perf_counter_ns()
    usage_before = resource.getrusage(resource.RUSAGE_CHILDREN)
    proc = subprocess.run([str(exe)], input=stdin_bytes, capture_output=True, check=True, timeout=60)
    elapsed_ms = (time.perf_counter_ns() - t0) / 1e6
    usage_after = resource.getrusage(resource.RUSAGE_CHILDREN)
    if proc.stdout != expected_stdout:
        raise AssertionError(f"output mismatch for {exe}")
    rss_kb = max(usage_before.ru_maxrss, usage_after.ru_maxrss)
    return {
        "binary": str(exe.name),
        "binary_sha256": _sha256_file(exe),
        "binary_size_bytes": exe.stat().st_size,
        "wall_ms": round(elapsed_ms, 3),
        "peak_rss_kb": int(rss_kb),
        "output_bytes": len(proc.stdout),
    }


def build_manifest(
    compiler: Path,
    families: tuple[str, ...] = EXTRA_WORKLOAD_FAMILIES,
    measure_bin: Path | None = None,
    tsv_out: Path | None = None,
    json_out: Path | None = None,
) -> dict[str, Any]:
    probe = hp.probe_hardware()
    now_iso = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d")
    records: list[dict[str, Any]] = []
    tsv_rows: list[str] = [
        "\t".join(
            [
                "record_id",
                "component",
                "source_kind",
                "instrument_id",
                "calibration_id",
                "calibration_date",
                "measured_at",
                "raw_energy_j",
                "allocation_fraction",
                "pue",
                "carbon_factor_gco2e_per_kwh",
                "factor_source",
                "factor_date",
                "tariff_per_kwh",
                "tariff_currency",
                "tariff_source",
                "uncertainty_percent",
                "measurement_quality",
                "data_quality",
                "evidence_ref",
            ]
        )
    ]

    with tempfile.TemporaryDirectory(prefix="sh-e4-prov-") as tmp:
        work = Path(tmp)
        for fam in families:
            fdir = work / fam
            spec, data, expected, quality = fixture(fdir, fam, passes=1)
            sh_src = fdir / f"{fam}.short"
            sh_src.write_text(short_source(fam), encoding="utf-8")
            subprocess.run([str(compiler), str(sh_src), "compile-native"], cwd=fdir, check=True, capture_output=True, text=True, timeout=60)
            sh_m = _measure_binary(fdir / fam, data, expected)

            cpp_file = fdir / f"{fam}.cpp"
            cpp_file.write_text(cpp_source(fam), encoding="utf-8")
            cpp_exe = fdir / f"{fam}_cpp17"
            subprocess.run(["g++", "-std=c++17", "-O3", "-fno-math-errno", "-ffp-contract=off", str(cpp_file), "-o", str(cpp_exe)], check=True, capture_output=True, text=True, timeout=60)
            cpp_m = _measure_binary(cpp_exe, data, expected)

            records.append(
                {
                    "family": fam,
                    "spec": spec,
                    "quality": quality,
                    "input_bytes": len(data),
                    "shorthand": sh_m,
                    "cpp17": cpp_m,
                }
            )
            # Candidate provenance row adhering strictly to shorthand.c3eco.measurement_workbook.v1 schema;
            # raw_energy_j=0.0 explicitly signals uncalibrated VM telemetry until hardware meter runs supply real J.
            tsv_rows.append(
                "\t".join(
                    [
                        f"e4-{fam}-candidate",
                        f"cpu_inference_{fam}",
                        "rapl" if probe["physical_energy_available"] else "cloud_meter",
                        "uninstrumented_ci_vm" if not probe["physical_energy_available"] else "intel_rapl",
                        "pending_physical_lab_cal",
                        now_iso,
                        f"{now_iso}T00:00:00Z",
                        "0.0",
                        "1.0",
                        "1.0",
                        "475.0",
                        "IEA_global_grid_placeholder_uncalibrated",
                        now_iso,
                        "0.15",
                        "USD",
                        "placeholder_tariff",
                        "100.0",
                        "high" if probe["physical_energy_available"] else "low",
                        "high" if probe["physical_energy_available"] else "low",
                        f"sha256:{sh_m['binary_sha256']}",
                    ]
                )
            )

    workbook_json: dict[str, Any] | None = None
    if tsv_out is not None:
        tsv_out.parent.mkdir(parents=True, exist_ok=True)
        tsv_out.write_text("\n".join(tsv_rows) + "\n", encoding="utf-8")
        if measure_bin is not None and measure_bin.is_file() and probe["physical_energy_available"]:
            csv_tmp = tsv_out.with_suffix(".csv")
            json_tmp = tsv_out.with_suffix(".workbook.json")
            subprocess.run(
                [str(measure_bin), str(tsv_out), str(csv_tmp), str(json_tmp)],
                check=True,
                capture_output=True,
                text=True,
                timeout=30,
            )
            workbook_json = json.loads(json_tmp.read_text(encoding="utf-8"))

    manifest: dict[str, Any] = {
        "schema": "shorthand.c3eco.lifecycle_provenance.v1",
        "evidence_status": "E3_candidate_no_physical_energy",
        "official_certification_granted": False,
        "claim_authorized": False,
        "physical_energy_measured": probe["physical_energy_available"],
        "host": {
            "platform": platform.platform(),
            "machine": platform.machine(),
            "compiler_sha256": _sha256_file(compiler),
            "hardware_probe": probe,
        },
        "workloads": records,
        "c3eco_workbook_validated": workbook_json is not None,
    }
    if json_out is not None:
        json_out.parent.mkdir(parents=True, exist_ok=True)
        json_out.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return manifest


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--compiler", type=Path, default=ROOT_DIR / "build/short_hand")
    p.add_argument("--measure-bin", type=Path, default=ROOT_DIR / "build/shorthand_c3eco_measure")
    p.add_argument("--tsv-out", type=Path, required=True)
    p.add_argument("--json-out", type=Path, required=True)
    args = p.parse_args(argv)
    m = build_manifest(
        compiler=args.compiler.resolve(),
        measure_bin=args.measure_bin.resolve() if args.measure_bin else None,
        tsv_out=args.tsv_out.resolve(),
        json_out=args.json_out.resolve(),
    )
    print(json.dumps({"schema": m["schema"], "workloads": len(m["workloads"]), "c3eco_workbook_validated": m["c3eco_workbook_validated"], "claim_authorized": m["claim_authorized"]}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
