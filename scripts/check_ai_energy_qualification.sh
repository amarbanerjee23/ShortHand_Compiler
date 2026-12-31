#!/usr/bin/env bash
set -Eeuo pipefail
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/src"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT
CXX_BIN="${CXX:-c++}"
export ORT_DISABLE_TELEMETRY=1
# Intentional vector splitting follows the existing native evidence gates.
read -r -a FLAGS <<< "${AI_ENERGY_CXXFLAGS:--std=c++17 -O1 -Wall -Wextra -Wpedantic -Werror}"
EXE_SUFFIX=""
HOST_OS="$(uname -s | tr -d '\r')"
case "${HOST_OS}" in
  MINGW*|MSYS*|CYGWIN*|UCRT*|Windows_NT*) EXE_SUFFIX=".exe" ;;
esac
if [[ -n "${MSYSTEM:-}" || "${OS:-}" == "Windows_NT" ]]; then
  EXE_SUFFIX=".exe"
fi
DL_LIBS=()
if [[ "${HOST_OS}" == Linux ]]; then DL_LIBS=(-ldl); fi
ENERGY_SOURCES=("${SRC_DIR}/ai_runtime/ExecutionPlan.cpp" "${SRC_DIR}/ai_runtime/energy/"*.cpp "${SRC_DIR}/ai_runtime/training/TrainingQualification.cpp" "${SRC_DIR}/module/Sha256.cpp")
"${CXX_BIN}" "${FLAGS[@]}" -pthread -I"${ROOT_DIR}" "${ROOT_DIR}/tests/ai_energy/test_energy.cpp" "${ENERGY_SOURCES[@]}" ${DL_LIBS[@]+"${DL_LIBS[@]}"} -o "${WORK_DIR}/test_energy${EXE_SUFFIX}"
"${WORK_DIR}/test_energy${EXE_SUFFIX}" "${WORK_DIR}/counters"
"${CXX_BIN}" "${FLAGS[@]}" -pthread -I"${ROOT_DIR}" "${ROOT_DIR}/tests/ai_energy/test_training_workers.cpp" -o "${WORK_DIR}/test_training_workers${EXE_SUFFIX}"
"${WORK_DIR}/test_training_workers${EXE_SUFFIX}"

# Host-only regression uses a deterministic prepared-session test double.
# It is additional coverage, never a replacement for mandatory real ONNX tests.
HOST_LINK_FLAGS=("-Wl,--gc-sections")
if [[ "${HOST_OS}" == Darwin ]]; then
  HOST_LINK_FLAGS=("-Wl,-dead_strip")
elif [[ -n "${EXE_SUFFIX}" ]]; then
  HOST_LINK_FLAGS=("-fuse-ld=lld" "-Wl,--gc-sections")
fi
"${CXX_BIN}" "${FLAGS[@]}" -DSHORTHAND_APPLICATION_HOST_ONLY -ffunction-sections -fdata-sections -pthread -I"${ROOT_DIR}" \
  "${ROOT_DIR}/tests/ai_application/test_classification_host.cpp" \
  "${SRC_DIR}/ai_runtime/ApplicationQualification.cpp" "${SRC_DIR}/ai_runtime/AI_Types.cpp" \
  "${HOST_LINK_FLAGS[@]}" -o "${WORK_DIR}/test_classification_host${EXE_SUFFIX}"
"${WORK_DIR}/test_classification_host${EXE_SUFFIX}"

SDK_FLAGS=(-DSHORTHAND_HAS_ONNXRUNTIME=0)
SDK_LIBS=()
if [[ "${SHORTHAND_AI_ENERGY_REQUIRE_ONNX:-0}" == 1 ]]; then
  [[ -s "${ONNXRUNTIME_ROOT:?mandatory real SDK required}/include/onnxruntime_cxx_api.h" ]]
  SDK_FLAGS=(-DSHORTHAND_HAS_ONNXRUNTIME=1 -I"${ONNXRUNTIME_ROOT}/include")
  if [[ -n "${EXE_SUFFIX}" ]]; then
    SDK_LIBS=(-L"${ONNXRUNTIME_ROOT}/lib" -lonnxruntime)
    export PATH="${ONNXRUNTIME_ROOT}/lib:${ONNXRUNTIME_ROOT}/bin:${PATH}"
    # Windows searches System32 before PATH; copy pinned SDK DLLs beside
    # executables built in WORK_DIR (e.g. test_benchmark_runtime.exe).
    for dll_dir in "${ONNXRUNTIME_ROOT}/lib" "${ONNXRUNTIME_ROOT}/bin"; do
      if [[ -d "${dll_dir}" ]]; then
        for dll in "${dll_dir}"/*.dll; do
          if [[ -f "${dll}" ]]; then
            cp -f "${dll}" "${WORK_DIR}/"
          fi
        done
      fi
    done
  else
    SDK_LIBS=(-L"${ONNXRUNTIME_ROOT}/lib" "-Wl,-rpath,${ONNXRUNTIME_ROOT}/lib" -lonnxruntime)
    if [[ "$(uname -s)" == Darwin ]]; then
      export DYLD_LIBRARY_PATH="${ONNXRUNTIME_ROOT}/lib:${DYLD_LIBRARY_PATH:-}"
    fi
  fi
fi

TOOL="${SHORTHAND_AI_QUALIFY_BIN:-${WORK_DIR}/shorthand_ai_qualify${EXE_SUFFIX}}"
MEASURE="${SHORTHAND_C3ECO_MEASURE_BIN:-${WORK_DIR}/shorthand_c3eco_measure${EXE_SUFFIX}}"
if [[ -z "${SHORTHAND_AI_QUALIFY_BIN:-}" ]]; then
  "${CXX_BIN}" "${FLAGS[@]}" -pthread -DSHORTHAND_C3ECO_ASSESS_LIBRARY \
    "-DSHORTHAND_QUALIFICATION_REVISION=\"$(git -C "${ROOT_DIR}" rev-parse HEAD)\"" "${SDK_FLAGS[@]}" \
    "${SRC_DIR}/ai_runtime/QualificationMain.cpp" "${SRC_DIR}/ai_runtime/Qualification.cpp" "${SRC_DIR}/ai_runtime/OnnxArtifact.cpp" \
    "${SRC_DIR}/ai_runtime/ApplicationQualification.cpp" "${SRC_DIR}/serving/ServingRuntime.cpp" \
    "${SRC_DIR}/ai_runtime/AI_Runtime.cpp" "${SRC_DIR}/ai_runtime/AI_Backend.cpp" \
    "${SRC_DIR}/ai_runtime/AI_Types.cpp" "${SRC_DIR}/ai_runtime/AI_Telemetry.cpp" \
    "${SRC_DIR}/ai_runtime/backends/"*.cpp "${ENERGY_SOURCES[@]}" \
    "${SRC_DIR}/evidence/CertificationAssessment.cpp" "${SRC_DIR}/evidence/C3EcoAssessmentScoring.cpp" \
    ${SDK_LIBS[@]+"${SDK_LIBS[@]}"} ${DL_LIBS[@]+"${DL_LIBS[@]}"} -o "${TOOL}"
fi
if [[ -z "${SHORTHAND_C3ECO_MEASURE_BIN:-}" ]]; then
  "${CXX_BIN}" "${FLAGS[@]}" "${SRC_DIR}/evidence/MeasurementWorkbook.cpp" -o "${MEASURE}"
fi

python3 "${ROOT_DIR}/tests/ai_energy/test_qualification.py" "${ROOT_DIR}" "${TOOL}" "${WORK_DIR}" "${MEASURE}" "${SHORTHAND_AI_ENERGY_REQUIRE_ONNX:-0}"
python3 "${ROOT_DIR}/tests/ai_application/test_application.py" "${ROOT_DIR}" "${TOOL}" "${WORK_DIR}" "${SHORTHAND_AI_ENERGY_REQUIRE_ONNX:-0}"
python3 "${ROOT_DIR}/tests/ai_application/test_comparison_evidence.py" "${ROOT_DIR}" "${TOOL}" "${WORK_DIR}"

# PR98 family execution: deterministic fixtures prove CPU runtime mechanics only.
# They do not substitute for held-out task quality or calibrated energy evidence.
FAMILY_DIR="${WORK_DIR}/family-fixtures"
python3 "${ROOT_DIR}/tests/ai_benchmark/create_family_fixtures.py" "${FAMILY_DIR}"
FAMILY_TEST="${WORK_DIR}/test_benchmark_runtime${EXE_SUFFIX}"
"${CXX_BIN}" "${FLAGS[@]}" -pthread -I"${ROOT_DIR}" "${SDK_FLAGS[@]}" \
  "${ROOT_DIR}/tests/ai_benchmark/test_benchmark_runtime.cpp" \
  "${SRC_DIR}/ai_runtime/AI_Runtime.cpp" "${SRC_DIR}/ai_runtime/AI_Backend.cpp" \
  "${SRC_DIR}/ai_runtime/AI_Types.cpp" "${SRC_DIR}/ai_runtime/AI_Telemetry.cpp" \
  "${SRC_DIR}/ai_runtime/backends/"*.cpp ${SDK_LIBS[@]+"${SDK_LIBS[@]}"} -o "${FAMILY_TEST}"
"${FAMILY_TEST}" "${SHORTHAND_AI_ENERGY_REQUIRE_ONNX:-0}" \
  "${FAMILY_DIR}/retrieval.onnx" "${FAMILY_DIR}/detection.onnx" "${FAMILY_DIR}/quantized.onnx"
python3 "${ROOT_DIR}/scripts/validate_ai_benchmark_suite.py" "${ROOT_DIR}/tests/ai_benchmark/benchmark_suite_v1.json" "${ROOT_DIR}"
python3 "${ROOT_DIR}/tests/ai_benchmark/test_benchmark_contract.py" "${ROOT_DIR}"
if [[ -x "$(dirname "${TOOL}")/short_hand${EXE_SUFFIX}" ]]; then
  SHORTHAND_COMPILER_BIN="$(dirname "${TOOL}")/short_hand${EXE_SUFFIX}" python3 "${ROOT_DIR}/experiments/energy/workloads/test_workloads.py"
fi

echo 'PASS native CPU energy qualification, training, application comparison and PR98 AI family gate'
# The SDK disables vendor telemetry events via Ort::Env without mutating process env at static init.
if grep -Eq '\b(setenv|_putenv_s)\s*\(' "${SRC_DIR}/ai_runtime/backends/OnnxRuntimeBackend.cpp"; then
  echo "error: OnnxRuntimeBackend.cpp must not mutate process environment via setenv/_putenv_s" >&2
  exit 1
fi
grep -Fq 'value->DisableTelemetryEvents();' "${SRC_DIR}/ai_runtime/backends/OnnxRuntimeBackend.cpp"
