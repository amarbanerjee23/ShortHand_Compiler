#!/usr/bin/env python3
"""Compare equal fresh-process inference workloads using a Linux battery gauge."""

import argparse
import datetime
import math
import os
from pathlib import Path
import platform
import random
import statistics
import subprocess
import sys
import threading
import time

import campaign
from source_workload import prepare

HERE = Path(__file__).resolve().parent
POWER_SUPPLY = Path('/sys/class/power_supply')
SCHEMA = 'shorthand.battery_crossover.v1'
SIDES = ('shorthand', 'baseline')
UWH_TO_J = 0.0036
SEED = 135
POLL_SECONDS = 2
CHARGE_BAND = (30, 80)


def supplies(root=POWER_SUPPLY):
    return [p for p in sorted(root.glob('*')) if (p / 'type').is_file()]


def discover(root=POWER_SUPPLY):
    batteries = [p for p in supplies(root) if (p / 'type').read_text().strip() == 'Battery'
                 and ((p / 'present').read_text().strip() != '0'
                      if (p / 'present').is_file() else True)]
    if len(batteries) != 1 or not (batteries[0] / 'energy_now').is_file():
        raise ValueError('requires exactly one present battery exposing energy_now in µWh')
    return batteries[0]


def sample(path):
    for supply in supplies(path.parent):
        online = supply / 'online'
        if online.is_file() and online.read_text().strip() != '0':
            raise ValueError('an external power supply is online')
    state = (path / 'status').read_text().strip()
    charge = int((path / 'capacity').read_text())
    energy = int((path / 'energy_now').read_text())
    if state != 'Discharging' or not CHARGE_BAND[0] <= charge <= CHARGE_BAND[1] or energy <= 0:
        raise ValueError('battery must be discharging within the declared 30–80% charge band')
    return dict(monotonic_seconds=time.monotonic(), energy_uwh=energy, capacity_pct=charge,
                status=state)


def measure_window(command, input_path, fixture, folder, jobs, spacing, deadline, battery):
    readings, errors = [], []
    stop = threading.Event()

    def collect():
        while not stop.wait(POLL_SECONDS):
            try:
                readings.append(sample(battery))
            except (OSError, ValueError) as exc:
                errors.append(str(exc))
                return

    folder.mkdir()
    if battery:
        readings.append(sample(battery))
    start = time.monotonic()
    observer = threading.Thread(target=collect) if battery else None
    if observer:
        observer.start()
    offsets, arrivals = [], []
    try:
        for job in range(jobs):
            due = start + job * spacing
            time.sleep(max(0, due - time.monotonic()))
            arrivals.append(time.monotonic() - due)
            remaining = due + deadline - time.monotonic()
            if remaining <= 0 or errors:
                raise ValueError('missed request deadline or lost battery telemetry')
            stdout = folder / f'{job:05}.stdout'
            with input_path.open('rb') as inp, stdout.open('wb') as out, (
                    folder / f'{job:05}.stderr').open('wb') as err:
                subprocess.run(command, stdin=inp, stdout=out, stderr=err,
                               env=dict(os.environ, **campaign.ENV), timeout=remaining, check=True)
            offsets.append(time.monotonic() - due)
            if offsets[-1] > deadline:
                raise ValueError('missed request deadline')
            campaign.check_output(stdout, fixture)
        time.sleep(max(0, start + jobs * spacing - time.monotonic()))
    finally:
        stop.set()
        if observer:
            observer.join()
    end = time.monotonic()
    if battery:
        readings.append(sample(battery))
    if errors:
        raise ValueError(errors[0])
    if end - start > jobs * spacing + 0.05:
        raise ValueError('fixed observation window overran by more than 50 ms')
    return dict(responses_seconds=offsets, dispatch_lag_seconds=arrivals,
                wall_seconds=end - start, readings=readings)


def schedule(blocks, passes):
    rng = random.Random(SEED + passes)
    orders = []
    for control in (True, False):
        orders.extend([(control, SIDES), (control, SIDES[::-1])] * (blocks // 2))
    rng.shuffle(orders)
    return orders


def gauge_joules(readings, step, duration):
    readings_ok = (len(readings) >= 3 and all(
        row['status'] == 'Discharging' and CHARGE_BAND[0] <= row['capacity_pct'] <= CHARGE_BAND[1]
        and type(row['energy_uwh']) is int and row['energy_uwh'] > 0
        and math.isfinite(row['monotonic_seconds']) for row in readings))
    if not readings_ok:
        raise ValueError('invalid battery observations')
    for left, right in zip(readings, readings[1:]):
        gap = right['monotonic_seconds'] - left['monotonic_seconds']
        if not 0 < gap <= POLL_SECONDS * 2:
            raise ValueError('battery trace has a missing or out-of-order sample')
        if right['energy_uwh'] > left['energy_uwh']:
            raise ValueError('battery counter moved upward during discharge')
    elapsed = readings[-1]['monotonic_seconds'] - readings[0]['monotonic_seconds']
    if not 0 <= elapsed - duration <= 0.1:
        raise ValueError('battery endpoints do not bound the observation window closely')
    drop = readings[0]['energy_uwh'] - readings[-1]['energy_uwh']
    if drop < 10 * step:
        raise ValueError('battery discharge is below ten declared gauge steps')
    return drop * UWH_TO_J


def summarize(root, manifest):
    result = []
    for cell in manifest['cells']:
        counts = cell['passes']
        folder = root / f'passes-{counts}'
        expected = campaign.load(folder / 'fixture/expected.json')
        aa, ab = [], []
        latency = {side: [] for side in SIDES}
        plan = schedule(manifest['blocks'], counts)
        if len(cell['windows']) != len(plan):
            raise ValueError('incomplete acquisition')
        predictions = manifest['jobs'] * expected['completed']
        for index, ((control, order), pair) in enumerate(zip(plan, cell['windows'])):
            if pair['control'] is not control or tuple(pair['order']) != order:
                raise ValueError('unexpected window order')
            energies = {}
            for side in order:
                window = pair['windows'][side]
                responses = window['responses_seconds']
                lags = window['dispatch_lag_seconds']
                duration = manifest['jobs'] * manifest['spacing_seconds']
                if (len(responses) != manifest['jobs'] or len(lags) != manifest['jobs']
                        or not duration <= window['wall_seconds'] <= duration + 0.05
                        or any(not 0 <= lag <= response <= manifest['deadline_seconds']
                               for lag, response in zip(lags, responses))):
                    raise ValueError('invalid timing or request count')
                for job in range(manifest['jobs']):
                    campaign.check_output(folder / f'{index:02}-{side}/{job:05}.stdout', expected)
                if not control:
                    latency[side].extend(responses)
                if manifest['mode'] == 'battery':
                    energies[side] = gauge_joules(window['readings'], manifest['gauge_step_uwh'],
                                                 window['wall_seconds']) / predictions
                elif window['readings']:
                    raise ValueError('timing-only windows must have no readings')
            if energies:
                (aa if control else ab).append(energies)
        row = dict(passes=counts, predictions_per_window=predictions,
                   response_median_seconds={side: statistics.median(latency[side]) for side in SIDES},
                   energy_status='unavailable', gauge_joules_per_inference=None,
                   paired_difference_j_per_inference=None)
        if ab:
            floor = max(abs(p['shorthand'] - p['baseline']) for p in aa)
            quantization = 4 * manifest['gauge_step_uwh'] * UWH_TO_J / predictions
            comparison = campaign.energy_statistics.compare(
                [p['shorthand'] for p in ab], [p['baseline'] for p in ab])
            difference = comparison['native_mean'] - comparison['python_mean']
            low, high = comparison['paired_bootstrap_95_percent_interval']
            # Widen the percentage interval by the observed A/A and endpoint budget.
            # Divide by the lowest paired baseline to avoid understating the budget.
            margin = 100 * (floor + quantization) / min(p['baseline'] for p in ab)
            row.update(energy_status='battery_gauge_reported',
                       gauge_joules_per_inference={side: statistics.mean(p[side] for p in ab)
                                                  for side in SIDES},
                       paired_difference_j_per_inference=difference,
                       aa_max_absolute_j_per_inference=floor,
                       endpoint_budget_j_per_inference=quantization,
                       paired_bootstrap_95_percent_reduction_interval=[low, high],
                       resolution_adjusted_reduction_interval=[low - margin, high + margin],
                       outcome=('shorthand_lower' if low > margin else
                                'baseline_lower' if high < -margin else 'inconclusive'))
        result.append(row)
    return dict(schema=SCHEMA, mode=manifest['mode'], cells=result,
                boundary='battery_gauge_reported_device_discharge' if manifest['mode'] == 'battery' else None,
                publication_claim_authorized=False)


def run(args):
    battery = None if args.timing_only else discover()
    if battery:
        sample(battery)
        if not args.gauge_step_uwh or args.jobs * args.spacing < 10:
            raise ValueError('battery capture needs a declared gauge step and at least 10 s/window')
    root = args.output.resolve()
    root.mkdir(parents=True, exist_ok=False)
    commands = {'shorthand': [str(args.shorthand.resolve(strict=True))]}
    baseline = args.baseline.resolve(strict=True) if args.baseline else None
    command_files = [Path(commands['shorthand'][0]), baseline or HERE / 'source_workload.py']
    pinned = {str(path): campaign.sha(path) for path in command_files}
    manifest = dict(schema=SCHEMA, mode='battery' if battery else 'timing_only',
                    platform=platform.platform(), affinity=sorted(os.sched_getaffinity(0)),
                    capture_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                    battery_sysfs_path=str(battery) if battery else None,
                    charge_band=CHARGE_BAND, gauge_step_uwh=args.gauge_step_uwh,
                    blocks=args.blocks, jobs=args.jobs, spacing_seconds=args.spacing,
                    deadline_seconds=args.deadline, implementation_sha256=pinned, cells=[])
    plan = dict(manifest)
    plan['cells'] = [{'passes': passes, 'order': schedule(args.blocks, passes)}
                     for passes in args.passes]
    campaign.write(root / 'plan.json', plan)
    plan_digest = campaign.sha(root / 'plan.json')
    try:
        for passes in args.passes:
            folder = root / f'passes-{passes}'
            fixture = folder / 'fixture'
            prepare(fixture, passes)
            expected = campaign.load(fixture / 'expected.json')
            commands['baseline'] = ([str(baseline)] if baseline else
                [sys.executable, str(HERE / 'source_workload.py'), '--model',
                 str(fixture / 'model.json'), '--baseline', 'numpy'])
            cell = dict(passes=passes, commands=dict(commands), windows=[])
            for index, (control, order) in enumerate(schedule(args.blocks, passes)):
                pair = dict(control=control, order=order, windows={})
                for side in order:
                    command = commands['shorthand' if control else side]
                    pair['windows'][side] = measure_window(command, fixture / 'input.txt', expected,
                        folder / f'{index:02}-{side}', args.jobs, args.spacing, args.deadline, battery)
                cell['windows'].append(pair)
            manifest['cells'].append(cell)
        if campaign.sha(root / 'plan.json') != plan_digest:
            raise ValueError('capture plan changed during execution')
        if any(campaign.sha(path) != digest for path, digest in pinned.items()):
            raise ValueError('implementation changed during capture')
        manifest['artifacts_sha256'] = {str(p.relative_to(root)): campaign.sha(p)
                                       for p in sorted(root.rglob('*')) if p.is_file()}
        manifest['plan_sha256'] = plan_digest
        report = summarize(root, manifest)
        campaign.write(root / 'manifest.json', manifest)
        campaign.write(root / 'report.json', report)
        print(f"manifest_sha256={campaign.sha(root / 'manifest.json')}")
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        campaign.write(root / 'failure.json', dict(error=str(exc), completed_cells=manifest['cells']))
        raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='action', required=True)
    sub.add_parser('probe')
    capture = sub.add_parser('run')
    capture.add_argument('--shorthand', type=Path, required=True)
    capture.add_argument('--baseline', type=Path, help='compatible native control; default NumPy')
    capture.add_argument('--output', type=Path, required=True)
    capture.add_argument('--passes', type=int, nargs='+', default=[20, 100, 500])
    capture.add_argument('--blocks', type=int, default=6, help='pairs each for A/A and A/B')
    capture.add_argument('--jobs', type=int, default=30)
    capture.add_argument('--spacing', type=float, default=1.0)
    capture.add_argument('--deadline', type=float, default=0.9)
    capture.add_argument('--gauge-step-uwh', type=int)
    capture.add_argument('--timing-only', action='store_true')
    replay = sub.add_parser('replay')
    replay.add_argument('bundle', type=Path)
    replay.add_argument('--manifest-sha256', required=True)
    args = parser.parse_args()
    try:
        if args.action == 'probe':
            path = discover()
            print(path, sample(path))
        elif args.action == 'replay':
            path = args.bundle / 'manifest.json'
            if campaign.sha(path) != args.manifest_sha256:
                raise ValueError('manifest digest mismatch')
            manifest = campaign.load(path)
            if manifest['schema'] != SCHEMA or manifest['mode'] not in ('battery', 'timing_only'):
                raise ValueError('unsupported benchmark manifest')
            campaign.verify_files(args.bundle, manifest['artifacts_sha256'])
            plan_path = args.bundle / 'plan.json'
            plan = campaign.load(plan_path)
            if (campaign.sha(plan_path) != manifest['plan_sha256']
                    or any(value != manifest[key] for key, value in plan.items() if key != 'cells')
                    or [c['passes'] for c in plan['cells']] != [c['passes'] for c in manifest['cells']]):
                raise ValueError('manifest is inconsistent with the capture plan')
            if summarize(args.bundle, manifest) != campaign.load(args.bundle / 'report.json'):
                raise ValueError('report does not match the raw observations')
            print('verified battery benchmark bundle')
        else:
            if (args.blocks not in range(4, 21, 2) or not 1 <= args.jobs <= 600
                    or not 0 < args.deadline < args.spacing <= 60
                    or len(set(args.passes)) != len(args.passes)
                    or any(not 1 <= passes <= 10000 for passes in args.passes)
                    or (args.gauge_step_uwh is not None and args.gauge_step_uwh <= 0)):
                parser.error('invalid schedule or gauge step')
            run(args)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(2, f'{exc}\n')


if __name__ == '__main__':
    main()
