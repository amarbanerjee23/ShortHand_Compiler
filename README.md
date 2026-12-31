# ShortHand Compiler

ShortHand is a C++/LLVM-first controlled-beta programming language. It combines an interpreter, LLVM IR/bitcode/native code generation, first-class Green AI candidate-evidence constructs, and a C++ AI runtime abstraction for model/tensor/inference workloads.

Current maturity: `controlled_beta`. Production claim: `false`. Active language: beta-0.7, with the beta-0.5 `shorthand.control_flow.v1` executable subset plus `shorthand.enterprise_language.v1`, offline package/lock v2, core FFI ABI 1.0.0, the process-scoped `shorthand.serving.runtime.v1` contract, the typed `shorthand.c3eco.profile.v2` preparation profile, instrument-backed `shorthand.c3eco.measurement_workbook.v1`, and candidate-only `shorthand.c3eco.assessment.v1`. The only qualified backend scope is `linux-x64-cpu-v1` with live ONNX Runtime CPU numerical execution. Public ingress, authentication, TLS, certification and comparative energy claims are not claimed. See `docs/production_truth.tsv` for the machine-readable authority.

The implementation goal is to keep the language syntax simple for end users while allowing advanced C/C++ AI libraries such as ONNX Runtime, TensorRT, OpenVINO, LibTorch, llama.cpp, Eigen, and OpenBLAS to be integrated behind a stable compiler/runtime abstraction.

For reproducible energy experiments against equivalent Python/NumPy/ONNX workloads,
see [the experiment protocol and runner](experiments/energy/README.md). It covers
compiled-source execution, batch/thread sweeps and compilation amortization;
physical measurements are still required before reporting energy savings. For the
complete multi-tier SOTA execution latency, memory, phase-isolation, and C3Eco
claim validation campaign, see [`SOTA_VALIDATION_REPORT.md`](SOTA_VALIDATION_REPORT.md)
(archived under [`experiments/energy/results/2026-11-09-antigravity-run/`](experiments/energy/results/2026-11-09-antigravity-run/SOTA_VALIDATION_REPORT.md))
and the end-to-end runner [`scripts/run_sota_validation_campaign.sh`](scripts/run_sota_validation_campaign.sh).

The [latency and energy optimization PR plan](docs/latency_energy_optimization_pr_plan.md)
tracks the evidence-directed runtime/compiler work through PR119. The companion
[Energy-Contracted Compilation roadmap](docs/energy_contracted_compilation.md)
defines how future inference and training plans are generated, quality/SLO gated,
and selected by supported energy evidence rather than by latency proxies.

## What this repository is

- A compiled-language artifact centered on C++17, Flex, Bison, Make/CMake, and LLVM.
- A controlled-beta platform for language implementation, AI-runtime integration, and Green AI evidence reporting.
- A C++/LLVM-first codebase. Compiler/runtime execution is native; qualification tests, comparison tooling and release governance additionally require Python 3.
- A work-in-progress artifact with explicit validation gates and known limitations.

## What this repository is not

- It is not a production-ready compiler.
- It does not claim literal "0 bugs." The target release claim is **no known bugs under full validation** after every mandatory validation command passes.
- It does not vendor large third-party AI SDK binaries into the repository.
- It does not grant Green AI certification. It emits developer evidence reports only.

## Repository layout

```text
.
├── Compiler_new_ws/Short_Hand/src/        # compiler, parser, visitors, AI runtime, Green AI tool
├── Compiler_new_ws/Short_Hand/examples/   # ShortHand examples
├── docs/                                  # architecture, language, semantics, release notes
├── scripts/                               # validation, smoke tests, benchmark helpers
├── tests/                                 # language, AI runtime, evidence, regression tests
├── benchmarks/                            # benchmark scaffolding
├── setup_build_infra.sh                   # one-command local/CI setup validation
└── CMakeLists.txt                         # modern CMake entry point
```

## Required toolchain

The official build path requires:

- Linux or another POSIX-like development environment
- C++17 compiler, tested with `g++`
- `make`
- Flex and the Flex runtime library (`libfl-dev` on Ubuntu)
- Bison
- LLVM with `llvm-config`
- `llc`
- `clang`
- CMake and Ninja for the CMake workflow
- OpenSSL 3.0 Crypto development headers and CLI (`libssl-dev`, `openssl`)
- Python 3 (`python3`) and `jq` for validation and qualification scripts

On Ubuntu 24.04, the CI installs the expected tools with:

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential make g++ flex bison libfl-dev \
  llvm llvm-dev clang clang-format \
  cmake ninja-build ccache \
  libssl-dev openssl python3 jq
```

ShortHand does not commit Flex, LLVM, `llc`, compiler, or AI SDK binaries into the repository. See `docs/toolchain_policy.md` for the toolchain installation and CI caching policy.

## Quickstart

From a clean checkout:

```bash
bash setup_build_infra.sh
source ./shorthand_env.sh
short_hand Compiler_new_ws/Short_Hand/examples/greenai_report.short run
```

The setup script verifies required tools, checks Flex runtime linkage, auto-provisions and caches the SHA-256 verified ONNX Runtime 1.30.0 CPU SDK under `${XDG_CACHE_HOME:-$HOME/.cache}/shorthand/onnxruntime-1.30.0` on supported platforms (Linux x64, Linux ARM64, macOS ARM64, Windows x64), writes `shorthand_env.sh` (including `ONNXRUNTIME_ROOT` and `LD_LIBRARY_PATH` / `DYLD_LIBRARY_PATH`), builds `short_hand`, `green_ai_tool`, and `short_ai_app`, and runs `scripts/smoke_test.sh`.

Common setup options:

```bash
# Offline / deterministic fallback build without ONNX Runtime (SHORTHAND_HAS_ONNXRUNTIME=0)
bash setup_build_infra.sh --no-onnx

# Full CI validation (production_readiness_gate.sh, validate_language.sh --strict, smoke_test.sh)
bash setup_build_infra.sh --ci
```

## Build and test

Use these commands before opening or merging a PR:

```bash
make -C Compiler_new_ws/Short_Hand/src compiler green_ai_tool
bash scripts/check_production_truth.sh
bash tests/governance/test_production_truth_negative.sh
bash scripts/validate_language.sh --strict
bash scripts/smoke_test.sh
make -C Compiler_new_ws/Short_Hand/src test
make -C Compiler_new_ws/Short_Hand/src sanitize
```

CMake is also available:

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

To enable live ONNX Runtime CPU execution with CMake without pre-downloading the SDK manually, pass `-DSHORTHAND_ENABLE_ONNXRUNTIME=ON` (CMake reuses the local cache or invokes `scripts/install_ci_onnxruntime_cpu.sh` automatically; pass `-DSHORTHAND_AUTO_FETCH_ONNXRUNTIME=OFF` for offline fallback builds):

```bash
cmake -S . -B build -G Ninja -DSHORTHAND_ENABLE_ONNXRUNTIME=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## CI validation gates

The GitHub Actions CI is expected to run the following gates:

1. Install required dependencies.
2. Verify required tools are on `PATH`.
3. Run production-truth and C3-ECO traceability guards.
4. Run `bash setup_build_infra.sh`.
5. Run strict language validation.
6. Run smoke tests.
7. Run the Makefile test suite.
8. Run sanitizer tests.
9. Configure and build through CMake.
10. Run CTest and upload retained CI artifacts.

A PR should not be considered merge-ready until these gates pass on the PR branch.

## AI runtime backend abstraction

ShortHand supports simple AI workload declarations using `model`, `tensor`, and `infer` constructs. The user-facing syntax hides backend-specific details while the compiler/runtime layer selects the available C++ backend.

Example:

```short_hand
int ok;

model classifier {
    format onnx;
    path "examples/models/demo_linear.onnx";
    task "classification";
    precision float;
    input_shape "1,3";
    output_shape "1,3";
    backend_preference tensorrt, onnxruntime_tensorrt, onnxruntime_cuda, openvino, onnxruntime_cpu, fallback;
    compact true;
    quality_guardrail accuracy >= 90;
};

tensor image float "1,3";

infer classifier(image) -> result;
```

The abstraction is implemented around shared AI runtime types, model/tensor specifications, backend capabilities, backend selection, and inference result metadata. This keeps language-level syntax stable while allowing optional native AI libraries to be wired in behind the runtime layer.

## Supported AI concepts

ShortHand currently models these AI concepts at the language/runtime boundary:

- Model declaration: model name, format, path, task, precision, input/output shapes, compact mode, backend preference, and quality guardrail.
- Tensor declaration: tensor name, element type, and shape.
- Inference statement: `infer model(input) -> output;`.
- Backend preference ordering.
- Runtime backend reporting.
- Inference status reporting.
- Fallback behavior when optional SDKs are unavailable.
- Evidence output for AI-related runtime decisions.

## Optional AI backends

Optional AI SDKs are disabled by default in raw Make/CMake invocations, while `setup_build_infra.sh` auto-provisions ONNX Runtime 1.30.0 CPU locally on pinned platforms (opt out with `--no-onnx`). The fallback backend always builds without external SDKs.

| Backend family | Purpose | Default behavior |
| --- | --- | --- |
| TensorRT | GPU inference through TensorRT engines or ONNX Runtime TensorRT EP | Disabled unless SDK/root is configured |
| ONNX Runtime CPU/CUDA/TensorRT | ONNX model execution | CPU (1.30.0) is auto-provisioned by `setup_build_infra.sh` (and optionally by CMake with `-DSHORTHAND_ENABLE_ONNXRUNTIME=ON`) on Linux x64, Linux ARM64, macOS ARM64, and Windows x64, and is mandatory in the Linux x64 production-qualification lane; pass `--no-onnx` (or `-DSHORTHAND_AUTO_FETCH_ONNXRUNTIME=OFF`) for offline fallback, and supply explicit roots for accelerator paths |
| OpenVINO | OpenVINO IR execution | Disabled unless OpenVINO root/options are configured |
| LibTorch | TorchScript/C++ tensor runtime experiments | Disabled unless `LIBTORCH_ROOT` is configured |
| llama.cpp | GGUF/LLM runtime experiments | Disabled unless llama.cpp root/options are configured |
| Eigen/OpenBLAS | Optional numerical kernels | Disabled unless configured |
| Fallback | Deterministic no-SDK path for validation/evidence | Always available |

Example manual local configuration:

```bash
export ONNXRUNTIME_ROOT=/path/to/onnxruntime
export LIBTORCH_ROOT=/path/to/libtorch
make -C Compiler_new_ws/Short_Hand/src ai_app ai_train
```

Offline builds (`bash setup_build_infra.sh --no-onnx`), unsupported host platforms without a pinned SDK, or raw builds without SDK roots define optional backend feature macros as disabled, for example:

```text
SHORTHAND_HAS_ONNXRUNTIME=0
SHORTHAND_HAS_TENSORRT=0
SHORTHAND_HAS_OPENVINO=0
SHORTHAND_HAS_LIBTORCH=0
SHORTHAND_HAS_LLAMACPP=0
SHORTHAND_HAS_OPENBLAS=0
SHORTHAND_HAS_EIGEN=0
```

When optional SDKs are disabled or absent, the runtime must fail honestly with fallback diagnostics instead of pretending that real inference happened. Absence or fallback cannot satisfy the mandatory `linux-x64-cpu-v1` production-qualification lane.

Expected fallback evidence includes values such as:

```json
{
  "runtime_backend": "fallback",
  "inference_status": "not_executed",
  "reason": "backend_not_available"
}
```

## Green AI workflow

Build the standalone Green AI evidence tool:

```bash
make -C Compiler_new_ws/Short_Hand/src green_ai_tool
```

Run validation/report/check workflows:

```bash
Compiler_new_ws/Short_Hand/build/green_ai_tool validate examples/green_ai/image_classification.greenai --strict strict
Compiler_new_ws/Short_Hand/build/green_ai_tool report examples/green_ai/image_classification.greenai --output /tmp/short_hand_green_report.json --strict strict
Compiler_new_ws/Short_Hand/build/green_ai_tool check examples/green_ai/image_classification.greenai --baseline /tmp/short_hand_green_report.json --threshold-percent 10
```

Reports are evidence artifacts only. They include the disclaimer:

```text
Evidence report only; this tool does not grant certification.
```

Build the native C3-ECO measurement and assessment tools:

```bash
make -C Compiler_new_ws/Short_Hand/src c3eco_measurement_tool c3eco_assessment_tool
```

Create an instrument-backed measurement workbook and evaluate a complete candidate directory:

```bash
Compiler_new_ws/Short_Hand/build/shorthand_c3eco_measure input.tsv output.csv measurement.json
Compiler_new_ws/Short_Hand/build/shorthand_c3eco_assess candidate assessment.json assessment.md
```

The assessment output is a deterministic recommendation for external review. It never grants certification, permits a certification-level claim, or establishes comparative energy superiority.

## Evidence and claims policy

ShortHand evidence reporting follows an evidence-only policy:

- Report measured or declared values honestly.
- Do not fabricate energy, carbon, accuracy, latency, or runtime values.
- Report unavailable measurement tools as unavailable.
- Preserve the difference between executed inference and fallback/non-executed inference.
- Keep certification language out of generated reports unless an external certification body grants it.

## Benchmarks & SOTA Comparison Graphs

Benchmark scaffolding is under `benchmarks/` and full multi-tier SOTA experimental validation is under `experiments/energy/`:

```bash
bash scripts/run_benchmarks.sh
bash scripts/collect_energy.sh
bash scripts/run_sota_validation_campaign.sh
python3 experiments/energy/systems_languages_benchmark.py
python3 scripts/generate_sota_comparison_graphs.py
```

Energy scripts report unavailable measurement tools honestly (`joules: null`, `energy_claim_authorized: false`) and never fabricate values. Full campaign tables and claim-by-claim verdicts (including ISO C11, C++17, Safe/SIMD Rust 1.99.1, and Go 1.27.3 SOTA comparisons) are documented in [`SOTA_VALIDATION_REPORT.md`](SOTA_VALIDATION_REPORT.md) and [`docs/benchmark_results/sota-validation-2026-11-09.md`](docs/benchmark_results/sota-validation-2026-11-09.md).

![Tier 1 source workload latency and paired reduction chart (see adjacent data table)](docs/benchmark_results/figures/fig1_source_workload_comparison.svg)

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

![Tier 2 resident ONNX Runtime latency and reduction chart (see adjacent data table)](docs/benchmark_results/figures/fig2_resident_onnx_runtime_comparison.svg)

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

![Tier 3 phase attribution and immutable model envelope chart (see adjacent data table)](docs/benchmark_results/figures/fig3_phase_isolation_and_immutable_envelope.svg)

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

![Tiers 4 and 5 static affine AOT and persistent training workers chart (see adjacent data table)](docs/benchmark_results/figures/fig4_aot_and_persistent_training.svg)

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

![Cross-tier peak RSS memory footprint comparison chart (see adjacent data table)](docs/benchmark_results/figures/fig5_memory_rss_comparison.svg)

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

![Tier 6 systems languages (C11, C++17, Rust, Go) vs. ShortHand comparison chart (see adjacent data table)](docs/benchmark_results/figures/fig6_systems_languages_comparison.svg)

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


## Developer rules for compiler/runtime changes

- Keep official compiler/runtime code C++/LLVM-first.
- Do not add Python as a required build, validation, runtime, or report-generation dependency.
- Do not vendor large third-party SDKs or binaries into this repository.
- Preserve deterministic fallback behavior when optional AI SDKs are absent.
- Keep semantic validation strict enough to catch invalid model formats, invalid precision, invalid shapes, missing quality guardrails, and incompatible backend preferences.
- Keep parser, scanner, generated parser artifacts, Makefile, and CMake wiring consistent when changing language syntax.
- Use clear diagnostics instead of silent fallback when user input is invalid.
- Avoid C++ exceptions in compiler/runtime paths compiled with LLVM flags, because `llvm-config --cxxflags` can inject `-fno-exceptions` in CI. Use no-throw validation helpers for parser/semantic/runtime validation code.

## Important examples

```bash
# Green AI report example
short_hand Compiler_new_ws/Short_Hand/examples/greenai_report.short run

# AI backend abstraction example
short_hand Compiler_new_ws/Short_Hand/examples/ai_library_abstraction.short run
```

The AI abstraction example is allowed to use fallback diagnostics for local experimentation when real SDKs are not configured. That path is not production execution evidence.

## Documentation map

- `docs/architecture.md` — artifact map and source layout.
- `docs/language_spec.md` — language syntax and required semantics.
- `docs/semantics.md` — operational semantics and safety policy.
- `docs/compiler_pipeline.md` — compiler phases and runtime integration.
- `docs/green_ai_certification.md` — Green AI evidence workflow.
- `docs/c3eco_measurement_workbook.md`: instrument-backed energy, carbon, uncertainty, and cost accounting.
- `docs/c3eco_certification_assessment.md`: candidate eligibility, scoring, claims, and eco-regression controls.
- `docs/reproducibility.md` — clean-checkout reproduction commands.
- `docs/evaluation_plan.md` — benchmark and measurement plan.
- `docs/known_limitations.md` — current limitations and non-overclaims.
- `docs/public_release_readiness.md` — mandatory release gate.
- `docs/toolchain_policy.md` — external toolchain and dependency policy.

## Current status

ShortHand is ready for internal engineering review only. See `docs/known_limitations.md` before making external publication, certification, or production-readiness claims.

The native PR91 [C3-ECO auditor tool](docs/c3eco_auditor_bundle.md) signs candidate evidence, verifies artifact/reference lineage, replays assessment, checks lifecycle policy and exports redacted signed reports. It requires OpenSSL 3.x and preserves all non-certification and non-production claim boundaries.

<!-- BEGIN SHORTHAND VERIFIED CAPABILITIES -->
Current release scope: **controlled_beta**; language **beta-0.7**.
Qualified AI execution scope: **linux-x64-cpu-v1** (ONNX Runtime CPU).
Compiler/runtime execution uses C++/LLVM. Qualification and release tooling also require Python 3.
Packages use the curated offline registry and deterministic lockfiles; nested ownership and public service ingress remain outside the declared scope.
C3-ECO support produces candidate evidence against draft v0.6 plus the dated v0.7 inclusion overlay. It does not grant certification or a certification level.
Production readiness, accelerator production support, comparative energy superiority and universal lowest-carbon claims are not authorized.
<!-- END SHORTHAND VERIFIED CAPABILITIES -->
