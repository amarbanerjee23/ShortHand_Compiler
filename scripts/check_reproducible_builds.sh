#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK_ROOT="${SHORTHAND_REPRO_WORK_ROOT:-${TMPDIR:-/tmp}/shorthand-reproducibility}"
ARTIFACT="${SHORTHAND_REPRO_ARTIFACT:-/tmp/shorthand_reproducibility.json}"
SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1704067200}"
BUILD_MLIR="${SHORTHAND_REPRO_BUILD_MLIR:-OFF}"
ENABLE_ONNXRUNTIME="${SHORTHAND_REPRO_ENABLE_ONNXRUNTIME:-OFF}"
CXX_BIN="${CXX:-c++}"
export SOURCE_DATE_EPOCH LC_ALL=C TZ=UTC

UNAME_S="$(uname -s)"
EXE_SUFFIX=""
LOGICAL_PREFIX="/opt/shorthand"
case "${UNAME_S}" in
  MINGW*|MSYS*|CYGWIN*)
    EXE_SUFFIX=".exe"
    LOGICAL_PREFIX="C:/shorthand-repro"
    ;;
esac

for tool in cmake ninja find sort cmp awk "${CXX_BIN}"; do
  command -v "${tool}" >/dev/null 2>&1 || { echo "error: reproducibility gate requires ${tool}" >&2; exit 1; }
done

LLVM_CONFIG="${LLVM_CONFIG:-$(command -v llvm-config-18 || command -v llvm-config-22 || command -v llvm-config || true)}"
[[ -n "${LLVM_CONFIG}" && -x "${LLVM_CONFIG}" ]] || { echo "error: reproducibility gate requires llvm-config" >&2; exit 1; }

LLVM_CMAKE_DIR="$("${LLVM_CONFIG}" --cmakedir | tr -d '\r')"
EXTRA_CMAKE_ARGS=(-DLLVM_CONFIG="${LLVM_CONFIG}")
if [[ "${BUILD_MLIR}" == "ON" ]]; then
  MLIR_CONFIG_DIR="${MLIR_DIR:-${LLVM_CMAKE_DIR%/llvm}/mlir}"
  [[ -s "${MLIR_CONFIG_DIR}/MLIRConfig.cmake" ]] || { echo "error: reproducibility gate with MLIR requires MLIRConfig.cmake at ${MLIR_CONFIG_DIR}" >&2; exit 1; }
  EXTRA_CMAKE_ARGS+=(
    -DSHORTHAND_BUILD_MLIR=ON
    -DMLIR_DIR="${MLIR_CONFIG_DIR}"
    -DSHORTHAND_MLIR_TESTING=OFF
  )
fi
if [[ "${ENABLE_ONNXRUNTIME}" == "ON" ]]; then
  [[ -n "${ONNXRUNTIME_ROOT:-}" && -s "${ONNXRUNTIME_ROOT}/include/onnxruntime_cxx_api.h" ]] || {
    echo "error: reproducibility gate with ONNX Runtime requires ONNXRUNTIME_ROOT" >&2
    exit 1
  }
  EXTRA_CMAKE_ARGS+=(
    -DSHORTHAND_ENABLE_ONNXRUNTIME=ON
    -DSHORTHAND_STRICT_OPTIONAL_BACKENDS=ON
    -DONNXRUNTIME_ROOT="${ONNXRUNTIME_ROOT}"
  )
fi

hash_file() {
  cmake -E sha256sum "$1" | awk '{print $1}'
}

rm -rf "${WORK_ROOT}"
mkdir -p "${WORK_ROOT}"

build_once() {
  local label="$1"
  local build_dir="${WORK_ROOT}/${label}/build"
  local stage_dir="${WORK_ROOT}/${label}/stage"
  mkdir -p "${build_dir}" "${stage_dir}"

  local prefix_flags
  prefix_flags="-ffile-prefix-map=${ROOT_DIR}=/usr/src/shorthand -fdebug-prefix-map=${ROOT_DIR}=/usr/src/shorthand -ffile-prefix-map=${build_dir}=/usr/src/shorthand/build -fdebug-prefix-map=${build_dir}=/usr/src/shorthand/build"

  local -a extra_link_flags=()
  if [[ "${UNAME_S}" == "Darwin" ]]; then
    extra_link_flags=(-DCMAKE_EXE_LINKER_FLAGS="-Wl,-oso_prefix,${build_dir}/" -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-oso_prefix,${build_dir}/")
  fi

  cmake -S "${ROOT_DIR}" -B "${build_dir}" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="${LOGICAL_PREFIX}" \
    -DCMAKE_C_FLAGS="${prefix_flags}" \
    -DCMAKE_CXX_FLAGS="${prefix_flags}" \
    "${extra_link_flags[@]}" \
    -DSHORTHAND_BUILD_TESTING=OFF \
    "${EXTRA_CMAKE_ARGS[@]}" \
    >"${WORK_ROOT}/${label}/configure.log" 2>&1
  cmake --build "${build_dir}" --parallel 2 \
    >"${WORK_ROOT}/${label}/build.log" 2>&1
  cmake --install "${build_dir}" --prefix "${stage_dir}" \
    >"${WORK_ROOT}/${label}/install.log" 2>&1

  local compiler_bin="${build_dir}/short_hand${EXE_SUFFIX}"
  local green_bin="${build_dir}/green_ai_tool${EXE_SUFFIX}"
  [[ -x "${compiler_bin}" ]] || { echo "error: ${label} compiler artifact missing: ${compiler_bin}" >&2; exit 1; }
  [[ -x "${green_bin}" ]] || { echo "error: ${label} Green AI tool artifact missing: ${green_bin}" >&2; exit 1; }

  (
    cd "${stage_dir}"
    while IFS= read -r rel; do
      [[ -n "${rel}" ]] || continue
      printf '%s  %s\n' "$(hash_file "${rel}")" "${rel}"
    done < <(find . -type f | LC_ALL=C sort)
  ) >"${WORK_ROOT}/${label}/install.sha256"

  printf '%s  build/short_hand%s\n' "$(hash_file "${compiler_bin}")" "${EXE_SUFFIX}" \
    >"${WORK_ROOT}/${label}/build.sha256"
  printf '%s  build/green_ai_tool%s\n' "$(hash_file "${green_bin}")" "${EXE_SUFFIX}" \
    >>"${WORK_ROOT}/${label}/build.sha256"
  if [[ "${BUILD_MLIR}" == "ON" ]]; then
    local opt_bin="${build_dir}/mlir/shorthand-opt${EXE_SUFFIX}"
    [[ -x "${opt_bin}" ]] || { echo "error: ${label} MLIR opt artifact missing: ${opt_bin}" >&2; exit 1; }
    printf '%s  build/mlir/shorthand-opt%s\n' "$(hash_file "${opt_bin}")" "${EXE_SUFFIX}" \
      >>"${WORK_ROOT}/${label}/build.sha256"
  fi
}

build_once a
build_once b

if ! cmp -s "${WORK_ROOT}/a/install.sha256" "${WORK_ROOT}/b/install.sha256"; then
  echo "error: independently installed artifacts are not byte-for-byte reproducible" >&2
  diff -u "${WORK_ROOT}/a/install.sha256" "${WORK_ROOT}/b/install.sha256" >&2 || true
  exit 1
fi
if ! cmp -s "${WORK_ROOT}/a/build.sha256" "${WORK_ROOT}/b/build.sha256"; then
  echo "error: compiler/tool build artifacts are not byte-for-byte reproducible" >&2
  diff -u "${WORK_ROOT}/a/build.sha256" "${WORK_ROOT}/b/build.sha256" >&2 || true
  exit 1
fi

# Negative self-test: the detector must reject an intentionally modified manifest.
cp "${WORK_ROOT}/a/install.sha256" "${WORK_ROOT}/tampered.sha256"
printf '# tamper sentinel\n' >> "${WORK_ROOT}/tampered.sha256"
if cmp -s "${WORK_ROOT}/a/install.sha256" "${WORK_ROOT}/tampered.sha256"; then
  echo "error: reproducibility tamper self-test did not detect a modified manifest" >&2
  exit 1
fi

manifest_hash="$(hash_file "${WORK_ROOT}/a/install.sha256")"
compiler_hash="$(awk -v target="build/short_hand${EXE_SUFFIX}" '$2 == target {print $1}' "${WORK_ROOT}/a/build.sha256")"
green_hash="$(awk -v target="build/green_ai_tool${EXE_SUFFIX}" '$2 == target {print $1}' "${WORK_ROOT}/a/build.sha256")"
llvm_version="$("${LLVM_CONFIG}" --version | tr -d '\r' | head -n1)"
cxx_version="$("${CXX_BIN}" --version | tr -d '\r' | head -n1 | sed 's/"/\\"/g')"
architecture="$(uname -m)"

mkdir -p "$(dirname "${ARTIFACT}")"
cat >"${ARTIFACT}" <<JSON
{"schema":"shorthand.reproducible.build.v1","status":"pass","source_date_epoch":"${SOURCE_DATE_EPOCH}","os":"${UNAME_S}","architecture":"${architecture}","mlir_enabled":"${BUILD_MLIR}","onnxruntime_enabled":"${ENABLE_ONNXRUNTIME}","llvm":"${llvm_version}","cxx":"${cxx_version}","install_manifest_sha256":"${manifest_hash}","short_hand_sha256":"${compiler_hash}","green_ai_tool_sha256":"${green_hash}"}
JSON

echo "PASS clean reproducible build gate manifest=${manifest_hash} compiler=${compiler_hash}"
