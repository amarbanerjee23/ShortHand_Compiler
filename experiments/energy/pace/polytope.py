"""Certified exact-rational PACE polytope dominance & primal-dual verification."""

from __future__ import annotations

import subprocess
import sys
from fractions import Fraction
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from physics_bench.models import FEATURES, PHYSICAL_BOX_FAMILIES  # noqa: E402

# Disjoint thermodynamic monotonicity chains (hit energy <= miss energy <= lower-tier miss).
THERMODYNAMIC_CHAINS: tuple[tuple[str, ...], ...] = (
    ("Ir", "I1mr", "ILmr"),
    ("Dr", "D1mr", "DLmr"),
    ("Dw", "D1mw", "DLmw"),
    ("Bc", "Bcm"),
    ("Bi", "Bim"),
)

THERMODYNAMIC_FAMILIES: dict[str, dict[str, Any]] = {
    "desktop-7nm-thermo-e3": {
        "id": "desktop-7nm-thermo-e3",
        "base_family": "desktop-7nm-e3",
        "description": "7nm desktop box + thermodynamic cache/branch hierarchy inequalities",
        "relative_error": PHYSICAL_BOX_FAMILIES["desktop-7nm-e3"]["relative_error"],
        "bounds_pj": dict(PHYSICAL_BOX_FAMILIES["desktop-7nm-e3"]["bounds_pj"]),
        "chains": THERMODYNAMIC_CHAINS,
    },
    "server-22nm-thermo-e3": {
        "id": "server-22nm-thermo-e3",
        "base_family": "server-22nm-e3",
        "description": "22nm server box + thermodynamic cache/branch hierarchy inequalities",
        "relative_error": PHYSICAL_BOX_FAMILIES["server-22nm-e3"]["relative_error"],
        "bounds_pj": dict(PHYSICAL_BOX_FAMILIES["server-22nm-e3"]["bounds_pj"]),
        "chains": THERMODYNAMIC_CHAINS,
    },
}

DEFAULT_THERMODYNAMIC_HULL: tuple[str, ...] = (
    "desktop-7nm-thermo-e3",
    "server-22nm-thermo-e3",
)


def build_thermodynamic_box_constraints(
    family_id: str,
    features: tuple[str, ...] = FEATURES,
) -> tuple[list[list[Fraction]], list[Fraction], Fraction]:
    """Return (C, d, relative_error) encoding C w <= d (box bounds + thermodynamic chains)."""
    fam = THERMODYNAMIC_FAMILIES[family_id]
    bounds = fam["bounds_pj"]
    chains = fam["chains"]
    n = len(features)
    idx = {name: i for i, name in enumerate(features)}

    C: list[list[Fraction]] = []
    d: list[Fraction] = []

    for j, feat in enumerate(features):
        lo, hi = bounds[feat]
        row_hi = [Fraction(0)] * n
        row_hi[j] = Fraction(1)
        C.append(row_hi)
        d.append(Fraction(hi))

        row_lo = [Fraction(0)] * n
        row_lo[j] = Fraction(-1)
        C.append(row_lo)
        d.append(-Fraction(lo))

    for chain in chains:
        for k in range(len(chain) - 1):
            a_name, b_name = chain[k], chain[k + 1]
            if a_name in idx and b_name in idx:
                row = [Fraction(0)] * n
                row[idx[a_name]] = Fraction(1)
                row[idx[b_name]] = Fraction(-1)
                C.append(row)
                d.append(Fraction(0))

    return C, d, Fraction(fam["relative_error"])


def verify_primal_dual_certificate(
    maximize: bool,
    a: list[Fraction],
    b: list[Fraction],
    C: list[list[Fraction]],
    d: list[Fraction],
    primal_ratio: Fraction,
    weights: list[Fraction],
    dual_mu: Fraction,
    dual_lambda: list[Fraction],
    alpha: Fraction = Fraction(0),
    beta: Fraction = Fraction(0),
) -> None:
    """Verify exact primal feasibility, dual feasibility, and strong duality in Python Fraction."""
    n = len(a)
    m = len(C)
    if len(b) != n or len(weights) != n or len(d) != m or len(dual_lambda) != m:
        raise ValueError("dimension mismatch in primal-dual certificate")

    if any(w < 0 for w in weights):
        raise ValueError("primal weight negative")
    for r in range(m):
        if len(C[r]) != n:
            raise ValueError("constraint row dimension mismatch")
        lhs = sum(C[r][j] * weights[j] for j in range(n))
        if lhs > d[r]:
            raise ValueError(f"primal constraint row {r} violated: {lhs} > {d[r]}")

    denom = sum(b[j] * weights[j] for j in range(n)) + beta
    if denom <= 0:
        raise ValueError(f"nonpositive primal denominator: {denom}")
    numer = sum(a[j] * weights[j] for j in range(n)) + alpha
    if numer / denom != primal_ratio:
        raise ValueError(f"primal objective mismatch: {numer / denom} != {primal_ratio}")

    if any(lam < 0 for lam in dual_lambda):
        raise ValueError("dual multiplier lambda negative")

    if maximize:
        for j in range(n):
            lhs = sum(C[r][j] * dual_lambda[r] for r in range(m)) + dual_mu * b[j]
            if lhs < a[j]:
                raise ValueError(f"dual max constraint j={j} violated: {lhs} < {a[j]}")
        t_lhs = -sum(d[r] * dual_lambda[r] for r in range(m)) + dual_mu * beta
        if t_lhs < alpha:
            raise ValueError(f"dual max homogenization constraint violated: {t_lhs} < {alpha}")
    else:
        for j in range(n):
            lhs = -sum(C[r][j] * dual_lambda[r] for r in range(m)) + dual_mu * b[j]
            if lhs > a[j]:
                raise ValueError(f"dual min constraint j={j} violated: {lhs} > {a[j]}")
        t_lhs = sum(d[r] * dual_lambda[r] for r in range(m)) + dual_mu * beta
        if t_lhs > alpha:
            raise ValueError(f"dual min homogenization constraint violated: {t_lhs} > {alpha}")

    if primal_ratio != dual_mu:
        raise ValueError(f"strong duality gap: primal={primal_ratio} != dual_mu={dual_mu}")


def solve_polytope_extremum(
    solver_exe: str | Path,
    maximize: bool,
    a: list[Fraction],
    b: list[Fraction],
    C: list[list[Fraction]],
    d: list[Fraction],
    alpha: Fraction = Fraction(0),
    beta: Fraction = Fraction(0),
) -> dict[str, Any]:
    """Run C++ GMP `polytope` solver and verify its primal-dual certificate in exact Fraction arithmetic."""
    n = len(a)
    m = len(C)
    if n == 0 or m == 0 or len(b) != n or len(d) != m:
        raise ValueError("invalid polytope dimensions")

    sense = "max" if maximize else "min"
    lines = [
        f"{n} {m}",
        f"{Fraction(alpha)} {Fraction(beta)}",
        " ".join(str(Fraction(x)) for x in a),
        " ".join(str(Fraction(x)) for x in b),
    ]
    for r in range(m):
        lines.append(" ".join(str(Fraction(x)) for x in C[r]) + f" {Fraction(d[r])}")

    proc = subprocess.run(
        [str(solver_exe), "polytope", sense],
        input="\n".join(lines) + "\n",
        text=True,
        capture_output=True,
    )
    if proc.returncode != 0:
        raise ValueError(proc.stderr.strip() or f"polytope solver failed ({proc.returncode})")

    tokens = proc.stdout.split()
    expected_tokens = 1 + n + 1 + m
    if len(tokens) != expected_tokens:
        raise ValueError(f"unexpected solver output length {len(tokens)} != {expected_tokens}")

    vals = [Fraction(tok) for tok in tokens]
    ratio = vals[0]
    weights = vals[1 : 1 + n]
    dual_mu = vals[1 + n]
    dual_lambda = vals[2 + n :]

    verify_primal_dual_certificate(
        maximize=maximize,
        a=[Fraction(x) for x in a],
        b=[Fraction(x) for x in b],
        C=[[Fraction(x) for x in row] for row in C],
        d=[Fraction(x) for x in d],
        primal_ratio=ratio,
        weights=weights,
        dual_mu=dual_mu,
        dual_lambda=dual_lambda,
        alpha=Fraction(alpha),
        beta=Fraction(beta),
    )

    return {
        "ratio": str(ratio),
        "ratio_float": float(ratio),
        "weights": [str(w) for w in weights],
        "dual_mu": str(dual_mu),
        "dual_lambda": [str(lam) for lam in dual_lambda],
        "primal_dual_verified": True,
    }


def exact_polytope_dominance(
    solver_exe: str | Path,
    family_or_hull: str | tuple[str, ...] | list[str],
    candidate_obs: list[dict[str, int]],
    baseline_obs: list[dict[str, int]],
) -> dict[str, Any]:
    """Compute certified rational [min_ratio, max_ratio] over a thermodynamic polytope or multi-SKU convex hull."""
    if not candidate_obs or not baseline_obs:
        raise ValueError("candidate and baseline observation lists must be non-empty")

    families = (family_or_hull,) if isinstance(family_or_hull, str) else tuple(family_or_hull)
    if not families:
        raise ValueError("at least one thermodynamic family must be specified")

    cand_lo = [min(int(o.get(f, 0)) for o in candidate_obs) for f in FEATURES]
    cand_hi = [max(int(o.get(f, 0)) for o in candidate_obs) for f in FEATURES]
    base_lo = [min(int(o.get(f, 0)) for o in baseline_obs) for f in FEATURES]
    base_hi = [max(int(o.get(f, 0)) for o in baseline_obs) for f in FEATURES]

    per_family: dict[str, dict[str, Any]] = {}
    best_min: Fraction | None = None
    best_max: Fraction | None = None
    min_witness: dict[str, Any] | None = None
    max_witness: dict[str, Any] | None = None

    for fam_id in families:
        C, d, rel = build_thermodynamic_box_constraints(fam_id, FEATURES)
        u_lo = Fraction(1) - rel
        u_hi = Fraction(1) + rel

        max_res = solve_polytope_extremum(
            solver_exe=solver_exe,
            maximize=True,
            a=[Fraction(c) * u_hi for c in cand_hi],
            b=[Fraction(b) * u_lo for b in base_lo],
            C=C,
            d=d,
        )
        min_res = solve_polytope_extremum(
            solver_exe=solver_exe,
            maximize=False,
            a=[Fraction(c) * u_lo for c in cand_lo],
            b=[Fraction(b) * u_hi for b in base_hi],
            C=C,
            d=d,
        )

        r_max = Fraction(max_res["ratio"])
        r_min = Fraction(min_res["ratio"])
        per_family[fam_id] = {
            "min_ratio_exact": str(r_min),
            "max_ratio_exact": str(r_max),
            "min_ratio": float(r_min),
            "max_ratio": float(r_max),
            "strict_polytope_dominance": bool(r_max < 1),
            "max_certificate": max_res,
            "min_certificate": min_res,
        }
        if best_max is None or r_max > best_max:
            best_max = r_max
            max_witness = {"family": fam_id, **max_res}
        if best_min is None or r_min < best_min:
            best_min = r_min
            min_witness = {"family": fam_id, **min_res}

    assert best_min is not None and best_max is not None
    return {
        "schema": "shorthand.pace.polytope_dominance.v1",
        "evidence_class": "E3",
        "physical_energy_measured": False,
        "claim_authorized": False,
        "families": list(families),
        "min_ratio_exact": str(best_min),
        "max_ratio_exact": str(best_max),
        "min_ratio": float(best_min),
        "max_ratio": float(best_max),
        "strict_polytope_dominance": bool(best_max < 1),
        "primal_dual_verified": True,
        "per_family_certificates": per_family,
        "max_witness": max_witness,
        "min_witness": min_witness,
    }
