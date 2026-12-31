#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/src"
SHORTHAND_BIN="${SHORTHAND_BIN:-${ROOT_DIR}/Compiler_new_ws/Short_Hand/build/short_hand}"
CXX="${CXX:-g++}"
TOOL_FLAGS_TEXT="${SHORTHAND_TOOL_CXXFLAGS:--std=c++17 -O2 -Wall -Wextra -Wpedantic}"
TMP="$(mktemp -d)"
trap 'rm -rf "${TMP}"' EXIT

command -v "${CXX}" >/dev/null 2>&1 || { echo "error: C++ compiler unavailable for formatter/linter gate: ${CXX}" >&2; exit 1; }
[[ -x "${SHORTHAND_BIN}" ]] || { echo "error: ShortHand compiler unavailable for formatter parse-preservation gate: ${SHORTHAND_BIN}" >&2; exit 1; }

TOOL="${TMP}/shorthand_tool"
make -C "${SRC_DIR}/tooling" \
  BIN="${TOOL}" \
  CXX="${CXX}" \
  CXXFLAGS="${TOOL_FLAGS_TEXT}"
[[ -x "${TOOL}" ]] || { echo "error: formatter/linter build did not produce an executable" >&2; exit 1; }

MESSY="${ROOT_DIR}/tests/tooling/formatter_messy.short"
EXPECTED="${ROOT_DIR}/tests/tooling/formatter_expected.short"
FORMATTED="${TMP}/formatted.short"
FORMATTED_TWICE="${TMP}/formatted_twice.short"
FIXED="${TMP}/fixed.short"
LINT_JSON="${TMP}/lint.json"
CLEAN_JSON="${TMP}/clean.json"

# The formatter only claims preservation for parser-valid ShortHand source.
"${SHORTHAND_BIN}" "${MESSY}" parse >/dev/null
"${TOOL}" "${MESSY}" format --output "${FORMATTED}"
diff -u "${EXPECTED}" "${FORMATTED}"
"${SHORTHAND_BIN}" "${FORMATTED}" parse >/dev/null

# Determinism and idempotence are mandatory, not best-effort style properties.
"${TOOL}" "${FORMATTED}" format --output "${FORMATTED_TWICE}"
diff -u "${FORMATTED}" "${FORMATTED_TWICE}"

# Canonical input is lint-clean and the machine schema is stable.
"${TOOL}" "${FORMATTED}" lint --output "${CLEAN_JSON}"
grep -Fq '"schema":"shorthand.lint.v1"' "${CLEAN_JSON}"
grep -Fq '"diagnostics":[]' "${CLEAN_JSON}"

# Non-canonical input must fail lint with actionable, fixable diagnostics.
if "${TOOL}" "${MESSY}" lint --output "${LINT_JSON}"; then
  echo "error: non-canonical ShortHand source unexpectedly passed lint" >&2
  exit 1
fi
for code in SHL001 SHL002 SHL003 SHL005; do
  grep -Fq "\"code\":\"${code}\"" "${LINT_JSON}" || {
    echo "error: expected lint diagnostic missing: ${code}" >&2
    cat "${LINT_JSON}" >&2
    exit 1
  }
done
grep -Fq '"fixable":true' "${LINT_JSON}"

# Safe fix mode never mutates the input implicitly and must equal canonical format.
if "${TOOL}" "${MESSY}" fix >/dev/null 2>"${TMP}/fix_without_output.err"; then
  echo "error: fix mode unexpectedly allowed implicit source mutation contract" >&2
  exit 1
fi
grep -Fq 'fix mode requires --output' "${TMP}/fix_without_output.err"
"${TOOL}" "${MESSY}" fix --output "${FIXED}"
diff -u "${EXPECTED}" "${FIXED}"

# The formatter changes trivia only. Parser acceptance and executable behavior remain identical.
"${SHORTHAND_BIN}" "${MESSY}" run >"${TMP}/before.out"
"${SHORTHAND_BIN}" "${FIXED}" run >"${TMP}/after.out"
diff -u "${TMP}/before.out" "${TMP}/after.out"
grep -Fq '// keep { comment' "${FIXED}"
grep -Fq '"brace { in string"' "${FIXED}"

# Boundary diagnostics cover missing final newline and non-LF line endings.
printf 'int x;' >"${TMP}/no_final_newline.short"
if "${TOOL}" "${TMP}/no_final_newline.short" lint --output "${TMP}/newline.json"; then
  echo "error: missing-final-newline fixture unexpectedly passed lint" >&2
  exit 1
fi
grep -Fq '"code":"SHL004"' "${TMP}/newline.json"
printf 'int x;\r\nx = 0;\r\n' >"${TMP}/crlf.short"
if "${TOOL}" "${TMP}/crlf.short" lint --output "${TMP}/crlf.json"; then
  echo "error: CRLF fixture unexpectedly passed lint" >&2
  exit 1
fi
grep -Fq '"code":"SHL006"' "${TMP}/crlf.json"
"${TOOL}" "${TMP}/crlf.short" format --output "${TMP}/crlf_fixed.short"
if grep -q $'\r' "${TMP}/crlf_fixed.short"; then
  echo "error: formatted CRLF fixture still contains CR bytes" >&2
  exit 1
fi
"${SHORTHAND_BIN}" "${TMP}/crlf_fixed.short" parse >/dev/null

# Resource bounds: excessive brace nesting must fail fast with exit code 2 and no partial output.
awk 'BEGIN { for (i = 0; i < 10000; ++i) printf "{"; printf "\n"; for (i = 0; i < 500; ++i) print "x" }' >"${TMP}/deep_braces.short"
for mode in format fix lint; do
  out_path="${TMP}/deep_${mode}.out"
  err_path="${TMP}/deep_${mode}.err"
  rc=0
  "${TOOL}" "${TMP}/deep_braces.short" "${mode}" --output "${out_path}" 2>"${err_path}" || rc=$?
  if [[ "${rc}" -ne 2 ]]; then
    echo "error: expected exit code 2 for excessive brace nesting in ${mode} mode, got ${rc}" >&2
    cat "${err_path}" >&2
    exit 1
  fi
  grep -Fq 'brace nesting depth exceeds maximum' "${err_path}"
  if [[ -e "${out_path}" ]]; then
    echo "error: ${mode} mode wrote output file despite brace depth limit error" >&2
    exit 1
  fi
done

# Resource bounds: oversized source files (> 4 MiB) must be rejected before loading into memory.
head -c 4194305 /dev/zero | tr '\0' 'a' >"${TMP}/oversized.short"
for mode in format lint; do
  out_path="${TMP}/oversized_${mode}.out"
  err_path="${TMP}/oversized_${mode}.err"
  rc=0
  "${TOOL}" "${TMP}/oversized.short" "${mode}" --output "${out_path}" 2>"${err_path}" || rc=$?
  if [[ "${rc}" -ne 2 ]]; then
    echo "error: expected exit code 2 for oversized source in ${mode} mode, got ${rc}" >&2
    cat "${err_path}" >&2
    exit 1
  fi
  grep -Fq 'exceeds maximum size' "${err_path}"
  if [[ -e "${out_path}" ]]; then
    echo "error: ${mode} mode wrote output file despite source size limit error" >&2
    exit 1
  fi
done

# Resource bounds: formatted output amplification (> 16 MiB) at valid brace depth must fail cleanly.
awk 'BEGIN { for (i = 0; i < 256; ++i) printf "{"; printf "\n"; for (i = 0; i < 17000; ++i) print "x" }' >"${TMP}/output_bomb.short"
rc=0
"${TOOL}" "${TMP}/output_bomb.short" format --output "${TMP}/output_bomb.out" 2>"${TMP}/output_bomb.err" || rc=$?
if [[ "${rc}" -ne 2 ]]; then
  echo "error: expected exit code 2 for excessive formatted output size, got ${rc}" >&2
  cat "${TMP}/output_bomb.err" >&2
  exit 1
fi
grep -Fq 'formatted output size exceeds maximum' "${TMP}/output_bomb.err"
if [[ -e "${TMP}/output_bomb.out" ]]; then
  echo "error: format mode wrote output file despite formatted output size limit error" >&2
  exit 1
fi

# Edge cases: braces inside strings/comments are ignored, and excess closing braces clamp at depth 0.
awk 'BEGIN {
  printf "print \""; for (i = 0; i < 300; ++i) printf "{"; printf "\";\n";
  printf "// "; for (i = 0; i < 300; ++i) printf "{"; printf "\n";
  printf "/* "; for (i = 0; i < 300; ++i) printf "{"; printf " */\n";
  print "int a;";
}' >"${TMP}/ignored_braces.short"
"${TOOL}" "${TMP}/ignored_braces.short" format --output "${TMP}/ignored_braces_formatted.short"
"${TOOL}" "${TMP}/ignored_braces_formatted.short" lint --output "${TMP}/ignored_braces_lint.json"
grep -Fq '"diagnostics":[]' "${TMP}/ignored_braces_lint.json"

printf '}}}\nint x;\n' >"${TMP}/excess_close.short"
"${TOOL}" "${TMP}/excess_close.short" format --output "${TMP}/excess_close_formatted.short"
diff -u "${TMP}/excess_close.short" "${TMP}/excess_close_formatted.short"
"${TOOL}" "${TMP}/excess_close_formatted.short" lint --output "${TMP}/excess_close_lint.json"
grep -Fq '"diagnostics":[]' "${TMP}/excess_close_lint.json"

printf 'PASS formatter linter deterministic idempotent parse-preserving machine-diagnostic safe-fix gate compiler=%s\n' "${CXX}"
