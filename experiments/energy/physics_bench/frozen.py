"""Independent exact checks of the frozen coefficient boxes on new observations."""
from fractions import Fraction

from physics_bench.models import FEATURES, PHYSICAL_BOX_FAMILIES, energy_pj_bounds, validate_observation
from pace.polytope import DEFAULT_THERMODYNAMIC_HULL, THERMODYNAMIC_FAMILIES


def upper(a, b, family):
    """Exact shared-coefficient ratio. No fitted parameters or solver executable.

    At an optimum r of A/B, maximize A-rB coordinate by coordinate. The
    coordinates using high costs form a prefix ordered by decreasing a_i/b_i.
    Test all prefix lengths. A zero denominator coordinate goes first.
    """
    validate_observation(a)
    validate_observation(b)
    spec = PHYSICAL_BOX_FAMILIES[family]
    bounds = spec["bounds_pj"]
    x = sum(a[k]*bounds[k][0] for k in FEATURES)
    y = sum(b[k]*bounds[k][0] for k in FEATURES)
    value = Fraction(x, y)
    def slope(k):
        return (b[k] == 0, Fraction(a[k], b[k]) if b[k] else 0)
    for k in sorted(FEATURES, key=slope, reverse=True):
        step = bounds[k][1] - bounds[k][0]
        x += step*a[k]
        y += step*b[k]
        value = max(value, Fraction(x, y))
    error = spec["relative_error"]
    return value * (1 + error) / (1 - error)


def check_hull():
    """The larger box maximum is exact only while the chains are redundant."""
    bases = set()
    for name in DEFAULT_THERMODYNAMIC_HULL:
        spec = THERMODYNAMIC_FAMILIES[name]
        bases.add(spec["base_family"])
        base = PHYSICAL_BOX_FAMILIES[spec["base_family"]]
        bounds = spec["bounds_pj"]
        if bounds != base["bounds_pj"] or spec["relative_error"] != base["relative_error"]:
            raise ValueError("hull costs changed")
        for chain in spec["chains"]:
            if any(bounds[l][1] > bounds[r][0] for l, r in zip(chain, chain[1:])):
                raise ValueError("hull needs a constrained optimization")
    if bases != set(PHYSICAL_BOX_FAMILIES):
        raise ValueError("incomplete hull")


def score(rows):
    """Backtest the actual fixed model separately from a newly fitted predictor."""
    check_hull()
    observations = []
    covered = 0
    for row in rows:
        session_ok = True
        for peer, pair in row["pairs"].items():
            a, b = pair["shorthand"], pair[peer]
            if a["tasks"] != b["tasks"] or a["tasks"] <= 0:
                raise ValueError("unequal verified work")
            observed = Fraction(a["joules"][1]) / Fraction(b["joules"][0])
            families = {}
            for family in PHYSICAL_BOX_FAMILIES:
                r = upper(a["x"], b["x"], family)
                ranges = []
                for item in (a, b):
                    lo, hi = energy_pj_bounds(item["x"], family)
                    ranges.append([float(v/10**12/item["tasks"]) for v in (lo, hi)])
                contained = all(lo <= item["joules"][0]/item["tasks"]
                                and item["joules"][1]/item["tasks"] <= hi
                                for (lo,hi), item in zip(ranges, (a,b)))
                families[family] = dict(upper_exact=str(r), ratio_covered=r >= observed,
                                        predicted_j_per_task=ranges, absolute_covered=contained)
            worst = max(Fraction(f["upper_exact"]) for f in families.values())
            session_ok &= worst >= observed
            observations.append(dict(session=row["session"], peer=peer, families=families,
                                     observed_upper=float(observed), upper_exact=str(worst),
                                     unverified_win=worst < 1 <= observed, abstain=worst >= 1))
        covered += session_ok
    return dict(observations=observations, session_coverage=covered/len(rows),
                unverified_wins=sum(o["unverified_win"] for o in observations),
                abstentions=sum(o["abstain"] for o in observations),
                claim_authorized=False, physical_energy_measured=False)
