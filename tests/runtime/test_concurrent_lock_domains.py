#!/usr/bin/env python3
"""Concurrency, scaling benchmark, non-blocking telemetry, and TSan gate for split lock domains."""
import argparse
import hashlib
import os
import pathlib
import struct
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests/ai_energy'))
from onnx_fixture import integer, message, value_info


def make_identity_or_neg(op='Identity', dim=4):
    node = message(1, 'X') + message(2, 'Y') + message(4, op)
    graph = message(1, node) + message(2, 'lock_domain_contract')
    graph += message(11, value_info('X', [1, dim])) + message(12, value_info('Y', [1, dim]))
    return integer(1, 9) + message(7, graph) + message(8, integer(2, 13))


def make_identity_matrix_tensor(name, dim):
    # TensorProto: dims (field 1), data_type=1 FLOAT (field 2), name (field 8), raw_data (field 9)
    raw = bytearray(dim * dim * 4)
    one = struct.pack('<f', 1.0)
    for i in range(dim):
        offset = (i * dim + i) * 4
        raw[offset:offset + 4] = one
    tensor = integer(1, dim) + integer(1, dim) + integer(2, 1) + message(8, name) + message(9, bytes(raw))
    return tensor


def make_heavy_matmul_chain(dim=256, layers=8):
    # Chain of MatMul with identity matrix -> exact output == input, ~1M FMAs per inference.
    nodes = b''
    prev = 'X'
    for layer in range(layers):
        out_name = 'Y' if layer == layers - 1 else f'H{layer}'
        nodes += message(1, message(1, prev) + message(1, 'W') + message(2, out_name) + message(4, 'MatMul'))
        prev = out_name
    graph = nodes + message(2, 'heavy_matmul_chain')
    graph += message(5, make_identity_matrix_tensor('W', dim))
    graph += message(11, value_info('X', [1, dim])) + message(12, value_info('Y', [1, dim]))
    return integer(1, 9) + message(7, graph) + message(8, integer(2, 13))


def write_model(path, data):
    path.write_bytes(data)
    path.with_name(path.name + '.sha256').write_text(hashlib.sha256(data).hexdigest())


def generate_fixtures(work):
    work.mkdir(parents=True, exist_ok=True)
    id4 = make_identity_or_neg('Identity', 4)
    write_model(work / 'identity_4.onnx', id4)
    write_model(work / 'neg_4.onnx', make_identity_or_neg('Neg', 4))
    write_model(work / 'heavy_matmul.onnx', make_heavy_matmul_chain(256, 8))
    size = 16 * 1024 * 1024
    padding = size - len(id4) - len(message(6, b'x' * size)) + size
    padded = id4 + message(6, b'x' * padding)
    assert len(padded) == size
    write_model(work / 'limit_16m.onnx', padded)


def compile_test(build, sdk, output, sanitizer=None):
    cxx = os.environ.get('CXX', 'g++')
    flags = ['-O2']
    if sanitizer == 'tsan':
        flags = ['-O1', '-g', '-fsanitize=thread', '-fno-sanitize-recover=all', '-fno-omit-frame-pointer', '-fPIE', '-pie']
    elif sanitizer == 'asan':
        flags = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-fno-omit-frame-pointer']
    cmd = [
        cxx, '-std=c++17', *flags, '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-pthread',
        '-I' + str(ROOT / 'Compiler_new_ws/Short_Hand/src'),
        str(ROOT / 'tests/runtime/test_concurrent_lock_domains.cpp'),
        str(build / 'libshorthand_runtime.a'),
        '-L' + str(sdk / 'lib'),
        '-Wl,-rpath,' + str(sdk / 'lib'),
        '-lonnxruntime',
        '-o', str(output),
    ]
    subprocess.run(cmd, check=True, timeout=180)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=pathlib.Path, required=True)
    parser.add_argument('--sdk', type=pathlib.Path, required=True)
    parser.add_argument('--mode', choices=['full', 'bench', 'stress'], default='full')
    parser.add_argument('--sanitizer', choices=['none', 'tsan', 'asan'], default='none')
    parser.add_argument('--expect-scaling', choices=['0', '1'], default='1')
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix='shorthand-lock-domains-') as tmp:
        work = pathlib.Path(tmp)
        generate_fixtures(work)
        binary = work / 'test_concurrent_lock_domains'
        compile_test(args.build.resolve(), args.sdk.resolve(), binary,
                     None if args.sanitizer == 'none' else args.sanitizer)
        env = os.environ.copy()
        env['ORT_DISABLE_TELEMETRY'] = '1'
        if args.sanitizer == 'tsan':
            env['TSAN_OPTIONS'] = 'halt_on_error=1:history_size=7:second_deadlock_stack=1'
        elif args.sanitizer == 'asan':
            env['ASAN_OPTIONS'] = 'detect_leaks=0:halt_on_error=1:strict_string_checks=1'
            env['UBSAN_OPTIONS'] = 'halt_on_error=1:print_stacktrace=1'
        subprocess.run([str(binary), args.mode, str(work), args.expect_scaling],
                       check=True, env=env, timeout=240)


if __name__ == '__main__':
    main()
