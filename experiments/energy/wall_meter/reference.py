#!/usr/bin/env python3
"""Check a public physical control run independently of the Shorthand workload."""
import argparse
import json
import lzma
from pathlib import Path
import re

from analyze import DOMAINS, WALL, PACKAGE, Trace, fetch, provider_phase_total, read_responses, require

RUN = '206a8d86-5afe-4f02-af07-a4f0e91c257d'
REVISION = 'c585a365c1394b4b4322837e075b6f6f7e4aeea4'


def compact(raw, hashes):
    m = raw['run']
    meta = {k: m[k] for k in ('id', 'machine_id', 'commit_hash', 'uri', 'failed', 'gmt_hash', 'phases')}
    names = {p['name'] for p in meta['phases'] if not p['name'].startswith('[')}
    stats = {name: {'data': {k:v for k,v in phase['data'].items() if k in DOMAINS}}
             for name, phase in raw['stats']['data'].items() if name in names}
    receipts = {}
    for entry in raw['logs']['gcb-alpine-sysbench']:
        match = re.search(r'total number of events:\s*(\d+)', entry.get('stdout') or '')
        if match:
            receipts[entry['flow']] = int(match[1])
    return dict(source_response_sha256=hashes, run=meta, stats={'data':stats}, event_counts=receipts,
                measurements=[row for row in raw['measurements'] if row[2] in DOMAINS])


def replay(data):
    meta, stats, rows = data['run'], data['stats'], data['measurements']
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
            result.append(dict(metric=metric, phase=phase['name'], start_us=phase['start'], end_us=phase['end'],
                               lo_uJ=lo, provider_total_uJ=ref, hi_uJ=hi,
                               sysbench_events=data['event_counts'].get(phase['name'])))
    require(len(result) == 18, 'expected nine named phases and two meters')
    return dict(run_id=RUN, source_commit=REVISION, measurement_software_commit=meta['gmt_hash'],
                machine_id=7, description='Independent control workload. The denominator is sysbench events.',
                raw_sha256=data['source_response_sha256'], checks=result)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('raw', type=Path, nargs='?')
    p.add_argument('--fetch', action='store_true')
    p.add_argument('--save-archive', type=Path)
    a = p.parse_args()
    if a.fetch:
        if a.raw is None:
            p.error('--fetch requires a new raw directory')
        fetch(RUN, a.raw)
    if a.raw:
        archive = compact(*read_responses(a.raw))
    else:
        archive = json.loads(lzma.decompress(Path(__file__).with_name('reference-evidence.json.xz').read_bytes()))
    result = replay(archive)
    if a.save_archive:
        a.save_archive.write_bytes(lzma.compress(json.dumps(archive, sort_keys=True, separators=(',', ':')).encode()))
    print(json.dumps(result, indent=2))
