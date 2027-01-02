#!/usr/bin/env bash
set -euo pipefail

export ORT_DISABLE_TELEMETRY="${ORT_DISABLE_TELEMETRY:-1}"

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/src"
FIXTURE_B64="${ROOT_DIR}/tests/fixtures/onnx/identity_float32_v13.onnx.b64"
TEST_SRC="${ROOT_DIR}/tests/runtime/test_onnx_exit_teardown.cpp"

BUILD_DIR=""
SDK_DIR="${ONNXRUNTIME_ROOT:-}"
SANITIZERS=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --build)
      BUILD_DIR="$2"
      shift 2
      ;;
    --sdk)
      SDK_DIR="$2"
      shift 2
      ;;
    --sanitizers)
      SANITIZERS=1
      shift
      ;;
    *)
      echo "usage: $0 [--build DIR] [--sdk DIR] [--sanitizers]" >&2
      exit 2
      ;;
  esac
done

if [[ -z "${SDK_DIR}" ]]; then
  echo "error: test_onnx_exit_teardown requires ONNXRUNTIME_ROOT or --sdk" >&2
  exit 1
fi
if [[ ! -f "${SDK_DIR}/include/onnxruntime_cxx_api.h" || ! -d "${SDK_DIR}/lib" ]]; then
  echo "error: invalid ONNX Runtime SDK directory: ${SDK_DIR}" >&2
  exit 1
fi

WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

if base64 --help 2>&1 | grep -q -- '--decode'; then
  base64 --decode "${FIXTURE_B64}" > "${WORK_DIR}/identity.onnx"
else
  base64 -D "${FIXTURE_B64}" > "${WORK_DIR}/identity.onnx"
fi

if command -v sha256sum >/dev/null 2>&1; then
  MODEL_SHA256="$(sha256sum "${WORK_DIR}/identity.onnx" | awk '{print $1}')"
elif command -v shasum >/dev/null 2>&1; then
  MODEL_SHA256="$(shasum -a 256 "${WORK_DIR}/identity.onnx" | awk '{print $1}')"
else
  MODEL_SHA256="$(python3 -c 'import hashlib, pathlib, sys; print(hashlib.sha256(pathlib.Path(sys.argv[1]).read_bytes()).hexdigest())' "${WORK_DIR}/identity.onnx")"
fi

CXX_BIN="${CXX:-g++}"
EXTRA_FLAGS=()
if [[ "${SANITIZERS}" == "1" ]]; then
  EXTRA_FLAGS=(-O1 -g "-fsanitize=address,undefined" -fno-sanitize-recover=all -fno-omit-frame-pointer)
else
  EXTRA_FLAGS=(-O2)
fi

BIN="${WORK_DIR}/test_onnx_exit_teardown"

if [[ -n "${BUILD_DIR}" ]]; then
  RUNTIME_LIB="${BUILD_DIR}/libshorthand_runtime.a"
  if [[ ! -f "${RUNTIME_LIB}" ]]; then
    echo "error: runtime archive not found: ${RUNTIME_LIB}" >&2
    exit 1
  fi
  if [[ "${SANITIZERS}" == "1" ]]; then
    if ! nm -u "${RUNTIME_LIB}" | grep -F '__asan_' >/dev/null; then
      echo "error: sanitizer teardown test requires an instrumented runtime archive" >&2
      exit 1
    fi
  fi
  "${CXX_BIN}" -std=c++17 "${EXTRA_FLAGS[@]}" -Wall -Wextra -Wpedantic -Werror -pthread \
    -I"${SRC_DIR}" \
    "${TEST_SRC}" \
    "${RUNTIME_LIB}" \
    -L"${SDK_DIR}/lib" -Wl,-rpath,"${SDK_DIR}/lib" -lonnxruntime \
    -o "${BIN}"
else
  ABI_RENAMES=(
    -Dshort_runtime_reset=shimpl_runtime_reset
    -Dshort_runtime_model_count=shimpl_runtime_model_count
    -Dshort_runtime_tensor_count=shimpl_runtime_tensor_count
    -Dshort_runtime_contract_count=shimpl_runtime_contract_count
    -Dshort_runtime_measurement_count=shimpl_runtime_measurement_count
    -Dshort_runtime_infer_count=shimpl_runtime_infer_count
    -Dshort_runtime_infer_success_count=shimpl_runtime_infer_success_count
    -Dshort_runtime_infer_not_executed_count=shimpl_runtime_infer_not_executed_count
    -Dshort_runtime_infer_backend_unavailable_count=shimpl_runtime_infer_backend_unavailable_count
    -Dshort_runtime_infer_invalid_input_count=shimpl_runtime_infer_invalid_input_count
    -Dshort_runtime_last_infer_status=shimpl_runtime_last_infer_status
    -Dshort_runtime_last_infer_backend=shimpl_runtime_last_infer_backend
    -Dshort_runtime_last_infer_reason=shimpl_runtime_last_infer_reason
    -Dshort_runtime_last_infer_telemetry_json=shimpl_runtime_last_infer_telemetry_json
    -Dshort_runtime_infer_bridge_request_json=shimpl_runtime_infer_bridge_request_json
    -Dshort_runtime_observability_json=shimpl_runtime_observability_json
    -Dshort_runtime_prometheus_metrics=shimpl_runtime_prometheus_metrics
    -Dshort_runtime_otlp_spans_json=shimpl_runtime_otlp_spans_json
    -Dshort_ai_register_model=shimpl_ai_register_model
    -Dshort_ai_register_tensor=shimpl_ai_register_tensor
    -Dshort_greenai_register_contract=shimpl_greenai_register_contract
    -Dshort_greenai_record_measurement=shimpl_greenai_record_measurement
    -Dshort_ai_infer=shimpl_ai_infer
    -Dshort_ai_infer_f32=shimpl_ai_infer_f32
    -Dshort_ai_prepare_handle=shimpl_ai_prepare_handle
    -Dshort_ai_infer_f32_handle=shimpl_ai_infer_f32_handle
    -Dshort_ai_infer_legacy=shimpl_ai_infer_legacy
    -Dshorthand_ai_infer_typed=shimpl_ai_infer_typed
  )
  COMMON_DEFS=(
    -DSHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE=1
    -DSHORTHAND_HAS_ONNXRUNTIME=1
    -DSHORTHAND_HAS_TENSORRT=0
    -DSHORTHAND_HAS_OPENVINO=0
    -DSHORTHAND_HAS_LIBTORCH=0
    -DSHORTHAND_HAS_LLAMACPP=0
    -DSHORTHAND_HAS_OPENBLAS=0
    -DSHORTHAND_HAS_EIGEN=0
  )
  "${CXX_BIN}" -std=c++17 "${EXTRA_FLAGS[@]}" -Wall -Wextra -Wpedantic -Werror -pthread \
    "${COMMON_DEFS[@]}" "${ABI_RENAMES[@]}" \
    -I"${SRC_DIR}" -I"${SDK_DIR}/include" \
    -c "${SRC_DIR}/runtime/ShorthandRuntime.cpp" \
    -o "${WORK_DIR}/ShorthandRuntime.o"

  "${CXX_BIN}" -std=c++17 "${EXTRA_FLAGS[@]}" -Wall -Wextra -Wpedantic -Werror -pthread \
    "${COMMON_DEFS[@]}" \
    -I"${SRC_DIR}" -I"${SDK_DIR}/include" \
    "${TEST_SRC}" \
    "${WORK_DIR}/ShorthandRuntime.o" \
    "${SRC_DIR}/runtime/RuntimeThreadSafeFacade.cpp" \
    "${SRC_DIR}/runtime/AIRuntimeBridgeAdapter.cpp" \
    "${SRC_DIR}/module/Sha256.cpp" \
    "${SRC_DIR}/ai_runtime/AI_Types.cpp" \
    "${SRC_DIR}/ai_runtime/AI_Telemetry.cpp" \
    "${SRC_DIR}/ai_runtime/AI_Backend.cpp" \
    "${SRC_DIR}/ai_runtime/AI_Runtime.cpp" \
    "${SRC_DIR}/ai_runtime/backends/FallbackBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/OnnxRuntimeBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/TensorRTBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/OpenVINOBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/LibTorchBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/LlamaCppBackend.cpp" \
    -L"${SDK_DIR}/lib" -Wl,-rpath,"${SDK_DIR}/lib" -lonnxruntime \
    -o "${BIN}"
fi

for mode in cached handle immutable both; do
  LD_LIBRARY_PATH="${SDK_DIR}/lib:${LD_LIBRARY_PATH:-}" \
    "${BIN}" "${mode}" "${WORK_DIR}/identity.onnx" "${MODEL_SHA256}"
done

echo "PASS ONNX exit teardown regression (cached, handle, immutable, and combined without short_runtime_reset)"
