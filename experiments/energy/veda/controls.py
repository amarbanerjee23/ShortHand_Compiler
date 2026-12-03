#!/usr/bin/env python3
"""Exercise the Cachegrind front end on output-equivalent x86-64 controls."""
import argparse
import json
import shutil
import subprocess
import tempfile
from pathlib import Path

from collect import GEOMETRIES, summary

# One data load and three other instructions per iteration. The assembler
# knows the loop counts. No loader or shared runtime contributes instructions.
ASM = """
.bss
.balign 64
buf: .skip 65536
.text
.global _start
_start:
  mov $ROUNDS, %ecx
  lea buf(%rip), %rsi
loop_body:
  mov (%rsi), %eax
  add $64, %rsi
  dec %ecx
  jne loop_body
  mov $60, %eax
  xor %edi, %edi
  syscall
"""
# Optimizing compiler can evaluate the closed-form sum. The result remains an
# executable correctness condition whose failure yields a nonzero exit code.
CPP = """
extern "C" void _start() {
    unsigned sum = 0;
    for (unsigned i = 0; i < 1000; ++i) sum += i;
    long status = sum == 499500 ? 0 : 1;
    asm volatile("syscall" : : "a"(60L), "D"(status) : "rcx","r11","memory");
    __builtin_unreachable();
}
"""


def run(valgrind, cc, cxx):
    with tempfile.TemporaryDirectory() as d:
        root = Path(d)
        def profile(name):
            path = root / (name + ".cg")
            subprocess.run([valgrind, "--tool=cachegrind", "--cache-sim=yes", "--branch-sim=yes",
                            *GEOMETRIES["small"], f"--cachegrind-out-file={path}", str(root / name)],
                           check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            return summary(path.read_text().splitlines(), GEOMETRIES["small"])

        asm = root / "loop.S"
        asm.write_text(ASM)
        for name, rounds in [("short", 8), ("extra", 1000)]:
            subprocess.run([cc, "-nostdlib", "-static", "-Wl,--build-id=none", f"-DROUNDS={rounds}",
                            str(asm), "-o", str(root / name)], check=True)
        shutil.copy2(root / "short", root / "alias")
        short, extra, alias, repeat = map(profile, ("short", "extra", "alias", "short"))
        if short != alias or short != repeat:
            raise ValueError("name or repeat changed static control")
        if (short["Ir"] != 37 or extra["Ir"] != 4005 or extra["Dr"] - short["Dr"] != 992
                or extra["D1mr"] - short["D1mr"] != 992):
            raise ValueError("instruction, load or cold-line miss count disagrees with analytic control")
        cpp = root / "sum.cpp"
        cpp.write_text(CPP)
        for opt in ("O0", "O2"):
            subprocess.run([cxx, "-nostdlib", "-static", "-fno-stack-protector", "-" + opt,
                            str(cpp), "-o", str(root / opt)], check=True)
        before, after = map(profile, ("O0", "O2"))
        if after["Ir"] >= before["Ir"]:
            raise ValueError("failed optimized-code control")
        return dict(identical_and_renamed_match=True, short_Ir=short["Ir"], extra_Ir=extra["Ir"],
                    extra_loads=extra["Dr"]-short["Dr"], extra_L1_read_misses=extra["D1mr"]-short["D1mr"],
                    unoptimized_Ir=before["Ir"], optimized_Ir=after["Ir"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--valgrind", default="valgrind")
    parser.add_argument("--cc", default="cc")
    parser.add_argument("--cxx", default="c++")
    args = parser.parse_args()
    print(json.dumps(run(args.valgrind, args.cc, args.cxx), sort_keys=True))
