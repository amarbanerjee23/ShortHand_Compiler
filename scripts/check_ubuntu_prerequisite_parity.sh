#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CI_FILE="${SHORTHAND_CI_FILE:-${ROOT_DIR}/.github/workflows/ci.yml}"
README_FILE="${SHORTHAND_README_FILE:-${ROOT_DIR}/README.md}"
POLICY_FILE="${SHORTHAND_TOOLCHAIN_POLICY_FILE:-${ROOT_DIR}/docs/toolchain_policy.md}"
SETUP_FILE="${SHORTHAND_SETUP_SCRIPT:-${ROOT_DIR}/setup_build_infra.sh}"
DOCKERFILE="${SHORTHAND_DOCKERFILE:-${ROOT_DIR}/Dockerfile}"

for path in "${CI_FILE}" "${README_FILE}" "${POLICY_FILE}" "${SETUP_FILE}" "${DOCKERFILE}"; do
  if [[ ! -s "${path}" ]]; then
    echo "error: missing or empty prerequisite parity file: ${path}" >&2
    exit 1
  fi
done

python3 - "${CI_FILE}" "${README_FILE}" "${POLICY_FILE}" "${SETUP_FILE}" "${DOCKERFILE}" <<'PY'
import re
import shlex
import sys
from pathlib import Path

ci_path, readme_path, policy_path, setup_path, dockerfile_path = [Path(p) for p in sys.argv[1:6]]

CI_ONLY_PACKAGES = {
    "python3-venv",
    "libmlir-18-dev",
    "mlir-18-tools",
    "llvm-18-tools",
}

DOCKERFILE_BUILDER_EXEMPT = {
    "clang-format",
}


def extract_continued_command(text: str, pattern: str) -> str:
    lines = text.splitlines()
    regex = re.compile(pattern)
    for i, line in enumerate(lines):
        if regex.search(line):
            parts = []
            j = i
            while j < len(lines):
                raw = lines[j].rstrip()
                if raw.endswith("\\"):
                    parts.append(raw[:-1])
                    j += 1
                else:
                    parts.append(raw)
                    break
            return " ".join(parts)
    return ""


def parse_apt_packages(cmd: str) -> list[str]:
    tokens = shlex.split(cmd)
    if "install" not in tokens:
        return []
    idx = tokens.index("install") + 1
    pkgs = []
    for tok in tokens[idx:]:
        if tok in {"&&", "||", ";", "|"}:
            break
        if tok.startswith("-"):
            continue
        pkgs.append(tok)
    return pkgs


def extract_ci_ubuntu_core_packages(path: Path) -> list[str]:
    text = path.read_text(encoding="utf-8")
    m_job = re.search(r"^  ubuntu-core:\s*$", text, re.MULTILINE)
    if not m_job:
        raise ValueError(f"{path}: could not locate ubuntu-core job")
    rest = text[m_job.end():]
    m_next = re.search(r"^  [a-zA-Z0-9_-]+:\s*$", rest, re.MULTILINE)
    job_block = rest[:m_next.start()] if m_next else rest

    cmd = extract_continued_command(job_block, r"bash\s+scripts/install_ci_ubuntu_packages\.sh\b")
    if not cmd:
        raise ValueError(f"{path}: could not locate install_ci_ubuntu_packages.sh invocation in ubuntu-core")
    tokens = shlex.split(cmd)
    start = tokens.index("scripts/install_ci_ubuntu_packages.sh") + 1
    pkgs = []
    for tok in tokens[start:]:
        if tok in {"&&", "||", ";", "|"}:
            break
        if tok.startswith("-"):
            continue
        pkgs.append(tok)
    return pkgs


def extract_markdown_apt_packages(path: Path) -> list[str]:
    text = path.read_text(encoding="utf-8")
    cmd = extract_continued_command(text, r"sudo\s+apt-get\s+install\b")
    if not cmd:
        raise ValueError(f"{path}: could not locate 'sudo apt-get install' command")
    return parse_apt_packages(cmd)


def extract_setup_hint_packages(path: Path) -> list[str]:
    text = path.read_text(encoding="utf-8")
    m = re.search(r'^INSTALL_HINT="([^"]+)"', text, re.MULTILINE)
    if not m:
        raise ValueError(f"{path}: could not locate INSTALL_HINT assignment")
    return parse_apt_packages(m.group(1))


def extract_dockerfile_builder_packages(path: Path) -> list[str]:
    text = path.read_text(encoding="utf-8")
    m_builder = re.search(r"^FROM\s+\S+\s+AS\s+builder\b.*?(?=^FROM\s+|\Z)", text, re.MULTILINE | re.DOTALL)
    if not m_builder:
        raise ValueError(f"{path}: could not locate builder stage")
    builder = m_builder.group(0)
    cmd = extract_continued_command(builder, r"\bapt-get\b.*\binstall\b")
    if not cmd:
        raise ValueError(f"{path}: could not locate apt-get install in builder stage")
    # Remove leading '&&' if the install line is chained after update
    cmd = re.sub(r"^\s*&&\s*", "", cmd)
    return parse_apt_packages(cmd)


errors: list[str] = []

try:
    ci_pkgs = extract_ci_ubuntu_core_packages(ci_path)
except ValueError as exc:
    print(f"error: {exc}", file=sys.stderr)
    sys.exit(1)

seen: set[str] = set()
dups: list[str] = []
for pkg in ci_pkgs:
    if pkg in seen and pkg not in dups:
        dups.append(pkg)
    seen.add(pkg)
if dups:
    errors.append(f"{ci_path}: duplicate package(s) in ubuntu-core install list: {', '.join(dups)}")

mandatory = sorted(set(ci_pkgs) - CI_ONLY_PACKAGES)
if not mandatory:
    print(f"error: {ci_path}: derived mandatory Ubuntu package list is empty", file=sys.stderr)
    sys.exit(1)

targets = [
    ("README.md", readme_path, extract_markdown_apt_packages, set()),
    ("docs/toolchain_policy.md", policy_path, extract_markdown_apt_packages, set()),
    ("setup_build_infra.sh", setup_path, extract_setup_hint_packages, set()),
    ("Dockerfile", dockerfile_path, extract_dockerfile_builder_packages, DOCKERFILE_BUILDER_EXEMPT),
]

for label, path, extractor, exempt in targets:
    try:
        pkgs = set(extractor(path))
    except ValueError as exc:
        errors.append(str(exc))
        continue
    required_for_target = set(mandatory) - exempt
    missing = sorted(required_for_target - pkgs)
    if missing:
        errors.append(f"{label} ({path}) missing mandatory Ubuntu package(s): {', '.join(missing)}")

if errors:
    for err in errors:
        print(f"error: {err}", file=sys.stderr)
    sys.exit(1)

print(
    f"PASS Ubuntu prerequisite parity check ({len(mandatory)} mandatory packages verified across README.md, docs/toolchain_policy.md, setup_build_infra.sh, Dockerfile, and .github/workflows/ci.yml)"
)
PY
