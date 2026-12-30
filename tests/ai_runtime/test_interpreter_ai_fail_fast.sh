#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BIN="${SHORTHAND_BIN:-${ROOT_DIR}/Compiler_new_ws/Short_Hand/build/short_hand}"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

cd "${ROOT_DIR}"

test -s "${ROOT_DIR}/models/demo.onnx"

# 1. aiinfer with empty model path must fail fast to stderr with [SHD7030] and plain guidance.
cat > "${WORK_DIR}/missing_path.short" <<'SHORT'
int x;
aiinfer("", "1,3", "0.1,0.2,0.3");
SHORT

set +e
"${BIN}" "${WORK_DIR}/missing_path.short" run >"${WORK_DIR}/missing_path.out" 2>"${WORK_DIR}/missing_path.err"
status=$?
set -e
if [[ "${status}" -ne 1 ]]; then
  echo "error: expected exit code 1 for empty aiinfer path, got ${status}" >&2
  exit 1
fi
grep -Fq "[SHD7030]" "${WORK_DIR}/missing_path.err"
grep -Fq "missing_model_path" "${WORK_DIR}/missing_path.err"
grep -Fq "Next step:" "${WORK_DIR}/missing_path.err"
if grep -Fq "AI inference error:" "${WORK_DIR}/missing_path.out"; then
  echo "error: aiinfer error should not be written to stdout" >&2
  exit 1
fi

# 2. aiinfer with all devices denied must fail fast with no_execution_ready_hardware_backend guidance.
cat > "${WORK_DIR}/no_backend.short" <<'SHORT'
int x;
aiinfer("models/demo.onnx", "1,3", "0.1,0.2,0.3");
SHORT

set +e
SHORTHAND_DEVICE_DENY=cpu,gpu,tpu,npu SHORTHAND_ALLOW_CPU_FALLBACK=0 \
  "${BIN}" "${WORK_DIR}/no_backend.short" run >"${WORK_DIR}/no_backend.out" 2>"${WORK_DIR}/no_backend.err"
status=$?
set -e
if [[ "${status}" -ne 1 ]]; then
  echo "error: expected exit code 1 when no hardware backend is available, got ${status}" >&2
  exit 1
fi
grep -Fq "[SHD7030]" "${WORK_DIR}/no_backend.err"
grep -Fq "no_execution_ready_hardware_backend" "${WORK_DIR}/no_backend.err"
grep -Fq "No execution-ready hardware backend" "${WORK_DIR}/no_backend.err"
grep -Fq "Next step:" "${WORK_DIR}/no_backend.err"

# 3. Untyped infer fallback must preserve machine-readable tokens and add plain guidance + placeholder warning.
SHORTHAND_DEVICE_DENY=cpu,gpu,tpu,npu SHORTHAND_ALLOW_CPU_FALLBACK=0 \
  "${BIN}" "${ROOT_DIR}/Compiler_new_ws/Short_Hand/examples/ai_library_abstraction.short" run \
  >"${WORK_DIR}/fallback.out" 2>"${WORK_DIR}/fallback.err"
grep -Fq "AI inference fallback:" "${WORK_DIR}/fallback.out"
grep -Fq "runtime_backend=fallback" "${WORK_DIR}/fallback.out"
grep -Fq "inference_status=not_executed" "${WORK_DIR}/fallback.out"
grep -Fq "reason=backend_not_available" "${WORK_DIR}/fallback.out"
grep -Fq "Next step:" "${WORK_DIR}/fallback.out"
grep -Fq "zero-filled placeholder input tensor" "${WORK_DIR}/fallback.err"

# 4. Untyped infer with runtime unexecuted model/tensor declarations must fail fast with [SHD7004].
cat > "${WORK_DIR}/unexecuted_model.short" <<'SHORT'
int flag;
flag = 0;
if (flag == 1) {
  model m {
    format onnx;
    path "models/demo.onnx";
    task "demo";
    precision int8;
    input_shape "1,3";
    output_shape "1,3";
    backend_preference onnxruntime_cpu, fallback;
    compact true;
    quality_guardrail accuracy >= 90;
  };
}
tensor t float "1,3";
infer m(t) -> out;
SHORT

set +e
"${BIN}" "${WORK_DIR}/unexecuted_model.short" run >"${WORK_DIR}/unexec_m.out" 2>"${WORK_DIR}/unexec_m.err"
status=$?
set -e
if [[ "${status}" -ne 1 ]]; then
  echo "error: expected exit code 1 for unexecuted model declaration, got ${status}" >&2
  exit 1
fi
grep -Fq "[SHD7004]" "${WORK_DIR}/unexec_m.err"
grep -Fq "unknown_model" "${WORK_DIR}/unexec_m.err"
grep -Fq "Next step:" "${WORK_DIR}/unexec_m.err"

cat > "${WORK_DIR}/unexecuted_tensor.short" <<'SHORT'
int flag;
flag = 0;
model m {
  format onnx;
  path "models/demo.onnx";
  task "demo";
  precision int8;
  input_shape "1,3";
  output_shape "1,3";
  backend_preference onnxruntime_cpu, fallback;
  compact true;
  quality_guardrail accuracy >= 90;
};
if (flag == 1) {
  tensor t float "1,3";
}
infer m(t) -> out;
SHORT

set +e
"${BIN}" "${WORK_DIR}/unexecuted_tensor.short" run >"${WORK_DIR}/unexec_t.out" 2>"${WORK_DIR}/unexec_t.err"
status=$?
set -e
if [[ "${status}" -ne 1 ]]; then
  echo "error: expected exit code 1 for unexecuted tensor declaration, got ${status}" >&2
  exit 1
fi
grep -Fq "[SHD7004]" "${WORK_DIR}/unexec_t.err"
grep -Fq "unknown_tensor" "${WORK_DIR}/unexec_t.err"
grep -Fq "Next step:" "${WORK_DIR}/unexec_t.err"

# 5. Live ONNX Runtime CPU checks when the binary was built with ONNX Runtime enabled.
set +e
"${BIN}" "${ROOT_DIR}/Compiler_new_ws/Short_Hand/examples/ai_infer.short" run \
  >"${WORK_DIR}/demo_ai_infer.out" 2>"${WORK_DIR}/demo_ai_infer.err"
demo_status=$?
set -e

if [[ "${demo_status}" -eq 0 ]]; then
  grep -Fq "AI inference output: 0.1 0.2 0.3" "${WORK_DIR}/demo_ai_infer.out"

  "${BIN}" "${ROOT_DIR}/Compiler_new_ws/Short_Hand/examples/ai_library_abstraction.short" run \
    >"${WORK_DIR}/demo_abstraction.out" 2>"${WORK_DIR}/demo_abstraction.err"
  grep -Fq "AI inference success: model=classifier runtime_backend=onnxruntime_cpu" "${WORK_DIR}/demo_abstraction.out"
  grep -Fq "zero-filled placeholder input tensor" "${WORK_DIR}/demo_abstraction.err"
  grep -Fq "discarded 3 output tensor value(s)" "${WORK_DIR}/demo_abstraction.err"

  # Untyped infer with missing ONNX file must fail fast to stderr with [SHD7030] and exit 1.
  cat > "${WORK_DIR}/missing_file_infer.short" <<'SHORT'
int x;
model m {
  format onnx;
  path "models/nonexistent_fixture.onnx";
  task "demo";
  precision int8;
  input_shape "1,3";
  output_shape "1,3";
  backend_preference onnxruntime_cpu, fallback;
  compact true;
  quality_guardrail accuracy >= 90;
};
tensor t float "1,3";
infer m(t) -> out;
SHORT

  set +e
  "${BIN}" "${WORK_DIR}/missing_file_infer.short" run >"${WORK_DIR}/missing_file.out" 2>"${WORK_DIR}/missing_file.err"
  mf_status=$?
  set -e
  if [[ "${mf_status}" -ne 1 ]]; then
    echo "error: expected exit code 1 for missing ONNX file in untyped infer, got ${mf_status}" >&2
    exit 1
  fi
  grep -Fq "[SHD7030]" "${WORK_DIR}/missing_file.err"
  grep -Fq "Next step:" "${WORK_DIR}/missing_file.err"
  if grep -Fq "AI inference error:" "${WORK_DIR}/missing_file.out"; then
    echo "error: untyped infer hard error should not be written to stdout" >&2
    exit 1
  fi
else
  # Fallback-only build (no ONNX Runtime compiled in): ai_infer must fail fast with plain guidance.
  if [[ "${demo_status}" -ne 1 ]]; then
    echo "error: expected exit code 1 without ONNX Runtime, got ${demo_status}" >&2
    exit 1
  fi
  grep -Fq "[SHD7030]" "${WORK_DIR}/demo_ai_infer.err"
  grep -Fq "Next step:" "${WORK_DIR}/demo_ai_infer.err"
fi

echo "PASS interpreter AI fail-fast diagnostics and demo ONNX fixture checks"
