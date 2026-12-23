#!/usr/bin/env python3
"""Unit tests for hardware_probe.py (temp sysfs mocks + fail-closed real VM check)."""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))

from pace import hardware_probe as hp


class HardwareProbeTest(unittest.TestCase):
    def test_mock_sysfs_rapl_wraparound_and_telemetry(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            pcap = root / "powercap"
            d0 = pcap / "intel-rapl:0"
            d0.mkdir(parents=True)
            (d0 / "name").write_text("package-0\n", encoding="utf-8")
            (d0 / "energy_uj").write_text("950000\n", encoding="utf-8")
            (d0 / "max_energy_range_uj").write_text("1000000\n", encoding="utf-8")

            d1 = pcap / "intel-rapl:0:0"
            d1.mkdir(parents=True)
            (d1 / "name").write_text("core\n", encoding="utf-8")
            (d1 / "energy_uj").write_text("400000\n", encoding="utf-8")
            (d1 / "max_energy_range_uj").write_text("1000000\n", encoding="utf-8")

            therm = root / "thermal/thermal_zone0"
            therm.mkdir(parents=True)
            (therm / "temp").write_text("48500\n", encoding="utf-8")

            cpu0 = root / "cpu/cpu0"
            (cpu0 / "cpufreq").mkdir(parents=True)
            (cpu0 / "cpufreq/scaling_cur_freq").write_text("3400000\n", encoding="utf-8")
            (cpu0 / "thermal_throttle").mkdir(parents=True)
            (cpu0 / "thermal_throttle/package_throttle_count").write_text("0\n", encoding="utf-8")

            pstat = root / "stat"
            pstat.write_text("cpu  100 0 20 880 0 0 0 0 0 0\n", encoding="utf-8")

            domains = hp.discover_rapl_domains(pcap)
            self.assertEqual([d.name for d in domains], ["package-0", "core"])
            s1 = hp.read_rapl_snapshot(domains)
            self.assertEqual(s1, {"package-0": 950000, "core": 400000})

            # Wraparound check: 950000 -> 150000 mod 1000000 == 200000 uJ
            self.assertEqual(hp.rapl_delta_uj(950000, 150000, 1000000), 200000)

            report = hp.probe_hardware(
                powercap_root=pcap,
                thermal_root=root / "thermal",
                cpu_root=root / "cpu",
                proc_stat=pstat,
            )
            self.assertTrue(report["physical_energy_available"])
            self.assertEqual(report["telemetry"]["max_temp_c"], 48.5)
            self.assertEqual(report["telemetry"]["mean_freq_mhz"], 3400.0)
            self.assertFalse(report["telemetry"]["throttled"])
            self.assertFalse(report["claim_authorized"])

    def test_csv_wall_meter_adapter_and_strict_fail_closed(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            csv_p = root / "meter.csv"
            csv_p.write_text("timestamp_us,energy_uj\n1000,12000\n2000,12500\n", encoding="utf-8")
            rows = hp.format_wall_meter_csv_rows(csv_p)
            self.assertEqual(rows, [[100, 1000, "WALL_POWER", 12000, "uJ"], [100, 2000, "WALL_POWER", 12500, "uJ"]])

            # Non-monotonic CSV timestamps fail closed.
            bad_csv = root / "bad.csv"
            bad_csv.write_text("timestamp_us,energy_uj\n2000,12000\n1000,12500\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                hp.format_wall_meter_csv_rows(bad_csv)

            # Empty powercap fails closed with status='unavailable' and strict exit code 2.
            missing = root / "missing_powercap"
            rc = hp.main(["probe", "--powercap-root", str(missing), "--strict"])
            self.assertEqual(rc, 2)
            rep = hp.probe_hardware(powercap_root=missing, thermal_root=missing, cpu_root=missing, proc_stat=missing)
            self.assertFalse(rep["physical_energy_available"])
            self.assertEqual(rep["status"], "unavailable")


if __name__ == "__main__":
    unittest.main()
