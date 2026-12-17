"""Drift-canceling interleaved ABBA/BAAB evaluation protocol with mandatory AA null-control gate."""

from __future__ import annotations

import math
import random
from typing import Any, Sequence


def _samples(seq):
    if any(type(v) not in (int, float) or not math.isfinite(v) or v <= 0 for v in seq):
        raise ValueError("samples must be finite positive numbers")
    return list(map(float, seq))


def _mean(xs: Sequence[float]) -> float:
    return sum(xs) / len(xs)


def _extract_pair(block: dict[str, Any]) -> tuple[float, float]:
    """Extract drift-canceled `(mean_A, mean_B)` from one ABBA or BAAB block."""
    pattern = block.get("pattern")
    seq = block.get("samples")
    if pattern not in ("ABBA", "BAAB") or not isinstance(seq, Sequence) or len(seq) != 4:
        raise ValueError(f"block must specify pattern ABBA|BAAB and 4 samples, got {block}")
    vals = _samples(seq)
    if pattern == "ABBA":
        a_mean = 0.5 * (vals[0] + vals[3])
        b_mean = 0.5 * (vals[1] + vals[2])
    else:
        b_mean = 0.5 * (vals[0] + vals[3])
        a_mean = 0.5 * (vals[1] + vals[2])
    return a_mean, b_mean


def evaluate_abba_campaign(
    aa_blocks: Sequence[tuple[float, float] | Sequence[float]],
    comparison_blocks: Sequence[dict[str, Any]],
    aa_tolerance: float = 0.02,
    thermal_drift_c_per_min: float | None = None,
    max_thermal_drift_c_per_min: float = 0.5,
    bootstrap_resamples: int = 2000,
    seed: int = 104,
) -> dict[str, Any]:
    """Validate thermal/AA null-control gates and evaluate paired ABBA/BAAB energy ratios (A / B).

    Always leaves `claim_authorized=False` (external release closeout governance controls claims).
    """
    if not aa_blocks or not comparison_blocks:
        raise ValueError("aa_blocks and comparison_blocks must be non-empty")
    if type(bootstrap_resamples) is not int or bootstrap_resamples < 1000:
        raise ValueError("at least 1000 bootstrap resamples required")
    if any(type(v) not in (float, int) or not math.isfinite(v) or v <= 0
           for v in (aa_tolerance, max_thermal_drift_c_per_min)) or aa_tolerance >= 1:
        raise ValueError("tolerances must be positive")

    # 1. Thermal pre-burn gate
    if (type(thermal_drift_c_per_min) not in (int, float)
            or not math.isfinite(thermal_drift_c_per_min)
            or abs(thermal_drift_c_per_min) > max_thermal_drift_c_per_min):
        return {
            "schema": "shorthand.pace.abba_campaign.v1",
            "status": "rejected_thermal_drift",
            "thermal_stable": False,
            "null_control_passed": False,
            "claim_authorized": False,
            "thermal_drift_c_per_min": thermal_drift_c_per_min if type(thermal_drift_c_per_min) in (float, int) and math.isfinite(thermal_drift_c_per_min) else None,
            "max_thermal_drift_c_per_min": max_thermal_drift_c_per_min,
        }

    # 2. Mandatory AA null-control gate (A1 vs A2 pairs)
    aa_ratios: list[float] = []
    aa_a1: list[float] = []
    aa_a2: list[float] = []
    for block in aa_blocks:
        block = _samples(block)
        if len(block) == 2:
            v1, v2 = float(block[0]), float(block[1])
        elif len(block) == 4:
            # ABBA-symmetric A-A-A-A block: outer pair vs inner pair also cancels drift.
            v1 = 0.5 * (float(block[0]) + float(block[3]))
            v2 = 0.5 * (float(block[1]) + float(block[2]))
        else:
            raise ValueError("each AA null-control block must have length 2 or 4")
        if not math.isfinite(v1) or not math.isfinite(v2) or v1 <= 0.0 or v2 <= 0.0:
            raise ValueError("invalid nonpositive AA control measurement")
        aa_a1.append(v1)
        aa_a2.append(v2)
        aa_ratios.append(v1 / v2)

    pooled_aa_ratio = sum(aa_a1) / sum(aa_a2)
    max_aa_dev = max(abs(r - 1.0) for r in aa_ratios)
    aa_passed = all(1 - aa_tolerance <= r <= 1 + aa_tolerance for r in [pooled_aa_ratio, *aa_ratios])
    if not aa_passed:
        return {
            "schema": "shorthand.pace.abba_campaign.v1",
            "status": "rejected_null_control",
            "thermal_stable": True,
            "null_control_passed": False,
            "claim_authorized": False,
            "aa_pooled_ratio": pooled_aa_ratio,
            "aa_max_deviation": max_aa_dev,
            "aa_tolerance": aa_tolerance,
        }

    if (len(aa_blocks) < 2 or len(comparison_blocks) < 4
            or sum(b.get("pattern") == "ABBA" for b in comparison_blocks) * 2 != len(comparison_blocks)):
        return dict(schema="shorthand.pace.abba_campaign.v1", status="insufficient_balanced_blocks",
                    thermal_stable=True, null_control_passed=True, claim_authorized=False)

    # 3. Interleaved ABBA/BAAB paired block evaluation
    pair_means = [_extract_pair(block) for block in comparison_blocks]
    a_vals = [p[0] for p in pair_means]
    b_vals = [p[1] for p in pair_means]
    block_ratios = [a / b for a, b in pair_means]
    pooled_ratio = sum(a_vals) / sum(b_vals)

    rng = random.Random(seed)
    k = len(pair_means)
    boot_ratios: list[float] = []
    for _ in range(bootstrap_resamples):
        idxs = [rng.randrange(k) for _ in range(k)]
        boot_a = sum(a_vals[i] for i in idxs)
        boot_b = sum(b_vals[i] for i in idxs)
        boot_ratios.append(boot_a / boot_b)
    boot_ratios.sort()
    lo_idx = max(0, int(0.025 * len(boot_ratios)))
    hi_idx = min(len(boot_ratios) - 1, int(0.975 * len(boot_ratios)))
    ci_low = boot_ratios[lo_idx]
    ci_high = boot_ratios[hi_idx]

    mean_paired_diff = _mean([a - b for a, b in pair_means])

    return {
        "schema": "shorthand.pace.abba_campaign.v1",
        "status": "verified_measurements_only",
        "thermal_stable": True,
        "null_control_passed": True,
        "claim_authorized": False,
        "aa_pooled_ratio": pooled_aa_ratio,
        "aa_tolerance": aa_tolerance,
        "block_count": k,
        "mean_paired_diff": mean_paired_diff,
        "mean_block_ratio": _mean(block_ratios),
        "pooled_ratio": pooled_ratio,
        "ci95_low": ci_low,
        "ci95_high": ci_high,
        "strict_ci_below_one": bool(ci_high < 1.0),
    }
