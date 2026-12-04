"""Simulate both virtual cores from the identical dynamic Lackey byte stream."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
from hashlib import sha256
from build import digest


def simulate(exe, input_path, oracle_path, simulator):
    # Separate process output from Valgrind's tracing stream. A crash or wrong
    # prediction invalidates the simulation even if a partial stream parses.
    with (
        tempfile.TemporaryFile() as out,
        tempfile.TemporaryFile() as errors,
        input_path.open("rb") as inp,
    ):
        with subprocess.Popen(
            ["valgrind", "--tool=lackey", "--trace-mem=yes", "--log-fd=2", exe],
            stdin=inp,
            stdout=out,
            stderr=subprocess.PIPE,
        ) as trace:
            with subprocess.Popen(
                [simulator],
                stdin=subprocess.PIPE,
                stdout=subprocess.PIPE,
                stderr=errors,
            ) as model:
                h = sha256()
                try:
                    for block in iter(lambda: trace.stderr.read(128 * 1024), b""):
                        h.update(block)
                        model.stdin.write(block)
                    model.stdin.close()
                    answer = model.stdout.read()
                finally:
                    if model.poll() is None and not model.stdin.closed:
                        model.kill()
                        trace.kill()
                if trace.wait() or model.wait():
                    errors.seek(0)
                    raise ValueError(
                        "trace/simulation failed: " + errors.read(300).decode()
                    )
        out.seek(0)
        if out.read() != oracle_path.read_bytes():
            raise ValueError("incorrect simulated output")
    return dict(
        binary_sha256=digest(exe),
        oracle_sha256=digest(oracle_path),
        input_sha256=digest(input_path),
        trace_sha256=h.hexdigest(),
        simulator_sha256=digest(simulator),
        virtual=json.loads(answer),
        physical_energy_claim=False,
    )


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    for arg in ("executable", "input", "oracle", "simulator"):
        p.add_argument(arg, type=Path)
    a = p.parse_args()
    print(
        json.dumps(
            simulate(a.executable.resolve(), a.input, a.oracle, a.simulator.resolve()),
            sort_keys=True,
        )
    )
