#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SHORT_BIN="${SHORTHAND_BIN:-${ROOT_DIR}/build-mlir/short_hand}"
RUNTIME_V1="${SHORTHAND_RUNTIME_V1:-${ROOT_DIR}/build-mlir/libshorthand_runtime.a}"
RUNTIME_V2="${SHORTHAND_RUNTIME_V2:-${ROOT_DIR}/build-mlir/libshorthand_runtime_v2.a}"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

cat > "$TMP_DIR/phase1.short" <<'EOF'
int a, b, n;
float x, y;
bool p, q;
string s1, s2, s3;

a = 9;
x = float(a);
b = int(3.75);
n = int(-4.9);
p = !false;
q = !p;
print a, x, b, n, p, q;

y = std.math.sqrt(x);
print y, std.math.abs(-7), std.math.abs(-2.5), std.math.min(3, 8), std.math.max(3, 8);
print std.math.min(1.5, 4.5), std.math.max(1.5, 4.5);
print int(std.math.exp(0.0)), int(std.math.log(1.0)), int(std.math.sin(0.0)), int(std.math.cos(0.0));

s1 = std.str.from_utf8("hello");
s2 = std.str.create(" world");
s3 = std.str.concat(s1, s2);
print s3, std.str.length(s3), std.str.slice(s3, 6, 5), std.str.length(std.str.slice(s3, 0, 5));
EOF

# 1. Interpreter
"$SHORT_BIN" "$TMP_DIR/phase1.short" run > "$TMP_DIR/out_interp.txt"

# 2. LLVM bitcode via lli
(cd "$TMP_DIR" && "$SHORT_BIN" "$TMP_DIR/phase1.short" compile-bc > /dev/null)
if command -v lli-18 >/dev/null 2>&1; then
    lli-18 "$TMP_DIR/phase1.bc" > "$TMP_DIR/out_lli.txt"
    diff -u "$TMP_DIR/out_interp.txt" "$TMP_DIR/out_lli.txt"
elif command -v lli >/dev/null 2>&1; then
    lli "$TMP_DIR/phase1.bc" > "$TMP_DIR/out_lli.txt"
    diff -u "$TMP_DIR/out_interp.txt" "$TMP_DIR/out_lli.txt"
fi

# 3. Native binary
(cd "$TMP_DIR" && "$SHORT_BIN" "$TMP_DIR/phase1.short" compile-native >/dev/null 2>&1)
"$TMP_DIR/phase1" > "$TMP_DIR/out_native.txt"
diff -u "$TMP_DIR/out_interp.txt" "$TMP_DIR/out_native.txt"

# 4. MLIR compile-mlir + ASan/LSan/UBSan
"$SHORT_BIN" "$TMP_DIR/phase1.short" compile-mlir --output "$TMP_DIR/phase1.ll"
llc-18 -relocation-model=pic -filetype=obj "$TMP_DIR/phase1.ll" -o "$TMP_DIR/phase1.o"
gcc -fsanitize=address,undefined "$TMP_DIR/phase1.o" "$RUNTIME_V1" "$RUNTIME_V2" -lm -lstdc++ -o "$TMP_DIR/phase1_mlir"
"$TMP_DIR/phase1_mlir" > "$TMP_DIR/out_mlir.txt"
diff -u "$TMP_DIR/out_interp.txt" "$TMP_DIR/out_mlir.txt"

# 5. Deterministic SHD3012 domain checks (out-of-range, NaN, infinity)
for case_name in range_pos range_neg nan_val inf_val; do
    case "$case_name" in
        range_pos) expr='3000000000.0' ;;
        range_neg) expr='-3000000000.0' ;;
        nan_val)   expr='std.math.exp(800.0) - std.math.exp(800.0)' ;;
        inf_val)   expr='std.math.exp(800.0)' ;;
    esac
    cat > "$TMP_DIR/${case_name}.short" <<EOF
int x;
x = int(${expr});
print x;
EOF
    if "$SHORT_BIN" "$TMP_DIR/${case_name}.short" run >"$TMP_DIR/${case_name}.i.out" 2>"$TMP_DIR/${case_name}.i.err"; then
        echo "FAIL: interpreter should reject ${case_name} with SHD3012" >&2
        exit 1
    fi
    grep -q "SHD3012" "$TMP_DIR/${case_name}.i.err" || { echo "FAIL: missing SHD3012 in interpreter for ${case_name}"; cat "$TMP_DIR/${case_name}.i.err"; exit 1; }

    "$SHORT_BIN" "$TMP_DIR/${case_name}.short" compile-mlir --output "$TMP_DIR/${case_name}.ll"
    llc-18 -relocation-model=pic -filetype=obj "$TMP_DIR/${case_name}.ll" -o "$TMP_DIR/${case_name}.o"
    gcc -fsanitize=address,undefined "$TMP_DIR/${case_name}.o" "$RUNTIME_V1" "$RUNTIME_V2" -lm -lstdc++ -o "$TMP_DIR/${case_name}_mlir"
    if "$TMP_DIR/${case_name}_mlir" >"$TMP_DIR/${case_name}.m.out" 2>"$TMP_DIR/${case_name}.m.err"; then
        echo "FAIL: MLIR binary should trap ${case_name} with SHD3012" >&2
        exit 1
    fi
    grep -q "SHD3012" "$TMP_DIR/${case_name}.m.err" || { echo "FAIL: missing SHD3012 in MLIR for ${case_name}"; cat "$TMP_DIR/${case_name}.m.err"; exit 1; }
done

# 6. Implicit narrowing and mixed-type arithmetic must still be rejected (SHD3013)
cat > "$TMP_DIR/narrow.short" <<'EOF'
int x;
x = 1.5;
EOF
if "$SHORT_BIN" "$TMP_DIR/narrow.short" run 2>"$TMP_DIR/narrow.err"; then
    echo "FAIL: implicit narrowing must be rejected" >&2
    exit 1
fi
grep -q "SHD3013" "$TMP_DIR/narrow.err" || { echo "FAIL: expected SHD3013 for implicit narrowing"; cat "$TMP_DIR/narrow.err"; exit 1; }

cat > "$TMP_DIR/mixed.short" <<'EOF'
float x;
x = 1 + 2.5;
EOF
if "$SHORT_BIN" "$TMP_DIR/mixed.short" run 2>"$TMP_DIR/mixed.err"; then
    echo "FAIL: mixed-type arithmetic must be rejected" >&2
    exit 1
fi
grep -q "SHD3013" "$TMP_DIR/mixed.err" || { echo "FAIL: expected SHD3013 for mixed-type arithmetic"; cat "$TMP_DIR/mixed.err"; exit 1; }

# 7. std.str.slice bounds check (SHD7002)
cat > "$TMP_DIR/slice_oob.short" <<'EOF'
string s;
s = std.str.slice("abc", 1, 5);
print s;
EOF
if "$SHORT_BIN" "$TMP_DIR/slice_oob.short" run 2>"$TMP_DIR/slice_oob.err"; then
    echo "FAIL: OOB std.str.slice must fail" >&2
    exit 1
fi
grep -q "SHD7002" "$TMP_DIR/slice_oob.err" || { echo "FAIL: expected SHD7002 for OOB slice"; cat "$TMP_DIR/slice_oob.err"; exit 1; }

echo "PASS Phase 1 stdlib differential (conversions, SHD3012, !, std.math, std.str) across interpreter, lli, native, and MLIR+ASan"
