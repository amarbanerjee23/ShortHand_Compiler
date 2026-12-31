#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SHORT="${SHORTHAND_BIN:-${ROOT_DIR}/Compiler_new_ws/Short_Hand/build/short_hand}"
CASE_FILE="${ROOT_DIR}/tests/semantic/invalid/ai_shape_mismatch.short"
OUT="/tmp/shorthand_source_diagnostics.out"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

if [[ ! -x "${SHORT}" ]]; then
  echo "SKIP source diagnostics: short_hand is not built"
  exit 0
fi

if "${SHORT}" "${CASE_FILE}" run >"${OUT}" 2>&1; then
  echo "error: expected semantic diagnostics for invalid AI shape mismatch" >&2
  cat "${OUT}" >&2 || true
  exit 1
fi

grep -E 'ai_shape_mismatch\.short:[0-9]+:[0-9]+: error: \[SHD4014\]' "${OUT}" >/dev/null
grep -Eq 'infer input tensor .*shape' "${OUT}"
grep -q '\[range [0-9][0-9]*:[0-9][0-9]*-[0-9][0-9]*:[0-9][0-9]*\]' "${OUT}"
grep -q '^  \^' "${OUT}"

cat >"${WORK_DIR}/exact_range.short" <<'SHORT'
int seed;
break;
SHORT

if "${SHORT}" "${WORK_DIR}/exact_range.short" run >"${WORK_DIR}/exact.out" 2>&1; then
  echo "error: break outside loop unexpectedly succeeded" >&2
  exit 1
fi
grep -Fq 'exact_range.short:2:1: error: [SHD3001] break outside loop [range 2:1-2:6]' "${WORK_DIR}/exact.out"
grep -Fq '  ^^^^^^' "${WORK_DIR}/exact.out"

cat >"${WORK_DIR}/syntax_range.short" <<'SHORT'
int seed;
print 1
SHORT

if "${SHORT}" "${WORK_DIR}/syntax_range.short" run >"${WORK_DIR}/syntax.out" 2>&1; then
  echo "error: malformed source unexpectedly parsed" >&2
  exit 1
fi
grep -Eq 'syntax_range\.short:[0-9]+:[0-9]+: error: \[SHD2001\] syntax error, unexpected .*expecting .*\[range [0-9]+:[0-9]+-[0-9]+:[0-9]+\]' "${WORK_DIR}/syntax.out"
grep -Fq '  print 1' "${WORK_DIR}/syntax.out"
grep -Eq '^  [ ]*\^' "${WORK_DIR}/syntax.out"
if grep -Fq -- '----------------ERROR----------------' "${WORK_DIR}/syntax.out"; then
  echo "error: parser diagnostic still emitted legacy ASCII banner" >&2
  exit 1
fi

cat >"${WORK_DIR}/bad_char.short" <<'SHORT'
int x;
x = @;
SHORT

if "${SHORT}" "${WORK_DIR}/bad_char.short" parse >"${WORK_DIR}/bad_char.out" 2>&1; then
  echo "error: invalid character unexpectedly parsed" >&2
  exit 1
fi
grep -Fq "bad_char.short:2:5: error: [SHD2008] unexpected character '@' (0x40) [range 2:5-2:5]" "${WORK_DIR}/bad_char.out"
grep -Fq '  x = @;' "${WORK_DIR}/bad_char.out"
grep -Fq '      ^' "${WORK_DIR}/bad_char.out"
if grep -Fq '[SHD2001]' "${WORK_DIR}/bad_char.out"; then
  echo "error: invalid character triggered duplicate SHD2001 cascade" >&2
  exit 1
fi

cat >"${WORK_DIR}/unterm_string.short" <<'SHORT'
string s;
s = "hello;
SHORT

if "${SHORT}" "${WORK_DIR}/unterm_string.short" parse >"${WORK_DIR}/unterm_string.out" 2>&1; then
  echo "error: unterminated string unexpectedly parsed" >&2
  exit 1
fi
grep -Fq 'unterm_string.short:2:5: error: [SHD2010] unterminated string literal [range 2:5-2:11]' "${WORK_DIR}/unterm_string.out"
grep -Fq '  s = "hello;' "${WORK_DIR}/unterm_string.out"
grep -Fq '      ^^^^^^^' "${WORK_DIR}/unterm_string.out"
if grep -Fq '[SHD2001]' "${WORK_DIR}/unterm_string.out"; then
  echo "error: unterminated string triggered duplicate SHD2001 cascade" >&2
  exit 1
fi

cat >"${WORK_DIR}/unterm_comment.short" <<'SHORT'
int x;
/* unclosed comment
x = 1;
SHORT

if "${SHORT}" "${WORK_DIR}/unterm_comment.short" parse >"${WORK_DIR}/unterm_comment.out" 2>&1; then
  echo "error: unterminated block comment unexpectedly parsed" >&2
  exit 1
fi
grep -Fq 'unterm_comment.short:2:1: error: [SHD2009] unterminated block comment [range 2:1-3:7]' "${WORK_DIR}/unterm_comment.out"
grep -Fq '  /* unclosed comment' "${WORK_DIR}/unterm_comment.out"
grep -Fq '  ^' "${WORK_DIR}/unterm_comment.out"
if grep -Fq '[SHD2001]' "${WORK_DIR}/unterm_comment.out"; then
  echo "error: unterminated comment triggered duplicate SHD2001 cascade" >&2
  exit 1
fi

cat >"${WORK_DIR}/float_div_zero.short" <<'SHORT'
float a, b, c;
a = 10.0;
b = 0.0;
c = a / b;
SHORT

if "${SHORT}" "${WORK_DIR}/float_div_zero.short" run >"${WORK_DIR}/float_div_zero.out" 2>&1; then
  echo "error: float division by zero unexpectedly succeeded" >&2
  exit 1
fi
grep -Fq 'float_div_zero.short:4:5: error: [SHD7001] float division by zero is forbidden [range 4:5-4:9]' "${WORK_DIR}/float_div_zero.out"
grep -Fq '  c = a / b;' "${WORK_DIR}/float_div_zero.out"
grep -Fq '      ^^^^^' "${WORK_DIR}/float_div_zero.out"
if grep -Fq 'shorthand.type_memory.v1' "${WORK_DIR}/float_div_zero.out"; then
  echo "error: runtime diagnostic leaked internal shorthand.type_memory.v1 identifier" >&2
  exit 1
fi

echo "PASS source-aware diagnostics use exact AST and parser ranges with stable codes"
