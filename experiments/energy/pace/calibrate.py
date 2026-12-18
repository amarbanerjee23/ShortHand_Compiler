"""Thermodynamically constrained NNLS (Weighted-PAVA FISTA) and V(f)^2 split-conformal calibration."""

from __future__ import annotations

import math
from typing import Any, Sequence

from physics_bench.models import conformal_index, validate_observation
from pace.polytope import FEATURES, THERMODYNAMIC_CHAINS


def _weighted_pava_nondecreasing(z: list[float], weights: list[float]) -> list[float]:
    """Exact O(L) projection onto {u_0 <= u_1 <= ... <= u_{L-1}} under diagonal weights."""
    blocks: list[list[float]] = []  # [weighted_sum, weight_sum, count]
    for zi, wi in zip(z, weights):
        blocks.append([zi * wi, wi, 1.0])
        while len(blocks) >= 2:
            mean_prev = blocks[-2][0] / blocks[-2][1]
            mean_curr = blocks[-1][0] / blocks[-1][1]
            if mean_prev <= mean_curr:
                break
            blocks[-2][0] += blocks[-1][0]
            blocks[-2][1] += blocks[-1][1]
            blocks[-2][2] += blocks[-1][2]
            blocks.pop()
    out: list[float] = []
    for w_sum, weight_tot, cnt in blocks:
        val = w_sum / weight_tot
        out.extend([val] * int(cnt))
    return out


def project_monotone_nonnegative(
    z: Sequence[float],
    chains: tuple[tuple[str, ...], ...] = THERMODYNAMIC_CHAINS,
    features: tuple[str, ...] = FEATURES,
    metric_weights: Sequence[float] | None = None,
) -> list[float]:
    """Exact projection onto {w >= 0, w_{c0} <= w_{c1} <= ...} under diagonal metric D."""
    d = len(features)
    if len(z) != d:
        raise ValueError("vector length mismatch in thermodynamic projection")
    w_diag = [1.0] * d if metric_weights is None else [float(v) for v in metric_weights]
    if len(w_diag) != d or any(v <= 0.0 for v in w_diag):
        raise ValueError("metric_weights must be positive")

    out = [max(0.0, float(v)) for v in z]
    idx = {name: i for i, name in enumerate(features)}
    for chain in chains:
        c_idx = [idx[name] for name in chain if name in idx]
        if len(c_idx) < 2:
            continue
        sub_z = [float(z[i]) for i in c_idx]
        sub_w = [w_diag[i] for i in c_idx]
        iso = _weighted_pava_nondecreasing(sub_z, sub_w)
        for pos, val in zip(c_idx, iso):
            out[pos] = max(0.0, val)
    return out


def _symmetric_eigenvalues_jacobi(mat: list[list[float]], max_sweeps: int = 80) -> list[float]:
    """Compute eigenvalues of a small real symmetric matrix via cyclic Jacobi rotations."""
    n = len(mat)
    A = [[float(mat[i][j]) for j in range(n)] for i in range(n)]
    for _ in range(max_sweeps):
        off_max = 0.0
        p = 0
        q = 1 if n > 1 else 0
        for i in range(n):
            for j in range(i + 1, n):
                v = abs(A[i][j])
                if v > off_max:
                    off_max = v
                    p, q = i, j
        if off_max <= 1e-15 or n <= 1:
            break
        app = A[p][p]
        aqq = A[q][q]
        apq = A[p][q]
        tau = (aqq - app) / (2.0 * apq)
        t = (1.0 / (abs(tau) + math.sqrt(1.0 + tau * tau))) * (1.0 if tau >= 0.0 else -1.0)
        c = 1.0 / math.sqrt(1.0 + t * t)
        s = t * c
        A[p][p] = app - t * apq
        A[q][q] = aqq + t * apq
        A[p][q] = 0.0
        A[q][p] = 0.0
        for k in range(n):
            if k == p or k == q:
                continue
            akp = A[k][p]
            akq = A[k][q]
            A[k][p] = c * akp - s * akq
            A[p][k] = A[k][p]
            A[k][q] = s * akp + c * akq
            A[q][k] = A[k][q]
    return [A[i][i] for i in range(n)]


def evaluate_calibration_condition_number(X: Sequence[Sequence[float]]) -> float:
    """Return spectral condition number kappa(X_col_normalized) via Jacobi eigenvalues of G."""
    if not X or not X[0]:
        raise ValueError("X must be non-empty")
    d = len(X[0])
    norms = []
    for j in range(d):
        s = math.sqrt(sum(float(row[j]) ** 2 for row in X))
        if s == 0.0:
            return math.inf
        norms.append(s)
    gram = [
        [sum((float(row[a]) / norms[a]) * (float(row[b]) / norms[b]) for row in X) for b in range(d)]
        for a in range(d)
    ]
    evals = _symmetric_eigenvalues_jacobi(gram)
    lam_max = max(evals)
    lam_min = min(evals)
    if lam_min <= 1e-15:
        return math.inf
    return math.sqrt(max(0.0, lam_max) / lam_min)


def fit_thermodynamic_nnls(
    X: Sequence[Sequence[float]],
    y: Sequence[float],
    features: tuple[str, ...] = FEATURES,
    chains: tuple[tuple[str, ...], ...] = THERMODYNAMIC_CHAINS,
    l2: float = 1e-10,
    max_iter: int = 20000,
) -> dict[str, Any]:
    """Solve min_{w in C} 0.5/n ||Xw - y||^2 + 0.5*l2 ||w||^2 using D-preconditioned FISTA."""
    n_rows = len(X)
    if n_rows == 0 or len(y) != n_rows:
        raise ValueError("X and y must be non-empty with equal length")
    d = len(features)
    if any(len(row) != d for row in X):
        raise ValueError("feature column count mismatch")

    X_mat = [[float(row[j]) for j in range(d)] for row in X]
    y_vec = [float(v) for v in y]
    n_f = float(n_rows)

    H = [
        [sum(X_mat[i][a] * X_mat[i][b] for i in range(n_rows)) / n_f + (l2 if a == b else 0.0) for b in range(d)]
        for a in range(d)
    ]
    g0 = [sum(X_mat[i][j] * y_vec[i] for i in range(n_rows)) / n_f for j in range(d)]

    # Diagonal preconditioner D ensures fast convergence even when counters span orders of magnitude.
    diag = [max(H[j][j], 1e-12) for j in range(d)]
    inv_sqrt_d = [1.0 / math.sqrt(v) for v in diag]
    H_norm = [[H[a][b] * inv_sqrt_d[a] * inv_sqrt_d[b] for b in range(d)] for a in range(d)]

    # Top eigenvalue of H_norm via power iteration + safety margin.
    v = [1.0 / math.sqrt(float(d))] * d
    for _ in range(40):
        hv = [sum(H_norm[a][b] * v[b] for b in range(d)) for a in range(d)]
        norm_hv = math.sqrt(sum(x * x for x in hv))
        if norm_hv <= 0.0:
            break
        v = [x / norm_hv for x in hv]
    L_d = max(1e-6, sum(v[a] * sum(H_norm[a][b] * v[b] for b in range(d)) for a in range(d)) * 1.05)
    inv_step = 1.0 / L_d

    def grad(w_vec: list[float]) -> list[float]:
        return [sum(H[a][b] * w_vec[b] for b in range(d)) - g0[a] for a in range(d)]

    w = [0.0] * d
    y_ext = list(w)
    t_k = 1.0
    prev_kkt = math.inf
    for it in range(max_iter):
        gy = grad(y_ext)
        z = [y_ext[j] - (inv_step / diag[j]) * gy[j] for j in range(d)]
        w_next = project_monotone_nonnegative(z, chains=chains, features=features, metric_weights=diag)

        # Adaptive gradient-restart check: dot(y_ext - w_next, w_next - w) > 0 means overshoot.
        restart = sum((y_ext[j] - w_next[j]) * (w_next[j] - w[j]) for j in range(d)) > 0.0
        if restart:
            t_next = 1.0
            y_ext = list(w_next)
        else:
            t_next = 0.5 * (1.0 + math.sqrt(1.0 + 4.0 * t_k * t_k))
            beta = (t_k - 1.0) / t_next
            y_ext = [w_next[j] + beta * (w_next[j] - w[j]) for j in range(d)]

        w = w_next
        t_k = t_next

        if (it + 1) % 25 == 0 or it == max_iter - 1:
            gw = grad(w)
            probe = [w[j] - (inv_step / diag[j]) * gw[j] for j in range(d)]
            p_probe = project_monotone_nonnegative(probe, chains=chains, features=features, metric_weights=diag)
            # KKT residual in normalized coordinate metric: ||D^{1/2}(w - p_probe)||_inf * L_d
            kkt_scaled = max(math.sqrt(diag[j]) * abs(w[j] - p_probe[j]) * L_d for j in range(d))
            y_norm = max(1e-12, math.sqrt(sum(val * val for val in y_vec) / n_f))
            rel_kkt = kkt_scaled / y_norm
            if rel_kkt < 1e-11 and abs(prev_kkt - rel_kkt) < 1e-13:
                break
            prev_kkt = rel_kkt

    gw = grad(w)
    probe = [w[j] - (inv_step / diag[j]) * gw[j] for j in range(d)]
    p_probe = project_monotone_nonnegative(probe, chains=chains, features=features, metric_weights=diag)
    y_norm = max(1e-12, math.sqrt(sum(val * val for val in y_vec) / n_f))
    kkt_residual = max(math.sqrt(diag[j]) * abs(w[j] - p_probe[j]) * L_d for j in range(d)) / y_norm

    # Verify thermodynamic chain monotonicity explicitly.
    w_map = dict(zip(features, w))
    for chain in chains:
        present = [w_map[name] for name in chain if name in w_map]
        for k in range(len(present) - 1):
            if present[k] > present[k + 1] + 1e-12:
                raise RuntimeError(f"thermodynamic chain monotonicity violated: {chain}")

    return {
        "weights": w_map,
        "features": list(features),
        "kkt_residual": kkt_residual,
        "condition_number": evaluate_calibration_condition_number(X_mat),
        "thermodynamic_valid": True,
    }


def _energy_point_estimate(
    weights: dict[str, float],
    features: tuple[str, ...],
    obs: dict[str, float],
    voltage_ratio: float = 1.0,
) -> float:
    v2 = float(voltage_ratio) ** 2
    total = 0.0
    for feat in features:
        val = float(obs[feat])
        if feat == "duration_ns":
            total += weights[feat] * val
        else:
            total += v2 * weights[feat] * val
    return total


def fit_conformal_pace(
    train_rows: Sequence[tuple[dict[str, float], float, float]],
    calib_rows: Sequence[tuple[dict[str, float], float, float]],
    features: tuple[str, ...] = FEATURES,
    chains: tuple[tuple[str, ...], ...] = THERMODYNAMIC_CHAINS,
    alpha: float = 0.05,
    measured_hardware_backing: bool = False,
    l2: float = 1e-10,
) -> dict[str, Any]:
    """Fit thermodynamically constrained NNLS model + V(f)^2 relative split-conformal band.

    Each row is `(observation_dict, measured_energy_pj, voltage_ratio)`.
    """
    if len(train_rows) < 6 or len(calib_rows) < 6:
        raise ValueError("fit_conformal_pace requires >= 6 train and >= 6 calibration rows")
    if not (0.0 < alpha < 1.0):
        raise ValueError("alpha must lie in (0, 1)")

    if measured_hardware_backing is not False:
        raise ValueError("a flag cannot authenticate a measurement, use the trace importer")
    q_idx = conformal_index(len(calib_rows), alpha)
    X_tr: list[list[float]] = []
    y_tr: list[float] = []
    for obs, target, v_ratio in train_rows:
        validate_observation(obs, features)
        if any(type(v) not in (int, float) or not math.isfinite(v) or v <= 0 for v in (target, v_ratio)):
            raise ValueError("invalid training observation target or voltage_ratio")
        v2 = float(v_ratio) ** 2
        row = [
            float(obs[feat]) if feat == "duration_ns" else v2 * float(obs[feat])
            for feat in features
        ]
        X_tr.append(row)
        y_tr.append(float(target))

    fit = fit_thermodynamic_nnls(X_tr, y_tr, features=features, chains=chains, l2=l2)
    weights = fit["weights"]

    rel_residuals: list[float] = []
    for obs, target, v_ratio in calib_rows:
        validate_observation(obs, features)
        if any(type(v) not in (int, float) or not math.isfinite(v) or v <= 0 for v in (target, v_ratio)):
            raise ValueError("invalid calibration observation target or voltage_ratio")
        pred = _energy_point_estimate(weights, features, obs, voltage_ratio=v_ratio)
        if not math.isfinite(pred) or pred <= 0:
            raise ValueError("undefined relative error")
        rel_residuals.append(abs(float(target) - pred) / pred)

    rel_residuals.sort()
    n_cal = len(rel_residuals)
    q_hat = rel_residuals[q_idx]

    return {
        "schema": "shorthand.pace.conformal_model.v1",
        "evidence_class": "E3",
        "physical_energy_measured": False,
        "claim_authorized": False,
        "alpha": alpha,
        "features": list(features),
        "weights": weights,
        "relative_conformal_quantile": q_hat,
        "kkt_residual": fit["kkt_residual"],
        "condition_number": fit["condition_number"],
        "thermodynamic_valid": fit["thermodynamic_valid"],
        "train_count": len(train_rows),
        "calib_count": n_cal,
    }


def predict_conformal_pace(
    model: dict[str, Any],
    obs: dict[str, float],
    voltage_ratio: float = 1.0,
) -> tuple[float, float, float]:
    """Return `(point_estimate_pj, lower_bound_pj, upper_bound_pj)` using V(f)^2 scaling + q_hat."""
    validate_observation(obs, model["features"])
    if type(voltage_ratio) not in (float, int) or not math.isfinite(voltage_ratio) or voltage_ratio <= 0.0:
        raise ValueError("voltage_ratio must be positive")
    features = tuple(model["features"])
    est = _energy_point_estimate(model["weights"], features, obs, voltage_ratio=voltage_ratio)
    q_hat = float(model["relative_conformal_quantile"])
    return est, max(0.0, est * (1.0 - q_hat)), est * (1.0 + q_hat)
