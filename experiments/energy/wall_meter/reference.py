#!/usr/bin/env python3
"""Check a public physical control run independently of the Shorthand workload."""
import argparse
import hashlib
import json
from pathlib import Path
import re

from analyze import WALL, PACKAGE, Trace, fetch, provider_phase_total, require

RUN = '206a8d86-5afe-4f02-af07-a4f0e91c257d'
REVISION = 'c585a365c1394b4b4322837e075b6f6f7e4aeea4'


def replay(raw):
    def read(name):
        return json.loads((raw / (name + '.json')).read_bytes())['data']
    meta, stats, rows, logs = [read(k) for k in ('run', 'stats', 'measurements', 'logs')]
    require(meta['id'] == RUN and meta['machine_id'] == 7 and meta['commit_hash'] == REVISION
            and meta['uri'] == 'https://github.com/green-coding-solutions/measurement-control-workload'
            and meta['failed'] is False, 'wrong control run')
    result = []
    for metric in (WALL, PACKAGE):
        trace = Trace(rows, metric)
        for phase in meta['phases']:
            if phase['name'].startswith('['):
                continue  # Aggregate runtime excludes gaps between named phases.
            lo, hi = trace.bounds(phase['start'], phase['end'])
            ref = provider_phase_total(stats, metric, phase['name'], RUN)
            require(lo <= ref <= hi, 'phase total outside bounds')
            entries = [e for e in logs['gcb-alpine-sysbench'] if e.get('flow') == phase['name']]
            events = None
            for entry in entries:
                m = re.search(r'total number of events:\s*(\d+)', entry.get('stdout') or '')
                if m:
                    events = int(m[1])
            result.append(dict(metric=metric, phase=phase['name'], start_us=phase['start'], end_us=phase['end'],
                               lo_uJ=lo, provider_total_uJ=ref, hi_uJ=hi, sysbench_events=events))
    require(len(result) == 18, 'expected nine named phases and two meters')
    return dict(run_id=RUN, source_commit=REVISION, measurement_software_commit=meta['gmt_hash'],
                machine_id=7, description='Independent control workload. The denominator is sysbench events.',
                raw_sha256={k: hashlib.sha256((raw/(k+'.json')).read_bytes()).hexdigest()
                            for k in ('run', 'stats', 'measurements', 'logs')}, checks=result)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('raw', type=Path)
    p.add_argument('--fetch', action='store_true')
    a = p.parse_args()
    if a.fetch:
        fetch(RUN, a.raw)
    print(json.dumps(replay(a.raw), indent=2))
