"""Compile real Shorthand source and independently optimized C/C++ controls."""

import hashlib
import json
import lzma
import os
from pathlib import Path
import random
import shutil
import shlex
import subprocess

from fixtures import HERE
from plans import source, validate
from native import expert
from systems_languages_benchmark import write_c11_fp64_source, write_cpp17_fp64_source

FLAGS = ["-O3", "-g", "-fno-fast-math", "-ffp-contract=off", "-march=x86-64-v2"]
EXPERT_PEERS = ("gcc-c11", "clang-c11", "gcc-cpp17", "clang-cpp17")
PEERS = (*EXPERT_PEERS, "openblas-c11")


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def run(cmd, root, log, **opts):
    with (root / "build.log").open("ab") as out:
        out.write((log + " " + " ".join(map(str, cmd)) + "\n").encode())
        out.flush()
        subprocess.run(
            cmd, cwd=root, check=True, stdout=out, stderr=out, timeout=300, **opts
        )


def compile_plan(
    root, g, plan, passes, compiler, inline=False, original=None, lean=False
):
    name = "sh-" + plan + ("-direct" if inline else "") + ("-lean" if lean else "")
    path = root / (name + ".short")
    if original is None:
        path.write_text(source(g, plan, passes))
    else:
        shutil.copyfile(original, path)
    run([compiler, path, "compile-veda" if inline else "compile"], root, name)
    bitcode = path.with_suffix(".bc")
    args = ["clang++", *FLAGS, "-flto", "-fuse-ld=lld", bitcode]
    if inline:
        obj = root / "inline_input.o"
        run(
            ["clang", *FLAGS, "-flto", "-c", HERE / "inline_input.c", "-o", obj],
            root,
            name,
        )
        args.append(obj)
    if lean:
        args.append("-Wl,--as-needed")
    run([*args, "-o", name], root, name)
    return name


def build(root, g, passes, compiler, optdigits):
    validate(g)
    versions = {}
    for tool in (
        compiler,
        "clang",
        "clang++",
        "gcc",
        "g++",
        "llvm-profdata",
        "valgrind",
    ):
        if tool == compiler:
            continue
        versions[tool] = subprocess.check_output(
            [tool, "--version"], text=True
        ).splitlines()[0]
    candidates = [
        compile_plan(root, g, p, passes, compiler, inline)
        for p, inline in (
            ("materialized", False),
            ("fused", False),
            ("tiled", False),
            ("tiled", True),
        )
    ]
    candidates.append(
        compile_plan(root, g, "tiled", passes, compiler, inline=True, lean=True)
    )
    controls = []
    if optdigits:
        name = compile_plan(
            root, g, "original", passes, compiler, original=root / "classifier.short"
        )
        controls.append(name)
        for arm, gen, cc, ext in (
            ("c11", write_c11_fp64_source, "clang", "c"),
            ("cpp17", write_cpp17_fp64_source, "clang++", "cc"),
        ):
            path = root / ("standard-" + arm + "." + ext)
            gen(root / "model.json", path)
            name = "standard-" + arm
            run(
                [
                    cc,
                    *FLAGS,
                    "-std=" + ("c11" if arm == "c11" else "c++17"),
                    path,
                    "-o",
                    name,
                ],
                root,
                name,
            )
            controls.append(name)
        capsule = HERE.parent / "wall_meter/capsule"
        manifest = json.loads((capsule / "manifest.json").read_bytes())
        if manifest["model_sha256"] != digest(root / "model.json"):
            raise ValueError("frozen baseline model mismatch")
        for arm in ("c11", "cpp17", "shorthand"):
            path = root / ("frozen-" + arm)
            path.write_bytes(lzma.decompress((capsule / (arm + ".xz")).read_bytes()))
            if digest(path) != manifest["targets"][arm]["elf_sha256"]:
                raise ValueError("frozen binary mismatch")
            path.chmod(0o755)
            controls.append(path.name)
    rng = random.Random(511)
    training = (
        str(passes)
        + "\n"
        + " ".join(str(rng.randrange(17)) for _ in range(g["rows"] * g["inputs"]))
        + "\n"
    ).encode()
    (root / "pgo-training.txt").write_bytes(training)
    for name in EXPERT_PEERS:
        vendor, lang = name.split("-")
        iscpp = lang == "cpp17"
        cc = (
            {"gcc": "g++", "clang": "clang++"}
            if iscpp
            else {"gcc": "gcc", "clang": "clang"}
        )[vendor]
        src = root / (name + (".cpp" if iscpp else ".c"))
        src.write_text(expert(g, passes))
        args = [
            cc,
            "-D_GNU_SOURCE",
            *FLAGS,
            "-std=" + ("c++17" if iscpp else "c11"),
            "-flto",
            "-Wl,--as-needed",
        ]
        profile_build(root, vendor, name, args, src, training)
    versions["openblas"] = build_blas(root, g, passes, FLAGS)
    return candidates, list(PEERS) + controls, versions


def profile_build(root, vendor, name, args, src, training):
    """Train this exact source and output path in a fresh profile directory."""
    args = list(args)
    if vendor == "clang":
        args.append("-fuse-ld=lld")
    profile = root / ("pgo-" + name)
    profile.mkdir()
    if vendor == "clang":
        raw = profile / "train.profraw"
        run([*args, "-fprofile-instr-generate", src, "-o", name], root, name)
        run(
            [root / name],
            root,
            name,
            input=training,
            env=dict(os.environ, LLVM_PROFILE_FILE=str(raw)),
        )
        run(
            ["llvm-profdata", "merge", raw, "-o", profile / "train.profdata"],
            root,
            name,
        )
        use = "-fprofile-instr-use=" + str(profile / "train.profdata")
    else:
        run(
            [*args, "-fprofile-generate=" + str(profile), src, "-o", name],
            root,
            name,
        )
        run([root / name], root, name, input=training)
        args.append("-Werror=missing-profile")
        use = "-fprofile-use=" + str(profile)
    run([*args, use, src, "-o", name], root, name)


def build_blas(root, g, passes, flags):
    blas_src = root / "openblas-c11.c"
    blas_src.write_text(expert(g, passes, blas=True))
    pkg = lambda opt: subprocess.check_output(
        ["pkg-config", opt, "openblas"], text=True
    ).strip()
    version = pkg("--modversion")
    run(
        [
            "gcc",
            "-D_GNU_SOURCE",
            *flags,
            "-std=c11",
            *shlex.split(pkg("--cflags")),
            blas_src,
            *shlex.split(pkg("--libs")),
            "-o",
            "openblas-c11",
        ],
        root,
        "openblas-c11",
    )
    return version
