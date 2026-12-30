#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SHORT="${SHORTHAND_BIN:-${ROOT_DIR}/build/short_hand}"
LLVM_BIN="${LLVM_BIN:-/usr/lib/llvm-18/bin}"
if [[ -d "${LLVM_BIN}" ]]; then
  export PATH="${LLVM_BIN}:${PATH}"
fi

MLIR_TRANSLATE="$(command -v mlir-translate-18 || command -v mlir-translate || true)"
CLANG="$(command -v clang-18 || command -v clang || true)"
LLC="$(command -v llc-18 || command -v llc || true)"

[[ -x "${SHORT}" ]] || { echo "error: short_hand binary not found: ${SHORT}" >&2; exit 1; }
[[ -n "${CLANG}" ]] || { echo "error: clang is required" >&2; exit 1; }
[[ -n "${LLC}" ]] || { echo "error: llc is required" >&2; exit 1; }

WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

compile_and_run_mlir() {
  local src="$1"
  local out_bin="$2"
  local out_txt="$3"
  local mlir_file="${out_bin}.mlir"
  local ll_file="${out_bin}.ll"
  "${SHORT}" "${src}" emit-mlir --output "${mlir_file}"
  "${SHORT}" "${src}" compile-mlir --output "${ll_file}"
  "${CLANG}" -O1 "${ll_file}" -lm -o "${out_bin}"
  "${out_bin}" >"${out_txt}"
}

compile_and_run_native() {
  local src="$1"
  local work="$2"
  local stem="$3"
  local out_txt="$4"
  (
    cd "${work}"
    "${SHORT}" "${src}" compile-native >/dev/null 2>&1
    "./${stem}" >"${out_txt}"
  )
}

echo "=== Test 1: Unified core composites + control flow + functions (3-way parity) ==="
cat >"${WORK_DIR}/composites.short" <<'EOF'
record Sample {
    int32 id;
    float64 score;
    bool valid;
    string label;
};
enum Status {
    Ok;
    Warn;
    Fail;
};
option MaybeInt<int32>;
result Outcome<int32, string>;
slice IntView<int32>;

int32 nums[5];
Sample s;
Status st;
Status st_fail;
MaybeInt m0;
MaybeInt m1;
Outcome o_ok;
Outcome o_err;
IntView v1;
IntView v2;
int32 i;
int32 sum;

def Sample bump(Sample cur; int32 delta;) {
    Sample out;
    out = cur;
    out.id = out.id + delta;
    out.score = out.score + 1.5;
    return out;
};

def Outcome eval_status(Status cur_st; MaybeInt opt;) {
    if cur_st.tag == 0 && opt.tag == 1 {
        return Outcome.ok(opt.value + 10);
    }
    return Outcome.error("not_ready");
};

nums[0] = 10;
nums[1] = 20;
nums[2] = 30;
nums[3] = 40;
nums[4] = 50;

s = Sample(7, 2.5, true, "alpha");
s = bump(s, 5);
st = Status.Ok;
st_fail = Status.Fail;
m0 = MaybeInt.none;
m1 = MaybeInt.some(32);
o_ok = eval_status(st, m1);
o_err = eval_status(Status.Warn, m0);

v1 = IntView(nums, 1, 3);
v2 = IntView.view(nums, 2, 2);
sum = 0;
loop i = 0, v1.length {
    sum = sum + v1[i];
}

print "sample", s.id, s.score, s.valid, s.label;
print "status", st.tag, st_fail.tag;
print "option", m0.tag, m1.tag, m1.value;
print "result", o_ok.tag, o_ok.ok, o_err.tag, o_err.error;
print "slice", v1.length, sum, v2.length, v2[0], v2[1];
EOF

"${SHORT}" "${WORK_DIR}/composites.short" run >"${WORK_DIR}/comp_interp.out"
compile_and_run_native "${WORK_DIR}/composites.short" "${WORK_DIR}" "composites" "${WORK_DIR}/comp_native.out"
diff -u "${WORK_DIR}/comp_interp.out" "${WORK_DIR}/comp_native.out"

compile_and_run_mlir "${WORK_DIR}/composites.short" "${WORK_DIR}/composites_mlir" "${WORK_DIR}/comp_mlir.out"
diff -u "${WORK_DIR}/comp_interp.out" "${WORK_DIR}/comp_mlir.out"

grep -Fq 'sample 12 4 1 alpha' "${WORK_DIR}/comp_interp.out" || { cat "${WORK_DIR}/comp_interp.out" >&2; exit 1; }
grep -Fq 'status 0 2' "${WORK_DIR}/comp_interp.out"
grep -Fq 'option 0 1 32' "${WORK_DIR}/comp_interp.out"
grep -Fq 'result 0 42 1 not_ready' "${WORK_DIR}/comp_interp.out"
grep -Fq 'slice 3 90 2 30 40' "${WORK_DIR}/comp_interp.out"
echo "PASS unified core composites 3-way parity"

echo "=== Test 2: Alias-qualified multi-module package with colliding symbols (3-way parity) ==="
PKG_DIR="${WORK_DIR}/pkg_qualified"
mkdir -p "${PKG_DIR}/src"
cat >"${PKG_DIR}/shorthand.package" <<'EOF'
format shorthand.package.v1
package acme.unified
module acme.unified.app src/app.short
module acme.unified.mod_a src/mod_a.short
module acme.unified.mod_b src/mod_b.short
EOF

cat >"${PKG_DIR}/src/mod_a.short" <<'EOF'
package acme.unified;
module acme.unified.mod_a;

int32 bias;
int32 weights[3];

def int32 calc(int32 x;) {
    return x + bias + weights[1];
};

bias = 0;
EOF

cat >"${PKG_DIR}/src/mod_b.short" <<'EOF'
package acme.unified;
module acme.unified.mod_b;

int32 bias;
int32 weights[3];

def int32 calc(int32 x;) {
    return x * 2 + bias + weights[1];
};

bias = 0;
EOF

cat >"${PKG_DIR}/src/app.short" <<'EOF'
package acme.unified;
module acme.unified.app;
import acme.unified.mod_a as a;
import acme.unified.mod_b as b;

int32 ra;
int32 rb;

a.bias = 5;
b.bias = 100;
a.weights[1] = 3;
b.weights[1] = 7;

ra = a.calc(10);
rb = b.calc(10);
print "qualified", a.bias, b.bias, a.weights[1], b.weights[1], ra, rb;
EOF

"${SHORT}" "${PKG_DIR}/src/app.short" lock >/dev/null
"${SHORT}" "${PKG_DIR}/src/app.short" run >"${WORK_DIR}/mod_interp.out"
compile_and_run_native "${PKG_DIR}/src/app.short" "${PKG_DIR}" "app" "${WORK_DIR}/mod_native.out"
diff -u "${WORK_DIR}/mod_interp.out" "${WORK_DIR}/mod_native.out"

compile_and_run_mlir "${PKG_DIR}/src/app.short" "${WORK_DIR}/app_mlir" "${WORK_DIR}/mod_mlir.out"
diff -u "${WORK_DIR}/mod_interp.out" "${WORK_DIR}/mod_mlir.out"

grep -Fq 'qualified 5 100 3 7 18 127' "${WORK_DIR}/mod_interp.out"
echo "PASS alias-qualified multi-module package 3-way parity"

echo "=== Test 3: Negative compile-time diagnostics ==="
expect_reject() {
  local name="$1"
  local file="$2"
  local expected_code="$3"
  local err_file="${WORK_DIR}/${name}.err"
  if "${SHORT}" "${file}" run >"${WORK_DIR}/${name}.out" 2>"${err_file}"; then
    echo "error: expected failure for ${name}" >&2
    exit 1
  fi
  if [[ -n "${expected_code}" ]] && ! grep -Fq "${expected_code}" "${err_file}"; then
    echo "error: expected ${expected_code} for ${name}, got:" >&2
    cat "${err_file}" >&2
    exit 1
  fi
}

cat >"${WORK_DIR}/neg_non_numeric_slice.short" <<'EOF'
slice BadSlice<string>;
int32 x;
x = 1;
EOF
expect_reject "neg_non_numeric_slice" "${WORK_DIR}/neg_non_numeric_slice.short" ""

cat >"${WORK_DIR}/neg_composite_array.short" <<'EOF'
record Pair { int32 a; int32 b; };
Pair items[2];
int32 x;
x = 1;
EOF
expect_reject "neg_composite_array" "${WORK_DIR}/neg_composite_array.short" ""

cat >"${WORK_DIR}/neg_slice_write.short" <<'EOF'
slice View<int32>;
int32 arr[3];
View v;
v = View(arr, 0, 2);
v[0] = 5;
EOF
expect_reject "neg_slice_write" "${WORK_DIR}/neg_slice_write.short" ""

cat >"${WORK_DIR}/neg_record_mismatch.short" <<'EOF'
record A { int32 x; };
record B { int32 x; };
A a;
B b;
a = A(1);
b = a;
EOF
expect_reject "neg_record_mismatch" "${WORK_DIR}/neg_record_mismatch.short" ""

# Duplicate alias collision
PKG_DUP="${WORK_DIR}/pkg_dup_alias"
mkdir -p "${PKG_DUP}/src"
cp "${PKG_DIR}/shorthand.package" "${PKG_DUP}/shorthand.package"
cp "${PKG_DIR}/src/mod_a.short" "${PKG_DUP}/src/mod_a.short"
cp "${PKG_DIR}/src/mod_b.short" "${PKG_DUP}/src/mod_b.short"
cat >"${PKG_DUP}/src/app.short" <<'EOF'
package acme.unified;
module acme.unified.app;
import acme.unified.mod_a as m;
import acme.unified.mod_b as m;
int32 x;
x = 1;
EOF
if "${SHORT}" "${PKG_DUP}/src/app.short" lock >"${WORK_DIR}/dup_alias.out" 2>"${WORK_DIR}/dup_alias.err"; then
  echo "error: expected duplicate alias rejection" >&2
  exit 1
fi
echo "PASS compile-time negative tests"

echo "=== Test 4: Runtime trap parity (SHD7031 tag error & SHD7002 slice bounds) ==="
expect_runtime_trap() {
  local name="$1"
  local file="$2"
  local interp_code="$3"
  if "${SHORT}" "${file}" run >"${WORK_DIR}/${name}_i.out" 2>"${WORK_DIR}/${name}_i.err"; then
    echo "error: interpreter expected runtime trap for ${name}" >&2
    exit 1
  fi
  grep -Fq "${interp_code}" "${WORK_DIR}/${name}_i.err" || {
    echo "error: interpreter missing ${interp_code} for ${name}" >&2
    cat "${WORK_DIR}/${name}_i.err" >&2
    exit 1
  }
  (
    cd "${WORK_DIR}"
    "${SHORT}" "${file}" compile-native >/dev/null 2>&1
    if "./${name}" >"${WORK_DIR}/${name}_n.out" 2>"${WORK_DIR}/${name}_n.err"; then
      echo "error: native LLVM IR expected runtime trap for ${name}" >&2
      exit 1
    fi
  )
  "${SHORT}" "${file}" compile-mlir --output "${WORK_DIR}/${name}.ll"
  "${CLANG}" -O1 "${WORK_DIR}/${name}.ll" -lm -o "${WORK_DIR}/${name}_mlir"
  if "${WORK_DIR}/${name}_mlir" >"${WORK_DIR}/${name}_m.out" 2>"${WORK_DIR}/${name}_m.err"; then
    echo "error: native MLIR expected runtime trap for ${name}" >&2
    exit 1
  fi
}

cat >"${WORK_DIR}/trap_option_none.short" <<'EOF'
option MaybeInt<int32>;
MaybeInt m;
int32 x;
m = MaybeInt.none;
x = m.value;
print x;
EOF
expect_runtime_trap "trap_option_none" "${WORK_DIR}/trap_option_none.short" "SHD7031"

cat >"${WORK_DIR}/trap_result_err.short" <<'EOF'
result Outcome<int32, string>;
Outcome r;
int32 x;
r = Outcome.error("boom");
x = r.ok;
print x;
EOF
expect_runtime_trap "trap_result_err" "${WORK_DIR}/trap_result_err.short" "SHD7031"

cat >"${WORK_DIR}/trap_slice_oob.short" <<'EOF'
slice View<int32>;
int32 arr[4];
View v;
int32 x;
v = View(arr, 1, 2);
x = v[2];
print x;
EOF
expect_runtime_trap "trap_slice_oob" "${WORK_DIR}/trap_slice_oob.short" "SHD7002"

echo "PASS runtime trap 3-way parity"

echo "=== Test 5: Legacy enterprise-check deprecation notice ==="
"${SHORT}" "${ROOT_DIR}/tests/enterprise/valid.enterprise.short" enterprise-check \
  >"${WORK_DIR}/legacy.json" 2>"${WORK_DIR}/legacy.err"
grep -Fq 'SHD9001' "${WORK_DIR}/legacy.err"
grep -Fq '"schema":"shorthand.enterprise_language.v1"' "${WORK_DIR}/legacy.json"
echo "PASS legacy enterprise-check deprecation notice"

echo "PASS unified core composites and qualified modules gate"
