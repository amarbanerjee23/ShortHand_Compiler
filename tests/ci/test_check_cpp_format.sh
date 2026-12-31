#!/usr/bin/env bash
set -Eeuo pipefail

unset SHORTHAND_FORMAT_BASE_REF SHORTHAND_FORMAT_HEAD_REF SHORTHAND_FORMAT_SCOPE_DIR SHORTHAND_FORMAT_REPO_ROOT

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SCRIPT="${ROOT_DIR}/scripts/check_cpp_format.sh"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "${TMP_DIR}"' EXIT

REPO="${TMP_DIR}/repo"
mkdir -p "${REPO}/Compiler_new_ws/Short_Hand/src"
cp "${ROOT_DIR}/.clang-format" "${REPO}/.clang-format"

git -C "${REPO}" init -q
git -C "${REPO}" config user.email "ci-test@example.com"
git -C "${REPO}" config user.name "CI Test"

cat >"${REPO}/Compiler_new_ws/Short_Hand/src/sample.cpp" <<'EOF'
int add(int a, int b) {
    return a + b;
}
EOF
git -C "${REPO}" add .clang-format Compiler_new_ws/Short_Hand/src/sample.cpp
git -C "${REPO}" commit -q -m "initial clean file"
BASE_SHA="$(git -C "${REPO}" rev-parse HEAD)"

# 1. Cleanly formatted diff passes.
cat >"${REPO}/Compiler_new_ws/Short_Hand/src/sample.cpp" <<'EOF'
int add(int a, int b) {
    int sum = a + b;
    return sum;
}
EOF
git -C "${REPO}" commit -q -am "clean formatting change"
CLEAN_SHA="$(git -C "${REPO}" rev-parse HEAD)"

SHORTHAND_FORMAT_REPO_ROOT="${REPO}" \
  bash "${SCRIPT}" "${BASE_SHA}" "${CLEAN_SHA}" >"${TMP_DIR}/clean.out" 2>"${TMP_DIR}/clean.err"
grep -Fq 'PASS diff-scoped C++ format check' "${TMP_DIR}/clean.out"

# 2. Unformatted diff is rejected with a diff and remediation hint.
cat >"${REPO}/Compiler_new_ws/Short_Hand/src/sample.cpp" <<'EOF'
int add(int a, int b) {
int sum=a+b;
    return sum;
}
EOF
git -C "${REPO}" commit -q -am "unformatted change"
BAD_SHA="$(git -C "${REPO}" rev-parse HEAD)"

if SHORTHAND_FORMAT_REPO_ROOT="${REPO}" \
   bash "${SCRIPT}" "${CLEAN_SHA}" "${BAD_SHA}" >"${TMP_DIR}/bad.out" 2>"${TMP_DIR}/bad.err"; then
  echo "error: check_cpp_format.sh unexpectedly accepted an unformatted C++ diff" >&2
  exit 1
fi
grep -Fq 'C++ formatting violations detected' "${TMP_DIR}/bad.err"
grep -Fq 'diff --git ' "${TMP_DIR}/bad.err"

# 3. All-zeros base SHA falls back to HEAD^ and still catches the unformatted commit.
if SHORTHAND_FORMAT_REPO_ROOT="${REPO}" \
   bash "${SCRIPT}" "0000000000000000000000000000000000000000" "${BAD_SHA}" \
   >"${TMP_DIR}/zero.out" 2>"${TMP_DIR}/zero.err"; then
  echo "error: check_cpp_format.sh unexpectedly passed on zero-SHA fallback with unformatted HEAD" >&2
  exit 1
fi
grep -Fq 'C++ formatting violations detected' "${TMP_DIR}/zero.err"

# 4. Generated parser/lexer files are excluded even when unformatted.
git -C "${REPO}" checkout -q "${CLEAN_SHA}"
git -C "${REPO}" checkout -q -b generated-only
printf 'int   yylex(void){return 0;}\n' >"${REPO}/Compiler_new_ws/Short_Hand/src/lex.yy.c"
printf 'int   yyparse(void){return 0;}\n' >"${REPO}/Compiler_new_ws/Short_Hand/src/parser.tab.cc"
printf 'int   yyparse(void);\n' >"${REPO}/Compiler_new_ws/Short_Hand/src/parser.tab.hh"
git -C "${REPO}" add Compiler_new_ws/Short_Hand/src/lex.yy.c \
  Compiler_new_ws/Short_Hand/src/parser.tab.cc \
  Compiler_new_ws/Short_Hand/src/parser.tab.hh
git -C "${REPO}" commit -q -m "generated parser files only"
GEN_SHA="$(git -C "${REPO}" rev-parse HEAD)"

SHORTHAND_FORMAT_REPO_ROOT="${REPO}" \
  bash "${SCRIPT}" "${CLEAN_SHA}" "${GEN_SHA}" >"${TMP_DIR}/gen.out" 2>"${TMP_DIR}/gen.err"
grep -Fq 'files=0' "${TMP_DIR}/gen.out"

# 5. Working-tree mode (no head ref) catches uncommitted unformatted C++ edits.
git -C "${REPO}" checkout -q "${CLEAN_SHA}"
printf 'int add(int a, int b) {\nint sum=a+b;\n    return sum;\n}\n' \
  >"${REPO}/Compiler_new_ws/Short_Hand/src/sample.cpp"
if SHORTHAND_FORMAT_REPO_ROOT="${REPO}" \
   bash "${SCRIPT}" "${CLEAN_SHA}" >"${TMP_DIR}/wt.out" 2>"${TMP_DIR}/wt.err"; then
  echo "error: check_cpp_format.sh unexpectedly accepted an uncommitted unformatted C++ edit" >&2
  exit 1
fi
grep -Fq 'C++ formatting violations detected' "${TMP_DIR}/wt.err"
git -C "${REPO}" checkout -q -- Compiler_new_ws/Short_Hand/src/sample.cpp

# 6. Missing clang-format / git-clang-format fails strictly.
EMPTY_BIN="${TMP_DIR}/empty-bin"
mkdir -p "${EMPTY_BIN}"
ln -s "$(command -v git)" "${EMPTY_BIN}/git"
BASH_BIN="$(command -v bash)"
if PATH="${EMPTY_BIN}" SHORTHAND_FORMAT_REPO_ROOT="${REPO}" \
   "${BASH_BIN}" "${SCRIPT}" "${BASE_SHA}" "${CLEAN_SHA}" >"${TMP_DIR}/missing.out" 2>"${TMP_DIR}/missing.err"; then
  echo "error: check_cpp_format.sh unexpectedly succeeded when clang-format is missing" >&2
  exit 1
fi
grep -Fq 'required formatting tool is missing' "${TMP_DIR}/missing.err"

echo "PASS diff-scoped C++ format check positive and negative tests"
