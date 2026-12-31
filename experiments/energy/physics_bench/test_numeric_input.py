"""Exercise the normal compiler and executable on mixed and split numeric tokens."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


@unittest.skipUnless(os.environ.get("SHORTHAND_COMPILER"), "requires a native build")
class NumericInput(unittest.TestCase):
    def test_mixed_tokens_and_refills(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            src = root / "numbers.short"
            src.write_text("int n, i, tail; float x; read n; i = 0; "
                           "loop i = 0, 1, n { read x; print x; } "
                           "read tail; print tail;\n")
            eof_src = root / "eof_read.short"
            eof_src.write_text("int tail; float x; read tail; print tail; "
                               "x = 37.0; read x; print x;\n")
            compiler = Path(os.environ["SHORTHAND_COMPILER"]).resolve()
            for level in ("0", "3"):
                subprocess.run([compiler, src, "compile-native"], cwd=root, check=True,
                               env=dict(os.environ, SHORTHAND_OPT_LEVEL=level), timeout=90)
                subprocess.run([compiler, eof_src, "compile-native"], cwd=root, check=True,
                               env=dict(os.environ, SHORTHAND_OPT_LEVEL=level), timeout=90)
                values = [str(i) for i in range(100)] + [
                    "00", "07", "123", "5e2", "+25", "-42", "3.125", "-0.25", "0.0001"]
                expected = list(map(float, values)) + [821]
                for stop in (0, 65534, 65535, 65536):
                    prefix = (str(len(values)) + "\n").encode()
                    data = prefix.ljust(stop, b" ") + ("\t".join(values)+"\r\n821").encode()
                    with self.subTest(level=level, offset=stop):
                        output = subprocess.check_output([root/"numbers"], input=data, timeout=15)
                        self.assertEqual(list(map(float, output.split())), expected)
                with self.subTest(level=level, case="eof_traps_shd7004"):
                    result = subprocess.run([root/"eof_read"], input=b"821",
                                            capture_output=True, timeout=15, check=False)
                    self.assertNotEqual(result.returncode, 0)
                    self.assertIn(b"SHD7004", result.stderr)
                    self.assertEqual(result.stdout.split(), [b"821"])
