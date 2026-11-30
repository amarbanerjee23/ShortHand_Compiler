import itertools
import json
import unittest
from pathlib import Path
from analyze import (CLOCK_MARGIN_US, DOMAINS, ORACLE, REPO, SCENARIO, WALL, Trace,
                     analyze, parse_blocks, validate_records)
from workload import ARMS, LAUNCHES, PREFIX, ROUNDS, phase_name, phases, schedule

REV = 'a' * 40


def samples(times, values, metric=WALL):
    return [[DOMAINS[metric], t, metric, e, 'uJ'] for t, e in zip(times, values)]


def protocol():
    t = 100_000
    names, logs, stats, rows = [], [], {}, []
    for p, b in phases():
        phase = {'name': phase_name(p, b), 'start': t, 'end': t+7*2_000_000}
        names.append(phase)
        records = []
        for arm in schedule(p, b):
            n = LAUNCHES[p]
            rec = dict(arm=arm, passes=p, block=b, launches=n, completed=1797*p*n,
                       input_sha256=ORACLE[p][0], output_sha256=ORACLE[p][1],
                       cpu=2, start_us=t+150_000, end_us=t+1_850_000, duration_us=1_700_000)
            records.append(PREFIX + json.dumps(rec))
            t += 2_000_000
        logs.append(dict(type='flow_command', phase='[RUNTIME]', flow=phase['name'], stdout='\n'.join(records)))
        stats[phase['name']] = {'data': {WALL: {'type': 'TOTAL', 'unit': 'uJ',
            'data': {'[MACHINE]': {'data': {'test-run': {'mean': 140*200_000}}}}}}}
        t += 100_000
    times = range(0, t+100_000, 100_000)
    rows = samples(times, [200_000]*len(times))
    meta = dict(id='test-run', uri=REPO, filename=SCENARIO, failed=False, commit_hash=REV, machine_id=7,
                start_measurement=0, end_measurement=t, phases=names, warnings=0, gmt_hash='b'*40,
                measurement_config={'configured_metric_providers': {WALL: {'sampling_rate': 99}}})
    return meta, rows, {'shorthand-lab': logs}, {'data': stats}


class MeterTest(unittest.TestCase):
    def test_exact_edges_and_discard_first(self):
        t = Trace(samples([0, 10, 20, 30], [9999, 1, 2, 4]), WALL)
        self.assertEqual(t.bounds(10, 20), (2, 2))
        self.assertEqual(t.bounds(0, 30), (7, 7))
        self.assertEqual(t.bounds(5, 25), (2, 7))
        self.assertEqual(t.bounds(9, 21, margin=1), (2, 7))

    def test_encloses_all_sub_bin_allocations(self):
        # Enumerate all nonnegative integer splits of each 2-unit bin into two ticks.
        for values in itertools.product(range(3), repeat=3):
            trace = Trace(samples([0, 2, 4, 6], [100, *values]), WALL)
            for start, end in itertools.combinations(range(7), 2):
                lo, hi = trace.bounds(start, end, min_full=0)
                truths = []
                for splits in itertools.product(*(range(e+1) for e in values)):
                    ticks = [v for e, s in zip(values, splits) for v in (s, e-s)]
                    truths.append(sum(ticks[start:end]))
                # Both extrema are attainable unless both edges lie strictly within one bin.
                self.assertTrue(all(lo <= total <= hi for total in truths))
                self.assertEqual((min(truths), max(truths)), (lo, hi))

    def test_refuses_gap_uncovered_or_too_short_window(self):
        t = Trace(samples([0, 100_000, 500_000], [0, 20, 30]), WALL)
        for args in [(0, 500_000), (-1, 100_000), (10, 50), (0, 100_000, CLOCK_MARGIN_US)]:
            with self.subTest(args=args), self.assertRaises(ValueError):
                t.bounds(*args)

    def test_bad_or_estimated_trace(self):
        valid = samples([0, 10, 20], [0, 10, 10])
        for i, replacement in [(0,'other socket'), (1,10), (2,'psu_energy_ac_xgboost_machine'),
                               (3,-1), (3,float('nan')), (3,True), (4,'mJ')]:
            rows = [r.copy() for r in valid]
            rows[-1][i] = replacement
            with self.subTest(i=i, v=replacement):
                if i == 2:
                    with self.assertRaises(ValueError):
                        Trace(rows, replacement)
                else:
                    with self.assertRaises(ValueError):
                        Trace(rows, WALL)

    def test_mirrored_schedule_and_scenario(self):
        yml = Path(__file__).with_name('usage_scenario.yml').read_text()
        actual = [line.strip().removeprefix('- name: ') for line in yml.splitlines() if line.startswith('  - name:')]
        self.assertEqual(actual, [phase_name(p, b) for p, b in phases()])
        for p in LAUNCHES:
            for b in range(0, ROUNDS, 2):
                self.assertEqual(schedule(p,b), schedule(p,b+1)[::-1])
                self.assertEqual(sorted(schedule(p,b)), sorted(ARMS))

    def test_complete_replay_and_no_false_result(self):
        meta, rows, logs, stats = protocol()
        result = analyze(meta, rows, logs, stats, REV)
        self.assertEqual(len(result['windows']), 84)
        self.assertEqual(len(result['phase_crosschecks']), 12)
        self.assertTrue(all(r['within_session_result'] == 'unresolved' for r in result['summary']))
        for w in result['windows']:
            self.assertLessEqual(w['lo_uJ'], 2*w['duration_us'])
            self.assertGreaterEqual(w['hi_uJ'], 2*w['duration_us'])
        stats['data'][meta['phases'][0]['name']]['data'][WALL]['unit'] = 'J'
        with self.assertRaises(ValueError):
            analyze(meta, rows, logs, stats, REV)

    def test_corrupt_denominator_clock_or_digest_fails(self):
        meta, _, logs, _ = protocol()
        phase = meta['phases'][0]
        records = [json.loads(s[len(PREFIX):]) for s in logs['shorthand-lab'][0]['stdout'].splitlines()]
        for key, bad in [('completed', 1), ('launches', 1), ('output_sha256', '0'*64),
                         ('duration_us', 1), ('start_us', 0), ('end_us', phase['end']+1)]:
            edited = [r.copy() for r in records]
            edited[0][key] = bad
            with self.subTest(key=key), self.assertRaises(ValueError):
                validate_records(edited, 20, 0, phase)

    def test_revision_and_duplicate_blocks_fail(self):
        meta, _, logs, _ = protocol()
        with self.assertRaises(ValueError):
            parse_blocks(meta, logs, 'b'*40)
        logs['shorthand-lab'][2] = logs['shorthand-lab'][0]
        with self.assertRaises(ValueError):
            parse_blocks(meta, logs, REV)


if __name__ == '__main__':
    unittest.main()
