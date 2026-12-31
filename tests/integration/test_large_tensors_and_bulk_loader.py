"""End-to-end tests for 16M tensor cap, heap allocation, bulk loader, and direct tensor read."""
from pathlib import Path
import os
import platform
import shutil
import struct
import subprocess
import sys
import tempfile

root = Path(sys.argv[1]).resolve()
build = Path(sys.argv[2]).resolve()
sdk = Path(sys.argv[3]).resolve() if len(sys.argv) > 3 else None

sys_name = platform.system()
is_windows = sys_name == "Windows" or sys_name.startswith(("MINGW", "MSYS", "CYGWIN"))
is_darwin = sys_name == "Darwin"
exe_suffix = ".exe" if is_windows else ""

compiler = build / ("short_hand" + exe_suffix)
clang = os.environ.get("SHORTHAND_LLVM_CLANG", "clang++")
llvm_dis = os.environ.get("SHORTHAND_LLVM_DIS") or shutil.which("llvm-dis-18") or shutil.which("llvm-dis") or "llvm-dis"

env = dict(os.environ)
if sdk is not None:
    if is_windows:
        env["PATH"] = str(sdk / "lib") + os.pathsep + str(sdk / "bin") + os.pathsep + env.get("PATH", "")
    elif is_darwin:
        env["DYLD_LIBRARY_PATH"] = str(sdk / "lib") + ":" + env.get("DYLD_LIBRARY_PATH", "")
    else:
        env["LD_LIBRARY_PATH"] = str(sdk / "lib") + ":" + env.get("LD_LIBRARY_PATH", "")
env["ORT_DISABLE_TELEMETRY"] = "1"

checks = 0


def varint(n):
    out = bytearray()
    while n >= 0x80:
        out.append((n & 0x7F) | 0x80)
        n >>= 7
    out.append(n)
    return bytes(out)


def field_varint(field, val):
    return varint((field << 3) | 0) + varint(val)


def field_bytes(field, data):
    return varint((field << 3) | 2) + varint(len(data)) + data


def build_identity_onnx(dims):
    shape = b"".join(field_bytes(1, field_varint(1, d)) for d in dims)
    tensor_type = field_varint(1, 1) + field_bytes(2, shape)
    type_proto = field_bytes(1, tensor_type)
    vi_x = field_bytes(1, b"x") + field_bytes(2, type_proto)
    vi_y = field_bytes(1, b"y") + field_bytes(2, type_proto)
    node = field_bytes(1, b"x") + field_bytes(2, b"y") + field_bytes(4, b"Identity")
    graph = (
        field_bytes(1, node)
        + field_bytes(2, b"identity_graph")
        + field_bytes(11, vi_x)
        + field_bytes(12, vi_y)
    )
    opset = field_varint(2, 13)
    return field_varint(1, 7) + field_bytes(7, graph) + field_bytes(8, opset)


def has_mlir_backend(work):
    probe = work / "mlir_probe.short"
    probe.write_text("int ok; ok = 1; print ok;\n")
    r = subprocess.run([str(compiler), str(probe), "compile-mlir", "--output", str(work / "mlir_probe.ll")],
                       cwd=work, env=env, text=True, capture_output=True, check=False)
    return r.returncode == 0


def run(work, *args, stdin_text=None, success=True):
    global checks
    result = subprocess.run(list(map(str, args)), cwd=work, env=env,
                            input=stdin_text, text=True, capture_output=True, timeout=90, check=False)
    checks += 1
    assert result.returncode >= 0 and (result.returncode == 0) == success, (
        args, result.returncode, result.stdout, result.stderr)
    return result


def compile_and_run_all(work, name, code, expected="", stdin_text=None, error=None, check_no_static_array=None):
    src = work / f"{name}.short"
    src.write_text("int guard_var;\n" + code)

    # 1. Interpreter
    res = run(work, compiler, src, "run", stdin_text=stdin_text, success=error is None)
    stdout = "".join(line for line in res.stdout.splitlines(keepends=True)
                     if not line.startswith("Registered model "))
    if error:
        assert error in res.stderr, (name, "interpreter", res.stderr)
    else:
        assert stdout == expected, (name, "interpreter", repr(stdout), repr(expected))

    # 2. LLVM compile-bc (and MLIR compile-mlir if enabled)
    modes = [("compile-bc", ".bc")]
    if mlir_enabled:
        modes.append(("compile-mlir", ".ll"))

    link_libs = [build / "libshorthand_runtime.a"]
    if sdk is not None:
        link_libs += ["-L", sdk / "lib", "-lonnxruntime"]
    link_libs += ["-pthread"]
    if is_windows:
        link_libs.append("-fuse-ld=lld")
    elif is_darwin:
        darwin_sdk = os.environ.get("SDKROOT") or subprocess.check_output(
            ["xcrun", "--show-sdk-path"], text=True, timeout=20
        ).strip()
        if darwin_sdk:
            link_libs.extend(["-isysroot", darwin_sdk])

    for mode, suffix in modes:
        ir = work / f"{name}{suffix}"
        run(work, compiler, src, mode, "--output", ir)
        if check_no_static_array is not None:
            if suffix == ".bc":
                ll_text = run(work, llvm_dis, ir, "-o", "-").stdout
            else:
                ll_text = ir.read_text()
            assert check_no_static_array not in ll_text, (
                f"Expected heap allocation, found static global {check_no_static_array} in {mode} IR"
            )
        for opt in ("-O0", "-O2"):
            exe = work / f"{name}{suffix}{opt}{exe_suffix}"
            run(work, clang, ir, opt, *link_libs, "-o", exe)
            r = run(work, exe, stdin_text=stdin_text, success=error is None)
            if error:
                assert error in r.stderr, (name, mode, opt, r.stderr)
            else:
                assert r.stdout == expected, (name, mode, opt, repr(r.stdout), repr(expected))


def reject_compile(work, name, code):
    src = work / f"{name}.short"
    src.write_text("int guard_var;\n" + code)
    modes = ["run", "compile-bc"] + (["compile-mlir"] if mlir_enabled else [])
    for mode in modes:
        r = run(work, compiler, src, mode, success=False)
        assert r.returncode != 0, (name, mode)


with tempfile.TemporaryDirectory(prefix="shorthand-16m-test-") as tmp:
    work = Path(tmp)
    mlir_enabled = has_mlir_backend(work)

    # AC1: 1,3,224,224 (150,528 elements) FP32 tensor declare, index, and real ONNX infer
    if sdk is not None:
        imagenet_onnx = work / "imagenet_id.onnx"
        imagenet_onnx.write_bytes(build_identity_onnx([1, 3, 224, 224]))
        imagenet_code = f'''
model imagenet_id {{
  format onnx; path "{imagenet_onnx.as_posix()}"; task "identity"; precision float;
  input_shape "1,3,224,224"; output_shape "1,3,224,224";
  backend_preference onnxruntime_cpu; compact false;
  quality_guardrail accuracy >= 1;
}};
tensor img fp32 "1,3,224,224";
tensor out fp32 "1,3,224,224";
img[0] = 1.25;
img[75264] = -3.5;
img[150527] = 9.75;
infer imagenet_id(img) -> out;
print out[0], out[75264], out[150527];
'''
        compile_and_run_all(
            work,
            "imagenet_150528",
            imagenet_code,
            expected="1.25 -3.5 9.75\n",
            check_no_static_array="[150528 x float]",
        )

    # AC2: 115,008-float dataset bulk load (CSV text + raw FP32 binary) + direct `read tensor[i];`
    n_dataset = 115008
    values = [(i % 97) * 0.25 - 12.0 for i in range(n_dataset)]
    csv_path = work / "dataset_115008.csv"
    # Mix commas and newlines to exercise delimited text parsing.
    rows = []
    for start in range(0, n_dataset, 16):
        rows.append(",".join(f"{v:.2f}" for v in values[start:start + 16]))
    csv_path.write_text("\n".join(rows) + "\n")

    bin_path = work / "dataset_115008.bin"
    bin_path.write_bytes(struct.pack(f"<{n_dataset}f", *values))

    bulk_and_read_code = f'''
tensor ds_csv fp32 "115008";
tensor ds_bin fp32 "115008";
load_tensor(ds_csv, "{csv_path.as_posix()}");
load_tensor ds_bin, "{bin_path.as_posix()}", "bin";
print ds_csv[0], ds_csv[100], ds_csv[115007];
print ds_bin[0], ds_bin[100], ds_bin[115007];
read ds_csv[0];
read ds_bin[115007];
print ds_csv[0], ds_bin[115007];
'''
    expected_v0 = f"{values[0]:g}"
    expected_v100 = f"{values[100]:g}"
    expected_vlast = f"{values[-1]:g}"
    expected_bulk = (
        f"{expected_v0} {expected_v100} {expected_vlast}\n"
        f"{expected_v0} {expected_v100} {expected_vlast}\n"
        f"42.5 -7.25\n"
    )
    compile_and_run_all(
        work,
        "bulk_115008_and_direct_read",
        bulk_and_read_code,
        expected=expected_bulk,
        stdin_text="42.5\n-7.25\n",
        check_no_static_array="[115008 x float]",
    )

    # Direct `read` into tensor element out-of-FP32-range rejection
    compile_and_run_all(
        work,
        "read_tensor_overflow",
        'tensor t fp32 "2"; read t[1]; print t[1];',
        stdin_text="1e40\n",
        error="SHD7004",
    )

    # Negative bulk loader tests: wrong count, NaN, trailing binary bytes, missing file, bad format
    short_csv = work / "short.csv"
    short_csv.write_text("1.0, 2.0\n")
    compile_and_run_all(
        work,
        "load_wrong_count",
        f'tensor t fp32 "3"; load_tensor(t, "{short_csv.as_posix()}");',
        error="SHD7004",
    )

    nan_csv = work / "nan.csv"
    nan_csv.write_text("1.0, nan, 3.0\n")
    compile_and_run_all(
        work,
        "load_nan",
        f'tensor t fp32 "3"; load_tensor(t, "{nan_csv.as_posix()}");',
        error="SHD7004",
    )

    bad_bin = work / "bad.bin"
    bad_bin.write_bytes(struct.pack("<3f", 1.0, 2.0, 3.0) + b"\x00")
    compile_and_run_all(
        work,
        "load_bad_bin_size",
        f'tensor t fp32 "3"; load_tensor(t, "{bad_bin.as_posix()}", "bin");',
        error="SHD7004",
    )

    compile_and_run_all(
        work,
        "load_missing_file",
        f'tensor t fp32 "2"; load_tensor(t, "{(work / "does_not_exist.csv").as_posix()}");',
        error="SHD7004",
    )

    compile_and_run_all(
        work,
        "bad_load_format",
        f'tensor t fp32 "2"; load_tensor(t, "{short_csv.as_posix()}", "json");',
        error="SHD7004",
    )

    # Compile-time cap checks: > 16,777,216 elements rejected when used as value tensor; inline initializer > 65,536 rejected
    reject_compile(work, "exceed_16m", 'tensor huge fp32 "16777217"; print huge[0];')
    reject_compile(work, "exceed_16m_nd", 'tensor huge fp32 "4096,4097"; print huge[0];')
    reject_compile(work, "exceed_16m_load", f'tensor huge fp32 "16777217"; load_tensor(huge, "{short_csv.as_posix()}");')
    reject_compile(work, "exceed_inline_65k", 'tensor big fp32 "65537" = [' + ",".join(["1"] * 65537) + "];")

print(f"PASS large tensors (150,528 ImageNet), heap allocation, 115,008 bulk loader, and direct tensor read ({checks} commands)")
