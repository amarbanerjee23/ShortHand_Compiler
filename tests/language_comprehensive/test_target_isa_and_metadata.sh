#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SHORT="${SHORTHAND_BIN:-${ROOT_DIR}/build/short_hand}"
RUNTIME_LIB="${SHORTHAND_RUNTIME_LIB:-${ROOT_DIR}/build/libshorthand_runtime.a}"

[[ -x "${SHORT}" ]] || { echo "error: short_hand binary not found at ${SHORT}" >&2; exit 1; }
command -v llvm-dis >/dev/null 2>&1 || { echo "error: missing required tool llvm-dis" >&2; exit 1; }
OBJDUMP_BIN=""
if command -v objdump >/dev/null 2>&1; then
  OBJDUMP_BIN="objdump"
elif command -v llvm-objdump >/dev/null 2>&1; then
  OBJDUMP_BIN="llvm-objdump"
else
  echo "error: missing required tool objdump or llvm-objdump" >&2
  exit 1
fi

HOST_ARCH="$(uname -m)"
HAS_X86_AVX2_FMA=0
if [[ "${HOST_ARCH}" == "x86_64" || "${HOST_ARCH}" == "amd64" ]] && \
   [[ -r /proc/cpuinfo ]] && grep -q 'avx2' /proc/cpuinfo && grep -q 'fma' /proc/cpuinfo; then
  HAS_X86_AVX2_FMA=1
fi

exe_path() {
  local base="$1"
  if [[ -x "${base}.exe" ]]; then
    echo "${base}.exe"
  else
    echo "${base}"
  fi
}

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

# 1. Invalid flag rejection tests (must fail cleanly before invoking llc)
SAMPLE_SRC="${ROOT_DIR}/tests/language_comprehensive/positive/29_constant_transpose_packing_and_mlp.short"

expect_fail() {
  local label="$1"
  shift
  if (cd "${WORK}" && "$@" >"${WORK}/err.out" 2>"${WORK}/err.err"); then
    echo "FAIL ${label}: unexpectedly succeeded" >&2
    exit 1
  fi
  if ! grep -qiE "error:|invalid" "${WORK}/err.err"; then
    echo "FAIL ${label}: missing diagnostic message: $(cat "${WORK}/err.err")" >&2
    exit 1
  fi
  echo "PASS ${label}"
}

expect_fail "invalid -mcpu" "${SHORT}" "${SAMPLE_SRC}" compile-native -mcpu=definitely-not-a-valid-cpu-xyz
expect_fail "invalid -mattr unknown feature" "${SHORT}" "${SAMPLE_SRC}" compile-native -mattr=+definitely_not_a_feature_xyz
expect_fail "invalid -mattr missing sign" "${SHORT}" "${SAMPLE_SRC}" compile-native -mattr=avx2
expect_fail "invalid -ffp-contract" "${SHORT}" "${SAMPLE_SRC}" compile-native -ffp-contract=invalid_mode
expect_fail "invalid -O4" "${SHORT}" "${SAMPLE_SRC}" compile-native -O4

# 2. Metadata & pure helper hoisting test program
META_SRC="${WORK}/meta_and_pure.short"
cat > "${META_SRC}" <<'EOF'
double arr[16], out[16];
int g_counter;
int i, n;
double total;

def double pure_scale(double x;) {
    double y;
    y = x * 2.0 + 1.0;
    return y;
};

def int greet_len(string msg;) {
    return 42;
};

def double impure_bump(double x;) {
    g_counter = g_counter + 1;
    return x + 1.0;
};

read n;
g_counter = 0;
loop i = 0, 1, n {
    arr[i] = 0.5;
}

// Loop calling pure math helper: must retain static_int_intervals and trigger versioned affine bounds hoisting.
loop i = 0, 1, n {
    out[i] = pure_scale(arr[i]);
}

// Loop calling impure helper: must execute safely without corrupting g_counter.
loop i = 0, 1, 4 {
    arr[i] = impure_bump(arr[i]);
}

total = 0.0;
loop i = 0, 1, n {
    total = total + out[i];
}
print total, g_counter, greet_len("hello");
EOF
printf '16\n' > "${WORK}/meta.stdin"

# Inspect unoptimized compile IR for noalias, readonly, !tbaa, llvm.loop.vectorize.enable, and for_v_fast_body
(cd "${WORK}" && "${SHORT}" "${META_SRC}" compile >compile.out 2>compile.err)
grep -q 'noalias' "${WORK}/meta_and_pure.ir" || { echo "FAIL: missing noalias in IR" >&2; exit 1; }
grep -q 'readonly' "${WORK}/meta_and_pure.ir" || { echo "FAIL: missing readonly in IR" >&2; exit 1; }
grep -q '!tbaa' "${WORK}/meta_and_pure.ir" || { echo "FAIL: missing !tbaa in IR" >&2; exit 1; }
grep -q 'llvm.loop.vectorize.enable' "${WORK}/meta_and_pure.ir" || { echo "FAIL: missing llvm.loop.vectorize.enable in IR" >&2; exit 1; }
# There should be at least 3 versioned affine loops (init, pure_scale, sum) — specifically pure_scale must be hoisted
FAST_COUNT=$(grep -Ec '^for_v_fast_body[0-9]*:' "${WORK}/meta_and_pure.ir" || true)
if [[ "${FAST_COUNT}" -lt 3 ]]; then
  echo "FAIL: expected >=3 versioned affine loops including pure helper loop, got ${FAST_COUNT}" >&2
  exit 1
fi
echo "PASS emitted IR contains noalias, readonly, !tbaa, llvm.loop.vectorize.enable, and pure-helper affine bounds hoisting (${FAST_COUNT} versioned loops)"

# 3. Verify compile-bc -O3 -mcpu=native runs optimizeModuleForNative and attaches triple/datalayout/target attrs
mkdir -p "${WORK}/bc_o3"
(cd "${WORK}/bc_o3" && "${SHORT}" "${META_SRC}" compile-bc -O3 -mcpu=native >out 2>err)
llvm-dis "${WORK}/bc_o3/meta_and_pure.bc" -o "${WORK}/bc_o3/meta_and_pure.ll"
grep -q '^target triple = ' "${WORK}/bc_o3/meta_and_pure.ll" || { echo "FAIL: missing target triple in optimized bc" >&2; exit 1; }
grep -q '^target datalayout = ' "${WORK}/bc_o3/meta_and_pure.ll" || { echo "FAIL: missing target datalayout in optimized bc" >&2; exit 1; }
grep -q '"target-cpu"=' "${WORK}/bc_o3/meta_and_pure.ll" || { echo "FAIL: missing target-cpu attr in optimized bc" >&2; exit 1; }
grep -q '!tbaa' "${WORK}/bc_o3/meta_and_pure.ll" || { echo "FAIL: missing !tbaa in optimized bc" >&2; exit 1; }
echo "PASS compile-bc -O3 -mcpu=native emits optimized bitcode with triple, datalayout, target-cpu, and TBAA"

# 4. Verify execution parity across -O0, -O1, -O2, -O3, -mcpu, -mattr, -ffp-contract, and SHORTHAND_OPT_LEVEL
"${SHORT}" "${META_SRC}" run < "${WORK}/meta.stdin" > "${WORK}/interp_meta.out"
PARITY_FLAGS=(
  "-O0"
  "-O1"
  "-O2"
  "-O3"
  "-O3 -mcpu=native"
  "-O3 -mcpu=generic -ffp-contract=off"
  "-O3 -mcpu=generic -ffp-contract=fast"
  "-O3 -mcpu=native -ffp-contract=off"
  "-O3 -mcpu=native -ffp-contract=fast"
)
if [[ "${HAS_X86_AVX2_FMA}" -eq 1 ]]; then
  PARITY_FLAGS+=(
    "-O3 -mcpu=x86-64-v3 -ffp-contract=off"
    "-O3 -mcpu=x86-64-v3 -ffp-contract=fast"
    "-O3 -mattr=+avx2,+fma"
  )
elif [[ "${HOST_ARCH}" == "aarch64" || "${HOST_ARCH}" == "arm64" ]]; then
  PARITY_FLAGS+=(
    "-O3 -mattr=+neon"
  )
fi
for flags in "${PARITY_FLAGS[@]}"; do
  run_dir="${WORK}/run_$(echo "${flags}" | tr ' =+,' '____')"
  mkdir -p "${run_dir}"
  # shellcheck disable=SC2086
  (cd "${run_dir}" && SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" "${SHORT}" "${META_SRC}" compile-native ${flags} >c.out 2>c.err && "$(exe_path "${run_dir}/meta_and_pure")" < "${WORK}/meta.stdin" >out)
  tr -d '\r' < "${WORK}/interp_meta.out" > "${WORK}/interp_meta.lf"
  tr -d '\r' < "${run_dir}/out" > "${run_dir}/out.lf"
  diff -u "${WORK}/interp_meta.lf" "${run_dir}/out.lf"
done

# Verify SHORTHAND_OPT_LEVEL compatibility when no CLI -O* is passed
mkdir -p "${WORK}/env_opt"
(cd "${WORK}/env_opt" && SHORTHAND_OPT_LEVEL=2 SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" "${SHORT}" "${META_SRC}" compile-native >c.out 2>c.err && "$(exe_path "${WORK}/env_opt/meta_and_pure")" < "${WORK}/meta.stdin" >out)
tr -d '\r' < "${WORK}/interp_meta.out" > "${WORK}/interp_meta.lf"
tr -d '\r' < "${WORK}/env_opt/out" > "${WORK}/env_opt/out.lf"
diff -u "${WORK}/interp_meta.lf" "${WORK}/env_opt/out.lf"
echo "PASS execution parity across -O0/-O1/-O2/-O3, -mcpu, -mattr, -ffp-contract, and SHORTHAND_OPT_LEVEL (${HOST_ARCH})"

# 5. Disassembly check on AVX2+FMA kernel (both unroll-and-jam MLP and step4 tiled SIMD)
if [[ "${HAS_X86_AVX2_FMA}" -eq 1 ]]; then
  mkdir -p "${WORK}/avx2_mlp"
  (cd "${WORK}/avx2_mlp" && SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" "${SHORT}" "${SAMPLE_SRC}" compile-native >c.out 2>c.err)
  "${OBJDUMP_BIN}" -d "$(exe_path "${WORK}/avx2_mlp/29_constant_transpose_packing_and_mlp")" > "${WORK}/avx2_mlp/disasm.txt"
  grep -Eq '(vmov[au]pd|vbroadcastsd).*%?[yz]mm' "${WORK}/avx2_mlp/disasm.txt" || { echo "FAIL: expected 256/512-bit AVX2/AVX-512 vector load/broadcast on ymm/zmm in default compile-native MLP disassembly" >&2; exit 1; }
  grep -Eq 'v(mul|add)pd.*%?[yz]mm' "${WORK}/avx2_mlp/disasm.txt" || { echo "FAIL: expected 256/512-bit AVX2/AVX-512 packed FP64 arithmetic on ymm/zmm in default compile-native MLP disassembly" >&2; exit 1; }
  if grep -Eq 'vfn?m(add|sub)' "${WORK}/avx2_mlp/disasm.txt"; then
    echo "FAIL: unexpected FMA instruction in default strict IEEE-754 compile-native mode" >&2
    exit 1
  fi
  echo "PASS default compile-native emits 256/512-bit AVX vector ops on ymm/zmm with strict unfused IEEE-754 FP64"

  mkdir -p "${WORK}/x86_64_v3_mlp"
  (cd "${WORK}/x86_64_v3_mlp" && SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" "${SHORT}" "${SAMPLE_SRC}" compile-native -O3 -mcpu=x86-64-v3 -ffp-contract=on >c.out 2>c.err)
  "${OBJDUMP_BIN}" -d "$(exe_path "${WORK}/x86_64_v3_mlp/29_constant_transpose_packing_and_mlp")" > "${WORK}/x86_64_v3_mlp/disasm.txt"
  grep -Eq 'vfmadd.*%?ymm' "${WORK}/x86_64_v3_mlp/disasm.txt" || { echo "FAIL: expected 256-bit vfmadd on ymm for -mcpu=x86-64-v3 -ffp-contract=on" >&2; exit 1; }
  echo "PASS -O3 -mcpu=x86-64-v3 -ffp-contract=on emits 256-bit AVX2 FMA instructions"

  mkdir -p "${WORK}/fast_fma_mlp"
  (cd "${WORK}/fast_fma_mlp" && SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" "${SHORT}" "${SAMPLE_SRC}" compile-native -O3 -mcpu=native -ffp-contract=fast >c.out 2>c.err)
  "${OBJDUMP_BIN}" -d "$(exe_path "${WORK}/fast_fma_mlp/29_constant_transpose_packing_and_mlp")" > "${WORK}/fast_fma_mlp/disasm.txt"
  grep -Eq 'vfmadd.*%?[yz]mm' "${WORK}/fast_fma_mlp/disasm.txt" || { echo "FAIL: expected 256/512-bit vfmadd on ymm/zmm for -mcpu=native -ffp-contract=fast" >&2; exit 1; }
  echo "PASS -O3 -mcpu=native -ffp-contract=fast emits 256/512-bit AVX FMA instructions"

  mkdir -p "${WORK}/nofma_mlp"
  (cd "${WORK}/nofma_mlp" && SHORTHAND_RUNTIME_LIB="${RUNTIME_LIB}" "${SHORT}" "${SAMPLE_SRC}" compile-native -O3 -mcpu=x86-64-v3 -ffp-contract=off >c.out 2>c.err)
  "${OBJDUMP_BIN}" -d "$(exe_path "${WORK}/nofma_mlp/29_constant_transpose_packing_and_mlp")" > "${WORK}/nofma_mlp/disasm.txt"
  if grep -Eq 'vfn?m(add|sub)' "${WORK}/nofma_mlp/disasm.txt"; then
    echo "FAIL: unexpected FMA instruction under -ffp-contract=off" >&2
    exit 1
  fi
  echo "PASS -ffp-contract=off suppresses FMA instructions"
fi

echo "ALL TARGET ISA AND METADATA TESTS PASSED"
