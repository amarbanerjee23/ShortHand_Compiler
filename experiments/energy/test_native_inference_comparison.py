import pathlib
import tempfile
import unittest

from native_inference_comparison import cachegrind_instructions


class CachegrindEvidenceTest(unittest.TestCase):
    def test_accepts_only_one_positive_instruction_total(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / 'capture'
            path.write_text('events: Ir\nfl=???\n0 21\nsummary: 21\n')
            self.assertEqual(cachegrind_instructions(path), 21)
            for invalid in ('events: Ir\n', 'events: Ir Dr\nsummary: 21 9\n',
                            'events: Ir\nsummary: 0\n', 'events: Ir\nsummary: -1\n',
                            'events: Ir\nsummary: 21\nsummary: 21\n'):
                with self.subTest(capture=invalid):
                    path.write_text(invalid)
                    with self.assertRaises(ValueError):
                        cachegrind_instructions(path)
