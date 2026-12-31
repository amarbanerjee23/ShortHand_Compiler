"""Entire held-out dataset through actual ShortHand source and generated LLVM."""
import json
import os
import pathlib
import platform
import subprocess
import sys
import tempfile
root, compiler, tool = map(pathlib.Path, sys.argv[1:4])
exe_suffix = '.exe' if (platform.system() == 'Windows' or platform.system().startswith(('MINGW', 'MSYS', 'CYGWIN'))) else ''
sys.path.insert(0, str(root / 'scripts'))
from create_digit_application_fixture import create, read_split
flags = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer'] if os.environ.get('SHORTHAND_MLIR_SANITIZERS') == 'ON' else []
if exe_suffix:
    flags.append('-fuse-ld=lld')
elif sys.platform == 'darwin':
    darwin_sdk = os.environ.get('SDKROOT') or subprocess.check_output(['xcrun', '--show-sdk-path'], text=True, timeout=20).strip()
    if darwin_sdk:
        flags.extend(['-isysroot', darwin_sdk])
def run(*args, stdin=None):
    r = subprocess.run(list(map(str, args)), input=stdin, text=True, capture_output=True, timeout=120,
                       env=dict(os.environ, ORT_DISABLE_TELEMETRY='1'), check=False)
    assert r.returncode == 0 and not any(s in r.stderr for s in ('AddressSanitizer', 'LeakSanitizer', 'runtime error:')), (args, r.returncode, r.stderr)
    return r.stdout
with tempfile.TemporaryDirectory(prefix='shorthand-real-digits-') as directory:
    work = pathlib.Path(directory)
    config = create(work)
    rows = read_split(root / 'tests/ai_application/data/optdigits.tes.csv')
    stdin = str(len(rows)) + '\n' + '\n'.join(' '.join(map(str, r[:-1])) for r in rows) + '\n'
    run(tool, 'application', config, work / 'native.json')
    expected = json.loads((work / 'native.json').read_text())['predictions']
    reference = [int(v) for v in run(compiler, work / 'digits.short', 'run', stdin=stdin).split()]
    assert reference == expected and sum(p == r[-1] for p, r in zip(reference, rows, strict=True)) >= .85 * len(rows)
    ir = work / 'digits.ll'
    run(compiler, work / 'digits.short', 'compile-mlir', '--output', ir)
    for optimization in ('-O0', '-O2'):
        digits_bin = work / ('digits' + exe_suffix)
        run(os.environ.get('SHORTHAND_LLVM_CLANG', 'clang++'), ir, optimization, *flags, '-o', digits_bin)
        assert [int(v) for v in run(digits_bin, stdin=stdin).split()] == expected
print('PASS 1797 real images: ShortHand interpreter, MLIR/LLVM O0/O2 and FP32 ONNX agree on all predictions')
