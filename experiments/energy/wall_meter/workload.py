#!/usr/bin/env python3
"""Run correctness-checked, counterbalanced Optdigits blocks on one Linux CPU."""
import argparse
import hashlib
import json
import lzma
import os
from pathlib import Path
import platform
import random
import subprocess
import sys
import time

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from source_workload import prepare as prepare_source
from workloads import EXTRA_WORKLOAD_FAMILIES, cpp_source, fixture as extra_fixture, short_source


def prepare(directory, passes):
    # Keep the original signed-off source bytes for v1 wall and VEDA replay.
    prepare_source(directory, passes, archived=True)


def prepare_extra(directory, workload, passes, compiler):
    if workload not in EXTRA_WORKLOAD_FAMILIES:
        raise ValueError(f'unknown extra workload: {workload}')
    directory.mkdir(parents=True, exist_ok=True)
    spec, data, expected, quality = extra_fixture(directory / 'fixture', workload, passes=passes)
    sh_src = directory / f'{workload}.short'
    sh_src.write_text(short_source(workload), encoding='utf-8')
    subprocess.run([str(compiler), str(sh_src), 'compile-native'], cwd=directory, check=True,
                   capture_output=True, text=True, timeout=60)
    (directory / workload).rename(directory / 'shorthand')
    cpp_src = directory / f'{workload}.cpp'
    cpp_src.write_text(cpp_source(workload), encoding='utf-8')
    subprocess.run(['g++', '-std=c++17', '-O3', '-fno-math-errno', '-ffp-contract=off',
                    str(cpp_src), '-o', str(directory / 'cpp17')],
                   check=True, capture_output=True, text=True, timeout=60)
    for arm in ('shorthand', 'cpp17'):
        invoke([str(directory / arm)], directory / 'fixture/input.txt', expected)
    return spec, data, expected, quality


CAPSULE = HERE / 'capsule'
ARMS = ('shorthand', 'shorthand_repeat', 'c11', 'cpp17', 'rust', 'go', 'python_numpy')
LAUNCHES = {20: 96, 500: 8}
ROUNDS = 6
SEED = 731941
PREFIX = 'SHORTHAND_WINDOW '
THREADS = dict(OPENBLAS_NUM_THREADS='1', OMP_NUM_THREADS='1', MKL_NUM_THREADS='1',
               NUMEXPR_NUM_THREADS='1', BLIS_NUM_THREADS='1', GOMAXPROCS='1',
               VECLIB_MAXIMUM_THREADS='1', PYTHONHASHSEED='0')


def digest(data):
    return hashlib.sha256(data).hexdigest()


def schedule(passes, block):
    order = list(ARMS)
    random.Random(SEED + 1000 * passes + block // 2).shuffle(order)
    return order if block % 2 == 0 else order[::-1]


def phases():
    # Alternate small/large first, so each load spans the full session.
    for block in range(ROUNDS):
        for passes in (LAUNCHES if block % 2 == 0 else reversed(LAUNCHES)):
            yield passes, block


def phase_name(passes, block):
    return f'Optdigits {passes} passes block {block}'


def oracle(directory):
    expected = json.loads((directory / 'expected.json').read_text())
    payload = ('\n'.join(map(str, expected['predictions'] + [expected['checksum']])) + '\n').encode()
    return expected['completed'], payload


def command(root, arm, passes):
    if arm == 'python_numpy':
        return [sys.executable, str(HERE.parent / 'source_workload.py'), '--baseline', 'numpy',
                '--model', str(root / str(passes) / 'model.json')]
    name = 'shorthand' if arm == 'shorthand_repeat' else arm
    return [str(root / name)]


def invoke(argv, input_path, expected):
    with input_path.open('rb') as stream:
        actual = subprocess.check_output(argv, stdin=stream, timeout=120)
    if actual != expected:
        raise ValueError(f'{argv[0]} returned incorrect ordered predictions or checksum')


def setup(root):
    if platform.machine() != 'x86_64':
        raise ValueError('the frozen ELF programs require Linux x86-64')
    root.mkdir(parents=True, exist_ok=False)
    manifest = json.loads((CAPSULE / 'manifest.json').read_text())
    for name, info in manifest['targets'].items():
        data = lzma.decompress((CAPSULE / (name + '.xz')).read_bytes())
        if digest(data) != info['elf_sha256']:
            raise ValueError(f'{name}: ELF hash mismatch')
        path = root / name
        path.write_bytes(data)
        path.chmod(0o555)
    for passes in LAUNCHES:
        directory = root / str(passes)
        prepare(directory, passes)
        if (digest((directory / 'classifier.short').read_bytes()) != manifest['targets']['shorthand']['source_sha256']
                or digest((directory / 'model.json').read_bytes()) != manifest['model_sha256']):
            raise ValueError('compiled program and regenerated FP64 model do not match')
        _, expected = oracle(directory)
        for arm in ARMS:
            invoke(command(root, arm, passes), directory / 'input.txt', expected)


def run_block(root, passes, block):
    directory = root / str(passes)
    count, expected = oracle(directory)
    input_path = directory / 'input.txt'
    workload_hash = digest(input_path.read_bytes())
    for arm in schedule(passes, block):
        argv = command(root, arm, passes)
        # Warm each arm symmetrically outside its window. Include every launch
        # and its verification in the service boundary, including process startup.
        invoke(argv, input_path, expected)
        mono_start = time.monotonic_ns()
        start = time.time_ns() // 1000
        for _ in range(LAUNCHES[passes]):
            invoke(argv, input_path, expected)
        end = time.time_ns() // 1000
        duration = (time.monotonic_ns() - mono_start) // 1000
        if abs((end - start) - duration) > 2000:
            raise ValueError('wall and monotonic clocks disagree')
        record = dict(arm=arm, passes=passes, block=block, launches=LAUNCHES[passes],
                      completed=count * LAUNCHES[passes], start_us=start, end_us=end, duration_us=duration,
                      input_sha256=workload_hash, output_sha256=digest(expected),
                      cpu=next(iter(os.sched_getaffinity(0))))
        print(PREFIX + json.dumps(record, sort_keys=True), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['setup', 'block', 'all'])
    parser.add_argument('--workdir', type=Path, default=Path('/tmp/shorthand-wall-bench'))
    parser.add_argument('--passes', type=int, choices=LAUNCHES)
    parser.add_argument('--block', type=int, choices=range(ROUNDS))
    args = parser.parse_args()
    root = args.workdir.resolve()
    os.environ.update(THREADS)
    os.sched_setaffinity(0, {min(os.sched_getaffinity(0))})
    if args.action in ('setup', 'all'):
        setup(root)
    if args.action == 'block':
        if args.passes is None or args.block is None:
            parser.error('block requires --passes and --block')
        run_block(root, args.passes, args.block)
    elif args.action == 'all':
        for passes, block in phases():
            run_block(root, passes, block)


if __name__ == '__main__':
    main()
