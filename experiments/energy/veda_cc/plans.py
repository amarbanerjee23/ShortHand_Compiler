"""Lower a bounded FP64 dense inference chain to ordinary Shorthand source.

The functional unit includes parsing, normalization, strict ordered reductions,
first-maximum prediction, rotating passes and the benchmark checksum.
"""

import json
import math
from pathlib import Path

MAX_ARRAY = 65536


def extent(n, upper=MAX_ARRAY):
    if type(n) is not int or not 1 <= n <= upper:
        raise ValueError(f"dimension outside [1,{upper}]")
    return n


def finite(x):
    if type(x) not in (int, float) or not math.isfinite(x):
        raise ValueError("finite binary64 constant required")
    return float(x)


def literal(x):
    # Fixed point avoids relying on scientific-notation support in the lexer.
    from decimal import Decimal

    return format(Decimal(repr(finite(x))), "f")


def validate(g):
    if (
        set(g) != {"schema", "rows", "inputs", "divisor", "layers"}
        or g["schema"] != "shorthand.veda.dense.v1"
    ):
        raise ValueError("unsupported graph")
    rows, width = extent(g["rows"]), extent(g["inputs"])
    if rows * width > 2 * MAX_ARRAY or finite(g["divisor"]) <= 0:
        raise ValueError("input exceeds contract")
    if not isinstance(g["layers"], list) or not 1 <= len(g["layers"]) <= 16:
        raise ValueError("unsupported layer count")
    for layer in g["layers"]:
        if set(layer) != {"weights", "bias", "relu"} or type(layer["relu"]) is not bool:
            raise ValueError("unsupported operator")
        cols = extent(len(layer["bias"]))
        if width * cols > MAX_ARRAY or len(layer["weights"]) != width * cols:
            raise ValueError("weight shape mismatch")
        for x in [*layer["weights"], *layer["bias"]]:
            finite(x)
        width = cols
    return g


def layout(g, fused):
    """Assign storage intervals to linear-chain values, only after their last use."""
    widths = [g["inputs"], *(len(l["bias"]) for l in g["layers"])]
    if not fused:
        return list(range(len(widths))), widths
    # Fused final argmax consumes the score in a register. Other tensors have
    # lifetime [producer, next consumer]; adjacent values must be disjoint.
    slots = [i % 2 for i in range(len(widths) - 1)]
    return slots, [
        max(w for w, s in zip(widths, slots) if s == k) for k in sorted(set(slots))
    ]


def source(g, plan, passes):
    validate(g)
    extent(passes, 10000)
    if passes * g["rows"] * (len(g["layers"][-1]["bias"]) - 1) > 2**31 - 1:
        raise ValueError("checksum exceeds Shorthand int")
    if plan not in ("materialized", "fused", "tiled"):
        raise ValueError("unknown plan")
    fused = plan != "materialized"
    rows, features = g["rows"], g["inputs"]
    slots, sizes = layout(g, fused)
    tile = 4 if plan == "tiled" else 1
    decl = [
        f"int reps, passno, row, shift, origin, k, col, best, checksum, pred[{rows}];",
        "float datum, maximum, " + ", ".join(f"acc{i}" for i in range(tile)) + ";",
    ]
    decl += [f"float arena{i}[{size}];" for i, size in enumerate(sizes)]
    setup = []
    for i, layer in enumerate(g["layers"]):
        for name, values in [(f"w{i}", layer["weights"]), (f"b{i}", layer["bias"])]:
            decl.append(f"float {name}[{len(values)}];")
            setup.extend(f"{name}[{j}] = {literal(x)};" for j, x in enumerate(values))
    # Single-pass fusion consumes each input row exactly once. Reused input
    # is kept when a request includes multiple passes.
    buffered = passes != 1 or not fused
    read = []
    if buffered:
        for i, start in enumerate(range(0, rows * features, MAX_ARRAY)):
            size = min(MAX_ARRAY, rows * features - start)
            decl.append(f"float raw{i}[{size}];")
            read.append(
                f"k = 0; loop k = 0, 1, {size} {{ read datum; raw{i}[k] = datum; }}"
            )
    body = [
        "origin = row + shift;",
        f"if origin >= {rows} {{ origin = origin - {rows}; }}",
        f"k = 0; loop k = 0, 1, {features} {{",
    ]
    if not buffered:
        body.append("read datum;")
    elif rows * features <= MAX_ARRAY:
        body.append(f"datum = raw0[origin * {features} + k];")
    else:
        idx = f"origin * {features} + k"
        body.append(
            f"if {idx} < {MAX_ARRAY} {{ datum = raw0[{idx}]; }} else {{ datum = raw1[{idx} - {MAX_ARRAY}]; }}"
        )
    body += [
        f"arena0[k] = datum / {literal(g['divisor'])};",
        "}",
        "best = 0; maximum = 0.0;",
    ]
    width = features
    for i, layer in enumerate(g["layers"]):
        cols = len(layer["bias"])

        def group(start, lanes, stop):
            block = [f"col = {start}; loop col = {start}, {lanes}, {stop} {{"]
            block.extend(f"acc{j} = b{i}[col + {j}];" for j in range(lanes))
            block.append(f"k = 0; loop k = 0, 1, {width} {{")
            block.extend(
                f"acc{j} = acc{j} + arena{slots[i]}[k] * w{i}[k * {cols} + col + {j}];"
                for j in range(lanes)
            )
            block.append("}")
            for j in range(lanes):
                if layer["relu"] and fused:
                    block.append(f"if acc{j} < 0.0 {{ acc{j} = 0.0; }}")
                if fused and i == len(g["layers"]) - 1:
                    block.append(f"if col + {j} == 0 {{ maximum = acc{j}; }}")
                    block.append(
                        f"if acc{j} > maximum {{ maximum = acc{j}; best = col + {j}; }}"
                    )
                else:
                    block.append(f"arena{slots[i + 1]}[col + {j}] = acc{j};")
            return [*block, "}"]

        full = cols - cols % tile
        if full:
            body.extend(group(0, tile, full))
        if full < cols:
            body.extend(group(full, 1, cols))
        if not fused and layer["relu"]:
            t = f"arena{slots[i + 1]}[col]"
            body.append(
                f"col = 0; loop col = 0, 1, {cols} {{ if {t} < 0.0 {{ {t} = 0.0; }} }}"
            )
        width = cols
    if not fused:
        t = f"arena{slots[-1]}"
        body += [
            f"maximum = {t}[0];",
            f"col = 1; loop col = 1, 1, {width} {{ if {t}[col] > maximum {{ maximum = {t}[col]; best = col; }} }}",
        ]
    return "\n".join(
        [
            *decl,
            *setup,
            "read reps;",
            f"if reps == {passes} {{",
            *read,
            "checksum = 0; shift = 0; passno = 0;",
            f"loop passno = 0, 1, {passes} {{",
            f"row = 0; loop row = 0, 1, {rows} {{",
            *body,
            "pred[row] = best; checksum = checksum + best;",
            "}",
            f"shift = shift + 1; if shift >= {rows} {{ shift = 0; }}",
            "}",
            f"row = 0; loop row = 0, 1, {rows} {{ print pred[row]; }}",
            "print checksum;",
            "}",
            "",
        ]
    )


if __name__ == "__main__":
    import argparse

    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("graph", type=Path)
    p.add_argument("--plan", choices=("materialized", "fused", "tiled"), required=True)
    p.add_argument("--passes", type=int, default=1)
    args = p.parse_args()
    print(source(json.loads(args.graph.read_bytes()), args.plan, args.passes), end="")
