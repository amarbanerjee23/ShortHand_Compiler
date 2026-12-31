#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SHORT_BIN="${SHORTHAND_BIN:-${ROOT_DIR}/build-mlir/short_hand}"
RUNTIME_V1="${SHORTHAND_RUNTIME_V1:-${ROOT_DIR}/build-mlir/libshorthand_runtime.a}"
RUNTIME_V2="${SHORTHAND_RUNTIME_V2:-${ROOT_DIR}/build-mlir/libshorthand_runtime_v2.a}"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

# 1. Heap-backed >65,536-element 224x224x3 FP32 image tensor, all 5 dtypes,
#    dynamic shapes (including loop reallocation), multi-D indexing, and linalg ops.
cat > "$TMP_DIR/phase2_tensors.short" <<'EOF'
int r, c, ch, i;
tensor img fp32 "224,224,3";
img[0, 0, 0] = 1.25;
img[223, 223, 2] = 9.5;
print img[0, 0, 0], img[223, 223, 2], img[150527];

tensor d64 fp64 "2,2" = [1.5, 2.5, 3.5, 4.5];
tensor d16 fp16 "2" = [1.5, -2.0];
tensor q8 int8 "3" = [-128, 0, 127];
print d64[1, 1], d16[0], d16[1], q8[0], q8[2];

r = 2; c = 3; ch = 2;
i = 0;
loop i < 2 {
    tensor dyn fp32 [r, c, ch];
    dyn[1, 2, 1] = float(i) + 4.5;
    i = i + 1;
}
print dyn[1, 2, 1];

tensor a fp32 "2,2" = [1.0, 2.0, 3.0, 4.0];
tensor b fp32 "2,2" = [5.0, 6.0, 7.0, 8.0];
tensor sum fp32 "2,2";
tensor diff fp32 "2,2";
tensor prod fp32 "2,2";
tensor scaled fp32 "2,2";
tensor mm fp32 "2,2";

std.tensor.add(a, b, sum);
std.tensor.sub(b, a, diff);
std.tensor.mul(a, b, prod);
std.tensor.scale(a, 2.5, scaled);
std.tensor.matmul(a, b, mm);

print sum[0, 0], sum[1, 1], diff[0, 1], prod[1, 0], scaled[1, 1];
print mm[0, 0], mm[0, 1], mm[1, 0], mm[1, 1];
EOF

# Interpreter
"$SHORT_BIN" "$TMP_DIR/phase2_tensors.short" run > "$TMP_DIR/out_interp.txt"

# Native binary
(cd "$TMP_DIR" && SHORTHAND_RUNTIME_LIB="$RUNTIME_V1" "$SHORT_BIN" "$TMP_DIR/phase2_tensors.short" compile-native >/dev/null 2>&1)
"$TMP_DIR/phase2_tensors" > "$TMP_DIR/out_native.txt"
diff -u "$TMP_DIR/out_interp.txt" "$TMP_DIR/out_native.txt"

# MLIR emit-mlir: verify linalg.generic, linalg.fill, and linalg.matmul are emitted
"$SHORT_BIN" "$TMP_DIR/phase2_tensors.short" emit-mlir --output "$TMP_DIR/phase2_tensors.mlir"
grep -q "linalg.generic" "$TMP_DIR/phase2_tensors.mlir" || { echo "FAIL: missing linalg.generic in emit-mlir"; exit 1; }
grep -q "linalg.fill" "$TMP_DIR/phase2_tensors.mlir" || { echo "FAIL: missing linalg.fill in emit-mlir"; exit 1; }
grep -q "linalg.matmul" "$TMP_DIR/phase2_tensors.mlir" || { echo "FAIL: missing linalg.matmul in emit-mlir"; exit 1; }

# MLIR compile-mlir + ASan/LSan/UBSan (verifies zero heap leaks across 150,528-elem & loop-reallocated tensors)
"$SHORT_BIN" "$TMP_DIR/phase2_tensors.short" compile-mlir --output "$TMP_DIR/phase2_tensors.ll"
llc-18 -relocation-model=pic -filetype=obj "$TMP_DIR/phase2_tensors.ll" -o "$TMP_DIR/phase2_tensors.o"
gcc -fsanitize=address,undefined "$TMP_DIR/phase2_tensors.o" "$RUNTIME_V1" "$RUNTIME_V2" -lm -lstdc++ -o "$TMP_DIR/phase2_tensors_mlir"
"$TMP_DIR/phase2_tensors_mlir" > "$TMP_DIR/out_mlir.txt"
diff -u "$TMP_DIR/out_interp.txt" "$TMP_DIR/out_mlir.txt"

# 2. Checked bounds (SHD7002) on multi-D indexing
cat > "$TMP_DIR/oob_nd.short" <<'EOF'
int x;
tensor m int32 "2,3";
x = m[2, 0];
print x;
EOF
if "$SHORT_BIN" "$TMP_DIR/oob_nd.short" run 2>"$TMP_DIR/oob_nd.i.err"; then
    echo "FAIL: OOB multi-D index should fail in interpreter" >&2
    exit 1
fi
grep -q "SHD7002" "$TMP_DIR/oob_nd.i.err"
"$SHORT_BIN" "$TMP_DIR/oob_nd.short" compile-mlir --output "$TMP_DIR/oob_nd.ll"
llc-18 -relocation-model=pic -filetype=obj "$TMP_DIR/oob_nd.ll" -o "$TMP_DIR/oob_nd.o"
gcc -fsanitize=address,undefined "$TMP_DIR/oob_nd.o" "$RUNTIME_V1" "$RUNTIME_V2" -lm -lstdc++ -o "$TMP_DIR/oob_nd_mlir"
if "$TMP_DIR/oob_nd_mlir" 2>"$TMP_DIR/oob_nd.m.err"; then
    echo "FAIL: OOB multi-D index should trap in MLIR binary" >&2
    exit 1
fi
grep -q "SHD7002" "$TMP_DIR/oob_nd.m.err"

# 3. Checked dynamic shape overflow / non-positive (SHD3011)
cat > "$TMP_DIR/bad_dim.short" <<'EOF'
int n;
n = 0;
tensor t fp32 [n, 4];
EOF
if "$SHORT_BIN" "$TMP_DIR/bad_dim.short" run 2>"$TMP_DIR/bad_dim.i.err"; then
    echo "FAIL: zero dynamic dim should fail in interpreter" >&2
    exit 1
fi
grep -q "SHD3011" "$TMP_DIR/bad_dim.i.err"
"$SHORT_BIN" "$TMP_DIR/bad_dim.short" compile-mlir --output "$TMP_DIR/bad_dim.ll"
llc-18 -relocation-model=pic -filetype=obj "$TMP_DIR/bad_dim.ll" -o "$TMP_DIR/bad_dim.o"
gcc -fsanitize=address,undefined "$TMP_DIR/bad_dim.o" "$RUNTIME_V1" "$RUNTIME_V2" -lm -lstdc++ -o "$TMP_DIR/bad_dim_mlir"
if "$TMP_DIR/bad_dim_mlir" 2>"$TMP_DIR/bad_dim.m.err"; then
    echo "FAIL: zero dynamic dim should trap in MLIR binary" >&2
    exit 1
fi
grep -q "SHD3011" "$TMP_DIR/bad_dim.m.err"

# 4. Multi-input / multi-output infer & INT8 infer lowering to short_ai_infer_v2
cat > "$TMP_DIR/multi_io_infer.short" <<'EOF'
int ok;
model dual {
    format onnx;
    path "dual_model.onnx";
    task "classification";
    precision int8;
    input_shape "1,4";
    input_shape "1,4";
    output_shape "1,2";
    output_shape "1,2";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
};
tensor in1 int8 "1,4" = [1, 2, 3, 4];
tensor in2 int8 "1,4" = [5, 6, 7, 8];
tensor out1 int8 "1,2";
tensor out2 int8 "1,2";
infer dual(in1, in2) -> out1, out2;
ok = out1[0, 0] + out2[0, 1];
print ok;
EOF
"$SHORT_BIN" "$TMP_DIR/multi_io_infer.short" compile-mlir --output "$TMP_DIR/multi_io_infer.ll"
grep -q "short_ai_infer_v2" "$TMP_DIR/multi_io_infer.ll" || { echo "FAIL: missing short_ai_infer_v2 in MLIR LLVM IR"; exit 1; }
llc-18 -relocation-model=pic -filetype=obj "$TMP_DIR/multi_io_infer.ll" -o "$TMP_DIR/multi_io_infer.o"
ORT_LINK_FLAGS=()
if [[ -n "${ONNXRUNTIME_ROOT:-}" && -d "${ONNXRUNTIME_ROOT}/lib" ]]; then
    ORT_LINK_FLAGS=(-L"${ONNXRUNTIME_ROOT}/lib" -Wl,-rpath,"${ONNXRUNTIME_ROOT}/lib" -lonnxruntime)
fi
gcc -fsanitize=address,undefined "$TMP_DIR/multi_io_infer.o" "$RUNTIME_V1" "$RUNTIME_V2" "${ORT_LINK_FLAGS[@]}" -lm -lstdc++ -o "$TMP_DIR/multi_io_infer_mlir"
# Expect deterministic SHD7030 because dual_model.onnx is not present / ONNX Runtime not enabled
if "$TMP_DIR/multi_io_infer_mlir" 2>"$TMP_DIR/multi_io_infer.err"; then
    echo "FAIL: missing model should trap with SHD7030" >&2
    exit 1
fi
grep -q "SHD7030" "$TMP_DIR/multi_io_infer.err"

echo "PASS Phase 2 tensors (>65536 heap, fp32/fp64/fp16/int32/int8, dynamic shapes, multi-D, linalg ops, SHD7002/SHD3011, runtime ABI v2)"
