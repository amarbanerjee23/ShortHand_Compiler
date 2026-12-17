"""Physically grounded E3 energy models, exact rational dominance, and split-conformal bounds.

Every energy value emitted by this module is an E3 analytical/simulation estimate
(never an E0/E1 physical measurement), so `claim_authorized` and
`physical_energy_measured` are always False.
"""

from __future__ import annotations

import json
import math
import sys
from fractions import Fraction
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "veda"))
from analyze import extreme as veda_extreme

# Units: picojoules per unit count.
# For duration_ns: 1 Watt = 1 J/s = 1e12 pJ / 1e9 ns = 1000 pJ/ns.
FEATURES = (
    "duration_ns",
    "Ir",
    "Dr",
    "Dw",
    "I1mr",
    "D1mr",
    "D1mw",
    "ILmr",
    "DLmr",
    "DLmw",
    "Bc",
    "Bi",
    "Bcm",
    "Bim",
)

# Literature-grounded physical energy-per-event bounds (pJ/event) + static power (pJ/ns).
# Sources: Horowitz (ISSCC 2014) scaled for 7nm/22nm + Molka et al. cache/DRAM energy.
PHYSICAL_BOX_FAMILIES: dict[str, dict[str, Any]] = {
    "desktop-7nm-e3": {
        "id": "desktop-7nm-e3",
        "description": "7nm-class desktop core: static 4-12 W, L1/LLC/DRAM + branch flush pJ bounds",
        "relative_error": Fraction(1, 20),  # +-5% model-discrepancy allowance
        "bounds_pj": {
            "duration_ns": (4000, 12000),  # 4 W .. 12 W
            "Ir": (10, 35),
            "Dr": (15, 50),
            "Dw": (20, 65),
            "I1mr": (100, 350),
            "D1mr": (100, 350),
            "D1mw": (120, 400),
            "ILmr": (1500, 5000),
            "DLmr": (1500, 5000),
            "DLmw": (1800, 6000),
            "Bc": (5, 20),
            "Bi": (8, 25),
            "Bcm": (150, 500),
            "Bim": (200, 650),
        },
    },
    "server-22nm-e3": {
        "id": "server-22nm-e3",
        "description": "22nm-class server core: static 12-30 W, Horowitz/Molka pJ bounds",
        "relative_error": Fraction(1, 20),
        "bounds_pj": {
            "duration_ns": (12000, 30000),  # 12 W .. 30 W
            "Ir": (30, 90),
            "Dr": (45, 140),
            "Dw": (60, 175),
            "I1mr": (250, 800),
            "D1mr": (250, 800),
            "D1mw": (300, 950),
            "ILmr": (3500, 12000),
            "DLmr": (3500, 12000),
            "DLmw": (4000, 14000),
            "Bc": (15, 50),
            "Bi": (20, 65),
            "Bcm": (400, 1200),
            "Bim": (500, 1500),
        },
    },
}


def validate_observation(obs, features=FEATURES):
    """Every recorded coordinate must be explicit, including zero counts."""
    if (not isinstance(obs, dict) or len(set(features)) != len(features)
            or "duration_ns" not in features or not set(features) <= set(FEATURES)
            or set(obs) != set(features)):
        raise ValueError("incomplete or mismatched activity schema")
    if any(type(v) is not int or v < 0 for v in obs.values()) or obs["duration_ns"] == 0:
        raise ValueError("expected integer counts and a positive native duration")


def envelope(rows):
    if not rows:
        raise ValueError("empty observation set")
    for row in rows:
        validate_observation(row)
    return ([min(o[f] for o in rows) for f in FEATURES],
            [max(o[f] for o in rows) for f in FEATURES])


def conformal_index(n, alpha):
    """Zero-based split-conformal order statistic. Never clip an unavailable rank."""
    if type(alpha) not in (int, float) or not 0 < alpha < 1:
        raise ValueError("alpha must be in (0,1)")
    rank = math.ceil((n + 1) * (1 - Fraction(str(alpha))))
    if rank > n:
        raise ValueError("insufficient independent calibration scores for finite bound")
    return rank - 1


def energy_pj_bounds(observation: dict[str, int], family_id: str) -> tuple[Fraction, Fraction]:
    """Return exact [min_pj, max_pj] bounds for one observation under a physical E3 family."""
    validate_observation(observation)
    fam = PHYSICAL_BOX_FAMILIES[family_id]
    bounds = fam["bounds_pj"]
    rel = fam["relative_error"]
    lo = Fraction(0)
    hi = Fraction(0)
    for feat in FEATURES:
        count = observation[feat]
        w_lo, w_hi = bounds[feat]
        lo += count * Fraction(w_lo)
        hi += count * Fraction(w_hi)
    return lo * (1 - rel), hi * (1 + rel)


def exact_dominance_interval(
    solver_exe: str | Path,
    family_id: str,
    candidate_obs: list[dict[str, int]],
    baseline_obs: list[dict[str, int]],
) -> dict[str, Any]:
    """Compute exact rational [min_ratio, max_ratio] of candidate/baseline E3 energy using GMP solver."""
    if not candidate_obs or not baseline_obs:
        raise ValueError("candidate and baseline observation lists must be non-empty")
    fam = PHYSICAL_BOX_FAMILIES[family_id]
    bounds_map = fam["bounds_pj"]
    rel = fam["relative_error"]
    u_lo, u_hi = 1 - rel, 1 + rel

    cand_lo, cand_hi = envelope(candidate_obs)
    base_lo, base_hi = envelope(baseline_obs)

    box = [(Fraction(bounds_map[f][0]), Fraction(bounds_map[f][1])) for f in FEATURES]

    max_res = veda_extreme(
        str(solver_exe),
        "box",
        True,
        [Fraction(c) * u_hi for c in cand_hi],
        [Fraction(b) * u_lo for b in base_lo],
        box,
        0,
    )
    min_res = veda_extreme(
        str(solver_exe),
        "box",
        False,
        [Fraction(c) * u_lo for c in cand_lo],
        [Fraction(b) * u_hi for b in base_hi],
        box,
        0,
    )
    max_r = Fraction(max_res["ratio"])
    min_r = Fraction(min_res["ratio"])
    return {
        "schema": "shorthand.physics_bench.e3_dominance.v1",
        "evidence_class": "E3",
        "physical_energy_measured": False,
        "claim_authorized": False,
        "family": family_id,
        "min_ratio_exact": str(min_r),
        "max_ratio_exact": str(max_r),
        "min_ratio": float(min_r),
        "max_ratio": float(max_r),
        "strict_e3_dominance": bool(max_r < 1),
        "max_witness": max_res,
        "min_witness": min_res,
    }


def _nnls_projected_gd(X: list[list[float]], y: list[float], l2: float = 1e-6) -> list[float]:
    """Deterministic nonnegative ridge regression via projected gradient descent."""
    if not X or len(X) != len(y):
        raise ValueError("X and y must be non-empty and have matching length")
    d = len(X[0])
    # Scale features by column norms for numerical conditioning
    scales = []
    for j in range(d):
        norm = math.sqrt(sum(row[j] * row[j] for row in X) / len(X))
        scales.append(norm if norm > 0.0 else 1.0)
    Xs = [[row[j] / scales[j] for j in range(d)] for row in X]

    # Lipschitz bound L = ||Xs^T Xs||_F / n + l2
    n = float(len(Xs))
    gram = [[sum(Xs[i][a] * Xs[i][b] for i in range(len(Xs))) / n for b in range(d)] for a in range(d)]
    lip = math.sqrt(sum(v * v for row in gram for v in row)) + l2
    step = 1.0 / max(lip, 1e-9)

    w = [0.0] * d
    for _ in range(4000):
        grad = [l2 * w[j] for j in range(d)]
        for i in range(len(Xs)):
            pred = sum(Xs[i][j] * w[j] for j in range(d))
            err = pred - y[i]
            for j in range(d):
                grad[j] += (Xs[i][j] * err) / n
        w_new = [max(0.0, w[j] - step * grad[j]) for j in range(d)]
        if max(abs(w_new[j] - w[j]) for j in range(d)) < 1e-12:
            w = w_new
            break
        w = w_new
    return [w[j] / scales[j] for j in range(d)]


def fit_conformal_e3(
    train_rows: list[tuple[dict[str, int], float]],
    calib_rows: list[tuple[dict[str, int], float]],
    features: tuple[str, ...] = FEATURES,
    alpha: float = 0.05,
) -> dict[str, Any]:
    """Fit nonnegative ridge E3 model on train_rows and calibrate split-conformal intervals."""
    if len(train_rows) < 6 or len(calib_rows) < 6:
        raise ValueError("split-conformal E3 requires >= 6 train and >= 6 calibration rows")
    if not (0.0 < alpha < 1.0):
        raise ValueError("alpha must be in (0, 1)")
    q_idx = conformal_index(len(calib_rows), alpha)
    for obs, target in train_rows + calib_rows:
        validate_observation(obs, features)
        if type(target) not in (int, float) or not math.isfinite(target) or target < 0.0:
            raise ValueError("all target energy values must be finite and nonnegative")

    X_tr = [[float(obs[f]) for f in features] for obs, _ in train_rows]
    y_tr = [float(t) for _, t in train_rows]
    weights = _nnls_projected_gd(X_tr, y_tr)

    def predict(obs: dict[str, int]) -> float:
        return sum(weights[j] * float(obs[f]) for j, f in enumerate(features))

    residuals = sorted(abs(float(target) - predict(obs)) for obs, target in calib_rows)
    n_cal = len(residuals)
    q_hat = residuals[q_idx]

    return {
        "schema": "shorthand.physics_bench.conformal_e3.v1",
        "evidence_class": "E3",
        "physical_energy_measured": False,
        "claim_authorized": False,
        "alpha": alpha,
        "features": list(features),
        "weights": dict(zip(features, weights)),
        "conformal_half_width": q_hat,
        "train_count": len(train_rows),
        "calib_count": n_cal,
    }


def predict_conformal_e3(model: dict[str, Any], obs: dict[str, int]) -> tuple[float, float, float]:
    """Return (point_estimate, lower_bound, upper_bound) using a fitted conformal E3 model."""
    validate_observation(obs, model["features"])
    est = sum(model["weights"][f] * float(obs[f]) for f in model["features"])
    q = float(model["conformal_half_width"])
    return est, max(0.0, est - q), est + q
