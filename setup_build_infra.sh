#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/src"
BUILD_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/build"
INSTALL_HINT="sudo apt-get install -y build-essential make g++ flex bison libfl-dev llvm llvm-dev clang clang-format cmake ninja-build ccache libssl-dev openssl python3 jq"
ORT_VERSION="1.30.0"

ENABLE_ONNX=1
RUN_CI_GATES=0
if [[ "${CI:-}" == "true" ]]; then
  RUN_CI_GATES=1
fi

usage() {
  cat <<'EOF'
Usage: bash setup_build_infra.sh [--no-onnx] [--ci] [-h|--help]

Options:
  --no-onnx  Disable ONNX Runtime auto-provisioning and build deterministic fallback (SHORTHAND_HAS_ONNXRUNTIME=0).
  --ci       Run all full CI validation gates (production_readiness_gate.sh, validate_language.sh --strict, smoke_test.sh).
  -h, --help Show this help message.
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --no-onnx)
      ENABLE_ONNX=0
      shift
      ;;
    --ci)
      RUN_CI_GATES=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "error: unknown option: $1" >&2
      usage >&2
      exit 1
      ;;
  esac
done

UNAME_S="$(uname -s)"
UNAME_M="$(uname -m)"
echo "ShortHand setup for ${UNAME_S}/${UNAME_M}"
case "${UNAME_S}/${UNAME_M}" in
  Linux/x86_64|Linux/aarch64|Linux/arm64|Darwin/x86_64|Darwin/arm64|MINGW*/x86_64|MSYS*/x86_64) ;;
  *) echo "warning: untested platform ${UNAME_S}/${UNAME_M}" ;;
esac

missing=0
for tool in make g++ bison flex llvm-config llc clang cmake ninja python3 jq openssl; do
  if ! command -v "${tool}" >/dev/null 2>&1; then
    echo "error: required tool missing: ${tool}" >&2
    missing=1
  fi
done
if [[ "${missing}" -ne 0 ]]; then
  echo "Ubuntu install hint: ${INSTALL_HINT}" >&2
  echo "Toolchain policy: this repo does not vendor Flex/LLVM/llc binaries; install them with your OS package manager, pinned container image, or external CI cache. See docs/toolchain_policy.md." >&2
  exit 1
fi

echo "Tool versions:"
g++ --version | head -n 1
bison --version | head -n 1
flex --version
llvm-config --version
llc --version | head -n 1
clang --version | head -n 1
cmake --version | head -n 1
ninja --version
python3 --version
jq --version
openssl version

PROBE_DIR="$(mktemp -d)"
trap 'rm -rf "${PROBE_DIR}"' EXIT

echo "Checking Flex runtime linkage..."
if ! printf 'int main(){return 0;}\n' | g++ -x c++ - -lfl -o "${PROBE_DIR}/check_flex_lib" >"${PROBE_DIR}/check_flex_lib.out" 2>"${PROBE_DIR}/check_flex_lib.err"; then
  echo "error: Flex runtime library is not linkable. On Ubuntu install libfl-dev." >&2
  echo "Ubuntu install hint: ${INSTALL_HINT}" >&2
  cat "${PROBE_DIR}/check_flex_lib.err" >&2
  exit 1
fi

echo "Checking OpenSSL 3.0 Crypto headers and linkage..."
OPENSSL_PROBE_FLAGS=()
if [[ -n "${OPENSSL_ROOT_DIR:-}" ]]; then
  OPENSSL_PROBE_FLAGS+=("-I${OPENSSL_ROOT_DIR}/include" "-L${OPENSSL_ROOT_DIR}/lib")
fi
if ! g++ -x c++ - ${OPENSSL_PROBE_FLAGS[@]+"${OPENSSL_PROBE_FLAGS[@]}"} -lcrypto -o "${PROBE_DIR}/check_openssl_lib" >"${PROBE_DIR}/check_openssl_lib.out" 2>"${PROBE_DIR}/check_openssl_lib.err" <<'CPP'
#include <openssl/evp.h>
#include <openssl/opensslv.h>
#if !defined(OPENSSL_VERSION_MAJOR) || OPENSSL_VERSION_MAJOR < 3
#error "OpenSSL 3.0 or newer is required"
#endif
int main() {
  return EVP_sha256() == nullptr ? 1 : 0;
}
CPP
then
  echo "error: OpenSSL 3.0 Crypto headers/library (-lcrypto) are missing or not linkable. On Ubuntu install libssl-dev." >&2
  echo "Ubuntu install hint: ${INSTALL_HINT}" >&2
  cat "${PROBE_DIR}/check_openssl_lib.err" >&2
  exit 1
fi

# Auto-provision the pinned ONNX Runtime CPU SDK on all four platforms supported
# by scripts/install_ci_onnxruntime_cpu.sh unless --no-onnx is passed. Unsupported
# hosts fall back deterministically to SHORTHAND_HAS_ONNXRUNTIME=0.
if [[ "${ENABLE_ONNX}" -eq 0 ]]; then
  echo "ONNX Runtime auto-provisioning disabled (--no-onnx); building deterministic fallback (SHORTHAND_HAS_ONNXRUNTIME=0)."
  unset ONNXRUNTIME_ROOT
else
  ORT_SUPPORTED=0
  ORT_SHARED_LIB="libonnxruntime.so"
  case "${UNAME_S}/${UNAME_M}" in
    Linux/x86_64|Linux/aarch64|Linux/arm64)
      ORT_SUPPORTED=1
      ORT_SHARED_LIB="libonnxruntime.so"
      ;;
    Darwin/arm64)
      ORT_SUPPORTED=1
      ORT_SHARED_LIB="libonnxruntime.dylib"
      ;;
    MINGW*/x86_64|MSYS*/x86_64)
      ORT_SUPPORTED=1
      ORT_SHARED_LIB="onnxruntime.dll"
      ;;
    Darwin/*)
      ORT_SHARED_LIB="libonnxruntime.dylib"
      ;;
  esac

  if [[ -n "${ONNXRUNTIME_ROOT:-}" && -s "${ONNXRUNTIME_ROOT}/include/onnxruntime_cxx_api.h" && -s "${ONNXRUNTIME_ROOT}/lib/${ORT_SHARED_LIB}" ]]; then
    ORT_ROOT="${ONNXRUNTIME_ROOT}"
    echo "Using preconfigured ONNX Runtime CPU SDK at ${ORT_ROOT}."
  elif [[ "${ORT_SUPPORTED}" -eq 1 ]]; then
    DEFAULT_ORT_ROOT="${XDG_CACHE_HOME:-${HOME}/.cache}/shorthand/onnxruntime-${ORT_VERSION}"
    if [[ "${CI:-}" == "true" && -n "${RUNNER_TEMP:-}" ]]; then
      DEFAULT_ORT_ROOT="${RUNNER_TEMP}/shorthand-onnxruntime-${ORT_VERSION}"
    fi
    ORT_ROOT="${ONNXRUNTIME_ROOT:-${DEFAULT_ORT_ROOT}}"
    if [[ ! -s "${ORT_ROOT}/include/onnxruntime_cxx_api.h" || ! -s "${ORT_ROOT}/lib/${ORT_SHARED_LIB}" ]]; then
      echo "Provisioning pinned ONNX Runtime ${ORT_VERSION} CPU SDK at ${ORT_ROOT}."
      mkdir -p "$(dirname "${ORT_ROOT}")"
      bash "${ROOT_DIR}/scripts/install_ci_onnxruntime_cpu.sh" "${ORT_ROOT}"
    else
      echo "Reusing cached ONNX Runtime ${ORT_VERSION} CPU SDK at ${ORT_ROOT}."
    fi
    test -s "${ORT_ROOT}/include/onnxruntime_cxx_api.h"
    test -s "${ORT_ROOT}/lib/${ORT_SHARED_LIB}"
    export ONNXRUNTIME_ROOT="${ORT_ROOT}"
  else
    echo "warning: no pinned ONNX Runtime ${ORT_VERSION} CPU SDK for ${UNAME_S}/${UNAME_M}; building deterministic fallback (SHORTHAND_HAS_ONNXRUNTIME=0)." >&2
    unset ONNXRUNTIME_ROOT
  fi

  if [[ -n "${ONNXRUNTIME_ROOT:-}" ]]; then
    case "${UNAME_S}" in
      Darwin)
        export DYLD_LIBRARY_PATH="${ONNXRUNTIME_ROOT}/lib${DYLD_LIBRARY_PATH:+:${DYLD_LIBRARY_PATH}}"
        if [[ -n "${GITHUB_ENV:-}" ]]; then
          printf 'ONNXRUNTIME_ROOT=%s\n' "${ONNXRUNTIME_ROOT}" >> "${GITHUB_ENV}"
          printf 'DYLD_LIBRARY_PATH=%s\n' "${DYLD_LIBRARY_PATH}" >> "${GITHUB_ENV}"
        fi
        ;;
      MINGW*|MSYS*)
        export PATH="${ONNXRUNTIME_ROOT}/lib:${PATH}"
        if [[ -n "${GITHUB_ENV:-}" ]]; then
          printf 'ONNXRUNTIME_ROOT=%s\n' "${ONNXRUNTIME_ROOT}" >> "${GITHUB_ENV}"
        fi
        ;;
      *)
        export LD_LIBRARY_PATH="${ONNXRUNTIME_ROOT}/lib${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
        if [[ -n "${GITHUB_ENV:-}" ]]; then
          printf 'ONNXRUNTIME_ROOT=%s\n' "${ONNXRUNTIME_ROOT}" >> "${GITHUB_ENV}"
          printf 'LD_LIBRARY_PATH=%s\n' "${LD_LIBRARY_PATH}" >> "${GITHUB_ENV}"
        fi
        ;;
    esac
  fi
fi

cat > "${ROOT_DIR}/shorthand_env.sh" <<ENV
# Generated by setup_build_infra.sh
export SHORTHAND_ROOT="${ROOT_DIR}"
export SHORTHAND_SRC="${SRC_DIR}"
export LLVM_CONFIG="$(command -v llvm-config)"
export PATH="${BUILD_DIR}:\$PATH"
ENV
if [[ -n "${ONNXRUNTIME_ROOT:-}" ]]; then
  printf 'export ONNXRUNTIME_ROOT="%s"\n' "${ONNXRUNTIME_ROOT}" >> "${ROOT_DIR}/shorthand_env.sh"
  case "${UNAME_S}" in
    Darwin)
      # shellcheck disable=SC2016
      printf 'export DYLD_LIBRARY_PATH="%s/lib${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"\n' "${ONNXRUNTIME_ROOT}" >> "${ROOT_DIR}/shorthand_env.sh"
      ;;
    MINGW*|MSYS*)
      # shellcheck disable=SC2016
      printf 'export PATH="%s/lib:$PATH"\n' "${ONNXRUNTIME_ROOT}" >> "${ROOT_DIR}/shorthand_env.sh"
      ;;
    *)
      # shellcheck disable=SC2016
      printf 'export LD_LIBRARY_PATH="%s/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"\n' "${ONNXRUNTIME_ROOT}" >> "${ROOT_DIR}/shorthand_env.sh"
      ;;
  esac
fi

# Remove stale binaries so toggling ONNX Runtime vs --no-onnx always rebuilds cleanly.
rm -f "${BUILD_DIR}/short_hand" "${BUILD_DIR}/short_ai_app"

if [[ "${RUN_CI_GATES}" -eq 1 ]]; then
  echo "[setup 1/4] Building mandatory targets"
else
  echo "[setup 1/2] Building mandatory targets"
fi
make -C "${SRC_DIR}" compiler green_ai_tool

if [[ -n "${ONNXRUNTIME_ROOT:-}" ]]; then
  echo "ONNX Runtime enabled from ${ONNXRUNTIME_ROOT}; building ai_app for live SDK execution."
  make -C "${SRC_DIR}" ai_app
else
  echo "Optional ai_app build skipped: ONNXRUNTIME_ROOT is not set."
fi

if [[ -n "${LIBTORCH_ROOT:-}" ]]; then
  echo "LibTorch enabled from ${LIBTORCH_ROOT}; building optional ai_train."
  make -C "${SRC_DIR}" ai_train
else
  echo "Optional ai_train build skipped: LIBTORCH_ROOT is not set."
fi

if [[ "${RUN_CI_GATES}" -eq 1 ]]; then
  echo "[setup 2/4] Running production-readiness gate"
  bash "${ROOT_DIR}/scripts/production_readiness_gate.sh"

  echo "[setup 3/4] Running strict validation"
  bash "${ROOT_DIR}/scripts/validate_language.sh" --strict

  echo "[setup 4/4] Running smoke tests"
  bash "${ROOT_DIR}/scripts/smoke_test.sh"
else
  echo "[setup 2/2] Running smoke tests"
  bash "${ROOT_DIR}/scripts/smoke_test.sh"
fi

# smoke_test.sh runs `make clean all green_ai_tool`; ensure optional apps remain ready.
if [[ -n "${ONNXRUNTIME_ROOT:-}" && ! -x "${BUILD_DIR}/short_ai_app" ]]; then
  make -C "${SRC_DIR}" ai_app
fi
if [[ -n "${LIBTORCH_ROOT:-}" && ! -x "${BUILD_DIR}/short_ai_train" ]]; then
  make -C "${SRC_DIR}" ai_train
fi

echo "Setup completed. Run: source ./shorthand_env.sh"
