#!/usr/bin/env python3
"""Replay Green Metrics Tool energy bins against verified workload windows."""
import argparse
import bisect
import csv
import hashlib
import json
import lzma
from pathlib import Path
import re
import uuid
from urllib.request import urlopen

if __package__:
    from .workload import ARMS, LAUNCHES, PREFIX, ROUNDS, phase_name, phases, schedule
else:
    from workload import ARMS, LAUNCHES, PREFIX, ROUNDS, phase_name, phases, schedule

WALL = 'psu_energy_ac_mcp_machine'
PACKAGE = 'cpu_energy_rapl_msr_component'
DOMAINS = {WALL: '[MACHINE]', PACKAGE: 'Package_0'}
REPO = 'https://github.com/amarbanerjee23/ShortHand_Compiler'
SCENARIO = 'experiments/energy/wall_meter/usage_scenario.yml'
MAX_GAP_US = 250_000
CLOCK_MARGIN_US = 2_000
# From the earlier independently replayed native experiment, before this study.
ORACLE = {
    20: ('0938ab60779a31c28455491af58061aa05e6921412fe81ddc730fe73c1800016',
         '2b9f2ffa088240f0fa982fe0bf29908af0f75072ad64968f02afdfab540864ec'),
    500: ('ea44b437d894a70a2f91238da1bc968ab6e36da245eb75f2f90d7c733c85933d',
          '2ffbb8bc0437bd56059a216e0b4a244555c1d8f74293bcb39312261576428b2c'),
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


class Trace:
    """Each nonnegative uJ value belongs to the interval ending at its timestamp."""

    def __init__(self, rows, metric):
        require(metric in DOMAINS, 'unsupported sensor')
        self.ts, self.energy = [], []
        for detail, timestamp, name, value, unit in rows:
            if name != metric:
                continue
            require(detail == DOMAINS[metric] and unit == 'uJ', 'unexpected channel or unit')
            require(type(timestamp) is int and type(value) is int and value >= 0, 'invalid energy row')
            require(not self.ts or timestamp > self.ts[-1], 'out-of-order or duplicate sample')
            self.ts.append(timestamp)
            self.energy.append(value)
        require(len(self.ts) >= 2, 'missing trace')

    def bounds(self, start, end, margin=0, min_full=1):
        require(type(start) is int and type(end) is int and 0 <= margin and
                self.ts[0] <= start-margin < end+margin <= self.ts[-1], 'uncovered window')
        # The first sample lacks a preceding timestamp and can never be used.
        first = bisect.bisect_right(self.ts, start-margin)
        last = bisect.bisect_left(self.ts, end+margin)
        lower = upper = complete = 0
        for i in range(first, last+1):
            left, right = self.ts[i-1], self.ts[i]
            require(right-left <= MAX_GAP_US, 'sensor gap across window')
            upper += self.energy[i]
            if left >= start+margin and right <= end-margin:
                lower += self.energy[i]
                complete += 1
        require(complete >= min_full, 'too few full sensor intervals')
        return lower, upper


def validate_records(records, passes, block, phase):
    require([r['arm'] for r in records] == schedule(passes, block), 'missing, duplicate or reordered arm')
    previous = phase['start']
    for r in records:
        for key in ('passes', 'block', 'launches', 'completed', 'start_us', 'end_us', 'duration_us', 'cpu'):
            require(type(r[key]) is int, f'invalid integer: {key}')
        require((r['passes'], r['block'], r['launches'], r['completed']) ==
                (passes, block, LAUNCHES[passes], 1797 * passes * LAUNCHES[passes]), 'incorrect denominator or block')
        require((r['input_sha256'], r['output_sha256']) == ORACLE[passes], 'input or prediction digest mismatch')
        require(previous <= r['start_us'] < r['end_us'] <= phase['end'], 'window outside named phase or overlapping')
        require(r['duration_us'] > 0 and abs(r['end_us']-r['start_us']-r['duration_us']) <= CLOCK_MARGIN_US,
                'inconsistent clocks')
        previous = r['end_us']


def parse_blocks(meta, logs, expected_revision):
    require(re.fullmatch(r'[0-9a-f]{40}', expected_revision) is not None, 'full expected revision required')
    require(meta['uri'] == REPO and meta['filename'] == SCENARIO and meta['commit_hash'] == expected_revision
            and meta['machine_id'] == 7 and meta['failed'] is False and meta['end_measurement'],
            'wrong or unfinished run, repository, scenario, revision or machine')
    requested = {phase_name(p, b) for p, b in phases()}
    ordered = [p for p in meta['phases'] if p['name'] in requested]
    require([p['name'] for p in ordered] == [phase_name(p, b) for p, b in phases()], 'incomplete phase schedule')
    seen = []
    last_end = meta['start_measurement']
    entries = [x for x in logs['shorthand-lab'] if x['type'] == 'flow_command' and x['phase'] == '[RUNTIME]']
    require(len(entries) == len(ordered), 'incomplete command log')
    for (passes, block), phase in zip(phases(), ordered):
        require(last_end <= phase['start'] < phase['end'] <= meta['end_measurement'], 'overlapping phases')
        matches = [entry for entry in entries if entry['flow'] == phase['name']]
        require(len(matches) == 1, 'missing or duplicate block log')
        lines = matches[0]['stdout'].splitlines()
        require(all(line.startswith(PREFIX) for line in lines), 'unexpected block output')
        records = [json.loads(line[len(PREFIX):]) for line in lines]
        validate_records(records, passes, block, phase)
        seen.extend(records)
        last_end = phase['end']
    require(len({r['cpu'] for r in seen}) == 1, 'CPU affinity changed between arms')
    return seen


def summarize(windows):
    results = []
    for metric in sorted({w['metric'] for w in windows}):
        for passes in LAUNCHES:
            group = {arm: [w for w in windows if (w['metric'], w['passes'], w['arm']) == (metric, passes, arm)]
                     for arm in ARMS}
            sums = {arm: tuple(sum(w[k] for w in items) for k in ('lo_uJ', 'hi_uJ', 'completed'))
                    for arm, items in group.items()}
            sl, su, _ = sums['shorthand']
            al, au, _ = sums['shorthand_repeat']
            control = [sl/au, su/al]
            control_passed = .95 <= control[0] <= control[1] <= 1.05
            for arm in ARMS:
                lo, hi, count = sums[arm]
                ratio = [sl/hi, su/lo] if arm != 'shorthand' else [1., 1.]
                pairs = [[a['lo_uJ']/b['hi_uJ'], a['hi_uJ']/b['lo_uJ']]
                         for a, b in zip(group['shorthand'], group[arm])]
                if arm == 'shorthand':
                    pairs = [[1., 1.]]
                result = 'unresolved'
                if control_passed and arm not in ('shorthand', 'shorthand_repeat'):
                    if all(high < 1 for _, high in pairs):
                        result = 'Shorthand used less in every block'
                    elif all(low > 1 for low, _ in pairs):
                        result = 'Shorthand used more in every block'
                results.append(dict(metric=metric, passes=passes, arm=arm, blocks=ROUNDS, completed=count,
                                    J_per_prediction=[lo/(count*1e6), hi/(count*1e6)],
                                    shorthand_over_arm=ratio, paired_ratio_envelope=[min(p[0] for p in pairs),
                                    max(p[1] for p in pairs)], repeat_control_ratio=control,
                                    repeat_control_within_5_percent=control_passed, within_session_result=result))
    return results


def provider_phase_total(stats, metric, phase, run_id):
    obj = stats['data'][phase]['data'][metric]
    require(obj['type'] == 'TOTAL' and obj['unit'] == 'uJ', 'phase statistic unit or type')
    return obj['data'][DOMAINS[metric]]['data'][run_id]['mean']


def analyze(meta, measurements, logs, stats, revision):
    records = parse_blocks(meta, logs, revision)
    windows, comparisons = [], []
    named = {phase_name(p, b) for p, b in phases()}
    sensors = meta['measurement_config']['configured_metric_providers']
    require(WALL in sensors, 'wall instrument absent')
    for metric in (WALL, PACKAGE):
        if metric not in sensors:
            continue
        trace = Trace(measurements, metric)
        for phase in meta['phases']:
            if phase['name'] in named:
                lo, hi = trace.bounds(phase['start'], phase['end'])
                total = provider_phase_total(stats, metric, phase['name'], meta['id'])
                require(lo <= total <= hi, 'provider phase statistic outside replayed bounds')
                comparisons.append(dict(phase=phase['name'], metric=metric, lo_uJ=lo, total_uJ=total, hi_uJ=hi))
        for record in records:
            lo, hi = trace.bounds(record['start_us'], record['end_us'], margin=CLOCK_MARGIN_US, min_full=10)
            require(lo > 0, 'no positive resolved energy')
            windows.append(dict(**record, metric=metric, lo_uJ=lo, hi_uJ=hi))
    return dict(run_id=meta['id'], revision=revision, machine_id=meta['machine_id'], gmt_hash=meta['gmt_hash'],
                provider_warnings=meta['warnings'], windows=windows, phase_crosschecks=comparisons,
                summary=summarize(windows))


def fetch(run_id, output):
    require(str(uuid.UUID(run_id)) == run_id, 'invalid run ID')
    output.mkdir(parents=True, exist_ok=False)
    hashes = {}
    for name, endpoint in dict(run='v2/run', measurements='v1/measurements/single',
                               logs='v1/logs', stats='v1/phase_stats/single').items():
        with urlopen(f'https://api.green-coding.io/{endpoint}/{run_id}', timeout=120) as resp:
            data = resp.read()
        payload = json.loads(data)
        require(payload['success'] is True, 'provider request failed')
        (output / (name + '.json')).write_bytes(data)
        hashes[name] = hashlib.sha256(data).hexdigest()
    (output / 'sha256.json').write_text(json.dumps(hashes, indent=2) + '\n')


def read_responses(raw):
    expected = json.loads((raw / 'sha256.json').read_text())
    result = {}
    for key in ('run', 'measurements', 'logs', 'stats'):
        data = (raw / (key + '.json')).read_bytes()
        require(hashlib.sha256(data).hexdigest() == expected[key], f'raw response hash mismatch: {key}')
        payload = json.loads(data)
        require(payload['success'] is True, 'unsuccessful response')
        result[key] = payload['data']
    return result, expected


def replay_archive(raw, hashes):
    # Preserve the observations used in the paper without republishing the lab's
    # unrelated processes, networking, environment variables or other users' logs.
    m = raw['run']
    meta = {k: m[k] for k in ('id', 'uri', 'filename', 'commit_hash', 'machine_id', 'failed', 'start_measurement',
                              'end_measurement', 'gmt_hash', 'warnings', 'phases')}
    meta['measurement_config'] = {'configured_metric_providers': {
        k: v for k, v in m['measurement_config']['configured_metric_providers'].items() if k in DOMAINS}}
    specs = m.get('machine_specs', {})
    meta['machine_specs'] = {k: specs[k] for k in ('Hardware Model', 'Hardware Vendor', 'Architecture',
        'Memory Total', 'Operating System', 'Kernel Version', 'Scaling Governor', 'Current Clocksource',
        'Turbo Boost (1=off)', 'RAPL Energy Filtering') if k in specs}
    meta['cpu_model'] = specs.get('Cpu Info')
    meta['containers'] = {name: {k: value for k, value in c.items() if k in ('cpuset', 'cpus', 'mem_limit')}
                          for name, c in m.get('containers', {}).items()}
    reduced = {name: {'data': {metric: entry for metric, entry in phase['data'].items() if metric in DOMAINS}}
               for name, phase in raw['stats']['data'].items() if name in {phase_name(p,b) for p,b in phases()}}
    logs = [entry for entry in raw['logs']['shorthand-lab'] if entry.get('type') == 'flow_command'
            and entry.get('phase') == '[RUNTIME]']
    return dict(source_response_sha256=hashes, run=meta, stats={'data': reduced},
                measurements=[row for row in raw['measurements'] if row[2] in DOMAINS],
                logs={'shorthand-lab': [{k: e[k] for k in ('type', 'phase', 'flow', 'stdout')} for e in logs]})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument('--raw', type=Path, help='folder for the four original provider responses')
    source.add_argument('--archive', type=Path, help='retained compressed replay evidence')
    parser.add_argument('--fetch', metavar='PUBLIC_RUN_UUID')
    parser.add_argument('--revision', required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    if args.fetch:
        if args.raw is None:
            parser.error('--fetch needs --raw')
        fetch(args.fetch, args.raw)
    if args.raw:
        raw, hashes = read_responses(args.raw)
        if args.fetch:
            require(raw['run']['id'] == args.fetch, 'API returned a different run')
        data = replay_archive(raw, hashes)
    else:
        data = json.loads(lzma.decompress(args.archive.read_bytes()))
    result = analyze(data['run'], data['measurements'], data['logs'], data['stats'], args.revision)
    args.output.mkdir(parents=True, exist_ok=False)
    if args.raw:
        evidence = json.dumps(data, sort_keys=True, separators=(',', ':')).encode()
        (args.output / 'evidence.json.xz').write_bytes(lzma.compress(evidence))
    (args.output / 'report.json').write_text(json.dumps(result, indent=2) + '\n')
    with (args.output / 'windows.csv').open('w', newline='') as handle:
        writer = csv.DictWriter(handle, fieldnames=result['windows'][0], lineterminator='\n')
        writer.writeheader()
        writer.writerows(result['windows'])


if __name__ == '__main__':
    main()
