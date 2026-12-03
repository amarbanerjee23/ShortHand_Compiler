"""Cross-check compilation, exact adversarial selection, controls and archived evidence."""

import copy
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from hashlib import sha256

from build import compile_plan
from fixtures import HERE
from plans import layout, source
from study import select
from discrepancy import EVENTS, evaluate, physical_archive_status
from evidence import replay


def graph():
    return dict(
        schema="shorthand.veda.dense.v1",
        rows=3,
        inputs=2,
        divisor=2,
        layers=[
            dict(weights=[1, 0, 0, 1], bias=[0, 0], relu=True),
            dict(weights=[1, 0, 0, 1], bias=[0, 0], relu=False),
            dict(
                weights=[1, 0, 0, 0, 0, 0, 1, 0, 0, 0],
                bias=[-4, -4, -10, -10, -10],
                relu=False,
            ),
        ],
    )


class NativePlans(unittest.TestCase):
    def test_lifetimes_and_limits(self):
        g = graph()
        self.assertEqual(layout(g, True), ([0, 1, 0], [2, 2]))
        self.assertEqual(layout(g, False), ([0, 1, 2, 3], [2, 2, 2, 5]))
        for key, value in (("rows", True), ("inputs", 0), ("divisor", float("nan"))):
            with self.subTest(key=key), self.assertRaises(ValueError):
                source(dict(g, **{key: value}), "tiled", 1)
        g["layers"][1]["weights"].pop()
        with self.assertRaises(ValueError):
            source(g, "tiled", 1)

    def test_real_compiler_and_oracle(self):
        compiler = Path(os.environ["SHORTHAND_COMPILER"]).resolve()
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for passes, expected in ((1, b"0\n1\n0\n1\n"), (2, b"1\n0\n0\n2\n")):
                # Includes negative logits, a tie, decimal/exponent tokens,
                # whitespace, final token at EOF and a scalar tail after four columns.
                data = str(passes).encode() + b"\n-1 -2\n0 2.5\t4e0 4"
                for plan, inline in (
                    ("materialized", False),
                    ("fused", False),
                    ("tiled", False),
                    ("tiled", True),
                ):
                    with self.subTest(plan=plan, inline=inline, passes=passes):
                        name = compile_plan(
                            root, graph(), plan, passes, compiler, inline
                        )
                        self.assertEqual(
                            subprocess.check_output([root / name], input=data), expected
                        )
                        ir = (root / (name + ".ir")).read_text()
                        self.assertEqual("sh.veda.getchar.v1" in ir, inline)
                        if inline:
                            bc = root / (name + ".bc")
                            subprocess.run(
                                ["clang++", bc, "-o", root / "fallback"], check=True
                            )
                            self.assertEqual(
                                subprocess.check_output(
                                    [root / "fallback"], input=data
                                ),
                                expected,
                            )

    def test_exact_selection(self):
        def cells(a, b):
            return [
                dict(peer=p, geometry="small", family="box", ratio=r)
                for p, r in zip(("c", "cpp"), (a, b))
            ]

        scores = {
            "first": cells("1/4", "2"),
            "second": cells("1/2", "1"),
            "third": cells("3/4", "3/4"),
        }
        best, history = select(scores, list(scores))
        self.assertEqual(best, "third")
        self.assertEqual(history[0]["witness"]["peer"], "cpp")
        self.assertEqual(select(scores, []), (None, []))
        self.assertEqual(select(scores, ["second"])[0], "second")
        scores["second"].pop()
        with self.assertRaises(ValueError):
            select(scores, list(scores))

    def test_virtual_cache_trace(self):
        sim = os.environ["VEDA_SIMULATOR"]
        trace = b"==1== control\nI  123,4\n S ff,4\n L ff,4\n"
        result = json.loads(subprocess.check_output([sim], input=trace))
        for name, ticks in (("compact", 27), ("wide", 67)):
            self.assertEqual(
                result[name], dict(ticks=ticks, data_misses=2, store_buffer_stalls=0)
            )
        for invalid in (
            b"",
            b"L 20,4",
            b"I    ",
            b"I ffffffffffffffff,2",
            b"I 10,2\nQ 11,1",
        ):
            self.assertNotEqual(
                subprocess.run([sim], input=invalid, capture_output=True).returncode, 0
            )

    def test_replay_all_workloads_and_passes(self):
        for name in ("mlp", "optdigits"):
            for count in (1, 20):
                with self.subTest(name=name, passes=count):
                    r = replay(
                        HERE / "results" / f"{name}-{count}.zip.xz",
                        Path(os.environ["VEDA_SOLVER"]).resolve(),
                    )
                    self.assertEqual((r["workload"], r["passes"]), (name, count))
                    self.assertFalse(r["physical_energy_claim"])


class PhysicalReference(unittest.TestCase):
    def test_failed_physical_controls(self):
        path = HERE.parent / "results/2026-11-30-wall-meter/summary.json"
        result = physical_archive_status(json.loads(path.read_bytes()))
        self.assertFalse(result["qualified"])
        self.assertEqual(len(result["failed_control_cells"]), 4)

    def test_heldout_discrepancy(self):
        def digest(value):
            return sha256(str(value).encode()).hexdigest()

        scope = dict(
            architecture="test",
            geometry="g",
            boundary="cpu",
            event_protocol="v1",
            functional_unit="request",
        )
        model = dict(
            schema="shorthand.veda.reference_model.v1",
            context=scope,
            joules_per_event={k: int(k == "Ir") for k in EVENTS},
            relative_error="1/10",
            training=dict(
                sessions=["train"], families=["training"], capture_ids=[digest(-1)]
            ),
        )
        rows = [
            dict(
                context=scope,
                unit="J",
                output_parity=True,
                capture_id=digest(n),
                session=str(n % 3),
                family=str(n % 4),
                meter_source="fixture",
                meter_trace_sha256=digest(100 + n),
                activity_trace_sha256=digest(200 + n),
                identical_binary_ratio=[".99", "1.01"],
                events={k: 100 for k in EVENTS},
                energy_joules=[95, 110],
            )
            for n in range(12)
        ]
        records = dict(schema="shorthand.veda.physical_holdout.v1", records=rows)
        self.assertTrue(evaluate(model, records)["within_frozen_budget"])
        rows[0]["energy_joules"] = [89, 110]
        self.assertFalse(evaluate(model, records)["within_frozen_budget"])
        for key, value in (
            ("family", "training"),
            ("meter_trace_sha256", rows[1]["meter_trace_sha256"]),
            ("identical_binary_ratio", [".8", "1"]),
            ("unit", "mJ"),
        ):
            changed = copy.deepcopy(records)
            changed["records"][0][key] = value
            with self.subTest(key=key), self.assertRaises(ValueError):
                evaluate(model, changed)


if __name__ == "__main__":
    unittest.main()
