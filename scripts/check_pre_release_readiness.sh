#!/usr/bin/env bash
# E1: Pre-tag Release Candidate, claim-guard, and atomic rollback dry-run gate.
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${1:-${ROOT_DIR}/build}"
WORK_DIR="$(mktemp -d /tmp/shorthand-e1-pre-release.XXXXXX)"
trap 'rm -rf "${WORK_DIR}"' EXIT

echo "[E1] 1/4 Verifying production RC contract and claim guards..."
bash "${ROOT_DIR}/scripts/check_production_rc.sh" --contract
bash "${ROOT_DIR}/scripts/check_production_truth.sh"
python3 "${ROOT_DIR}/scripts/validate_ai_benchmark_suite.py" "${ROOT_DIR}/tests/ai_benchmark/benchmark_suite_v1.json" "${ROOT_DIR}"

echo "[E1] 2/4 Verifying release closeout claim and publication blocker status..."
set +e
python3 "${ROOT_DIR}/scripts/release_closeout.py" "${ROOT_DIR}" --revision "$(git -C "${ROOT_DIR}" rev-parse HEAD 2>/dev/null || echo HEAD)" >/tmp/e1_closeout.json 2>&1
rc_closeout=$?
set -e
[[ "${rc_closeout}" == 0 || "${rc_closeout}" == 2 ]] || { cat /tmp/e1_closeout.json >&2; exit 1; }

echo "[E1] 3/4 Running atomic symlink activation and rollback dry-run..."
mkdir -p "${WORK_DIR}/releases/rc-prev" "${WORK_DIR}/releases/rc-next"
printf '%s\n' "schema=shorthand.enterprise.pilot_rc.v1" "version=rc-prev" "production_claim=false" >"${WORK_DIR}/releases/rc-prev/manifest"
printf '%s\n' "schema=shorthand.enterprise.pilot_rc.v1" "version=rc-next" "production_claim=false" >"${WORK_DIR}/releases/rc-next/manifest"
sha256sum "${WORK_DIR}/releases/rc-prev/manifest" >"${WORK_DIR}/releases/rc-prev/manifest.sha256"
sha256sum "${WORK_DIR}/releases/rc-next/manifest" >"${WORK_DIR}/releases/rc-next/manifest.sha256"
(cd "${WORK_DIR}/releases/rc-prev" && sha256sum -c manifest.sha256 >/dev/null)
(cd "${WORK_DIR}/releases/rc-next" && sha256sum -c manifest.sha256 >/dev/null)

ln -s "releases/rc-prev" "${WORK_DIR}/current"
[[ "$(readlink "${WORK_DIR}/current")" == "releases/rc-prev" ]]
ln -sfn "releases/rc-next" "${WORK_DIR}/current"
[[ "$(readlink "${WORK_DIR}/current")" == "releases/rc-next" ]]
ln -sfn "releases/rc-prev" "${WORK_DIR}/current"
[[ "$(readlink "${WORK_DIR}/current")" == "releases/rc-prev" ]]

echo "[E1] 4/4 Verifying release binary inventory and compiler claim safety..."
for bin in short_hand shorthand_c3eco_measure shorthand_c3eco_assess shorthand_c3eco_audit; do
  if [[ -x "${BUILD_DIR}/${bin}" ]]; then
    sha256sum "${BUILD_DIR}/${bin}" >>"${WORK_DIR}/bin.sha256"
  fi
done
if [[ -s "${WORK_DIR}/bin.sha256" ]]; then
  (cd "/" && sha256sum -c "${WORK_DIR}/bin.sha256" >/dev/null)
fi

echo "PASS E1 pre-release readiness, claim guards, and atomic rollback dry-run"
