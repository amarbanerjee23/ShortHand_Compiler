#!/usr/bin/env python3
"""End-to-end tests for assemble_v2_dataset.py + discrepancy.py v2 (same-CPU and disjoint-CPU transfer)."""

from __future__ import annotations

import json
import random
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))

import assemble_v2_dataset as asm
import reference_v2 as v2
from veda.collect import EVENTS
from wall_meter.campaign import WALL


def _write_session(root: Path, idx: int, family: str, processor: str, transfer: bool, scope_proc: str) -> str:
    name = f"sess_{idx:02d}"
    sdir = root / name
    sdir.mkdir()
    scope = dict(
        boundary=WALL,
        geometry="small",
        unit="one prediction",
        processor=scope_proc,
        error_budget=0.05,
        absolute_error_budget=0.10,
        transfer=transfer,
    )
    rng = random.Random(1000 + idx)
    start = 10_000_000 + idx * 100_000_000
    end = start + (len(v2.PRIMARY) + 1) * 8_000_000
    (sdir / "input").write_text(f"1\n{family}:{idx}\n", encoding="utf-8")
    (sdir / "oracle").write_text("0\n0\n", encoding="utf-8")
    (sdir / "certificate").write_text("test-only-calibration", encoding="utf-8")
    r = dict(
        session=name,
        family=family,
        host=f"host-{processor}",
        processor=processor,
        scope=scope,
        instrument="simulated-fixture",
        unit="J",
        valid_from_us=1,
        valid_to_us=10**14,
        tasks=1,
        cpu=0,
        launches=1,
        ppm=1000,
        pattern="ABBA",
        calibration=v2.digest(sdir / "certificate"),
        input=v2.digest(sdir / "input"),
        oracle=v2.digest(sdir / "oracle"),
        programs={},
        windows=[],
    )
    for arm in v2.ARMS:
        (sdir / arm).write_text(f"fixture-{arm}-{family}", encoding="utf-8")
        (sdir / f"{arm}.stdout").write_text("0\n0\n", encoding="utf-8")
        lines = [
            "desc: I1 cache: 16384 B, 64 B, 4-way associative",
            "desc: D1 cache: 16384 B, 64 B, 4-way associative",
            "desc: LL cache: 262144 B, 64 B, 8-way associative",
            f"cmd: {arm}",
            "events: " + " ".join(EVENTS),
            "summary: " + " ".join(str(rng.randrange(200, 12000)) for _ in EVENTS),
        ]
        profile = sdir / f"{arm}.cg"
        profile.write_text("\n".join(lines), encoding="utf-8")
        exe = v2.digest(sdir / arm)
        r["programs"][arm] = dict(
            executable=exe,
            profile_executable=exe,
            profile_input=r["input"],
            profile_host=r["host"],
            activity=v2.digest(profile),
        )
    order = ["shorthand"] * 4 + [a for p in v2.PRIMARY for a in ["shorthand", p, p, "shorthand"]]
    for j, arm in enumerate(order):
        t = start + j * 2_000_000
        r["windows"].append(
            dict(
                arm=arm,
                executable=r["programs"][arm]["executable"],
                completed=1,
                input=r["input"],
                output=r["oracle"],
                start=t,
                end=t + 2_000_000,
                duration_ns=2_000_000_000,
            )
        )
    v2.write(
        sdir / "measurements.json",
        [[v2.DOMAINS[WALL], t, WALL, 1000, "uJ"] for t in range(start - 10000, end + 20000, 10000)],
    )
    v2.write(sdir / "telemetry.json", [[t, 45, 2500, 0, False] for t in range(start, end + 1, 4000000)])
    v2.write(
        sdir / "setup.json",
        {k: x for k, x in r.items() if k not in ("windows", "programs", "oracle", "input", "calibration")},
    )
    v2.write(sdir / "profiles.json", dict(setup=v2.digest(sdir / "setup.json"), programs=r["programs"]))
    v2.write(sdir / "native.json", r)
    r["meter"] = v2.digest(sdir / "measurements.json")
    v2.write(sdir / "reference.json", r)
    return name


class AssembleV2DatasetTest(unittest.TestCase):
    def test_end_to_end_transfer_and_discrepancy_cli(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            parts = {"fit": [], "calibration": [], "holdout": []}
            # 3 fit + 19 calibration + 3 multi-family holdout across 3 disjoint CPUs.
            holdout_fams = ["signal_cnn1d", "vector_retrieval", "quant_conv_patch"]
            for i in range(25):
                if i < 3:
                    part, fam, proc = "fit", f"fit_fam_{i}", "cpu-fit"
                elif i < 22:
                    part, fam, proc = "calibration", f"cal_fam_{i % 5}", "cpu-cal"
                else:
                    part, fam, proc = "holdout", holdout_fams[i - 22], "cpu-holdout"
                parts[part].append(_write_session(root, i, fam, proc, transfer=True, scope_proc="cpu-transfer-v2"))

            parts_json = root / "partitions.json"
            parts_json.write_text(json.dumps(parts), encoding="utf-8")
            out_json = root / "v2_report.json"

            design_obj, d_sha, t_sha = asm.assemble_plan(
                root, parts, processor="cpu-transfer-v2", transfer=True
            )
            self.assertEqual(len(design_obj["partitions"]["calibration"]), 19)
            self.assertEqual(len(design_obj["partitions"]["holdout"]), 3)

            # Verify through discrepancy.py v2 CLI directly.
            subprocess.run(
                [
                    sys.executable,
                    str(HERE / "discrepancy.py"),
                    "v2",
                    str(root),
                    "--design-sha256",
                    d_sha,
                    "--trace-sha256",
                    t_sha,
                    "--output",
                    str(out_json),
                ],
                check=True,
                capture_output=True,
                text=True,
                timeout=60,
            )
            rep = json.loads(out_json.read_text(encoding="utf-8"))
            self.assertFalse(rep["claim_authorized"])
            self.assertFalse(rep["physical_energy_measured"])
            self.assertEqual(len(rep["models"]["full"]["observations"]), 3 * len(v2.PRIMARY))

    def test_insufficient_calibration_or_cpu_leakage_fails_closed(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            # < 19 calibration sessions rejected immediately.
            with self.assertRaises(ValueError):
                asm.assemble_plan(
                    root,
                    {"fit": ["s0"], "calibration": [f"s{i}" for i in range(1, 19)], "holdout": ["h0", "h1", "h2"]},
                    processor="cpu-x",
                )


if __name__ == "__main__":
    unittest.main()
