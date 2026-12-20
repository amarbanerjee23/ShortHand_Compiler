"""Small bounded tests. CI also builds and independently replays the entire matrix."""
import copy
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from physics_bench import confirmation as c


class Confirmation(unittest.TestCase):
    def test_schedule_and_parser_selection(self):
        arms = list(c.PRIMARY)
        orders = list(c.study.balanced_orders(arms, c.REPEATS))
        for i in range(0, c.REPEATS, 2):
            self.assertEqual(orders[i], orders[i + 1][::-1])
        times = [[a, 5] for o in orders for a in o]
        self.assertEqual(set(c.verify_times(arms, times, 511)), set(arms))
        for bad in (times[1:], times + times[:1], [[times[0][0], True]] + times[1:]):
            with self.assertRaises(ValueError):
                c.verify_times(arms, bad, 511)

    def test_equal_scores_and_adjacent_binary64(self):
        graph = dict(schema="shorthand.veda.dense.v1", rows=2, inputs=1, divisor=1,
                     layers=[dict(weights=[0, 2**-52], bias=[1, 1], relu=False)])
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for parser in (True, False):
                src = c.expert(graph, 1, from_chars=parser)
                exe = root / "tie"
                subprocess.run(["g++", "-x", "c++", "-std=c++17", *c.STRICT, "-", "-o", exe],
                               input=src.encode(), check=True)
                self.assertGreater(c.launch(exe, b"1\n0\n1\n", b"0\n1\n1\n"), 0)
                with self.assertRaises(ValueError):
                    c.launch(exe, b"1\n0\n1\n", b"0\n0\n0\n")

    def test_real_class_inner_pgo_and_fresh_training(self):
        for workload in (*c.WORKLOADS, "trained"):
            with tempfile.TemporaryDirectory() as tmp:
                d = Path(tmp)
                passes = 1 if workload == "trained" else 5
                _, g, data, expected = c.fixture(d / "fixture", workload, passes)
                train, tune = [c.training_input(g, passes, seed) for seed in (311, 312)]
                self.assertEqual(len({data, train, tune}), 3)
                c.tuned_pair(d, g, passes, "gcc", train, tune)
                for name in ("gcc-cpp17", "gcc-cpp17-pgo", "gcc-cpp17-tiled-pgo"):
                    self.assertGreater(c.launch(d / name, data, expected), 0)
                with self.assertRaises(FileExistsError):
                    c.profile_build(d, "gcc", "gcc-cpp17-pgo", [], None, train)

    def test_preloaded_markers_and_replay(self):
        from physics_bench import preloaded as pre
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _, graph, _, expected = c.fixture(root / "fixture", "optdigits", 50)
            source = pre.insert_markers(c.expert(graph, 50), False)
            exe = root / "gcc"
            subprocess.run(["g++", "-x", "c++", "-std=c++17", *c.STRICT, "-", "-o", exe],
                           input=source.encode(), check=True)
            self.assertGreater(pre.observe(exe, root / "fixture/input.txt", expected), 0)
            with self.assertRaises(ValueError):
                pre.observe(exe, root / "fixture/input.txt", b"incorrect")
            with self.assertRaises(ValueError):
                pre.insert_markers("no kernel", True)

    def test_missing_matrix_entry_and_non_dominance(self):
        witness = dict(max_witness={"ratio": "2"}, min_witness={"ratio": "1"},
                       max_ratio_exact="2", claim_authorized=False, physical_energy_measured=False)
        row = dict(boxes={f: witness for f in c.PHYSICAL_BOX_FAMILIES},
                   hull=dict(witness, primal_dual_verified=True))
        cells = {}
        for workload, _, key in c.cell_ids():
            cells[key] = dict(comparisons={
                f"{geo}/{peer}": dict(row, primary=peer in c.PRIMARY)
                for geo in c.GEOMETRIES for peer in (*c.PRIMARY, *c.EXTRA, *c.controls(workload))
            })
        report = dict(schema=c.SCHEMA, revision="r", success=True, cells=cells,
                      evidence_class="E3", claim_authorized=False, physical_energy_measured=False,
                      physical_status="unavailable")
        c.audit_matrix(report, "r")
        self.assertEqual(c.render(report).count("| False |"), 9)
        bad = copy.deepcopy(report)
        del bad["cells"]["mlp-50"]["comparisons"]["large/gcc-cpp17-pgo"]
        with self.assertRaises(ValueError):
            c.audit_matrix(bad, "r")
        with self.assertRaises(ValueError):
            c.audit_matrix(report, "different revision")
        with self.assertRaises(ValueError):
            c.summary(["summary: 1"], c.GEOMETRIES["large"])
