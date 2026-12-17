"""PACE: Physics-Constrained Attribution & Conformal Energy package."""

from pace.abba import evaluate_abba_campaign
from pace.calibrate import (
    evaluate_calibration_condition_number,
    fit_conformal_pace,
    fit_thermodynamic_nnls,
    predict_conformal_pace,
    project_monotone_nonnegative,
)
from pace.polytope import (
    DEFAULT_THERMODYNAMIC_HULL,
    THERMODYNAMIC_CHAINS,
    THERMODYNAMIC_FAMILIES,
    build_thermodynamic_box_constraints,
    exact_polytope_dominance,
    solve_polytope_extremum,
    verify_primal_dual_certificate,
)

__all__ = [
    "DEFAULT_THERMODYNAMIC_HULL",
    "THERMODYNAMIC_CHAINS",
    "THERMODYNAMIC_FAMILIES",
    "build_thermodynamic_box_constraints",
    "evaluate_abba_campaign",
    "evaluate_calibration_condition_number",
    "exact_polytope_dominance",
    "fit_conformal_pace",
    "fit_thermodynamic_nnls",
    "predict_conformal_pace",
    "project_monotone_nonnegative",
    "solve_polytope_extremum",
    "verify_primal_dual_certificate",
]
