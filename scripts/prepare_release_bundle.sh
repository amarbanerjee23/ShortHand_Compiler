#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${1:-}"
PLATFORM="${2:-}"
STAGE_DIR="${3:-}"
OUT_DIR="${4:-}"

if [[ -z "${VERSION}" || -z "${PLATFORM}" || -z "${STAGE_DIR}" || -z "${OUT_DIR}" ]]; then
  echo "usage: $0 <version> <platform> <installed-stage-dir> <output-dir>" >&2
  exit 2
fi

bash "${ROOT_DIR}/scripts/check_release_version_policy.sh" "${VERSION}" >/dev/null
[[ "${PLATFORM}" =~ ^(linux-x64|linux-arm64|macos-arm64|windows-x64)$ ]] || {
  echo "error: unsupported release platform id: ${PLATFORM}" >&2
  exit 1
}
[[ -d "${STAGE_DIR}" ]] || { echo "error: installed stage directory does not exist: ${STAGE_DIR}" >&2; exit 1; }
[[ -d "${STAGE_DIR}/bin" ]] || { echo "error: installed stage has no bin directory" >&2; exit 1; }

compiler="${STAGE_DIR}/bin/short_hand"
green_tool="${STAGE_DIR}/bin/green_ai_tool"
if [[ "${PLATFORM}" == "windows-x64" ]]; then
  compiler="${compiler}.exe"
  green_tool="${green_tool}.exe"
fi
[[ -s "${compiler}" ]] || { echo "error: staged compiler binary missing: ${compiler}" >&2; exit 1; }
[[ -s "${green_tool}" ]] || { echo "error: staged Green AI tool missing: ${green_tool}" >&2; exit 1; }

mkdir -p "${OUT_DIR}"
OUT_DIR="$(cd "${OUT_DIR}" && pwd)"
STAGE_DIR="$(cd "${STAGE_DIR}" && pwd)"
version_no_v="${VERSION#v}"
stem="shorthand-${version_no_v}-${PLATFORM}"
archive="${OUT_DIR}/${stem}.tar"
sbom="${OUT_DIR}/${stem}.spdx.json"
provenance="${OUT_DIR}/${stem}.provenance.json"
checksums="${OUT_DIR}/${stem}.SHA256SUMS"
manifest="${OUT_DIR}/${stem}.manifest"

commit_sha="$(git -C "${ROOT_DIR}" rev-parse HEAD)"
source_date_epoch="${SOURCE_DATE_EPOCH:-$(git -C "${ROOT_DIR}" show -s --format=%ct HEAD)}"
[[ "${source_date_epoch}" =~ ^[0-9]+$ ]] || {
  echo "error: invalid SOURCE_DATE_EPOCH value: ${source_date_epoch}" >&2
  exit 1
}
generated_at="$(python3 -c '
import datetime, sys
epoch = int(sys.argv[1])
print(datetime.datetime.fromtimestamp(epoch, tz=datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"))
' "${source_date_epoch}")"

rm -f "${archive}" "${sbom}" "${provenance}" "${checksums}" "${manifest}"
python3 -c '
import os, pathlib, stat, sys, tarfile

stage_dir = pathlib.Path(sys.argv[1])
archive_path = pathlib.Path(sys.argv[2])
mtime = int(sys.argv[3])

entries = []
for root, dirs, files in os.walk(stage_dir, followlinks=False):
    dirs.sort()
    files.sort()
    root_path = pathlib.Path(root)
    rel_root = root_path.relative_to(stage_dir)
    if rel_root != pathlib.Path("."):
        entries.append((rel_root.as_posix(), root_path))
    for name in files:
        p = root_path / name
        entries.append((p.relative_to(stage_dir).as_posix(), p))

entries.sort(key=lambda item: item[0].encode("utf-8"))

with tarfile.open(archive_path, "w", format=tarfile.GNU_FORMAT) as tf:
    root_info = tarfile.TarInfo(name=".")
    root_info.type = tarfile.DIRTYPE
    root_info.mode = 0o755
    root_info.uid = 0
    root_info.gid = 0
    root_info.uname = ""
    root_info.gname = ""
    root_info.mtime = mtime
    tf.addfile(root_info)

    for rel_posix, full_path in entries:
        arcname = "./" + rel_posix
        st = os.lstat(full_path)
        info = tarfile.TarInfo(name=arcname)
        info.uid = 0
        info.gid = 0
        info.uname = ""
        info.gname = ""
        info.mtime = mtime
        if stat.S_ISLNK(st.st_mode):
            info.type = tarfile.SYMTYPE
            info.linkname = os.readlink(full_path)
            info.mode = 0o777
            tf.addfile(info)
        elif stat.S_ISDIR(st.st_mode):
            info.type = tarfile.DIRTYPE
            info.mode = 0o755
            tf.addfile(info)
        elif stat.S_ISREG(st.st_mode):
            info.type = tarfile.REGTYPE
            info.size = st.st_size
            info.mode = 0o755 if (st.st_mode & 0o111) else 0o644
            with open(full_path, "rb") as f:
                tf.addfile(info, f)
        else:
            raise RuntimeError(f"unsupported file type in release stage: {full_path}")
' "${STAGE_DIR}" "${archive}" "${source_date_epoch}"
archive_sha="$(cmake -E sha256sum "${archive}" | awk '{print $1}')"

cat > "${sbom}" <<JSON
{
  "spdxVersion": "SPDX-2.3",
  "dataLicense": "CC0-1.0",
  "SPDXID": "SPDXRef-DOCUMENT",
  "name": "ShortHand ${VERSION} ${PLATFORM} release artifact SBOM",
  "documentNamespace": "https://github.com/amarbanerjee23/ShortHand_Compiler/releases/${VERSION}/${PLATFORM}/${archive_sha}",
  "creationInfo": {
    "created": "${generated_at}",
    "creators": ["Tool: scripts/prepare_release_bundle.sh"]
  },
  "packages": [
    {
      "name": "${stem}.tar",
      "SPDXID": "SPDXRef-Package-ShortHand-${PLATFORM}",
      "versionInfo": "${version_no_v}",
      "downloadLocation": "NOASSERTION",
      "filesAnalyzed": false,
      "checksums": [{"algorithm": "SHA256", "checksumValue": "${archive_sha}"}],
      "licenseConcluded": "NOASSERTION",
      "licenseDeclared": "NOASSERTION",
      "copyrightText": "NOASSERTION"
    }
  ],
  "relationships": [{
    "spdxElementId": "SPDXRef-DOCUMENT",
    "relationshipType": "DESCRIBES",
    "relatedSpdxElement": "SPDXRef-Package-ShortHand-${PLATFORM}"
  }]
}
JSON

cat > "${provenance}" <<JSON
{
  "schema_version": "shorthand.release.bundle_provenance.v2",
  "repository": "amarbanerjee23/ShortHand_Compiler",
  "commit": "${commit_sha}",
  "version": "${VERSION}",
  "platform": "${PLATFORM}",
  "artifact": "${stem}.tar",
  "artifact_sha256": "${archive_sha}",
  "sbom": "${stem}.spdx.json",
  "release_status": "unsigned_candidate",
  "attestation_status": "pending_oidc_attestation",
  "production_claim": false,
  "generated_at": "${generated_at}"
}
JSON

(
  cd "${OUT_DIR}"
  for subject in "${stem}.tar" "${stem}.spdx.json" "${stem}.provenance.json"; do
    # Native Windows CMake may emit drive-letter paths and CRLF. Only consume
    # its digest, then write the portable basename and newline through Bash.
    digest="$(cmake -E sha256sum "${subject}" | awk '{print $1}')"
    printf '%s  %s\n' "${digest}" "${subject}"
  done
) > "${checksums}"

cat > "${manifest}" <<EOF
schema=shorthand.release.bundle.v2
version=${VERSION}
platform=${PLATFORM}
commit=${commit_sha}
artifact=${stem}.tar
artifact_sha256=${archive_sha}
sbom=${stem}.spdx.json
provenance=${stem}.provenance.json
checksums=${stem}.SHA256SUMS
release_status=unsigned_candidate
production_claim=false
EOF

printf 'PREPARED_RELEASE_BUNDLE version=%s platform=%s artifact=%s sha256=%s\n' "${VERSION}" "${PLATFORM}" "${archive}" "${archive_sha}"
