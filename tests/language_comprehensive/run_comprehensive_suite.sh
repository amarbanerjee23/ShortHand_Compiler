#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SUITE_DIR="${ROOT_DIR}/tests/language_comprehensive"
SHORT="${SHORTHAND_BIN:-${ROOT_DIR}/build/short_hand}"
RUNTIME_LIB="${SHORTHAND_RUNTIME_LIB:-${ROOT_DIR}/build/libshorthand_runtime.a}"

[[ -x "${SHORT}" ]] || { echo "error: short_hand binary not found at ${SHORT}" >&2; exit 1; }
for tool in lli llc clang++; do
  command -v "${tool}" >/dev/null 2>&1 || { echo "error: missing required tool ${tool}" >&2; exit 1; }
done

EXE_SUFFIX=""
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) EXE_SUFFIX=".exe" ;;
esac

run_with_timeout() {
  local secs="$1"
  shift
  if command -v timeout >/dev/null 2>&1; then
    timeout "${secs}" "$@"
  elif command -v python3 >/dev/null 2>&1; then
    python3 -c '
import subprocess, sys
secs = int(sys.argv[1])
cmd = sys.argv[2:]
try:
    p = subprocess.run(cmd, timeout=secs)
    sys.exit(p.returncode)
except subprocess.TimeoutExpired:
    sys.exit(124)
' "${secs}" "$@"
  else
    "$@"
  fi
}

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

pass=0
fail=0

has_crash_or_sanitizer() {
  grep -Eq 'AddressSanitizer|LeakSanitizer|UndefinedBehaviorSanitizer|runtime error:|SUMMARY:.*Sanitizer|Segmentation fault|core dumped' "$1" 2>/dev/null
}

record_pass() {
  printf 'PASS %s\n' "$1"
  pass=$((pass + 1))
}

record_fail() {
  printf 'FAIL %s: %s\n' "$1" "$2" >&2
  fail=$((fail + 1))
}

# 1. Positive cross-mode parity tests (Interpreter == LLI == Native)
for src in "${SUITE_DIR}"/positive/*.short; do
  name="$(basename "${src}" .short)"
  stdin_file="${SUITE_DIR}/positive/${name}.stdin"
  [[ -f "${stdin_file}" ]] || stdin_file="/dev/null"
  case_dir="${WORK}/pos/${name}"
  mkdir -p "${case_dir}"

  if ! run_with_timeout 15 "${SHORT}" "${src}" run <"${stdin_file}" >"${case_dir}/interp.out" 2>"${case_dir}/interp.err"; then
    record_fail "${name}" "interpreter failed ($(cat "${case_dir}/interp.err"))"
    continue
  fi

  if ! (cd "${case_dir}" && run_with_timeout 20 "${SHORT}" "${src}" compile-bc >bc.out 2>bc.err && run_with_timeout 15 lli "${name}.bc" <"${stdin_file}" >lli.out 2>lli.err); then
    record_fail "${name}" "lli failed"
    continue
  fi

  if ! (cd "${case_dir}" && SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" run_with_timeout 30 "${SHORT}" "${src}" compile-native -ffp-contract=off >nat.out 2>nat.err && run_with_timeout 15 "./${name}${EXE_SUFFIX}" <"${stdin_file}" >native.out 2>native.err); then
    record_fail "${name}" "native failed"
    continue
  fi

  if ! diff -u "${case_dir}/interp.out" "${case_dir}/lli.out" >/dev/null; then
    record_fail "${name}" "interpreter vs lli output mismatch"
    diff -u "${case_dir}/interp.out" "${case_dir}/lli.out" >&2 || true
    continue
  fi
  if ! diff -u "${case_dir}/interp.out" "${case_dir}/native.out" >/dev/null; then
    record_fail "${name}" "interpreter vs native output mismatch"
    diff -u "${case_dir}/interp.out" "${case_dir}/native.out" >&2 || true
    continue
  fi

  # Also verify -O0 and -O3 native codegen parity on every positive test
  opt_ok=1
  for opt in 0 3; do
    if ! (cd "${case_dir}" && SHORTHAND_OPT_LEVEL="${opt}" SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" run_with_timeout 30 "${SHORT}" "${src}" compile-native -ffp-contract=off >"nat_o${opt}.out" 2>"nat_o${opt}.err" && run_with_timeout 15 "./${name}${EXE_SUFFIX}" <"${stdin_file}" >"native_o${opt}.out" 2>"native_o${opt}.err"); then
      record_fail "${name}" "native -O${opt} failed"
      opt_ok=0
      break
    fi
    if ! diff -u "${case_dir}/interp.out" "${case_dir}/native_o${opt}.out" >/dev/null; then
      record_fail "${name}" "interpreter vs native -O${opt} output mismatch"
      diff -u "${case_dir}/interp.out" "${case_dir}/native_o${opt}.out" >&2 || true
      opt_ok=0
      break
    fi
  done
  [[ "${opt_ok}" -eq 1 ]] || continue

  record_pass "positive/${name} (5-way parity: interp, lli, -O0, -O2, -O3)"
done

# 2. Runtime domain/bounds error tests (must fail cleanly in all 3 modes)
for src in "${SUITE_DIR}"/runtime_errors/*.short; do
  name="$(basename "${src}" .short)"
  stdin_file="${SUITE_DIR}/runtime_errors/${name}.stdin"
  [[ -f "${stdin_file}" ]] || stdin_file="/dev/null"
  case_dir="${WORK}/rt/${name}"
  mkdir -p "${case_dir}"
  ok_rt=1

  if run_with_timeout 15 "${SHORT}" "${src}" run <"${stdin_file}" >"${case_dir}/interp.out" 2>"${case_dir}/interp.err"; then
    record_fail "runtime/${name}" "interpreter unexpectedly succeeded"
    ok_rt=0
  elif has_crash_or_sanitizer "${case_dir}/interp.err"; then
    record_fail "runtime/${name}" "interpreter crashed/sanitizer"
    ok_rt=0
  fi

  if [[ "${ok_rt}" -eq 1 ]]; then
    if (cd "${case_dir}" && run_with_timeout 20 "${SHORT}" "${src}" compile-bc >bc.out 2>bc.err && run_with_timeout 15 lli "${name}.bc" <"${stdin_file}" >lli.out 2>lli.err); then
      record_fail "runtime/${name}" "lli unexpectedly succeeded"
      ok_rt=0
    elif has_crash_or_sanitizer "${case_dir}/lli.err"; then
      record_fail "runtime/${name}" "lli crashed/sanitizer"
      ok_rt=0
    fi
  fi

  if [[ "${ok_rt}" -eq 1 ]]; then
    if (cd "${case_dir}" && SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" run_with_timeout 30 "${SHORT}" "${src}" compile-native >nat.out 2>nat.err && run_with_timeout 15 "./${name}${EXE_SUFFIX}" <"${stdin_file}" >native.out 2>native.err); then
      record_fail "runtime/${name}" "native unexpectedly succeeded"
      ok_rt=0
    elif has_crash_or_sanitizer "${case_dir}/native.err"; then
      record_fail "runtime/${name}" "native crashed/sanitizer"
      ok_rt=0
    fi
  fi

  if [[ "${ok_rt}" -eq 1 ]]; then
    record_pass "runtime/${name} (3-way clean failure)"
  fi
done

# 3. Negative parser/semantic tests (must reject cleanly without crash/sanitizer)
for src in "${SUITE_DIR}"/negative/*.short; do
  name="$(basename "${src}" .short)"
  case_dir="${WORK}/neg/${name}"
  mkdir -p "${case_dir}"

  if run_with_timeout 15 "${SHORT}" "${src}" run >"${case_dir}/run.out" 2>"${case_dir}/run.err"; then
    record_fail "negative/${name}" "compiler unexpectedly accepted invalid program"
  elif has_crash_or_sanitizer "${case_dir}/run.err"; then
    record_fail "negative/${name}" "sanitizer or segfault on invalid input"
  else
    record_pass "negative/${name} (rejected cleanly)"
  fi
done

# 4. Multi-file module 3-way parity and CLI mode scenarios
mod_dir="${WORK}/modules"
mkdir -p "${mod_dir}"
cp -R "${ROOT_DIR}/tests/modules/resolver/valid_project" "${mod_dir}/valid_project"
for mname in native_app typed_app; do
  mod_entry="${mod_dir}/valid_project/src/${mname}.short"
  if [[ -f "${mod_entry}" ]]; then
    mdir="${mod_dir}/${mname}"
    mkdir -p "${mdir}"
    if ! run_with_timeout 15 "${SHORT}" "${mod_entry}" lock >"${mdir}/lock.out" 2>"${mdir}/lock.err"; then
      record_fail "module/${mname}" "lock failed"
      continue
    fi
    if ! run_with_timeout 15 "${SHORT}" "${mod_entry}" run >"${mdir}/interp.out" 2>"${mdir}/interp.err"; then
      record_fail "module/${mname}" "interpreter failed"
      continue
    fi
    if ! (cd "${mdir}" && run_with_timeout 20 "${SHORT}" "${mod_entry}" compile-bc >bc.out 2>bc.err && run_with_timeout 15 lli "${mname}.bc" >lli.out 2>lli.err); then
      record_fail "module/${mname}" "lli failed"
      continue
    fi
    if ! (cd "${mdir}" && SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" run_with_timeout 30 "${SHORT}" "${mod_entry}" compile-native >nat.out 2>nat.err && run_with_timeout 15 "./${mname}${EXE_SUFFIX}" >native.out 2>native.err); then
      record_fail "module/${mname}" "native failed"
      continue
    fi
    if ! diff -u "${mdir}/interp.out" "${mdir}/lli.out" >/dev/null || ! diff -u "${mdir}/interp.out" "${mdir}/native.out" >/dev/null; then
      record_fail "module/${mname}" "3-way output mismatch"
      continue
    fi
    if ! run_with_timeout 15 "${SHORT}" "${mod_entry}" module-info >"${mdir}/info.out" 2>"${mdir}/info.err" \
       || ! run_with_timeout 15 "${SHORT}" "${mod_entry}" module-graph >"${mdir}/graph.out" 2>"${mdir}/graph.err"; then
      record_fail "module/${mname}" "module-info/graph failed"
      continue
    fi
    record_pass "module/${mname} (3-way parity + lock + module-info/graph)"
  fi
done

cli_dir="${WORK}/cli"
mkdir -p "${cli_dir}"
cli_src="${SUITE_DIR}/positive/01_arithmetic_precedence.short"
if (cd "${cli_dir}" && run_with_timeout 15 "${SHORT}" "${cli_src}" parse >parse.out 2>parse.err \
    && run_with_timeout 15 "${SHORT}" "${cli_src}" print >print.out 2>print.err \
    && run_with_timeout 15 "${SHORT}" "${cli_src}" compile >compile.out 2>compile.err \
    && run_with_timeout 15 "${SHORT}" "${cli_src}" evidence >evidence.out 2>evidence.err); then
  record_pass "cli/modes (parse, print, compile, evidence)"
else
  record_fail "cli/modes" "one or more CLI modes failed"
fi

for opt_src in \
  "${SUITE_DIR}/positive/19_algorithms_sieve_and_sort.short" \
  "${SUITE_DIR}/positive/20_matrix_matmul_and_dot.short" \
  "${SUITE_DIR}/positive/28_simd_unroll_jam_widths_and_signs.short" \
  "${SUITE_DIR}/positive/29_constant_transpose_packing_and_mlp.short"; do
  oname="$(basename "${opt_src}" .short)"
  odir="${WORK}/opt1/${oname}"
  mkdir -p "${odir}"
  if (cd "${odir}" && run_with_timeout 15 "${SHORT}" "${opt_src}" run >interp.out 2>interp.err \
      && SHORTHAND_OPT_LEVEL=1 SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" run_with_timeout 30 "${SHORT}" "${opt_src}" compile-native >nat.out 2>nat.err \
      && run_with_timeout 15 "./${oname}${EXE_SUFFIX}" >native.out 2>native.err \
      && diff -u interp.out native.out >/dev/null); then
    record_pass "opt1/${oname} (-O1 native parity)"
  else
    record_fail "opt1/${oname}" "-O1 parity failed"
  fi
done

printf 'Comprehensive suite summary: pass=%d fail=%d\n' "${pass}" "${fail}"
[[ "${fail}" -eq 0 ]]
