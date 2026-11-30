"""Build publication tables from successfully completed benchmark bundles."""
import csv
import hashlib
import json
from pathlib import Path
import sys
import statistics

import resident_baselines

root = Path(sys.argv[1])
out = Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
source_rows, resident_rows, aot_rows, resident_pairs = [], [], [], []
verified = 0


def read(path):
    return json.loads(path.read_text())


def verify(bundle, hashes):
    global verified
    for name, expected in hashes.items():
        with (bundle / name).open('rb') as stream:
            actual = hashlib.file_digest(stream, 'sha256').hexdigest()
        if actual != expected:
            raise ValueError(f'hash mismatch: {bundle / name}')
        verified += 1


for session in (1, 2):
    for count in (20, 100, 500):
        bundle = root / f'source-s{session}-p{count}'
        report = read(bundle / 'results.json')
        if report['output_parity'] != 'pass' or len(report['latency']) != 10:
            raise ValueError(f'incomplete source cell: {bundle}')
        verify(bundle, report['artifacts_sha256'])
        for row in report['latency']:
            low, high = row['paired_bootstrap_95_percent_interval']
            if len(row['paired_elapsed_ms']) != 20:
                raise ValueError(f'incomplete paired blocks: {bundle}')
            source_rows.append(dict(session=session, long_cell_passes=count,
                passes=row['repetitions'], baseline=row['baseline'],
                predictions_per_process=row['completed_predictions'], accuracy=row['accuracy'],
                shorthand_ms=row['shorthand_ms_per_run'], baseline_ms=row['baseline_ms_per_run'],
                reduction_pct=row['shorthand_latency_reduction_percent'], ci_low=low, ci_high=high))
    bundle = root / f'resident-s{session}'
    verify(bundle, read(bundle / 'manifest.json')['hashes'])
    resident = read(bundle / 'summary.json')
    if not resident['success'] or len(resident['rows']) != 15:
        raise ValueError('incomplete resident capture')
    resident_rows.extend(dict(session=session, **row) for row in resident['rows'])
    for batch, threads in resident_baselines.CELLS:
        cell = f'b{batch}-t{threads}'
        qualification = read(bundle / 'inputs' / cell / 'qualification.json')
        series = {runner: [] for runner in resident_baselines.RUNNERS}
        for block in range(12):
            directory = bundle / 'runs' / cell / str(block)
            trials = {
                'native': read(directory / 'native-report.json')['trials'],
                'python_onnx': read(directory / 'python-report.json')['trials'],
                'cpp_onnx': resident_baselines.cpp.load_cpp_trials(
                    directory / 'cpp-trials.csv', qualification),
            }
            for runner, samples in trials.items():
                series[runner].append(statistics.median(
                    sample['elapsed_ms'] * 1000 / sample['completed'] for sample in samples))
        for peer in ('cpp_onnx', 'python_onnx'):
            result = resident_baselines.campaign.energy_statistics.compare(
                series['native'], series[peer], seed=104)
            low, high = result['paired_bootstrap_95_percent_interval']
            resident_pairs.append(dict(session=session, cell=cell, baseline=peer,
                shorthand_mean_us=result['native_mean'], baseline_mean_us=result['python_mean'],
                reduction_pct=result['savings_percent'], ci_low=low, ci_high=high))
    bundle = root / f'aot-s{session}'
    verify(bundle, read(bundle / 'manifest.json')['hashes'])
    aot = read(bundle / 'report.json')
    if not aot['success'] or len(aot['rows']) != 3:
        raise ValueError('incomplete AOT capture')
    for row in aot['rows']:
        for peer, ratio in row['paired_ratios'].items():
            times = row['median_ms_per_vector']
            aot_rows.append(dict(session=session, batch=row['batch'], baseline=peer,
                aot_us_per_vector=times['aot'] * 1000, baseline_us_per_vector=times[peer] * 1000,
                ratio_median=ratio['median'], ratio_min=ratio['minimum'], ratio_max=ratio['maximum']))

for name, rows in (('source', source_rows), ('resident', resident_rows), ('aot', aot_rows), ('resident-paired', resident_pairs)):
    with (out / (name + '.csv')).open('w', newline='') as stream:
        writer = csv.DictWriter(stream, rows[0].keys(), lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)

print(f'Verified {verified} artifact hash entries. Exported '
      f'{len(source_rows) + len(resident_rows) + len(aot_rows) + len(resident_pairs)} summary rows.')

lines = [
    '# Extended Shorthand CPU inference benchmark',
    '',
    'Execution evidence from two sequential sessions on one shared AMD EPYC 9V74 Linux host. '
    'Source and AOT runs were pinned to logical CPU 2. Resident ONNX runs had affinity to CPUs 2–5. '
    'The sessions share a host and provide repeatability observations under that configuration. '
    'The campaign retained 1,200 source pairs, 360 resident process runs and 108 timed AOT process runs.',
    '', 'Compiler and runtime build: `e55ad89f9f5d27002e3472060bfd697714a1b4b1`. '
    'Toolchains include Clang/LLVM 19.1.7, Rust 1.85.1, Go 1.24.4, CPython 3.12 and NumPy 2.3.5. '
    'The benchmark delta only adds an optional GNU time path to the resident runner.',
    '',
    'Both Optdigits tracks use the same held-out 1,797 images. The compiled source track verifies '
    'all final predictions and the accumulated label checksum on each run. The resident track also '
    'checks top-3 and score agreement under its numeric tolerances and enforces the accuracy floor. '
    'The AOT track verifies each nonzero FP32 affine output against a numerical oracle.',
    '',
    '## Fresh-process FP64 classification',
    '',
    'Each cell uses 20 randomized balanced process pairs per baseline and two warmups per runner. '
    'Wall-clock time includes startup, input parsing, classification, output and exit. '
    'Shorthand uses direct LLVM lowering with Clang 19 at -O3. C11 and C++17 use the same Clang '
    'optimization level, Rust uses opt-level 3, Go uses its standard build, and NumPy uses its native matrix multiplication. '
    'Source comparisons measure complete implementations, including their different parsers and runtimes.',
    '',
    'The following table shows the observed reduction in Shorthand mean runtime for each long cell. '
    'Negative reductions mean Shorthand took longer. Brackets show within-cell paired bootstrap 95% intervals, '
    'without multiplicity correction. The full CSV also contains six separate invocations of the one-pass cell.',
    '',
    '| Session | Passes | Baseline | Shorthand ms | Baseline ms | Latency reduction and 95% interval |',
    '| ---: | ---: | --- | ---: | ---: | --- |',
]
for row in source_rows:
    if row['passes'] != 1:
        lines.append(f"| {row['session']} | {row['passes']} | {row['baseline']} | "
            f"{row['shorthand_ms']:.3f} | {row['baseline_ms']:.3f} | "
            f"{row['reduction_pct']:.1f}% [{row['ci_low']:.1f}%, {row['ci_high']:.1f}%] |")

lines += [
    '', '## Resident FP32 ONNX classification', '',
    'Shorthand AIRuntime, direct C++ and Python use ONNX Runtime 1.30.0, with 12 balanced '
    'three-way process blocks per session and cell. The resident metric includes preprocessing, '
    'inference, validation, top-3 and harness overhead. The process measure also includes startup, '
    'model loading, warmups and report I/O. RSS is the median of each process maximum.',
    '',
    '| Session | Batch/threads | Runner | Median resident µs/image | Median process ms | Median peak RSS MiB |',
    '| ---: | --- | --- | ---: | ---: | ---: |',
]
for row in resident_rows:
    lines.append(f"| {row['session']} | {row['cell']} | {row['runner']} | "
        f"{row['resident_us_per_image']:.3f} | {row['process_elapsed_ms']:.3f} | "
        f"{row['maximum_rss_bytes'] / 1048576:.2f} |")

lines += [
    '', '## Static FP32 affine AOT', '',
    'Six balanced three-runner orders per session and batch, with 8,192 timed calls per process. '
    'The generated C++17 kernel and direct ONNX Runtime use the same deterministic nonzero buffers. '
    'The timing boundary is resident calls, excluding compilation and model initialization. '
    'This is an experimental generated-kernel comparison. The model has a single MatMul and Add.',
    '',
    '| Session | Batch | Baseline | AOT µs/vector | Baseline µs/vector | Paired AOT/baseline ratio and observed range |',
    '| ---: | ---: | --- | ---: | ---: | --- |',
]
for row in aot_rows:
    lines.append(f"| {row['session']} | {row['batch']} | {row['baseline']} | "
        f"{row['aot_us_per_vector']:.4f} | {row['baseline_us_per_vector']:.4f} | "
        f"{row['ratio_median']:.3f} [{row['ratio_min']:.3f}, {row['ratio_max']:.3f}] |")

lines += [
    '', '## Energy and scope', '',
    'Joules per inference are unavailable. The runner exposed no qualified package counter '
    'and no compatible validated energy-calibration profile. All timing and instruction counts '
    'are published as execution evidence. This campaign covers small CPU inference workloads on one '
    'machine and does not cover training, GPU, LLM inference, MLIR lowering or machine-to-machine replication.',
    '',
    '## Data and reproduction', '',
    '- [Source summary CSV](source.csv)', '- [Resident summary CSV](resident.csv)',
    '- [Resident paired intervals CSV](resident-paired.csv)', '- [AOT summary CSV](aot.csv)', '',
    f'All {verified:,} per-bundle artifact hash entries were independently checked. The full capture '
    'includes the protocol fixed before capture, runner command script, per-sample outputs, toolchain information, '
    'capability probe and the binary manifests.', '',
]
(out / 'BENCHMARK.md').write_text('\n'.join(lines))
