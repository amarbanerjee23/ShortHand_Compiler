#!/usr/bin/env python3
"""Freeze verified native_inference_comparison build outputs for the lab."""
import argparse
import hashlib
import json
import lzma
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
SOURCES = {'shorthand': 'classifier.short', 'c11': 'c11.c', 'cpp17': 'cpp17.cpp',
           'rust': 'rust.rs', 'go': 'go.go'}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def freeze(capture, output):
    plan = json.loads((capture / 'plan.json').read_text())
    output.mkdir(parents=True, exist_ok=False)
    build = capture / 'build'
    fixture = capture / 'r20'
    expected = json.loads((fixture / 'expected.json').read_text())
    oracle = ('\n'.join(map(str, expected['predictions'] + [expected['checksum']])) + '\n').encode()
    meta = dict(source_revision=plan['revision'], compiler_sha256=plan['compiler_sha256'],
                versions=plan['versions'], lowering=plan['lowering'],
                llvm_ir_sha256=digest((build / 'classifier.ir').read_bytes()),
                model_sha256=digest((fixture / 'model.json').read_bytes()),
                strip_version=subprocess.check_output(['strip', '--version'], text=True).splitlines()[0],
                targets={})
    with tempfile.TemporaryDirectory() as temp:
        for name, source in SOURCES.items():
            original = build / (name + '.bin')
            target = Path(temp) / name
            subprocess.run(['strip', '--strip-all', '-o', target, original], check=True)
            with (fixture / 'input.txt').open('rb') as stream:
                actual = subprocess.check_output([target], stdin=stream, timeout=60)
            if actual != oracle:
                raise ValueError(f'{name}: incorrect predictions')
            data = target.read_bytes()
            (output / (name + '.xz')).write_bytes(lzma.compress(data, preset=6))
            meta['targets'][name] = dict(source=source, source_sha256=digest((build / source).read_bytes()),
                                         original_elf_sha256=digest(original.read_bytes()), elf_sha256=digest(data))
    (output / 'manifest.json').write_text(json.dumps(meta, indent=2, sort_keys=True) + '\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    freeze(args.capture, args.output)
