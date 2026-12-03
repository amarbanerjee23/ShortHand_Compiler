# VEDA · Virtual Energy Dominance Analysis

VEDA compares two verified programs under explicit families of additive resource-cost models. The first experiment covers six FP64 implementations of the same Optdigits classifier. The functional unit is a fresh process that reads, classifies and outputs all 1,797 held-out predictions. Startup, parsing, computation and output are included. Changing the functional unit requires a new experiment.

## Results

All six implementations returned the complete oracle output and checksum (1,606 correct classifications of 1,797, 89.37%). The archived native benchmark supplies ten paired timing blocks per comparator at each of two loads. A separate new run supplies **28 verified instrumented launches** at one pass: six implementations plus an identical Shorthand control, twice on each of two virtual cache geometries. Each profile contains 13 user-space events. Native timings and instrumented events have separate provenance.

| Baseline | Break-even average power ratio, 1 pass | Break-even average power ratio, 20 passes | Worst model ratio, 1 pass | Event in worst-case witness | Strict model advantage across both families and geometries |
| --- | ---: | ---: | ---: | --- | --- |
| Python/NumPy | 20.93 | 5.34 | 0.075842 | Last-level data write misses | Yes |
| C11 | 1.11 | 0.97 | 5.6181 | Mispredicted indirect branches | Inconclusive |
| C++17 | 2.82 | 1.42 | 1.00946 | Last-level data write misses | Inconclusive |
| Rust | 0.85 | 0.97 | 3.2980 | Mispredicted indirect branches | Inconclusive |
| Go | 0.79 | 1.19 | 966.28 | Indirect branches | Inconclusive |

The archive supplies exact fractions and attaining weights. The broad cone permits concentrating all cost on a single event. This explains the extreme Go ratio. Such a witness defeats a universal claim about that family and does not estimate the power or energy of a Go process. Python's one-pass lower bound of **92.41%** (rounded down) applies to the declared abstract event costs and error sets. It says nothing quantitative about electricity or steady-state inference. The captures are exploratory; two repetitions provide observed activity ranges with no population coverage guarantee.

### Evidence and claims

| Level | Entry criterion | Scope |
| --- | --- | --- |
| VEDA-1 | Equivalent outputs with trace activity or native timing observations | Counts, timings and conditional break-even thresholds |
| VEDA-2 | Verified optimality witnesses, passing identical-binary control and a strict advantage in every declared cell | Dimensionless minimum saving within these models and observed ranges |
| VEDA-3 | Independently validated discrepancy bounds on compatible architectures, workloads and energy boundaries | Reserved. This implementation emits no VEDA-3 result |

The output always sets physical savings authorization to false and measured joules to null. Missing trace fields, output disagreement, unmatched sample counts, inconsistent geometries or undefined box ratios stop report creation. A failed identical-binary control withholds every VEDA-2 verdict.

### Relationship to the physical Optdigits measurements

Lab job 114147 measured the same classifier at **20 and 500 passes per process** on an Intel Core i5-6500. VEDA's event-cost certificate covers **one pass** under two virtual cache geometries. The lab's pooled wall-energy ranges for Shorthand and NumPy changed order between the two loads. On the identical-Shorthand control, the wall ratio spanned 0.9084–1.1024 at 20 passes and 0.9471–1.0588 at 500 passes. Both exceed the predeclared 0.95–1.05 band. The physical comparison therefore remains unresolved. The one-pass certificate and the native timing break-even ratios retain their original scope. The lab archive supplies no independently validated VEDA error bound.

[Wall measurements, control results and offline replay data](https://github.com/amarbanerjee23/ShortHand_Compiler/blob/5eeea2b720c7076ca9d5536e0cabc856e59a183c/experiments/energy/results/2026-11-30-wall-meter/RESULTS.md)

## What the solver proves

*Break-even.* With average power over the same boundary, energy is average power times duration. For an observed pair the threshold is baseline time divided by candidate time. Across equal-sized sets of verified launches we use the ratio of total times and duration-weighted average power for each arm. Average power strictly below that ratio relative to the baseline implies lower total energy. The report retains the observed range of individual paired thresholds. These ranges describe the recorded session. The 20.93 result uses the unrounded ten-pair data.

*Activity.* Candidate and baseline have identical completed work. For each arm, a coordinate can range between the smallest and largest observed count at its geometry. Their Cartesian product is a conservative outer envelope and can include unobserved combinations. A model assigns both arms the **same** nonnegative incremental costs. Instruction, access, miss and branch features overlap by design: a miss coefficient represents an extra penalty in addition to the access. There is no assertion of independent physical mechanisms.

*Cone.* With zero absolute residual, the ratio is a weighted average of coordinate ratios with weights proportional to baseline activity times event cost. The maximum is the largest eligible coordinate ratio. Baseline-zero/candidate-positive activity can produce an unbounded upper ratio; the report preserves a counterexample and an unbounded direction. A fully zero baseline has no defined ratio. Zero-cost directions with zero total baseline are excluded.

*Box.* For each arm the abstract cost is
`(1 + u) × sum(weight[i] × count[i]) + e`, with independent arm errors
`|u| ≤ relative_error` and `|e| ≤ absolute_error`. Coefficient bounds form a shared box. Absolute error is in abstract cost units per whole workload. At the upper endpoint take candidate-high counts and errors and baseline-low counts and errors. Reverse them at the lower endpoint. The denominator must remain strictly positive and minimum numerator nonnegative. For a proposed ratio r, the sign of each slope aᵢ − r bᵢ determines the endpoint weight that maximizes N − rD. Sorting by aᵢ/bᵢ and checking prefixes covers every possible optimizing threshold in O(n log n). Minimization reverses the order. Nonnegative activity keeps the denominator positive throughout the sweep. The C++ solver uses GMP rationals throughout. An independent Python checker verifies that the witness attains r and that the extremal linear objective is exactly zero. No floating-point tolerance determines a verdict.

*Aggregate.* Take the largest upper bound over the declared families and geometries. A bounded strict advantage requires that this rational value be below one. The bundled unrestricted cone has zero residual. The separate bounded family permits 10% relative error per arm. The configuration file documents hypothetical costs; the 10% allowance has no empirical coverage claim. Missing effects include instruction mix and switching, operating-system work, leakage, DVFS, DRAM energy, concurrency and accelerator activity. The present experiment does not isolate language overhead from inference kernels or transfer conclusions to commercial CPUs. Full microarchitecture simulation and independent residual calibration remain open research steps.

## Reproduction

From the repository root with C++17, GMP development headers and Python 3.10 or later:

~~~sh
c++ -std=c++17 -O2 experiments/energy/veda/solver.cpp -lgmpxx -lgmp -o /tmp/veda-solver
export VEDA_SOLVER=/tmp/veda-solver
python3 -m unittest discover -s experiments/energy/veda -v
python3 experiments/energy/veda/analyze.py --solver "$VEDA_SOLVER" > /tmp/veda.json
cmp /tmp/veda.json experiments/energy/veda/results/certificates.json
~~~

Replay regenerates the model and oracle from the repository dataset, verifies every archived profile and stdout, checks the historical timing manifest, and regenerates the certificate. SHA-256 binds the inputs to the report. It does not establish independent authenticity. The ZIP contains original profiler outputs and process stdout. The archived model features and order are part of the report contract.

For a fresh capture on Linux x86-64, install Cachegrind, a C/C++ compiler and NumPy. Use the capsule tool versions recorded in the manifest for a close comparison. The default runner uses one Python numerical-library thread. A compact and a large cache model use fixed 64-byte lines; their precise sizes and associativities are in collect.py and each raw profile. Both use Cachegrind's branch predictor. These are virtual cache configurations, with no cycle-accurate processor, DRAM or power simulation.

~~~sh
python3 experiments/energy/veda/controls.py
python3 experiments/energy/veda/collect.py /tmp/new-veda-capture
python3 experiments/energy/veda/analyze.py --solver "$VEDA_SOLVER" \
  --capture /tmp/new-veda-capture/capture.json --profiles /tmp/new-veda-capture/profiles.zip
~~~

The static control returned 37 and 4,005 instructions for 8 and 1,000 iterations. Removing 992 iterations removed exactly 992 reads and 992 simulated L1 read misses. Renaming and repeating the same binary preserved every count. GCC's optimized and unoptimized control returned the same exit status with 3 and 5,015 instructions respectively on this run. Independent enumeration tests exercise both ratio extrema on 120 generated boxes, including zero coordinates and fixed weights. Regression tests exercise reversal, precision near one, uncertainty, corrupt inputs and byte-for-byte certificate replay.

[Model declaration](models.json) · [Verified observations](results/capture.json) · [Exact certificates](results/certificates.json) · [Native timing protocol](../NATIVE_INFERENCE_COMPARISON.md) · [Cachegrind event definitions and simulation limitations](https://valgrind.org/docs/manual/cg-manual.html)
