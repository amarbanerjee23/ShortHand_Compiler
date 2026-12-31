#!/usr/bin/env python3
import copy
import json
import pathlib
import tempfile
import unittest
from unittest.mock import Mock, patch
import generated_infer_evidence as evidence


def sample(batch=1, runner='head'):
    return dict(schema='shorthand.generated_infer.sample.v2', success=True, batch=batch,
                threads=1, iterations=8, warmups=8, completed_calls=16,
                completed_vectors=16*batch, block_elapsed_ms=[1.0, 1.1], cold_session_ms=2.0,
                instrumented=False, configuration=evidence.configuration(runner),
                last_runtime_telemetry=dict(ai_runtime_telemetry=dict(execution_evidence=dict(
                    hit=True, preparations=1, route_cache_hit=True, hardware_probes=1,
                    preallocated_output=True))))


def profile(batch=1):
    result = sample(batch)
    visits = {p: 1 for p in evidence.PHASES}
    visits.update(registration=3, facade_lock=4, session_prepare=0, entry_residual=0)
    phases = {p: 10 if visits[p] else 0 for p in evidence.PHASES}
    result.update(instrumented=True, iterations=32, completed_calls=64, completed_vectors=64*batch,
                  clock_pair_median_ns=20,
                  phase_samples=[dict(total_ns=sum(phases.values()), clock_reads=40,
                                      phases=phases.copy(), visits=visits.copy()) for _ in range(64)])
    return result


class GeneratedEvidenceTest(unittest.TestCase):
    def bundle(self, out):
        runners = ['head', 'direct', 'direct_all']
        manifest = dict(schema='shorthand.generated_infer.bundle.v2', runners=runners,
                        configurations={r: evidence.configuration(r) for r in runners},
                        latency_claim_authorized=False, energy_claim_authorized=False,
                        rounds=1, iterations=8, blocks=2, workload='test fixture', observations=[], profiles=[], hashes={})
        for batch in (1, 16, 32):
            for runner in manifest['runners']:
                for block in range(2):
                    name = f'b{batch}-{runner}-{block}.json'
                    evidence.write(out / name, sample(batch, runner))
                    manifest['hashes'][name] = evidence.sha(out / name)
                    manifest['observations'].append(dict(cell=f'b{batch}-t1', runner=runner, path=name))
            name = f'profile-{batch}.json'
            evidence.write(out / name, profile(batch))
            manifest['hashes'][name] = evidence.sha(out / name)
            manifest['profiles'].append(dict(cell=f'b{batch}-t1', path=name))
        return manifest

    def replay(self, out, manifest):
        evidence.write(out / 'manifest.json', manifest)
        return evidence.replay(out, evidence.sha(out / 'manifest.json'))

    def observer_bundle(self, out):
        manifest = self.bundle(out)
        manifest['runners'].insert(1, 'base')
        manifest['configurations']['base'] = evidence.configuration('base')
        manifest['observer_observations'] = []
        for batch in (1, 16, 32):
            for block in range(2):
                name = f'b{batch}-base-{block}.json'
                evidence.write(out / name, sample(batch, 'base'))
                manifest['hashes'][name] = evidence.sha(out / name)
                manifest['observations'].append(dict(cell=f'b{batch}-t1', runner='base', path=name))
            for index, runner in enumerate(['head', 'base', 'base', 'head']):
                name = f'observed-b{batch}-{index}-{runner}.json'
                row = sample(batch, runner)
                row['observation_mode'] = 'every_call'
                if runner == 'base': row['block_elapsed_ms'] = [2.0, 2.2]
                evidence.write(out / name, row)
                manifest['hashes'][name] = evidence.sha(out / name)
                manifest['observer_observations'].append(dict(cell=f'b{batch}-t1', runner=runner, sequence=index, path=name))
        return manifest

    def test_observers_are_separate_replayable_controls(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp); manifest = self.observer_bundle(out)
            report = self.replay(out, manifest)
            self.assertEqual(len(report['observer_rows']), 3)
            self.assertTrue(all(r['head_base_ratio'] == 0.5 for r in report['observer_rows']))
            self.assertTrue(all(r['head_base_ratio'] == 1.0 for r in report['rows']))
            self.assertFalse(report['energy_claim_authorized'])
            self.assertIn('JSON consumed on every inference', (out / 'GENERATED.md').read_text())

    def test_rejects_missing_duplicate_unhashed_and_wrong_order_observers(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp); manifest = self.observer_bundle(out)
            broken = copy.deepcopy(manifest); broken['observer_observations'].pop()
            with self.assertRaises(ValueError): self.replay(out, broken)
            for key, value in [('path', 'missing'), ('path', manifest['observations'][0]['path']),
                               ('sequence', True), ('sequence', 9), ('runner', 'direct'), ('cell', 'b16-t4')]:
                broken = copy.deepcopy(manifest); broken['observer_observations'][0][key] = value
                with self.subTest(key=key, value=value), self.assertRaises(ValueError): self.replay(out, broken)
            broken = copy.deepcopy(manifest); broken['observer_observations'][1] = broken['observer_observations'][0]
            with self.assertRaises(ValueError): self.replay(out, broken)
            for mode in (None, 'last_call_after_timing'):
                path = out / manifest['observer_observations'][0]['path']
                row = sample(); row['observation_mode'] = mode
                evidence.write(path, row)
                manifest['hashes'][path.name] = evidence.sha(path)
                with self.subTest(mode=mode), self.assertRaisesRegex(ValueError, 'observation boundary'):
                    self.replay(out, manifest)

    def test_rejects_incomplete_or_nonfinite_observations(self):
        evidence.validate_sample(sample(), 1, 8, 2)
        for field, value in [('success', False), ('completed_calls', 15), ('completed_vectors', 15),
                             ('threads', 2), ('block_elapsed_ms', [0, 1]),
                             ('block_elapsed_ms', [float('nan'), 1]), ('block_elapsed_ms', [1]),
                             ('cold_session_ms', float('inf'))]:
            corrupt = sample()
            corrupt[field] = value
            with self.assertRaises(ValueError):
                evidence.validate_sample(corrupt, 1, 8, 2)

    def test_counts_reject_boolean_float_and_missing_fields(self):
        for field in ('batch', 'threads', 'iterations', 'warmups', 'completed_calls', 'completed_vectors'):
            for value in (True, None, float(sample()[field]), str(sample()[field]), -1, 0):
                with self.subTest(field=field, value=value):
                    corrupt = sample(); corrupt[field] = value
                    with self.assertRaises(ValueError): evidence.validate_sample(corrupt, 1, 8, 2)

    def test_malformed_and_nonfinite_time_series(self):
        for value in (None, True, '1', [], [True, 1], [-1, 1], [float('inf'), 1]):
            corrupt = sample(); corrupt['block_elapsed_ms'] = value
            with self.subTest(value=value), self.assertRaises(ValueError):
                evidence.validate_sample(corrupt, 1, 8, 2)
        for value in (True, None, 0, -1, '1', float('nan')):
            corrupt = sample(); corrupt['cold_session_ms'] = value
            with self.subTest(cold=value), self.assertRaises(ValueError):
                evidence.validate_sample(corrupt, 1, 8, 2)
        with self.assertRaises(ValueError): evidence.validate_sample([], 1, 8, 2)

    def test_process_failure_stops_meter_and_cannot_emit_success(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp); meter = Mock(boundary='cpu package')
            meter.stop.return_value = (5.0, 3)
            with patch.object(evidence, 'ComponentEnergySampler', return_value=meter), \
                    patch.object(evidence, 'command', side_effect=ValueError('child failed')):
                with self.assertRaisesRegex(ValueError, 'child failed'):
                    evidence.sample_run(['test'], out, 'run', 1, 8, 2, energy=True)
            meter.stop.assert_called_once()
            self.assertFalse((out / 'run.energy.json').exists())

    def test_energy_denominator_includes_cold_and_warmup_calls(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp); evidence.write(out / 'run.stdout', sample(16))
            meter = Mock(boundary='cpu package'); meter.stop.return_value = (5.0, 3)
            with patch.object(evidence, 'ComponentEnergySampler', return_value=meter), \
                    patch.object(evidence, 'command', return_value=2.0):
                evidence.sample_run(['test'], out, 'run', 16, 8, 2, energy=True)
            result = json.loads((out / 'run.energy.json').read_text())
            self.assertEqual(result['completed_verified_vectors'], 25 * 16)
            self.assertEqual(result['joules_per_verified_vector'], 5 / 400)
            self.assertEqual(result['average_component_watts'], 2.5)
            self.assertFalse(result['claim_authorized'])
            self.assertFalse(result['physical_system_energy_measured'])

    def test_invalid_meter_values_remain_unavailable(self):
        for joules in (0, -1, True, float('nan'), float('inf')):
            with self.subTest(joules=joules), tempfile.TemporaryDirectory() as tmp:
                out = pathlib.Path(tmp); evidence.write(out / 'run.stdout', sample())
                meter = Mock(boundary='cpu package'); meter.stop.return_value = (joules, 3)
                with patch.object(evidence, 'ComponentEnergySampler', return_value=meter), \
                        patch.object(evidence, 'command', return_value=2.0):
                    evidence.sample_run(['test'], out, 'run', 1, 8, 2, energy=True)
                result = json.loads((out / 'run.energy.json').read_text())
                self.assertFalse(result['available'])
                self.assertIsNone(result['hardware_measured_joules'])
                self.assertIsNone(result['average_component_watts'])

    def test_meter_read_failure_is_explicit(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp); evidence.write(out / 'run.stdout', sample())
            meter = Mock(boundary='cpu package'); meter.stop.side_effect = OSError('counter disappeared')
            with patch.object(evidence, 'ComponentEnergySampler', return_value=meter), \
                    patch.object(evidence, 'command', return_value=2.0):
                evidence.sample_run(['test'], out, 'run', 1, 8, 2, energy=True)
            result = json.loads((out / 'run.energy.json').read_text())
            self.assertFalse(result['available'])
            self.assertIn('counter disappeared', result['reason'])

    def test_replay_rejects_wrong_digest_and_invalid_protocol(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp); manifest = self.bundle(out)
            self.replay(out, manifest)
            with self.assertRaisesRegex(ValueError, 'manifest hash mismatch'):
                evidence.replay(out, '0' * 64)
            for key, value in [('runners', ['head', 'head', 'direct']), ('runners', ['head']),
                               ('rounds', 0), ('rounds', True), ('blocks', 21), ('iterations', 0),
                               ('latency_claim_authorized', True), ('energy_claim_authorized', True)]:
                corrupt = copy.deepcopy(manifest); corrupt[key] = value
                with self.subTest(key=key, value=value), self.assertRaises(ValueError): self.replay(out, corrupt)

    def test_replay_rejects_unknown_duplicate_and_unhashed_observations(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp); manifest = self.bundle(out)
            for field, value in [('cell', 'b16-t2'), ('runner', 'unknown'), ('path', 'missing.json'), ('path', [])]:
                corrupt = copy.deepcopy(manifest); corrupt['observations'][0][field] = value
                with self.subTest(field=field), self.assertRaises(ValueError): self.replay(out, corrupt)
            corrupt = copy.deepcopy(manifest); corrupt['observations'][1] = corrupt['observations'][0]
            with self.assertRaises(ValueError): self.replay(out, corrupt)
            corrupt = copy.deepcopy(manifest); corrupt['observations'].append(corrupt['observations'][0])
            with self.assertRaises(ValueError): self.replay(out, corrupt)

    def test_replay_rejects_unsafe_paths_and_symlinks(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp); out = root / 'bundle'; out.mkdir()
            manifest = self.bundle(out)
            target = out / manifest['observations'][0]['path']
            for name in ('../outside.json', str(target.resolve()), 'sub/../' + target.name):
                corrupt = copy.deepcopy(manifest); corrupt['hashes'][name] = evidence.sha(target)
                with self.subTest(name=name), self.assertRaises(ValueError): self.replay(out, corrupt)
            link = out / 'linked.json'; link.symlink_to(target)
            corrupt = copy.deepcopy(manifest); corrupt['hashes'][link.name] = evidence.sha(target)
            with self.assertRaises(ValueError): self.replay(out, corrupt)

    def test_no_meter_still_executes_but_never_invents_joules(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp)
            evidence.write(out / 'run.stdout', sample())
            with patch.object(evidence, 'ComponentEnergySampler', side_effect=RuntimeError('no meter')), \
                    patch.object(evidence, 'command', return_value=1.0) as command:
                evidence.sample_run(['test'], out, 'run', 1, 8, 2, energy=True)
                command.assert_called_once()
            energy = json.loads((out / 'run.energy.json').read_text())
            self.assertFalse(energy['available'])
            self.assertIsNone(energy['hardware_measured_joules'])
            self.assertIsNone(energy['average_component_watts'])
            self.assertFalse(energy['claim_authorized'])

    def test_replay_rejects_tampering_and_missing_samples(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp)
            manifest = self.bundle(out)
            evidence.write(out / 'manifest.json', manifest)
            result = evidence.replay(out, evidence.sha(out / 'manifest.json'))
            self.assertEqual(len(result['rows']), 3)
            self.assertFalse(result['energy_claim_authorized'])
            broken = copy.deepcopy(manifest)
            broken['observations'].pop()
            evidence.write(out / 'manifest.json', broken)
            with self.assertRaises(ValueError):
                evidence.replay(out, evidence.sha(out / 'manifest.json'))

            evidence.write(out / 'manifest.json', manifest)
            (out / manifest['observations'][0]['path']).write_text('{}')
            with self.assertRaises(ValueError):
                evidence.replay(out, evidence.sha(out / 'manifest.json'))

    def test_rejects_mislabeled_tuning_and_instrumented_controls(self):
        for field, value in [('configuration', evidence.configuration('direct_all')),
                             ('instrumented', True), ('instrumented', 0), ('phase_samples', []),
                             ('last_runtime_telemetry', {}), ('clock_pair_median_ns', 10)]:
            corrupt = sample(); corrupt[field] = value
            with self.subTest(field=field), self.assertRaises(ValueError):
                evidence.validate_sample(corrupt, 1, 8, 2)
        tuned = sample(runner='direct_all')
        evidence.validate_sample(tuned, 1, 8, 2, 'direct_all')
        with self.assertRaises(ValueError): evidence.validate_sample(tuned, 1, 8, 2, 'direct')

    def test_profile_partition_types_completeness_and_execution(self):
        result = evidence.validate_profile(profile(), 1)
        self.assertEqual(result['completed_calls'], 64)
        self.assertAlmostEqual(sum(p['fraction_of_instrumented_total'] for p in result['phases'].values()), 1)
        for field, value in [('total_ns', 1), ('total_ns', True), ('clock_reads', False),
                             ('phases', {}), ('visits', {}), ('phases', []), ('visits', None)]:
            corrupt = profile(); corrupt['phase_samples'][0][field] = value
            with self.subTest(field=field), self.assertRaises(ValueError): evidence.validate_profile(corrupt, 1)
        for field, value in [('ort_run', 0), ('session_prepare', 1), ('registration', 2), ('oracle', True)]:
            corrupt = profile(); corrupt['phase_samples'][0]['visits'][field] = value
            with self.subTest(visit=field), self.assertRaises(ValueError): evidence.validate_profile(corrupt, 1)
        for field, value in [('phase_samples', []), ('clock_pair_median_ns', float('nan')),
                             ('clock_pair_median_ns', True), ('instrumented', False)]:
            corrupt = profile(); corrupt[field] = value
            with self.subTest(field=field), self.assertRaises(ValueError): evidence.validate_profile(corrupt, 1)
        handle_prof = profile()
        for row in handle_prof['phase_samples']:
            for p in ('policy_refresh', 'hardware_probe', 'routing', 'runtime_validation',
                      'snapshot', 'backend_other', 'runtime_telemetry'):
                row['visits'][p] = 0
                row['phases'][p] = 0
            row['visits']['registration'] = 4
            row['visits']['facade_lock'] = 5
            row['total_ns'] = sum(row['phases'].values())
        handle_result = evidence.validate_profile(handle_prof, 1)
        self.assertEqual(handle_result['completed_calls'], 64)

    def test_replay_requires_separate_complete_profile_matrix(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp); manifest = self.bundle(out)
            for profiles in ([], manifest['profiles'][:2], [manifest['profiles'][0]] * 3,
                             [dict(cell='b1-t1', path=manifest['observations'][0]['path']), *manifest['profiles'][1:]]):
                corrupt = copy.deepcopy(manifest); corrupt['profiles'] = profiles
                with self.assertRaises(ValueError): self.replay(out, corrupt)
            corrupt = copy.deepcopy(manifest)
            corrupt['configurations']['direct_all']['graph_optimization'] = 'basic'
            with self.assertRaises(ValueError): self.replay(out, corrupt)


if __name__ == '__main__':
    unittest.main()
