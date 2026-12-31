"""End-to-end tests for shape-aware AOT/ORT cost dispatch and multi-layer MLP ops."""
from pathlib import Path
import argparse
import hashlib
import os
import re
import subprocess
import sys
import tempfile

os.environ['ORT_DISABLE_TELEMETRY'] = '1'
import numpy as np
import onnx
from onnx import helper, numpy_helper, TensorProto
import onnxruntime as ort
ort.disable_telemetry_events()

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests/ai_application'))
from test_native_aot_importer import affine


def make_mlp(layers_spec, batch, opset=13, ir_version=9, seed=123):
    """Build a sequential FP32 ONNX MLP model.

    layers_spec: list of dicts with keys:
      op: 'MatMul' or 'Gemm'
      in_dim, out_dim: ints
      bias: bool (default True)
      alpha, beta: floats (Gemm)
      transA, transB: 0 or 1 (Gemm)
      activation: None, 'Relu', 'Sigmoid', 'Gelu', 'GeluTanh'
    """
    rng = np.random.default_rng(seed)
    nodes = []
    initializers = []
    value_info = []
    cur = 'X'
    first = layers_spec[0]
    in_shape = [first['in_dim'], batch] if first.get('transA', 0) else [batch, first['in_dim']]
    cur_m = batch

    for idx, spec in enumerate(layers_spec):
        op = spec['op']
        k, n = spec['in_dim'], spec['out_dim']
        trans_b = spec.get('transB', 0)
        trans_a = spec.get('transA', 0)
        w_shape = (n, k) if trans_b else (k, n)
        w = rng.uniform(-0.8, 0.8, w_shape).astype(np.float32)
        w_name = f'W{idx}'
        initializers.append(numpy_helper.from_array(w, w_name))

        has_bias = spec.get('bias', True)
        b_name = f'B{idx}'
        if has_bias:
            b = rng.uniform(-0.5, 0.5, (n,)).astype(np.float32)
            initializers.append(numpy_helper.from_array(b, b_name))

        is_last_layer = (idx == len(layers_spec) - 1)
        act = spec.get('activation')

        if op == 'MatMul':
            mm_out = 'Y' if (is_last_layer and not has_bias and not act) else f'mm_{idx}'
            nodes.append(helper.make_node('MatMul', [cur, w_name], [mm_out]))
            cur = mm_out
            if cur != 'Y':
                value_info.append(helper.make_tensor_value_info(cur, TensorProto.FLOAT, [cur_m, n]))
            if has_bias:
                add_out = 'Y' if (is_last_layer and not act) else f'add_{idx}'
                nodes.append(helper.make_node('Add', [cur, b_name], [add_out]))
                cur = add_out
                if cur != 'Y':
                    value_info.append(helper.make_tensor_value_info(cur, TensorProto.FLOAT, [cur_m, n]))
        elif op == 'Gemm':
            attrs = {}
            if 'alpha' in spec:
                attrs['alpha'] = float(spec['alpha'])
            if 'beta' in spec:
                attrs['beta'] = float(spec['beta'])
            if trans_a:
                attrs['transA'] = 1
            if trans_b:
                attrs['transB'] = 1
            gemm_inputs = [cur, w_name, b_name] if has_bias else [cur, w_name]
            gemm_out = 'Y' if (is_last_layer and not act) else f'gemm_{idx}'
            nodes.append(helper.make_node('Gemm', gemm_inputs, [gemm_out], **attrs))
            cur = gemm_out
            if cur != 'Y':
                value_info.append(helper.make_tensor_value_info(cur, TensorProto.FLOAT, [cur_m, n]))
        else:
            raise ValueError(op)

        if act:
            act_out = 'Y' if is_last_layer else f'act_{idx}'
            if act == 'GeluTanh':
                nodes.append(helper.make_node('Gelu', [cur], [act_out], approximate='tanh'))
            else:
                nodes.append(helper.make_node(act, [cur], [act_out]))
            cur = act_out
            if cur != 'Y':
                value_info.append(helper.make_tensor_value_info(cur, TensorProto.FLOAT, [cur_m, n]))

    out_shape = [cur_m, layers_spec[-1]['out_dim']]
    graph = helper.make_graph(
        nodes, 'mlp_test',
        [helper.make_tensor_value_info('X', TensorProto.FLOAT, in_shape)],
        [helper.make_tensor_value_info('Y', TensorProto.FLOAT, out_shape)],
        initializers, value_info=value_info)
    model = helper.make_model(graph, ir_version=ir_version, opset_imports=[helper.make_opsetid('', opset)])
    onnx.checker.check_model(model, full_check=True)
    return model, in_shape, out_shape


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--build', type=Path, required=True)
    p.add_argument('--sdk', type=Path, required=True)
    p.add_argument('--sanitizers', action='store_true')
    args = p.parse_args()

    build = args.build.resolve()
    sdk = args.sdk.resolve()
    compiler = build / 'short_hand'
    cxx = os.environ.get('SHORTHAND_LLVM_CLANG', 'clang++')
    flags = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer'] if args.sanitizers else []
    env = dict(os.environ, ORT_DISABLE_TELEMETRY='1', SHORTHAND_ALLOW_UNQUALIFIED_BACKEND_HARDWARE='1')
    env['LD_LIBRARY_PATH'] = str(sdk / 'lib') + ':' + env.get('LD_LIBRARY_PATH', '')
    env.pop('SHORTHAND_AOT_COST_THRESHOLD', None)

    checks = 0
    with tempfile.TemporaryDirectory(prefix='shorthand-mlp-aot-') as temp:
        work = Path(temp)

        def run(*argv, ok=True, extra=None):
            nonlocal checks
            run_env = dict(env)
            if extra:
                for k, v in extra.items():
                    if v is None:
                        run_env.pop(k, None)
                    else:
                        run_env[k] = v
            r = subprocess.run(list(map(str, argv)), check=False, cwd=work, env=run_env, text=True, capture_output=True, timeout=180)
            checks += 1
            assert r.returncode >= 0 and (r.returncode == 0) == ok, (argv, r.returncode, r.stdout, r.stderr)
            assert not any(s in r.stderr for s in ('AddressSanitizer', 'LeakSanitizer', 'runtime error:', 'PLEASE submit a bug report')), r.stderr
            return r

        def source(in_shape, out_shape, values, model_file):
            out_elems = out_shape[0] * out_shape[1]
            prints = '\n'.join(f'print output[{i}];' for i in range(out_elems))
            return f'''int guard;
model net {{format onnx; path "{model_file}"; task "mlp"; precision float;
input_shape "{in_shape[0]},{in_shape[1]}"; output_shape "{out_shape[0]},{out_shape[1]}";
backend_preference onnxruntime_cpu; compact false; quality_guardrail accuracy >= 1; }};
tensor input fp32 "{in_shape[0]},{in_shape[1]}" = [{','.join(format(float(v), '.9g') for v in values)}];
tensor output fp32 "{out_shape[0]},{out_shape[1]}";
infer net(input) -> output;
{prints}
'''

        def compile_src(text, mode, extra_args=(), ok=True, extra_env=None):
            src = work / 'prog.short'
            src.write_text(text)
            ir = work / 'prog.ll'
            ir.write_text('sentinel')
            r = run(compiler, src, mode, '--output', ir, *extra_args, ok=ok, extra=extra_env)
            return ir, r

        def link_and_run(ir, level, backend=False):
            exe = work / f'prog_O{level}'
            link_args = [cxx, ir, f'-O{level}', *flags, build / 'libshorthand_aot_support.a', '-lm']
            if backend:
                link_args += [build / 'libshorthand_runtime.a', '-L', sdk / 'lib', '-lonnxruntime', '-pthread']
            link_args += ['-o', exe]
            run(*link_args)
            res = run(exe)
            return np.array([float(line.strip()) for line in res.stdout.strip().splitlines()], dtype=np.float32)

        # 1. Shape-aware cost dispatch for benchmark affine shape (batch, 64, 10)
        for batch, expect_aot in ((1, True), (16, False), (32, False)):
            m = affine(batch, 64, 10)
            data = m.SerializeToString()
            fname = f'affine_b{batch}.onnx'
            (work / fname).write_bytes(data)
            x = np.random.default_rng(7 + batch).uniform(-1.5, 1.5, (batch, 64)).astype(np.float32)
            expected = ort.InferenceSession(data, providers=['CPUExecutionProvider']).run(None, {'X': x})[0].ravel()
            src = source([batch, 64], [batch, 10], x.ravel(), fname)

            ir, _ = compile_src(src, 'compile-hybrid')
            ir_text = ir.read_text()
            if expect_aot:
                assert '__sh_aot_v1_' in ir_text and 'short_ai_infer_f32' not in ir_text
                assert 'cost_model_aot_preferred' in ir_text
            else:
                assert 'short_ai_infer_f32' in ir_text and '__sh_aot_v1_' not in ir_text
                assert 'cost_model_ort_preferred' in ir_text
                assert 'onnxruntime_cpu_cost_dispatch' in ir_text
            actual = link_and_run(ir, '2', backend=(not expect_aot))
            np.testing.assert_allclose(actual, expected, rtol=1e-4, atol=1e-4)

            # Explicit compile-aot always uses AOT even at batch 16 and 32.
            ir_aot, _ = compile_src(src, 'compile-aot')
            aot_text = ir_aot.read_text()
            assert '__sh_aot_v1_' in aot_text and 'short_ai_infer_f32' not in aot_text
            assert 'forced_aot_only' in aot_text
            actual_aot = link_and_run(ir_aot, '2', backend=False)
            np.testing.assert_allclose(actual_aot, expected, rtol=1e-4, atol=1e-4)

        # 2. Threshold overrides via CLI flag and environment variable.
        x16 = np.random.default_rng(99).uniform(-1, 1, (16, 64)).astype(np.float32)
        src16 = source([16, 64], [16, 10], x16.ravel(), 'affine_b16.onnx')
        ir_cli, _ = compile_src(src16, 'compile-hybrid', extra_args=('--aot-cost-threshold', '5.0'))
        assert '__sh_aot_v1_' in ir_cli.read_text() and 'short_ai_infer_f32' not in ir_cli.read_text()
        ir_env, _ = compile_src(src16, 'compile-hybrid', extra_env={'SHORTHAND_AOT_COST_THRESHOLD': '5.0'})
        assert '__sh_aot_v1_' in ir_env.read_text() and 'short_ai_infer_f32' not in ir_env.read_text()

        x1 = np.random.default_rng(100).uniform(-1, 1, (1, 64)).astype(np.float32)
        src1 = source([1, 64], [1, 10], x1.ravel(), 'affine_b1.onnx')
        ir_ort_cli, _ = compile_src(src1, 'compile-hybrid', extra_args=('--aot-cost-threshold', '0.0'))
        assert 'short_ai_infer_f32' in ir_ort_cli.read_text() and '__sh_aot_v1_' not in ir_ort_cli.read_text()

        # 3. Multi-layer MLPs: 1-layer, 2-layer, 3-layer with MatMul, Gemm (transA/transB/alpha/beta), Add, Relu, Sigmoid, Gelu.
        mlp_cases = [
            ('gemm_transb_1l', 1, 13, [
                dict(op='Gemm', in_dim=16, out_dim=8, transB=1, alpha=0.75, beta=1.25, activation='Relu'),
            ]),
            ('gemm_transa_transb_1l', 3, 13, [
                dict(op='Gemm', in_dim=6, out_dim=5, transA=1, transB=1, alpha=1.2, beta=0.5, activation='Sigmoid'),
            ]),
            ('mlp_2l_matmul_relu', 2, 13, [
                dict(op='MatMul', in_dim=12, out_dim=16, bias=True, activation='Relu'),
                dict(op='MatMul', in_dim=16, out_dim=6, bias=True, activation=None),
            ]),
            ('mlp_2l_nobias_sigmoid', 1, 13, [
                dict(op='MatMul', in_dim=10, out_dim=14, bias=False, activation='Sigmoid'),
                dict(op='Gemm', in_dim=14, out_dim=5, transB=1, bias=False, activation='Relu'),
            ]),
            ('mlp_3l_gemm_relu_gelu', 2, 20, [
                dict(op='Gemm', in_dim=16, out_dim=20, transB=1, activation='Relu'),
                dict(op='Gemm', in_dim=20, out_dim=12, transB=1, activation='Gelu'),
                dict(op='MatMul', in_dim=12, out_dim=4, bias=True, activation=None),
            ]),
            ('mlp_3l_gelu_tanh_sigmoid', 1, 20, [
                dict(op='MatMul', in_dim=16, out_dim=12, bias=True, activation='GeluTanh'),
                dict(op='Gemm', in_dim=12, out_dim=8, transB=1, alpha=0.9, beta=1.1, activation='Sigmoid'),
                dict(op='MatMul', in_dim=8, out_dim=5, bias=True, activation='Relu'),
            ]),
        ]

        for name, batch, opset, spec in mlp_cases:
            model, in_shape, out_shape = make_mlp(spec, batch=batch, opset=opset)
            data = model.SerializeToString()
            fname = f'{name}.onnx'
            (work / fname).write_bytes(data)
            x = np.random.default_rng(abs(hash(name)) % 10000).uniform(-2.0, 2.0, in_shape).astype(np.float32)
            expected = ort.InferenceSession(data, providers=['CPUExecutionProvider']).run(None, {'X': x})[0].ravel()
            src = source(in_shape, out_shape, x.ravel(), fname)

            for mode in ('compile-aot', 'compile-hybrid'):
                ir, _ = compile_src(src, mode)
                ir_text = ir.read_text()
                assert '__sh_aot_v1_' + hashlib.sha256(data).hexdigest() in ir_text
                assert 'short_ai_infer_f32' not in ir_text
                assert not re.search(r'\b(?:fmul|fadd)\s+(?:fast|contract|reassoc)\b', ir_text)
                for level in ('0', '2'):
                    actual = link_and_run(ir, level, backend=False)
                    np.testing.assert_allclose(actual, expected, rtol=1e-4, atol=1e-4,
                                               err_msg=f'{name} ({mode}, -O{level}) mismatch')

        # 4. Unsupported operator (Conv-like rank-2 node) delegates in hybrid, fails cleanly in compile-aot.
        conv_g = helper.make_graph(
            [helper.make_node('Conv', ['X', 'W'], ['Y'], kernel_shape=[1, 1])], 'conv_test',
            [helper.make_tensor_value_info('X', TensorProto.FLOAT, [1, 4])],
            [helper.make_tensor_value_info('Y', TensorProto.FLOAT, [1, 4])],
            [numpy_helper.from_array(np.ones((4, 4), dtype=np.float32), 'W')])
        conv_m = helper.make_model(conv_g, ir_version=9, opset_imports=[helper.make_opsetid('', 13)])
        (work / 'conv.onnx').write_bytes(conv_m.SerializeToString())
        conv_src = source([1, 4], [1, 4], [1, 2, 3, 4], 'conv.onnx')
        _, err_r = compile_src(conv_src, 'compile-aot', ok=False)
        assert 'Conv' in err_r.stderr, err_r.stderr
        ir_conv_h, _ = compile_src(conv_src, 'compile-hybrid', ok=True)
        assert 'short_ai_infer_f32' in ir_conv_h.read_text()
        assert 'requires_real_backend_validation' in ir_conv_h.read_text()

    print(f'PASS multi-layer MLP AOT and cost dispatch: {checks} commands, parity across Relu/Sigmoid/Gelu/Gemm, hybrid cost routing')


if __name__ == '__main__':
    main()
