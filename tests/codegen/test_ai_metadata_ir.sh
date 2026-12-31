#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BIN=${SHORTHAND_BIN:-"${ROOT_DIR}/Compiler_new_ws/Short_Hand/build/short_hand"}
EXAMPLE="${ROOT_DIR}/Compiler_new_ws/Short_Hand/examples/ai_onnx_fallback.short"
CORE_CONTROL="${ROOT_DIR}/tests/semantic/differential/core_control.short"
CORE_CONTROL_EXPECTED="${ROOT_DIR}/tests/semantic/differential/core_control.expected"
WORK_DIR=$(mktemp -d)
trap 'rm -rf "${WORK_DIR}"' EXIT

IS_WINDOWS=0
case "$(uname -s)" in
  Darwin*)
    EXPECTED_SECTION="__DATA,__sh_ai_meta"
    EXE_EXT=""
    SPECIAL_STEM='meta "q'\''uote" %PATH%'
    ;;
  MINGW*|MSYS*|CYGWIN*)
    IS_WINDOWS=1
    EXPECTED_SECTION=".sh_ai"
    EXE_EXT=".exe"
    SPECIAL_STEM="meta 'quote' %PATH%"
    ;;
  *)
    EXPECTED_SECTION="shorthand_ai_metadata"
    EXE_EXT=""
    SPECIAL_STEM='meta "q'\''uote" %PATH%'
    ;;
esac

RUNTIME_LIB="${SHORTHAND_RUNTIME_LIB:-}"
if [[ -z "${RUNTIME_LIB}" ]]; then
  for candidate in \
    "$(dirname "${BIN}")/libshorthand_runtime.a" \
    "${ROOT_DIR}/Compiler_new_ws/Short_Hand/build/libshorthand_runtime.a"; do
    if [[ -s "${candidate}" ]]; then
      RUNTIME_LIB="${candidate}"
      break
    fi
  done
fi

pushd "${WORK_DIR}" >/dev/null
"${BIN}" "${EXAMPLE}" compile >/tmp/shorthand_ai_metadata_compile.out 2>&1
IR_FILE="ai_onnx_fallback.ir"

if [[ ! -s "${IR_FILE}" ]]; then
  echo "expected ${IR_FILE} to be generated" >&2
  cat /tmp/shorthand_ai_metadata_compile.out >&2 || true
  exit 1
fi

for needle in \
  "section \"${EXPECTED_SECTION}\"" \
  "shorthand.model" \
  "shorthand.tensor" \
  "shorthand.greenai_contract" \
  "shorthand.greenai_measure" \
  "shorthand.infer" \
  "classifier" \
  "input_shape=1,3,224,224" \
  "compiled_runtime_hook=true" \
  "short_ai_register_model" \
  "short_ai_register_tensor" \
  "short_greenai_register_contract" \
  "short_greenai_record_measurement" \
  "short_ai_infer"; do
  if ! grep -Fq -- "${needle}" "${IR_FILE}"; then
    echo "expected LLVM IR metadata/runtime lowering to contain: ${needle}" >&2
    cat "${IR_FILE}" >&2
    exit 1
  fi
done

# Verify direct argv spawning with spaces, quotes, and % characters in paths.
SPECIAL_DIR="dir with spaces %PATH%"
mkdir -p "${SPECIAL_DIR}"
cp "${CORE_CONTROL}" "${SPECIAL_DIR}/${SPECIAL_STEM}.short"
if ! "${BIN}" "./${SPECIAL_DIR}/${SPECIAL_STEM}.short" compile-native >/tmp/shorthand_ai_metadata_native_core.out 2>&1; then
  echo "expected native compilation from special-character path to succeed" >&2
  cat /tmp/shorthand_ai_metadata_native_core.out >&2 || true
  exit 1
fi
test -x "./${SPECIAL_STEM}${EXE_EXT}"
"./${SPECIAL_STEM}${EXE_EXT}" >/tmp/shorthand_ai_metadata_native_core_run.out
diff -u "${CORE_CONTROL_EXPECTED}" /tmp/shorthand_ai_metadata_native_core_run.out

# When the runtime archive is available, verify native linking of AI metadata
# globals (including target-specific section emission) with special-character paths.
if [[ -n "${RUNTIME_LIB}" && -s "${RUNTIME_LIB}" ]]; then
  RT_DIR="runtime lib %PATH%"
  mkdir -p "${RT_DIR}"
  cp "${RUNTIME_LIB}" "${RT_DIR}/libshorthand_runtime.a"
  AI_SPECIAL_STEM="ai ${SPECIAL_STEM}"
  cp "${EXAMPLE}" "${SPECIAL_DIR}/${AI_SPECIAL_STEM}.short"

  NATIVE_LINKER_ENV="${SHORTHAND_NATIVE_LINKER:-}"
  if [[ "${IS_WINDOWS}" -eq 0 ]]; then
    SANITIZER_FLAGS=""
    if command -v nm >/dev/null 2>&1; then
      UNDEF_SYMS="$(nm -u "${RUNTIME_LIB}" 2>/dev/null || true)"
      SAN_LIST=()
      if printf '%s\n' "${UNDEF_SYMS}" | grep -Fq '__asan_'; then
        SAN_LIST+=("address")
      fi
      if printf '%s\n' "${UNDEF_SYMS}" | grep -Fq '__ubsan_'; then
        SAN_LIST+=("undefined")
      fi
      if [[ "${#SAN_LIST[@]}" -gt 0 ]]; then
        SANITIZER_FLAGS="-fsanitize=$(IFS=,; echo "${SAN_LIST[*]}")"
      fi
    fi

    LINKER_CMD=()
    if [[ -n "${NATIVE_LINKER_ENV}" ]]; then
      LINKER_CMD=("${NATIVE_LINKER_ENV}")
    elif [[ -n "${SANITIZER_FLAGS}" ]]; then
      if [[ -n "${CXX:-}" ]]; then
        if [[ -x "${CXX}" ]] || command -v "${CXX}" >/dev/null 2>&1; then
          LINKER_CMD=("${CXX}")
        else
          read -r -a LINKER_CMD <<< "${CXX}"
        fi
      fi
      if [[ "${#LINKER_CMD[@]}" -eq 0 ]]; then
        if command -v g++ >/dev/null 2>&1; then
          LINKER_CMD=("g++")
        else
          LINKER_CMD=("clang++")
        fi
      fi
    else
      LINKER_CMD=("clang++")
    fi

    LINKER_DIR="linker dir %PATH%"
    mkdir -p "${LINKER_DIR}"
    LINKER_EXEC="$(printf '%q ' "${LINKER_CMD[@]}")"
    if [[ -n "${SANITIZER_FLAGS}" ]]; then
      cat > "${LINKER_DIR}/wrap linker.sh" <<EOF
#!/usr/bin/env bash
exec ${LINKER_EXEC}"${SANITIZER_FLAGS}" "\$@"
EOF
    else
      cat > "${LINKER_DIR}/wrap linker.sh" <<EOF
#!/usr/bin/env bash
exec ${LINKER_EXEC}"\$@"
EOF
    fi
    chmod +x "${LINKER_DIR}/wrap linker.sh"
    NATIVE_LINKER_ENV="${WORK_DIR}/${LINKER_DIR}/wrap linker.sh"
  fi

  if [[ -n "${NATIVE_LINKER_ENV}" ]]; then
    if ! SHORTHAND_RUNTIME_LIB="./${RT_DIR}/libshorthand_runtime.a" \
         SHORTHAND_NATIVE_LINKER="${NATIVE_LINKER_ENV}" \
         "${BIN}" "./${SPECIAL_DIR}/${AI_SPECIAL_STEM}.short" compile-native >/tmp/shorthand_ai_metadata_native_ai.out 2>&1; then
      echo "expected native AI metadata compilation to succeed" >&2
      cat /tmp/shorthand_ai_metadata_native_ai.out >&2 || true
      exit 1
    fi
  else
    if ! SHORTHAND_RUNTIME_LIB="./${RT_DIR}/libshorthand_runtime.a" \
         "${BIN}" "./${SPECIAL_DIR}/${AI_SPECIAL_STEM}.short" compile-native >/tmp/shorthand_ai_metadata_native_ai.out 2>&1; then
      echo "expected native AI metadata compilation to succeed" >&2
      cat /tmp/shorthand_ai_metadata_native_ai.out >&2 || true
      exit 1
    fi
  fi
  test -x "./${AI_SPECIAL_STEM}${EXE_EXT}"
  "./${AI_SPECIAL_STEM}${EXE_EXT}" >/tmp/shorthand_ai_metadata_native_ai_run.out 2>&1
fi
popd >/dev/null
