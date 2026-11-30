import collections
import json
from pathlib import Path
import tempfile
import unittest

from battery_crossover import discover, gauge_joules, sample, schedule, summarize


def trace(energies=(8000, 7950, 7899)):
    return [dict(status='Discharging', capacity_pct=50, energy_uwh=energy,
                 monotonic_seconds=i * 2) for i, energy in enumerate(energies)]


class BatteryCrossoverTests(unittest.TestCase):
    def test_reads_present_battery_and_rejects_online_adapter(self):
        with tempfile.TemporaryDirectory() as name:
            root = Path(name)
            with self.assertRaisesRegex(ValueError, 'requires exactly one'):
                discover(root)
            battery = root / 'BAT0'
            battery.mkdir()
            for key, value in dict(type='Battery', present=1, status='Discharging',
                                   capacity=50, energy_now=8000).items():
                (battery / key).write_text(str(value))
            self.assertEqual(discover(root), battery)
            self.assertEqual(sample(battery)['energy_uwh'], 8000)
            adapter = root / 'AC'
            adapter.mkdir()
            (adapter / 'type').write_text('Mains')
            (adapter / 'online').write_text('1')
            with self.assertRaisesRegex(ValueError, 'external power'):
                sample(battery)

    def test_energy_units_and_resolution_floor(self):
        self.assertAlmostEqual(gauge_joules(trace(), 10, 4), 101 * 0.0036)
        with self.assertRaisesRegex(ValueError, 'below ten'):
            gauge_joules(trace(), 11, 4)

    def test_rejects_recalibration_gaps_and_charge_state_changes(self):
        with self.assertRaisesRegex(ValueError, 'upward'):
            gauge_joules(trace((8000, 8100, 7000)), 10, 4)
        for field, value, error in (
            ('monotonic_seconds', 10, 'missing'),
            ('status', 'Charging', 'invalid'),
            ('capacity_pct', 20, 'invalid'),
        ):
            readings = trace()
            readings[1][field] = value
            with self.subTest(error=error), self.assertRaisesRegex(ValueError, error):
                gauge_joules(readings, 10, 4)

    def test_a_a_budget_prevents_a_savings_claim(self):
        with tempfile.TemporaryDirectory() as name:
            root = Path(name)
            fixture = root / 'passes-20' / 'fixture'
            fixture.mkdir(parents=True)
            (fixture / 'expected.json').write_text(json.dumps(
                dict(predictions=[2], checksum=2, completed=1)))
            manifest = dict(cells=[dict(passes=20, windows=[])], mode='battery',
                            blocks=4, jobs=1, spacing_seconds=4,
                            deadline_seconds=1, gauge_step_uwh=1)
            for index, (control, order) in enumerate(schedule(4, 20)):
                windows = {}
                for side in order:
                    target = fixture.parent / f'{index:02}-{side}'
                    target.mkdir()
                    (target / '00000.stdout').write_text('2 2\n')
                    drop = 110 if side == 'baseline' else 100
                    windows[side] = dict(responses_seconds=[0.1], dispatch_lag_seconds=[0.0],
                                         wall_seconds=4, readings=trace((8000, 7950, 8000 - drop)))
                manifest['cells'][0]['windows'].append(dict(control=control, order=order, windows=windows))
            result = summarize(root, manifest)['cells'][0]
            self.assertEqual(result['outcome'], 'inconclusive')
            self.assertAlmostEqual(result['gauge_joules_per_inference']['shorthand'], 0.36)

    def test_schedule_balances_both_orders_in_control_and_comparison(self):
        plan = schedule(6, 100)
        self.assertEqual(plan, schedule(6, 100))
        self.assertEqual(sorted(collections.Counter(plan).values()), [3, 3, 3, 3])


if __name__ == '__main__':
    unittest.main()
