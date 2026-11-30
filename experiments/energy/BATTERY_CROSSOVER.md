# Battery-discharge crossover benchmark

This runner compares equal fresh-process FP64 Optdigits jobs. Shorthand and
the baseline receive identical input at the same scheduled rate. Each job
must complete before its deadline and reproduce the held-out predictions
and iteration checksum. Every process launch, and idle time until the end
of the fixed-duration window, belongs to the gross device energy boundary.

The benchmark reads exactly one Linux battery's `energy_now` in µWh while
discharging. It never converts a battery percentage or CPU time to energy.
The result is battery-gauge-reported device discharge, including background
consumption. It applies to this device and power mode. Publication requires
review of the sensor, host isolation and independent replication.

## Run and replay

Use Linux, CPython 3.12, and the NumPy version pinned by
`source_workload.py`. Use a Shorthand executable built from the
compatible classifier fixture by `native_inference_comparison.py`.
Alternatively supply a compatible equivalent C++ classifier as `--baseline`.
Unplug external power, keep screen and power policy fixed, and document the
device, temperature conditions and any background activity.

```sh
python3 experiments/energy/battery_crossover.py probe
python3 experiments/energy/battery_crossover.py run \
  --shorthand /absolute/path/to/shorthand.bin \
  --passes 20 100 500 --jobs 30 --blocks 6 --spacing 1 --deadline 0.9 \
  --gauge-step-uwh VERIFIED_STEP --output /absolute/path/to/new-run
python3 experiments/energy/battery_crossover.py replay /absolute/path/to/new-run \
  --manifest-sha256 PRINTED_SHA256
```

Replace VERIFIED_STEP with a conservative effective resolution supported
by gauge documentation and a pilot trace. Pilot the job deadline and the
duration, then fix them before confirmatory capture. Each window must drop
at least ten declared gauge steps and stay in the 30–80% battery band.
A nonmonotonic gauge trace, missing samples, a missed deadline, or output
mismatch rejects the capture. Longer windows and a narrower per-session
workload grid may be needed to stay inside the battery band. Use separate
fresh outputs for independent sessions.

The plan interleaves balanced Shorthand/NumPy and Shorthand/Shorthand
windows. All window dumps are included. The report adjusts its paired
bootstrap interval by the largest observed A/A difference and a conservative
endpoint quantization budget. That adjusted range is descriptive and does
not guarantee coverage of unobserved session drift or sensor bias. A cell
whose adjusted range includes zero is inconclusive. Retain the printed
manifest digest independently of the capture before copying the bundle.

The three pass counts vary predictions per launch. For a startup-heavy
versus amortized comparison with the same total inference count and
duration, select separate schedules with equal products of jobs × passes and
jobs × spacing. This harness launches a new process for every job. Resident
ONNX service, internal batch size and power-policy sweeps need their own
matched workload harness.

`--timing-only` exercises the same schedule and prediction validation on
a host with no compatible gauge. Its joule fields remain null.
