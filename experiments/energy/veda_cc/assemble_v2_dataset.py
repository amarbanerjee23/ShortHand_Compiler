#!/usr/bin/env python3
"""Assemble and validate multi-family, optionally disjoint-CPU datasets for discrepancy.py v2."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))

import reference_v2 as v2
from wall_meter.campaign import WALL


DEFAULT_PARTITIONS = {
    "fit_families": ("optdigits_f0", "mlp_f1", "trained_f2"),
    "holdout_families": ("signal_cnn1d", "vector_retrieval", "quant_conv_patch"),
}


def assemble_plan(
    root: Path,
    partitions: dict[str, list[str]],
    processor: str,
    transfer: bool = False,
    boundary: str = WALL,
    geometry: str = "small",
    error_budget: float = 0.05,
    absolute_error_budget: float = 0.10,
) -> tuple[dict[str, Any], str, str]:
    """Validate partitions and seal `design.json` + dataset tree pin for `discrepancy.py v2`."""
    if len(partitions.get("calibration", [])) < 19:
        raise ValueError("v2 conformal calibration requires >= 19 calibration sessions at alpha=0.05")
    if len(partitions.get("holdout", [])) < 3:
        raise ValueError("v2 holdout requires >= 3 independent family sessions")

    plan = {
        "scope": {
            "boundary": boundary,
            "geometry": geometry,
            "unit": "one prediction",
            "processor": processor,
            "error_budget": error_budget,
            "absolute_error_budget": absolute_error_budget,
            "transfer": transfer,
        },
        "partitions": partitions,
    }
    plan_path = root / "plan.json"
    design_path = root / "design.json"
    if design_path.exists():
        raise FileExistsError(f"refusing to overwrite existing design.json in {root}")
    v2.write(plan_path, plan)
    design_obj = v2.design(root, plan)
    v2.write(design_path, design_obj)
    return design_obj, v2.digest(design_path), v2.pin(root)


def run_v2_pipeline(root: Path, design_sha: str, trace_sha: str, output_json: Path | None = None) -> dict[str, Any]:
    """Run full `reference_v2.run_validation` and verify conservative claim guards."""
    res = v2.run_validation(root, design_sha, trace_sha)
    if res.get("claim_authorized") or res.get("physical_energy_measured"):
        raise AssertionError("calibration screening output must never pre-authorize physical energy claims")
    if output_json is not None:
        v2.write(output_json, res)
    return res


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("root", type=Path, help="Dataset root containing session subdirectories")
    p.add_argument("--partitions-json", type=Path, required=True, help="JSON mapping fit/calibration/holdout session IDs")
    p.add_argument("--processor", required=True)
    p.add_argument("--transfer", action="store_true", help="Require disjoint processors across fit/calibration/holdout")
    p.add_argument("--geometry", choices=tuple(v2.GEOMETRIES), default="small")
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args(argv)
    parts = json.loads(args.partitions_json.read_text(encoding="utf-8"))
    _, d_sha, t_sha = assemble_plan(
        args.root.resolve(),
        parts,
        processor=args.processor,
        transfer=args.transfer,
        geometry=args.geometry,
    )
    res = run_v2_pipeline(args.root.resolve(), d_sha, t_sha, args.output.resolve())
    print(json.dumps({
        "design_sha256": d_sha,
        "evidence_sha256": t_sha,
        "meets_screening_criteria": res["meets_screening_criteria"],
        "claim_authorized": res["claim_authorized"],
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
