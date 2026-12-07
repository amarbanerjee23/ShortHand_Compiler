# Physics-Grounded Meter-Free Energy & Matched C/C++ Benchmarking (`physics_bench`)

`physics_bench` implements meter-free, `E3`-class energy modeling and fair C/C++ benchmarking without inventing physical Joules:

1. **Physically Bounded `E3` Dominance ([models.py](models.py)):**
   - Adds `duration_ns` (static leakage power in `pJ/ns`, where `1 W = 1000 pJ/ns`) alongside the 13 microarchitectural event coordinates in picojoules per event (scaled Horowitz/Molka bounds for `desktop-7nm-e3` and `server-22nm-e3` with $\pm 5\%$ discrepancy allowance).
   - Computes exact rational `[min_ratio, max_ratio]` bounds via the GMP solver (`experiments/energy/veda/solver.cpp`), and provides nonnegative ridge regression with **split-conformal prediction intervals** (`fit_conformal_e3`).
   - Always emits `evidence_class: "E3"`, `physical_energy_measured: false`, `claim_authorized: false`.
2. **Static Microarchitectural Kernel Analysis ([mca.py](mca.py)):**
   - Analyzes hot functions with `llvm-mca` (`Cycles`, `Total uOps`, `IPC`, `Block RThroughput`) to compare ShortHand vs. Clang/GCC C11 and C++17 instruction scheduling.
3. **Matched C11 & C++17 (`std::from_chars`) Baselines + Marginal Slope ([study.py](study.py)):**
   - Compares ShortHand against **C11 (`fread + strtod`)** and **idiomatic C++17 (`fread + std::from_chars`, not `iostream`)** compiled with both **Clang `-O3`** and **GCC `-O3`**, verifying byte-for-byte Optdigits oracle parity and fitting $y(p) = y_{\text{startup+IO}} + p \cdot y_{\text{pass}}$.

## Reproduce

```sh
c++ -std=c++17 -O2 experiments/energy/veda/solver.cpp -lgmpxx -lgmp -o /tmp/veda-solver
VEDA_SOLVER=/tmp/veda-solver SHORTHAND_COMPILER="$PWD/build/short_hand" \
  python3 -m unittest discover -s experiments/energy/physics_bench -p "test_*.py" -v
python3 experiments/energy/physics_bench/study.py /tmp/physics-sweep \
  --compiler "$PWD/build/short_hand" --solver /tmp/veda-solver \
  --passes 1 5 20 50 --repeats 3 --sweep
```
