#!/usr/bin/env python3
"""Physical hardware energy/telemetry probe (Linux intel-rapl, thermal/cpufreq/proc-stat, and pluggable AC meter).

Fail-closed guarantees:
- Returns explicit unavailability when physical hardware counters are absent (e.g. cloud VMs).
- Never fabricates or estimates physical energy in microjoules.
"""

from __future__ import annotations

import argparse
import csv
import json
import os
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Any


DEFAULT_POWERCAP_ROOT = Path("/sys/class/powercap")
DEFAULT_THERMAL_ROOT = Path("/sys/class/thermal")
DEFAULT_CPU_ROOT = Path("/sys/devices/system/cpu")
DEFAULT_PROC_STAT = Path("/proc/stat")


@dataclass(frozen=True)
class RaplDomain:
    name: str
    path: Path
    max_energy_range_uj: int


def discover_rapl_domains(powercap_root: Path = DEFAULT_POWERCAP_ROOT) -> list[RaplDomain]:
    """Discover readable Linux powercap intel-rapl energy domains."""
    if not powercap_root.is_dir():
        return []
    domains: list[RaplDomain] = []
    for entry in sorted(powercap_root.iterdir()):
        if not entry.name.startswith("intel-rapl:"):
            continue
        name_p = entry / "name"
        energy_p = entry / "energy_uj"
        max_p = entry / "max_energy_range_uj"
        if not (name_p.is_file() and energy_p.is_file() and max_p.is_file()):
            continue
        try:
            name = name_p.read_text(encoding="utf-8").strip()
            max_range = int(max_p.read_text(encoding="utf-8").strip())
            _ = int(energy_p.read_text(encoding="utf-8").strip())
        except (OSError, ValueError):
            continue
        if max_range <= 0 or not name:
            continue
        domains.append(RaplDomain(name=name, path=entry, max_energy_range_uj=max_range))
    return domains


def read_rapl_snapshot(domains: list[RaplDomain]) -> dict[str, int]:
    """Read raw cumulative microjoule counters across discovered RAPL domains."""
    snap: dict[str, int] = {}
    for d in domains:
        val = int((d.path / "energy_uj").read_text(encoding="utf-8").strip())
        if val < 0 or val > d.max_energy_range_uj:
            raise ValueError(f"invalid RAPL counter reading {val} outside [0, {d.max_energy_range_uj}] for {d.name}")
        snap[d.name] = val
    return snap


def rapl_delta_uj(before: int, after: int, max_range: int) -> int:
    """Wraparound-safe unsigned delta in microjoules across one hardware wrap."""
    if max_range <= 0:
        raise ValueError("max_energy_range_uj must be positive")
    if before < 0 or after < 0 or before > max_range or after > max_range:
        raise ValueError("counter reading outside [0, max_energy_range_uj]")
    if after >= before:
        return after - before
    return (max_range - before) + after


def sample_telemetry(
    thermal_root: Path = DEFAULT_THERMAL_ROOT,
    cpu_root: Path = DEFAULT_CPU_ROOT,
    proc_stat: Path = DEFAULT_PROC_STAT,
) -> dict[str, Any]:
    """Collect real OS thermal, frequency, CPU throttle, and idle utilization telemetry."""
    temps_c: list[float] = []
    if thermal_root.is_dir():
        for zone in sorted(thermal_root.glob("thermal_zone*")):
            tfile = zone / "temp"
            if tfile.is_file():
                try:
                    temps_c.append(int(tfile.read_text(encoding="utf-8").strip()) / 1000.0)
                except (OSError, ValueError):
                    pass

    freqs_mhz: list[float] = []
    throttle_count = 0
    if cpu_root.is_dir():
        for cpudir in sorted(cpu_root.glob("cpu[0-9]*")):
            freq_p = cpudir / "cpufreq/scaling_cur_freq"
            if freq_p.is_file():
                try:
                    freqs_mhz.append(int(freq_p.read_text(encoding="utf-8").strip()) / 1000.0)
                except (OSError, ValueError):
                    pass
            th_p = cpudir / "thermal_throttle/package_throttle_count"
            if th_p.is_file():
                try:
                    throttle_count += int(th_p.read_text(encoding="utf-8").strip())
                except (OSError, ValueError):
                    pass

    idle_ratio = None
    if proc_stat.is_file():
        try:
            for line in proc_stat.read_text(encoding="utf-8").splitlines():
                if line.startswith("cpu "):
                    parts = [int(x) for x in line.split()[1:]]
                    total = sum(parts)
                    idle = parts[3] + (parts[4] if len(parts) > 4 else 0)
                    if total > 0:
                        idle_ratio = idle / total
                    break
        except (OSError, ValueError):
            pass

    return {
        "timestamp_us": time.time_ns() // 1000,
        "max_temp_c": max(temps_c) if temps_c else None,
        "mean_freq_mhz": (sum(freqs_mhz) / len(freqs_mhz)) if freqs_mhz else None,
        "package_throttle_count": throttle_count,
        "cpu_idle_ratio": idle_ratio,
        "throttled": throttle_count > 0,
    }


def format_wall_meter_csv_rows(csv_path: Path, domain_code: int = 100, channel_name: str = "WALL_POWER") -> list[list[Any]]:
    """Parse external calibrated AC wall-meter CSV (`timestamp_us,energy_uj`) into `wall_meter/analyze.py` rows."""
    rows: list[list[Any]] = []
    with csv_path.open("r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        if not reader.fieldnames or "timestamp_us" not in reader.fieldnames or "energy_uj" not in reader.fieldnames:
            raise ValueError("wall meter CSV requires columns timestamp_us,energy_uj")
        prev_ts = -1
        for raw in reader:
            ts = int(raw["timestamp_us"])
            uj = int(raw["energy_uj"])
            if ts <= prev_ts or uj < 0:
                raise ValueError(f"invalid wall meter trace sample at ts={ts}, energy_uj={uj}")
            prev_ts = ts
            rows.append([domain_code, ts, channel_name, uj, "uJ"])
    if not rows:
        raise ValueError("wall meter CSV trace is empty")
    return rows


def invoke_external_wall_meter(cmd: list[str], start_us: int, end_us: int) -> list[list[Any]]:
    """Invoke a calibrated external meter adapter binary returning JSON rows `[domain, ts_us, name, uj, 'uJ']`."""
    proc = subprocess.run(
        [*cmd, "--start-us", str(start_us), "--end-us", str(end_us)],
        capture_output=True,
        text=True,
        check=True,
        timeout=60,
    )
    rows = json.loads(proc.stdout)
    if not isinstance(rows, list) or not rows:
        raise ValueError("external meter adapter emitted empty or invalid rows")
    for r in rows:
        if not (isinstance(r, list) and len(r) == 5 and isinstance(r[1], int) and isinstance(r[3], int) and r[4] == "uJ"):
            raise ValueError(f"malformed external meter row: {r!r}")
    return rows


def probe_hardware(
    powercap_root: Path = DEFAULT_POWERCAP_ROOT,
    thermal_root: Path = DEFAULT_THERMAL_ROOT,
    cpu_root: Path = DEFAULT_CPU_ROOT,
    proc_stat: Path = DEFAULT_PROC_STAT,
    wall_meter_csv: Path | None = None,
) -> dict[str, Any]:
    """Fail-closed hardware probe verifying physical meter & RAPL availability."""
    domains = discover_rapl_domains(powercap_root)
    telem = sample_telemetry(thermal_root=thermal_root, cpu_root=cpu_root, proc_stat=proc_stat)
    has_wall = wall_meter_csv is not None and wall_meter_csv.is_file()
    physical_ok = bool(domains) or has_wall
    return {
        "schema": "shorthand.pace.hardware_probe.v1",
        "physical_energy_available": physical_ok,
        "status": "available" if physical_ok else "unavailable",
        "rapl_domains": [
            {"name": d.name, "path": str(d.path), "max_energy_range_uj": d.max_energy_range_uj}
            for d in domains
        ],
        "wall_meter_csv": str(wall_meter_csv) if has_wall else None,
        "telemetry": telem,
        "claim_authorized": False,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["probe", "parse-csv"])
    parser.add_argument("--powercap-root", type=Path, default=DEFAULT_POWERCAP_ROOT)
    parser.add_argument("--wall-csv", type=Path)
    parser.add_argument("--strict", action="store_true", help="Exit non-zero if physical energy counters are absent")
    args = parser.parse_args(argv)
    if args.action == "parse-csv":
        if not args.wall_csv:
            parser.error("parse-csv requires --wall-csv")
        rows = format_wall_meter_csv_rows(args.wall_csv)
        print(json.dumps(rows))
        return 0
    report = probe_hardware(powercap_root=args.powercap_root, wall_meter_csv=args.wall_csv)
    print(json.dumps(report, indent=2, sort_keys=True))
    if args.strict and not report["physical_energy_available"]:
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
