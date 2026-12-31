"""End-to-end tests for typed multi-IO inference across grammar, SemanticAnalyzer, Interpreter, LLVM IR/native runtime, OnnxArtifact, and OnnxPreparedSession."""
import argparse
import os
import pathlib
import struct
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests/ai_energy"))
from onnx_fixture import integer, message

ONNX_FLOAT = 1
ONNX_UINT8 = 2
ONNX_INT8 = 3
ONNX_INT32 = 6
ONNX_INT64 = 7
ONNX_BOOL = 9


def typed_value_info(name, elem_type, shape):
    dims = b"".join(message(1, integer(1, n)) for n in shape)
    tensor_type = integer(1, elem_type) + message(2, dims)
    return message(1, name) + message(2, message(1, tensor_type))


def raw_tensor(name, elem_type, dims, raw_bytes):
    out = b"".join(integer(1, d) for d in dims)
    out += integer(2, elem_type)
    out += message(8, name)
    out += message(9, raw_bytes)
    return out


def attr_int(name, val):
    # AttributeProto: name=1, i=3, type=20 (INT=2)
    return message(1, name) + integer(3, val) + integer(20, 2)


def build_model(graph):
    return integer(1, 9) + message(7, graph) + message(8, integer(2, 13))


def write_quantized_qdq_model(path):
    scale = raw_tensor("scale", ONNX_FLOAT, [], struct.pack("<f", 0.5))
    zp = raw_tensor("zp", ONNX_INT8, [], struct.pack("<b", 0))
    n1 = message(1, "X") + message(1, "scale") + message(1, "zp") + message(2, "X_q") + message(4, "QuantizeLinear")
    n2 = message(1, "X_q") + message(1, "scale") + message(1, "zp") + message(2, "Y") + message(4, "DequantizeLinear")
    graph = (
        message(1, n1)
        + message(1, n2)
        + message(2, "quantized_qdq")
        + message(5, scale)
        + message(5, zp)
        + message(11, typed_value_info("X", ONNX_FLOAT, [1, 4]))
        + message(12, typed_value_info("Y", ONNX_FLOAT, [1, 4]))
    )
    path.write_bytes(build_model(graph))


def write_multi_io_nlp_model(path):
    n1 = message(1, "input_ids") + message(1, "attention_mask") + message(2, "logits") + message(4, "Add")
    n2 = message(1, "input_ids") + message(1, "attention_mask") + message(2, "masked") + message(4, "Mul")
    n3 = (
        message(1, "masked")
        + message(2, "hidden_states")
        + message(4, "Cast")
        + message(5, attr_int("to", ONNX_FLOAT))
    )
    graph = (
        message(1, n1)
        + message(1, n2)
        + message(1, n3)
        + message(2, "multi_io_nlp")
        + message(11, typed_value_info("input_ids", ONNX_INT64, [1, 4]))
        + message(11, typed_value_info("attention_mask", ONNX_INT64, [1, 4]))
        + message(12, typed_value_info("logits", ONNX_INT64, [1, 4]))
        + message(12, typed_value_info("hidden_states", ONNX_FLOAT, [1, 4]))
    )
    path.write_bytes(build_model(graph))


def write_identity_model(path, elem_type, shape):
    node = message(1, "X") + message(2, "Y") + message(4, "Identity")
    graph = (
        message(1, node)
        + message(2, f"identity_{elem_type}")
        + message(11, typed_value_info("X", elem_type, shape))
        + message(12, typed_value_info("Y", elem_type, shape))
    )
    path.write_bytes(build_model(graph))


def run_short_program(short_hand, build, sdk, work, name, source, expected_substrings, expect_ir_needle=None):
    src_path = work / f"{name}.short"
    src_path.write_text(source)

    # 1. Interpreter path
    interp = subprocess.run(
        [str(short_hand), str(src_path), "run"],
        cwd=str(work),
        capture_output=True,
        text=True,
        timeout=60,
        check=False,
    )
    if interp.returncode != 0:
        raise AssertionError(
            f"[{name}] interpreter failed (rc={interp.returncode})\nstdout:\n{interp.stdout}\nstderr:\n{interp.stderr}"
        )
    for needle in expected_substrings:
        if needle not in interp.stdout:
            raise AssertionError(
                f"[{name}] interpreter output missing {needle!r}\nstdout:\n{interp.stdout}\nstderr:\n{interp.stderr}"
            )

    # 2. LLVM IR + compiled native path
    comp = subprocess.run(
        [str(short_hand), str(src_path), "compile"],
        cwd=str(work),
        capture_output=True,
        text=True,
        timeout=60,
        check=False,
    )
    if comp.returncode != 0:
        raise AssertionError(
            f"[{name}] compile failed (rc={comp.returncode})\nstdout:\n{comp.stdout}\nstderr:\n{comp.stderr}"
        )
    ir_path = work / f"{name}.ir"
    ir_text = ir_path.read_text()
    if expect_ir_needle and expect_ir_needle not in ir_text:
        raise AssertionError(f"[{name}] generated LLVM IR missing expected symbol {expect_ir_needle!r}")

    clang = os.environ.get("CXX", "clang++-18")
    exe_path = work / f"{name}_native"
    subprocess.run(
        [
            clang,
            "-x",
            "ir",
            str(ir_path),
            "-x",
            "none",
            str(build / "libshorthand_runtime.a"),
            f"-L{sdk / 'lib'}",
            f"-Wl,-rpath,{sdk / 'lib'}",
            "-lonnxruntime",
            "-pthread",
            "-lm",
            "-o",
            str(exe_path),
        ],
        cwd=str(work),
        check=True,
        timeout=120,
    )
    native = subprocess.run(
        [str(exe_path)],
        cwd=str(work),
        capture_output=True,
        text=True,
        check=True,
        timeout=60,
    )
    for needle in expected_substrings:
        if needle not in native.stdout:
            raise AssertionError(
                f"[{name}] native output missing {needle!r}\nstdout:\n{native.stdout}\nstderr:\n{native.stderr}"
            )


def run_semantic_negative(short_hand, work, name, source, expected_error_fragment):
    src_path = work / f"neg_{name}.short"
    src_path.write_text(source)
    proc = subprocess.run(
        [str(short_hand), str(src_path), "compile"],
        cwd=str(work),
        capture_output=True,
        text=True,
        timeout=60,
        check=False,
    )
    combined = proc.stdout + "\n" + proc.stderr
    if proc.returncode == 0:
        raise AssertionError(f"[neg_{name}] expected SemanticAnalyzer rejection, but compile succeeded!\n{combined}")
    if expected_error_fragment not in combined:
        raise AssertionError(
            f"[neg_{name}] expected diagnostic containing {expected_error_fragment!r}, got:\n{combined}"
        )


def run_cpp_runtime_tests(build, sdk, work):
    cpp_src = r'''
#include "ai_runtime/AI_Runtime.h"
#include "ai_runtime/OnnxArtifact.h"
#include "ai_runtime/backends/OnnxRuntimeBackend.h"
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace shorthand::ai;

void check(bool cond, const char *msg) {
    if (!cond) throw std::runtime_error(msg);
}

int main(int argc, char **argv) {
    check(argc == 2, "usage: cpp_test work_dir");
    const std::filesystem::path dir(argv[1]);

    // 1. Capabilities match all 6 executed CPU types.
    OnnxRuntimeBackend backend;
    auto caps = backend.capabilities();
    check(caps.available, "ort_backend_not_available");
    const std::vector<std::string> expected_precisions = {"float32", "int8", "uint8", "int32", "int64", "bool"};
    check(caps.supported_precisions == expected_precisions, "capabilities_precisions_mismatch");

    // 2. OnnxArtifact inspection: allow_non_fp32=true accepts quantized QDQ, false rejects it.
    const auto qdq_path = dir / "quantized_qdq.onnx";
    bool rejected_fp32_only = false;
    try {
        (void)inspectOnnxExternalFiles(qdq_path.string(), 64ULL * 1024ULL * 1024ULL, false);
    } catch (const std::exception &ex) {
        rejected_fp32_only = std::string(ex.what()).find("qualification_model_contains_") != std::string::npos;
    }
    check(rejected_fp32_only, "fp32_only_inspection_did_not_reject_qdq");
    auto qdq_files = inspectOnnxExternalFiles(qdq_path.string(), 64ULL * 1024ULL * 1024ULL, true);
    check(qdq_files.empty(), "qdq_unexpected_external_files");

    // 3. OnnxPreparedSession multi-IO int64 -> (int64, float32) + named binding order.
    AIRuntime runtime;
    ModelSpec multi_model;
    multi_model.name = "nlp";
    multi_model.path = (dir / "multi_io_nlp.onnx").string();
    multi_model.format = ModelFormat::Onnx;
    multi_model.precision = "int64";
    multi_model.backend_preference = {BackendKind::OnnxRuntimeCPU};
    multi_model.allow_fallback = false;

    InferenceConfiguration cfg;
    std::string err;
    auto session = runtime.prepare(multi_model, cfg, err);
    check(session != nullptr, ("prepare_multi_io_failed:" + err).c_str());
    check(session->inputSpecs().size() == 2, "prepared_input_specs_count");
    check(session->outputSpecs().size() == 2, "prepared_output_specs_count");
    check(session->inputSpecs()[0].element_type == ElementType::Int64, "prepared_in0_dtype");
    check(session->inputSpecs()[1].element_type == ElementType::Int64, "prepared_in1_dtype");
    check(session->outputSpecs()[0].element_type == ElementType::Int64, "prepared_out0_dtype");
    check(session->outputSpecs()[1].element_type == ElementType::Float32, "prepared_out1_dtype");

    TensorBuffer ids;
    ids.spec.name = "input_ids";
    ids.spec.element_type = ElementType::Int64;
    ids.spec.shape = {1, 4};
    ids.spec.element_count = 4;
    ids.i64_data = {10, 20, 30, 40};

    TensorBuffer mask;
    mask.spec.name = "attention_mask";
    mask.spec.element_type = ElementType::Int64;
    mask.spec.shape = {1, 4};
    mask.spec.element_count = 4;
    mask.i64_data = {1, 1, 0, 1};

    // Pass reversed order by name to test named binding resolution!
    auto multi_res = session->runMulti({mask, ids});
    check(multi_res.status == InferenceStatus::Success, ("runMulti_failed:" + multi_res.reason).c_str());
    check(multi_res.outputs.size() == 2, "runMulti_output_count");
    check(multi_res.outputs[0].i64_data == std::vector<int64_t>({11, 21, 30, 41}), "runMulti_logits_mismatch");
    check(multi_res.outputs[1].f32_data.size() == 4 &&
          std::abs(multi_res.outputs[1].f32_data[0] - 10.0f) < 1e-5f &&
          std::abs(multi_res.outputs[1].f32_data[1] - 20.0f) < 1e-5f &&
          std::abs(multi_res.outputs[1].f32_data[2] - 0.0f) < 1e-5f &&
          std::abs(multi_res.outputs[1].f32_data[3] - 40.0f) < 1e-5f,
          "runMulti_hidden_states_mismatch");

    // 4. Prepared session execution across all 6 advertised CPU element types.
    auto runIdentity = [&](const std::string &filename, const std::string &prec, const TensorBuffer &in) {
        ModelSpec m;
        m.name = "id_" + prec;
        m.path = (dir / filename).string();
        m.format = ModelFormat::Onnx;
        m.precision = prec;
        m.backend_preference = {BackendKind::OnnxRuntimeCPU};
        m.allow_fallback = false;
        std::string e;
        auto s = runtime.prepare(m, InferenceConfiguration{}, e);
        check(s != nullptr, ("prepare_" + prec + "_failed:" + e).c_str());
        auto r = s->run(in);
        check(r.status == InferenceStatus::Success, ("run_" + prec + "_failed:" + r.reason).c_str());
        return r;
    };

    {
        TensorBuffer b;
        b.spec.element_type = ElementType::Float32; b.spec.shape = {1, 4}; b.spec.element_count = 4;
        b.f32_data = {1.5f, -2.5f, 3.0f, 0.25f};
        auto r = runIdentity("id_float32.onnx", "float32", b);
        check(r.output_f32 == b.f32_data, "id_float32_mismatch");
    }
    {
        TensorBuffer b;
        b.spec.element_type = ElementType::Int8; b.spec.shape = {1, 4}; b.spec.element_count = 4;
        b.i8_data = {-128, -1, 0, 127};
        auto r = runIdentity("id_int8.onnx", "int8", b);
        check(r.outputs.size() == 1 && r.outputs[0].i8_data == b.i8_data, "id_int8_mismatch");
    }
    {
        TensorBuffer b;
        b.spec.element_type = ElementType::UInt8; b.spec.shape = {1, 4}; b.spec.element_count = 4;
        b.u8_data = {0, 1, 128, 255};
        auto r = runIdentity("id_uint8.onnx", "uint8", b);
        check(r.outputs.size() == 1 && r.outputs[0].u8_data == b.u8_data, "id_uint8_mismatch");
    }
    {
        TensorBuffer b;
        b.spec.element_type = ElementType::Int32; b.spec.shape = {1, 4}; b.spec.element_count = 4;
        b.i32_data = {-100000, 0, 42, 2000000};
        auto r = runIdentity("id_int32.onnx", "int32", b);
        check(r.outputs.size() == 1 && r.outputs[0].i32_data == b.i32_data, "id_int32_mismatch");
    }
    {
        TensorBuffer b;
        b.spec.element_type = ElementType::Int64; b.spec.shape = {1, 4}; b.spec.element_count = 4;
        b.i64_data = {-9000000000LL, 0, 7, 9000000000LL};
        auto r = runIdentity("id_int64.onnx", "int64", b);
        check(r.outputs.size() == 1 && r.outputs[0].i64_data == b.i64_data, "id_int64_mismatch");
    }
    {
        TensorBuffer b;
        b.spec.element_type = ElementType::Bool; b.spec.shape = {1, 4}; b.spec.element_count = 4;
        b.bool_data = {1, 0, 1, 0};
        auto r = runIdentity("id_bool.onnx", "bool", b);
        check(r.outputs.size() == 1 && r.outputs[0].bool_data == b.bool_data, "id_bool_mismatch");
    }

    std::cout << "PASS C++ capabilities, OnnxArtifact QDQ inspection, OnnxPreparedSession multi-IO and all 6 CPU dtypes\n";
    return 0;
}
'''
    cpp_path = work / "test_typed_multi_io_cpp.cpp"
    cpp_path.write_text(cpp_src)
    exe_path = work / "test_typed_multi_io_cpp"
    clang = os.environ.get("CXX", "clang++-18")
    subprocess.run(
        [
            clang,
            "-std=c++17",
            "-O2",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-pthread",
            "-DSHORTHAND_HAS_ONNXRUNTIME=1",
            "-I" + str(ROOT / "Compiler_new_ws/Short_Hand/src"),
            "-I" + str(sdk / "include"),
            str(cpp_path),
            str(ROOT / "Compiler_new_ws/Short_Hand/src/ai_runtime/OnnxArtifact.cpp"),
            str(build / "libshorthand_runtime.a"),
            f"-L{sdk / 'lib'}",
            f"-Wl,-rpath,{sdk / 'lib'}",
            "-lonnxruntime",
            "-o",
            str(exe_path),
        ],
        check=True,
        timeout=120,
    )
    subprocess.run([str(exe_path), str(work)], check=True, timeout=60)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=pathlib.Path, required=True)
    parser.add_argument("--sdk", type=pathlib.Path, required=True)
    args = parser.parse_args()
    build, sdk = args.build.resolve(), args.sdk.resolve()
    short_hand = build / "short_hand"

    with tempfile.TemporaryDirectory(prefix="shorthand-typed-multi-io-") as tmp:
        work = pathlib.Path(tmp)
        qdq_model = work / "quantized_qdq.onnx"
        nlp_model = work / "multi_io_nlp.onnx"
        write_quantized_qdq_model(qdq_model)
        write_multi_io_nlp_model(nlp_model)
        for name, dtype in [
            ("id_float32.onnx", ONNX_FLOAT),
            ("id_int8.onnx", ONNX_INT8),
            ("id_uint8.onnx", ONNX_UINT8),
            ("id_int32.onnx", ONNX_INT32),
            ("id_int64.onnx", ONNX_INT64),
            ("id_bool.onnx", ONNX_BOOL),
        ]:
            write_identity_model(work / name, dtype, [1, 4])

        # 1. C++ runtime, capabilities, OnnxArtifact, OnnxPreparedSession across all 6 dtypes + multi-IO
        run_cpp_runtime_tests(build, sdk, work)

        # 2. Quantized int8 QDQ ONNX model (Interpreter + Compiled Native)
        run_short_program(
            short_hand,
            build,
            sdk,
            work,
            "quantized_qdq",
            f'''
int dummy;
model qdq {{
    format onnx;
    path "{qdq_model}";
    task "quantized_qdq";
    precision int8;
    input_shape "1,4";
    output_shape "1,4";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor x float "1,4" = [1.2, -2.3, 3.6, 0.0];
tensor y float "1,4" = [0.0, 0.0, 0.0, 0.0];
infer qdq(x) -> y;
print y[0], y[1], y[2], y[3];
''',
            expected_substrings=["1", "-2.5", "3.5", "0"],
        )
        print("PASS quantized int8 QDQ ONNX model (Interpreter + Compiled Native)")

        # 3. Direct int8 tensor IO ONNX model (Interpreter + Compiled Native)
        run_short_program(
            short_hand,
            build,
            sdk,
            work,
            "typed_int8_io",
            f'''
int dummy;
model id8 {{
    format onnx;
    path "{work / 'id_int8.onnx'}";
    task "identity_int8";
    precision int8;
    input_shape "1,4";
    output_shape "1,4";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor x int8 "1,4" = [-12, 0, 7, 125];
tensor y int8 "1,4" = [0, 0, 0, 0];
infer id8(x) -> y;
print y[0], y[1], y[2], y[3];
''',
            expected_substrings=["-12", "0", "7", "125"],
            expect_ir_needle="shorthand_ai_infer_typed",
        )
        print("PASS direct int8 tensor IO (Interpreter + Compiled Native)")

        # 4. Multi-input int64 (input_ids, attention_mask) -> Multi-output (logits, hidden_states)
        run_short_program(
            short_hand,
            build,
            sdk,
            work,
            "multi_io_nlp",
            f'''
int dummy;
model transformer {{
    format onnx;
    path "{nlp_model}";
    task "nlp_multi_io";
    precision int64;
    input_shape "1,4";
    input_shape "1,4";
    output_shape "1,4";
    output_shape "1,4";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor input_ids int64 "1,4" = [10, 20, 30, 40];
tensor attention_mask int64 "1,4" = [1, 1, 0, 1];
tensor logits int64 "1,4" = [0, 0, 0, 0];
tensor hidden_states float "1,4" = [0.0, 0.0, 0.0, 0.0];
infer transformer(input_ids, attention_mask) -> (logits, hidden_states);
print logits[0], logits[1], logits[2], logits[3];
print hidden_states[0], hidden_states[1], hidden_states[2], hidden_states[3];
''',
            expected_substrings=["11", "21", "30", "41", "10", "20", "0", "40"],
            expect_ir_needle="shorthand_ai_infer_typed",
        )
        print("PASS multi-IO int64 (input_ids, attention_mask) -> (logits, hidden_states) (Interpreter + Compiled Native)")

        # 5. Model with omitted input_shape / output_shape (relies on ONNX graph metadata)
        run_short_program(
            short_hand,
            build,
            sdk,
            work,
            "omitted_shapes",
            f'''
int dummy;
model auto_nlp {{
    format onnx;
    path "{nlp_model}";
    task "nlp_omitted_shapes";
    precision int64;
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor input_ids int64 "1,4" = [5, 6, 7, 8];
tensor attention_mask int64 "1,4" = [1, 0, 1, 0];
tensor logits int64 "1,4" = [0, 0, 0, 0];
tensor hidden_states float "1,4" = [0.0, 0.0, 0.0, 0.0];
infer auto_nlp(input_ids, attention_mask) -> (logits, hidden_states);
print logits[0], logits[1], logits[2], logits[3];
print hidden_states[0], hidden_states[1], hidden_states[2], hidden_states[3];
''',
            expected_substrings=["6", "6", "8", "8", "5", "0", "7", "0"],
            expect_ir_needle="shorthand_ai_infer_typed",
        )
        print("PASS ONNX model with omitted input_shape/output_shape (Interpreter + Compiled Native)")

        # 6. Backward-compatible single-IO float32 uses short_ai_infer_f32 fast path
        run_short_program(
            short_hand,
            build,
            sdk,
            work,
            "compat_f32",
            f'''
int dummy;
model f32_id {{
    format onnx;
    path "{work / 'id_float32.onnx'}";
    task "identity_f32";
    precision fp32;
    input_shape "1,4";
    output_shape "1,4";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor x fp32 "1,4" = [1.5, 2.5, 3.5, 4.5];
tensor y fp32 "1,4" = [0.0, 0.0, 0.0, 0.0];
infer f32_id(x) -> y;
print y[0], y[1], y[2], y[3];
''',
            expected_substrings=["1.5", "2.5", "3.5", "4.5"],
            expect_ir_needle="short_ai_infer_f32",
        )
        print("PASS backward-compatible single-IO float32 uses short_ai_infer_f32 fast path")

        # 7. SemanticAnalyzer negative tests
        run_semantic_negative(
            short_hand,
            work,
            "input_count_mismatch",
            f'''
int dummy;
model m {{
    format onnx;
    path "{nlp_model}";
    task "nlp";
    precision int64;
    input_shape "1,4";
    input_shape "1,4";
    output_shape "1,4";
    output_shape "1,4";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor a int64 "1,4" = [1, 2, 3, 4];
tensor o1 int64 "1,4" = [0, 0, 0, 0];
tensor o2 float "1,4" = [0.0, 0.0, 0.0, 0.0];
infer m(a) -> (o1, o2);
''',
            "input tensor(s) but model",
        )
        run_semantic_negative(
            short_hand,
            work,
            "output_count_mismatch",
            f'''
int dummy;
model m {{
    format onnx;
    path "{nlp_model}";
    task "nlp";
    precision int64;
    input_shape "1,4";
    input_shape "1,4";
    output_shape "1,4";
    output_shape "1,4";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor a int64 "1,4" = [1, 2, 3, 4];
tensor b int64 "1,4" = [1, 1, 1, 1];
tensor o1 int64 "1,4" = [0, 0, 0, 0];
infer m(a, b) -> o1;
''',
            "output tensor(s) but model",
        )
        run_semantic_negative(
            short_hand,
            work,
            "shape_mismatch",
            f'''
int dummy;
model m {{
    format onnx;
    path "{work / 'id_int8.onnx'}";
    task "id";
    precision int8;
    input_shape "1,4";
    output_shape "1,4";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor a int8 "1,8" = [1, 2, 3, 4, 5, 6, 7, 8];
tensor o int8 "1,4" = [0, 0, 0, 0];
infer m(a) -> o;
''',
            "shape",
        )
        run_semantic_negative(
            short_hand,
            work,
            "unsupported_element_type",
            f'''
int dummy;
model m {{
    format onnx;
    path "{work / 'id_float32.onnx'}";
    task "id";
    precision fp16;
    input_shape "1,4";
    output_shape "1,4";
    backend_preference onnxruntime_cpu;
    quality_guardrail accuracy >= 1;
}};
tensor a fp16 "1,4" = [1.0, 2.0, 3.0, 4.0];
tensor o fp16 "1,4" = [0.0, 0.0, 0.0, 0.0];
infer m(a) -> o;
''',
            "static CPU input and output tensors",
        )
        print("PASS SemanticAnalyzer negative tests (input count, output count, shape, element type)")
        print("ALL TYPED MULTI-IO TESTS PASSED")


if __name__ == "__main__":
    main()
