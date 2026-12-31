#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="${SHORTHAND_FORMAT_REPO_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
SCOPE_DIR="${SHORTHAND_FORMAT_SCOPE_DIR:-Compiler_new_ws/Short_Hand/src}"
BASE_REF="${1:-${SHORTHAND_FORMAT_BASE_REF:-}}"
HEAD_REF="${2:-${SHORTHAND_FORMAT_HEAD_REF:-}}"

cd "${ROOT_DIR}"

for tool in git clang-format git-clang-format; do
  if ! command -v "${tool}" >/dev/null 2>&1; then
    echo "error: required formatting tool is missing: ${tool}" >&2
    exit 1
  fi
done

CLANG_FORMAT_BIN="$(command -v clang-format)"

if [[ ! -f "${ROOT_DIR}/.clang-format" ]]; then
  echo "error: repository .clang-format configuration is missing: ${ROOT_DIR}/.clang-format" >&2
  exit 1
fi

if [[ -n "${HEAD_REF}" ]]; then
  git cat-file -e "${HEAD_REF}^{commit}" 2>/dev/null || {
    echo "error: format check head ref is unavailable: ${HEAD_REF}" >&2
    exit 1
  }
fi

if [[ -z "${BASE_REF}" || "${BASE_REF}" =~ ^0+$ ]]; then
  if [[ -n "${HEAD_REF}" ]]; then
    BASE_REF="$(git rev-parse --verify "${HEAD_REF}^" 2>/dev/null || git rev-parse "${HEAD_REF}")"
  else
    BASE_REF="$(git merge-base HEAD origin/master 2>/dev/null || git rev-parse --verify HEAD^ 2>/dev/null || git rev-parse HEAD)"
  fi
fi

[[ -n "${BASE_REF}" ]] || {
  echo "error: unable to determine format check base ref" >&2
  exit 1
}

git cat-file -e "${BASE_REF}^{commit}" 2>/dev/null || {
  echo "error: format check base ref is unavailable: ${BASE_REF}" >&2
  exit 1
}

is_eligible_cpp_file() {
  local path="$1"
  local base="${path##*/}"

  case "${base}" in
    lex.yy.c|parser.tab.cc|parser.tab.hh)
      return 1
      ;;
  esac

  case "${path}" in
    *.c|*.cc|*.cpp|*.cxx|*.h|*.hh|*.hpp|*.hxx)
      return 0
      ;;
  esac

  return 1
}

diff_args=(diff -z --name-only --diff-filter=ACMR "${BASE_REF}")
if [[ -n "${HEAD_REF}" ]]; then
  diff_args+=("${HEAD_REF}")
fi
diff_args+=(-- "${SCOPE_DIR}")

changed_files=()
while IFS= read -r -d '' path; do
  if is_eligible_cpp_file "${path}"; then
    changed_files+=("${path}")
  fi
done < <(git "${diff_args[@]}")

if [[ ${#changed_files[@]} -eq 0 ]]; then
  printf 'PASS diff-scoped C++ format check base=%s head=%s files=0\n' \
    "$(git rev-parse --short "${BASE_REF}")" "${HEAD_REF:-WORKTREE}"
  exit 0
fi

format_args=(--binary "${CLANG_FORMAT_BIN}" --style=file --diff "${BASE_REF}")
if [[ -n "${HEAD_REF}" ]]; then
  format_args+=("${HEAD_REF}")
fi
format_args+=(-- "${changed_files[@]}")

set +e
diff_output="$(git-clang-format "${format_args[@]}" 2>&1)"
status=$?
set -e

if [[ ${status} -ne 0 ]] || grep -Fq 'diff --git ' <<<"${diff_output}"; then
  echo "error: C++ formatting violations detected in modified lines under ${SCOPE_DIR}" >&2
  printf '%s\n' "${diff_output}" >&2
  echo "hint: run 'git-clang-format ${BASE_REF}' locally and commit the formatted changes" >&2
  exit 1
fi

printf 'PASS diff-scoped C++ format check base=%s head=%s files=%d\n' \
  "$(git rev-parse --short "${BASE_REF}")" "${HEAD_REF:-WORKTREE}" "${#changed_files[@]}"
