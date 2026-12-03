# Whole-machine joules per verified inference

This experiment asks how much electricity one specified computer draws at its AC inlet to return one Optdigits prediction matching the reference implementation, including process startup, input parsing, inference, output and verification. A public measurement lab supplies the instrument. The software associates the lab's readings with the work the programs actually complete. A host that exposes only execution time can run the correctness experiment and produces no energy figure.

Pure software on an unmetered host cannot uniquely recover absolute wall energy. For example, two executions can have the same instruction counts, predictions and runtime while a background component on one machine draws an extra 10 W. Over a 2-second run their wall energies differ by 20 J. An observable energy channel or a validated calibration is the additional evidence that breaks this ambiguity. This protocol obtains it through a software request to a public instrumented host.

## Measurement and proof

Let the frozen FP64 model classify the same 1,797 held-out images over $p$ passes per process and $k$ successful process launches. The denominator is $N=1797pk$. Each process rotates input order on each pass, returns the last pass's entire ordered prediction vector and a checksum across all passes. The harness compares every launch byte-for-byte with the independent oracle and aborts the block on any failure. Repeated evaluations of these 1,797 images measure throughput on this workload. The classifier agrees with the ground-truth digit for 1,606 of the 1,797 images (89.37%). A verified inference means the implementation returned the reference prediction. The denominator includes all evaluated images.

The Green Metrics Tool names the wall sensor `psu_energy_ac_mcp_machine`. Its MCP39F511N board samples active AC power. The provider converts each sample to integer microjoules using the preceding sampling interval. The first row has an estimated duration and is discarded. The secondary channel is `cpu_energy_rapl_msr_component`, CPU package 0. Its scope omits other power drawn at the inlet. Each channel has its own result.

For the verified launch window from $s$ to $f$, let $e_i$ be the recorded energy of meter bin $I_i=(t_{i-1},t_i]$. Sum complete bins for the lower bound and every intersecting bin for the upper bound. Convert microjoules to joules and divide each sum by $N$. For the lower bound the implementation contracts the window by 2 milliseconds at both ends. For the upper bound it expands it by the same amount.

**Proof.** Each recorded bin energy is nonnegative. A complete bin contributes all its energy. A disjoint bin contributes zero. Each partial bin contributes between zero and its full energy. Addition gives the two bounds, and division by the same positive verified count preserves their order. Duplicate timestamps, missing edge coverage, a sample gap over 250 ms, fewer than ten complete samples in a workload window, wrong units and inconsistent clocks invalidate the calculation.

The proof applies to allocation of the recorded energy. The wall provider estimates the integral between power samples. It cannot recover a transient the sensor missed. The 2 ms allowance is a protocol choice for timestamp placement, not a calibration certificate. Sensor calibration, sampling aliasing, background services, thermal variation and between-machine differences remain separate sources of uncertainty. The named flow timestamps come from the host. The benchmark records Unix and monotonic time inside a container sharing the host clock and verifies each window falls inside its host flow.

[Wall sensor implementation](https://github.com/green-coding-solutions/green-metrics-tool/blob/067bd5005b368ecc20de6815488de71b70aeb9e6/metric_providers/psu/energy/ac/mcp/machine/provider.py) · [Meter documentation](https://docs.green-coding.io/docs/measuring/metric-providers/psu-energy-ac-mcp-machine/) · [MLPerf power measurement precedent](https://docs.mlcommons.org/inference/power/)

## Study design

| Property | Frozen choice |
| --- | --- |
| Workload | UCI Optdigits. Same split, FP64 weights, inputs and predictions for all six implementations |
| Arms | Compiled Shorthand, C11, C++17, Rust, Go, CPython 3.12 with NumPy 2.3.5, plus a repeat using the identical Shorthand executable |
| 20-pass cell | 96 launches, 3,450,240 predictions per arm per block |
| 500-pass cell | 8 launches, 7,188,000 predictions per arm per block |
| Schedule | Six blocks per cell. Seeded orders with adjacent reversed pairs. Small/large cell order also alternates |
| Machine | Green Coding Solutions public machine 7, Linux x86-64. One allowed logical CPU and single-threaded numerical libraries |
| Gross-energy boundary | Includes subprocess launch, reading a warm file, full inference, output transfer and verification. Excludes data preparation, environment setup, training, compilation and a symmetric warm-up immediately before each arm |
| Primary comparison | Wall energy per verified prediction and the paired Shorthand/comparator ratio |
| Quality checks | Input/output hashes, fixed work count, CPU affinity, monotonic/Unix clock duration, complete arm order, pinned run metadata, raw trace coverage, named-phase totals and Shorthand self-comparison |

For positive bounds the paired ratio lies in $[L_S/U_B,U_S/L_B]$. The point of reporting the interval is that a ranking can disappear when a boundary sample changes sides. The summary also reports the pooled ratio of recorded energy and the minimum and maximum paired bounds. A direction is reported only when each of the six block intervals is on the same side of one and the pooled identical-binary control interval fits inside 0.95–1.05. The 5% budget is an experimental repeatability criterion. These are descriptive results for one session. The bounds are not statistical confidence intervals. An unresolved cell can still have publishable raw measurements.

## Independent validation

The archived independent control is Green Coding Solutions' sysbench job `206a8d86-5afe-4f02-af07-a4f0e91c257d`. The raw extractor reproduced brackets containing all nine public named-phase totals for each channel. For its one-thread phase, wall energy was bracketed by 455.860703 and 459.701310 J. The provider reported 459.701310 J and sysbench reported 5,000 events. This checks units, direction of integration and trace parsing against another implementation on real data. Both calculations use the same sensor. Laboratory calibration accuracy needs separate evidence.

[Control run](https://metrics.green-coding.io/stats.html?id=206a8d86-5afe-4f02-af07-a4f0e91c257d) · [18 reference checks and input hashes](reference-check.json)

## Reproduce

Run from the repository root. The tests and both control replays require only Python's standard library. The plain control replay works offline from the retained energy samples.

```sh
python3 -m unittest discover -s experiments/energy/wall_meter -p test_wall_meter.py -v
python3 experiments/energy/wall_meter/reference.py
python3 experiments/energy/wall_meter/reference.py /tmp/gmt-control --fetch
python3.12 experiments/energy/wall_meter/workload.py all --workdir /tmp/new-opt-work
```

The local workload command also requires Linux x86-64, glibc and the pinned NumPy wheel. The scenario installs the hash-locked wheel during setup. The five checked-in compressed executables originate from the same native comparison on compiler revision `e55ad89f9f5d27002e3472060bfd697714a1b4b1`. The capsule fixes the instructions across hosts. It is a research fixture. The manifest identifies the original and stripped ELF digests, source digests, tool versions, lowering and model. To regenerate, run the [native comparison](../NATIVE_INFERENCE_COMPARISON.md) with the published toolchain and 20 passes, then run `python3 experiments/energy/wall_meter/freeze.py CAPTURE NEW_CAPSULE`. Compare the manifest and executables. Paths and native toolchain build IDs can affect byte reproducibility.

Submit the public repository, branch, full commit SHA and `experiments/energy/wall_meter/usage_scenario.yml` to public machine 7 in one-off mode. The raw data and named phases must belong to the same successful run. Keep the measurement commit even if the pull request later gains a report commit. An independent reviewer can acquire the four provider responses and produce both the full JSON and a row per window using the command below. The analyzer verifies the SHA-256 hashes of the downloaded responses, then saves the two complete energy time series, workload logs, phase totals and selected host metadata as `evidence.json.xz`. That archive can be replayed offline after the public data expire.

```sh
python3 experiments/energy/wall_meter/analyze.py --fetch RUN_UUID --revision FULL_MEASURED_SHA --raw /tmp/new-gmt-raw --output /tmp/new-gmt-report
python3 experiments/energy/wall_meter/analyze.py --archive /tmp/new-gmt-report/evidence.json.xz --revision FULL_MEASURED_SHA --output /tmp/new-replay
```

[Submit a one-off measurement](https://metrics.green-coding.io/request.html) · [Dataset attribution and license](../../../tests/ai_application/data/README.md) · [Actual native build recipe](../native_inference_comparison.py)
