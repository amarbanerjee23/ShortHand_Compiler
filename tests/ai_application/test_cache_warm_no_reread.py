#!/usr/bin/env python3
"""Regression test: warm ONNX CPU cache hits must not reopen or reread the model file."""
import argparse
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests/ai_energy'))
from onnx_fixture import integer, message, value_info


def make_model(op: str, padded_size: int = 512) -> bytes:
    node = message(1, 'X') + message(2, 'Y') + message(4, op)
    graph = message(1, node) + message(2, 'warm_no_reread')
    graph += message(11, value_info('X', [1, 1])) + message(12, value_info('Y', [1, 1]))
    model = integer(1, 9) + message(7, graph) + message(8, integer(2, 13))
    model += message(6, 'x' * (padded_size - len(model) - 3))
    assert len(model) == padded_size
    return model


def count_warm_model_syscalls(strace_text: str) -> dict:
    lines = strace_text.splitlines()
    starts = [i for i, line in enumerate(lines) if 'write(1' in line and '"WARM_BEGIN\\n"' in line]
    ends = [i for i, line in enumerate(lines) if 'write(1' in line and '"WARM_END\\n"' in line]
    if len(starts) != 1 or len(ends) != 1 or starts[0] >= ends[0]:
        raise RuntimeError('missing or malformed WARM_BEGIN/WARM_END trace markers')
    warm = lines[starts[0] + 1:ends[0]]
    onnx_lines = [line for line in warm if re.search(r'\.onnx(?:[">]|\\")', line)]
    opens = sum(bool(re.search(r'\b(?:open|openat|openat2)\(', line)) for line in onnx_lines)
    reads = sum(bool(re.search(r'\b(?:read|pread64)\(', line)) for line in onnx_lines)
    stats = sum(bool(re.search(r'\b(?:stat|statx|newfstatat|fstat)\(', line)) for line in onnx_lines)
    return {'opens': opens, 'reads': reads, 'stats': stats}


def run_traced(binary: pathlib.Path, mode: str, model: pathlib.Path, iterations: int, trace_path: pathlib.Path) -> dict:
    subprocess.run(
        ['strace', '-f', '-yy', '-s', '4096', '-e', 'trace=%file,read,pread64,mmap,write',
         '-o', str(trace_path), str(binary), mode, str(model), str(iterations)],
        check=True,
        timeout=180,
    )
    return count_warm_model_syscalls(trace_path.read_text())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=pathlib.Path)
    parser.add_argument('sdk', type=pathlib.Path)
    parser.add_argument('--iterations', type=int, default=32)
    args = parser.parse_args()

    if shutil.which('strace') is None:
        raise RuntimeError('strace is required to verify zero warm model file reads')

    build, sdk = args.build.resolve(), args.sdk.resolve()
    cxx = os.environ.get('CXX', 'clang++')
    iterations = args.iterations

    with tempfile.TemporaryDirectory(prefix='shorthand-warm-no-reread-') as tmp:
        work = pathlib.Path(tmp)
        identity = work / 'identity.onnx'
        negative = work / 'negative.onnx'
        mutable = work / 'mutable.onnx'
        identity.write_bytes(make_model('Identity'))
        negative.write_bytes(make_model('Neg'))

        binary = work / 'test_cache_warm_no_reread'
        compile_cmd = [
            cxx, '-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-pthread',
            '-I' + str(ROOT / 'Compiler_new_ws/Short_Hand/src'),
            str(ROOT / 'tests/ai_application/test_cache_warm_no_reread.cpp'),
            str(build / 'libshorthand_runtime.a'),
            '-L' + str(sdk / 'lib'), '-Wl,-rpath,' + str(sdk / 'lib'), '-lonnxruntime',
            '-o', str(binary),
        ]
        subprocess.run(compile_cmd, check=True, timeout=180)

        for mode in ('c_abi', 'cpp_runtime'):
            counts = run_traced(binary, mode, identity, iterations, work / f'{mode}.strace')
            if counts['opens'] != 0 or counts['reads'] != 0:
                raise AssertionError(f'{mode}: expected 0 opens/reads during warm hits, got {counts}')
            if counts['stats'] < iterations:
                raise AssertionError(f'{mode}: expected >= {iterations} stat checks during warm hits, got {counts}')
            print(f'PASS {mode} warm cache hits: {iterations} calls, opens=0, reads=0, stats={counts["stats"]}')

        control = run_traced(binary, 'injected_read', identity, iterations, work / 'injected_read.strace')
        if control['opens'] < iterations or control['reads'] < iterations:
            raise AssertionError(f'injected_read positive control failed to detect reads: {control}')
        print(f'PASS injected_read positive control detected opens={control["opens"]} reads={control["reads"]}')

        subprocess.run([str(binary), 'preserved_mtime', str(identity), str(negative), str(mutable)],
                       check=True, timeout=180)
        print('PASS in-place replacement with preserved mtime triggers cache miss and reload')


if __name__ == '__main__':
    main()
