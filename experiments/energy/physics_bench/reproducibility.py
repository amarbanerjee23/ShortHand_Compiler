"""Cross-check primary decisions from raw profiles. Never pool runner timings."""
import argparse
from fractions import Fraction
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from physics_bench import confirmation as c, frozen

ARCHIVE = Path(__file__).with_name("pr146.json")
ORIGINAL_KEYS = [key for w, _, key in c.cell_ids() if w in c.WORKLOADS]


def evaluate(cells, peers, keys):
    """Recompute all upper decisions independently. Require full panels including losses."""
    frozen.check_hull()
    c.check(set(cells) == set(keys), "incomplete panel")
    wins = matches = total = 0
    worst = {}
    for key in keys:
        row = cells[key]
        ns = row["times"]
        arms = {"shorthand", "repeat", *peers}
        c.check(arms <= ns.keys() and all(len(ns[p]) == c.REPEATS and
                all(type(t) is int and t > 0 for t in ns[p]) for p in arms), "bad timing samples")
        elapsed = max(ns["shorthand"] + ns["repeat"])
        ratios = {}
        for geo in c.GEOMETRIES:
            events = row["events"][geo]
            x = {k:max(events["shorthand"][k],events["repeat"][k]) for k in frozen.FEATURES[1:]}
            x["duration_ns"] = elapsed
            for peer in peers:
                name = geo + "/" + peer
                y = dict(events[peer], duration_ns=min(ns[peer]))
                expected = row["ratios"][name]
                boxes = {f:frozen.upper(x,y,f) for f in c.PHYSICAL_BOX_FAMILIES}
                ratio = max(boxes.values())
                c.check(all(Fraction(expected[f]) == value for f,value in boxes.items())
                        and Fraction(expected["PACE"]) == ratio, "inconsistent exact upper bound")
                time_only = max(Fraction(elapsed, y["duration_ns"])*(1+family["relative_error"])/
                                (1-family["relative_error"]) for family in c.PHYSICAL_BOX_FAMILIES.values())
                matches += (ratio < 1) == (time_only < 1)
                wins += ratio < 1
                total += 1
                ratios[name] = ratio
        worst[key] = str(max(ratios.values()))
    return dict(comparisons=total, strict_wins=wins, timing_only_agreement=matches,
                worst_upper=worst, passed=[k for k in keys if Fraction(worst[k]) < 1])


def historical():
    data = c.read(ARCHIVE)
    c.check(set(data) == {"50051865837","50051877882","50296142896"}, "missing historical run")
    results = {}
    for number, run in data.items():
        results[number] = dict(evaluate(run["cells"], c.ORIGINAL, ORIGINAL_KEYS),
                               cpu=run["cpu"], revision=run["commit"], archive_sha256=run["archive_sha256"])
    return results


def capture(root, report):
    m = c.read(root / "manifest.json")
    cpu = next(line.split(":",1)[1].strip() for line in m["cpu"].splitlines()
               if line.strip().startswith("Model name:"))
    cells = {}
    for i, (_,_,key) in enumerate(c.cell_ids()):
        directory = root / key / "observations"
        bins = m["cells"][key]["binaries"]
        times = c.verify_times(bins, c.read(directory / "timings.json"), c.SEED+i)
        events, ratios = {}, {}
        for geo, settings in c.GEOMETRIES.items():
            events[geo] = {}
            for arm in ("shorthand","repeat",*c.PRIMARY):
                path = directory / f"{geo}-{arm}.cg"
                events[geo][arm] = c.summary(path.read_text(errors="replace").splitlines(), settings)
            for peer in c.PRIMARY:
                name = geo + "/" + peer
                result = report["cells"][key]["comparisons"][name]
                ratios[name] = {k:v["max_ratio_exact"] for k,v in result["boxes"].items()}
                ratios[name]["PACE"] = result["hull"]["max_ratio_exact"]
        cells[key] = dict(times=times, events=events, ratios=ratios)
    return dict(cpu=cpu, compiler=m["compiler_sha256"], index=c.digest(root / "index.json"),
                timings=[c.digest(root/k/"observations/timings.json") for k in cells],
                expanded=evaluate(cells, c.PRIMARY, [k for _,_,k in c.cell_ids()]),
                original=evaluate({k:cells[k] for k in ORIGINAL_KEYS}, c.ORIGINAL, ORIGINAL_KEYS))


def consensus(runs):
    c.check(len(runs) >= 2 and len({r["index"] for r in runs}) == len(runs), "duplicate or missing run")
    c.check(len({tuple(r["timings"]) for r in runs}) == len(runs), "reused timing series")
    c.check(len({r["compiler"] for r in runs}) == 1, "different compiler binaries")
    return dict(repeated_scenarios=sorted(set.intersection(*(set(r["expanded"]["passed"]) for r in runs))),
                cpu_models=sorted({r["cpu"] for r in runs}), runs=runs,
                claim_authorized=False, physical_energy_measured=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", required=True)
    parser.add_argument("--run", nargs=2, action="append", required=True, metavar=("DIRECTORY","INDEX_SHA256"))
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    runs = []
    for path, sha in args.run:
        root = Path(path)
        c.check(c.digest(root / "index.json") == sha, "untrusted index")
        runs.append(capture(root, c.verify_index(root, args.revision)))
    c.write(args.output, dict(consensus(runs), revision=args.revision))


if __name__ == "__main__":
    main()
