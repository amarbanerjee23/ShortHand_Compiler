#!/usr/bin/env bash
set -euo pipefail
root=$(git rev-parse --show-toplevel)
cd "$root"
out=$(realpath "$1")
build=$(realpath "$2")
sdk=$(realpath "$3")
python=$4
timer=$5

"$python" experiments/energy/energy_status.py --output "$out/energy-status.json"
"$python" -m pip freeze > "$out/python-packages.txt"
sha256sum "$build/short_hand" "$build/shorthand_ai_qualify" "$sdk/lib/libonnxruntime.so" > "$out/binaries.sha256"
PYTHONPATH="$root/experiments/energy" "$python" - "$out" "$sdk" <<'PY'
from pathlib import Path
import sys
from runtime_state_of_practice import compile_cpp_baseline

compile_cpp_baseline(Path(sys.argv[1]) / 'cpp-build', 'clang++', sys.argv[2])
PY

for session in 1 2; do
    passes=(20 100 500)
    seed=108
    if [[ $session == 2 ]]; then
        passes=(500 20 100)
        seed=208
    fi
    for count in "${passes[@]}"; do
        taskset -c 2 "$python" experiments/energy/native_inference_comparison.py \
            --compiler "$build/short_hand" --lowering compile --passes "$count" \
            --pairs 20 --output "$out/source-s$session-p$count"
    done
    taskset -c 2-5 "$python" experiments/energy/resident_baselines.py run \
        --tool "$build/shorthand_ai_qualify" --cpp "$out/cpp-build/cpp-onnx-baseline" \
        --timer "$timer" --blocks 12 --seed "$seed" --output "$out/resident-s$session"
    taskset -c 2 "$python" experiments/aot/benchmark.py \
        --sdk "$sdk" --cxx clang++ --iterations 8192 --output "$out/aot-s$session"
done
