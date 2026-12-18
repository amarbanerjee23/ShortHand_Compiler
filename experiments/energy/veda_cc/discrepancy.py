"""Evaluate a previously frozen, dimensional event model on independent energy records."""

import argparse
import json
from fractions import Fraction as F
from hashlib import sha256
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "veda"))
from collect import EVENTS


def check(ok, message):
    if not ok:
        raise ValueError(message)


def positive(x):
    check(type(x) in (str, int), "exact decimal or fraction required")
    q = F(x)
    check(q > 0, "nonpositive quantity")
    return q


def digest(x):
    check(isinstance(x, str) and re.fullmatch(r"[a-f0-9]{64}", x), "invalid digest")
    return x


def evaluate(model, records):
    check(
        model["schema"] == "shorthand.veda.reference_model.v1"
        and records["schema"] == "shorthand.veda.physical_holdout.v1",
        "wrong schema",
    )
    context = model["context"]
    check(
        set(context)
        == {"architecture", "geometry", "boundary", "event_protocol", "functional_unit"}
        and all(isinstance(v, str) and v.strip() for v in context.values()),
        "missing scope",
    )
    weights = model["joules_per_event"]
    check(set(weights) == set(EVENTS), "incomplete coefficient coverage")
    check(
        all(type(w) in (str, int) and F(w) >= 0 for w in weights.values())
        and any(map(F, weights.values())),
        "invalid dimensional model",
    )
    budget = positive(model["relative_error"])
    check(budget < 1, "invalid relative allowance")
    training = {
        k: set(model["training"][k]) for k in ("sessions", "families", "capture_ids")
    }
    check(all(training.values()), "empty training provenance")
    for key, values in training.items():
        original = model["training"][key]
        check(
            isinstance(original, list)
            and len(values) == len(original)
            and all(isinstance(item, str) and item.strip() for item in original),
            "invalid training identifiers",
        )
    for capture in training["capture_ids"]:
        digest(capture)
    seen_meter = set()
    seen_activity = set()
    seen = set()
    sessions = set()
    families = set()
    worst = F(0)
    for row in records["records"]:
        check(
            row["context"] == context
            and row["unit"] == "J"
            and row["output_parity"] is True,
            "reference mismatch",
        )
        identity = digest(row["capture_id"])
        check(
            identity not in seen | training["capture_ids"]
            and row["session"] not in training["sessions"]
            and row["family"] not in training["families"],
            "training overlap or duplicate",
        )
        check(
            row["session"] and row["family"] and row["meter_source"],
            "missing provenance",
        )
        digest(row["meter_trace_sha256"])
        digest(row["activity_trace_sha256"])
        meter, activity = row["meter_trace_sha256"], row["activity_trace_sha256"]
        check(
            meter != activity
            and meter not in seen_meter
            and activity not in seen_activity,
            "reused reference trace",
        )
        seen_meter.add(meter)
        seen_activity.add(activity)
        seen.add(identity)
        sessions.add(row["session"])
        families.add(row["family"])
        lo, hi = map(positive, row["identical_binary_ratio"])
        check(F(95, 100) <= lo <= hi <= F(105, 100), "failed repeat control")
        counts = row["events"]
        check(
            set(counts) == set(EVENTS)
            and all(type(n) is int and n >= 0 for n in counts.values()),
            "invalid counts",
        )
        pred = sum(counts[k] * F(w) for k, w in weights.items())
        low, high = map(positive, row["energy_joules"])
        check(pred > 0 and low <= high, "invalid physical interval")
        worst = max(worst, abs(low / pred - 1), abs(high / pred - 1))
    check(
        len(seen) >= 12 and len(sessions) >= 3 and len(families) >= 3,
        "insufficient independent holdout",
    )
    return dict(
        observations=len(seen),
        sessions=len(sessions),
        families=len(families),
        maximum_observed_relative_error=str(worst),
        within_frozen_budget=worst <= budget,
        scope=context,
        physical_savings_claim=False,
    )


def physical_archive_status(summary):
    """Review the already metered workload before attempting calibration."""
    cells = summary["summary"]
    check(bool(cells), "empty meter archive")
    failed = sorted(
        {
            (c["metric"], c["passes"])
            for c in cells
            if not c["repeat_control_within_5_percent"]
        }
    )
    return dict(
        run_id=summary["run_id"],
        failed_control_cells=failed,
        paired_event_traces_available=False,
        qualified=False,
        reason="archive has no matched dynamic event traces for the measured windows",
    )


if __name__ == "__main__" and sys.argv[1:2] == ["v2"]:
    from reference_v2 import main
    del sys.argv[1]
    main()
elif __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("model", type=Path)
    p.add_argument("records", type=Path)
    p.add_argument("--model-sha256", required=True, help="independently frozen digest")
    a = p.parse_args()
    data = a.model.read_bytes()
    check(
        sha256(data).hexdigest() == digest(a.model_sha256),
        "frozen model digest mismatch",
    )
    print(
        json.dumps(
            evaluate(json.loads(data), json.loads(a.records.read_bytes())), indent=2
        )
    )
