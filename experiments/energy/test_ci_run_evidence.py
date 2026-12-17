#!/usr/bin/env python3
import json
import pathlib
import tempfile
import unittest
from unittest.mock import patch
import ci_run_evidence as evidence
from test_event_diagnostics import report_fixture


class RunEvidenceTest(unittest.TestCase):
    def fixture(self, out, isolate_native=True):
        evidence.initialize(out)
        for claim, name in evidence.REQUIRED.items():
            path = out / name
            path.parent.mkdir(parents=True, exist_ok=True)
            if name.endswith('.json'):
                value = dict(schema=evidence.SCHEMAS[claim], success=True,
                             latency_claim_authorized=False,
                             energy_claim_authorized=False,
                             power_claim_authorized=False,
                             claim_authorized=False)
                if claim == 'resident_component_energy_or_unavailable':
                    value.update(success=True, available=False,
                                 component_energy_measured=False,
                                 evidence_class=None,
                                 reason='test_meter_unavailable',
                                 hardware_measured_joules=None)
                if claim == 'immutable_latency_and_model_io':
                    value['model_io_trace_verified'] = True
                if claim == 'diagnostic_event_counters':
                    value = report_fixture()
                evidence.write(path, value)
                if claim == 'native_confirmation' and isolate_native:
                    # Legacy gate tests supply no native compiler or profile archive.
                    stub = patch.object(evidence, 'native_receipt', return_value=value)
                    stub.start()
                    self.addCleanup(stub.stop)
            else:
                with path.open('a') as stream:
                    stream.write(evidence.PASS_MARKERS[claim] + '\n')

    def test_unbacked_native_receipt_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp)
            self.fixture(out, isolate_native=False)
            report = evidence.finalize(out, 'success')
            self.assertEqual(report['status'], 'incomplete')
            self.assertEqual(report['missing'], ['native_confirmation'])

    def test_missing_or_failed_work_cannot_pass(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp)
            evidence.initialize(out)
            self.assertEqual(evidence.finalize(out, 'success')['status'], 'incomplete')
            self.fixture(out)
            self.assertEqual(evidence.finalize(out, 'failure')['status'], 'incomplete')
            self.assertEqual(evidence.finalize(out, 'cancelled')['status'], 'incomplete')
            self.assertEqual(evidence.finalize(out, 'success')['status'], 'complete')
            path = out / 'immutable/report.json'
            value = json.loads(path.read_text())
            value['model_io_trace_verified'] = False
            evidence.write(path, value)
            self.assertEqual(evidence.finalize(out, 'success')['status'], 'incomplete')
            value['model_io_trace_verified'] = True
            evidence.write(path, value)
            (out / 'generated-infer/report.json').write_text('{}')
            self.assertEqual(evidence.finalize(out, 'success')['status'], 'incomplete')

    def test_energy_absence_is_recorded_without_authorizing_claims(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp)
            self.fixture(out)
            path = out / evidence.REQUIRED['resident_component_energy_or_unavailable']
            evidence.write(path, dict(schema=evidence.SCHEMAS['resident_component_energy_or_unavailable'],
                                      success=True, available=False,
                                      component_energy_measured=False,
                                      evidence_class=None,
                                      reason='test_meter_unavailable',
                                      hardware_measured_joules=None,
                                      latency_claim_authorized=False,
                                      energy_claim_authorized=False,
                                      power_claim_authorized=False,
                                      claim_authorized=False))
            result = evidence.finalize(out, 'success')
            self.assertEqual(result['status'], 'complete')
            for key in ('latency', 'energy', 'power'):
                self.assertIs(result[key + '_reduction_claim_authorized'], False)
            self.assertIn('ci-energy/summary.json', result['hashes'])
            self.assertTrue((out / 'EVIDENCE.md').exists())
            events_path = out / evidence.REQUIRED['diagnostic_event_counters']
            corrupted = json.loads(events_path.read_text())
            corrupted['rows'][0]['sample']['empty_boundary']['events'][0]['raw_count'] = 0
            evidence.write(events_path, corrupted)
            self.assertIn('diagnostic_event_counters', evidence.finalize(out, 'success')['missing'])
            evidence.write(events_path, report_fixture())
            path.write_text('{broken')
            self.assertEqual(evidence.finalize(out, 'success')['status'], 'incomplete')


if __name__ == '__main__':
    unittest.main()
