# VEDA-guided native compilation

This experiment asks whether a bounded dense inference graph compiled through Shorthand beats a specific native executable across the existing VEDA event-cost models. It consumes a static FP64 graph, emits ordinary Shorthand source, compiles five plans, and records the strongest counterexample for each native peer. It checks every prediction and the cumulative checksum on every native and instrumented launch. Python drives the experiment. The deployed inference binaries run independently of Python.

## Confirmed comparisons

Each entry is the maximum candidate-to-peer modelled cost ratio across both cache geometries and both frozen coefficient families, including their declared error allowances. A strict value below one qualifies only for that peer, input and pass count. Decimal ratios in this table are approximate. The archives retain exact fractions, worst-case coefficients and raw captures.

| Workload | Passes per process | Repository C11 | Repository C++17 | C11 OpenBLAS | Largest ratio among four hand-optimized GCC/Clang peers | All peers |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Optdigits | 1 | 0.9871 | 0.6566 | 0.8217 | 1.6987 | No dominance |
| Optdigits | 20 | 5.6000 | 1.0095 | 1.5708 | 6.1503 | No dominance |
| Dense MLP | 1 | — | — | 0.7512 | 1.1854 | No dominance |
| Dense MLP | 20 | — | — | 0.7723 | 1.3570 | No dominance |

On one pass over 1,797 held-out Optdigits rows, the worst ratios were exactly 1375/1393 for C11 and 1375/2094 for C++17. This implies conservative modelled event-cost savings of at least 1.29% and 34.33%, respectively, rounded down. Both the frozen executables and the new builds of the repository baselines passed these comparisons. Accuracy remained 89.37%. The GCC and Clang PGO controls each admitted a counterexample on every workload. At 20 passes, even the repository C++17 control admits one. The deterministic 127-row, three-layer MLP tests different dimensions and nonlinearities. It has no labelled accuracy claim.

The 368 fresh-process Cachegrind captures cover search, independent confirmation, and repeated executions of the identical binary. The compact and large cache configurations come from the [VEDA collection protocol](../veda/collect.py). Both the unconstrained nonnegative additive family and the bounded sensitivity family with independent ±10% relative error are evaluated against the observed counter envelopes. The units are abstract. Missing mechanisms include leakage, DRAM energy, system software and device power. The bounds apply to these observed envelopes and declared models. Each campaign passed its controls and budgets. No candidate qualified for automatic export against all peers.

## Compilation and attribution

* The supported graph is a fixed-size sequential chain of up to 16 affine layers, optional ReLU and first-maximum classification. Dimensions, array sizes, finite constants and checksum bounds are validated. External bundles require independent scalar output agreement. A general Shorthand program still uses its normal compilation pipeline.
* The materialized plan is the control. The fused plan streams a single-use input row and feeds the final score directly into argmax. A lifetime calculation assigns intermediate vectors to two alternating buffers. Multi-pass execution retains inputs and rotates the row order on each pass. Four-output tiling exposes independent FP64 lanes while keeping the accumulation order within each output. Scalar cleanup handles odd widths.
* The optional compiler mode `short_hand program.short compile-veda` generates bitcode with a weak byte-reader fallback. Linking the Linux provider in `inline_input.c` with LTO enables direct stdio access. The experiment compares that link with and without dropping unused startup dependencies. The default compile path continues to use its standard reader. Neither source parsing nor runtime ABI requires a change.
* In one-pass Optdigits, large-cache search repeat 0, the original program incurred 14,577 last-level write misses attributed to `main`. Streaming reduced this to 201. Direct byte reads reduced total indirect branches from 277,313 in the tiled plan to 16,250. Dropping unused link dependencies reduced indirect branch mispredictions from 1,116 to 191. The winning binary contains eight packed FP64 multiply and eight packed add instructions in its static `main` disassembly. Raw profiles preserve unknown symbols and function self-counts reconcile to whole-process totals. These counts do not isolate an individual source line.
* The independent C and C++ arms use a contiguous row-major kernel, optimized input parsing, per-layer buffer reuse, GCC or Clang LTO and PGO on separate deterministic inputs. The single-threaded OpenBLAS arm uses transposed DGEMV. Every arm performs the same full-process input/output contract. Library floating-point kernels can use different reduction orders. Acceptance checks the ordered class outputs and checksum, without asserting bitwise equality of intermediate library scores.

## Selection and validation

Each plan has at least 100 randomized fresh-process native timing observations, with nearest-rank p99, plus a separate GNU time peak RSS sample. Search filters on the declared budgets and minimizes the worst exact ratio over the finite surviving catalog by adding the active worst counterexample. Confirmation reruns the frozen choice and all comparison peers. An overlapping identical-binary counter envelope is required on both geometries. The published exploratory budgets were 1,000 ms p99 and 131,072 KiB RSS. They are selection constraints, not production service objectives. Twenty passes share a process within one launch.

A separate Lackey trace experiment simulates two explicitly defined in-order virtual cores. Both use a direct-mapped write-allocate data cache with 64-byte lines, one issue tick per instruction, blocking loads, and a FIFO store buffer drained at exit. Compact uses 256 sets, two store slots and a 24-tick miss. Wide uses 1,024 sets, eight slots and a 64-tick miss. An overlapping load waits for a pending store to its line. On the one-pass MLP, the tiled Shorthand binary required 783,639 compact ticks versus 1,317,284 for a separately built GCC C11 LTO control without PGO. The wide-core counts were 858,598 and 1,340,688. This is a deterministic trace model with synthetic latencies. The model omits speculation, real core timing, coherence, instruction caches and energy coefficients. See [virtual-core receipts](results/mlp-virtual.json).

The independent-reference evaluator requires a separately frozen dimensional model, matching architecture, event protocol, functional unit and energy boundary, held-out workload families and sessions, positive measured intervals, and passing identical-binary controls. It reports the maximum observed relative error over the supplied intervals. Independently reviewed source records are required before using this as empirical validation. The repository wall-meter run has four failed control cells and no matching per-window event vectors. Physical model discrepancy and VEDA-3 qualification therefore remain open. These results supply no hardware joules per inference or electricity-saving percentage.

## Reproduction

Run from the repository root on Linux x86-64 with a built Shorthand compiler, Python 3.10+, GCC/G++, matching LLVM Clang/Clang++ and llvm-profdata, LLD, Valgrind with Cachegrind and Lackey, GNU time, binutils, pkg-config, OpenBLAS development files and GMP development files. Put the selected LLVM binaries first on PATH. The recorded runs used a single pinned AMD EPYC logical CPU. Independent runs can change executable layout, library versions, counters and native latency.

```sh
D=experiments/energy/veda_cc
c++ -std=c++17 -O2 experiments/energy/veda/solver.cpp -lgmpxx -lgmp -o /tmp/veda-solver
c++ -std=c++17 -O2 "$D/microarchitecture.cpp" -o /tmp/veda-trace
export SHORTHAND_COMPILER="$PWD/build/short_hand" VEDA_SOLVER=/tmp/veda-solver VEDA_SIMULATOR=/tmp/veda-trace
python3 -m unittest discover -s "$D" -v

# Pick an allowed logical CPU. Each work directory must be new.
cpu=$(python3 -c 'import os; print(min(os.sched_getaffinity(0)))')
for workload in optdigits mlp; do
  for passes in 1 20; do
    work="/tmp/veda-$workload-$passes"
    taskset -c "$cpu" python3 "$D/study.py" "$work" --compiler "$SHORTHAND_COMPILER" \
      --solver "$VEDA_SOLVER" --workload "$workload" --passes "$passes" \
      --max-p99-ms 1000 --max-rss-kib 131072
    python3 "$D/evidence.py" pack "$work" "$work.zip.xz"
    python3 "$D/evidence.py" replay "$work.zip.xz" --solver "$VEDA_SOLVER"
  done
done
work=/tmp/veda-mlp-1/work
python3 "$D/simulate.py" "$work/sh-tiled-direct-lean" "$work/input.txt" "$work/oracle.stdout" /tmp/veda-trace
gcc -D_GNU_SOURCE -std=c11 -O3 -g -fno-fast-math -ffp-contract=off -march=x86-64-v2 -flto "$work/gcc-c11.c" -o /tmp/veda-c11-lto
python3 "$D/simulate.py" /tmp/veda-c11-lto "$work/input.txt" "$work/oracle.stdout" /tmp/veda-trace
```

Use `--bundle DIRECTORY` in place of `--workload` for a graph.json, input.txt and oracle.stdout bundle. To inspect generated source independently, run `python3 experiments/energy/veda_cc/plans.py graph.json --plan tiled --passes 1`. Each [campaign archive](results/) contains its generated sources, input, graph, oracle, build log, timing samples, raw profiles, result matrices and counterexamples. Replay verifies the profile totals against the declared geometry, recomputes all model bounds using the C++ solver, and checks the selection and verdict.
