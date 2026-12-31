#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CHECKER="${ROOT_DIR}/scripts/check_ubuntu_prerequisite_parity.sh"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "${TMP_DIR}"' EXIT

run_negative_case() {
  local case_name="$1"
  local expected_msg="$2"
  shift 2

  set +e
  "$@" bash "${CHECKER}" >"${TMP_DIR}/${case_name}.out" 2>"${TMP_DIR}/${case_name}.err"
  local status=$?
  set -e

  if [[ "${status}" -eq 0 ]]; then
    echo "error: prerequisite parity check unexpectedly succeeded for negative case: ${case_name}" >&2
    exit 1
  fi
  if ! grep -Fq -- "${expected_msg}" "${TMP_DIR}/${case_name}.err"; then
    echo "error: negative case '${case_name}' failed without expected message '${expected_msg}'" >&2
    cat "${TMP_DIR}/${case_name}.err" >&2
    exit 1
  fi
}

# Case 1: Remove libssl-dev from README.md
cp "${ROOT_DIR}/README.md" "${TMP_DIR}/README_no_ssl.md"
sed -i 's/libssl-dev //g' "${TMP_DIR}/README_no_ssl.md"
run_negative_case "readme_missing_libssl" "README.md" \
  env "SHORTHAND_README_FILE=${TMP_DIR}/README_no_ssl.md"

# Case 2: Remove jq from setup_build_infra.sh
cp "${ROOT_DIR}/setup_build_infra.sh" "${TMP_DIR}/setup_no_jq.sh"
sed -i 's/ jq"/"/' "${TMP_DIR}/setup_no_jq.sh"
run_negative_case "setup_missing_jq" "setup_build_infra.sh" \
  env "SHORTHAND_SETUP_SCRIPT=${TMP_DIR}/setup_no_jq.sh"

# Case 3: Remove openssl from docs/toolchain_policy.md
cp "${ROOT_DIR}/docs/toolchain_policy.md" "${TMP_DIR}/policy_no_openssl.md"
sed -i 's/ openssl / /g' "${TMP_DIR}/policy_no_openssl.md"
run_negative_case "policy_missing_openssl" "docs/toolchain_policy.md" \
  env "SHORTHAND_TOOLCHAIN_POLICY_FILE=${TMP_DIR}/policy_no_openssl.md"

# Case 4: Remove python3 from Dockerfile
cp "${ROOT_DIR}/Dockerfile" "${TMP_DIR}/Dockerfile_no_python3"
sed -i '/^[[:space:]]*python3[[:space:]]*\\$/d' "${TMP_DIR}/Dockerfile_no_python3"
run_negative_case "dockerfile_missing_python3" "Dockerfile" \
  env "SHORTHAND_DOCKERFILE=${TMP_DIR}/Dockerfile_no_python3"

# Case 5: Introduce duplicate jq in ci.yml ubuntu-core install list
cp "${ROOT_DIR}/.github/workflows/ci.yml" "${TMP_DIR}/ci_dup_jq.yml"
sed -i 's/clang-format \\/clang-format \\\n            jq \\/' "${TMP_DIR}/ci_dup_jq.yml"
run_negative_case "ci_duplicate_jq" "duplicate package(s)" \
  env "SHORTHAND_CI_FILE=${TMP_DIR}/ci_dup_jq.yml"

echo "PASS Ubuntu prerequisite parity negative regression tests"
