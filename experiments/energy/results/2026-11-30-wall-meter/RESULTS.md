# Optdigits wall-energy experiment results

## Physical measurement

Green Coding Solutions job 114147 completed on a Fujitsu ESPRIMO P956 with an Intel Core i5-6500. The lab measured commit `7f235e01f12261b4497ed0f1b16b982d1c3acb94`. All 84 workload windows passed the input, output and denominator checks. Each energy channel covered all 84 windows, and all 24 named-phase totals agreed with the independent replay bounds. The provider recorded zero warnings. Offline replay of the archived observations reproduced the full online analysis byte-for-byte.

### Energy per verified prediction

Values are **microjoules per prediction** (1 µJ = 0.000001 J), pooled across six blocks. The ranges bound attribution of the recorded samples to the measured window. They do not include instrument calibration error or between-run statistical uncertainty. The wall and CPU columns have different electrical boundaries.

| Implementation | Wall, 20 passes | Wall, 500 passes | CPU package, 20 passes | CPU package, 500 passes |
| --- | ---: | ---: | ---: | ---: |
| Shorthand | 18.223–19.962 | 14.689–15.536 | 8.245–8.987 | 6.728–7.097 |
| Shorthand repeat | 18.108–20.059 | 14.673–15.510 | 8.090–8.877 | 6.725–7.112 |
| C11 | 17.571–19.320 | 12.985–13.880 | 7.645–8.512 | 5.605–5.937 |
| C++17 | 26.902–28.890 | 14.512–15.352 | 12.650–13.539 | 6.588–6.965 |
| Rust | 16.787–18.728 | 13.730–14.584 | 7.292–8.115 | 6.157–6.522 |
| Go | 22.531–24.288 | 19.354–20.190 | 10.048–10.813 | 8.777–9.136 |
| Python/NumPy | 113.477–115.338 | 8.937–9.916 | 53.270–54.105 | 4.334–4.814 |

### What this run establishes

Shorthand and NumPy changed order as the number of passes per process increased. Startup, input parsing, prediction and verification are all inside this measurement. The experiment does not isolate which operation causes that change.

The identical-Shorthand wall-energy ratio spanned **0.9084–1.1024** at 20 passes and **0.9471–1.0588** at 500 passes. Both extended outside the predeclared 0.95–1.05 repeatability band. The CPU-package channel also missed that criterion. All comparative verdicts therefore remain unresolved. These are measured workload-specific energy ranges from a single host and session. A follow-up can lengthen each arm window to reduce the contribution from partially overlapping samples while preserving the same acceptance criterion.

[Lab run and instrumentation](https://metrics.green-coding.io/stats.html?id=c4f64eff-ae40-456d-9591-9e5e1649d961) · [Raw meter samples and workload receipts for offline replay](evidence.json.xz) · [168 channel-window records](windows.csv) · [Full-precision summary and phase checks](summary.json)

## Local correctness and timing

The complete schedule ran on AMD EPYC 9V74 80-Core Processor. The 84 arm windows contained 4,368 measured process launches and 446,806,080 verified predictions. Repeated evaluations used the same 1,797 held-out images. Every launch returned the expected vector and checksum. This host exposed no AC or package-energy channel. The local J/inference value is unavailable.

| Implementation | 20 passes, median ms/launch | 500 passes, median ms/launch |
| --- | ---: | ---: |
| shorthand | 17.801 | 322.735 |
| shorthand_repeat | 17.841 | 322.182 |
| c11 | 17.801 | 319.236 |
| cpp17 | 27.699 | 336.930 |
| rust | 18.048 | 320.198 |
| go | 22.704 | 439.297 |
| python_numpy | 96.405 | 178.788 |

Each median uses six block averages. Launch time includes validation in the Python harness. The two Shorthand arms execute the identical binary.

[Verified local windows](local-windows.csv) · [Protocol and independent physical control](../../wall_meter/README.md)
