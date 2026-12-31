#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BIN="${SHORTHAND_BIN:-${ROOT_DIR}/Compiler_new_ws/Short_Hand/build/short_hand}"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

# 1. Demo ONNX fixture must exist and be self-contained.
DEMO_MODEL="${ROOT_DIR}/examples/models/demo_linear.onnx"
test -s "${DEMO_MODEL}"

# 2. ai_infer with empty model path must fail fast with [SHD7030] on stderr and exit 1.
cat > "${WORK_DIR}/missing_path.short" <<'SH'
int x;
aiinfer("", "1,3", "0.1,0.2,0.3");
SH

set +e
"${BIN}" "${WORK_DIR}/missing_path.short" run >"${WORK_DIR}/missing_path.out" 2>"${WORK_DIR}/missing_path.err"
STATUS=$?
set -e
if [[ "${STATUS}" -ne 1 ]]; then
  echo "expected exit status 1 for empty ai_infer model path, got ${STATUS}" >&2
  exit 1
fi
grep -q "\[SHD7030\]" "${WORK_DIR}/missing_path.err"
grep -q "missing_model_path" "${WORK_DIR}/missing_path.err"
grep -q "Next step:" "${WORK_DIR}/missing_path.err"

# 3. ai_infer when no hardware backend is available must fail fast with [SHD7030] and plain guidance.
cat > "${WORK_DIR}/no_backend.short" <<'SH'
int x;
aiinfer("examples/models/demo_linear.onnx", "1,3", "0.1,0.2,0.3");
SH

set +e
SHORTHAND_DEVICE_DENY=cpu,gpu,tpu,npu SHORTHAND_ALLOW_CPU_FALLBACK=0 \
  "${BIN}" "${WORK_DIR}/no_backend.short" run >"${WORK_DIR}/no_backend.out" 2>"${WORK_DIR}/no_backend.err"
STATUS=$?
set -e
if [[ "${STATUS}" -ne 1 ]]; then
  echo "expected exit status 1 for unavailable ai_infer backend, got ${STATUS}" >&2
  exit 1
fi
grep -q "\[SHD7030\]" "${WORK_DIR}/no_backend.err"
grep -q "no_execution_ready_hardware_backend" "${WORK_DIR}/no_backend.err"
grep -q "ONNXRUNTIME_ROOT" "${WORK_DIR}/no_backend.err"

# 4. Untyped infer with runtime-unexecuted model must fail fast with [SHD7004] on stderr and exit 1.
cat > "${WORK_DIR}/unknown_model.short" <<'SH'
int flag;
tensor image float "1,3";
flag = 0;
if (flag == 1) {
  model classifier {
    format onnx;
    path "examples/models/demo_linear.onnx";
    task "classification";
    precision float;
    input_shape "1,3";
    output_shape "1,3";
    backend_preference onnxruntime_cpu, fallback;
    compact true;
    quality_guardrail accuracy >= 90;
  };
}
infer classifier(image) -> result;
SH

set +e
"${BIN}" "${WORK_DIR}/unknown_model.short" run >"${WORK_DIR}/unknown_model.out" 2>"${WORK_DIR}/unknown_model.err"
STATUS=$?
set -e
if [[ "${STATUS}" -ne 1 ]]; then
  echo "expected exit status 1 for unknown_model in untyped infer, got ${STATUS}" >&2
  exit 1
fi
grep -q "\[SHD7004\]" "${WORK_DIR}/unknown_model.err"
grep -q "unknown_model" "${WORK_DIR}/unknown_model.err"
grep -q "Next step:" "${WORK_DIR}/unknown_model.err"

# 5. Untyped infer with runtime-unexecuted tensor must fail fast with [SHD7004] on stderr and exit 1.
cat > "${WORK_DIR}/unknown_tensor.short" <<'SH'
int flag;
model classifier {
  format onnx;
  path "examples/models/demo_linear.onnx";
  task "classification";
  precision float;
  input_shape "1,3";
  output_shape "1,3";
  backend_preference onnxruntime_cpu, fallback;
  compact true;
  quality_guardrail accuracy >= 90;
};
flag = 0;
if (flag == 1) {
  tensor image float "1,3";
}
infer classifier(image) -> result;
SH

set +e
"${BIN}" "${WORK_DIR}/unknown_tensor.short" run >"${WORK_DIR}/unknown_tensor.out" 2>"${WORK_DIR}/unknown_tensor.err"
STATUS=$?
set -e
if [[ "${STATUS}" -ne 1 ]]; then
  echo "expected exit status 1 for unknown_tensor in untyped infer, got ${STATUS}" >&2
  exit 1
fi
grep -q "\[SHD7004\]" "${WORK_DIR}/unknown_tensor.err"
grep -q "unknown_tensor" "${WORK_DIR}/unknown_tensor.err"
grep -q "Next step:" "${WORK_DIR}/unknown_tensor.err"

# 6. Untyped infer fallback must preserve fallback tokens, emit plain guidance, and warn about zero-filled input.
(
  cd "${ROOT_DIR}"
  SHORTHAND_DEVICE_DENY=cpu,gpu,tpu,npu SHORTHAND_ALLOW_CPU_FALLBACK=0 \
    "${BIN}" "${ROOT_DIR}/Compiler_new_ws/Short_Hand/examples/ai_library_abstraction.short" run \
    >"${WORK_DIR}/fallback.out" 2>"${WORK_DIR}/fallback.err"
)
grep -q "AI inference fallback:" "${WORK_DIR}/fallback.out"
grep -q "reason=backend_not_available" "${WORK_DIR}/fallback.out"
grep -q "AI inference guidance:" "${WORK_DIR}/fallback.out"
grep -q "ONNXRUNTIME_ROOT" "${WORK_DIR}/fallback.out"
grep -q "zero-filled placeholder input tensor" "${WORK_DIR}/fallback.err"

echo "PASS interpreter AI fail-fast and guidance tests"
