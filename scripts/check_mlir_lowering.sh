#!/usr/bin/env bash
set -Eeuo pipefail
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIALECT_BUILD="${SHORTHAND_MLIR_BUILD_DIR:-${ROOT_DIR}/build-mlir}"
BUILD_DIR="${SHORTHAND_MLIR_SOURCE_BUILD_DIR:-${ROOT_DIR}/build-mlir-source}"
EXE_SUFFIX=""
case "$(uname -s | tr -d '\r')" in
  MINGW*|MSYS*|CYGWIN*|UCRT*|Windows_NT*) EXE_SUFFIX=".exe" ;;
esac
if [[ -n "${MSYSTEM:-}" || "${OS:-}" == "Windows_NT" ]]; then
  EXE_SUFFIX=".exe"
fi
LLVM_CONFIG="${LLVM_CONFIG:-$(command -v llvm-config-18 || command -v llvm-config-22 || command -v llvm-config || true)}"
[[ -x "${LLVM_CONFIG}" ]] || { echo "error: LLVM 18 or 22 is mandatory" >&2; exit 1; }
LLVM_VERSION="$("${LLVM_CONFIG}" --version | tr -d '\r')"
LLVM_MAJOR="${LLVM_VERSION%%.*}"
[[ "${LLVM_MAJOR}" == "18" || "${LLVM_MAJOR}" == "22" ]] || { echo "error: LLVM 18 or 22 is mandatory (got ${LLVM_VERSION})" >&2; exit 1; }
LLVM_BIN="$("${LLVM_CONFIG}" --bindir | tr -d '\r')"
LLVM_CMAKE="$("${LLVM_CONFIG}" --cmakedir | tr -d '\r')"
export PATH="${LLVM_BIN}:${PATH}"
export SHORTHAND_LLVM_CLANG="${LLVM_BIN}/clang++${EXE_SUFFIX}"
export SHORTHAND_LLVM_LLI="${LLVM_BIN}/lli${EXE_SUFFIX}"
if [[ -x "${LLVM_BIN}/llvm-objcopy${EXE_SUFFIX}" ]]; then
  SHORTHAND_LLVM_OBJCOPY="${LLVM_BIN}/llvm-objcopy${EXE_SUFFIX}"
else
  SHORTHAND_LLVM_OBJCOPY="$(command -v llvm-objcopy || true)"
fi
export SHORTHAND_LLVM_OBJCOPY
if [[ -x "${LLVM_BIN}/llvm-readobj${EXE_SUFFIX}" ]]; then
  SHORTHAND_LLVM_READOBJ="${LLVM_BIN}/llvm-readobj${EXE_SUFFIX}"
else
  SHORTHAND_LLVM_READOBJ="$(command -v llvm-readobj || true)"
fi
export SHORTHAND_LLVM_READOBJ
if [[ -x "${LLVM_BIN}/mlir-translate${EXE_SUFFIX}" ]]; then
  SHORTHAND_MLIR_TRANSLATE="${LLVM_BIN}/mlir-translate${EXE_SUFFIX}"
else
  SHORTHAND_MLIR_TRANSLATE="$(command -v mlir-translate-18 || command -v mlir-translate-22 || command -v mlir-translate || true)"
fi
export SHORTHAND_MLIR_TRANSLATE
for tool in cmake ninja python3 llc clang "${SHORTHAND_LLVM_CLANG}" "${SHORTHAND_LLVM_LLI}" "${SHORTHAND_LLVM_OBJCOPY}" "${SHORTHAND_LLVM_READOBJ}"; do
  if [[ -z "${tool}" ]] || ! command -v "${tool}" >/dev/null; then
    echo "error: mandatory lowering tool missing: ${tool}" >&2
    exit 1
  fi
done
if [[ -z "${ONNXRUNTIME_ROOT:-}" ]]; then
  ONNXRUNTIME_ROOT="${BUILD_DIR}/onnxruntime-1.30.0"
  bash "${ROOT_DIR}/scripts/install_ci_onnxruntime_cpu.sh" "${ONNXRUNTIME_ROOT}"
fi
[[ -s "${ONNXRUNTIME_ROOT}/include/onnxruntime_cxx_api.h" ]] || { echo "error: real ONNX SDK is mandatory" >&2; exit 1; }
# Child qualification scripts compile live probes against this same verified SDK.
export ONNXRUNTIME_ROOT
FLAGS=""
if [[ "${SHORTHAND_MLIR_SANITIZERS:-OFF}" == ON ]]; then FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"; fi
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DSHORTHAND_BUILD_TESTING=OFF -DSHORTHAND_BUILD_MLIR=ON -DSHORTHAND_MLIR_TESTING=OFF \
  -DMLIR_DIR="${MLIR_DIR:-${LLVM_CMAKE%/llvm}/mlir}" -DLLVM_CONFIG="${LLVM_CONFIG}" \
  -DSHORTHAND_ENABLE_ONNXRUNTIME=ON -DSHORTHAND_STRICT_OPTIONAL_BACKENDS=ON \
  -DONNXRUNTIME_ROOT="${ONNXRUNTIME_ROOT}" -DCMAKE_CXX_FLAGS="${FLAGS}" -DCMAKE_EXE_LINKER_FLAGS="${FLAGS}"
cmake --build "${BUILD_DIR}" --parallel 2 --target short_hand shorthand_runtime shorthand_ai_qualify shorthand_c3eco_measure
AI_ENERGY_CXXFLAGS="-std=c++17 -O1 -Wall -Wextra -Wpedantic -Werror ${FLAGS}" \
  SHORTHAND_AI_QUALIFY_BIN="${BUILD_DIR}/shorthand_ai_qualify${EXE_SUFFIX}" \
  SHORTHAND_C3ECO_MEASURE_BIN="${BUILD_DIR}/shorthand_c3eco_measure${EXE_SUFFIX}" \
  SHORTHAND_AI_ENERGY_REQUIRE_ONNX=1 bash "${ROOT_DIR}/scripts/check_ai_energy_qualification.sh"
python3 "${ROOT_DIR}/tests/mlir_lowering/test_source_lowering.py" "${ROOT_DIR}" "${BUILD_DIR}/short_hand${EXE_SUFFIX}" "${DIALECT_BUILD}/shorthand-opt${EXE_SUFFIX}" "${DIALECT_BUILD}/test/shorthand-lowering-probe${EXE_SUFFIX}"
python3 "${ROOT_DIR}/tests/mlir_lowering/test_runtime_lowering.py" "${ROOT_DIR}" "${BUILD_DIR}" "${DIALECT_BUILD}/test/shorthand-lowering-probe${EXE_SUFFIX}" "${ONNXRUNTIME_ROOT}"
python3 "${ROOT_DIR}/tests/mlir_lowering/test_source_tensors.py" "${ROOT_DIR}" "${BUILD_DIR}" "${ONNXRUNTIME_ROOT}"
python3 "${ROOT_DIR}/tests/ai_application/test_source_application.py" "${ROOT_DIR}" "${BUILD_DIR}/short_hand${EXE_SUFFIX}" "${BUILD_DIR}/shorthand_ai_qualify${EXE_SUFFIX}"
# The paired Python process requires an unsanitized runtime and the pinned
# Linux x86_64 CPython 3.12 baseline wheel lock. Source/native application
# paths above remain mandatory across all platforms and under ASan/LSan/UBSan.
if [[ "${SHORTHAND_MLIR_SANITIZERS:-OFF}" == OFF && "$(uname -s)" == Linux && "$(uname -m)" == x86_64 ]]; then
  bash "${ROOT_DIR}/scripts/check_ai_application_baselines.sh" "${BUILD_DIR}/shorthand_ai_qualify${EXE_SUFFIX}" "${BUILD_DIR}/application-baselines"
  "${BUILD_DIR}/application-baselines/venv/bin/python" "${ROOT_DIR}/experiments/energy/test_experiments.py" \
    --compiler "${BUILD_DIR}/short_hand${EXE_SUFFIX}" --clang "${SHORTHAND_LLVM_CLANG}" --tool "${BUILD_DIR}/shorthand_ai_qualify${EXE_SUFFIX}"
fi
echo "PASS verified SemanticIR MLIR LLVM composite execution and real runtime lowering gate"
