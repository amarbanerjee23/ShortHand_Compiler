"""Reconcile Cachegrind self counts by source file and function."""

from collections import Counter
from collect import EVENTS


def functions(lines):
    rows = {}
    header = None
    file = fn = None
    for line in lines:
        if line.startswith("events:"):
            if header is not None:
                raise ValueError("duplicate event table")
            header = line[7:].split()
            if sorted(header) != sorted(EVENTS):
                raise ValueError("incomplete event table")
        elif line.startswith("fl="):
            file = line[3:]
        elif line.startswith("fn="):
            fn = line[3:]
        elif line and line[0].isdigit():
            items = line.split()
            if not file or not fn or not header or len(items) != 1 + len(header):
                raise ValueError("malformed function self count")
            counts = list(map(int, items[1:]))
            if min(counts) < 0:
                raise ValueError("negative event")
            rows.setdefault((file, fn), Counter()).update(dict(zip(header, counts)))
    return rows


def hotspots(path, totals):
    rows = functions(path.read_text().splitlines())
    if any(sum(c[e] for c in rows.values()) != n for e, n in totals.items()):
        raise ValueError("function counts do not reconcile")
    report = {}
    for event in ("DLmw", "Bim", "D1mr", "ILmr"):
        largest = sorted(rows, key=lambda k: -rows[k][event])[:5]
        report[event] = [
            dict(file=f, function=n, count=rows[f, n][event]) for f, n in largest
        ]
    return report
