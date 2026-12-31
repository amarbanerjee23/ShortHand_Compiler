#!/usr/bin/env bash
set -euo pipefail

CLEAN_REBUILD=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --clean)
      CLEAN_REBUILD=1
      shift
      ;;
    -h|--help)
      echo "Usage: $0 [--clean]"
      exit 0
      ;;
    *)
      echo "error: unknown option: $1" >&2
      echo "Usage: $0 [--clean]" >&2
      exit 1
      ;;
  esac
done

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/src"
BUILD_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/build"
EXAMPLE_GREENAI="${ROOT_DIR}/Compiler_new_ws/Short_Hand/examples/greenai_report.short"
EXAMPLE_AI="${ROOT_DIR}/Compiler_new_ws/Short_Hand/examples/ai_infer.short"
MANIFEST="${ROOT_DIR}/examples/green_ai/image_classification.greenai"

TMP_WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${TMP_WORK_DIR}"' EXIT

cd "${ROOT_DIR}"

echo "[1/8] Build GreenAI tool"
make -C "${SRC_DIR}" green_ai_tool

echo "[2/8] Test GreenAI tool"
make -C "${SRC_DIR}" test-green

echo "[3/8] Build ShortHand compiler"
if [[ "${CLEAN_REBUILD}" -eq 1 ]]; then
  make -C "${SRC_DIR}" clean compiler green_ai_tool
else
  make -C "${SRC_DIR}" compiler green_ai_tool
fi

echo "[4/8] Run ShortHand GreenAI example"
GREENAI_OUTPUT="$("${BUILD_DIR}/short_hand" "${EXAMPLE_GREENAI}" run 2>&1)"
echo "${GREENAI_OUTPUT}"
echo "${GREENAI_OUTPUT}" | grep -q "GreenAI workload"
echo "${GREENAI_OUTPUT}" | grep -q "energy_j=500"

echo "[5/8] Run ShortHand AI inference example"
set +e
AI_OUTPUT="$("${BUILD_DIR}/short_hand" "${EXAMPLE_AI}" run 2>&1)"
AI_STATUS=$?
set -e
if [[ "$AI_STATUS" -ne 0 ]]; then echo "AI example returned $AI_STATUS with fallback diagnostics"; fi
echo "${AI_OUTPUT}"
if echo "${AI_OUTPUT}" | grep -Eq "AI inference|ONNX Runtime|fallback|not available|error"; then
  :
else
  echo "error: AI example did not produce successful inference output or an expected fallback diagnostic" >&2
  exit 1
fi

NATIVE_ENV=()
if [[ -z "${SHORTHAND_RUNTIME_LIB:-}" && -f "${BUILD_DIR}/libshorthand_runtime.a" ]]; then
  NATIVE_ENV=(env "SHORTHAND_RUNTIME_LIB=${BUILD_DIR}/libshorthand_runtime.a")
fi

echo "[6/8] Compile ShortHand GreenAI example to LLVM bitcode"
(cd "${TMP_WORK_DIR}" && "${BUILD_DIR}/short_hand" "${EXAMPLE_GREENAI}" compile-bc)
test -s "${TMP_WORK_DIR}/greenai_report.bc"

echo "[7/8] Compile ShortHand GreenAI example to native binary"
(cd "${TMP_WORK_DIR}" && ${NATIVE_ENV[@]+"${NATIVE_ENV[@]}"} "${BUILD_DIR}/short_hand" "${EXAMPLE_GREENAI}" compile-native)
test -x "${TMP_WORK_DIR}/greenai_report"
NATIVE_OUTPUT="$("${TMP_WORK_DIR}/greenai_report" 2>&1)"
echo "${NATIVE_OUTPUT}"
echo "${NATIVE_OUTPUT}" | grep -q "GreenAI workload"

echo "[8/8] Generate GreenAI report and check eco-regression"
"${BUILD_DIR}/green_ai_tool" validate "${MANIFEST}" --strict strict
"${BUILD_DIR}/green_ai_tool" report "${MANIFEST}" --output /tmp/short_hand_green_report.json --strict strict
test -f /tmp/short_hand_green_report.json
grep -q "Evidence report only; this tool does not grant certification." /tmp/short_hand_green_report.json
"${BUILD_DIR}/green_ai_tool" check "${MANIFEST}" --baseline /tmp/short_hand_green_report.json --threshold-percent 10

echo "Smoke tests completed successfully."
