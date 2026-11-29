import copy
import math
import unittest

import package_energy_model as energy


def row(capture, index, utilization, seconds, group):
    return {
        'capture_id': capture, 'session': f'{group}-{index % 3}',
        'family': f'{group}-family-{index % 3}', 'output_parity': True,
        'elapsed_seconds': seconds, 'cpu_seconds': utilization * seconds,
        'predictions': 100, 'package_joules': seconds * math.exp(3 + utilization),
    }


def fixture():
    return {
        'schema': energy.SCHEMA, 'boundary': energy.BOUNDARY,
        'context': {'profile': 'synthetic test fixture'},
        'source': 'hardware_reported_cpu_package', 'provenance': 'synthetic test fixture',
        'reference_relative_uncertainty': 0.02,
        'training': [row(f't{i}', i, 0.5 + 0.5 * (i % 2), 1 + i % 3, 'train')
                     for i in range(12)],
        'validation_pairs': [
            {'shorthand': row(f'l{i}', i, 0.8, 1, 'test'),
             'baseline': row(f'r{i}', i, 0.8, 2, 'test')} for i in range(12)
        ],
    }


class PackageEnergyTest(unittest.TestCase):
    def test_recovers_known_scale_and_resolves_a_large_difference(self):
        ref = fixture()
        model = energy.fit(ref, ref['context'])
        result = energy.estimate(model, ref['validation_pairs'], 'baseline')
        self.assertAlmostEqual(result['shorthand_estimated_joules_per_inference'],
                               math.exp(3.8) / 100)
        self.assertTrue(result['estimated_savings_supported'])

    def test_empirical_envelope_must_exclude_break_even(self):
        ref = fixture()
        model = energy.fit(ref, ref['context'])
        pairs = copy.deepcopy(ref['validation_pairs'])
        pairs[-1]['shorthand']['elapsed_seconds'] = 2
        pairs[-1]['shorthand']['cpu_seconds'] = 1.6
        self.assertFalse(energy.estimate(model, pairs, 'baseline')['estimated_savings_supported'])

    def test_rejects_incompatible_and_out_of_range_data(self):
        ref = fixture()
        with self.assertRaisesRegex(ValueError, 'incompatible'):
            energy.fit(ref, {'profile': 'another CPU'})
        model = energy.fit(ref, ref['context'])
        with self.assertRaisesRegex(ValueError, 'outside'):
            energy.predict(model, row('outlier', 0, 0.7, 4, 'new'))
        with self.assertRaisesRegex(ValueError, 'one second'):
            energy.predict(model, row('short', 0, 0.7, 0.5, 'new'))

    def test_rejects_leakage_bad_quality_and_excessive_ratio_error(self):
        for mutation, error in (
            (lambda r: r['training'][0].update(family='test-family-0'), 'family'),
            (lambda r: r['training'][0].update(output_parity=False), 'parity'),
            (lambda r: r['training'][0].update(package_joules=float('nan')), 'positive'),
            (lambda r: r['validation_pairs'][0]['shorthand'].update(
                package_joules=math.exp(3.8) * 1.12), 'held-out'),
        ):
            ref = fixture()
            if error == 'held-out':
                ref['validation_pairs'][0]['baseline']['package_joules'] *= 0.88
            mutation(ref)
            with self.subTest(error=error), self.assertRaisesRegex(ValueError, error):
                energy.fit(ref, ref['context'])


if __name__ == '__main__':
    unittest.main()
