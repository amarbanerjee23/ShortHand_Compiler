# Native Optdigits inference comparison

The 2026-11-29 exploratory run compared a compiled Shorthand program with C11,
C++17, safe Rust, Go and Python/NumPy on one AMD EPYC 9V74 runner. Each uses the
same FP64 nearest-centroid model fitted on the 3,823 training images. Every
warmup, timed run and instrumented run reproduced the ordered predictions on
all 1,797 held-out images on its final pass and the cumulative checksum across
all passes. Held-out accuracy was 89.37% for every implementation.

The experiment measures the entire fresh process, including runtime startup,
input parsing, normalization, inference, output and exit. Compilation takes
place before the timed runs. The 20-pass cell performs 35,940 predictions per
process. Each comparison has ten paired blocks with balanced AB/BA ordering.
Shorthand runs again for each pair, so the table shows a separate Shorthand mean
for each comparator. Intervals describe within-session variation.

| Baseline | Baseline ms, 1 pass | Shorthand ms, 1 pass | Shorthand latency reduction, 95% interval | Baseline ms, 20 passes | Shorthand ms, 20 passes | Shorthand latency reduction, 95% interval |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| C11 | 4.48 | 4.04 | 9.8% [3.2%, 14.6%] | 16.48 | 17.03 | −3.3% [−8.4%, 0.8%] |
| C++17 | 11.56 | 4.10 | 64.6% [63.3%, 65.8%] | 23.84 | 16.77 | 29.7% [26.9%, 32.1%] |
| Rust | 3.66 | 4.33 | −18.3% [−24.6%, −12.6%] | 15.97 | 16.52 | −3.5% [−9.1%, 2.9%] |
| Go | 3.39 | 4.28 | −26.1% [−37.1%, −15.9%] | 20.01 | 16.86 | 15.8% [11.3%, 19.8%] |
| Python/NumPy | 88.16 | 4.21 | 95.2% [95.0%, 95.4%] | 93.49 | 17.51 | 81.3% [79.8%, 82.5%] |

Negative reductions mean Shorthand took longer. These are comparisons of the
specific implementations, including their parsing, startup and library
choices. They cover a small classifier on one CPU and one session. The NumPy
baseline uses an optimized native matrix multiplication. The observed
end-to-end gap includes Python and NumPy startup. The ranking can change with
the number of passes, as it did for Go. The run used the direct LLVM backend
with LLVM/Clang 19 and did not exercise MLIR, ONNX, accelerators or training.

## Dynamic instruction evidence

Cachegrind ran each one-pass application twice, separately from the latency
trials. Its counts include user-space runtime and library instructions under
Valgrind. CPU feature dispatch may differ from a native run. A freestanding
x86-64 loop with 204 analytically counted instructions returned 204 in the
local Cachegrind sanity check.

| Implementation | Cachegrind Ir, first capture | Cachegrind Ir, second capture |
| --- | ---: | ---: |
| Shorthand | 23,245,332 | 23,245,332 |
| C11 | 43,668,838 | 43,668,838 |
| C++17 | 129,776,467 | 129,776,467 |
| Rust | 26,300,916 | 26,300,916 |
| Go | 18,519,090 | 18,527,610 |
| Python/NumPy | 427,847,441 | 427,919,567 |

**Energy per prediction is unavailable.** The host capability probe found no
readable package energy domain and no matching validated energy model. This
experiment retains instruction counts and latency as execution evidence.
For whole-system joules, use the separately calibrated AC workflow documented
in the [energy experiment guide](README.md).

## Reproduction

Use Linux x86-64, a built Shorthand compiler, Clang, Rust, Go, Valgrind 3.24,
CPython 3.12 and NumPy 2.3.5. Build the compiler following the repository's
build instructions, then run from the root. The output path must be new.

```sh
python3.12 experiments/energy/native_inference_comparison.py \
  --compiler /absolute/path/to/short_hand --lowering compile \
  --output /absolute/path/to/new-run
```

The default lowering is `compile-mlir` and requires an MLIR-enabled compiler.
The explicit `compile` setting reproduces the direct LLVM path used here.
The run writes the plan, schedule, builds, per-trial timing, prediction
outputs, Cachegrind captures and artifact hashes. A failed command, output
mismatch or malformed capture prevents a successful results file.

[Machine-readable run with all paired timings](results/2026-11-29-native-inference.json)
