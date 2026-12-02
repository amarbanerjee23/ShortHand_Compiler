import itertools
import json
import os
import random
import subprocess
import tempfile
import unittest
from copy import deepcopy
from decimal import Decimal
from fractions import Fraction as F
from pathlib import Path
from zipfile import ZipFile

from analyze import HERE, NATIVE, analyze, contract, extreme, interval, timings, vectors

SOLVER = Path(os.environ.get("VEDA_SOLVER", "build-veda/veda-solver")).resolve()
FILES = HERE / "results"


class SolverTests(unittest.TestCase):
    def test_box_matches_independent_vertex_oracle(self):
        rng = random.Random(104)
        for _ in range(120):
            n = rng.randint(1, 7)
            a = [F(rng.randrange(9), 7) for _ in range(n)] + [F(2)]
            b = [F(rng.randrange(9), 13) for _ in range(n)] + [F(1)]
            bounds = [(rng.randrange(3), rng.randrange(3, 7)) for _ in range(n)] + [(1, 1)]
            err = F(1, 17)
            for maximize in (False, True):
                delta = err if maximize else -err
                values = [(sum(x*w for x,w in zip(a, weights))+delta) /
                          (sum(x*w for x,w in zip(b, weights))-delta)
                          for weights in itertools.product(*bounds)]
                answer = extreme(SOLVER, "box", maximize, a, b, bounds, err)
                self.assertEqual(F(answer["ratio"]), (max if maximize else min)(values))

    def test_proposal_example(self):
        a, b = [65, 56, 30, 18], [100, 80, 40, 20]
        worst = extreme(SOLVER, "cone", True, a, b, [(0,0)]*4, 0)
        self.assertEqual(1-F(worst["ratio"]), F(1,10))

    def test_strict_boundary_and_witness(self):
        for x in (10**30-1, 10**30, 10**30+1):
            answer = extreme(SOLVER, "cone", True, [x], [10**30], [(0,0)], 0)
            self.assertEqual(F(answer["ratio"]) < 1, x < 10**30)
        self.assertEqual(extreme(SOLVER, "cone", True, [2,1], [1,3], [(0,0)]*2, 0)["weights"],
                         ["1","0"])

    def test_unbounded_and_undefined(self):
        self.assertEqual(extreme(SOLVER,"cone",True,[F(2),F(1)],[0,2],[(0,0)]*2,0)["ratio"],"unbounded")
        for mode, a, b, bounds, e in [("cone",[1],[0],[(0,0)],0), ("box",[1],[1],[(0,2)],0),
                                       ("box",[1],[1],[(1,1)],1)]:
            with self.assertRaises(ValueError):
                extreme(SOLVER,mode,True,a,b,bounds,e)

    def test_reciprocity_and_uncertainty(self):
        a, b = [{"x":3},{"x":4}], [{"x":5},{"x":6}]
        model = dict(id="m", mode="box", relative_error="0", absolute_error="1/2", bounds={"x":[1,3]})
        first = interval(SOLVER, ["x"], model, a,b)
        reverse = interval(SOLVER, ["x"], model, b,a)
        self.assertEqual(F(first["max"]["ratio"])*F(reverse["min"]["ratio"]),1)
        model["relative_error"] = "1/5"
        wider = interval(SOLVER, ["x"], model, a,b)
        self.assertGreater(F(wider["max"]["ratio"]),1)
        self.assertLess(F(wider["min"]["ratio"]),F(first["min"]["ratio"]))

    def test_malformed_solver_input(self):
        for rows in ("1 0 0\n1 1 3 2", "1 0 0\n1 1 1/0 2", "1 0 0\n1 1 1 1 extra", "2 0 0\n1 1 0"):
            self.assertEqual(subprocess.run([SOLVER,"box","max"],input=rows,text=True,
                                            capture_output=True).returncode,2)


class ReplayTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.capture = json.loads((FILES/"capture.json").read_bytes(), parse_float=Decimal)
        cls.native = json.loads(NATIVE.read_bytes(), parse_float=Decimal)
        with tempfile.TemporaryDirectory() as tmp:
            cls.contracts = {n: contract(Path(tmp)/str(n), n) for n in (1,20)}

    def test_byte_replay_and_claim_policy(self):
        report = analyze(SOLVER, NATIVE, HERE/"models.json", FILES/"capture.json", FILES/"profiles.zip")
        self.assertEqual(json.dumps(report, indent=2, sort_keys=True)+"\n", (FILES/"certificates.json").read_text())
        self.assertTrue(report["identical_binary_control_passed"])
        self.assertEqual([r["baseline"] for r in report["comparisons"] if r["bounded_model_advantage"]],
                         ["python_numpy"])
        self.assertFalse(report["physical_savings_claim"])
        self.assertFalse(report["independently_validated_prediction"])
        self.assertIsNone(report["measured_joules_per_prediction"])

    def test_observed_power_threshold(self):
        rows = timings(self.native, self.contracts)
        py = [x for x in rows if x["baseline"] == "python_numpy"]
        self.assertEqual([round(float(F(x["pooled_break_even_power_ratio"])),2) for x in py], [20.93,5.34])

    def test_invalid_timings(self):
        for key, val in (("completed_predictions",1), ("accuracy",0), ("paired_elapsed_ms",[])):
            native = deepcopy(self.native)
            native["latency"][0][key] = val
            with self.assertRaises(ValueError):
                timings(native, self.contracts)
        native = deepcopy(self.native)
        native["latency"][0]["paired_elapsed_ms"][0]["c11"] = 0
        with self.assertRaises(ValueError):
            timings(native, self.contracts)

    def test_incomplete_duplicate_or_corrupt_trace(self):
        for change in ("omit","duplicate","output","count","event","digest"):
            cap = deepcopy(self.capture)
            row = cap["observations"][0]
            if change == "omit": cap["observations"].pop()
            if change == "duplicate": cap["observations"].append(row)
            if change == "output": row["output_sha256"] = "0"*64
            if change == "count": cap["completed_predictions"] += 1
            if change == "event": row["events"].pop("Ir")
            if change == "digest": row["trace_sha256"] = "0"*64
            with self.assertRaises(ValueError):
                vectors(cap, FILES/"profiles.zip", self.contracts[1])

    def test_wrong_virtual_geometry(self):
        from collect import summary, GEOMETRIES
        with ZipFile(FILES/"profiles.zip") as raw:
            lines = raw.read("small-0-shorthand.cg").decode().splitlines()
        with self.assertRaises(ValueError):
            summary(lines, GEOMETRIES["large"])
        with self.assertRaises(ValueError):
            summary(lines + ["summary: 0"], GEOMETRIES["small"])
