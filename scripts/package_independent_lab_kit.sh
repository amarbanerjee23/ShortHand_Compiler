#!/usr/bin/env bash
# E5: Package a relocatable, SHA-256-pinned Independent Lab Validation Kit (.tar.gz).
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_TAR="${1:-${ROOT_DIR}/build/shorthand_independent_lab_kit.tar.gz}"
STAGE_DIR="$(mktemp -d /tmp/shorthand-lab-kit.XXXXXX)"
trap 'rm -rf "${STAGE_DIR}"' EXIT

KIT_NAME="shorthand_independent_lab_kit"
KIT_DIR="${STAGE_DIR}/${KIT_NAME}"
mkdir -p "${KIT_DIR}/experiments/energy" "${KIT_DIR}/fixtures" "${KIT_DIR}/scripts" "${KIT_DIR}/tests/ai_application/data" "${KIT_DIR}/tests/ai_energy"

# Copy self-contained E3/E5 verification & physics harness packages cleanly.
for pkg in pace physics_bench veda veda_cc wall_meter workloads; do
  cp -R "${ROOT_DIR}/experiments/energy/${pkg}" "${KIT_DIR}/experiments/energy/${pkg}"
done
find "${KIT_DIR}" -name "__pycache__" -prune -exec rm -rf {} +

cp -R "${ROOT_DIR}/experiments/aot" "${KIT_DIR}/experiments/aot"
cp "${ROOT_DIR}/experiments/energy/"*.py "${KIT_DIR}/experiments/energy/"
cp "${ROOT_DIR}/experiments/energy/LAB_RUNBOOK.md" "${KIT_DIR}/"
cp "${ROOT_DIR}/scripts/create_digit_application_fixture.py" "${KIT_DIR}/scripts/"
cp "${ROOT_DIR}/scripts/compare_ai_application_baselines.py" "${KIT_DIR}/scripts/"
cp "${ROOT_DIR}/scripts/assess_ai_application_comparison.py" "${KIT_DIR}/scripts/"
cp "${ROOT_DIR}/tests/ai_energy/onnx_fixture.py" "${KIT_DIR}/tests/ai_energy/"
cp "${ROOT_DIR}/tests/ai_application/data/optdigits.tra.csv" "${KIT_DIR}/tests/ai_application/data/"
cp "${ROOT_DIR}/tests/ai_application/data/optdigits.tes.csv" "${KIT_DIR}/tests/ai_application/data/"

# Generate SHA-256-pinned fixtures + source code for all 3 WS2 held-out families.
python3 - <<'PY' "${KIT_DIR}/fixtures"
import json, sys
from pathlib import Path
kit_fix = Path(sys.argv[1])
sys.path.insert(0, str(kit_fix.parent / "experiments/energy"))
from workloads import EXTRA_WORKLOAD_FAMILIES, cpp_source, fixture, short_source

summary = {}
for fam in EXTRA_WORKLOAD_FAMILIES:
    fdir = kit_fix / fam
    spec, _, _, quality = fixture(fdir, fam, passes=1)
    (fdir / f"{fam}.short").write_text(short_source(fam), encoding="utf-8")
    (fdir / f"{fam}.cpp").write_text(cpp_source(fam), encoding="utf-8")
    summary[fam] = {"spec": spec, "quality": quality}
(kit_fix / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
PY

cat >"${KIT_DIR}/verify_bundle.sh" <<'VERIFY_EOF'
#!/usr/bin/env bash
set -Eeuo pipefail
BUNDLE_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${BUNDLE_ROOT}"
sha256sum -c SHA256SUMS >/dev/null
python3 experiments/energy/pace/test_hardware_probe.py
python3 experiments/energy/veda_cc/test_assemble_v2_dataset.py
python3 experiments/energy/wall_meter/test_campaign.py
python3 experiments/energy/wall_meter/test_wall_meter.py
python3 experiments/energy/pace/hardware_probe.py probe
echo "PASS independent lab kit verified cleanly"
VERIFY_EOF
chmod +x "${KIT_DIR}/verify_bundle.sh"

# Pin every file inside the kit with SHA256SUMS before archiving.
(cd "${KIT_DIR}" && find . -type f ! -name "SHA256SUMS" | sort | xargs sha256sum >SHA256SUMS)

mkdir -p "$(dirname "${OUT_TAR}")"
tar -czf "${OUT_TAR}" -C "${STAGE_DIR}" "${KIT_NAME}"
sha256sum "${OUT_TAR}" >"${OUT_TAR}.sha256"
echo "PACKAGED ${OUT_TAR} ($(wc -c < "${OUT_TAR}") bytes)"
