#!/usr/bin/env bash
# Install from Ubuntu only. A stalled mirror must not exhaust the test job.
set -euo pipefail

sources=/etc/apt/sources.list.d/ubuntu.sources
[[ -s "$sources" ]] || { echo "Missing Ubuntu sources: $sources" >&2; exit 1; }
(( $# )) || { echo 'Expected at least one package' >&2; exit 1; }

apt_options=(
  -o Dir::Etc::sourceparts=-
  -o Acquire::Retries=1
  -o Acquire::http::Timeout=15
  -o Acquire::https::Timeout=15
)

update_indexes() {
  # A per-request timeout cannot bound an entire mirror list. Reject partial
  # updates as well, so a stale local index cannot mask an unavailable mirror.
  sudo timeout --kill-after=15s 180s apt-get "${apt_options[@]}" \
    -o "Dir::Etc::sourcelist=$sources" -o APT::Update::Error-Mode=any update
}

update_indexes || {
  status=$?
  case "$status" in
    100|124|137) ;;  # APT error, timeout or timeout escalation
    *) exit "$status" ;;
  esac
  echo "Ubuntu index update failed ($status). Retrying once." >&2
  if [[ "$(dpkg --print-architecture)" == amd64 ]]; then
    # Retain the image's suites, components and signing keys. Only the two
    # hosted runner mirror forms change. Leave ARM's Ubuntu Ports intact.
    fallback="$(mktemp --suffix=.sources)"
    trap 'rm -f "$fallback"' EXIT
    sed -E 's#(mirror\+file:/etc/apt/apt-mirrors\.txt|https?://azure\.archive\.ubuntu\.com/ubuntu/?)([[:space:]]|$)#https://archive.ubuntu.com/ubuntu/\2#g' \
      "$sources" > "$fallback"
    sources="$fallback"
  fi
  update_indexes
}

# Reuse the successful index source. Never kill or replay a dpkg transaction.
sudo apt-get "${apt_options[@]}" -o "Dir::Etc::sourcelist=$sources" install -y "$@"
