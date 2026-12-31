#include "ai_runtime/AI_Runtime.h"
#include "runtime/ShorthandRuntime.h"
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void check(bool condition, const char *reason) {
    if (!condition)
        throw std::runtime_error(reason);
}

void replaceFile(const char *source, const char *destination) {
    std::ifstream in(source, std::ios::binary);
    std::ofstream out(destination, std::ios::binary | std::ios::trunc);
    out << in.rdbuf();
    check(bool(out), "fixture_copy_failed");
}

void runCAbi(const char *model_path, int iterations, bool inject_read) {
    check(!short_runtime_reset(), "reset_failed");
    check(!short_ai_register_model("m", "onnx", model_path, "warm_no_reread", "float32", "1,1",
                                   "1,1", "onnxruntime_cpu"),
          "register_model_failed");
    check(!short_ai_register_tensor("x", "float32", "1,1", "2", "1"), "register_input_failed");
    check(!short_ai_register_tensor("y", "float32", "1,1", "2", "1"), "register_output_failed");

    float in = 5.0f;
    float out = -999.0f;
    int count = -1;
    check(!short_ai_infer_f32("m", "x", &in, 1, "y", &out, 1, &count), "cold_infer_failed");
    check(count == 1 && std::abs(out - in) < 1e-5f, "cold_output_mismatch");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"hit\":false") != nullptr,
          "expected_cold_miss");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"preparations\":1") != nullptr,
          "expected_prep_1");

    std::cout << "WARM_BEGIN\n" << std::flush;
    for (int i = 0; i < iterations; ++i) {
        if (inject_read) {
            std::ifstream file(model_path, std::ios::binary);
            check(file.get() >= 0, "injected_read_failed");
        }
        in = static_cast<float>((i % 97) - 48);
        out = -999.0f;
        count = -1;
        check(!short_ai_infer_f32("m", "x", &in, 1, "y", &out, 1, &count), "warm_infer_failed");
        check(count == 1 && std::abs(out - in) < 1e-5f, "warm_output_mismatch");
    }
    std::cout << "WARM_END\n" << std::flush;

    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"hit\":true") != nullptr,
          "expected_warm_hit");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"preparations\":1") != nullptr,
          "unexpected_repreparation");
}

void runCppRuntime(const char *model_path, int iterations) {
    shorthand::ai::AIRuntime runtime;
    shorthand::ai::PreparedInferenceCache cache;
    shorthand::ai::ModelSpec model;
    model.name = "m";
    model.path = model_path;
    model.format = shorthand::ai::ModelFormat::Onnx;
    model.task = "warm_no_reread";
    model.precision = "float32";
    model.input.name = "X";
    model.input.element_type = shorthand::ai::ElementType::Float32;
    model.input.shape = {1, 1};
    model.input.element_count = 1;
    model.output = model.input;
    model.output.name = "Y";
    model.backend_preference = {shorthand::ai::BackendKind::OnnxRuntimeCPU};
    model.allow_fallback = false;

    shorthand::ai::TensorBuffer input;
    input.spec = model.input;
    input.f32_data = {5.0f};
    float out = -999.0f;

    auto cold = runtime.inferCachedInto(model, input, cache, &out, 1);
    check(cold.status == shorthand::ai::InferenceStatus::Success && std::abs(out - 5.0f) < 1e-5f,
          "cpp_cold_failed");
    check(cache.preparations() == 1, "cpp_cold_prep_count");

    std::cout << "WARM_BEGIN\n" << std::flush;
    for (int i = 0; i < iterations; ++i) {
        input.f32_data[0] = static_cast<float>((i % 97) - 48);
        out = -999.0f;
        auto warm = runtime.inferCachedInto(model, input, cache, &out, 1);
        check(warm.status == shorthand::ai::InferenceStatus::Success &&
                  std::abs(out - input.f32_data[0]) < 1e-5f,
              "cpp_warm_failed");
        check(warm.evidence_json_fragment.find("\"hit\":true") != std::string::npos,
              "cpp_expected_hit");
    }
    std::cout << "WARM_END\n" << std::flush;
    check(cache.preparations() == 1, "cpp_unexpected_repreparation");
}

void runPreservedMtimeReplacement(const char *identity_path, const char *negative_path,
                                  const char *mutable_path) {
    replaceFile(identity_path, mutable_path);
    check(!short_runtime_reset(), "reset_failed");
    check(!short_ai_register_model("m", "onnx", mutable_path, "replace_test", "float32", "1,1",
                                   "1,1", "onnxruntime_cpu"),
          "register_model_failed");
    check(!short_ai_register_tensor("x", "float32", "1,1", "2", "1"), "register_input_failed");
    check(!short_ai_register_tensor("y", "float32", "1,1", "2", "1"), "register_output_failed");

    float in = 7.0f, out = -999.0f;
    int count = -1;
    check(!short_ai_infer_f32("m", "x", &in, 1, "y", &out, 1, &count) && count == 1 && out == 7.0f,
          "initial_infer");
    check(!short_ai_infer_f32("m", "x", &in, 1, "y", &out, 1, &count) && count == 1 && out == 7.0f,
          "warm_infer");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"hit\":true") != nullptr,
          "expected_hit");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"preparations\":1") != nullptr,
          "expected_prep_1");

    const auto original_mtime = std::filesystem::last_write_time(mutable_path);
    replaceFile(negative_path, mutable_path);
    std::filesystem::last_write_time(mutable_path, original_mtime);

    check(!short_ai_infer_f32("m", "x", &in, 1, "y", &out, 1, &count) && count == 1 && out == -7.0f,
          "replaced_model_output");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"hit\":false") != nullptr,
          "replaced_model_must_miss");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"preparations\":2") != nullptr,
          "expected_prep_2");

    check(!short_ai_infer_f32("m", "x", &in, 1, "y", &out, 1, &count) && count == 1 && out == -7.0f,
          "replaced_model_warm");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"hit\":true") != nullptr,
          "expected_hit_after_reload");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"preparations\":2") != nullptr,
          "expected_prep_2_after_reload");
}

} // namespace

int main(int argc, char **argv) {
    try {
        check(argc >= 3, "usage: test MODE ...");
        const std::string mode = argv[1];
        if (mode == "c_abi") {
            check(argc == 4, "usage: test c_abi MODEL ITERATIONS");
            runCAbi(argv[2], std::stoi(argv[3]), false);
        } else if (mode == "injected_read") {
            check(argc == 4, "usage: test injected_read MODEL ITERATIONS");
            runCAbi(argv[2], std::stoi(argv[3]), true);
        } else if (mode == "cpp_runtime") {
            check(argc == 4, "usage: test cpp_runtime MODEL ITERATIONS");
            runCppRuntime(argv[2], std::stoi(argv[3]));
        } else if (mode == "preserved_mtime") {
            check(argc == 5, "usage: test preserved_mtime IDENTITY NEGATIVE MUTABLE");
            runPreservedMtimeReplacement(argv[2], argv[3], argv[4]);
        } else {
            throw std::runtime_error("unknown_mode");
        }
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
