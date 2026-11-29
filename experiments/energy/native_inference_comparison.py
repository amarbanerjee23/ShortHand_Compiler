#!/usr/bin/env python3
"""Compare actual Optdigits inference runs and collect separate Cachegrind profiles."""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import platform
import random
import shutil
import subprocess
import sys

import campaign
import energy_status
import package_energy_model
from source_workload import prepare
from systems_languages_benchmark import (
    write_c11_fp64_source,
    write_cpp17_fp64_source,
    write_go_fp64_source,
    write_rust_safe_fp64_source,
)

HERE = Path(__file__).resolve().parent
SEED = 104
BASELINES = ('c11', 'cpp17', 'rust', 'go', 'python_numpy')
RUNNERS = ('shorthand', *BASELINES)


def cachegrind_instructions(path):
    events = []
    summaries = []
    with path.open() as stream:
        for line in stream:
            key, _, value = line.partition(':')
            if key == 'events':
                events.append(value.split())
            elif key == 'summary':
                summaries.append(value.split())
    if (events != [['Ir']] or len(summaries) != 1 or len(summaries[0]) != 1
            or not summaries[0][0].isascii() or not summaries[0][0].isdigit()):
        raise ValueError(f'invalid instruction-only Cachegrind output: {path}')
    instructions = int(summaries[0][0])
    if instructions <= 0:
        raise ValueError(f'empty Cachegrind capture: {path}')
    return instructions


def build(args, root, model):
    source = root / 'classifier.short'
    shutil.copyfile(model.parent / source.name, source)
    flags = ['-O3', '-fno-fast-math', '-ffp-contract=off']
    binary = {name: root / (name + '.bin') for name in RUNNERS if name != 'python_numpy'}
    ir = root / 'classifier.ll'
    if args.lowering == 'compile-mlir':
        campaign.command([args.compiler, source, args.lowering, '--output', ir],
                         root, 'lower-shorthand')
    else:
        campaign.command([args.compiler, source, args.lowering], root, 'lower-shorthand', cwd=root)
        ir = source.with_suffix('.ir')
    campaign.command([args.clangxx, *flags, '-x', 'ir', ir, '-o', binary['shorthand']],
                     root, 'build-shorthand')

    for name, extension, generate, command in (
        ('c11', '.c', write_c11_fp64_source, [args.clang, '-std=c11', *flags]),
        ('cpp17', '.cpp', write_cpp17_fp64_source, [args.clangxx, '-std=c++17', *flags]),
        ('rust', '.rs', write_rust_safe_fp64_source, [args.rustc, '-C', 'opt-level=3']),
        ('go', '.go', write_go_fp64_source, [args.go, 'build']),
    ):
        baseline_source = root / (name + extension)
        generate(model, baseline_source)
        campaign.command([*command, '-o', binary[name], baseline_source], root, f'build-{name}')
    return {name: [path] for name, path in binary.items()} | {
        'python_numpy': [sys.executable, HERE / 'source_workload.py', '--model', model,
                         '--baseline', 'numpy']
    }


def energy_context(energy):
    affinity = os.sched_getaffinity(0)
    if len(affinity) != 1:
        raise ValueError('energy telemetry requires single-CPU affinity via taskset')
    cpu = next(iter(affinity))
    cpufreq = Path(f'/sys/devices/system/cpu/cpu{cpu}/cpufreq')

    def setting(name):
        try:
            return (cpufreq / name).read_text().strip()
        except OSError:
            return None

    controls = {name: setting(name) for name in (
        'scaling_driver', 'scaling_governor', 'scaling_min_freq',
        'scaling_max_freq', 'energy_performance_preference',
    )}
    hardware = energy['host']['hardware']
    if not hardware or any(not hardware.get(key) for key in (
            'vendor_id', 'cpu_family', 'model', 'stepping', 'microcode')):
        raise ValueError('CPU identity and microcode are required for energy calibration')
    if any(not controls[name] for name in controls if name != 'energy_performance_preference'):
        raise ValueError('CPU power-policy settings are unavailable on this runner')
    return {
        'cpu': hardware, 'power_policy': controls, 'pinned_cpus': 1,
        'feature_protocol': 'gnu_time_elapsed_and_cpu_v1',
    }


def read_calibration(args, context):
    raw = args.calibration.read_bytes()
    if hashlib.sha256(raw).hexdigest() != args.calibration_sha256:
        raise ValueError('calibration SHA-256 mismatch')
    return package_energy_model.fit(json.loads(raw), context)


def run(args):
    root = args.output
    root.mkdir(parents=True, exist_ok=False)
    os.environ.update(GOMAXPROCS='1', GOAMD64='v1')
    import numpy as np

    versions = {}
    for name, command in (
        ('clang', [args.clang, '--version']), ('clangxx', [args.clangxx, '--version']),
        ('rustc', [args.rustc, '--version']), ('go', [args.go, 'version']),
        ('cachegrind', [args.valgrind, '--version']),
    ):
        versions[name] = subprocess.check_output(command, text=True, timeout=30).splitlines()[0]
    plan = {
        'schema': 'shorthand.native_inference_comparison.v1',
        'recorded_utc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'revision': subprocess.check_output(['git', '-C', HERE, 'rev-parse', 'HEAD'],
                                            text=True).strip(),
        'platform': platform.platform(),
        'affinity': sorted(os.sched_getaffinity(0)),
        'lowering': args.lowering,
        'compiler_sha256': campaign.sha(args.compiler),
        'experiment_sha256': campaign.sha(__file__),
        'versions': versions | {'python': platform.python_version(), 'numpy': np.__version__},
        'environment': campaign.ENV | {'GOMAXPROCS': '1', 'GOAMD64': 'v1'},
        'seed': SEED,
        'pairs_per_cell': args.pairs,
        'warmups_per_runner_per_cell': 2,
        'repetitions': [1, args.passes],
        'profile_repetitions': 1,
        'profiles_per_runner': 2,
        'energy': energy_status.status(),
    }
    collect_energy = args.collect_energy_features or args.calibration is not None
    context = energy_context(plan['energy']) if collect_energy else None
    model_fit = read_calibration(args, context) if args.calibration else None
    plan['energy_feature_context'] = context
    plan['energy_calibration_sha256'] = args.calibration_sha256
    campaign.write(root / 'plan.json', plan)
    with (root / 'numpy-runtime.txt').open('w') as stream:
        subprocess.run([sys.executable, '-c', 'import numpy as np; np.show_runtime()'],
                       env=dict(os.environ, **campaign.ENV), stdout=stream, check=True, timeout=30)
    for reps in plan['repetitions']:
        prepare(root / f'r{reps}', reps)
    build_dir = root / 'build'
    build_dir.mkdir()
    model = root / 'r1/model.json'
    commands = build(args, build_dir, model)
    results = []
    profiles = []
    for reps in plan['repetitions']:
        fixtures = root / f'r{reps}'
        expected = campaign.load(fixtures / 'expected.json')

        def trial(name, runner, telemetry=False):
            prefix = []
            if telemetry:
                time_file = fixtures / (name + '.time')
                prefix = ['/usr/bin/time', '-f', '%e %U %S', '-o', time_file, '--']
            record = campaign.command([*prefix, *commands[runner]], fixtures, name,
                                      expected['completed'], fixtures / 'input.txt', timeout=300)
            campaign.check_output(fixtures / record['stdout'], expected)
            if telemetry:
                elapsed, user, system = map(float, time_file.read_text().split())
                # GNU time's output is quantized to hundredths of a second.
                # Small windows are unsuitable for utilization-based inference.
                return {'elapsed_seconds': elapsed, 'cpu_seconds': user + system,
                        'predictions': expected['completed']}
            return record['elapsed_ms']

        for warmup in range(2):
            for runner in RUNNERS:
                trial(f'warmup-{warmup}-{runner}', runner)

        schedule = []
        rng = random.Random(SEED + reps)
        for peer in BASELINES:
            orders = [('shorthand', peer), (peer, 'shorthand')] * (args.pairs // 2)
            rng.shuffle(orders)
            schedule.extend((peer, block, order) for block, order in enumerate(orders))
        rng.shuffle(schedule)
        campaign.write(fixtures / 'schedule.json', schedule)
        samples = {peer: {} for peer in BASELINES}
        for peer, block, order in schedule:
            samples[peer][block] = {
                runner: trial(f'{peer}-{block:02}-{runner}', runner) for runner in order
            }
        energy_pairs = {}
        if collect_energy and reps == args.passes:
            for peer, block, order in schedule:
                energy_pairs.setdefault(peer, {})[block] = {
                    runner: trial(f'energy-{peer}-{block:02}-{runner}', runner, telemetry=True)
                    for runner in order
                }
            campaign.write(fixtures / 'energy-features.json', energy_pairs)
            if energy_context(energy_status.status()) != context:
                raise ValueError('energy measurement context changed during the comparison')
        for peer, blocks in samples.items():
            pairs = [blocks[block] for block in range(args.pairs)]
            comparison = campaign.energy_statistics.compare(
                [pair['shorthand'] for pair in pairs], [pair[peer] for pair in pairs], seed=SEED)
            energy = {'status': 'unavailable', 'reason': 'no compatible calibration supplied'}
            if model_fit and peer in energy_pairs:
                try:
                    energy = package_energy_model.estimate(
                        model_fit, list(energy_pairs[peer].values()), peer)
                except ValueError as exc:
                    energy = {'status': 'unavailable', 'reason': str(exc)}
            elif model_fit:
                energy['reason'] = 'one-pass cell has no calibration telemetry'
            results.append({
                'package_energy': energy,
                'baseline': peer,
                'repetitions': reps,
                'completed_predictions': expected['completed'],
                'accuracy': expected['accuracy'],
                'shorthand_ms_per_run': comparison['native_mean'],
                'baseline_ms_per_run': comparison['python_mean'],
                'shorthand_latency_reduction_percent': comparison['savings_percent'],
                'paired_bootstrap_95_percent_interval': comparison['paired_bootstrap_95_percent_interval'],
                'paired_elapsed_ms': pairs,
            })

    # Instrumentation changes execution. Keep its timing and CPU dispatch out of
    # the native latency analysis, and keep instruction totals out of energy.
    fixtures = root / 'r1'
    for repeat in range(2):
        for runner in RUNNERS:
            name = f'profile-{repeat}-{runner}'
            path = fixtures / (name + '.cachegrind')
            expected = campaign.load(fixtures / 'expected.json')
            record = campaign.command(
                [args.valgrind, '--tool=cachegrind', '--cache-sim=no', '--branch-sim=no',
                 f'--cachegrind-out-file={path}', *commands[runner]],
                fixtures, name, expected['completed'], fixtures / 'input.txt', timeout=300)
            campaign.check_output(fixtures / record['stdout'], expected)
            profiles.append({'runner': runner, 'repeat': repeat,
                             'completed_predictions': expected['completed'],
                             'instructions': cachegrind_instructions(path),
                             'profile_sha256': campaign.sha(path)})

    campaign.write(root / 'results.json', {
        **plan, 'latency': results, 'cachegrind': profiles, 'output_parity': 'pass',
        'artifacts_sha256': {
            str(path.relative_to(root)): campaign.sha(path)
            for path in sorted(root.rglob('*')) if path.is_file()
        },
    })


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compiler', required=True, type=lambda value: Path(value).resolve())
    parser.add_argument('--output', required=True, type=lambda value: Path(value).resolve())
    parser.add_argument('--lowering', choices=['compile-mlir', 'compile'], default='compile-mlir')
    parser.add_argument('--pairs', type=int, choices=range(4, 101, 2), default=10, metavar='EVEN_4_TO_100')
    for tool in ('clang', 'clang++', 'rustc', 'go', 'valgrind'):
        parser.add_argument('--' + tool.replace('++', 'xx'), default=tool)
    parser.add_argument('--passes', type=int, default=20, metavar='2_TO_10000')
    parser.add_argument('--collect-energy-features', action='store_true')
    parser.add_argument('--calibration', type=Path)
    parser.add_argument('--calibration-sha256')
    args = parser.parse_args()
    if not 2 <= args.passes <= 10000:
        parser.error('--passes must be within [2, 10000]')
    if bool(args.calibration) != bool(args.calibration_sha256):
        parser.error('--calibration and --calibration-sha256 must be supplied together')
    run(args)


if __name__ == '__main__':
    main()
