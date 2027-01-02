# ShortHand testing, experimentation and benchmark results

Comparison base: `72c1dd0e9efe693aefc255d8546657e7c250d129`

## Current PR evidence

### Split runtime lock domains for concurrent inference and telemetry

Replaced the single process-wide `std::recursive_mutex` (`runtimeMutex`) in `RuntimeThreadSafeFacade.cpp` with scoped lock domains (`registry_mutex`, `cache_mutex`, `PreparedInferenceCache::mutex_`, `telemetry_mutex`, and `immutableSlotMutex()`), lock-free `std::atomic<int>` counters, `std::shared_ptr<PreparedInference>` session handles, off-lock `immutable_v1::bind` preparation, and bounded `thread_local` scratch buffers (`<= 65536` floats) while preserving frozen C ABI compatibility and merging cleanly with `master` (`72c1dd0e9efe693aefc255d8546657e7c250d129`).

Observed 4-core CPU benchmark (`g++` 13.3.0, ONNX Runtime 1.30.0 CPU SDK, `1x256` 4-layer MatMul ONNX model) comparing against the serialized baseline (`4f87fc36c8ab8b8382a43fe953f27d3a8047fedb`):

| Path | Baseline 1T (inf/s) | Baseline 4T (inf/s) | Baseline Scaling | Split-Lock 1T (inf/s) | Split-Lock 4T (inf/s) | Split-Lock Scaling | 4T Speedup vs Baseline |
|---|---:|---:|---:|---:|---:|---:|---:|
| `short_ai_infer_f32` | 5,614.81 | 4,440.99 | 0.79x | 5,132.21 | 15,170.94 | **2.96x** | **3.42x** |
| `immutable_v1::infer` | 9,776.61 | 7,372.99 | 0.75x | 9,908.84 | 18,913.15 | **1.91x** | **2.57x** |

- **Non-blocking telemetry & 16 MiB `immutable_v1::bind`**: `bind_16m_ms=204.10`, `scrapes=2496`, `median_us=8.15`, `p95_us=11.04`, `telemetry_during_bind=1815`, `infer_during_bind=1814`.
- **Regression & sanitizer verification**:
  - `tests/runtime/test_concurrent_lock_domains.py --mode full --expect-scaling 1`: fails on serialized baseline (`0.78x` scaling), passes on split-lock Release build.
  - ThreadSanitizer (`scripts/check_thread_sanitizer.sh` + ONNX-enabled `test_concurrent_lock_domains.py --mode stress --sanitizer tsan`) and ASan/UBSan (`scripts/check_runtime_memory_sanitizer.sh` + ONNX-enabled `test_concurrent_lock_domains.py --mode stress --sanitizer asan`, `test_compiled_cache.py --sanitizers`, `test_immutable_model.py --sanitizers`): pass with zero data races, lock-order inversions, or memory errors.
  - `clang++-18` runtime-profile verification (`test_compiled_cache.py`, `test_immutable_model.py`, `test_runtime_phase_profile.py`, `scripts/check_ai_energy_qualification.sh`, `experiments/energy/immutable_model_evidence.py`, shared-library symbol isolation) and governance guards (`scripts/check_runtime_abi_api_stability.sh`, `scripts/check_runtime_state_thread_safety.sh`, `scripts/check_pr_task_stability.sh`, `scripts/check_pr_benchmark_report.py`): all pass.
- **Energy and power status**: Hardware energy/power telemetry (RAPL / physical watt-meter) is unavailable in this container environment (`physical_energy_measured: false`, `claim_authorized: false`, `production_claim: false`). No physical energy or power savings are claimed.

```bash
python3 tests/runtime/test_concurrent_lock_domains.py --build /tmp/build-split --sdk /tmp/shorthand-onnxruntime-1.30.0 --mode full --expect-scaling 1
SHORTHAND_TSAN_CXX=g++ bash scripts/check_thread_sanitizer.sh
SHORTHAND_MEMORY_SANITIZER_CXX=g++ bash scripts/check_runtime_memory_sanitizer.sh
bash scripts/check_runtime_state_thread_safety.sh
bash scripts/check_pr_task_stability.sh
python3 scripts/check_pr_benchmark_report.py --base 72c1dd0e9efe693aefc255d8546657e7c250d129 --head "$(git rev-parse HEAD)"
```

## Prior evidence from master (72c1dd0e)

Comparison base: `681b90de7dbc51af4ea8295af5ea324d5957c876`

### Post-merge CI fixes for PR #193 (PR #194)

This follow-up PR against `master` (`681b90de7dbc51af4ea8295af5ea324d5957c876`) resolves post-merge CI failures across C++ formatting, Windows CTest, and macOS/Windows MLIR packaging/lit suites:

- **Diff-scoped `clang-format` cleanup**: Formatted `Compiler_new_ws/Short_Hand/src/ai_runtime/backends/OnnxRuntimeBackend.cpp` to satisfy `scripts/check_cpp_format.sh`.
- **Windows `windows-2025` AVX-512 / CRLF CTest portability**: Updated `tests/language_comprehensive/test_target_isa_and_metadata.sh` to normalize CRLF before `diff -u` and accept LLVM 22 AVX-512/Intel-syntax register forms (`%?[yz]mm`, `%?ymm`).
- **Windows host-classification link fix**: Guarded non-host-classification symbols and `SystemHardwareProbe` instantiation in `Compiler_new_ws/Short_Hand/src/ai_runtime/ApplicationQualification.cpp` under `SHORTHAND_APPLICATION_HOST_ONLY` and passed `-DSHORTHAND_APPLICATION_HOST_ONLY` in `scripts/check_ai_energy_qualification.sh` so `ld.lld` on Windows COFF links `test_classification_host` cleanly.
- **macOS/Windows MLIR `lit` 23+ & install test portability**: Exported `VIRTUAL_ENV` in `.github/workflows/cpu-packages.yml`, resolved Python alongside `SHORTHAND_LIT` in `mlir/test/CMakeLists.txt`, switched `mlir/test/lit.cfg.py` to `lit.formats.ShTest(False)` with `os.path.normpath` and propagated `DYLD_LIBRARY_PATH`/`SDKROOT`/`VIRTUAL_ENV`, updated `mlir/test/roundtrip.test` to use `--input-file=%t.first`, and preferred `clang` over `clang++` in `mlir/test/test_install.py`.

This PR changes CI/test-harness portability, host-only test-target conditional compilation, and C++ formatting only; compiler codegen and production runtime behavior are unchanged. No new physical watt-meter or RAPL joule measurements are introduced (`claim_authorized: false`, `physical_energy_measured: false`, `production_claim: false`).

```bash
bash scripts/check_cpp_format.sh 681b90de7dbc51af4ea8295af5ea324d5957c876 HEAD
shellcheck scripts/check_ai_energy_qualification.sh tests/language_comprehensive/test_target_isa_and_metadata.sh
ruff check --force-exclude mlir/test/lit.cfg.py mlir/test/test_install.py
bash scripts/check_action_pinning.sh
bash scripts/check_ci_status_hygiene.sh
python3 scripts/test_pr_benchmark_report.py
python3 scripts/check_pr_benchmark_report.py --base 681b90de7dbc51af4ea8295af5ea324d5957c876 --head "$(git rev-parse HEAD)"
```

## Prior evidence from PR #193

Comparison base: `4f87fc36c8ab8b8382a43fe953f27d3a8047fedb`

### Consolidated Stitch PRs (#151–#191, excluding #163 and #192)

This consolidated PR merges 40 completed feature, security, compiler, AOT, AI backend, runtime, accessibility, and CI/workflow branches against `master` (`4f87fc36c8ab8b8382a43fe953f27d3a8047fedb`), superseding PRs #151, #152, #153, #154, #155, #156, #157, #158, #159, #160, #161, #162, #164, #165, #166, #167, #168, #169, #170, #171, #172, #173, #174, #175, #176, #177, #178, #179, #180, #181, #182, #183, #184, #185, #186, #187, #188, #189, #190, and #191 (explicitly excluding duplicate PR #163 and failed PR #192).

Key consolidated areas validated locally:
- **Compiler, parser, composites, and qualified modules**: Regenerated Flex/Bison grammar with zero shift/reduce or reduce/reduce conflicts across short-circuit CFG lowering, checked numeric lexing, string unescaping, greenai overflow guard (#190), unified bounded composites (`record`/`enum`/`option`/`result`/`slice`), and alias-qualified modules (#191); built all CMake/Ninja targets in Release mode (`cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j`) and ONNX-enabled Release mode (`-DSHORTHAND_ENABLE_ONNXRUNTIME=ON`, 122/122 targets).
- **Runtime ABI 1.1.0, AI backends, AOT lowering, and serving hardening**: Combined non-blocking `poll` deadlines and bounded concurrency in `PrometheusScrapeAdapter` (#161), strict-FP 4-row register-tiled SIMD matmul (#187) + shape-aware AOT/ORT cost dispatch and multi-layer MLP lowering (#189), CUDA/OpenVINO live qualification and runtime energy execution plan binding (#188), typed CPU tensor I/O (`float32`/`int8`/`uint8`/`int32`/`int64`/`bool`), heap-backed large tensors (`load_tensor`), split lock domains, `FileFingerprint`-based `PreparedInferenceCache`, and `SHORTHAND_RUNTIME_NOEXCEPT` + `try/catch (...)` C FFI boundary guards.
- **CTest and PR-specific test suites**: 26/27 CTest targets pass locally (including `ai_cpu_energy_qualification`, `runtime_production_packaging`, `prometheus_scrape_adapter`, `otlp_exporter_adapter`, `language_comprehensive`, `target_isa_and_metadata`, `language_differential_fuzzer`, and `large_tensors_and_bulk_loader`), plus `tests/ai_runtime/test_cuda_openvino_energy_plan.sh`, `scripts/check_diagnostics_coverage_matrix.sh`, and ONNX-enabled CTest runs. The only non-passing local test is `mlir_dialect`, which requires optional `libmlir-18-dev`/`mlir-18-tools` (not installed in the sandbox; verified in GitHub Actions MLIR CI jobs).
- **CI hygiene, formatting, linting, and accessibility**: Passed `scripts/check_action_pinning.sh` (90 pinned refs), `scripts/check_ci_status_hygiene.sh` (18 tests), `scripts/check_fuzz_safety_contract.sh`, `scripts/check_production_truth.sh`, `scripts/check_cpp_format.sh`, `shellcheck`, `ruff check`, and `scripts/check_pr_benchmark_report.py`.

No new physical watt-meter or RAPL joule measurements are introduced by this consolidation PR (`claim_authorized: false`, `physical_energy_measured: false`, `production_claim: false`). Physical energy measurements remain unavailable in uninstrumented sandbox environments and unchanged from the `4f87fc36c8ab8b8382a43fe953f27d3a8047fedb` baseline.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
ctest --test-dir build --output-on-failure -E mlir_dialect
bash scripts/check_cpp_format.sh 4f87fc36c8ab8b8382a43fe953f27d3a8047fedb HEAD
bash scripts/check_action_pinning.sh
bash scripts/check_ci_status_hygiene.sh
bash scripts/check_ubuntu_prerequisite_parity.sh
bash scripts/check_signed_release_contract.sh
python3 scripts/generate_sota_comparison_graphs.py --check-a11y
python3 -m unittest tests/tooling/test_fig6_svg_accessibility.py
python3 scripts/test_pr_benchmark_report.py
python3 scripts/check_pr_benchmark_report.py --base 4f87fc36c8ab8b8382a43fe953f27d3a8047fedb --head HEAD
```

## Prior evidence from PR #150

Comparison base: `a37bd09a147de00841d93a20ab06c3719cc91a67`

### Ubuntu package index recovery

The [first MLIR sanitizer job](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51814544668/job/160187062408) on the PR #149 merge ran out of time during the Ubuntu index refresh. Two macOS jobs also went unassigned. The retry workflow declined this mixed failure. On a manual rerun, the [same MLIR job](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51814544668/job/160227753098) installed its dependencies in 19 seconds and passed. Only macOS packaging still lacked a runner. The [retry workflow](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51829553722/job/160234952233) requested [attempt three](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51814544668/attempts/3), which passed all 21 jobs. These runs establish the baseline before this change.

The new installer bounds each index refresh and allows a single fallback. A local comparison of the four workflow files against the base confirmed identical package arguments at all 11 call sites and no changes to existing test steps. A separate GNU timeout check with a shortened one-second deadline interrupted a simulated 15-second stall, completed the fallback refresh and requested one installation. This CI change adds no latency, energy or power measurements and changes no compiler behavior or performance claim.

The following offline checks passed, including 11 package setup cases, 18 retry and scheduling tests, 65 pinned action references and six benchmark report tests.

```bash
bash tests/ci/test_install_ci_ubuntu_packages.sh
bash scripts/check_ci_status_hygiene.sh
bash scripts/check_toolchain_platform_contract.sh
bash tests/ci/test_toolchain_platform_contract_negative.sh
bash scripts/check_action_pinning.sh
python3 scripts/test_pr_benchmark_report.py
```

## Prior evidence from PR #149

Comparison base: `8654e9ad57146e40e18dfca69983e27f2645e5d4`

### Automatic recovery from hosted runner assignment failures

This change affects CI orchestration only. The compiler, runtime, required CI jobs and release conditions remain unchanged. No new latency, energy or power measurements are available. No performance or production claim changes.

- The [sixth push attempt](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51580510122/attempts/6) on `1dee13c` retained 18 successful jobs. The macOS compiler job had no runner and no steps after 15 minutes. The [PR job](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51580560217/job/159421292779) passed all ten steps. A shared queue now limits simultaneous macOS requests for one commit to one, while retaining both independent builds for each event.
- `bash scripts/check_ci_status_hygiene.sh` passed, including 18 offline tests for scheduling, retry decisions, API requests and workflow permissions. `bash scripts/check_action_pinning.sh` verified 65 pinned references.
- Replayed 147 job records from seven attempts of the [PR](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51361298692), [branch push](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51361285023) and [merge](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51536554985). The replay simulated current heads and used the hosted runner assignment message from [the failed macOS job](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/51361298692/job/159179837142) as a fixture.
- With that diagnostic, each of the four failed attempts requested exactly one simulated rerun. Removing the diagnostic blocked all four. All three successful attempts remained untouched in both cases. Live automatic recovery requires the workflow on the default branch and a qualifying incident.

## Prior evidence from PR #148

Comparison base: `8ac61e95bc46a58020a8b255b0c7e1a37f340241`

### Dedicated 4-Workstream Implementation (WS1–WS4)

| Workstream | Implementation | Verified Local Results |
|---|---|---|
| **WS1: Compiler & Runtime Dominance** | [`IR_Generator.cpp`](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator.cpp), [`IR_Generator.h`](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator.h): `tryEmitStep4TiledSimd` (`<2 x double>` vectorization for ReLUStore, LinearStore, Argmax with `fused_instructions = 0`), `moduleNeedsExternalCppRuntime` (`clang -Wl,--as-needed -lm` omitting `libstdc++` when unused), scalar `localizeMainOnlyGlobals`, compact `__sh_read_f64` fast path (`8192 B` stdin / `4096 B` stdout, `Cold`/`NoInline` slow paths), [`test_step4_simd_parity.py`](../tests/mlir_lowering/test_step4_simd_parity.py) | `trained-1` `packed_fp64`: `0 -> 200`, `Ir`: `19.40M` (GCC-PGO) vs `9.17M` (ShortHand); `optdigits-1` `Ir`: `16.31M` (GCC-PGO) vs `5.61M` (ShortHand); `mlp-1` `Ir`: `10.53M` (Clang-Tiled-PGO) vs `5.96M` (ShortHand). Median latencies beat all strict C++17 peers (`optdigits-1`: `5.22 ms` vs `6.26 ms`; `trained-1`: `5.15 ms` vs `6.72 ms`; `mlp-1`: `4.12 ms` vs `5.69 ms`). |
| **WS2: Independent Standard AI Workloads** | [`experiments/energy/workloads/`](../experiments/energy/workloads/families.py): 3 non-Optdigits held-out workload families (`signal_cnn1d`, `vector_retrieval`, `quant_conv_patch`) with strict C++17 (`-O3 -fno-math-errno -ffp-contract=off`), Python, and NumPy parity baselines | All 3 families compile natively, match Python/NumPy/C++17 byte-for-byte, and clear held-out quality floors (`signal_cnn1d` `accuracy=1.0`, `macro_f1=1.0`, `3.548 ms` vs C++17 `5.401 ms`; `vector_retrieval` `recall@5=1.0`, `9.730 ms` vs C++17 `10.449 ms`; `quant_conv_patch` `accuracy=1.0`, exact `int32` parity, `2.487 ms` vs C++17 `3.367 ms`). |
| **WS3: Physical Campaign & `v2` Transfer Kit** | [`wall_meter/campaign.py`](../experiments/energy/wall_meter/campaign.py) (`freeze_extra_family`, `replay_suite` joint Bonferroni), [`pace/hardware_probe.py`](../experiments/energy/pace/hardware_probe.py) (`intel-rapl` wrap-safe delta, thermal/cpufreq telemetry, fail-closed `probe`, CSV meter adapter), [`veda_cc/assemble_v2_dataset.py`](../experiments/energy/veda_cc/assemble_v2_dataset.py) | `hardware_probe.py probe` reports `status: unavailable` fail-closed on uninstrumented VMs (`--strict` exits 2). Mock sysfs, multi-family `replay_suite` (joint Bonferroni `m = 18`), and 25-session (`3 fit / 19 calibration / 3 holdout` across `signal_cnn1d`, `vector_retrieval`, `quant_conv_patch` on disjoint CPUs) `discrepancy.py v2` suites pass. |
| **WS4: `E1`/`E4`/`E5` Governance & Independent Lab Kit** | [`scripts/check_pre_release_readiness.sh`](../scripts/check_pre_release_readiness.sh), [`scripts/build_c3eco_lifecycle_manifest.py`](../scripts/build_c3eco_lifecycle_manifest.py), [`scripts/package_independent_lab_kit.sh`](../scripts/package_independent_lab_kit.sh), [`experiments/energy/LAB_RUNBOOK.md`](../experiments/energy/LAB_RUNBOOK.md) | E1 pre-release + atomic rollback dry-run passes; E4 provenance manifest builds and `shorthand_c3eco_measure` schema validation passes (unmeasured `0 J` rejected fail-closed); E5 `.tar.gz` lab kit extracts cleanly and passes `SHA256SUMS` + offline `verify_bundle.sh`. |

### Local Native Confirmation Snapshot (Cloud VM — E3 Only)

Local runs of [`confirmation.py`](../experiments/energy/physics_bench/confirmation.py) on a 2-vCPU cloud VM (without physical power meters) establish deterministic Cachegrind instruction/cache reductions and median wall-clock speedups, while occasional shared-VM CFS scheduling spikes widen worst-case max/min single-run ratios:

- **Quiet single-pass check (`task-1668`):** `mlp-1` cleared all 6 primary peers (`WORST UPPER RATIO = 0.846823`), `trained-1` cleared all 6 primary peers (`WORST UPPER RATIO = 0.966947`), and `optdigits-1` beat all peers on median (`4.293 ms` vs `5.145 ms`) with one run-0 spike (`5.086 ms` vs `5.062 ms` pushing envelope to `1.109991`).
- **Full 9-cell matrix (`/tmp/conf_ws1b`):** Replayed cleanly with `confirmation.py replay`. `optdigits-50` (`0.987827`) and `mlp-5` (`0.918087`) passed worst-case all-peer upper ratio `< 1.0`, while remaining cells experienced 1-run VM preemption spikes (`optdigits-1` `6.20 ms` max vs `5.22 ms` med; `mlp-50` `25.88 ms` max vs `12.05 ms` med; `trained-1` `7.01 ms` max vs `5.16 ms` med). Final cross-CPU CI confirmation runs on bare-metal/GitHub Actions runners via `.github/workflows/runtime-profile.yml`.

## Energy and power result

No physical watt-meter or RAPL joule claim is authorized in this PR (`claim_authorized: false`, `physical_energy_measured: false`, `production_claim: false`). All release closeout blockers and `benchmark_suite_v1.json` capability flags remain unchanged pending independent bare-metal lab execution using the E5 validation bundle.

## Reproduction

With `short_hand`, `shorthand_c3eco_measure`, and `/tmp/veda-solver` built:

```bash
python3 tests/mlir_lowering/test_step4_simd_parity.py build/short_hand
python3 experiments/energy/workloads/test_workloads.py
python3 experiments/energy/pace/test_hardware_probe.py
python3 experiments/energy/veda_cc/test_assemble_v2_dataset.py
python3 tests/release/test_ws4_governance_and_kit.py
bash scripts/check_pre_release_readiness.sh build
study=experiments/energy/physics_bench/confirmation.py
args=(/tmp/new-confirmation --solver /tmp/veda-solver --revision "$(git rev-parse HEAD)")
python3 "$study" collect "${args[@]}" --compiler "$PWD/build/short_hand"
python3 "$study" replay "${args[@]}"
```

## Previous PR evidence

### PACE Energy Framework & EDMC SIMD/Transpose Codegen Optimizations

Implemented **PACE (Physics-Constrained Attribution & Conformal Energy)** alongside **EDMC (Energy-Driven MLIR/LLVM Compilation)** while maintaining byte-for-byte IEEE-754 correctness and strict `E3` governance (`physical_energy_measured: false`, `claim_authorized: false`):

1. **PACE Measurement & Proof Framework ([`experiments/energy/pace/`](../experiments/energy/pace/README.md) & [`veda/solver.cpp`](../experiments/energy/veda/solver.cpp)):**
   - **Orthogonal Micro-Kernel Basis ([`microkernels.c`](../experiments/energy/pace/microkernels.c)):** Seven portable C11 kernels (`idle`, `alu_reg`, `l1_hit`, `l2_hit`, `llc_hit`, `dram_stream`, `branch_miss`) isolating distinct hardware event dimensions.
   - **Thermodynamically Constrained NNLS & Conformal $V(f)^2$ Bounds ([`calibrate.py`](../experiments/energy/pace/calibrate.py)):** Preconditioned FISTA with exact $O(L)$ Weighted Pool-Adjacent-Violators Algorithm (PAVA) enforcing $0 \le e_{\text{hit}} \le e_{\text{L1-miss}} \le e_{\text{LLC/DRAM-miss}}$, $V(f)^2$ frequency scaling, Jacobi condition-number diagnostics, and finite-sample distribution-free split-conformal bounds.
   - **Exact Multi-SKU Rational Polytope Dominance ([`polytope.py`](../experiments/energy/pace/polytope.py) + GMP `mpq_class` `polytope` simplex in [`solver.cpp`](../experiments/energy/veda/solver.cpp)):** Charnes–Cooper Simplex with Bland's rule over single-SKU thermodynamic polytopes and multi-SKU convex hulls (`conv(desktop-7nm-thermo-e3 U server-22nm-thermo-e3)`), returning exact `fractions.Fraction` primal and dual certificates (`primal_ratio == dual_mu`).
   - **Thermal-Drift-Canceling `ABBA` Protocol ([`abba.py`](../experiments/energy/pace/abba.py)):** Paired `ABBA`/`BAAB` block averaging with additive & multiplicative linear drift cancellation, thermal stabilization check, mandatory $\pm 2\%$ `AA` null-control gate, and paired bootstrap confidence intervals.

2. **EDMC Compiler Optimizations ([`IR_Generator.h`](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator.h), [`IR_Generator.cpp`](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator.cpp), [`IR_Generator_Module.cpp`](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator_Module.cpp)):**
   - **Immutable Float Array Transpose Packing (`preAnalyzeImmutableFloatArrays`, `getOrCreateTransposedConstantGlobal`):** Pre-analyzes immutable constant float weight matrices (`w[c * K + i]`) at compile time and packs contiguous transposed slices for outer-channel unit-stride loads without changing semantics on mutated arrays or module library globals (`library_poisoned_arrays`).
   - **Strip-Mined Outer-SIMD Reduction Vectorization (`tryEmitUnrollAndJamReductionLoop`, `splatF64Vector`):** Tile strip-mining (`kTileM = 16`, $M \in [2, 128]$) with `<4 x f64>` / `<2 x f64>` / scalar chunks across `Argmax`, `LinearStore`, and `ReluStore`, preserving IEEE-754 left-to-right per-channel reduction order (no horizontal `FADD` reassociation) and exact post-loop live-out scalar state.
   - **Main-Only Global Stack Localization (`localizeMainOnlyGlobals`):** Promotes scalars and arrays accessed solely in `main` (and never passed to user functions) onto stack `alloca`s with dead `ConstantExpr` user cleanup and entry `MemSet` zero-initialization.
   - **Order-Preserving Buffered Stdout (`ensureFlushStdout`, `ensureFastPrintI32`):** 64 KiB FD-1 POSIX buffered `i32`/`bool` output with explicit `fflush(nullptr)` serialization before `printf`, returns, `runtime_fail`, and AI hooks (no `atexit` under JIT).

3. **Observed Comparative Benchmarks & Dominance (`physics_bench/study.py` — Optdigits & 3-Layer ReLU MLP):**
   - **Optdigits Marginal-Slope Decomposition (`--passes 1 5 20 50 --repeats 5`, baseline host target, zero-reassociation):**
     - `shorthand`: **`0.272 ms/pass`** (`6.870 ms` startup+IO; `6.646 ms` at `p=1`, `20.159 ms` at `p=50`).
     - `c11_transposed_fma_clang` (`-O3 -ffp-contract=fast`): `1.105 ms/pass` (`10.296 ms` startup+IO; `64.930 ms` at `p=50` — **4.06× higher marginal slope**).
     - `c11_clang` (`-O3 -fno-fast-math`): `1.146 ms/pass` (`10.606 ms` startup+IO; `67.409 ms` at `p=50`).
     - `cpp17_clang` (`std::from_chars`, `-O3 -fno-fast-math`): `1.151 ms/pass` (`9.379 ms` startup+IO; `66.289 ms` at `p=50`).
     - `c11_gcc` / `cpp17_gcc` / `cpp17_transposed_fma_clang`: `1.132` / `1.179` / `1.115 ms/pass`.
   - **Exact `E3` & Multi-SKU PACE Thermodynamic Polytope Dominance (`--sweep`, Cachegrind `small`):**
     - **24/24** single-family `E3` pairs and **12/12** multi-SKU convex hull pairs (`conv(desktop-7nm-thermo-e3 U server-22nm-thermo-e3)`) across `p = 1, 5, 20, 50` × `c11_clang`, `cpp17_clang`, `c11_transposed_fma_clang` achieve **`strict_polytope_dominance: True`** and **`primal_dual_verified: True`**.
     - Multi-SKU polytope `ShortHand / Baseline` ratios at `p = 50`: **`[0.2720, 0.3481]`** vs `c11_clang`, **`[0.2766, 0.3541]`** vs `cpp17_clang`, and **`[0.2826, 0.3638]`** vs strong `c11_transposed_fma_clang`. At `p = 50`, Cachegrind captures `Ir = 139,319,846` vs `260,288,175` (`c11_transposed_fma_clang`), `Dr = 40,453,039` vs `123,176,372` (`3.04×` reduction), and `Bcm = 141,719` vs `1,025,341` (`7.23×` reduction).
   - **Static `llvm-mca` (`x86-64-v3`, 50 iterations):** `c11_clang` (`10865` cycles, `23700` uOps, `1.68` IPC), `cpp17_clang` (`14606` cycles, `29750` uOps, `1.62` IPC), `c11_transposed_fma_clang` (`12065` cycles, `26600` uOps, `1.58` IPC).
   - **3-Layer ReLU MLP (`64->32->16->10`, `passes=10`, `repeats=5`, oracle SHA-verified):** `shorthand` **`6.507 ms`** median (`6.346 ms` min) vs `c11_transposed_fma_clang` **`11.244 ms`** (**42.1% lower runtime**) and `c11_clang` **`11.670 ms`** (**44.2% lower runtime**).

4. **Verification & CI Gates:**
   - Expanded [comprehensive suite](../tests/language_comprehensive/run_comprehensive_suite.sh) to **92 passing scenarios (`pass=92 fail=0`)**, including `-O1` parity on tests `28`–`29`, width `M = 2..33` unroll-and-jam, row-major constant transpose MLP, >70 KiB stdout rollover, main-only global localization, and 3-way `[SHD7002]` OOB checks (`err_mlp_store_oob`).
   - Added 60-seed deterministic differential AST fuzzer ([`test_differential_fuzzer.py`](../tests/language_comprehensive/test_differential_fuzzer.py)) registered as CTest `language_differential_fuzzer` (`60/60` byte-for-byte parity across Interpreter, `lli`, `-O3` native) and wired PACE unit tests (`9/9`) into [runtime-profile.yml](../.github/workflows/runtime-profile.yml), alongside `veda` (`11/11`) and `physics_bench` (`8/8`).
   - Governance fields stay `evidence_class: "E3"`, `physical_energy_measured: false`, and `claim_authorized: false`.

### General LLVM IR codegen improvements & strict `E3` comparative dominance

Fixed dead-code and pipeline bottlenecks in [IR_Generator.cpp](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator.cpp) without changing IEEE-754 floating-point semantics or target-specific tuning:
- Enabled [unroll-and-jam reduction + branchless argmax](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator.cpp#L1320) (`blockHasDeclOrNonLocalControl` replacing the always-true `lexical_scope` check, with static bounds safety validation).
- Fixed [constant global array promotion](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator.cpp#L765) when element `[0]` folds directly to `&gv`.
- Added portable baseline host `TargetTriple`/`DataLayout`/`TargetMachine` (`"generic"`) to `PassBuilder` and matching optimization levels (`-O0`–`-O3`) to `llc`.
- Added [affine loop-bounds versioning](../Compiler_new_ws/Short_Hand/src/visitors/IR_Generator.cpp#L1968) (`tryEmitVersionedAffineForLoop`) and chunked 64 KiB POSIX stdin buffering (`inputByteReader` on non-Windows non-VEDA builds).
- Expanded [the comprehensive language test runner](../tests/language_comprehensive/run_comprehensive_suite.sh) to 85 passing scenarios (`pass=85 fail=0`), adding 5-way parity and 3-way OOB regression tests (`26_constant_array_and_unroll_jam`, `27_affine_loop_versioning_and_buffered_io`, `err_affine_loop_mid_oob`, `err_affine_loop_neg_base_oob`).

Observed local `physics_bench/study.py --sweep` (`--passes 1 5 20 50 --repeats 5`, baseline host target):
- Marginal compute slope: `shorthand` **`0.536 ms/pass`** (`7.662 ms` startup) vs `c11_clang` `1.174 ms/pass` (`11.260 ms` startup) and `cpp17_clang` `1.245 ms/pass` (`10.460 ms` startup) on `small` Cachegrind geometry (`0.559 ms/pass` on `large`).
- Exact GMP `E3` dominance: **`strict_e3_dominance: True` across all 32 evaluated `(pass, family, baseline)` combinations** (`p = 1, 5, 20, 50` × `desktop-7nm-e3`, `server-22nm-e3` × `c11_clang`, `cpp17_clang` on both `small` and `large` geometries; at `p = 50` on `small`, `desktop-7nm-e3` ratios are `[0.4453, 0.5596]` vs `c11_clang` and `[0.4254, 0.5369]` vs `cpp17_clang`).
- All outputs remain `evidence_class: "E3"` (`physical_energy_measured: false`, `claim_authorized: false`).

### Multi-pass comparative E3 ratio sweep (`desktop-7nm-e3`, `server-22nm-e3`, and `llvm-mca`)

Extended [physics_bench/study.py](../experiments/energy/physics_bench/study.py) with `--sweep` (`run_comparative_sweep`, `capture_cachegrind_events`, `run_mca_comparison`, and `format_sweep_markdown`) and wired it into [runtime-profile.yml](../.github/workflows/runtime-profile.yml) so every PR generates:
- Exact GMP rational `E3` dominance intervals (`[min_ratio, max_ratio]`) across `passes = [1, 5, 20, 50]` and both `desktop-7nm-e3` and `server-22nm-e3` physical box families against matched `c11_clang` (`fread + strtod`) and `cpp17_clang` (`fread + std::from_chars`).
- Marginal-slope timing decomposition $y(p) = y_{\text{startup+IO}} + p \cdot y_{\text{pass}}$ across `c11_clang`, `c11_gcc`, `cpp17_clang`, `cpp17_gcc`, and `shorthand`.
- Static `llvm-mca` (`x86-64-v3`) kernel throughput comparison (`total_cycles`, `total_uops`, `ipc`, `block_rthroughput`).

All outputs remain `evidence_class: "E3"` (`physical_energy_measured: false`, `claim_authorized: false`).

### Meter-free physics-grounded E3 energy model, llvm-mca kernel analysis, and matched C/C++ baselines

Added [the physics_bench suite](../experiments/energy/physics_bench/README.md) implementing:
- Physically bounded `E3` energy intervals (`desktop-7nm-e3`, `server-22nm-e3`) combining `duration_ns` static leakage (`pJ/ns`) with Horowitz/Molka picojoule-per-event bounds, solved via the exact GMP rational solver (`veda/solver.cpp`), plus nonnegative ridge regression with distribution-free split-conformal prediction intervals.
- Static microarchitectural kernel throughput/IPC analysis via `llvm-mca` (`Cycles`, `Total uOps`, `IPC`, `Block RThroughput`).
- Matched C11 (`fread + strtod`) and idiomatic C++17 (`fread + std::from_chars`, avoiding `iostream` confounding) baselines compiled with both Clang `-O3` and GCC `-O3`, plus OLS marginal-slope regression $y(p) = y_{\text{startup+IO}} + p \cdot y_{\text{pass}}$.

All outputs emit `evidence_class: "E3"`, `physical_energy_measured: false`, and `claim_authorized: false`. No physical electricity savings are claimed.

### Exhaustive cross-platform language test suite and CI gate

Expanded [the comprehensive language test runner](../tests/language_comprehensive/run_comprehensive_suite.sh) to 81 scenarios (25 positive 5-way parity tests across interpreter, `lli`, `-O0`, `-O2`, and `-O3`; 18 dynamic/domain runtime error tests; 33 compile-time negative tests; 2 multi-file module 3-way parity + lockfile tests; CLI mode checks; and `-O1` optimization parity). Made the runner portable across Linux, macOS, and Windows (UCRT64/MSYS2) and wired it into CTest (`language_comprehensive`) and mandatory PR CI jobs (`ubuntu-core`, `linux-arm64`, `macos-arm64`, `windows-x64`). This is a correctness/portability test change and makes no energy or performance claim.

### VEDA-guided native compiler comparison

Four correctness-checked campaigns compared five opt-in Shorthand plans on Optdigits and a three-layer MLP at one and 20 passes. Across both declared coefficient families and cache geometries, one-pass Optdigits establishes at least 1.29% lower modelled event cost against the repository C11 and 34.33% against its C++17 implementation. The 20-pass Optdigits comparison admits counterexamples against both. Each hand-optimized GCC and Clang peer also admits a counterexample in every campaign. Actual electricity savings remain unqualified. The [full report, raw captures and replay commands](../experiments/energy/veda_cc/README.md) include all four campaigns, virtual-core receipts and the wall-meter control disposition.

### VEDA software-only comparison

All 28 fresh one-pass Cachegrind launches reproduced the Optdigits oracle.
The identical-binary control passed on both cache geometries. The C++ exact
solver and an independent witness verifier established a 92.41% lower bound
on abstract event-cost savings versus Python/NumPy across the two specified
model families and two geometries. Each native peer admitted a counterexample.
The archived native timings yielded a 5.34× break-even average-power ratio
versus Python/NumPy at 20 passes. Actual electricity savings remain undetermined.
The [VEDA protocol and report](../experiments/energy/veda/README.md) include
raw profiles, exact ratios, worst-case witnesses and replay commands.

### Wall-metered Optdigits comparison

The [protocol, proof and reproduction commands](../experiments/energy/wall_meter/README.md) cover six matched FP64 implementations on a public measurement machine. Independent replay enclosed all nine published control-phase totals on each of the wall and CPU-package channels. These control measurements belong to sysbench. The [completed Shorthand lab run and data](../experiments/energy/results/2026-11-30-wall-meter/RESULTS.md) cover 446,806,080 predictions across 84 windows. All 24 phase totals passed replay. The identical-binary control exceeded its predeclared tolerance, leaving comparative verdicts unresolved.


### Extended CPU inference benchmark

The follow-up to PR134 adds a two-session CPU benchmark with source
classification, resident ONNX classification and static affine AOT
scenarios. The [report and CSV tables](../experiments/energy/results/2026-11-29-extended/BENCHMARK.md)
include the workload-size crossover against NumPy, the direct C++ ONNX
comparison and the AOT batch-size trade-off. The run used the PR134 merge
revision for the compiler and runtimes. The resident harness accepts a path
to GNU time and preserves its existing default.

Joules per inference were unavailable throughout the capture. The runner had
no qualified package-energy counter or compatible calibration profile.


### PR134 native inference comparison and calibrated package-energy estimator

The retained Optdigits run verified identical predictions across Shorthand,
C11, C++17, Rust, Go and Python/NumPy. In the 20-pass cell, Shorthand recorded
81.3% lower end-to-end latency than Python/NumPy and 29.7% lower latency than
C++17. The C11 and Rust comparisons were inconclusive at that workload size.
See [the full comparison](../experiments/energy/NATIVE_INFERENCE_COMPARISON.md).

The optional estimator checks a hash-pinned reference with disjoint training
and held-out sessions and workload families, then reports model estimates only
for compatible runs. No qualified reference was available for the retained
Optdigits run, and no J/inference result or savings claim is made for it.
The CI profile runs synthetic estimator regressions. The original profiling
failure was the missing update to this required benchmark document.

### Evidence-integrity repair after PR132

The audit reproduced false aggregate authorization from summary-only, incomplete,
scaled synthetic reports; an invisible counter-wrap window; missing PMU inputs
reported as zero joules; and acceptance of an empty auditor inventory. The old
18 protocol and 3 PMU tests passed despite those defects.

Version 2 replays full variant/round observations, output hashes, idle adjustments
and summaries. Gross energy is the primary comparison; signed net energy stays
separate. Package/AC agreement is no longer treated as same-boundary validation.
Aggregate authorization remains false pending independent sensor provenance
review. This intentionally quarantines the unsafe experimental automatic claim
path; it does not remove any compiler or runtime qualification.

The PMU solver uses exhaustive active-set nonnegative ridge fitting (four
features), complete finite inputs and whole-profile digests. Its unvalidated CLI
output is diagnostic only, with estimated joules null. The existing E2/E3
calibration integration remains unchanged; no validated profile is supplied.
Auditor verification requires all eight artifacts, matching sizes and hashes,
and rejects symlinks. A valid kit proves inventory integrity, not authenticity.

Local validation: 22 frozen-protocol tests, 6 PMU tests and 1 auditor corruption
suite pass. The existing 11 CI-energy and 3 energy-comparison tests also pass,
and a real eight-artifact auditor export verifies successfully. These include real C/C++ subprocess smoke execution with synthetic
meter inputs, replay mutations, hidden wraps and solver KKT checks. No physical
joules or new compiler performance measurements were collected. All claim flags
remain false. Hosted full CI and installer qualification are pending for this PR.
The runtime-profile workflow now runs these tests as mandatory checks and retains
logs. Trusted-push releases and Windows/Linux/macOS installer gates are unchanged.

Reproduce with `python3 experiments/energy/frozen_protocol/test_frozen_energy_protocol.py`,
`python3 experiments/energy/test_pmu_energy_model.py`, and
`python3 scripts/test_export_auditor_kit.py`. See [protocol scope and remaining
qualification](FROZEN_ENERGY_PROTOCOL.md). Next: controlled representative AI
comparisons and independently validated hardware-matched estimates where available.

### Historical checkpoints

### Comprehensive language test suite checkpoint (30 scenarios)

Adds `tests/language_comprehensive/` with 30 standalone scenarios and a 3-way cross-mode runner (`tests/language_comprehensive/run_comprehensive_suite.sh`):
- **9 positive 3-way parity tests** (Interpreter == `lli` == Native binary): arithmetic/precedence/unary minus, eager boolean logic & comparisons, 1D `int`/`float`/`bool` arrays with computed indices, 2-arg/3-arg/negative-step/condition loops with nested `break`/`continue`, recursion & zero-arg/void functions & nested block shadowing, same-block `goto` / `goto ... if`, comments/empty statements/multi-arg `print`, typed `read` from stdin, and optimization-stress dot-product/argmax reductions.
- **7 runtime error tests** (3-way clean failure without crashes or sanitizer errors): dynamic `int`/`float` div-by-zero, `int` mod-by-zero, `INT_MIN / -1`, negative/upper array out-of-bounds, and dynamic loop-step zero.
- **14 negative parser/semantic tests** (clean rejection): `break`/`continue` outside loops, duplicate functions, calling non-functions, whole-array assignment, indexing scalars, missing return, void in expression, bool arithmetic, unary `!`, unterminated comments/strings, empty block, empty program.

Local validation: `tests/language_comprehensive/run_comprehensive_suite.sh` passes 30/30 (`pass=30 fail=0`). No energy measurement was performed; hardware joules remain null and `energy_claim_authorized` remains `false`.

### ONNX Runtime 1.30.0 official NuGet fallback checkpoint

Upstream `github.com/microsoft/onnxruntime` release URLs currently return HTTP 404 across GitHub. `scripts/install_ci_onnxruntime_cpu.sh` now retains the SHA-256-pinned GitHub release download as primary and falls back to the SHA-256-pinned official Microsoft-signed NuGet package (`Microsoft.ML.OnnxRuntime` `1.30.0`, SHA-256 `30df119bd9164eaa187666d93147448fdd4a9a1a3caf83f1505daf7af2d1c5d2`) when the primary download fails, reconstructing the exact `include/`, `lib/`, `LICENSE`, `ThirdPartyNotices.txt`, and `VERSION_NUMBER` SDK layout for `linux-x64`, `linux-aarch64`, `osx-arm64`, and `win-x64`, with `security/third_party_inventory.tsv` updated in lockstep. No compiler, runtime, or energy measurement behavior changed; hardware joules remain null and `energy_claim_authorized` remains `false`.

### LLVM PassBuilder -O2, PMU energy model & auditor kit checkpoint

This PR implements three improvements without relaxing C3-ECO governance:
1. **In-process LLVM `PassBuilder` `-O2` pipeline (`IR_Generator::optimizeModuleForNative`)**: runs LLVM middle-end optimization (`mem2reg`/SROA, `InstCombine` division/modulo strength reduction, `LICM`, `LoopVectorize`, `SLPVectorizer`) before `llc -filetype=obj` in `dumpNativeBinary()` (respecting `SHORTHAND_OPT_LEVEL=0|1|3`).
2. **Calibrated PMU-to-Joules Energy Model (`experiments/energy/pmu_energy_model.py`)**: ridge-regularized regression mapping `(seconds, cycles, instructions, llc_misses)` from bare-metal RAPL+PMU samples to per-component joule attribution; always emits `evidence_class="calibrated_pmu_estimate"` and `energy_claim_authorized=false`.
3. **External Auditor Verification Kit (`scripts/export_auditor_kit.py`)**: packages `production_truth.tsv`, `release_closeout_ledger.json`, closeout report, known limitations, and frozen protocol into a SHA-256-verified offline kit.

Local validation:
- `short_hand` builds cleanly; `check_semantic_differential.sh`, `apply_external_runtime_to_ir_source.sh`, `check_functions_control_error_semantics.sh`, and `check_production_type_memory_model.sh` all pass.
- `test_pmu_energy_model.py` (3/3 tests) and `export_auditor_kit.py export/verify` (8 artifacts) pass.
- Frozen-protocol dry run (`--allow-unqualified --scale 0.3`, wall time only on virtualized host, not energy): `equiv=True`, median wall time: Go `0.3999 s`, C++17 `0.4598 s`, C11 `0.4600 s`, ShortHand native `0.4797 s` (down from `0.6320 s`, -24.1%), Rust `0.5100 s`. Hardware joules remain null and `energy_claim_authorized` remains `false`.

### Frozen energy protocol checkpoint (experiments only)

This PR adds `experiments/energy/frozen_protocol/` and `docs/FROZEN_ENERGY_PROTOCOL.md`: a frozen workload matrix (ShortHand native, C11, C++17, Rust, Go), host qualification, idle-subtracted paired energy ratios with a deterministic bootstrap CI, and a cross-host aggregation gate. No compiler, runtime or language file is modified.

Local validation: 18 protocol tests pass (RAPL package-only summation, counter wrap and double-wrap rejection, AC-meter integrity, qualification refusals, bootstrap determinism, claim decisions, aggregation gates, and an end-to-end run with a synthetic meter). On the authoring VM `qualify` exits 3 (virtualised, no powercap, governor unavailable), so no physical run was possible. A functional dry run at 0.3 scale confirmed all five variants print identical output. Median wall time per run was C 0.458 s, C++ 0.459 s, Go 0.399 s, Rust 0.508 s and ShortHand 0.632 s. These are time observations on a shared virtual host and are not energy evidence; ShortHand was slower than C and C++ on this workload. Joules are null, evidence class is null and `energy_claim_authorized` is false. No energy-saving, green-AI or power claim is made or supported.

This follow-up to merged PR126 connects the native bounded importer and standalone support archive to explicit source `compile-aot` and `compile-hybrid` modes. Supported affine kernels embed snapshot identity and owned constants, preserve increasing-index FP32 reduction order and use bounded per-invocation transactional workspace. Hybrid unsupported graphs require the existing qualified real runtime; malformed/unsafe snapshots reject before compilation output is written. Default modes and the frozen runtime ABI are unchanged.

Local LLVM/MLIR 18 and clang 18 qualification passes 121 source/native commands normally and with generated-artifact/native-preparation ASan/UBSan instrumentation. Local leak detection was explicitly disabled; hosted LSan remains mandatory. Both existing 213-command source suites and all 26 SemanticIR mutations pass. The source tests cover five shapes (including 65,536 output elements), exact scalar-FP32 byte parity from C++ calling the same object, 100 allocation-free calls with a positive control, complete/partial aliases, concurrent calls, finite overflow rollback, policy rejection, recursive/repeated sites and valid/invalid hybrid graphs. Native preparation tests additionally reject partial plans, path/signature/byte-limit failures and excessive traversal depth. Mandatory CI adds these checks under ASan/LSan/UBSan and standalone installed artifacts at O0/O2 in all four native package lanes. No new latency, energy, GA or certification claim is made. The existing successful trusted-push installer release workflow remains enabled.

The current comparison base includes merged PR127 and the SOTA benchmark artifacts added after PR126. The PR evidence gate validates against that exact base. The editor protocol gate keeps its assertions and uses a bounded session budget that accounts for multiple real compiler invocations.

Both hosted CI runs at `525e5078` passed the earlier editor and benchmark evidence gates but failed container qualification before compilation: the build bridge could not resolve Ubuntu archive or security mirror names. The aggregate gate then failed as designed. The hosted kind qualification now uses runner networking only for image build instructions, and both Docker stages bound APT retries and fail immediately if package index retrieval ultimately fails. The mandatory container smoke and Kubernetes deployment checks remain in place. The [push run for the merged-base tree at `816ae2cc`](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/43277475520) passed profiling, native packaging, deployment qualification and release. Its [development release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-43277475520-1-816ae2cc5b4b) contains installers for Linux x64/arm64, macOS arm64 and Windows x64.

The corresponding PR run failed its preflight because the merge from master had replaced the AOT report with PR127’s report. This change restores the AOT evidence, updates the comparison SHA and retains PR127’s evidence below. The replacement PR run is pending.

## Energy and power result

No physical energy runner or valid new calibrated joule observations are available. Energy stays null/unavailable. Static workspace reuse and removal of model/runtime dependencies are implementation properties, not measured energy savings. Previous bounded pilot timings do not establish the new source path's performance.

## Reproduction

Build the SDK with `SHORTHAND_BUILD_MLIR=ON` and the pinned real ONNX SDK. Run `tests/mlir_lowering/test_aot_execution.py --build <build> --sdk <sdk>` in the pinned Python environment, then repeat with `--sanitizers`. The environment must set `ORT_DISABLE_TELEMETRY=1` before process startup. Retain existing source, SemanticIR, ABI, sanitizer, compiler and installer gates.

To reproduce PACE, `physics_bench`, and EDMC correctness/dominance locally:

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Werror experiments/energy/veda/solver.cpp -lgmpxx -lgmp -o /tmp/veda-solver
VEDA_SOLVER=/tmp/veda-solver python3 -m unittest discover -s experiments/energy/pace -p "test_*.py" -v
VEDA_SOLVER=/tmp/veda-solver SHORTHAND_COMPILER="$PWD/build/short_hand" python3 -m unittest discover -s experiments/energy/physics_bench -p "test_*.py" -v
python3 experiments/energy/physics_bench/study.py /tmp/pace-sweep --compiler "$PWD/build/short_hand" --solver /tmp/veda-solver --passes 1 5 20 50 --repeats 5 --sweep
SHORTHAND_BIN="$PWD/build/short_hand" SHORTHAND_RUNTIME_LIB="$PWD/build/libshorthand_runtime.a" bash tests/language_comprehensive/run_comprehensive_suite.sh
SHORTHAND_BIN="$PWD/build/short_hand" SHORTHAND_RUNTIME_LIB="$PWD/build/libshorthand_runtime.a" python3 -m unittest tests/language_comprehensive/test_differential_fuzzer.py -v
```

## Historical PR127 evidence

Comparison base: `0169c4261615b5718aac4b5ad87d941f733fd093`

This PR changes only `IR_Generator.{h,cpp}`: interval-proved elision of array-bound, loop-step and constant-divisor checks, constant float-divisor handling (exact power-of-two reciprocals only), constant-global-array promotion, fused `printf`, a `getchar_unlocked` fast `read` path with an exact Clinger fast path and `strtod` fallback, and bit-exact unroll-and-jam of reduction loops without reassociation. Checks are removed only when statically proven unnecessary; SHD7001-SHD7004 are otherwise retained.

Local validation: build passes; ctest passes 21/23 (`mlir_dialect` needs LLVM/MLIR 18 and `ai_cpu_energy_qualification` needs `ONNXRUNTIME_ROOT`, both environmental on the authoring VM; the latter passes via `check_ai_energy_qualification.sh` with the SDK set). `check_semantic_differential.sh` passes on a freshly built binary, and native versus interpreter output is identical on valid `read` inputs. No timing or energy measurement was captured for this change, so no speedup, joules or energy-saving claim is made; hardware joules remain null.

## Historical PR126 evidence

This is the single consolidated implementation PR following the October 2026 proposal audit. It is a draft until all bounded implementation packages and exact-head qualification are complete. This checkpoint fixes C++ powercap counter wrap qualification: the maximum possible gap includes the complete ending read, matching the conservative Python sampler. It also adds deterministic delayed-read, hidden-wrap, power-bound, changed-domain and invalid-window regressions.

The existing session cache, PR123 borrowed input/output scratch and PR125 immutable capability are reused. Source tensors, bounded AOT integration, diagnostics and package qualification will be added in independently tested commits on this same PR. Lossy precision and broader operator/adaptive work remain conditional follow-ups. No unimplemented item is represented as complete.

Local validation: PASS `check_ai_energy_qualification.sh`: 65 native energy/planner/training assertions, 2,000 alternating workspace calls with 80 rollbacks, 38 qualification CLI cases, 28 application cases, 49 comparison-integrity cases and 13 benchmark-contract cases. This invocation used the host-only backend; it is not real ONNX or hardware energy evidence. Full exact-head CI and four native installer lanes are required before ready-for-review. The existing successful trusted-push development release workflow remains enabled.

### Persistent bounded training checkpoint

The fixed reference CNN now reuses per-sample gradient buffers and a bounded worker pool across all batches. Convolution and backward scratch use fixed-size arrays. Sample order, FP32 reduction, optimizer, RNG, data and public training configuration remain unchanged. Worker creation failure joins previously started threads; tasks finish before shutdown; exceptions are propagated at the batch boundary. This only qualifies the existing synthetic trainer.

The [local observations](benchmark_results/persistent-training-local.json) retain all 44 runs, compiler identity and the full bundle digest. Both seeds (42 and 7), both thread counts and both versions produced bit-identical final parameter hashes, loss and accuracy. Seed 42 reached 1.0 accuracy and final loss 0.016677837818861008. Timing uses separate executables without allocation instrumentation and includes data initialization, training, validation and worker teardown; it excludes destruction of the returned result. The source ablation links both trainer versions against identical common support code and the same host.

| Threads | Base C++ new calls | Candidate C++ new calls | Median paired candidate/base time |
|---|---:|---:|---:|
| 1 | 10,729 | 521 | 0.9198 |
| 2 | 11,241 | 527 | 0.8804 |

Allocation counts cover ordinary C++ `new`/`new[]` during the training call, not all malloc/aligned allocations or whole-process memory. A separately injected 64-byte allocation is detected as exactly one additional call in all four cells. Six balanced timing pairs per cell are descriptive shared-host observations; no general reduction claim is authorized.

Validation: the existing 65 numerical/energy/planner assertions and application gate pass. The worker test passes 402 batches with bounded construction, task exception recovery, partial construction cleanup, concurrent callers and idempotent shutdown. Two replay regression methods reject corrupted counts, quality, seed, time, parameters, omitted or modified source evidence and altered reports. The worker lifecycle test passes ASan/UBSan with leak detection disabled. Local LeakSanitizer cannot inspect `/proc`, so leak/race qualification remains mandatory in hosted CI. The runtime-profile job now captures and replays a fresh training comparison for each exact checkout, and its evidence index requires both the report and successful replay.

### Hosted training qualification

Revision `60cb216a1677ac8121d3818f4ed4d05b218db1b5` passed all 21 [push CI jobs](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/41181441139), [PR CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/41181444235), tooling and experiment-results. Compiler/conformance, numerical, TSan, ASan/LSan/UBSan, security, reproducibility, CTest, MLIR and all four native package lanes passed. This resolves the local leak/race limitation for that revision only.

The [hosted profile job](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/41181441139/job/124479493204) retained the training manifest SHA-256 `e15db39eb91fce050860d8e53d767e1e5d6157e78bc1bf55a8549af7afbb220d`. Median paired candidate/base time ratios were 0.9119855645129279 (one thread) and 0.574383764783079 (two threads), with parameter/loss/accuracy parity, injected allocation controls and successful replay. These are separate hosted observations, not replacements for the local table. Hardware joules remain unavailable/null.

The [development release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-41181441139-1-60cb216a1677) contains 37 assets, including Windows x64, Linux x64/arm64 and macOS arm64 installers. Its checks qualify the training checkpoint, not the following tensor changes.

### Source tensor implementation checkpoint

The [bounded source value contract](source_tensors.md) adds static FP32 initializers, checked flattened reads/stores and actual inference buffers across the interpreter, LLVM and MLIR backends. Declarations reset program-owned storage, preserve ordinary-array lookup and assignment evaluation order, and check execution readiness. A shared MLIR helper retains frozen-ABI status/count checks. Large tensor initialization uses memory operations instead of enormous aggregate stores. Model precision is canonicalized only for the new value path.

The new mandatory differential suite passes locally: 213 commands across interpreter, LLVM and MLIR, including both native optimization levels. It checks nonzero real ONNX output, aliasing, 65,536-element storage/inference, FP32 rounding, lifecycle and deterministic failures using LLVM/MLIR 18 and ONNX Runtime 1.30.0. Native package consumers now require the checked values `43.5 43.5` at both optimization levels. The existing source suite (213 commands), real runtime lowering, grammar matrix, parser robustness (31 cases/17 mutations), 100,000-parse lifetime check and semantic differential gate also pass locally.

Revision `57a4e5854de609ef862101f19e24f3172f804d27` passed [push CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42259258710), [PR CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42259265815), extended fuzzing, tooling and experiment-results. All four native package lanes passed. Its [development release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-42259258710-1-57a4e5854de6) contains 37 assets including Windows x64, Linux x64/arm64 and macOS arm64 installers. These checks qualify the source tensor checkpoint only. AOT integration and diagnostic evidence integration remain unfinished in this draft PR.

### Performance-event collector checkpoint

The [optional experiment collector](performance_event_diagnostics.md) records caller-thread user-space CPU cycles, instructions and generic cache misses with kernel IDs, enabled/running times and explicit unavailable reasons. Other threads are excluded. Counts remain raw and are never converted to joules. Native fault injection tests cover partial setup, every operation failure, short reads, changed IDs, scheduling, cleanup and thread ownership; ordinary builds exclude the collector. The native fault-injection and ordinary-build isolation tests pass locally with GCC 13.3, both normally and with ASan/UBSan. Leak detection was explicitly disabled because this environment cannot inspect `/proc`; hosted ASan/LSan/UBSan remains mandatory. The live local probe reports all three events unavailable (`open_failed`, errno 2), with null counts. Synthetic fixtures are not hardware measurements.

The generated-inference evidence now builds a separate PMU executable and captures empty, cold and warm boundaries for batches 1/16/32. The versioned bundle retains raw counts/scheduling/errors and source snapshots; its replay validates every record and keeps PMU executions out of latency and energy comparisons. CI requires the report and its lifecycle/isolation test marker; benchmark Markdown renders per-cell availability. Local validation passes seven PMU replay/corruption test methods, 17 existing generated-evidence methods, the CI index and Markdown tests, and a real ORT 1.30.0 diagnostic control with 64 checked warm calls plus cold/empty captures. This local control uses the direct ORT runner and is not an exact-head compiled-source benchmark. Hosted generated-source execution, sanitizers and final installer gates remain pending for this integration checkpoint.

### Hosted PMU integration qualification

Revision `7d35313705732aacc79b2f275a977b2bc2b93526` passed all 21 [push CI jobs](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42351362555), [PR CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42351365193), extended fuzzing, tooling and experiment-results. The [profile job](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42351362555/job/128340079147) passed the native collector ASan/LSan/UBSan contracts, generated-source diagnostic capture, strict replay and mandatory evidence index. Its [development release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-42351362555-1-7d3531370573) contains 37 assets and installers for Windows x64, Linux x64/arm64 and macOS arm64. These checks qualify that revision, not later importer code.

### Native AOT importer foundation

The [native bounded importer](native_aot_importer.md) reads an owned, size-limited ONNX snapshot without Python, a protobuf SDK or an ONNX SDK. It retains exact model identity and FP32 constants, reuses the existing dependency-envelope check, and distinguishes supported affine graphs from graphs requiring independent real-backend validation and rejected artifacts. It does not yet emit or execute source AOT kernels. The default runtime and frozen ABI are unchanged.

Local GCC 13.3 validation passes 60 snapshot cases, with dimensions and exact constant byte hashes checked against the pinned independent Python/ONNX oracle. Cases cover raw/float_data encoding, both bias orders, signed zero, subnormals, the 65,536-element and 16 MiB limits, ownership, malformed/unsafe data and valid/invalid unsupported operators. The same 60 cases pass locally under GCC ASan/UBSan with leak detection explicitly disabled because of the local `/proc` limitation. Hosted ASan/LSan/UBSan is mandatory. Exact-head hosted qualification, AOT source integration and activation/workspace execution remain pending.

### Native importer hosted qualification and AOT support

Importer revision `6582469f2ae7de0fcd194aebec05f1b733ec3031` passed all 21 [push CI jobs](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42375574100), [PR CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42375577880), extended fuzzing, tooling and experiment-results. Its [development release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-42375574100-1-6582469f2ae7) has 37 assets, including all four native platform installers.

The new [standalone AOT support](native_aot_execution.md) validates bounded aligned regions, disjoint workspace, finite input and transactional output, current CPU policy and the FP environment. Normal GCC and ASan/UBSan contract tests pass locally, including 1,000 allocation-free default-policy calls with a positive allocation control and 4,000 calls across four workers. Local leak detection was disabled. No generated source kernel or performance claim is qualified by these helper tests; compiler integration and exact-head hosted checks remain pending.

### PR126 install-gate repair

Support checkpoint `daca07e050641d64c8e5fcb5ecc03c9f6a17f78e` passed compiler/toolchain, MLIR sanitizers, security, reproducibility, the evidence profile and all four native package jobs. Both [push CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42402950232) and [PR CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/42402953927) failed `ubuntu-core`: the Prometheus install fixture enumerated build targets and omitted the newly installed `libshorthand_aot_support.a`. The aggregate gate therefore failed and release publication was skipped. The new native AOT support sanitizer test itself passed in the profile job; this is not an all-green checkpoint.

Prometheus, OTLP and production-packaging install fixtures now build the complete configured default target, removing the duplicated target inventories that caused the omission. Testing remains disabled only in these existing packaging configurations, as before. The production-packaging fixture additionally requires the installed AOT header/archive and compiles and runs a consumer linked to `ShortHand::aot_support`. All existing adapter, ABI and package checks remain mandatory. Shell syntax and whitespace validation pass locally; full installation and replacement hosted results are pending at this repair checkpoint. No latency or energy claim changes.

## Energy and power result

The new counter fixtures are synthetic correctness tests, not hardware measurements. The training observations do not authorize a general timing improvement, measured joules, energy saving, carbon reduction, GA or certification claim. Unavailable measurements retain null energy values.

## Reproduction

Run `bash scripts/check_ai_energy_qualification.sh`. Capture the training comparison with `python3 experiments/energy/training_runtime_delta.py --base 7ad856960a49a62b5a56197b348d8de3ea5f5ac8 --output training-evidence --cxx c++`, then run `python3 experiments/energy/test_training_runtime_delta.py --bundle training-evidence`. Its synthetic counter tests also exercise the bounded training and existing application qualification contracts. The real ONNX, sanitizers, compiler differential and native installer gates remain mandatory in CI. Each following implementation commit updates this report with its actual results and limitations.

## Historical PR125 evidence


Comparison base: `cb25d880e76f6017d960bba14783715e87a7ea24`

### PR125 implementation evidence

This PR implements the R2 [owned immutable model capability](immutable_model_capability.md) on merged PR124. It verifies and owns bounded self-contained ONNX bytes once, prepares one CPU session per successful binding and reuses it behind a versioned internal handle. All calls and reset share the facade mutex; failed replacements preserve the prior slot, and released/replaced/reset handles reject. Input borrowing, private output scratch, finite validation and current routing policy remain enforced. The public C ABI, mutable-path content revalidation and default source lowering are unchanged.

| Validation | Local result before hosted CI |
|---|---|
| Real ORT native immutable contracts | PASS: source ownership, digest validation, 25 envelope/graph negatives, failed replacement, 16 MiB boundary, bad I/O, aliasing, finite-output rollback and policy changes |
| Concurrent lifecycle | PASS: 2,000 calls across four workers during 32 resets/replacements; stale handles reject without output mutation |
| Existing mutable cache regressions | PASS: complete content replacement/preserved mtime, external weights, invalidation, recovery, argument matrix, overlap, size boundaries and concurrent reset |
| Frozen C ABI | PASS: exact 25 symbols and frozen C consumer |
| Evidence replay | PASS: 3 tests including nine corrupted-bundle variants and synthetic worker-thread trace parser controls; missing source snapshots reject even with a recomputed manifest digest. Synthetic traces are not measurements. |
| Native candidate receipts | PASS: three receipt-validation tests; omission of immutable lifecycle evidence rejects |
| Sanitizers | PASS: real runtime and contract driver with GCC ASan/UBSan. LeakSanitizer failed because local `/proc` inspection is blocked; the successful local rerun explicitly disabled leak detection. Hosted sanitizer execution remains mandatory. |
| Model file-read tracing | Unavailable locally: ptrace is denied. CI requires real all-thread traces, a mutable positive control and an injected-read control; no structural assertion substitutes for those traces. |
| Native installers and full compiler/security gates | Pending exact-head hosted CI at initial PR creation. The local feature-plan aggregate stops at the missing built compiler; it is not recorded as passing. Existing successful trusted-push development release publication remains enabled. |

### Local timing observations

The [committed pilot snapshot](benchmark_results/immutable-model-local.md) retains the table and manifest identity. On GCC 13.3 / ORT 1.30.0 / AMD EPYC 9V74, paired immutable/mutable median ratios were **0.6063 / 0.6066 / 0.1106** for 88 B / 64 KiB / 1 MiB snapshots. This compares internal native hosts with checked nonzero Identity outputs, six balanced pairs and 2,048 timed calls per process. The larger artifacts use doc-string padding to isolate byte-validation work. These are short shared-host observations, not neural-network quality results or a general language-performance claim.

The immutable candidate includes its facade lock and transactional checks. The mutable control uses the existing AIRuntime cache with complete model-byte validation and private scratch. Cold preparation/first-call times, all 36 latency samples and six separate energy executions are retained. This is a working-tree pilot based on the comparison base, not a claim that the local tree equals a published commit. Hosted CI captures fresh evidence for its exact checkout.

### Hosted implementation qualification

Implementation revision `4f187ac8732cb1fb9c6cb01f8095d18bdf75cf4b` passed all 21 [push CI jobs](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/40464209029), [PR CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/40464288027), tooling and experiment-results. Native ownership/lifecycle, hidden shared symbols, real-runtime sanitizers, compiler/toolchain, security, reproducibility and all four native package/installer gates passed. The sanitizer log contains successful immutable contracts and concurrency with leak detection enabled and no fallback warning; the pinned vendor ORT binary itself is not instrumented. The retained run-evidence index is complete with no missing items.

The [committed hosted snapshot](benchmark_results/immutable-model-hosted.md) records a real all-thread warm trace: immutable **0** model-I/O syscalls; mutable **16 opens / 32 reads**; injected-read control **16 opens / 16 reads** across 16 calls each. Uninstrumented paired median time ratios were **0.7162 / 0.6319 / 0.2122** for 88 B / 64 KiB / 1 MiB snapshots. These characterize the declared synthetic Identity boundary and do not establish general language performance or an energy reduction. All six separate hosted energy records are unavailable and retain null joules.

The [runtime artifact](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/40464209029/artifacts/12715379427) retains the raw traces, source, executable, commands and timings. Its immutable manifest SHA-256 is `bae61d7fcac6b707f5c8e266c5a8cbf4bc12ab88dd1f15b2032dd6566ef4b47e`. The stricter follow-up replay validator and all three regression methods, including nine corruption variants, successfully replay this downloaded bundle. The [development release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-40464209029-1-4f187ac8732c) contains 37 assets, including Windows x64, Linux x64/arm64 and macOS arm64 installers; its tag resolves to the tested implementation revision.

This supersedes the implementation's initial pending hosted status above. Subsequent commits tighten source-snapshot evidence validation and record these results without changing runtime code. Their own complete CI and release status will be linked in the PR; the implementation run is not presented as a test of a later commit.

## Energy and power result

All six local component-energy observations are unavailable (`amd_hwmon_socket_energy_unavailable`); measured joules and joules per verified call are null. Each separate child-process boundary includes setup, first call, eight warmups, 2,048 timed calls and teardown. No physical-system energy, calibrated estimate, power reduction, carbon benefit or energy amortization is claimed. All reduction/production claim flags remain false.

## Reproduction

Follow [the immutable capability contract and commands](immutable_model_capability.md#reproduction). The hosted runtime-profile job requires native contract/sanitizer markers, hidden-symbol validation and a replayed report with real trace verification. Installed archive and native installer checks execute the contract suite on Windows x64, Linux x64/arm64 and macOS arm64. The existing generated ShortHand head/base, AOT and real-application comparisons remain separate. Full raw evidence is retained for 90 days; final run, artifact and release links will be recorded in the PR.

## Historical PR124 final status

PR124 merged as the comparison base. Its final revision `29b3e44092f690ec93efd302bd0511535d369843` passed [push CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/39465977274), [PR CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/39465985522), security, tooling and experiment-results. The [runtime/AOT artifact](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/39465977274/artifacts/12286000514) and [development installer release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-39465977274-1-29b3e44092f6) completed. This supersedes the historical pending status below, which records its initial failed dependency-registration attempt.

Historical PR124 comparison base: `44af710d7bf280a931b3d218299e11baf27a345c`

### PR124 initial evidence

The base is merged PR123. The [Argon proposal review](argon_aot_energy_proposal_review.md) audits the supplied ideas and implements an opt-in static FP32 MatMul+Add CPU AOT experiment plus a validity fix for CI RAPL counter sampling. The experiment emits C++17 source and compares native arithmetic against prepared ORT BASIC/ALL using the same C++ host and checked nonzero inputs. It is not `.short`/MLIR AOT integration and does not alter default source compilation, runtime ABI, precision or model-path semantics.

RAPL readings now include the full read-window/scheduling gap when deciding whether wraps can be disambiguated. A small positive delta after a long interval is rejected instead of being accepted as a small energy reading. No calibration, measured energy saving or power reduction is implied by this correction.

| Validation | Local result before hosted CI |
|---|---|
| Bounded importer and native execution | PASS: 3 test methods with shape/opset/IR/encoding/external-data/unknown-field negatives; nonzero numerical oracle; aliasing, failure rollback and 100 concurrent-call cases |
| AOT vs real ORT 1.30.0 | PASS: all 54 latency samples and nine separately executed energy-boundary samples have checked outputs; batches 1/16/32, one thread |
| Hashed replay and corruption rejection | PASS: 5 tests; incomplete/duplicate/misordered/unhashed observations, artifact sizes, invalid energy/counts/times, incorrect digests and premature report publication rejected |
| CI energy collector regressions | PASS: 11 tests, including ambiguous/single wraps, counter range, power bound and delayed read windows; synthetic counters are not measurements |
| Run-evidence and Markdown replay | PASS: 4 tests; new AOT report and sanitizer success marker required |
| Action pinning/status hygiene and diff whitespace | PASS |
| Local sanitizer and full production-truth aggregate | Unavailable locally: LeakSanitizer cannot inspect `/proc`; full aggregate stops at missing `bison`. Hosted sanitizer/native/compiler gates remain mandatory, without skips added by this PR. |
| Windows/Linux/macOS installer lifecycle and release | Existing CI gates retained; exact-head hosted execution and release publication are pending at initial PR creation. |

### Initial hosted validation and dependency-policy correction

Implementation revision `2d952d4b6e2b5d62ab77d29ccf56ab72f7c49957` completed the [push CI run](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/39377992189) and [PR CI run](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/39378037843). All compiler/toolchain, CTest parity, MLIR, reproducibility, AOT/profile and four native installer jobs passed. The [hosted AOT/profile job](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/39377992189/job/118480359234) passed the importer/native suite with ASan/LSan/UBSan enabled, real AOT/ORT capture, all five replay tests and mandatory evidence validation. This resolves the local sanitizer-environment limitation for that revision.

The overall CI result failed because `experiments/aot/requirements-linux-x64-py312.txt` was missing from the repository-owned dependency registry; the security job stopped before its remaining scans. The aggregate gate therefore blocked release publication. This follow-up registers that manifest and records ONNX 1.23.2, ml_dtypes 0.5.4 (including its bundled Eigen MPL-2.0 notice) and typing_extensions 4.15.0 as hash-pinned build/test dependencies, not redistributed language-runtime components. The existing security checks remain mandatory; the follow-up revision needs its own complete CI run.

Retained exact-implementation evidence: [runtime profile artifact 12244735376](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/39377992189/artifacts/12244735376), including the complete AOT bundle. Native release candidate artifacts were produced for all four targets, but no release was published from the failed aggregate. Hosted benchmark values are not substituted for the separately identified local observations below.

### Local backend observations

The [committed local benchmark Markdown](benchmark_results/argon-aot-local.md) records the final dependency capture and the earlier diagnostic pilot, provenance, all ratio ranges and compilation costs. On the final local GCC 13.3/AMD EPYC 9V74 capture, paired AOT/BASIC median ratios were **0.2073 / 2.7507 / 3.8656** for batches 1/16/32; paired AOT/ALL ratios were **0.1852 / 2.9874 / 4.4223**. Lower is faster. Batch 1 favored AOT; batches 16 and 32 favored ORT. These are short shared-host observations with a checked-call boundary, not a statistical superiority claim. AOT performs additional internal transactional checks, and compilation cost is outside resident timing.

Manifest SHA-256: `96ae378688797fceb0a72348a059f38ca41fb7d4631f69de40bb8ccc0a97899a`. This identifies a working-tree capture based on the comparison base; it is not a claim that uncommitted source equals a published revision. CI produces fresh exact-checkout artifacts containing the full source diff, model/oracle/input bytes, generated source/object/binaries, commands, raw outputs, reports and digests. The final run/artifact links will be recorded in the PR after hosted checks finish; no hosted result is inferred from local tests.

### Energy and power result

All nine local AOT/ORT component-energy records are unavailable: `amd_hwmon_socket_energy_unavailable`. Measured joules and joules per verified vector are null. No dedicated meter, calibrated estimate, phase-energy attribution, power comparison, carbon reduction or energy break-even value is reported. The whole-child-process energy boundary includes setup, warmup, all verified calls and teardown; it is separate from resident latency and is not process-attributed even when CPU counters exist.

The RAPL power bound is an explicit conservative assumption, not a calibration. Counter integrity and valid comparisons still require domain coverage, reset handling, host activity, uncertainty and independent repeated measurements. `latency_claim_authorized`, `energy_claim_authorized` and production superiority claims remain false.

### Reproduction

Follow the locked dependency, native compiler, sanitizer, capture and replay commands in [the proposal review](argon_aot_energy_proposal_review.md#reproduction). `runtime-profile.yml` executes them against Clang 18/ORT 1.30.0 on every normal push and PR. The existing generated `.short` head/base comparison and native installer matrix continue independently. Replay is standard-library-only and requires the expected root digest; a digest is not a signature or measurement-authenticity proof. Hosted raw evidence uses the existing 90-day retention policy.

### Historical PR123 evidence

Previous comparison base: `72142acd9750fe32b1d0e1f70b8dd06e25ba7430`. The following results belong to the earlier borrowed-input/lazy-observation change, not the new AOT experiment.


#### Borrowed input and deferred bridge observations

The base is merged PR122. This PR implements the first bounded slice of the supplied post-PR122 proposal and records the corrected full sequence in [post_pr122_energy_implementation_plan.md](post_pr122_energy_implementation_plan.md). It removes the synchronous C bridge input-vector copy, introduces explicit read-only FP32 borrowing for ONNX prepared and path-based execution, and clears caller pointers on all exits. The owning adapter remains owning. Runtime-owned transactional output scratch, per-call model-content comparison, policy invalidation and the frozen public C ABI remain unchanged.

Request JSON and the bridge telemetry envelope are formatted on demand from owned snapshots. Registrations may change before observation without corrupting the previous call's evidence. Backend telemetry is still generated; this is not an allocation-free or fully zero-copy inference claim. The proposal's unchecked model-binding hook, metadata-only file validation, unproved LLVM pointer forwarding and hard-coded zero-allocation training assertions are not included.

| Validation | Observed result before hosted CI |
|---|---|
| Frozen public ABI v1 and real SDK execution bridge | PASS: exact 25-symbol manifest, frozen/current C consumers, successful ONNX execution and no-SDK failure behavior |
| GCC normal and phase-profiled runtime archives with verified ONNX Runtime 1.30.0 | PASS, strict warnings enabled |
| Real ONNX cache and ownership regression | PASS: mutable file replacement including preserved size/mtime, external weights, policy changes, reset/recovery, finite/capacity negatives, lifecycle concurrency, 65536/65537-element inputs and partial input/output overlap |
| Real phase-profile isolation and failure paths | PASS; ordinary runtime archive contains no diagnostic symbols |
| Borrowed input and observation snapshot regression | PASS: pointer identity, owning adapter compatibility, null/empty/wrong-count rejection, deferred registration snapshots, repeated query, observability/OTLP consistency, failure/reset clearing |
| Generated-evidence regression suite | PASS, 17 tests; observer/head/base matrices remain separate; missing, duplicate, unhashed, misordered and wrong-boundary samples rejected |
| Run-evidence and Markdown replay regressions | PASS, 4 tests |
| Hosted native packages, full regression matrix, sanitizers and same-runner performance | PASS on runtime revision `ca62eca1dc33635fffeaa74cf613e19a373e6cdf`: 21 push CI jobs and 20 applicable PR CI jobs; both evidence collections complete with no missing items. See the retained [two-run results](benchmark_results/pr123-runtime-observations.md). |

The compiled benchmark now retains an additional ABBA head/base series for b1-t1, b16-t1 and b32-t1 with all four JSON exporters consumed on every timed call. Its results appear separately in `GENERATED.md` and `report.json`; no observer measurements are mixed with inference-only or direct-ORT timings. The original diagnostic phase and component-energy boundaries remain separate. Existing `ci.yml` runs the evidence workflow on every push and PR; the extra experiment workflow now also reacts to compiler, MLIR and benchmark changes.

#### Verified hosted observations and installers

The [committed result snapshot](benchmark_results/pr123-runtime-observations.md) records both hosted runs for runtime revision `ca62eca1dc33635fffeaa74cf613e19a373e6cdf` against the exact merged PR122 base. Compiled head/base mean-time ratios were 0.8643–0.8946 on the Intel push runner and 0.9091–0.9146 on the AMD PR runner. Consuming every JSON exporter on every timed call gave much smaller differences (ratios 0.9651–0.9948 across the two runs). The resident real-digit control had mixed small changes, and every cell's paired range crossed 1. Direct prepared ORT remained faster. These are descriptive observations from shared runners, not confidence-bound or language-wide performance claims.

The [development release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-39146759972-1-ca62eca1dc33) published all 37 assets, including native Windows x64, Linux x64/ARM64 and macOS ARM64 installers. Its tag resolves to the tested runtime revision. The successful publisher verifies all four native lifecycle receipts and downloads the complete uploaded asset set for SHA-256 comparison before publication. Installers remain unsigned development candidates with the existing platform opt-in and production restrictions.

### Energy and power result

Both hosted capability probes found no readable CPU package/socket energy counters and no matching E2/E3 calibration/model inputs. The highest available energy evidence class is null, physical system energy was not measured, and no joule saving or lower-power claim is supported. Removing a copy and deferring serialization are engineering changes, not physical-energy measurements; latency is not converted to joules. No dedicated metered runner is assumed. Comparative energy, lowest-carbon, production-scope and certification flags remain false.

The attached predictions of 1.05–1.15x overhead and 35–70% energy savings are unverified and are not reported as results. Historical PR117 ratios below are not a current PR122 baseline. See the new plan for same-artifact controls, calibration limits, quality constraints, independent confirmation, uncertainty and scoped claim wording.

### Reproduction

Use `.github/workflows/runtime-profile.yml` for the complete compiler/normal/profiled SDK builds and exact-base comparison. Run `bash scripts/check_runtime_ai_bridge_link_build.sh`, then set `ONNXRUNTIME_ROOT` to the verified SDK for `bash scripts/check_runtime_ai_bridge_execution_path.sh`. Run `tests/ai_application/test_compiled_cache.py BUILD SDK` and `tests/ai_application/test_runtime_phase_profile.py BUILD SDK` with the matching `CXX`. Run `python3 experiments/energy/test_generated_infer_evidence.py`, `test_ci_run_evidence.py` and `test_render_benchmark_markdown.py` from their full repository paths. `generated_infer_evidence.py --build BUILD --base-build BASE_BUILD --sdk SDK --head-sha SHA --base-sha BASE --output OUTPUT` captures both observation frequencies automatically; replay using the retained `manifest.sha256`. ASan/UBSan and TSan plus all four archive/installer lifecycle gates remain mandatory in CI.

### Completed PR122 release baseline

PR122 head `6923c7f378b36fff7fe59d702bba58fd19228acb` passed all 21 [push CI jobs](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38566168461), all 20 applicable [PR CI jobs](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38566174171), and [tooling](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38566173888). The [public development release](https://github.com/amarbanerjee23/ShortHand_Compiler/releases/tag/build-38566168461-1-6923c7f378b3) includes 37 verified assets and native Windows x64, Linux x64/ARM64 and macOS ARM64 installers. Its tag and target revision were verified after publication. This closes the then-pending PR122 entries preserved historically below; it does not qualify the new runtime changes.

Comparison base: `30bfee63809307c48b2de20ddb10d9c16666730d`

### Historical PR122 evidence

#### Native compilation and installable build releases

The base is merged PR121. Its final PR and push CI matrices and merged-master run [38069633969](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38069633969) passed all 20 mandatory jobs. This PR adds native MLIR compilation in all four package lanes, target-specific metadata and diagnostic ABI handling, real compiled source inference at O0/O2, installer lifecycle qualification, and automatic development prereleases after a successful complete push CI run.

| Validation | Current evidence |
| --- | --- |
| Candidate receipt negative controls | Local pass: missing/native/revision/dirty/hash/production-claim mutations |
| Installer receipt negative controls | Local pass for all four platforms: byte tampering, stale revision, missing uninstall checks and unsafe paths rejected |
| Build publication policy | Local pass: PR, PR-target, workflow-run, fork, tag and malformed identities rejected; reruns have distinct tags |
| Initial hosted push run | Four toolchain lanes and macOS SDK lifecycle passed; new fixture required a leading declaration, and Windows LLVM definitions required argument splitting; both corrected |
| Hosted revision `86c5be1` | Push and PR matrices each passed 17 jobs; Linux x64/ARM64 and macOS installers completed their full native lifecycle. Windows exposed MLIR 22 GEP/entry-block API changes; compatibility added. Aggregate correctly failed and no release was published |
| Revision `af5dfa1` native follow-up | Linux/macOS installers and both Linux MLIR regression lanes pass. Windows still fails before packaging; connector log retrieval returned transport errors, so its full compiler log is now preserved as a downloadable diagnostic artifact |
| Revision `5890c3d` Windows diagnostic | [Push run 38344446298](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38344446298) passed 17 jobs. Preserved log artifact `11787839500` confirms compilation passes; GNU ld fails in `libMLIRLLVMDialect.a` with unresolved symbols and COFF relocation overflows. Windows Clang MLIR targets now propagate `-fuse-ld=lld`, matching MSYS2's MLIR linker choice; hosted verification of this correction is pending |
| Revision `cd7902d` Windows archive | [Push run 38510447930](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38510447930/job/115677481822) confirms LLD resolves the link failure. The installed Windows archive passes all five CTest consumers, typed source O0/O2, production refusal, missing-model checks and the numeric interpreter check. NSIS builds the installer but rejects the MSYS2-style forward-slash destination; normalize installer/uninstaller CLI and script paths to Windows backslashes. A local regression covers spaces and both unquoted override forms; native lifecycle verification remains pending |
| Revision `0ceda2a` NSIS follow-up | [PR run 38511217850](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38511217850/job/115680183271) again passes the Windows archive suite but exposes MSYS2 Python 3.14's patched `ntpath.sep`: even `PureWindowsPath` prints forward slashes. The final NSIS boundary now explicitly replaces them; a local reproducer and regression simulate this behavior, and the regression also runs under native Windows Python before compilation |
| Revision `46024c0` native preflight | [Push run 38512222972](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38512222972) and [PR run 38512226789](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38512226789) each pass 17 jobs. The Windows NSIS command regression passes; installer receipt fixtures expose a separate `scandir`/constructed-Path spelling mismatch in MSYS2 Python 3.14. Candidate verification now compares exact entry names and retains count/hash validation; regressions cover equivalent parent spelling and extra-installer rejection. Native lifecycle and publication remain pending |
| Final native Windows and complete matrix | Required hosted gates; awaiting updated revision results |
| Release upload/download integrity | Local injected upload-error and downloaded-byte corruption tests pass: draft rollback occurs and publication is blocked. Actual publication remains pending |

The compiled source test uses zero-initialized typed tensors; separate interpreter and C ABI tests verify exact numeric output 42. Arbitrary typed tensor input values remain an API capability, not new source syntax. No platform is added to the default production allowlist.

### Energy and power result

This change adds packaging and qualification, not a claimed runtime speedup. The unchanged mandatory runtime-profile workflow continues collecting latency, allocation and modeled energy evidence on each push. No new measured joules/task or lower-power claim is made. Prior benchmark results below retain their original revision scope.

### Reproduction

Run `python3 tests/packaging/test_cpu_release_candidates.py`, `python3 tests/packaging/test_build_releases.py` and `bash scripts/check_signed_release_contract.sh`. Native end-to-end reproduction is `.github/workflows/cpu-packages.yml`; it runs `check_installed_cpu_package.py` against each archive, then `build_native_installer.py` against the actual native installer. Each successful lifecycle receipt binds installer/archive bytes to the exact tested revision.

### Previous PR121 evidence (historical comparison base `813c899c10f016785f5c2280aaaaedfeced78f3d`)

#### CPU release packaging

This change follows merged PR120 and repairs the release distribution path. The current comparison base is its master merge above; the first hosted run used the earlier stacked PR120 head. CMake now installs both primary CLIs, packages the enabled ONNX Runtime dependency with its license notices, and exports a relocatable ONNX CMake target. A single reusable workflow builds CPU archives for Linux x64, Linux ARM64, Windows x64 and macOS ARM64 for both normal CI and releases. The mandatory CI aggregate includes every native package job.

The archive is extracted into a path containing spaces. The original SDK and build directories are temporarily hidden, other ONNX-containing loader paths are removed, and installed static/shared C ABI consumers must produce exact identity outputs for 42, -7.25, 0 and 1024.5. They also check warm route reuse, nonfinite-input rollback and reset. The installed interpreter must execute the real model and return 42; a core ShortHand source is compiled, linked and run separately. Removing the bundled ONNX library must make a fresh consumer configuration fail. Native receipts bind the archive SHA-256, platform, source revision, clean tracked source state, SDK version and required checks. Outside Linux x64, the probes first require default production-policy rejection, then exercise real inference through the existing explicit experimental override and record `experimental_native_candidate`. The current production support scope stays unchanged.

Release artifact names use `release-bundle-*`, excluding `release-closeout-policy`. Candidate verification requires all four exact platforms and their matching receipts; missing platforms, wrong OS/architecture, stale revisions, skipped checks and altered archives are rejected. Publication repeats this verification before signing.

| Validation | Result |
| --- | --- |
| Local Release build, LLVM 18 / ONNX Runtime 1.30.0 | PASS on the development working tree |
| Relocated Linux x64 archive: installed CLIs, static/shared CPU outputs, core compilation, interpreter inference, missing-library negative | PASS locally; original build/SDK paths hidden |
| Candidate selection and receipt negative controls | PASS: policy report excluded; missing/unexpected platform, missing receipt, stale revision, wrong OS/architecture, dirty source, missing check and tampered digest rejected |
| Signed-release contract and existing closeout regression matrix | PASS locally, including 54 inherited closeout cases |
| CI status hygiene and platform contract guard | PASS locally |
| Native Linux x64 / macOS ARM64 / Linux ARM64 archive execution | PASS on head `dbd84bcfb507927cee865100120ed934f52d6384`, CI run 37808859561; macOS and ARM64 retain explicit experimental scope |
| Native Windows x64 archive execution | PASS on `a7fa4cfeb46dd31ac90736c23c41d03f19d956fb`, including app-local DLL identity, both consumers, interpreter and missing-runtime negative; combined receipt acceptance still requires the checkout correction below |
| Full compiled tensor source path on Windows/macOS | Separate release blocker; this PR tests interpreted ONNX execution and native runtime consumers, not unqualified MLIR portability |

The local build is a development tree based on the SHA above; its receipt is not a clean committed release qualification. Hosted results must be retained before marking the package PR ready. This change makes no latency, power, energy or GA claim. Full operational release qualification and source-to-native AI parity remain required as described in [cpu_release_packages.md](cpu_release_packages.md).

### PR121 first hosted run and fixes

[CI run 37761804858](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37761804858), on initial head `9aa4e03b3f58fe60fb1fc45e12f743a776dceb4f`, caught these integration issues:

| Failure | Root cause and correction |
| --- | --- |
| Evidence workflow | The required `Current PR evidence` heading was renamed. Restore the contracted heading; retain all required report sections. |
| Linux x64 archive | Ubuntu's LLVM 18 installation exposes `llc-18`; the consumer searched only for `llc`. Resolve the versioned binary first. |
| Windows archive | The MSYS2 shell did not expose Git, needed for provenance. Install Git explicitly with the package-job dependencies. |
| macOS/ARM64 inference | The production allowlist intentionally rejects non-Linux-x64 hosts. Test default rejection, then use the existing explicit experimental mode to collect native output evidence. Record the mode and require truthful telemetry; do not change the allowlist. |
| Enterprise OTLP/Prometheus and runtime-package installation tests | These three tests built only the previous installed targets. Build both newly installed CLIs before the complete install operation; the third case was found by auditing all `cmake --install` call sites. |
| CTest Makefile AI gate | A source assertion expected the former absolute ONNX link directory. Update it to the relocatable imported-target wiring, backed by the actual archive execution tests. |

The ordinary Windows/macOS/ARM64 compiler jobs, toolchain matrix, reproducibility, security and both MLIR lanes passed on that first head.

### PR121 second hosted run and fixes

[CI run 37808859561](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37808859561), on head `dbd84bcfb507927cee865100120ed934f52d6384`, passed the native Linux x64, Linux ARM64 and macOS ARM64 archive jobs. These jobs executed the installed interpreter, static/shared CPU consumers, compiled core source and missing-runtime negative from the relocated archives. The production guard passed before experimental inference on macOS/ARM64. Ordinary platform jobs, all four toolchain lanes, security, reproducibility, CTest parity, both MLIR lanes and latency/energy evidence also passed. Tooling and experiment-results workflows passed.

Two remaining failures are corrected in this revision:

- Windows built and staged the archive, but native CMake emitted a drive-letter checksum path that could not match the MSYS2 prefix removed by `sed`. Generate checksum entries from basenames and write LF endings explicitly. A regression fixture reproduces native Windows path and CRLF formatting; it fails with the previous producer and passes with the correction, while the archive-tamper and unsigned-publication negatives remain enforced.
- Ubuntu CTest passed 22 of 23 tests; `runtime_production_packaging` still omitted the newly installed CLIs from its partial build. Add both targets, matching the two adapter fixtures fixed earlier.

Windows execution, all-four candidate aggregation and the complete amended CI result remain pending. The archive scope does not include a minimal end-user Windows image rehearsal or full typed source-to-native AI parity.

#### Windows runtime selection follow-up

On `bf65dffd5aa5d657eec996d8b915f9b18e0d596b`, [Windows job 113731439956](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37903540967/job/113731439956) passed archive verification, installed CLI execution, consumer compilation and default production refusal. Both inference consumers then loaded the machine's ONNX 1.17.1 instead of the bundled 1.30.0 and failed with an API-version mismatch. PATH priority cannot override the Windows system-directory search order.

Consumers now stage the imported runtime DLLs beside their executables using CMake's runtime dependency list. Qualification checks the deployed ONNX hash against the extracted bundle and verifies the loaded module is app-local before inference. The package documentation includes the same deployment requirement and a CMake example. Native Windows verification remains required; no inference pass is inferred from compilation alone. macOS and Linux ARM64 archive execution passed on `bf65dff`.

#### Native package results and Windows receipt correction

Head `a7fa4cfeb46dd31ac90736c23c41d03f19d956fb` passed all four native archive jobs in [PR CI 37904344364](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37904344364) and [push CI 37904337310](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37904337310). Windows executed four exact outputs through both C ABI consumers, verified the loaded app-local ONNX DLL, checked default production refusal, executed the compiled core source and interpreter inference, and passed the missing-runtime negative. All 18 primary PR CI jobs passed, including Ubuntu core, CTest parity, both MLIR lanes, security, reproducibility and latency/energy evidence. Only candidate receipt aggregation and its dependent aggregate failed.

The retained [Windows archive receipt](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37904337310/artifacts/11603534143) has matching source revision, native architecture, ONNX version and archive digest, but `source_dirty:true`. Its installed source header and documentation contain CRLF and match the committed LF bytes after normalization. Windows Git performed the checkout using its automatic conversion policy; the later MSYS2 Git status used a different default. The workflow now disables automatic conversion before checkout and records that policy locally for both Git installations. Qualification checks the tracked source before and after execution and fails with changed paths instead of emitting a misleading pass receipt. A regression reproduces the CRLF mismatch and verifies that actual staged and unstaged edits are still rejected; untracked build output remains excluded.

The clean-source requirement and aggregate acceptance rules are unchanged. The corrected candidate receipts and final CI result still require hosted verification on the next revision. Native Windows/macOS experiments do not promote the production allowlist or establish full typed source-to-native AI parity.

#### Windows toolchain pin and deterministic cache recovery

Head `94b2e5ec19544d65a1882252189c2af0a65f5eef` passed the three non-Windows native archive jobs and every other primary PR job in [PR CI 38030955404](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38030955404). Both Windows lanes stopped at the existing LLVM-major guard because the rolling MSYS2 repository had advanced to 23.1.3-1. The clean Windows source receipt therefore remains unverified on that head. Both workflows now acquire the six matching Clang/LLVM 22.1.8-3 packages from official MSYS2 archive URLs, check committed SHA-256 hashes and upstream detached signatures, and install them in one transaction. The LLVM 22 requirement is unchanged; other prerequisites still follow their configured repositories.

[Push CI 38030953576](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38030953576) also exposed a scheduling assumption in the cache lifecycle test: all 4,000 worker calls could legitimately encounter a reset/registration gap, violating its unconditional requirement for at least one successful racing call. The PR invocation passed. The corrected test keeps 3,996 calls racing 64 resets, then requires each of the four workers to produce the exact final model output after registration completes. Reset-task exceptions reach waiting workers, and unexpected statuses, output mutation, torn results and post-reset cache recovery remain checked. This changes the test synchronization, not runtime behavior.

Local validation used the actual Linux x64 runtime archive from `a7fa4cf` and ONNX Runtime 1.30.0 with the amended C++ harness, compiled by GCC 13.3. Four retained complete runs passed the full cache boundary/lifecycle suite. The normal-scheduling run recorded 3,499 successes and 501 registration-gap rejections; three single-CPU runs recorded 4,000/0, 1,153/2,847 and 2,473/1,527. Each completed 4,000 calls and 64 resets. These are correctness counts, not latency measurements. Hosted sanitizer execution on the amended head remains required.

The signed-release contract, all 54 inherited closeout cases, platform contract, CI status hygiene, shell syntax and whitespace checks pass locally. All six pinned MSYS2 archive hashes and signatures verify locally against the upstream MSYS2 keyring; installation and native execution still require Windows CI. Final candidate aggregation and the mandatory CI aggregate remain pending on the amended head.

The first pinned-toolchain invocation on `70aee8f2c07583db3b144db0f38f4daddd85467d`, [push CI 38065501834](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/38065501834), exposed two installer integration issues. The ordinary Windows checkout converted the checksum manifest to CRLF, so its strict filename parser rejected the first entry. Explicit LF Git attributes now cover the installer and manifest. The CPU lane preserved LF and verified the first archive hash, but the hosted image's `pacman-key` helper rejected the command because of its keyring permission checks. Signature verification now runs inside the existing package-manager transaction, using a temporary configuration that explicitly requires trusted signatures for every local archive. The configuration must contain `LocalFileSigLevel = Required TrustedOnly` before installation proceeds; the global runner configuration and keyring remain unchanged. Download and hash checks still run for all six archives before installation. A local Git checkout regression with `core.autocrlf=true` confirms byte-identical installer/manifest files and successful parsing of all six entries. The amended cache harness passed the hosted application-boundary and prepared-cache sanitizer steps in the same push run; the complete profiling job was still in progress when this evidence was recorded. Native Windows verification of this correction remains pending.

### Energy and power result

Packaging and explicit experimental execution establish no energy or latency improvement. Physical energy and GA claims remain blocked by the existing evidence policies.

### Reproduction

Run `python3 tests/packaging/test_cpu_release_candidates.py`, `bash tests/ai_runtime/test_onnxruntime_backend_source.sh` and `bash scripts/check_signed_release_contract.sh`. Build/install the enabled CPU runtime with the pinned SDK, then run `scripts/prepare_release_bundle.sh` and `python3 scripts/check_installed_cpu_package.py ARCHIVE PLATFORM --sdk SDK --build BUILD --report REPORT`. `.github/workflows/cpu-packages.yml` contains the exact native OS commands and invokes the same archive verifier for CI and release candidates. Experimental-mode receipts must never be treated as production support promotion.

### Verified PR120 hosted results

PR120 head `69bc10e7084036986d099d3111d374a703898287` passed [CI](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37726222619), [tooling](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37726222201) and [extended fuzz/sanitizers](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37726222063). Seed 56 completed 1,129,345 parser, 635,611 module, 1,208,787 semantic and 1,188,143 lowering inputs, 181 seconds per stage. ASan/LSan/UBSan and mandatory runtime/training ThreadSanitizer passed. These hosted results close the local LeakSanitizer limitation recorded historically below.

Comparison base: `3417f8ed261c32aa59f09080cc4d325b316edc0e`

### Historical PR120 parser lifetime evidence

This PR addresses the post-PR119 audit's parser memory blocker. Parser allocations previously survived until process exit, including nodes from failed parses. The CLI now owns one `ParseSession` for its full module graph, while every fuzz input has its own session. Session destruction releases AST allocations, scanner tokens and source ranges; nested temporary parses preserve outer graphs and roots.

The public-release implementation sequence is recorded in [public_release_implementation_plan.md](public_release_implementation_plan.md). The requested CPU target scope includes Windows x64 and macOS ARM64 in addition to Linux x64. Native ONNX execution from installed packages is required in the packaging PR before expanding qualification claims.

Local validation on the working tree based on the exact merge above:

| Check | Observed result |
| --- | --- |
| Clang 18 Release CMake build with LLVM/MLIR 18 and ONNX Runtime 1.30.0 | PASS |
| Parser lifetime: 25,000 sessions / 100,000 valid and malformed parses | PASS; zero live parser allocations, scanner strings and source ranges after every session; nested module/function-name retention checked |
| Lifetime regression RSS, uninstrumented Linux | 1,556 KiB initial / 1,944 KiB peak; a repeat in the robustness gate peaked at 1,968 KiB |
| Earlier audited parser probe, 100,000 simple valid parses | 1,556 KiB initial / 243,444 KiB peak; this older workload differs from the new mixed regression and is not a paired performance comparison |
| Module resolution, deterministic locks and multi-file code generation | PASS |
| Interpreter/LLVM/native semantic differential execution | PASS |
| Function, scope, control-flow, deterministic-error and cleanup gate | PASS |
| Exact source diagnostic ranges and stable codes | PASS |
| Parser malformed-input/resource-bound matrix plus lifetime gate | PASS |
| Local ASan/LSan/UBSan lifetime attempt | BLOCKED by runner: LeakSanitizer cannot open `/proc/99/task`; mandatory leak detection was not disabled. The script failed before entering the extended random campaigns. |
| Hosted mandatory CI and seed-56 extended fuzz | Pending on the final PR revision; no hosted pass is claimed here. |

The extended workflow now runs on parser/AST/harness PR changes as well as nightly. PR runs use the formerly failing seed 56, four stages of 180 seconds each, the unchanged 2,048 MiB RSS limit and mandatory leak/undefined-behavior checks. Its deterministic lifetime regression runs under the same instrumentation. Full diagnostics remain retained as artifacts while console output is bounded. Fuzzing grows a temporary copy of the checked-in seeds.

### Energy and power result

This is a correctness and bounded-lifetime fix. RSS observations do not establish lower energy, power or end-to-end inference latency. No new physical-energy or production-readiness claim is made.

### Reproduction

Build the compiler with the normal CMake configuration, then run `bash scripts/check_parser_robustness.sh`, `bash scripts/check_module_resolution.sh`, `bash scripts/check_semantic_differential.sh`, `bash scripts/check_functions_control_error_semantics.sh` and `bash tests/diagnostics/test_source_diagnostics.sh`. Set `SHORTHAND_BIN` and `SHORTHAND_RUNTIME_LIB` to the built outputs when using an out-of-tree build. The standalone lifetime test is `bash scripts/check_parser_lifetime.sh`.

On a runner supporting LeakSanitizer process inspection, execute `SHORTHAND_FUZZ_SEED=56 SHORTHAND_FUZZ_MAX_TOTAL_TIME=180 SHORTHAND_FUZZ_RUNS=0 bash scripts/check_fuzz_sanitizers.sh`. Preserve `/tmp/shorthand_fuzz_*.out`, build logs and crash artifacts. Hosted PR and extended-fuzz runs retain these automatically. The comparison base is the merged PR119 SHA above.

### Historical PR119 implementation

PR119 comparison base: `9ef794f172423cebb6a83bfa75c06368da04ec72`.

GitHub PR119 implements the first optimization selected from PR118's measured phase attribution. The production runtime now caches the expensive hardware inventory and route behind a cheap hardware-generation token and a separate environment-policy signature. Repeated calls for the same model therefore reuse the qualified route; a changed policy invalidates routing immediately, and a changed hardware-generation token forces a fresh full probe. The model-content safety boundary is intentionally unchanged: self-contained cached ONNX models are still reread and byte-compared on every request, including replacements with preserved timestamps.

The compiled C bridge now calls `AIRuntime::inferCachedInto` with runtime-owned transactional output scratch. The ONNX prepared session binds that destination directly while retaining public finite/shape/dtype checks. Caller output is copied only after successful backend and output validation. Generic/oversized/external-data fallback paths preserve their prior semantics. Routine per-inference `stderr` formatting is disabled by default and can be restored with `SHORTHAND_RUNTIME_INFER_LOG=1`; structured runtime telemetry and counters remain available.

New/expanded regression coverage requires:
- one full hardware probe across repeated stable-route calls and a second probe after an injected generation change;
- a warm prepared call reporting `route_cache_hit=true`, `hardware_probes=1`, and `preallocated_output=true`;
- unchanged exact-content replacement detection, policy deny/recover, reset, external-weight, finite/capacity, lifecycle/concurrency and rollback tests;
- phase instrumentation on the new preallocated ORT path so optimized execution cannot disappear from diagnostic evidence;
- source guards requiring the preallocated compiled bridge path.

Hosted CI and same-run head/base measurements are pending for the final PR revision. No latency, power or energy reduction is claimed before those retained results exist.

### Energy and power result

No physical energy result is asserted by this source change. CI must continue to report the highest valid E1/E2/E3 class or explicit unavailability. A routing-cache or latency improvement is not converted into joules. Lower-energy or lower-power language remains blocked unless the existing comparison policy produces a supported result at equal quality and boundary.

### Reproduction

The required runtime-profile workflow builds the ordinary and diagnostic runtime archives with the pinned ONNX Runtime SDK, runs the extended compiled cache and hardware-routing tests, executes the generated three-cell comparison, replays phase/evidence bundles, and retains the generated Markdown/raw artifacts. The comparison base for this PR is the merged PR118 commit above. The final tested head SHA and hosted artifact links will be appended after required CI executes.

This report records the testing expansion and retained benchmark evidence for the prepared-runtime work. The historical PR115 and PR116 measurements use different comparison baselines. Their ratios must not be treated as repeats of the same experiment. The initial implementation is from [PR115](https://github.com/amarbanerjee23/ShortHand_Compiler/pull/115), with the testing/reporting expansion in [PR116](https://github.com/amarbanerjee23/ShortHand_Compiler/pull/116).

### Historical PR118 phase-attribution evidence

Comparison base: `6d12270c11bec28159fb38dca4e825c7dd7e2f8a`

This slice adds diagnostic attribution and a stronger explicit ORT control. It does not yet introduce a new performance optimization or establish an energy saving. The next optimization must follow the measured bottleneck.

The optional `shorthand_runtime_profiled` static archive records exclusive phases of the actual compiled `.short` entry: registration, facade lock acquisition, bridge validation and input copying, policy refresh, hardware probing/routing, complete model reread/comparison, preparation, backend work/ORT execution, output copying, runtime telemetry, bridge telemetry/logging, independent output verification and entry residual. It is a separate, non-installed target enabled with `SHORTHAND_BUILD_RUNTIME_PHASE_PROFILE=ON`. Normal targets preprocess the hooks away; the native isolation test checks that the ordinary runtime archive contains no diagnostic symbols. The public 25-symbol C ABI is unchanged.

CI captures 64 numerically verified warm calls per compiled cell (b1, b16, b32). Every raw phase partition must sum exactly to its instrumented total, contain the expected registration/inference/verification visits, and show no warm session preparation. Clock-pair calibration and clock-read counts are retained. Clock overhead is included, never subtracted. Diagnostic timings are excluded from latency ratios and metering runs.

The uninstrumented comparison retains ORT BASIC and adds separately named `direct_all` with `ORT_ENABLE_ALL`. Both use the same FP32 model and pinned SDK, one intra/inter thread, sequential execution, spinning disabled, prepared sessions and preallocated buffers, with identical independent output verification. ALL is one tuning candidate, not proof of globally optimal ORT tuning. Head/base still compare the same generated object linked to the exact two runtime revisions. The direct boundary omits ShortHand registration, routing, model rereads and telemetry; the report labels that difference. ORT documents these optimization levels and threading controls in its [graph optimization](https://onnxruntime.ai/docs/performance/model-optimizations/graph-optimizations.html) and [thread management](https://onnxruntime.ai/docs/performance/tune-performance/threading.html) documentation; their effects on this workload are measured, not assumed.

| Validation | Result before hosted CI |
|---|---|
| Real SDK native runtime and diagnostic archive | Built locally with Clang 18 / ORT 1.30.0 |
| Diagnostic execution | Passed cold/warm/reset, NaN rollback, deny/recover policy, 64 calls across two threads, nested-capture rejection and exception unwinding |
| Production isolation | Passed: no `runtime_profile` symbols in the ordinary static archive |
| Python evidence regression discovery | 57 tests passed locally, including mislabeled tuning, profile contamination, incomplete phases, incorrect partitions and tampered bundles |
| Compiled capture and replay | Passed three cells, 16 uninstrumented blocks per runner/cell plus 64 separate diagnostic calls/cell; local head/base comparison not run |
| Frozen ABI and thread-safety gate | Passed: 25 public symbols, consumer execution and serialized-state test |
| Hosted latency/energy comparison | Pending first run for this source revision; no new reduction claim |

All previous cache, sanitizer, application correctness and required CI gates remain. The evidence index now also requires the diagnostic execution/isolation log and replayed phase report. Every PR continues to include this committed document; each CI run additionally retains generated `BENCHMARKS.md`, `GENERATED.md`, raw profiles, settings, commands, sources, executable hashes and output-verification results.

Local diagnostic smoke capture (uncommitted development build, not a head/base claim) found hardware probing plus routing accounted for 47.3–60.0% of instrumented time; ORT execution accounted for 5.9–9.2%. This suggests investigating redundant discovery and route/telemetry construction while preserving request-time policy and device qualification. It does not justify skipping those checks. Local ALL/BASIC latency ratios were 1.1777, 0.9907 and 1.0405 for batches 1, 16 and 32: no consistent benefit. All nine separate local energy runs reported `amd_hwmon_socket_energy_unavailable`, with joules and watts `null`. Hosted observations below will be the citable result for a committed source revision.

### Historical PR117 implementation and evidence

Comparison base: `a5a3e020943ef2f9005b6a44f4c8024a8b58ef25`

This follow-up reuses the C bridge's runtime/backend registry and a single parsed declaration descriptor. The descriptor key includes model, input and output names; changed registrations and reset invalidate it. Environment policy is refreshed and hardware routing is still evaluated on every call. The prepared cache reuses its model-comparison storage but still reads and compares every model byte, including replacements with unchanged timestamps. Two bounded model buffers retain up to 32 MiB; reset releases them. This trades retained scratch memory for avoiding repeated comparison-buffer allocation and initialization.

The public C ABI, finite checks, output ownership and failure rollback remain intact. This slice does not implement borrowed tensor pointers or bind ONNX outputs directly into the caller's buffer. Such binding would require a transactional runtime-owned workspace to preserve the current failure guarantee.

| Validation | Current result |
|---|---|
| Python energy/evidence regression discovery | 54 tests passed locally |
| Committed-report CI contract | 6 tests passed locally: committed update, missing/worktree-only report, stale base, symlink, truncated report and invalid revision |
| Native runtime and qualification build | Passed locally with Clang 18 and the real ORT SDK |
| Real ONNX application | 42 boundary cases passed locally; all 1,797 real dataset rows checked (`live_onnx=1`) |
| Extended native cache and sanitizer tests | Passed locally: all cache boundaries, registration/policy regressions, lifecycle and workspace checks; ASan/UBSan passed. Local LSan could not inspect `/proc` and the script explicitly reran with leak detection disabled; hosted LSan remains required when supported |
| Same-run head/base and direct C++/ORT measurements | Captured in both hosted runs below; compiled ratios 0.9250–0.9440, with mixed resident results |
| Energy/power improvement | Unproven; local probe found no RAPL/AMD domains and no matching E2/E3 profile, so the highest available evidence class is `null` |

The new native regression alternates 100 calls across model/input/output names, independently tests mismatched input/output ranks with a fixed model name, rejects changed input shapes without touching the output, and repeats eight deny/recover policy cycles on the retained runtime. The rank test exposed a pre-existing uncached-fallback gap: an incompatible concrete output shape could still return success after preparation failed. This PR rejects that mismatch before copying any output. The test is retained in native and sanitizer CI. CI now requires this Markdown document to change in every PR and to identify that PR's exact base commit. The generated per-run report uses the selected base revision rather than assuming it reconstructs the session on every call.

#### PR117 retained hosted evidence

Tested implementation: `0112838166cc62542d008a226498946e127dd11c`. Both runs compare it against the base above, which already includes prepared-session reuse. Each artifact's finalized index reports `status=complete` and `missing=[]`; every indexed file hash and the ZIP SHA-256 were verified after download.

| Run | Retained artifact | Verified indexed files | ZIP SHA-256 |
|---|---|---:|---|
| [PR CI 37137644532](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37137644532) | [runtime-profile-37137644532-1](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37137644532/artifacts/11279420752) | 1,184 | `b3ba6e59562a17ed59d754fc91c25dd94124713965b518fcec6b2f704dd38950` |
| [Push CI 37137642095](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37137642095) | [runtime-profile-37137642095-1](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/37137642095/artifacts/11279176676) | 1,183 | `b5b7e78076d0fb6cdf5daaaf0cd9680d3bac061c0afe53d476f8ca772967feec` |

The evidence job passed in both runs, including native cache/descriptor tests, real-digit quality checks, generated-source oracle validation, evidence replay, and the instrumented cache/workspace ASan/LSan/UBSan tests. Hosted LeakSanitizer ran without the local `/proc` restriction. The PR run also passed the committed-report check. The one-file difference between the indexes is its `committed-report-check.txt` log.

Overall CI initially failed its enterprise source guards: two scripts still required `AIRuntime runtime;` and `runtime.inferCached(...)`, the obsolete per-call construction path. The follow-up updates those guards to require retained runtime construction, policy refresh, cached inference and reset. Its real missing-SDK and real-ONNX execution tests remain mandatory and passed locally after the correction. This guard/report follow-up changes no compiler or runtime implementation. The [PR checks](https://github.com/amarbanerjee23/ShortHand_Compiler/pull/117/checks) show validation of the final follow-up revision; these measurements remain attributed to the tested implementation SHA above.

Compiled synthetic FP32 probes (one thread, 16 timed blocks per runner/cell):

| Cell | PR head ms/vector | PR head/base | PR head/direct C++/ORT | Push head ms/vector | Push head/base | Push head/direct C++/ORT |
|---|---:|---:|---:|---:|---:|---:|
| b1-t1 | 0.075471 | 0.9320 | 45.993× | 0.076594 | 0.9323 | 44.974× |
| b16-t1 | 0.004871 | 0.9418 | 28.869× | 0.004874 | 0.9250 | 28.382× |
| b32-t1 | 0.002484 | 0.9424 | 20.376× | 0.002493 | 0.9440 | 20.383× |

These observations correspond to 5.6–7.5% lower compiled-boundary mean latency than the already-cached baseline across the two runs. Each head/base comparison is within its own runner; the separate hosted runs are not paired with each other. The compiled path still takes 20.4–46.0 times the direct prepared C++/ORT time. This is descriptive evidence for reducing bridge overhead, not a confidence-bound speedup or superiority claim.

Resident real-digit comparison (all 1,797 images, six paired blocks per cell):

| Cell | PR head µs/image | PR base µs/image | PR paired median reduction | PR paired ratio range | Push paired median reduction | Push paired ratio range |
|---|---:|---:|---:|---|---:|---|
| b1-t1 | 3.112231 | 3.142349 | 1.13% | 0.8885–0.9993 | −0.11% | 0.9985–1.1045 |
| b16-t1 | 0.557288 | 0.555911 | −0.26% | 0.9949–1.0318 | −0.87% | 0.9924–1.0171 |
| b32-t1 | 0.469934 | 0.466901 | −0.53% | 0.9824–1.0111 | 0.60% | 0.9701–1.0163 |
| b16-t2 | 0.560034 | 0.555951 | −0.74% | 0.9949–1.1360 | 0.80% | 0.9887–1.0231 |
| b16-t4 | 0.559836 | 0.561574 | 0.31% | 0.9914–1.0357 | 0.14% | 0.9829–1.0108 |

Negative reductions are regressions. Some individual blocks exceed 5% regression; these diagnostics do not satisfy the plan's confidence-bound acceptance campaign. The resident path does not use the optimized compiled C bridge, and no consistent resident improvement is established.

Independent resident controls from the PR run (median µs/image, six blocks each):

| Cell | ShortHand native | C++/ORT | Python/ORT |
|---|---:|---:|---:|
| b1-t1 | 3.117480 | 2.230510 | 41.651034 |
| b16-t1 | 0.553882 | 0.386260 | 3.143956 |
| b32-t1 | 0.471010 | 0.323351 | 1.789468 |
| b16-t2 | 0.554538 | 0.383577 | 3.208634 |
| b16-t4 | 0.560229 | 0.387532 | 3.178721 |

Both runs reported energy unavailable: no readable CPU package/socket counters and no applicable E2/E3 runtime-feature calibration. There is no measured joules/task or watts result and no lower-energy or lower-power claim. The comparison buffer's increased retained memory is also not an energy measurement. The next practical experiments remain phase attribution, a separately identified tuned `ORT_ENABLE_ALL` control, and bounded fixed-shape AOT fusion under equal-quality checks.

#### Earlier prepared-runtime evidence

The authoritative pre-expansion hosted bundle is [runtime-profile-36963499649-1](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/36963499649/artifacts/11209171583). Its ZIP SHA-256 is `4c0c86316bc608f77f2ca6b437583e2af87b3de012cb9978543e1965858792bd`. Under the evidence schema used by that run, `run-evidence.json` reported `status=complete`, `missing=[]`, and 1,180 indexed files. Every indexed file hash was verified after download. The expanded checks in this change are required for subsequent runs and are reported separately below.

The workflow keeps latency, power and energy claims disabled. The results below are evidence for the tested workload and boundary. They do not establish a language-wide result, a lower-power result, or superiority to optimized C++/ORT.

### Expanded tests

The follow-up test expansion adds checks at the C ABI, resident workspace, evidence parser and sanitizer boundaries. The tests are wired into `runtime-profile.yml`, which is required for every push and pull request.

| Area | Coverage added | Result |
|---|---|---|
| Real ONNX prepared cache | 2,000 sequential calls with idempotent re-registration; exact model-content replacement with preserved mtime; reset and re-registration invalidation; corruption/deletion/recovery; external-weight deletion and recovery | Pass locally and retained as a required CI gate |
| Concurrent runtime lifecycle | 4 worker threads perform 4,000 inference calls while a fifth thread performs 64 resets and registrations; successful calls and registration gaps are checked for valid statuses, counts and output canaries | Pass; all 4,000 calls accounted for |
| C ABI boundary matrix | Null/empty names, missing model/tensors, null buffers, invalid sizes/capacities, null output count, aliased buffers, spare-capacity canaries and extreme finite/nonfinite values | Pass |
| Bridge input boundary | 65,536-float retained scratch limit and 65,537-float temporary path, repeated three times with output canaries | Pass |
| Prepared snapshot bound | Exactly 16 MiB is cacheable; 16 MiB plus one byte uses the uncached path | Pass |
| Resident workspace | 2,000 alternating full/tail calls; all real slots rewritten and tail slots zeroed; 80 rejected-input rollback checks; concurrent independent workspaces | Pass |
| Evidence parser | 12 generated-evidence tests cover boolean/nonfinite/missing values, process and meter failure, energy denominator, wrong digest, invalid protocol, duplicates, unknown observations, unsafe paths and symlinks | Pass locally |
| Evidence index | Missing/failed evidence, unavailable energy, false authorization flags and malformed JSON are fail-closed | Pass locally |
| Markdown report | Report refuses unsuccessful reports and refuses numeric energy values when the meter is unavailable | Pass locally |
| Sanitizers | Prepared cache and workspace built with ASan/UBSan. LeakSanitizer runs when the runner permits `/proc` inspection; managed local execution reported its restriction and completed the ASan/UBSan rerun | Pass; local LSan unavailable due runner restriction |

The local evidence regression command ran 45 Python tests across the profile, baseline, energy, comparison, runtime-delta, energy-status, evidence-index, generated-evidence and Markdown-report suites. The existing native qualification suite also passed with the real ONNX SDK and `live_onnx=1`.

### Hosted compiled-runtime experiment

The compiled lane uses a real `.short` source program and a synthetic zero-input FP32 MatMul+Add graph. It validates every output vector against an independent pinned ONNX Runtime oracle. It measures one-thread batch sizes 1, 16 and 32. The timed boundary includes source initialization, registration, runtime validation, routing, telemetry/logging and output verification. The direct control uses a prepared C++/ORT invocation with matching output verification.

| Cell | Prepared head mean (ms/vector) | Head/base ratio | Head/direct prepared C++/ORT |
|---|---:|---:|---:|
| b1-t1 | 0.028256 | 0.1715 | 28.334× |
| b16-t1 | 0.001957 | 0.1947 | 17.746× |
| b32-t1 | 0.000939 | 0.1908 | 10.251× |

Against the repeated-session baseline, the prepared head ratio corresponds to 80.5–82.9% lower measured latency for these probes. The head path remains 10.3–28.3 times slower than direct prepared C++/ORT. This exposes runtime and generated-boundary overhead that remains to be reduced. The compiled lane is not a digit-accuracy benchmark and does not measure multi-threaded generated execution.

### Hosted resident real-digit experiment

The resident lane evaluates all 1,797 held-out Optdigits images. Head and base execute the same model, dataset, precision, backend, batch/thread cell and quality checks. Six balanced paired blocks are retained per cell.

| Cell | Head median (µs/image) | Base median (µs/image) | Paired median reduction | Paired ratio range |
|---|---:|---:|---:|---:|
| b1-t1 | 1.896141 | 1.892991 | 0.15% | 0.9515–1.0759 |
| b16-t1 | 0.401278 | 0.415128 | 5.83% | 0.8437–1.0916 |
| b32-t1 | 0.356938 | 0.366566 | 0.86% | 0.9189–1.0283 |
| b16-t2 | 0.390400 | 0.412192 | 6.18% | 0.9177–0.9781 |
| b16-t4 | 0.393680 | 0.416144 | 4.98% | 0.9420–1.0323 |

The paired result is descriptive. Individual blocks include regressions, especially on shared hosted runners. No confidence-bound latency claim is authorized.

### Resident controls

The same hosted bundle includes independent native C++/ORT and Python/ORT controls. Values are resident median microseconds per image from six blocks; they are not energy measurements.

| Cell | ShortHand native | C++/ORT control | Python/ORT control |
|---|---:|---:|---:|
| b1-t1 | 1.850874 | 1.282920 | 16.584142 |
| b16-t1 | 0.390342 | 0.290399 | 1.362800 |
| b32-t1 | 0.339801 | 0.268091 | 0.821868 |
| b16-t2 | 0.392837 | 0.292844 | 1.380353 |
| b16-t4 | 0.389666 | 0.293632 | 1.379824 |

ShortHand's resident host remains slower than the direct C++/ORT control in these cells. The optimization slice improves the host path relative to its previous ShortHand baseline while leaving a measurable control gap.

### Energy and power result

The hosted runner exposed no readable CPU package/socket energy counter and no matching E2/E3 calibration profile. The retained summary is:

```text
available=false
evidence_class=null
hardware_measured_joules=null
joules_per_task=null
average_component_watts=null
claim_authorized=false
```

The evidence pipeline records this as an unavailable measurement. It does not infer joules from latency, report zero joules, or authorize lower-power or lower-energy language. A future runner with a valid counter or matched calibration profile can populate the same schema without changing the benchmark protocol.

### Latest expanded hosted validation

The expanded checks passed in [PR116's required CI run](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/36970175339) at revision `996550347dbd9bbfae4f79e55340ebf697ea2295`. The retained [runtime-profile artifact](https://github.com/amarbanerjee23/ShortHand_Compiler/actions/runs/36970175339/artifacts/11211791482) has ZIP SHA-256 `a7493b45edba7a046c744138c0d6a5fbb21210eed9f66df4f9187a75c29e7edb`. Its finalized evidence index reports `status=complete`, `missing=[]`, and 1,183 indexed files; every indexed file hash was verified after download.

The expanded hosted run recorded the following additional pass evidence:

- Real ONNX cache tests passed with 2,000 sequential calls, 4,000 concurrent calls during 64 resets/registrations, both bridge boundaries, both snapshot limits, invalid-argument/output-canary checks, and external-weight recovery.
- The prepared cache and workspace ASan/UBSan step passed. LeakSanitizer was enabled by the hosted runner, so the local `/proc` restriction did not apply to this retained run.
- Evidence regression tests, report generation, application correctness, resident workspace checks and energy availability validation all passed.

The latest compiled probe was materially different from the earlier PR115 run on the shared hosted environment:

| Cell | Head mean ms/vector | Head/base | Head/direct prepared C++/ORT |
|---|---:|---:|---:|
| b1-t1 | 0.081271 | 0.9971 | 49.841× |
| b16-t1 | 0.005221 | 0.9940 | 31.649× |
| b32-t1 | 0.002642 | 0.9911 | 22.338× |

This PR116 run corresponds to 0.3–0.9% lower head latency than its selected base, `72cd42e91509aed4ad79d29fbc1a5bb9acd25c25`, while remaining 22.3–49.8 times slower than direct prepared C++/ORT. That base already includes PR115's session reuse. The earlier 80.5–82.9% observation compares against the pre-reuse implementation and measures a different change. The difference between these ratios must not be attributed solely to hosted-runner variance. Neither run authorizes a general speedup claim.

The latest resident paired median reductions were 0.21% (`b1-t1`), 0.44% (`b16-t1`), 3.06% (`b32-t1`), 0.27% (`b16-t2`) and −0.07% (`b16-t4`). Individual paired blocks included regressions. Energy remained unavailable with null joules and watts.

### Reproduction

The required workflow runs the following classes on every push and pull request:

```text
python3 experiments/energy/test_generated_infer_evidence.py
python3 experiments/energy/test_ci_run_evidence.py
python3 experiments/energy/test_render_benchmark_markdown.py
CXX=clang++-18 python3 tests/ai_application/test_compiled_cache.py build-profile build-profile/onnxruntime-1.30.0
scripts/check_prepared_cache_sanitizers.sh build-profile/onnxruntime-1.30.0 build-profile-sanitized
```

The full workflow additionally rebuilds the exact PR head and base runtime, captures the generated and resident comparisons, hashes source/model/data/compiler/SDK/binaries and raw logs, replays the generated and resident bundles, probes energy capability, renders `BENCHMARKS.md`, and finalizes `run-evidence.json`. Missing or altered evidence fails the required status.

The retained artifact expires after 90 days under the current workflow policy. Archive the cited bundle before expiry when the result must remain independently citable.

### Interpretation

The prepared-session and workspace changes are practically effective for the measured repeated-session and resident-host boundaries. The compiled path still has substantial overhead relative to direct C++/ORT, so the evidence supports continued runtime and generated-code optimization. The present data does not support a claim that ShortHand consumes less power or energy than C++, because no joules/task observation was available. Lower latency alone is not evidence of lower watts or joules.
