"""Frozen Optdigits and a deterministic multilayer, odd-width stress workload."""

import json
import math
import shutil
import random
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from source_workload import prepare
from wall_meter.workload import oracle


def fixtures(root, name, passes):
    if name == "optdigits":
        prepare(root, passes)
        model = json.loads((root / "model.json").read_bytes())
        g = dict(
            schema="shorthand.veda.dense.v1",
            rows=1797,
            inputs=64,
            divisor=16,
            layers=[dict(weights=model["weights"], bias=model["bias"], relu=False)],
        )
        expected = oracle(root)[1]
    elif name == "mlp":
        root.mkdir()
        rng = random.Random(1701)
        width = 15
        layers = []
        for n in (17, 9, 5):
            layers.append(
                dict(
                    weights=[rng.randrange(-8, 9) / 8 for _ in range(width * n)],
                    bias=[rng.randrange(-8, 9) / 4 for _ in range(n)],
                    relu=n != 5,
                )
            )
            width = n
        rows = [[rng.randrange(-8, 9) for _ in range(15)] for _ in range(127)]
        g = dict(
            schema="shorthand.veda.dense.v1",
            rows=len(rows),
            inputs=15,
            divisor=4,
            layers=layers,
        )
        preds = []
        for row in rows:
            x = [v / 4 for v in row]
            for l in layers:
                b = l["bias"].copy()
                for k, a in enumerate(x):
                    for j in range(len(b)):
                        b[j] += a * l["weights"][k * len(b) + j]
                x = [max(v, 0) for v in b] if l["relu"] else b
            preds.append(max(range(len(x)), key=x.__getitem__))
        shift = (passes - 1) % len(rows)
        expected = (
            "\n".join(map(str, preds[shift:] + preds[:shift] + [sum(preds) * passes]))
            + "\n"
        ).encode()
        (root / "input.txt").write_text(
            str(passes)
            + "\n"
            + "\n".join(" ".join(map(str, row)) for row in rows)
            + "\n"
        )
    else:
        raise ValueError("unknown workload")
    (root / "graph.json").write_text(json.dumps(g, sort_keys=True) + "\n")
    (root / "oracle.stdout").write_bytes(expected)
    return g


def external_fixture(root, bundle, passes):
    """Validate a caller-supplied graph/receipt with an independent scalar oracle."""
    from plans import validate, extent

    extent(passes, 10000)
    g = validate(json.loads((bundle / "graph.json").read_bytes()))
    tokens = (bundle / "input.txt").read_bytes().split()
    if len(tokens) != 1 + g["rows"] * g["inputs"] or tokens[0] != str(passes).encode():
        raise ValueError("input extent or pass count mismatch")
    preds = []
    for r in range(g["rows"]):
        start = 1 + r * g["inputs"]
        x = [float(v) / g["divisor"] for v in tokens[start : start + g["inputs"]]]
        if not all(map(math.isfinite, x)):
            raise ValueError("nonfinite input")
        for layer in g["layers"]:
            scores = list(map(float, layer["bias"]))
            for k, v in enumerate(x):
                for j in range(len(scores)):
                    scores[j] += v * layer["weights"][k * len(scores) + j]
            if not all(map(math.isfinite, scores)):
                raise ValueError("nonfinite activation")
            x = [max(0.0, v) for v in scores] if layer["relu"] else scores
        preds.append(max(range(len(x)), key=x.__getitem__))
    shift = (passes - 1) % len(preds)
    expected = (
        "\n".join(map(str, preds[shift:] + preds[:shift] + [passes * sum(preds)]))
        + "\n"
    ).encode()
    if expected != (bundle / "oracle.stdout").read_bytes():
        raise ValueError("supplied output disagrees with reference")
    root.mkdir()
    for name in ("input.txt", "graph.json", "oracle.stdout"):
        shutil.copyfile(bundle / name, root / name)
    return g


if __name__ == "__main__":
    import argparse

    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("directory", type=Path)
    p.add_argument("workload", choices=("optdigits", "mlp"))
    p.add_argument("passes", type=int)
    a = p.parse_args()
    fixtures(a.directory, a.workload, a.passes)
