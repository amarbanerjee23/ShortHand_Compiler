# Battery-crossover timing-only verification

The runner had no Linux battery gauge. The physical acquisition command
exited unavailable before creating any measurement bundle. Joules per
inference are null. The results below verify the request protocol.

Both runs used the compiled FP64 Optdigits controls from PR #135 on one
logical CPU. At each pass count the schedule used four A/A pairs and four
A/B pairs. Dispatch spacing was 650 ms with a 600 ms deadline. The NumPy
run scheduled two jobs per window and the C++17 run scheduled one. All
144 scheduled jobs matched the reference output and met their deadlines.
Both raw captures passed replay. Response times include startup, parsing,
inference and output.

| Baseline | Passes per job | Shorthand median response (ms) | Baseline median response (ms) |
| --- | ---: | ---: | ---: |
| NumPy | 20 | 32.70 | 118.92 |
| NumPy | 100 | 115.95 | 165.89 |
| NumPy | 500 | 369.30 | 217.92 |
| C++17 | 20 | 24.97 | 32.37 |
| C++17 | 100 | 114.74 | 115.65 |
| C++17 | 500 | 366.21 | 368.60 |

This is an execution check on one shared runner. See the
[battery protocol](../../BATTERY_CROSSOVER.md) to collect gauge-backed results.
