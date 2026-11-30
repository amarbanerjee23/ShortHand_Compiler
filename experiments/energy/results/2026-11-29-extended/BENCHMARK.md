# Extended Shorthand CPU inference benchmark

Execution evidence from two sequential sessions on one shared AMD EPYC 9V74 Linux host. Source and AOT runs were pinned to logical CPU 2. Resident ONNX runs had affinity to CPUs 2–5. The sessions share a host and provide repeatability observations under that configuration. The campaign retained 1,200 source pairs, 360 resident process runs and 108 timed AOT process runs.

Compiler and runtime build: `e55ad89f9f5d27002e3472060bfd697714a1b4b1`. Toolchains include Clang/LLVM 19.1.7, Rust 1.85.1, Go 1.24.4, CPython 3.12 and NumPy 2.3.5. The benchmark delta only adds an optional GNU time path to the resident runner.

Both Optdigits tracks use the same held-out 1,797 images. The compiled source track verifies all final predictions and the accumulated label checksum on each run. The resident track also checks top-3 and score agreement under its numeric tolerances and enforces the accuracy floor. The AOT track verifies each nonzero FP32 affine output against a numerical oracle.

## Results that repeated across sessions

- In fresh-process FP64 inference, Shorthand used 82.6–82.8% less elapsed
  time than Python/NumPy at 20 passes and 39.0–39.8% less at 100 passes.
  At 500 passes Shorthand took 74.1–79.2% longer.
- Shorthand AIRuntime had lower resident median latency than Python/ONNX
  Runtime and higher latency than direct C++/ONNX Runtime in all ten
  resident session/configuration cells.
- For the single affine graph, the generated AOT kernel took about
  0.19–0.20× direct ONNX Runtime time per vector at batch 1.
  At batches 16 and 32 it took about 1.79–2.69× as long.

## Fresh-process FP64 classification

Each cell uses 20 randomized balanced process pairs per baseline and two warmups per runner. Wall-clock time includes startup, input parsing, classification, output and exit. Shorthand uses direct LLVM lowering with Clang 19 at -O3. C11 and C++17 use the same Clang optimization level, Rust uses opt-level 3, Go uses its standard build, and NumPy uses its native matrix multiplication. Source comparisons measure complete implementations, including their different parsers and runtimes.

The following table shows the observed reduction in Shorthand mean runtime for each long cell. Negative reductions mean Shorthand took longer. Brackets show within-cell paired bootstrap 95% intervals, without multiplicity correction. The full CSV also contains six separate invocations of the one-pass cell.

| Session | Passes | Baseline | Shorthand ms | Baseline ms | Latency reduction and 95% interval |
| ---: | ---: | --- | ---: | ---: | --- |
| 1 | 20 | c11 | 17.376 | 16.768 | -3.6% [-11.2%, 1.6%] |
| 1 | 20 | cpp17 | 17.029 | 24.333 | 30.0% [24.2%, 35.2%] |
| 1 | 20 | rust | 16.707 | 16.068 | -4.0% [-9.2%, 1.3%] |
| 1 | 20 | go | 16.810 | 20.897 | 19.6% [15.9%, 22.6%] |
| 1 | 20 | python_numpy | 16.472 | 94.560 | 82.6% [81.7%, 83.5%] |
| 1 | 100 | c11 | 66.115 | 65.601 | -0.8% [-1.8%, 0.3%] |
| 1 | 100 | cpp17 | 69.407 | 74.632 | 7.0% [3.5%, 10.0%] |
| 1 | 100 | rust | 66.457 | 67.754 | 1.9% [-1.1%, 6.3%] |
| 1 | 100 | go | 70.517 | 93.833 | 24.8% [18.4%, 30.1%] |
| 1 | 100 | python_numpy | 67.489 | 110.555 | 39.0% [36.4%, 41.2%] |
| 1 | 500 | c11 | 316.028 | 313.668 | -0.8% [-2.0%, 0.3%] |
| 1 | 500 | cpp17 | 319.720 | 326.050 | 1.9% [-0.1%, 4.0%] |
| 1 | 500 | rust | 313.625 | 312.658 | -0.3% [-1.6%, 1.1%] |
| 1 | 500 | go | 315.766 | 430.300 | 26.6% [25.6%, 27.7%] |
| 1 | 500 | python_numpy | 315.150 | 181.035 | -74.1% [-79.9%, -67.9%] |
| 2 | 20 | c11 | 17.236 | 17.161 | -0.4% [-4.7%, 3.2%] |
| 2 | 20 | cpp17 | 16.979 | 25.204 | 32.6% [30.5%, 34.7%] |
| 2 | 20 | rust | 17.123 | 15.941 | -7.4% [-15.4%, -1.5%] |
| 2 | 20 | go | 16.469 | 21.051 | 21.8% [20.5%, 23.0%] |
| 2 | 20 | python_numpy | 17.078 | 99.486 | 82.8% [82.2%, 83.5%] |
| 2 | 100 | c11 | 68.978 | 70.321 | 1.9% [-2.1%, 6.3%] |
| 2 | 100 | cpp17 | 69.976 | 75.329 | 7.1% [1.1%, 12.5%] |
| 2 | 100 | rust | 69.481 | 69.150 | -0.5% [-5.6%, 4.2%] |
| 2 | 100 | go | 67.070 | 91.589 | 26.8% [24.2%, 29.9%] |
| 2 | 100 | python_numpy | 69.686 | 115.824 | 39.8% [37.7%, 42.1%] |
| 2 | 500 | c11 | 319.153 | 316.287 | -0.9% [-2.9%, 1.1%] |
| 2 | 500 | cpp17 | 314.469 | 331.732 | 5.2% [3.6%, 7.0%] |
| 2 | 500 | rust | 320.094 | 319.705 | -0.1% [-2.0%, 1.6%] |
| 2 | 500 | go | 321.669 | 432.330 | 25.6% [23.6%, 27.1%] |
| 2 | 500 | python_numpy | 315.766 | 176.196 | -79.2% [-86.7%, -71.6%] |

## Resident FP32 ONNX classification

Shorthand AIRuntime, direct C++ and Python use ONNX Runtime 1.30.0, with 12 balanced three-way process blocks per session and cell. The resident metric includes preprocessing, inference, validation, top-3 and harness overhead. The process measure also includes startup, model loading, warmups and report I/O. RSS is the median of each process maximum.

| Session | Batch/threads | Runner | Median resident µs/image | Median process ms | Median peak RSS MiB |
| ---: | --- | --- | ---: | ---: | ---: |
| 1 | b1-t1 | native | 2.508 | 78.073 | 29.40 |
| 1 | b1-t1 | cpp_onnx | 1.733 | 50.274 | 24.82 |
| 1 | b1-t1 | python_onnx | 23.170 | 401.853 | 54.97 |
| 1 | b16-t1 | native | 0.529 | 52.938 | 29.32 |
| 1 | b16-t1 | cpp_onnx | 0.374 | 33.347 | 24.77 |
| 1 | b16-t1 | python_onnx | 1.788 | 157.760 | 54.10 |
| 1 | b32-t1 | native | 0.451 | 50.443 | 29.39 |
| 1 | b32-t1 | cpp_onnx | 0.329 | 32.362 | 24.87 |
| 1 | b32-t1 | python_onnx | 1.039 | 149.697 | 54.09 |
| 1 | b16-t2 | native | 0.531 | 53.130 | 29.35 |
| 1 | b16-t2 | cpp_onnx | 0.374 | 35.330 | 24.85 |
| 1 | b16-t2 | python_onnx | 1.853 | 167.582 | 54.21 |
| 1 | b16-t4 | native | 0.509 | 53.128 | 29.50 |
| 1 | b16-t4 | cpp_onnx | 0.375 | 35.054 | 25.00 |
| 1 | b16-t4 | python_onnx | 1.848 | 163.275 | 54.33 |
| 2 | b1-t1 | native | 2.500 | 76.188 | 29.40 |
| 2 | b1-t1 | cpp_onnx | 1.738 | 50.052 | 24.83 |
| 2 | b1-t1 | python_onnx | 22.328 | 396.623 | 54.96 |
| 2 | b16-t1 | native | 0.500 | 51.760 | 29.27 |
| 2 | b16-t1 | cpp_onnx | 0.389 | 32.662 | 24.77 |
| 2 | b16-t1 | python_onnx | 1.772 | 150.697 | 54.16 |
| 2 | b32-t1 | native | 0.440 | 53.917 | 29.38 |
| 2 | b32-t1 | cpp_onnx | 0.329 | 34.909 | 24.87 |
| 2 | b32-t1 | python_onnx | 1.013 | 156.133 | 54.09 |
| 2 | b16-t2 | native | 0.528 | 53.874 | 29.37 |
| 2 | b16-t2 | cpp_onnx | 0.374 | 34.084 | 24.87 |
| 2 | b16-t2 | python_onnx | 1.855 | 160.995 | 54.22 |
| 2 | b16-t4 | native | 0.553 | 54.982 | 29.48 |
| 2 | b16-t4 | cpp_onnx | 0.380 | 34.933 | 25.05 |
| 2 | b16-t4 | python_onnx | 1.839 | 159.581 | 54.33 |

## Static FP32 affine AOT

Six balanced three-runner orders per session and batch, with 8,192 timed calls per process. The generated C++17 kernel and direct ONNX Runtime use the same deterministic nonzero buffers. The timing boundary is resident calls, excluding compilation and model initialization. This is an experimental generated-kernel comparison. The model has a single MatMul and Add.

| Session | Batch | Baseline | AOT µs/vector | Baseline µs/vector | Paired AOT/baseline ratio and observed range |
| ---: | ---: | --- | ---: | ---: | --- |
| 1 | 1 | ort_all | 0.2467 | 1.2563 | 0.194 [0.191, 0.209] |
| 1 | 1 | ort_basic | 0.2467 | 1.2293 | 0.202 [0.188, 0.217] |
| 1 | 16 | ort_all | 0.2475 | 0.1286 | 1.918 [1.803, 2.243] |
| 1 | 16 | ort_basic | 0.2475 | 0.1268 | 1.885 [1.846, 2.429] |
| 1 | 32 | ort_all | 0.2389 | 0.0956 | 2.493 [2.417, 2.815] |
| 1 | 32 | ort_basic | 0.2389 | 0.0928 | 2.597 [2.532, 2.683] |
| 2 | 1 | ort_all | 0.2419 | 1.2525 | 0.193 [0.186, 0.224] |
| 2 | 1 | ort_basic | 0.2419 | 1.2539 | 0.196 [0.175, 0.219] |
| 2 | 16 | ort_all | 0.2471 | 0.1359 | 1.786 [1.600, 1.924] |
| 2 | 16 | ort_basic | 0.2471 | 0.1317 | 1.872 [1.823, 2.000] |
| 2 | 32 | ort_all | 0.2494 | 0.0961 | 2.597 [2.523, 2.684] |
| 2 | 32 | ort_basic | 0.2494 | 0.0923 | 2.689 [2.575, 2.985] |

## Energy and scope

Joules per inference are unavailable. The runner exposed no qualified package counter and no compatible validated energy-calibration profile. All timing and instruction counts are published as execution evidence. This campaign covers small CPU inference workloads on one machine and does not cover training, GPU, LLM inference, MLIR lowering or machine-to-machine replication.

## Data and reproduction

- [Source summary CSV](source.csv)
- [Resident summary CSV](resident.csv)
- [Resident paired intervals CSV](resident-paired.csv)
- [AOT summary CSV](aot.csv)

All 10,948 per-bundle artifact hash entries were independently checked. The full capture includes the protocol fixed before capture, runner command script, per-sample outputs, toolchain information, capability probe and the binary manifests.
