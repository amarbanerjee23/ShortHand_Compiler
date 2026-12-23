#!/usr/bin/env python3
"""Integration tests for E1 pre-release readiness, E4 C3-ECO provenance manifest, and E5 lab kit."""

from __future__ import annotations

import json
import subprocess
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parents[2]


class Ws4GovernanceAndKitTest(unittest.TestCase):
    def test_e1_pre_release_readiness_and_rollback(self) -> None:
        proc = subprocess.run(
            ["bash", str(ROOT_DIR / "scripts/check_pre_release_readiness.sh"), str(ROOT_DIR / "build")],
            cwd=ROOT_DIR,
            capture_output=True,
            text=True,
            check=True,
            timeout=120,
        )
        self.assertIn("PASS E1 pre-release readiness, claim guards, and atomic rollback dry-run", proc.stdout)

    def test_e4_c3eco_lifecycle_manifest_and_measure_schema(self) -> None:
        compiler = ROOT_DIR / "build/short_hand"
        measure_bin = ROOT_DIR / "build/shorthand_c3eco_measure"
        if not compiler.is_file():
            self.skipTest("build/short_hand not present")
        with tempfile.TemporaryDirectory(prefix="sh-e4-test-") as tmp:
            work = Path(tmp)
            tsv_out = work / "e4_provenance.tsv"
            json_out = work / "e4_provenance.json"
            cmd = [
                sys.executable,
                str(ROOT_DIR / "scripts/build_c3eco_lifecycle_manifest.py"),
                "--compiler",
                str(compiler),
                "--tsv-out",
                str(tsv_out),
                "--json-out",
                str(json_out),
            ]
            if measure_bin.is_file():
                cmd.extend(["--measure-bin", str(measure_bin)])
            subprocess.run(cmd, check=True, capture_output=True, text=True, timeout=120)

            manifest = json.loads(json_out.read_text(encoding="utf-8"))
            self.assertEqual(manifest["schema"], "shorthand.c3eco.lifecycle_provenance.v1")
            self.assertEqual(manifest["evidence_status"], "E3_candidate_no_physical_energy")
            self.assertFalse(manifest["claim_authorized"])
            self.assertFalse(manifest["official_certification_granted"])
            self.assertEqual(len(manifest["workloads"]), 3)
            for row in manifest["workloads"]:
                self.assertGreater(row["shorthand"]["binary_size_bytes"], 0)
                self.assertGreater(row["shorthand"]["peak_rss_kb"], 0)
            if measure_bin.is_file():
                # Uninstrumented VM rows (raw_energy_j=0.0) must be rejected fail-closed by shorthand_c3eco_measure.
                self.assertFalse(manifest["c3eco_workbook_validated"])
                rej = subprocess.run(
                    [str(measure_bin), str(tsv_out), str(work / "rej.csv"), str(work / "rej.json")],
                    capture_output=True,
                    text=True,
                    timeout=30,
                )
                self.assertNotEqual(rej.returncode, 0)
                # Synthetic positive-energy workbook row confirms exact 20-column schema compatibility.
                syn_tsv = work / "synthetic_dryrun.tsv"
                rows = tsv_out.read_text(encoding="utf-8").splitlines()
                header, first = rows[0], rows[1].split("\t")
                first[2] = "physical_meter"
                first[7] = "1.25"
                first[17] = "high"
                first[18] = "high"
                syn_tsv.write_text("\n".join([header, "\t".join(first)]) + "\n", encoding="utf-8")
                subprocess.run(
                    [str(measure_bin), str(syn_tsv), str(work / "syn.csv"), str(work / "syn.json")],
                    check=True,
                    capture_output=True,
                    text=True,
                    timeout=30,
                )
                wb = json.loads((work / "syn.json").read_text(encoding="utf-8"))
                self.assertFalse(wb["official_certification_granted"])
                self.assertEqual(wb["record_count"], 1)

    def test_e5_package_and_verify_relocatable_lab_kit(self) -> None:
        with tempfile.TemporaryDirectory(prefix="sh-e5-test-") as tmp:
            work = Path(tmp)
            tar_path = work / "kit.tar.gz"
            subprocess.run(
                ["bash", str(ROOT_DIR / "scripts/package_independent_lab_kit.sh"), str(tar_path)],
                cwd=ROOT_DIR,
                check=True,
                capture_output=True,
                text=True,
                timeout=120,
            )
            self.assertTrue(tar_path.is_file())
            self.assertTrue(Path(str(tar_path) + ".sha256").is_file())

            extract_dir = work / "unpacked"
            extract_dir.mkdir()
            with tarfile.open(tar_path, "r:gz") as tf:
                tf.extractall(extract_dir, filter="data")

            kit_root = extract_dir / "shorthand_independent_lab_kit"
            self.assertTrue((kit_root / "LAB_RUNBOOK.md").is_file())
            self.assertTrue((kit_root / "SHA256SUMS").is_file())
            proc = subprocess.run(
                ["bash", str(kit_root / "verify_bundle.sh")],
                cwd=kit_root,
                check=True,
                capture_output=True,
                text=True,
                timeout=120,
            )
            self.assertIn("PASS independent lab kit verified cleanly", proc.stdout)


if __name__ == "__main__":
    unittest.main()
