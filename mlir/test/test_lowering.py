"""Conversion boundaries must reject malformed or unsupported IR before DCE."""
import subprocess
import sys

driver = sys.argv[1]
record = '!shorthand.value<"record", "Pair", [i32], ["count"]>'
body = f'''module {{ func.func @main() -> i32 {{
  %a = arith.constant 40 : i32
  %b = arith.constant 42 : i32
  %v = "shorthand.value"(%a) : (i32) -> {record}
  %u = "shorthand.update"(%v, %b) {{index = 0 : i64}} : ({record}, i32) -> {record}
  %r = "shorthand.project"(%u) {{index = 0 : i64}} : ({record}) -> i32
  return %r : i32
}} }}'''
model = '''"shorthand.model"() {sym_name="m", signature=!shorthand.model<tensor<1xf16>, tensor<1xf16>>,
 format="onnx", path="model.onnx", task="identity", quality_guardrail="exact",
 backend=#shorthand.backend<"onnxruntime_cpu">} : () -> ()'''
inference = '''module { MODEL func.func @main() {
 %t = "shorthand.tensor"() {name="input", value=dense<1.0> : tensor<1xf16>} : () -> tensor<1xf16>
 %r = "shorthand.infer"(%t) {model=@m} : (tensor<1xf16>) -> tensor<1xf16>
 return
} }'''.replace("MODEL", model)
oversize = '''module { func.func @main() {
 %t = "shorthand.tensor"() {name="oversize", value=dense<0.0> : tensor<65537xf32>} : () -> tensor<65537xf32>
 return
} }'''
cases = [
    (body.replace('index = 0', 'index = -1'), 'index'),
    (body.replace(record, record.replace('[i32]', '[f64]')), 'exact storage'),
    (body.replace('-> '+record+'\n  %r', '-> '+record.replace('Pair', 'Other')+'\n  %r').replace('project"(%u)', 'project"(%v)'), 'record identity'),
    (body.replace('[i32], ["count"]', '[i32, i32], ["count", "count"]'), 'unique'),
    (body.replace('"record"', '"unknown"'), 'unknown composite kind'),
    (body.replace('[i32]', '[tensor<1xf32>]'), 'composite payloads'),
    (body.replace('module {', 'module { llvm.func @exit()'), 'runtime ABI symbol conflict'),
    (body.replace('module {', 'module { llvm.func @exit(%code: i32) { llvm.return }'), 'runtime ABI symbol conflict'),
    (oversize, None),
    (oversize.replace('func.func @main() {', '').replace(' return\n}', ''), 'function body'),
    (inference, 'requires float32'),
    (inference.replace('task="identity"', 'shorthand.backend_preference=["fallback", "onnxruntime_cpu"], task="identity"'), 'first backend preference'),
]
for optimized in (False, True):
    flags = ['--lower-shorthand-to-llvm'] + (['--canonicalize', '--cse'] if optimized else [])
    for source, diagnostic in [(body, None)] + cases:
        result = subprocess.run([driver, *flags], input=source, text=True, capture_output=True, timeout=30, check=False)
        assert result.returncode >= 0, result.stderr
        assert not any(x in result.stderr for x in ('AddressSanitizer', 'LeakSanitizer', 'runtime error:')), result.stderr
        if diagnostic is None:
            assert result.returncode == 0 and 'llvm.func @main' in result.stdout, result.stderr
            assert 'shorthand.' not in result.stdout and 'unrealized_conversion_cast' not in result.stdout, result.stdout
        else:
            assert result.returncode != 0 and diagnostic in result.stderr, (diagnostic, result.stderr)

# Verify Acceptance Criteria 1, 2, 3, 4 on MLIR -> LLVM lowering
import re
f32_model = '''"shorthand.model"() {sym_name="m", signature=!shorthand.model<tensor<4xf32>, tensor<4xf32>>,
 format="onnx", path="model.onnx", task="identity", quality_guardrail="exact",
 backend=#shorthand.backend<"onnxruntime_cpu">} : () -> ()'''
loop_infer = f'''module {{
  {f32_model}
  func.func @main() -> i32 {{
    %c0 = arith.constant 0 : i32
    %c1 = arith.constant 1 : i32
    %c4 = arith.constant 4 : i32
    %t = "shorthand.tensor"() {{name="input", value=dense<1.0> : tensor<4xf32>}} : () -> tensor<4xf32>
    cf.br ^loop(%c0 : i32)
  ^loop(%i : i32):
    %r = "shorthand.infer"(%t) {{model=@m}} : (tensor<4xf32>) -> tensor<4xf32>
    %r2 = "shorthand.infer"(%r) {{model=@m}} : (tensor<4xf32>) -> tensor<4xf32>
    %next = arith.addi %i, %c1 : i32
    %cond = arith.cmpi slt, %next, %c4 : i32
    cf.cond_br %cond, ^loop(%next : i32), ^exit
  ^exit:
    return %c0 : i32
  }}
}}'''
res = subprocess.run([driver, '--lower-shorthand-to-llvm', '--canonicalize', '--cse'],
                     input=loop_infer, text=True, capture_output=True, timeout=30, check=False)
assert res.returncode == 0, res.stderr
ir = res.stdout
assert not re.search(r'^\s*(%\S+\s*=\s*)?"?shorthand\.', ir, re.MULTILINE) and 'unrealized_conversion_cast' not in ir, ir
# Criterion 1: No registration calls inside main (and thus none inside the loop body);
# module init runs at startup and loop calls short_ai_infer_f32_handle with zero string args.
main_match = re.search(r'llvm\.func @main\b.*?^\s*\}', ir, re.MULTILINE | re.DOTALL)
assert main_match, ir
main_body = main_match.group(0)
assert '@short_ai_register_model' not in main_body, main_body
assert '@short_ai_register_tensor' not in main_body, main_body
assert '@short_ai_prepare_handle' not in main_body, main_body
assert '@short_ai_infer_f32(' not in main_body, main_body
assert '@__sh_module_init()' in main_body, main_body
assert '@short_ai_infer_f32_handle(' in main_body, main_body
# Requirement 5: Runtime declarations carry LLVM memory_effects attributes.
assert 'llvm.func @short_ai_infer_f32_handle' in ir and 'memory_effects' in ir, ir
# Criterion 2: Deduplicated private string globals (at most one per unique string literal per prefix).
str_globals = re.findall(r'llvm\.mlir\.global private constant @([a-z_]+?)[0-9]+\("([^"]*)"\)', ir)
assert str_globals, ir
seen_str = set()
for prefix, literal in str_globals:
    key = (prefix, literal)
    assert key not in seen_str, f'duplicate string global for {key}'
    seen_str.add(key)
# Criterion 3: Pointer-based tensor lowering with zero full-tensor aggregate llvm.store / llvm.load.
assert not re.search(r'llvm\.(store|load).*!llvm\.array<\d+ x f32>', ir), ir
# Criterion 4: Static FP32 tensor > 65,536 elements lowers cleanly via pointer.
large_model = '''"shorthand.model"() {sym_name="big", signature=!shorthand.model<tensor<70000xf32>, tensor<70000xf32>>,
 format="onnx", path="big.onnx", task="identity", quality_guardrail="exact",
 backend=#shorthand.backend<"onnxruntime_cpu">} : () -> ()'''
large_infer = f'''module {{
  {large_model}
  func.func @main() -> i32 {{
    %c0 = arith.constant 0 : i32
    %t = "shorthand.tensor"() {{name="big_in", value=dense<1.5> : tensor<70000xf32>}} : () -> tensor<70000xf32>
    %r = "shorthand.infer"(%t) {{model=@big}} : (tensor<70000xf32>) -> tensor<70000xf32>
    return %c0 : i32
  }}
}}'''
res_big = subprocess.run([driver, '--lower-shorthand-to-llvm', '--canonicalize', '--cse'],
                         input=large_infer, text=True, capture_output=True, timeout=30, check=False)
assert res_big.returncode == 0, res_big.stderr
assert not re.search(r'llvm\.(store|load).*!llvm\.array<70000 x f32>', res_big.stdout), res_big.stdout
assert '@short_ai_infer_f32_handle(' in res_big.stdout, res_big.stdout
print('PASS MLIR LLVM conversion, composite, hoisted handles, string dedup, pointer tensors, >65536 tensors, and runtime ABI checks')
