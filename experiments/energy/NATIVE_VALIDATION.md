# Reproducing native energy validation

The primary comparison is one fresh process performing one FP64 Optdigits pass on one CPU thread, including input, inference, ordered output and oracle verification. The denominator is 1,797 reference-matching predictions per launch. The model gets 1,606 labels correct. Accuracy and implementation agreement are separate checks.

## Software comparison

Use the Linux dependencies in [runtime-profile.yml](../../.github/workflows/runtime-profile.yml), including LLVM 18, GCC/G++, Clang, LLD, compiler-rt, llvm-profdata, Valgrind, pkg-config, OpenBLAS, GMP and binutils. From the repository root with a built compiler, choose a fresh output directory.

```bash
set -euo pipefail
export PATH="/usr/lib/llvm-18/bin:$PATH"
E=experiments/energy
REV=$(git rev-parse HEAD)
C="$PWD/build-profile/short_hand"
D=$(mktemp -d)
c++ -std=c++17 -O2 "$E/veda/solver.cpp" -lgmpxx -lgmp -o "$D/solver"
args=("$D/confirmation" --solver "$D/solver" --revision "$REV")
python3 "$E/physics_bench/confirmation.py" collect "${args[@]}" --compiler "$C"
INDEX=$(sha256sum "$D/confirmation/index.json" | cut -d' ' -f1)
python3 "$E/physics_bench/confirmation.py" replay "${args[@]}" --index-sha256 "$INDEX"
python3 "$E/physics_bench/preloaded.py" "$D/confirmation" "$D/preloaded" --compiler "$C" --revision "$REV"
```

For independent replay use a fresh checkout of the tested revision and the original index digest from CI. Verify the downloaded archive digest first. Read `confirmation/RESULTS.md` for worst cases and `report.json` for every exact ratio, model witness and counterexample. A verified loss is a valid outcome. The receipt records physical energy as unavailable.

- **Six primary C++17 peers** use a feature-major, class-inner kernel under both GCC and Clang. Compare strict O3 and O3 with LTO plus PGO. Add two more LTO/PGO builds with eight independent output accumulators per tile and a scalar remainder. They reuse the selected parser and preserve each dot product’s reduction order. Two parser variants get four balanced tuning runs each. The fastest median per vendor wins, with deterministic tie-breaking. Training and tuning use different generated inputs. The frozen native candidate uses the compiler's default generic x86-64 target and optimization level 3. Inspect assembly before drawing conclusions about vectorization. Have an independent C++ reviewer check the frozen choices before a physical campaign.
- **Coverage** retains the original 64 comparisons. The full panel has 108 primary comparisons across nine scenarios, two cache configurations and six peers. The 118 additional comparisons include C11, original C++ controls, contraction-enabled variants and OpenBLAS. Each comparison yields two E3 boxes and one PACE hull evaluated on the same observations. These are model evaluations, never three independent experiments.
- **Guardrails** include a fresh build directory, executable and workload digests, exact output checks on all launches, alternating random and reverse order, one thread, a repeat of the identical candidate, and separate Cachegrind captures. Six timing observations per arm give extrema for conservative model envelopes. A slow shared runner can widen these. These ranges have no statistical confidence interpretation. The existing ±5% modelling assumption still needs independent validation.
- **Diagnostics** use separate binaries with unbuffered markers immediately before and after 50 preloaded Optdigits passes. Marker timing includes normalization, classification, checksum, scheduling and marker overhead. It excludes initial loading and final prediction output. Compare it separately from the five matched resident ONNX settings in `resident-baselines/` and from training. No diagnostic enters the physical ratio.

## Reproducibility across captures

The original eight scenarios keep their inputs. A ninth one-pass scenario trains 20 ReLU prototype features and a ridge readout only on the pinned Optdigits training split. It checks the held-out accuracy floor of 85% before compilation. Training is outside the measured region. The generated Shorthand program streams rows and reuses two working buffers. All six C++ peers use the same FP64 graph and must match the ordered predictions and checksum. This is a second classifier on the same dataset. It cannot count as an independent dataset for a transfer claim.

CI replays the solver, rechecks every primary upper ratio from raw profiles using independently selected coefficient corners, and writes the original and expanded panels into `native-replay.json`. It also compares the full decisions with duration alone using identical extrema and uncertainty. `physics_bench/pr146.json` contains the historical event counts, exact maxima, ordered per-arm samples and original archive digests. Historical passes are descriptive across revisions and hosts. Losing a comparison is a valid result. Missing observations or inconsistent ratios fail verification.

Use the revision from each archive's manifest. For the same revision, after independent full solver replay of both archives, run the following with separately recorded index digests. A matching CPU model name alone cannot establish hardware equivalence.

```bash
python3 experiments/energy/physics_bench/reproducibility.py --revision "$REV" \
  --run "$A/confirmation" "$INDEX_A" --run "$B/confirmation" "$INDEX_B" \
  --output "$D/repeatability.json"
```

The command rejects mismatched revisions and compiler hashes, duplicate runs and reused timing series. It retains every run separately and intersects complete all-peer wins. The result cannot authorize a physical claim.

## External AC wall campaign

Use a reviewed, independently metered Linux host that can run these exact binaries. No CI job contacts a lab. The v1 archives and their original source bytes stay available for historical replay. They cannot qualify this campaign.

1. Have the lab supply a certificate and a hardware JSON object with the exact keys below. Choose the fixed launch count on disjoint sizing data so even the fastest arm runs for at least 30 seconds. If edge uncertainty is excessive repeat the pilot at 60 seconds. Do not change passes or loosen controls. The instrument error in parts per million comes from the certificate. Include the optional CPU package channel only with its own uncertainty budget.
2. Review the capsule, certificate and independently provided SHA-256 pins. A checksum detects changes. It cannot authenticate a lab or prove sensor accuracy. Execute only reviewed binaries. GitHub artifacts may lose executable bits. The freeze step reinstates them in the capsule. Confirm the CPU, operating system, numerical libraries, clock policy, affinity and background load independently.
3. Run the pilot while the lab records continuous raw sensor and thermal samples. Lock the sample size before reviewing comparative results. The pilot uses four identical-binary blocks. The planning floor is an even count of at least 20 independent sessions, also subject to the pilot dispersion check. Increase this count if an independent precision analysis requires it. A/A dispersion is only a planning proxy.
4. Run each session separately under the unchanged lock. Retain all sessions. The selected pass count is fixed within and across arms. Peer order is balanced in adjacent sessions. Two identical-program control blocks are interleaved with the six peer blocks. Review the independence of sessions and environmental comparability before interpreting a confidence bound.

| Hardware key | Required value |
|---|---|
| `host`, `cpu_model`, `cpu` | Lab host ID, literal Linux CPU model name, allowed logical CPU index |
| `instrument`, `ppm` | Sensor ID and object mapping `psu_energy_ac_mcp_machine` and optionally `cpu_energy_rapl_msr_component` to positive integer uncertainty in ppm |
| `valid_from_us`, `valid_to_us` | Calibration validity interval in Unix microseconds |
| `launches`, `window_s` | Positive integer process count, minimum duration 30 or 60 seconds |

The default campaign is one-pass Optdigits. For a separate capsule, select `--workload mlp` or `--workload optdigits` with `--passes 1`, `5`, `20` or `50`, or `--workload trained --passes 1`. Start a new pilot and freeze a new lock for each combination. Count rows × passes × launches. Repeated passes revisit the same data. The wall interval accounts for peers and channels within one capsule only. Predeclare a multiple-comparison correction across capsules before making a combined finding.

Run the following stages using absolute paths. Replace the shell variables with reviewed digests and lab settings. The lab can transfer the capsule and lock to another host between stages. Allow clock coverage before and after every window.

```bash
M=experiments/energy/wall_meter/campaign.py
python3 "$M" freeze "$D/confirmation" hardware.json certificate.pdf "$CAP" --revision "$REV"
python3 "$M" pilot "$CAP" "$RAW/pilot" --pin "$CAP_PIN"
# Lab adds the three exports below, then independently records the directory digest.
python3 "$M" digest "$RAW/pilot"
python3 "$M" lock "$CAP" "$LOCK" --pin "$CAP_PIN" --raw "$RAW/pilot" \
  --raw-pin "$PILOT_PIN" --sessions "$N" --precision 0.02
# Run once in each independent session, with I taking values 1 through N.
python3 "$M" run "$CAP" "$RAW/$I" --pin "$CAP_PIN" --lock "$LOCK" \
  --lock-pin "$LOCK_PIN" --session "$I"
# After all lab exports have been retained and their root digest independently recorded.
python3 "$M" replay "$CAP" "$OUTPUT" --pin "$CAP_PIN" --lock "$LOCK" \
  --lock-pin "$LOCK_PIN" --raw "$RAW" --raw-pin "$LAB_PIN"
```

The raw directory contains only `pilot/` and decimal session directories. Each contains the runner's `windows.json` and these lab exports.

| File | JSON shape |
|---|---|
| `instrument.json` | Object with unique string `session`, integer `index` (pilot zero), `host`, `cpu_model`, `instrument` and `calibration` (certificate SHA-256) |
| `measurements.json` | Chronological rows `[domain, unix_us, metric, interval_microjoules, "uJ"]`. Use `[MACHINE]` for AC wall and `Package_0` for CPU. Each value covers the preceding bin. Maximum interval is 250 ms. |
| `telemetry.json` | Rows `[unix_us, degrees_C, MHz, background_percent, throttled_bool]` at most 5 seconds apart, covering the entire session. The default maximum background is 5%, maximum thermal range 5°C and maximum endpoint drift 0.5°C/min. |

The importer rejects gaps, work mismatches, reused sessions, clock disagreement and missing coverage. It brackets time-bin allocation with a 2 ms margin. Every A/A interval must fit inside 0.95–1.05 and every midpoint ratio inside 0.98–1.02. Calibration limits are applied conservatively to opposite sides of the comparison. Report gross joules per verified prediction and package energy independently. The per-arm energy ranges include bin and instrument error. They are not confidence intervals.

The approximate one-sided 95% upper confidence bound resamples whole independent sessions within each peer’s actual ABBA and BAAB strata, reconstructed from its verified schedule, uses 20,000 draws and a Bonferroni correction over peers and channels. Each draw uses the upper candidate energy over lower peer energy. The largest peer bound below one supports a narrow finding for review. At most 0.90 supports at least 10% lower energy in that scope. Larger or inconclusive bounds cannot substantiate the corresponding claim. No result grants publication, certification or GA.

## Independent prediction validation

Use `python3 experiments/energy/veda_cc/discrepancy.py v2`. The original 13-event evaluator remains available without `v2`. The new evaluator uses 13 separate profile counts scaled to the native work, plus actual unprofiled native nanoseconds. It fits one common constrained model for both languages and compares its holdout errors to time-only and events-only fits. Never feed the model instrumented durations.

- Prepare `plan.json` before collection. Supply a `scope` object with `boundary` (metric name), `geometry` (small or large), `unit` (one prediction), `processor`, `transfer` (Boolean), `error_budget` and `absolute_error_budget` (fractions for ratios and joules per prediction). Its `partitions` object maps `fit`, `calibration` and `holdout` to arrays of unique session IDs. Use a separate design for each boundary. The fitting design must identify the columns. Include additional independent workload families beyond Optdigits and the MLP. Reserve at least 19 exchangeable calibration sessions and at least three final sessions, three held-out families and 18 held-out comparisons. Keep processor identities disjoint for transfer.
- Each session directory contains the reviewed executables named `shorthand`, `gcc-cpp17`, `clang-cpp17`, `gcc-cpp17-pgo`, `clang-cpp17-pgo`, `gcc-cpp17-tiled-pgo` and `clang-cpp17-tiled-pgo`, the files `input`, `oracle`, `certificate` and `setup.json`. Supply the same scope, session, family, host, processor, instrument, cpu, validity dates, integer ppm for this sensor, number of verified tasks per launch (`tasks`), launches and balanced `pattern` (`ABBA` or `BAAB`). Use the Linux node name and the exact processor model string. Input starts with the pass count followed by one row per example. The oracle has one label per row and a final sum of labels over all passes. Confirm each task count independently. Freeze the printed design digest outside the dataset before profiling. The v2.1 design binds setup, all executables, input, oracle, certificate and fixed model sources. Preserve setup, profiling and native logs for replay. Older unbound exports need fresh collection. Use `campaign.py digest` to hash directories.
- Run profiling separately on the same host before native measurement. Wait for thermal stabilization. Supply the same lab sample formats as above after native execution. A session is independent only when the lab design establishes this. A changed ID alone is insufficient.

```bash
V=experiments/energy/veda_cc/discrepancy.py
python3 "$V" v2 design "$DATASET"
# Repeat the next three steps for each prepared session.
python3 "$V" v2 profile "$SESSION" --pin "$SETUP_PIN"
python3 "$V" v2 native "$SESSION" --pin "$PROFILE_PIN"
python3 "$V" v2 seal "$SESSION"
python3 "$V" v2 "$DATASET" --design-sha256 "$DESIGN_PIN" \
  --trace-sha256 "$REFERENCE_PIN" --output "$REPORT"
```

The session score is its worst log ratio error across peers. Calibration uses the untruncated rank ceiling of 0.95 × (n + 1). Holdout results retain misses, unverified wins, abstentions, session coverage and measured versus predicted ranges. A full-rank, column-normalized design with condition number at most one million is required. A one-sided Jacobi SVD must converge. The comparative screen requires at least one decision, empirical coverage of at least 95%, zero unverified wins, the frozen mean ratio error budget, and less mean ratio error than both simpler predictors. The combined screen also requires the mean worst-endpoint relative error in joules per prediction to meet its own frozen budget. Outcomes, abstentions and errors are retained even on failure. The separate `frozen_e3` table checks each coefficient box and the worst upper ratio on the held-out measurements using the original discrepancy. A fitted predictor passing its screen cannot validate those fixed bounds. Small evaluation sets give imprecise estimates. This screening rule alone cannot establish transfer, calibrated physical accuracy or real savings. The model output remains E3.

## Multi-family workloads and independent lab kit (E1 / E4 / E5)

- **Held-out non-Optdigits families:** [`workloads/families.py`](workloads/families.py) provides `signal_cnn1d`, `vector_retrieval`, and `quant_conv_patch` with quality-matched C++17 and Python/NumPy parity checks. Joint multi-family physical campaigns use `wall_meter/campaign.py` (`freeze_extra_family`, `replay_suite`) with conservative Bonferroni scaling across all peers, channels, and workload families.
- **Hardware probe & `v2` assembler:** Use [`pace/hardware_probe.py`](pace/hardware_probe.py) (`probe --strict`) to verify Linux `intel-rapl` and thermal/frequency telemetry or ingest calibrated AC meter CSV traces, and [`veda_cc/assemble_v2_dataset.py`](veda_cc/assemble_v2_dataset.py) to validate `discrepancy.py v2` partitions across disjoint CPUs.
- **Relocatable lab bundle:** Package and verify the standalone external-lab tarball via `scripts/package_independent_lab_kit.sh` and [the lab runbook](LAB_RUNBOOK.md); validate pre-tag readiness with `scripts/check_pre_release_readiness.sh` and candidate provenance manifests with `scripts/build_c3eco_lifecycle_manifest.py`.

