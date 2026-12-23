"""Synthetic mechanics only. No test file is a physical reference."""
from pathlib import Path
import tempfile
import unittest

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from wall_meter import campaign as c


class TestMeterV2(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.m = dict(schema=c.VERSION, host="fixture", cpu=0, cpu_model="toy",
                      instrument="test", revision="1"*40, launches=10, window_s=30,
                      workload="optdigits", passes=1, rows=c.ROWS, valid_from_us=1, valid_to_us=10**14,
                      ppm={c.WALL: 1000}, calibration="2"*64, binaries={a:a for a in c.ARMS},
                      **{"input.txt": "inputs", "oracle.stdout": "oracle"})
        c.validate_design(self.m)

    def session(self, index):
        d = self.root / ("pilot" if index == 0 else str(index))
        d.mkdir()
        start = 10_000_000 + index*2_000_000_000
        t = start
        windows, energies = [], []
        for arm in c.order(index):
            windows.append(dict(c.identity(self.m, arm), start=t, end=t+30_000_000, elapsed=30_000_000))
            energies += [10000 if arm == "shorthand" else 15000]*150
            t += 30_000_000
        c.write(d / "windows.json", dict(capsule="frozen", index=index, windows=windows))
        c.write(d / "instrument.json", dict(session=f"s{index}", host="fixture", cpu_model="toy",
                                            index=index, instrument="test", calibration="2"*64))
        c.write(d / "measurements.json", [[c.DOMAINS[c.WALL], start+(i-1)*200000, c.WALL, e, "uJ"]
                                         for i, e in enumerate([10000, 10000, *energies, 10000])])
        c.write(d / "telemetry.json", [[x, 50, 2100, 1, False] for x in range(start, t+1, 5_000_000)])
        return d

    def test_pilot_and_complete_independent_replay(self):
        p = self.session(0)
        lock = c.lock_pilot(self.m, "frozen", p, c.pin(p), 20, 0.02)
        for i in range(1, 21):
            self.session(i)
        result = c.replay(self.m, "frozen", lock, self.root, c.pin(self.root))
        self.assertEqual(result["channels"][c.WALL]["decision"], "at_least_10_percent")
        self.assertFalse(result["claim_authorized"])
        self.assertEqual(result["status"], "requires_independent_review")
        info = self.root / "20/instrument.json"
        c.write(info, dict(c.read(info), session="s1"))
        with self.assertRaisesRegex(ValueError, "reused"):
            c.replay(self.m, "frozen", lock, self.root, c.pin(self.root))

    def test_mismatch_and_corruption(self):
        d = self.session(0)
        for name, key, bad in (("instrument", "host", "other"), ("instrument", "calibration", "bad"),
                               ("windows", "executable", "wrong"), ("windows", "completed", 1),
                               ("windows", "input_sha256", "bad"), ("windows", "elapsed", 1)):
            path = d / (name+".json")
            data = c.read(path)
            row = data if name == "instrument" else data["windows"][0]
            original, row[key] = row[key], bad
            c.write(path, data)
            with self.assertRaises(ValueError):
                c.evaluate_session(self.m, "frozen", d, 0)
            row[key] = original
            c.write(path, data)
        with self.assertRaises(ValueError):
            c.lock_pilot(self.m, "frozen", d, "wrong", 20, 0.02)
        with self.assertRaises(ValueError):
            c.lock_pilot(self.m, "frozen", d, c.pin(d), 1, 0.02)
        path = d / "measurements.json"
        rows = c.read(path)
        rows[2][-1] = "J"
        c.write(path, rows)
        with self.assertRaises(ValueError):
            c.evaluate_session(self.m, "frozen", d, 0)
        rows[2][-1] = "uJ"
        rows[10][-2] *= 100
        c.write(path, rows)
        with self.assertRaisesRegex(ValueError, "identical"):
            c.evaluate_session(self.m, "frozen", d, 0)

    def test_bootstrap_preserves_assigned_peer_order(self):
        for peer in c.PRIMARY:
            orders = [dict(c.schedule(i))[peer] for i in range(1, 21)]
            self.assertEqual(set(orders[::2]), {"ABBA", "BAAB"})
            pairs = [[x,x,1000,1000] for x in (900 if o == "ABBA" else 1040 for o in orders)]
            result = c.interval(pairs, 1000, 4, 1, orders=orders)
            self.assertAlmostEqual(result["upper95"], 0.97*1.001/0.999)
        for bad in (orders[:-1], ["ABBA"]*20, ["ABBA","bad"]*10):
            with self.assertRaises(ValueError):
                c.interval(pairs, 1000, 4, 1, orders=bad)

    def test_separate_mlp_capsule_and_work(self):
        m = dict(self.m, workload="mlp", rows=256, passes=5)
        c.validate_design(m)
        self.assertEqual(c.identity(m, "shorthand")["completed"], 12800)
        for bad in (dict(m, rows=1797), dict(m, passes=True), dict(m, passes=4)):
            with self.assertRaises(ValueError):
                c.validate_design(bad)

    def test_loss_and_uncertainty(self):
        for a, b in ((110, 100), (100, 100), (99, 100)):
            self.assertGreater(c.interval([[a,a,b,b]]*20, 10000, 4, 100, orders=["ABBA","BAAB"]*10)["upper95"], 1)
        with self.assertRaises(ValueError):
            c.telemetry([[10, 40, 3000, 0, True], [20, 40, 3000, 0, False]], 11, 19)

    def test_multi_family_capsules_and_joint_bonferroni(self):
        entries = []
        for idx_fam, (wl, rows) in enumerate((("signal_cnn1d", 360), ("vector_retrieval", 128), ("quant_conv_patch", 256))):
            fam_root = self.root / f"fam_{wl}"
            fam_root.mkdir()
            m = dict(self.m, workload=wl, rows=rows, passes=1)
            c.validate_design(m)
            # Reuse deterministic session generator against this family design.
            orig_root, orig_m = self.root, self.m
            try:
                self.root, self.m = fam_root, m
                p = self.session(0)
                lock = c.lock_pilot(m, "frozen", p, c.pin(p), 20, 0.02)
                for i in range(1, 21):
                    self.session(i)
                entries.append(dict(design=m, capsule_pin="frozen", lock=lock, raw=fam_root, expected_raw=c.pin(fam_root)))
            finally:
                self.root, self.m = orig_root, orig_m
        suite = c.replay_suite(entries)
        self.assertEqual(suite["families"], 3)
        self.assertFalse(suite["claim_authorized"])
        self.assertFalse(suite["publication_authorized"])
        self.assertEqual(suite["joint_decision"], "at_least_10_percent")
        for rep in suite["reports"]:
            self.assertEqual(rep["total_families"], 3)
            self.assertEqual(rep["channels"][c.WALL]["bonferroni_m"], len(c.PRIMARY) * 3)

