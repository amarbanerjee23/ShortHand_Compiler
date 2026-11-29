# Reproduce the extended CPU inference benchmark

Use a Linux x86-64 host with four available logical CPUs in the declared
affinity set. The original runs used CPU 2 for the single-CPU captures and
CPUs 2–5 for the resident ONNX capture. For another host, record the changed
affinity and treat the result as a replication.

Build the release targets `short_hand` and `shorthand_ai_qualify` with
ONNX Runtime CPU enabled, using the verified 1.30.0 SDK from
`scripts/install_ci_onnxruntime_cpu.sh`. The original build used LLVM 19 with
MLIR disabled. Use Clang 19, Rust, Go, Valgrind 3.24, GNU time and the locked
CPython 3.12 dependencies in
`tests/ai_application/requirements-ai-baseline-linux-x64-py312.txt` and
`experiments/aot/requirements-linux-x64-py312.txt`.

From the Git repository root, use a fresh existing output directory and
absolute tool paths:

```sh
campaign=experiments/energy/results/2026-11-29-extended
bash "$campaign/run-campaign.sh" /absolute/output /absolute/build /absolute/sdk /absolute/python /usr/bin/time
PYTHONPATH=experiments/energy /absolute/python "$campaign/summarize.py" /absolute/output /absolute/tables
```

The campaign records the SDK and executable hashes and each runner records
its inputs and observations. The summarizer verifies the artifact digests
before exporting tables. The original capture retains the raw trials.
