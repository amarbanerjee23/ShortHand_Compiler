# Executed comparison results

**Energy savings: not measured.** This capture records elapsed time and correctness. There is no calibrated whole-host power trace, so joules, energy savings, carbon savings and energy break-even are unavailable. Latency reductions below are not energy reductions.

Capture started: 2026-11-09T18:37:38.009168+00:00. [Workflow and full evidence artifact](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/None).
Tested revision: `2db9d1da7918ed816d499206df71b09d916725f5`. Platform: `Linux-6.12.105+-x86_64-with-glibc2.36`. Available CPU affinity: `[0, 1]`.

## Completion and coverage

| Stage | Status |
| --- | --- |
| source-r10 | PASS |
| source-r100 | PASS |
| runtime-plan | PASS |
| python-runtime | PASS |
| cpp-runtime | PASS |

Rust/Candle and Mojo/MAX were **not executed or implementation-verified**: the repository supplies external runner contracts but no runners. The `torch` profile covers the four implemented source baselines and does not qualify the `full` matrix.

## Source workload: FP64 nearest-centroid classification

UCI Optdigits: 3,823 training rows and 1,797 held-out test rows; train-only centroids, 64 features and 10 classes. Every invocation must match all 1,797 reference predictions and the repetition checksum. Shorthand uses LLVM/Clang 18 `-O2`; C++17 uses `-O3`; both disable fast-math. NumPy/PyTorch use one CPU thread.

Each row has 30 balanced randomized process pairs after two warmups. Timing includes process startup, Python/framework imports, model loading where applicable, input parsing, normalization, repeated classification, output and teardown. Shorthand/C++ embed weights in their binaries; Python loads JSON. TorchInductor reuses its warmed disk cache but **every measured process still performs startup and tracing**. This is not resident PyTorch inference or a pure kernel/language comparison.

| Repetitions | Baseline | Shorthand ms/image | Baseline ms/image | Latency reduction % | Paired 95% interval % | Accuracy % |
| ---: | --- | ---: | ---: | ---: | --- | ---: |
| 10 | numpy | 0.000864 | 0.005786 | 85.07 | [84.95, 85.19] | 89.371 |
| 10 | cpp17-o3 | 0.000861 | 0.000948 | 9.20 | [8.04, 10.40] | 89.371 |
| 10 | pytorch-eager | 0.000873 | 0.066109 | 98.68 | [98.66, 98.69] | 89.371 |
| 10 | pytorch-compile | 0.000876 | 0.405883 | 99.78 | [99.78, 99.79] | 89.371 |
| 100 | numpy | 0.000362 | 0.000711 | 49.09 | [48.85, 49.35] | 89.371 |
| 100 | cpp17-o3 | 0.000362 | 0.000334 | -8.26 | [-9.78, -6.35] | 89.371 |
| 100 | pytorch-eager | 0.000362 | 0.006857 | 94.72 | [94.70, 94.75] | 89.371 |
| 100 | pytorch-compile | 0.000363 | 0.041279 | 99.12 | [99.12, 99.13] | 89.371 |

![Tier 1 source workload latency and paired reduction chart (see adjacent data table)](figures/fig1_source_workload_comparison.svg)

<details>
<summary>View data table: Tier 1 Source Workload Latency & Paired Reduction (Optdigits FP64)</summary>

**Panel A — Mean Process Latency per Image (ms/image, 89.371% Optdigits FP64 accuracy):**

| Runner | R=10 (ms/image) | R=100 (ms/image) |
| --- | ---: | ---: |
| ShortHand (LLVM -O2) | 0.000864 | 0.000362 |
| C++17 (-O3) | 0.000948 | 0.000334 |
| NumPy (FP64) | 0.005786 | 0.000711 |
| PyTorch Eager | 0.066109 | 0.006857 |
| torch.compile | 0.405883 | 0.041279 |

**Panel B — Paired Latency Reduction vs. Baseline (%, 95% Bootstrap CI):**

| Baseline Comparison | R=10 Reduction (%) | R=10 95% CI (%) | R=100 Reduction (%) | R=100 95% CI (%) |
| --- | ---: | --- | ---: | --- |
| vs. NumPy | +85.07% | [84.9, 85.2] | +49.09% | [48.8, 49.4] |
| vs. C++17 (-O3) | +9.20% | [8.0, 10.4] | -8.26% | [-9.8, -6.3] |
| vs. PyTorch Eager | +98.68% | [98.7, 98.7] | +94.72% | [94.7, 94.7] |
| vs. torch.compile | +99.78% | [99.8, 99.8] | +99.12% | [99.1, 99.1] |

</details>

## Runtime workload: FP32 ONNX Runtime 1.30.0 CPU

The same FP32 ONNX model and raw dataset are used by Shorthand AIRuntime, Python/NumPy ONNX Runtime and the independent C++17 ONNX Runtime executable. This measures host integration overhead around the same inference backend, separately from the FP64 source experiment.

Ten balanced process pairs per cell; each process contains three resident-session trials, each classifying 1,797 images 10 times. One process mean is the bootstrap unit, so inner trials are not treated as independent samples. Session preparation, warmup and final serialization are outside the trial window; validation, normalization, inference and top-k processing are inside. Batch size varies at one thread; thread count varies at batch 16.

| Cell (batch / threads) | Baseline | Shorthand ms/image | Baseline ms/image | Latency reduction % | Paired 95% interval % |
| --- | --- | ---: | ---: | ---: | --- |
| ort-b1-t1 | Python / ONNX | 0.002700 | 0.021729 | 87.58 | [87.39, 87.73] |
| ort-b16-t1 | Python / ONNX | 0.000576 | 0.001738 | 66.88 | [66.70, 67.07] |
| ort-b32-t1 | Python / ONNX | 0.000509 | 0.001047 | 51.34 | [50.60, 52.17] |
| ort-b16-t2 | Python / ONNX | 0.000590 | 0.001789 | 67.02 | [65.42, 68.68] |
| ort-b1-t1 | C++ / ONNX | 0.002663 | 0.001647 | -61.66 | [-62.92, -60.41] |
| ort-b16-t1 | C++ / ONNX | 0.000582 | 0.000313 | -86.27 | [-88.53, -84.36] |
| ort-b16-t2 | C++ / ONNX | 0.000593 | 0.000322 | -84.31 | [-89.81, -78.43] |
| ort-b32-t1 | C++ / ONNX | 0.000505 | 0.000271 | -86.22 | [-89.94, -82.65] |

![Tier 2 resident ONNX Runtime latency and reduction chart (see adjacent data table)](figures/fig2_resident_onnx_runtime_comparison.svg)

<details>
<summary>View data table: Tier 2 Resident FP32 ONNX Runtime 1.30.0 Host Comparison</summary>

| Cell | C++ ORT (µs/img) | ShortHand (µs/img) | Python ORT (µs/img) | Reduction vs. Python (%) | Reduction vs. C++ (%) |
| --- | ---: | ---: | ---: | ---: | ---: |
| b1-t1 (live) | 1.647 | 2.700 | 21.729 | +87.6% | -61.7% |
| b16-t1 (live) | 0.313 | 0.576 | 1.738 | +66.9% | -86.3% |
| b16-t2 (live) | 0.322 | 0.590 | 1.789 | +67.0% | -84.3% |
| b32-t1 (live) | 0.271 | 0.509 | 1.047 | +51.3% | -86.2% |
| b16-t4 (4vCPU ref) | 0.449 | 0.809 | 3.184 | +74.6% | -78.9% |

</details>

## Specialized Claim & Memory Comparison Figures

![Tier 3 phase attribution and immutable model envelope chart (see adjacent data table)](figures/fig3_phase_isolation_and_immutable_envelope.svg)

<details>
<summary>View data table: Tier 3 Phase Attribution & Immutable Model Envelope</summary>

**Panel A — Compiled Bridge Warm Call Attribution (`b16-t1`, ns/call):**

| Phase | Mean Exclusive Duration (ns/call) |
| --- | ---: |
| snapshot (file read+SHA) | 16562.0 |
| hardware_probe | 7417.2 |
| ort_run (ONNX kernel+API) | 2758.2 |
| backend_other | 2286.1 |
| runtime_telemetry | 2017.8 |
| oracle (output check) | 1033.3 |
| registration & routing | 442.2 |
| runtime+bridge validation | 582.1 |
| session_prepare (cached!) | 0.0 |

**Panel B — Immutable vs. Mutable Model Envelope (µs/call):**

| Model Size | Immutable (µs/call) | Mutable (µs/call) | Paired Ratio Median |
| ---: | ---: | ---: | ---: |
| 88 B | 10.62 | 30.06 | 0.3553× |
| 65,536 B | 10.44 | 33.04 | 0.3174× |
| 1,048,576 B | 10.71 | 148.83 | 0.0721× |

`strace -f -yy` warm model-I/O verification: Immutable = 0 syscalls (0 opens, 0 reads); Mutable control = 48 syscalls (16 opens, 32 reads).

</details>

![Tiers 4 and 5 static affine AOT and persistent training workers chart (see adjacent data table)](figures/fig4_aot_and_persistent_training.svg)

<details>
<summary>View data table: Tiers 4 & 5 Static Affine AOT & Persistent Training Workers</summary>

**Panel A — Static Affine AOT vs. ONNX Runtime Latency (µs/vector):**

| Batch | AOT (µs/vector) | ORT BASIC (µs/vector) | ORT ALL (µs/vector) | Paired Ratio vs. BASIC |
| ---: | ---: | ---: | ---: | ---: |
| Batch 1 | 0.277 | 1.290 | 1.310 | 0.21× |
| Batch 16 | 0.351 | 0.154 | 0.151 | 2.28× |
| Batch 32 | 0.340 | 0.122 | 0.119 | 2.82× |

**Panel B — Persistent Training Workers: Heap Allocations & Paired Time Ratio:**

| Threads | Cold Base (allocs) | Persistent (allocs) | Allocation Reduction | Paired Time Ratio Median | Time Delta | Ratio Range |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| 1 Thread | 10,729 | 521 | -95.14% | 0.8257× | +17.43% | 0.796–0.874 |
| 2 Threads | 11,241 | 527 | -95.31% | 0.8659× | +13.41% | 0.638–1.048 |

</details>

![Cross-tier peak RSS memory footprint comparison chart (see adjacent data table)](figures/fig5_memory_rss_comparison.svg)

<details>
<summary>View data table: Cross-Language Peak RSS Memory Footprint (MB)</summary>

| Runner / Binary | Peak RSS (MB) | Notes |
| --- | ---: | --- |
| ISO C11 Native Source Binary (GCC -O3) | 2.52 | Static arrays + strtod; zero runtime SDK |
| Optimized Safe Rust Source Binary (rustc -O3) | 2.93 | rustc 1.99.1 #![forbid(unsafe_code)] |
| ISO C11 Native Source Binary (Clang -O3) | 2.99 | Static arrays + restrict pointers |
| ShortHand Static Affine AOT Binary (b16) | 3.35 | Zero ORT dependency; 640 B caller workspace |
| Go 1.27.3 Native Source Binary (go build) | 3.45 | Go runtime + GC heap |
| ShortHand Native Source Binary (LLVM -O2) | 3.64 | Embedded FP64 centroids; zero runtime SDK |
| C++17 Native Source Baseline (Clang++ -O3) | 3.93 | constexpr std::array + iostream |
| ISO C11 Direct OrtApi Resident Runner (b16) | 24.91 | Pure C11 OrtGetApiBase() + pre-bound OrtValue |
| Native Rust OrtApi FFI Resident Runner (b16) | 25.95 | Rust 1.99.1 RAII Drop guard over OrtApi |
| ShortHand Compiled Bridge + Session Cache | 26.25 | short_ai_infer_f32 + OnnxPreparedSession |
| C++17 ONNX Runtime Optdigits Baseline | 26.36 | cpp_onnx_baseline.cpp Ort::Session |
| ShortHand AIRuntime Resident App (b16) | 31.31 | shorthand_ai_qualify application runner |
| Python 3.12 + NumPy 2.3.5 Source Baseline | 40.51 | source_workload.py --baseline numpy |
| Python 3.12 + ONNX Runtime 1.30.0 Baseline | 71.05 | compare_ai_application_baselines.py worker |
| Python 3.12 + PyTorch 2.9.1+cpu Baseline | 226.75 | source_workload.py --baseline torch-eager |

</details>

![Tier 6 systems languages (C11, C++17, Rust, Go) vs. ShortHand comparison chart (see adjacent data table)](figures/fig6_systems_languages_comparison.svg)

<details>
<summary>View data table: Tier 6 Systems Languages (C11, C++17, Rust, Go) vs. ShortHand Comparison</summary>

**Panel A — Track 1: FP64 Classifier Marginal Kernel vs. R=100 Total (ns/image):**

| Runner | Marginal Kernel (ns/img) | R=100 Total (ns/img) |
| --- | ---: | ---: |
| Rust 1.99 SIMD (-O3 v3) | 230 | 241 |
| ISO C11 (Clang -O3) | 241 | 263 |
| Safe Rust 1.99 (-O3) | 272 | 288 |
| ISO C11 (GCC -O3) | 284 | 305 |
| C++17 (Clang++ -O3) | 266 | 328 |
| ShortHand (MLIR -O2) | 312 | 360 |
| C++17 (G++ -O3) | 307 | 367 |
| Go 1.27.3 (go build) | 513 | 529 |

**Panel B — Track 2: Resident FP32 ONNX Runtime 1.30.0 (Mean µs/image):**

| Cell | C11 OrtApi (µs) | Rust OrtApi FFI (µs) | C++17 Ort::Session (µs) | ShortHand AIRuntime (µs) | Python ORT (µs) |
| --- | ---: | ---: | ---: | ---: | ---: |
| b1-t1 | 1.290 | 1.299 | 1.647 | 2.663 | 21.729 |
| b16-t1 | 0.183 | 0.189 | 0.313 | 0.582 | 1.738 |
| b16-t2 | 0.184 | 0.190 | 0.322 | 0.593 | 1.789 |
| b32-t1 | 0.141 | 0.148 | 0.271 | 0.505 | 1.047 |

**Panel C — Track 3: Static Affine AOT Hot-Path Median Latency (ns/vector):**

| Batch (Workspace) | C++17 AVX2 AOT (ns) | C11 AOT (ns) | Rust AOT (ns) | ShortHand AOT (ns) | ORT BASIC (ns) | ORT ALL (ns) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| batch = 1 (40 B) | 122 | 120 | 84 | 277 | 1283 | 1303 |
| batch = 16 (640 B) | 101 | 110 | 117 | 351 | 147 | 149 |
| batch = 32 (1280 B) | 97 | 110 | 119 | 346 | 122 | 124 |

</details>

## What the measurements show

At ten repetitions, source-process latency was 85.07% lower than NumPy and 9.20% lower than C++. At 100 repetitions, these reductions were 49.09% and -8.26%. The smaller advantage with more work per process shows why startup and workload size matter.

**Shorthand AIRuntime was slower than independent C++/ONNX in every cell: 1.62–1.86× the latency.** The Python comparison also changes with batching: read every cell rather than selecting the batch-1 improvement. These results do not support a general runtime-efficiency advantage.

Large fresh-process reductions versus PyTorch include framework startup and tracing. They do not establish an advantage over resident PyTorch inference. Runtime gaps require profiling before their causes can be assigned to validation, memory handling, instrumentation or backend integration.

## Interpretation and evidence

Reduction = `100 × (1 − mean(Shorthand) / mean(baseline))`. Negative values mean Shorthand was slower. All pairs are retained; no outlier filtering or best-run selection is used. Intervals use 10,000 paired-block bootstrap resamples, seed 104. They are exploratory within-session intervals without multiple-comparison correction.

This is one shared hosted-runner session with one small classifier. Startup costs, virtualization, CPU scheduling, batching and implementation choices affect the numbers. The 10/100 repetition comparison changes startup amortization; it does not isolate it. These results cannot establish a universal language, framework or energy ranking.

- [summary.json](summary.json): exact numbers and all per-pair values used by the bootstrap.
- [observations.json](observations.json): ordered pairs, raw durations, completed work and inner trial windows.
- [systems-languages/report.json](systems-languages/report.json) & [systems-languages/SYSTEMS_LANGUAGES.md](systems-languages/SYSTEMS_LANGUAGES.md): multi-tier C11, C++17, Rust 1.99.1, and Go 1.27.3 SOTA comparison across Source FP64, Resident ONNX Runtime, and Static Affine AOT.
- [metadata/](metadata/): frozen plans, source captures, build timings, environment, energy availability and original bundle digests.
- [SOTA_VALIDATION_REPORT.md](SOTA_VALIDATION_REPORT.md): complete 6-tier SOTA comparison ledger and claim-by-claim validation report.
- Full artifact: raw stdout/stderr, predictions/scores, binaries, LLVM IR and replay manifests.

Reproduce with the `experiment-results` workflow, or follow [the experiment instructions](../../README.md). Use `run_verified.py` with the same pinned dependencies and built compiler. Real energy work requires the calibrated-energy protocol, an independently logging whole-host meter, and repeated dedicated-machine sessions.
