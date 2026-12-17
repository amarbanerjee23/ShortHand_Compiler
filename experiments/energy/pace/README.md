# PACE: Physics-Constrained Attribution & Conformal Energy

PACE implements the four-stage scientific measurement framework:

1. **Orthogonal Micro-Kernel Basis (`microkernels.c`):** Seven portable C11 kernels (`idle`, `alu_reg`, `l1_hit`, `l2_hit`, `llc_hit`, `dram_stream`, `branch_miss`) designed to isolate distinct microarchitectural hardware events cleanly.
2. **Thermodynamically Constrained NNLS & Conformal $V(f)^2$ Bounds (`calibrate.py`):** Preconditioned FISTA with exact $O(L)$ Weighted Pool-Adjacent-Violators Algorithm (PAVA) projection enforcing $0 \le e_{\text{hit}} \le e_{\text{L1-miss}} \le e_{\text{LLC/DRAM-miss}}$, `V(f)^2` frequency scaling, spectral condition-number diagnostics, and finite-sample distribution-free split-conformal intervals.
3. **Certified Rational Polytope Dominance (`polytope.py` + `veda/solver.cpp`):** Exact GMP `mpq_class` Charnes–Cooper Simplex with Bland's rule over single-SKU thermodynamic polytopes and multi-SKU convex hulls, returning Python-verified `Fraction` primal and dual certificates (`primal_ratio == dual_mu`).
4. **Thermal-Drift-Canceling `ABBA` Protocol (`abba.py`):** Paired `ABBA`/`BAAB` block averaging with linear drift cancellation, thermal stabilization check, mandatory $\pm 2\%$ `AA` null-control gate, and paired bootstrap confidence intervals.

All PACE outputs keep `claim_authorized: false`; physical authorization remains governed by bare-metal `E0`/`E1` campaigns and `scripts/release_closeout.py`.
