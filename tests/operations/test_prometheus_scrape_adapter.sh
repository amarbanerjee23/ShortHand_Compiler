#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
WORK_DIR="$(mktemp -d)"
BUILD_DIR="${WORK_DIR}/build"
INSTALL_DIR="${WORK_DIR}/install"
SERVER_LOG="${WORK_DIR}/server.log"
SERVER_PID=""
CURRENT_STAGE="initialization"

cleanup() {
  if [[ -n "${SERVER_PID}" ]] && kill -0 "${SERVER_PID}" 2>/dev/null; then
    kill "${SERVER_PID}" 2>/dev/null || true
    wait "${SERVER_PID}" 2>/dev/null || true
  fi
  rm -rf "${WORK_DIR}"
}

on_error() {
  local status=$?
  echo "FAIL Prometheus adapter stage=${CURRENT_STAGE} line=${BASH_LINENO[0]} command=${BASH_COMMAND}" >&2
  cat "${SERVER_LOG}" >&2 2>/dev/null || true
  exit "${status}"
}

trap cleanup EXIT
trap on_error ERR

stage() {
  CURRENT_STAGE="$1"
  printf 'PROMETHEUS_ADAPTER_STAGE %s\n' "${CURRENT_STAGE}"
}

stage configure
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="${INSTALL_DIR}" \
  -DSHORTHAND_BUILD_TESTING=OFF \
  -DSHORTHAND_BUILD_OTLP_EXPORTER=OFF

stage build
# Installation consumes the complete configured SDK. Build its default target
# so newly installed libraries cannot be omitted by a second target inventory.
cmake --build "${BUILD_DIR}" --parallel 2

ADAPTER="${BUILD_DIR}/shorthand_prometheus_adapter"
[[ -x "${ADAPTER}" ]] || { echo "error: adapter executable was not produced" >&2; exit 1; }

stage start-loopback-server
"${ADAPTER}" \
  --listen 127.0.0.1 \
  --port 0 \
  --max-requests 4 \
  --read-timeout-ms 2000 \
  --request-limit-bytes 4096 \
  >"${SERVER_LOG}" 2>&1 &
SERVER_PID=$!

port=""
for _ in $(seq 1 100); do
  port="$(sed -n 's/.*PROMETHEUS_ADAPTER_LISTENING .* port=\([0-9][0-9]*\).*/\1/p' "${SERVER_LOG}" | tail -n 1)"
  [[ -n "${port}" ]] && break
  if ! kill -0 "${SERVER_PID}" 2>/dev/null; then
    echo "error: adapter exited before readiness" >&2
    cat "${SERVER_LOG}" >&2 || true
    exit 1
  fi
  sleep 0.05
done
[[ "${port}" =~ ^[0-9]+$ ]] || { echo "error: adapter readiness port was not reported" >&2; exit 1; }

http_request() {
  local request="$1"
  local output="$2"
  exec 3<>"/dev/tcp/127.0.0.1/${port}"
  printf '%b' "${request}" >&3
  cat <&3 >"${output}"
  exec 3<&-
  exec 3>&-
}

stage metrics-endpoint
http_request 'GET /metrics HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n' "${WORK_DIR}/metrics.response"
grep -Fq 'HTTP/1.1 200 OK' "${WORK_DIR}/metrics.response"
grep -Fqi 'Content-Type: text/plain; version=0.0.4; charset=utf-8' "${WORK_DIR}/metrics.response"
grep -Fq 'Cache-Control: no-store' "${WORK_DIR}/metrics.response"
grep -Fq 'X-Content-Type-Options: nosniff' "${WORK_DIR}/metrics.response"
grep -Fq 'shorthand_runtime_infer_total 0' "${WORK_DIR}/metrics.response"
grep -Fq 'shorthand_runtime_models 0' "${WORK_DIR}/metrics.response"
grep -Fq 'shorthand_runtime_last_infer_info{status="not_executed",backend="none",reason="not_run"} 1' "${WORK_DIR}/metrics.response"

stage health-endpoint
http_request 'GET /healthz HTTP/1.1\r\nHost: localhost\r\n\r\n' "${WORK_DIR}/health.response"
grep -Fq 'HTTP/1.1 200 OK' "${WORK_DIR}/health.response"
grep -Fq $'\r\nok\n' "${WORK_DIR}/health.response"

stage not-found-endpoint
http_request 'GET /private HTTP/1.1\r\nHost: localhost\r\n\r\n' "${WORK_DIR}/not-found.response"
grep -Fq 'HTTP/1.1 404 Not Found' "${WORK_DIR}/not-found.response"

stage method-policy
http_request 'POST /metrics HTTP/1.1\r\nHost: localhost\r\nContent-Length: 0\r\n\r\n' "${WORK_DIR}/method.response"
grep -Fq 'HTTP/1.1 405 Method Not Allowed' "${WORK_DIR}/method.response"
grep -Fq 'Allow: GET' "${WORK_DIR}/method.response"

stage deterministic-shutdown
wait "${SERVER_PID}"
SERVER_PID=""
grep -Fq 'PROMETHEUS_ADAPTER_STOPPED requests=4' "${SERVER_LOG}"

stage slow-read-and-concurrency
SLOW_SERVER_LOG="${WORK_DIR}/slow_server.log"
"${ADAPTER}" \
  --listen 127.0.0.1 \
  --port 0 \
  --max-requests 2 \
  --read-timeout-ms 400 \
  --request-limit-bytes 4096 \
  >"${SLOW_SERVER_LOG}" 2>&1 &
SERVER_PID=$!

slow_port=""
for _ in $(seq 1 100); do
  slow_port="$(sed -n 's/.*PROMETHEUS_ADAPTER_LISTENING .* port=\([0-9][0-9]*\).*/\1/p' "${SLOW_SERVER_LOG}" | tail -n 1)"
  [[ -n "${slow_port}" ]] && break
  if ! kill -0 "${SERVER_PID}" 2>/dev/null; then
    echo "error: slow-test adapter exited before readiness" >&2
    cat "${SLOW_SERVER_LOG}" >&2 || true
    exit 1
  fi
  sleep 0.05
done
[[ "${slow_port}" =~ ^[0-9]+$ ]] || { echo "error: slow-test adapter readiness port was not reported" >&2; exit 1; }

python3 - "${slow_port}" <<'PY'
import select
import socket
import sys
import threading
import time

port = int(sys.argv[1])
slow_started = threading.Event()
slow_result = {}

def slow_client():
    start = time.monotonic()
    chunks = []
    with socket.create_connection(("127.0.0.1", port), timeout=5.0) as sock:
        sock.settimeout(2.0)
        payload = b"GET /metrics HTTP/1.1\r\nHost: localhost\r\n"
        for idx, b in enumerate(payload):
            try:
                sock.sendall(bytes([b]))
            except OSError:
                break
            if idx == 0:
                slow_started.set()
            # Drip 1 byte every 200ms (< 400ms read timeout) without sending \r\n\r\n;
            # wake immediately if the server sends 408 or closes the socket.
            readable, _, _ = select.select([sock], [], [], 0.20)
            if readable:
                try:
                    data = sock.recv(4096)
                    if data:
                        chunks.append(data)
                except OSError:
                    pass
                break
        # Drain any remaining response until EOF
        while True:
            try:
                data = sock.recv(4096)
                if not data:
                    break
                chunks.append(data)
            except OSError:
                break
    slow_result["elapsed"] = time.monotonic() - start
    slow_result["response"] = b"".join(chunks).decode("utf-8", errors="replace")

t = threading.Thread(target=slow_client)
t.start()
assert slow_started.wait(timeout=2.0), "slow client did not start"

# Concurrent /healthz must complete promptly without being blocked by the slow client
health_start = time.monotonic()
with socket.create_connection(("127.0.0.1", port), timeout=2.0) as sock:
    sock.settimeout(2.0)
    sock.sendall(b"GET /healthz HTTP/1.1\r\nHost: localhost\r\n\r\n")
    health_chunks = []
    while True:
        data = sock.recv(4096)
        if not data:
            break
        health_chunks.append(data)
health_elapsed = time.monotonic() - health_start
health_resp = b"".join(health_chunks).decode("utf-8", errors="replace")

t.join(timeout=5.0)
assert not t.is_alive(), "slow client thread hung"

if "HTTP/1.1 200 OK" not in health_resp or "\r\n\r\nok\n" not in health_resp:
    raise AssertionError(f"unexpected /healthz response: {health_resp!r}")
if health_elapsed >= 0.35:
    raise AssertionError(f"concurrent /healthz was blocked by slow client: {health_elapsed:.3f}s")

slow_elapsed = slow_result["elapsed"]
slow_resp = slow_result["response"]
if "HTTP/1.1 408 Request Timeout" not in slow_resp:
    raise AssertionError(f"expected 408 Request Timeout for slow client, got: {slow_resp!r}")
if slow_elapsed < 0.30 or slow_elapsed > 0.90:
    raise AssertionError(f"slow client deadline not enforced properly: elapsed={slow_elapsed:.3f}s")

print(f"PASS slow-read-and-concurrency healthz={health_elapsed:.3f}s slow_timeout={slow_elapsed:.3f}s")
PY

wait "${SERVER_PID}"
SERVER_PID=""
grep -Fq 'PROMETHEUS_ADAPTER_STOPPED requests=2' "${SLOW_SERVER_LOG}"

stage invalid-listen-rejected
if "${ADAPTER}" --listen not-an-ip --port 9464 >"${WORK_DIR}/invalid.out" 2>&1; then
  echo "error: invalid listen address unexpectedly succeeded" >&2
  exit 1
fi
grep -Fq 'invalid IPv4 listen address' "${WORK_DIR}/invalid.out"

stage install
cmake --install "${BUILD_DIR}"
[[ -x "${INSTALL_DIR}/bin/shorthand_prometheus_adapter" ]] || {
  echo "error: installed Prometheus adapter executable is missing" >&2
  find "${INSTALL_DIR}" -maxdepth 4 -print >&2 || true
  exit 1
}

stage abi-unchanged
bash "${ROOT_DIR}/scripts/check_runtime_abi_api_stability.sh"

stage complete
echo "PASS Prometheus scrape endpoint host adapter gate"
