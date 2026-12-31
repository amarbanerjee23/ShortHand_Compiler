#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORKFLOW="${ROOT_DIR}/.github/workflows/ci.yml"

if [[ ! -f "${WORKFLOW}" ]]; then
  echo "error: CI workflow is missing: ${WORKFLOW}" >&2
  exit 1
fi

require_text() {
  local haystack="$1"
  local needle="$2"
  local description="$3"
  if ! grep -Fq -- "${needle}" <<<"${haystack}"; then
    echo "error: ${description}: missing '${needle}'" >&2
    exit 1
  fi
}

top_permissions_block="$(awk '
  /^permissions:/ { capture=1 }
  capture && /^[A-Za-z0-9_-]+:/ && !/^permissions:/ { exit }
  capture { print }
' "${WORKFLOW}")"
ubuntu_permissions_block="$(awk '
  /^  ubuntu:/ { in_ubuntu=1; next }
  in_ubuntu && /^  [A-Za-z0-9_-]+:/ { exit }
  in_ubuntu && /^    steps:/ { exit }
  in_ubuntu && /^    permissions:/ { capture=1 }
  capture && /^    [A-Za-z0-9_-]+:/ && !/^    permissions:/ { exit }
  capture { print }
' "${WORKFLOW}")"
concurrency_block="$(awk '
  /^concurrency:/ { capture=1 }
  capture && /^jobs:/ { exit }
  capture { print }
' "${WORKFLOW}")"
publish_block="$(awk '
  /- name: Publish event-specific CI status/ { capture=1 }
  capture { print }
' "${WORKFLOW}")"

require_text "${top_permissions_block}" 'contents: read' \
  "CI workflow top-level permissions must retain contents: read"
if grep -Eq '^[[:space:]]*statuses:[[:space:]]*write\b' <<<"${top_permissions_block}"; then
  echo "error: CI workflow top-level permissions must not grant statuses: write; scope it to the ubuntu job" >&2
  exit 1
fi
require_text "${ubuntu_permissions_block}" 'statuses: write' \
  "ubuntu aggregator job must declare statuses: write to publish commit statuses"

# shellcheck disable=SC2016
require_text "${concurrency_block}" 'group: ci-${{ github.workflow }}-${{ github.event_name }}-${{ github.ref }}' \
  "CI concurrency must remain isolated by event and ref"
require_text "${concurrency_block}" 'cancel-in-progress: true' \
  "superseded revisions must not accumulate full CI matrices"

# shellcheck disable=SC2016
if grep -Fq -- '${{ github.run_id }}' <<<"${concurrency_block}"; then
  echo "error: CI concurrency must not include run_id; that prevents stale revisions from cancelling" >&2
  exit 1
fi
# shellcheck disable=SC2016
require_text "${publish_block}" 'if: ${{ always() && !cancelled() }}' \
  "cancelled runs must not publish a terminal commit status"
# shellcheck disable=SC2016
require_text "${publish_block}" 'TARGET_SHA: ${{ github.event.pull_request.head.sha || github.sha }}' \
  "event-specific status must target the intended source SHA"
require_text "${publish_block}" 'ci / ubuntu (%s)' \
  "required event-specific status context must remain stable"

if grep -Fq -- 'if: always()' <<<"${publish_block}"; then
  echo "error: status publisher must not run unconditionally after cancellation" >&2
  exit 1
fi

python3 "${ROOT_DIR}/scripts/test_retry_ci.py"
echo "PASS CI status hygiene guard"
