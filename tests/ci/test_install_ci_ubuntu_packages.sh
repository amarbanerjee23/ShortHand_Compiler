#!/usr/bin/env bash
# Exercise the real control flow without privileges, network or a package install.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
export TMPDIR="$tmp" PATH="$tmp:$PATH" ARCH=amd64
sed 's|^sources=/etc/apt/sources.list.d/ubuntu.sources$|sources="$TMPDIR/ubuntu.sources"|' \
  "$root/scripts/install_ci_ubuntu_packages.sh" > "$tmp/install"
grep -Fqx 'sources="$TMPDIR/ubuntu.sources"' "$tmp/install"

cat > "$tmp/dpkg" <<'SH'
#!/usr/bin/env bash
[[ "$*" == --print-architecture ]] || exit 2
echo "${ARCH:-amd64}"
SH
cat > "$tmp/sudo" <<'SH'
#!/usr/bin/env bash
set -euo pipefail
for arg in "$@"; do
  if [[ "$arg" == Dir::Etc::sourcelist=* ]]; then
    file="${arg#*=}"
  fi
done
echo "$*" >> "$TMPDIR/calls"
for setting in Dir::Etc::sourceparts=- Acquire::Retries=1 Acquire::http::Timeout=15 Acquire::https::Timeout=15; do
  [[ " $* " == *" -o $setting "* ]] || exit 3
done
if [[ "$1" == timeout ]]; then
  [[ "$*" == 'timeout --kill-after=15s 180s apt-get '*'-o APT::Update::Error-Mode=any update' ]] || exit 4
  cp "$file" "$TMPDIR/last-update"
  if [[ $(wc -l < "$TMPDIR/calls") == 1 ]]; then exit "$FIRST"; fi
  exit "$SECOND"
fi
[[ "$*" == 'apt-get '*" install -y clang-18 g++ libssl-dev" ]] || exit 5
cmp "$file" "$TMPDIR/last-update"
exit "$INSTALL"
SH
chmod +x "$tmp/sudo" "$tmp/dpkg"

check() {
  local first="$1" second="$2" install="$3" expected="$4" calls="$5" result=0
  : > "$tmp/calls"
  FIRST="$first" SECOND="$second" INSTALL="$install" \
    bash "$tmp/install" clang-18 g++ libssl-dev 2>"$tmp/stderr" || result=$?
  if [[ "$result" != "$expected" || $(wc -l < "$tmp/calls") != "$calls" ]]; then
    cat "$tmp/calls" "$tmp/stderr" >&2
    echo "unexpected result $result for $*" >&2
    exit 1
  fi
  [[ -z "$(find "$tmp" -name '*.sources' ! -name ubuntu.sources -print)" ]]
}

check 0 0 0 1 0  # Missing sources must stop before sudo.
cat > "$tmp/ubuntu.sources" <<'SOURCES'
Types: deb
URIs: mirror+file:/etc/apt/apt-mirrors.txt
Suites: noble noble-updates noble-security
Components: main universe
Signed-By: /usr/share/keyrings/ubuntu-archive-keyring.gpg
SOURCES
cp "$tmp/ubuntu.sources" "$tmp/original"
check 0 0 0 0 2
cmp "$tmp/original" "$tmp/last-update"
check 124 0 0 0 3  # Index refresh timed out. Only the refresh may be replayed.
sed 's|^URIs: .*|URIs: https://archive.ubuntu.com/ubuntu/|' "$tmp/original" > "$tmp/canonical"
cmp "$tmp/canonical" "$tmp/last-update"
cmp "$tmp/original" "$tmp/ubuntu.sources"
check 100 100 0 100 2  # Persistent update failure prevents installation.
check 124 124 0 124 2
check 1 0 0 1 1  # No retry of sudo errors.
check 0 0 100 100 2  # No retry of a failed package transaction.
check 124 0 100 100 3  # Cleanup after failover must preserve the install error.
sed 's|^URIs: .*|URIs: http://azure.archive.ubuntu.com/ubuntu/|' "$tmp/original" > "$tmp/ubuntu.sources"
check 100 0 0 0 3
cmp "$tmp/canonical" "$tmp/last-update"
sed 's|^URIs: .*|URIs: http://ports.ubuntu.com/ubuntu-ports/|' "$tmp/original" > "$tmp/ubuntu.sources"
ARCH=arm64 check 137 0 0 0 3
cmp "$tmp/ubuntu.sources" "$tmp/last-update"
cp "$tmp/original" "$tmp/ubuntu.sources"
printf '\nTypes: deb\nURIs: https://security.ubuntu.com/ubuntu/\nSuites: noble-security\nComponents: main\n' > "$tmp/security"
cat "$tmp/security" >> "$tmp/ubuntu.sources"
check 100 0 0 0 3
cat "$tmp/canonical" "$tmp/security" | cmp - "$tmp/last-update"
echo 'PASS Ubuntu CI package installation and mirror failover'
