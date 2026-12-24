# ShortHand Independent Physical Energy Lab Runbook (E5 Kit)

This directory contains the relocatable verification kit for physical energy measurement and cross-CPU calibration transfer (`discrepancy.py v2` and `wall_meter/campaign.py`).

## Governance & Claim Boundaries

- **All outputs generated inside CI VMs are `E3` software artifacts (`claim_authorized = false`, `physical_energy_measured = false`).**
- Never substitute `intel-rapl` domain counters, wall estimates, or synthetic mocks for calibrated physical meter measurements unless collected on an isolated bare-metal host following every step below.

## Step 1: Bare-Metal Hardware & Telemetry Verification

1. Verify physical AC wall-meter connectivity and/or bare-metal Linux RAPL sysfs counters (fail-closed check):
   ```bash
   python3 experiments/energy/pace/hardware_probe.py probe --strict
   ```
2. Disable turbo boost (optional if pinned cleanly), lock CPU governor to `performance`, pin to a single physical core, and ensure zero thermal throttling (`throttled == false`).

## Step 2: Run Cross-Family Wall-Meter Campaign (`wall_meter/campaign.py`)

Run independent 20-session counterbalanced `ABBA` / `BAAB` blocks per family (`optdigits`, `mlp`, `trained`, `signal_cnn1d`, `vector_retrieval`, `quant_conv_patch`):

1. Freeze hardware descriptor + calibration certificate into each family capsule (`freeze` or `freeze_extra_family`).
2. Record Pilot (`session 0`) and lock session count (`lock_pilot`).
3. Collect `20` timed physical sessions (`evaluate_session`).
4. Replay jointly across all families with conservative Bonferroni correction (`replay_suite`):
   - `bonferroni_m = len(PRIMARY) * len(channels) * total_families`

## Step 3: Calibrate & Validate Transfer (`discrepancy.py v2`)

Assemble `>= 3` fit sessions, `>= 19` conformal calibration sessions (`alpha = 0.05`), and `>= 3` independent non-Optdigits held-out workload families across disjoint CPUs (`--transfer`):

```bash
python3 experiments/energy/veda_cc/assemble_v2_dataset.py <DATASET_DIR> \
  --partitions-json <PARTITIONS_JSON> \
  --processor <TARGET_CPU> \
  --transfer \
  --output <OUT_REPORT_JSON>
```

Verify:
- `absolute_screen_passed == true`
- `comparative_screen_passed == true`
- `session_coverage >= 0.95` and zero `unverified_wins`

## Step 4: Verify Kit Integrity Offline

Inside the unpacked independent lab kit directory:
```bash
bash verify_bundle.sh
```
