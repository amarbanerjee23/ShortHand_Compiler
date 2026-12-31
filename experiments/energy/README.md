# Shorthand energy experiments after PR103

[Native validation against optimized C++](NATIVE_VALIDATION.md) describes the frozen software matrix, external meter workflow, held-out model checks and replay commands.

Question: **How much operational energy, if any, does Shorthand save for an
equivalent completed AI task on the same machine?** Zero savings and regressions
are valid results. This suite implements a bounded starting experiment for the
E2/E3 evidence milestones; those milestones remain open until real observations
and broader application coverage exist.

No measurements or savings percentages are committed here. Python is used to
orchestrate experiments and provide baselines. The compiled `.short` application
executes without Python.

## Experiments and hypotheses

All experiments use the already pinned UCI Optdigits data: 3,823 training images,
1,797 held-out test images, train-only nearest-centroid weights, fixed pixel/16
normalization, ten classes, deterministic lowest-index tie breaking and a
predeclared minimum 85% accuracy. Never tune on the held-out labels.

| ID | Comparison / intervention | Controlled quantities | Measurement boundary / purpose |
| --- | --- | --- | --- |
| L1 | Actual `.short` → MLIR/LLVM → native executable versus optimized NumPy | Same FP64 weights, inputs, repetitions, full predictions, one BLAS thread | Fresh process with warm OS caches: startup, data reading, normalization, classification, argmax, output and teardown; tests a compiled application approach |
| L1-scalar | Separate L1 campaign using ordinary Python loops | Same L1 task and FP64 arithmetic | Diagnostic interpreter-overhead baseline; report alongside NumPy, never replace the optimized baseline with this easier comparison |
| R1 | Native AIRuntime versus Python NumPy + ONNX Runtime at batch 1, 16, 32 | Same FP32 model/data; ORT 1.30.0, CPU provider, one thread, session options, quality, tail policy | Resident-data application execution; tests batching effects and runtime integration |
| R2 | R1 at batch 16 with 1, 2, 4 intra-op threads | All R1 settings except declared thread count | Tests CPU parallelism; do not equate more threads or less runtime with less energy |
| R3 | Native AIRuntime versus standalone C++17 + ONNX Runtime over the same five R1/R2 cells | Same FP32 model/data, ORT CPU provider/session controls, batch, threads, repetitions, trials and predictions | Independent compiled-runtime control; determines whether an observed gain is Python/framework overhead or survives against direct C++ ORT |
| C1 | Repeated `.short` code generation and `clang++ -O2 -fno-fast-math` linking | Same source, compiler, flags, machine | Complete application builds; compute how many L1 executions would repay compilation energy |

L1 compares complete implementation approaches. NumPy calls optimized native
kernels; ordinary Python is not inherently an energy-intensive AI backend.
FP64 L1 and FP32 R1/R2/R3 are **separate results**. R1/R2/R3 measure the native host
AIRuntime, not a `.short` compiled program. No result is averaged across these
boundaries. Each L1 repetition rotates the input order by one image, making
runtime indexing depend on the repetition. NumPy uses contiguous views rather
than copying the whole input. Every repetition contributes to an observable
checksum; every run must reproduce all 1,797 final ordered predictions. These
controls resist dead-work elimination and simple loop-invariant reuse.

## Fixed experimental protocol

1. Use a dedicated Linux x64 AC-powered host with at least four available CPU
   threads and release builds. Record CPU model, RAM, OS/kernel, compiler/LLVM,
   NumPy/BLAS and ORT builds, CPU affinity, governor/turbo setting, power cap,
   cooling/temperature conditions and background services. Keep them unchanged.
   The bundle records platform, CPU details, affinity, executable hashes and
   compiler version; retain the remaining host observations with the instrument
   validation reference. Do not run sanitizers, other jobs or downloads during
   physical measurements. Use the same allocator/environment for repeats.
2. Use an independently operated calibrated **whole-host AC meter**, synchronized
   to the runner's Unix clock. Capture `unix_time_s,power_w` at least every 0.1 s,
   including samples before and after every window. Keep the logger running and
   flushing through the last trial. Record its ID, calibration certificate/date,
   validation reference, uncertainty and isolation description. Existing native
   integration is reused; there is no Python power estimator or idle subtraction.
   RAPL measures CPU packages and cannot substitute for this AC boundary.
3. First run an explicitly `execution_only` pilot. Choose repetition counts
   large enough that the **fastest** measured trial and each compilation block
   exceed one second with at least eleven original samples. Prefer >=10 seconds
   when practical; meet the existing maximum-gap/uncertainty policy. Compile
   blocks contain a fixed number of complete builds so short compilations can
   be measured; divide block joules by completed builds. Pilot defaults are not
   guaranteed to satisfy a physical meter. Adjust counts using a new pilot,
   then freeze the final plan before collecting confirmatory data.
4. L1 uses 30 paired blocks by default, equal AB/BA orders shuffled with seed
   104, two full warmup runs per implementation and three compilation blocks.
   Both implementations complete identical image counts. R1/R2 reuse the
   existing ten balanced process-pairs, three inner trials and two warmups per
   runner. Runtime cell order is deterministically shuffled. No selective
   retries, dropping outliers, early stopping or choosing a favorable baseline.
5. Repeat the **same frozen plan in at least three separate sessions**, after
   the same idle/thermal preparation; retain every session independently. For a
   portability statement, repeat on a second declared CPU model. The tool runs
   one session at a time and does not certify independence. Investigate unstable
   runs by retaining the failed run and starting a newly declared session.
6. Keep plan/manifest digests outside editable bundles. Failures retain raw
   artifacts and `failure.json`; they do not produce a successful measurement
   bundle. Missing meters, short/sparse windows, clock jumps, changed artifacts,
   omitted cells and quality mismatches fail. Synthetic unit-test meter traces
   are never physical evidence.

## Build and reproduce

Use CPython 3.12/Linux x64, LLVM/MLIR 18, the repository's real ONNX SDK and its
hash-locked Python baseline. From the repository root (install the prerequisites
listed in the root README and `libmlir-18-dev mlir-18-tools llvm-18-tools` first):

```sh
python3.12 -m venv /tmp/shorthand-energy-venv
/tmp/shorthand-energy-venv/bin/python -m pip install --only-binary=:all: --require-hashes \
  -r tests/ai_application/requirements-ai-baseline-linux-x64-py312.txt
bash scripts/install_ci_onnxruntime_cpu.sh /tmp/shorthand-energy-ort
cmake -S . -B build-energy -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_CONFIG=/usr/bin/llvm-config-18 -DMLIR_DIR=/usr/lib/llvm-18/lib/cmake/mlir \
  -DSHORTHAND_BUILD_MLIR=ON -DSHORTHAND_MLIR_TESTING=OFF -DSHORTHAND_BUILD_TESTING=OFF \
  -DSHORTHAND_ENABLE_ONNXRUNTIME=ON -DSHORTHAND_STRICT_OPTIONAL_BACKENDS=ON \
  -DONNXRUNTIME_ROOT=/tmp/shorthand-energy-ort
cmake --build build-energy --parallel 2 --target short_hand shorthand_ai_qualify

/tmp/shorthand-energy-venv/bin/python experiments/energy/campaign.py prepare \
  --mode execution_only --source-pairs 4 --runtime-pairs 4 \
  --source-repetitions 2 --runtime-repetitions 1 --compile-repetitions 1 \
  --output /tmp/shorthand-energy-pilot-plan
```

The preparation command prints a plan digest. Run with that exact value:

```sh
/tmp/shorthand-energy-venv/bin/python experiments/energy/campaign.py run \
  --plan /tmp/shorthand-energy-pilot-plan/plan.json --plan-sha256 PRINTED_PLAN_SHA256 \
  --compiler "$PWD/build-energy/short_hand" --clang /usr/bin/clang++-18 \
  --tool "$PWD/build-energy/shorthand_ai_qualify" --output /tmp/shorthand-energy-pilot-run
```

For a physical session, supply a real `instrument.json` using the existing
[instrument contract](../../docs/ai_cpu_energy_qualification.md#real-measurements):
`id`, `calibration_id`, `calibration_date` (ISO date), `validation_ref`,
`uncertainty_percent`, `boundary: "whole_host_ac"`, and `isolation`. Do not use
example or fabricated calibration values. After the pilot, freeze a new plan:

```sh
/tmp/shorthand-energy-venv/bin/python experiments/energy/campaign.py prepare \
  --mode calibrated_energy --instrument /evidence/instrument.json \
  --meter-csv /evidence/live-meter.csv --source-repetitions 1000 \
  --runtime-repetitions 18 --compile-repetitions 10 \
  --output /evidence/declared-plan
```

The source repetition value is an **illustrative starting value**, not validated
for your host/meter. The runtime value is capped at 18 by the batch-1 application
report budget. If any runtime trial is shorter than the meter policy's minimum
window, this plan cannot qualify energy evidence on that host. A separately
reviewed longer-window capture design is required; do not relax the runtime
budget or measurement policy to obtain a passing result. Use the run command with this plan, its externally retained
digest and a fresh output directory for each session. The frozen plan and its
generated configuration paths must remain accessible during capture. There are
no downloads during the experiment. The same native meter tool replays a saved
bundle without the original model/data paths:

```sh
/tmp/shorthand-energy-venv/bin/python experiments/energy/campaign.py analyze \
  --bundle /evidence/session-1 --manifest-sha256 PRINTED_MANIFEST_SHA256 \
  --tool "$PWD/build-energy/shorthand_ai_qualify"
```

Use `prepare --source-baseline scalar` in a separate predeclared plan for the
diagnostic scalar comparison. Keep the NumPy campaign as the primary result.
The existing physical trace limit is 32 MiB; plan recording duration/sampling
accordingly. No missing rows are discarded to fit that limit.

## Outputs and interpretation

`summary.md` provides one row per experiment/cell. `summary.json` retains raw
paired values, mean J/image (or explicitly ms/image in execution-only mode),
signed reduction, paired bootstrap intervals, instrument-expanded ranges and
compilation amortization. Individual reports preserve startup, warmup and every
native trial. The manifest binds source, model, data/configuration digests,
executable identities, build outputs, predictions, errors and meter snapshots.

For each cell:

`energy reduction (%) = 100 × (1 − mean(Shorthand J/image) / mean(Python J/image))`

Zero is no observed saving; a negative number is greater Shorthand consumption.
The 10,000-resample percentile bootstrap resamples **paired process blocks**,
not the correlated inner ORT trials as independent observations. Its 95%
interval describes within-session sampling variation. A separate conservative
range expands the ratio endpoints by `(1+u)/(1-u)` and its reciprocal for
instrument relative uncertainty `u`. This is not an independent calibration
certificate, a correction for thermal drift, or simultaneous coverage across
all cells. Report all sessions/cells and their uncertainty; do not select only
the largest observed reduction.

`break-even runs = ceil(mean(application compilation J) / (Python J/run − Shorthand J/run))`

This is a point estimate for L1 and is null when execution savings are zero or
negative. Also report images to break even. Compiler/toolchain construction,
package installation, model fitting, network, hardware manufacture and disposal
are outside the boundary. Warm OS caches are not a cold machine boot. Source
startup and resident ORT timing are distinct metrics; trial-average timing is
not request tail latency. Energy is not carbon: any CO2e statement needs the
existing lifecycle/accounting evidence and a sourced electricity factor.

## Tests and remaining scope

```sh
/tmp/shorthand-energy-venv/bin/python experiments/energy/test_experiments.py \
  --compiler "$PWD/build-energy/short_hand" --clang /usr/bin/clang++-18 \
  --tool "$PWD/build-energy/shorthand_ai_qualify"
```

The existing mandatory unsanitized MLIR CI lane runs the complete execution-only
campaign, all five runtime cells, native meter unit tests and tamper rejection.
Hosted CI verifies mechanics, not physical energy savings. Existing sanitizer,
zero-skip, ONNX, stable-context and production-evidence gates remain intact.

This initial suite establishes a repeatable small-classification experiment.
Detection, retrieval, training, LLMs, GPU execution and enterprise-scale claims
need real task datasets, equal-quality optimized baselines and separate
predeclared experiments; the current tiny tensor fixtures cannot establish
those claims. E2/E3 and public comparative/certification claims remain open.

References: [existing comparison protocol](../../docs/ai_comparison_measurement.md),
[dataset attribution](../../tests/ai_application/data/README.md),
[Linux powercap boundaries](https://docs.kernel.org/power/powercap/powercap.html),
[ORT threading/session controls](https://onnxruntime.ai/docs/performance/tune-performance/threading.html).

## Independent C++ / ONNX Runtime control

The primary runtime campaign already compares native AIRuntime with optimized
Python + ONNX Runtime. That comparison is necessary but not sufficient for a
compiled-language energy claim because Python dispatches the expensive tensor
work into native ORT kernels. `runtime_state_of_practice.py` therefore reuses the
same frozen `campaign.py prepare` plan and adds a standalone C++17 control that:

- compiles only `experiments/energy/cpp_onnx_baseline.cpp` against the verified
  ONNX Runtime SDK;
- does **not** link or call any Shorthand runtime implementation;
- uses the same ORT CPU provider, sequential execution, basic graph
  optimization, no-spinning settings, batch size and intra-op thread count;
- requires exact FP32 prediction parity and the same >=85% held-out quality;
- uses balanced process-pair ordering, but measures matched **resident-session
  inner inference trial windows** on both sides so asymmetric process startup or
  report serialization cannot bias the comparison;
- repeats raw-pixel normalization inside every measured inference pass on the
  C++ side, matching the native/Python preprocessing boundary;
- pins and verifies ONNX Runtime 1.30.0 and retains hashes for the C++ source,
  experiment harness, compiler, ShortHand runtime tool and ORT shared library;
- uses the same whole-host physical-meter protocol, with negative or zero
  Shorthand savings retained as valid results;
- reports every one of the five batch/thread cells separately and never averages
  the FP32 runtime control with the FP64 source-language matrix.

After preparing the ordinary campaign plan, run the C++ control with:

```sh
python experiments/energy/runtime_state_of_practice.py run \
  --plan /evidence/declared-plan/plan.json --plan-sha256 PRINTED_PLAN_SHA256 \
  --clang /usr/bin/clang++-18 --tool "$PWD/build-energy/shorthand_ai_qualify" \
  --onnxruntime-root /tmp/shorthand-energy-ort \
  --output /evidence/cpp-onnx-session-1
```

Replay uses the retained manifest without rerunning either implementation:

```sh
python experiments/energy/runtime_state_of_practice.py analyze \
  --bundle /evidence/cpp-onnx-session-1 \
  --manifest-sha256 PRINTED_MANIFEST_SHA256 \
  --tool "$PWD/build-energy/shorthand_ai_qualify"
```

The retained bundle contains the exact experiment implementation used for the
capture and replays every native/C++ trial window against the immutable physical
meter trace. The C++ compilation itself, session construction, warmups and final
report/output serialization are outside the compared steady-state trial window
on both sides; they remain observable as separate process artifacts rather than
being mixed into inference energy.

This control is mandatory evidence before attributing a runtime energy advantage
to Shorthand rather than merely to elimination of Python-side orchestration.

## State-of-practice benchmark matrix

The publication/certification experiment must not stop at Shorthand versus a
single Python implementation. `state_of_practice.py` adds a separate Track A
that holds the FP64 Optdigits model, inputs, repetitions, predictions, checksum,
hardware and measurement boundary constant while comparing Shorthand against:

| Baseline | Role |
| --- | --- |
| NumPy 2.3.5 / CPython 3.12 | optimized Python/native-kernel baseline |
| C++17 `-O3 -fno-fast-math` | independent optimized compiled control with the same weights embedded at build time |
| PyTorch eager FP64 | mainstream framework baseline |
| `torch.compile` FP64 | compiled PyTorch baseline |
| Rust/Candle | modern compiled AI-stack baseline |
| Mojo/MAX | modern compiled AI-stack baseline |

The existing R1/R2 FP32 ONNX experiments plus the independent C++/ONNX control
remain Track B and are reported separately. Track A and Track B use different
precision/model boundaries and must never be averaged into one number.

Three profiles are available. `core` contains NumPy and optimized C++17 and is
also the CI smoke profile. `torch` adds PyTorch eager and `torch.compile` without
requiring unavailable external runners. `full` requires all six baselines and
fails closed if any declaration is missing. The CI `run_verified.py` campaign
uses the `torch` profile at both 10 and 100 repetitions so the implemented
baseline matrix is rectangular. External Rust/Candle and Mojo/MAX
runners must support `--version`; its output must exactly match the frozen
version declaration. Runner SHA-256 values are checked before and after capture.
`full_matrix_qualified=true` only means the complete declared matrix ran. It
does not authorize an energy, carbon, certification or "lowest carbon" claim.

For the exact exhaustive CI matrix, timing boundaries, retained artifacts and
the physical-energy qualification boundary, see
[`EXHAUSTIVE_BENCHMARK.md`](EXHAUSTIVE_BENCHMARK.md).

Rust/Candle and Mojo/MAX are supplied as prebuilt benchmark runners so the
physical experiment does not download dependencies during measurement. Each
runner must accept `--model MODEL.json`, consume the canonical workload on
stdin, and emit the 1,797 final predictions followed by the repetition checksum.
The frozen plan binds the runner binary by SHA-256 and records its framework or
toolchain version. The PyTorch environment is likewise version-captured.

For `torch.compile`, two predeclared warmup processes populate a dedicated
TorchInductor disk cache. Every measured trial starts a fresh Python process;
imports, graph tracing and cache loading remain inside the timing boundary.
This measures warm-cache process execution, not resident steady-state PyTorch
inference. Dynamic shapes handle the changing segment lengths from cyclic input
rotation without exhausting the static-shape recompilation limit.

The C++ source control normalizes each row once, matching the Shorthand workload,
and disables iostream synchronization. Both source controls use embedded weights.
The process timer uses a blocking child wait with a separate timeout watchdog,
avoiding the sleep polling of POSIX `wait(timeout=...)` for short processes.

```sh
python experiments/energy/state_of_practice.py prepare \
  --mode execution_only --profile core --repetitions 1 --pairs 4 \
  --output /tmp/shorthand-sota-plan
python experiments/energy/state_of_practice.py run \
  --plan /tmp/shorthand-sota-plan/plan.json --plan-sha256 PRINTED_PLAN_SHA256 \
  --compiler "$PWD/build-energy/short_hand" --clang /usr/bin/clang++-18 \
  --tool "$PWD/build-energy/shorthand_ai_qualify" --output /tmp/shorthand-sota-run
```

A physical full-matrix plan additionally supplies `--profile full`, at least 30
pairs, the calibrated instrument and live meter CSV, a pinned PyTorch Python,
plus prebuilt `--rust-command`/`--rust-version` and
`--mojo-command`/`--mojo-version`. Repetition counts are chosen from the pilot
and frozen before confirmatory collection.

The state-of-practice runner writes `sota-summary.json` and `sota-summary.md`.
Every row reports Shorthand versus one named baseline using the same paired
bootstrap and physical-meter uncertainty treatment as the original campaign.
Negative reduction means Shorthand consumed more than that baseline. All rows
and all independently operated sessions must be reported; selecting only a
favorable baseline is invalid.

The mandatory unsanitized MLIR test path now exercises the `core` matrix,
including the independent optimized C++17 source control, and compiles/runs the
standalone C++/ONNX FP32 control against the native AIRuntime prediction oracle. PyTorch/Rust/Mojo remain
full physical-campaign prerequisites rather than network-installed CI
dependencies.

## Execute and retain a verified comparison run

The `experiment-results` GitHub Actions workflow builds the real LLVM 18 compiler
and ONNX Runtime 1.30.0 host, installs the existing hash-locked NumPy/ORT baseline,
and pins CPU PyTorch to 2.9.1. Its pip install report records wheel digests and
resolved dependencies; the frozen source plan records the installed PyTorch identity.
This workflow is an execution-only experiment, not an energy-measurement job.

After building those dependencies, the same capture can be run directly:

```sh
build-energy/venv/bin/python experiments/energy/run_verified.py \
  --output experiment-output \
  --compiler "$PWD/build-energy/short_hand" \
  --clang /usr/bin/clang++-18 \
  --tool "$PWD/build-energy/shorthand_ai_qualify" \
  --onnxruntime-root "$PWD/build-energy/onnxruntime-1.30.0"
python3 experiments/energy/report_results.py \
  --input experiment-output --output experiment-report
```

The fixed design uses 30 paired source processes per baseline at 10 repetitions,
a second NumPy/C++ source session at 100 repetitions, and ten paired processes per
FP32 runtime cell with three inner trials of 10 repetitions. Failed stages are
retained; the driver continues other declared stages without filtering observations.
`experiment-report/RESULTS.md`, `summary.json`, `observations.json` and `metadata/`
are the compact repository results. The workflow artifact retains the complete
capture, including outputs, predictions, scores, builds and replay manifests.

Method references: [PyTorch dynamic shapes and recompilation](https://docs.pytorch.org/docs/stable/generated/torch.compile.html),
[Python POSIX timeout waiting](https://docs.python.org/3.12/library/subprocess.html#subprocess.Popen.wait).

[Comparison verification and limitations](VERIFICATION.md) documents the audited
approaches, corrections, timing boundaries and unimplemented external runners.

The fixed five-cell runtime plan is limited to 18 repetitions by AIRuntime's
100,000-batch report bound (`1797 × repetitions × 3` in the batch-1 cell).
The retained capture uses 10. A calibrated-energy study must also meet its
minimum measurement-window duration; execution-only timings do not waive it.

## Recorded results

- **[9 November 2026 — End-to-End SOTA Validation Campaign (`2026-11-09-antigravity-run`)](results/2026-11-09-antigravity-run/SOTA_VALIDATION_REPORT.md):**
  Executes the unified 7-step campaign via [`scripts/run_sota_validation_campaign.sh`](../../scripts/run_sota_validation_campaign.sh) across core `.short` source workloads (`source-r10`, `source-r100`), resident Python/C++ ONNX Runtime 1.30.0 baselines (`python-runtime`, `cpp-runtime`), phase-isolated application profiles (`profile/`), compiled `.short` inference bridge probes (`generated-infer/`), `strace`-verified immutable model envelopes (`immutable/`), persistent training worker ablations (`training/`), and static affine AOT compilation (`aot/`). See [`RESULTS.md`](results/2026-11-09-antigravity-run/RESULTS.md), [`VALIDATION.md`](results/2026-11-09-antigravity-run/VALIDATION.md), and [`SOTA_VALIDATION_REPORT.md`](results/2026-11-09-antigravity-run/SOTA_VALIDATION_REPORT.md).
- **[24 September 2026 (`2026-09-24-run-35989782120`)](results/2026-09-24-run-35989782120/RESULTS.md) & [Profile (`2026-09-24-profile-35952311812`)](results/2026-09-24-profile-35952311812/RESULTS.md):**
  Retained 4-vCPU hosted-runner captures across all five batch/thread cells (`b1-t1`, `b16-t1`, `b16-t2`, `b16-t4`, `b32-t1`).
- **[22 September 2026 (`2026-09-22-run-35747601906`)](results/2026-09-22-run-35747601906/RESULTS.md):**
  Contains all 16 comparison rows, confidence intervals, raw paired timings and environment metadata. The source and runtime conclusions differ substantially; read the regressions as well as improvements. These are latency results, not measured energy savings. [Earlier failed captures](results/failed-runs/README.md) are retained with their source observations and runtime failure traces.

### SOTA Comparison Graphs (`2026-11-09-antigravity-run`)

![Tier 1 source workload latency and paired reduction chart (see adjacent data table)](results/2026-11-09-antigravity-run/figures/fig1_source_workload_comparison.svg)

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

![Tier 2 resident ONNX Runtime latency and reduction chart (see adjacent data table)](results/2026-11-09-antigravity-run/figures/fig2_resident_onnx_runtime_comparison.svg)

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

![Tier 3 phase attribution and immutable model envelope chart (see adjacent data table)](results/2026-11-09-antigravity-run/figures/fig3_phase_isolation_and_immutable_envelope.svg)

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

![Tiers 4 and 5 static affine AOT and persistent training workers chart (see adjacent data table)](results/2026-11-09-antigravity-run/figures/fig4_aot_and_persistent_training.svg)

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

![Cross-tier peak RSS memory footprint comparison chart (see adjacent data table)](results/2026-11-09-antigravity-run/figures/fig5_memory_rss_comparison.svg)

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

The capture workflow is manually dispatched so ordinary report edits do not
automatically launch another statistical experiment. To reproduce the full
multi-tier SOTA validation campaign and regenerate all comparison graphs locally, run:

```sh
bash scripts/run_sota_validation_campaign.sh
python3 scripts/generate_sota_comparison_graphs.py
```


## Native cross-language inference comparison

See the [Optdigits inference comparison](NATIVE_INFERENCE_COMPARISON.md) for
the reproducible Shorthand, C, C++, Rust, Go and Python/NumPy experiment with
separate Cachegrind instruction captures.
