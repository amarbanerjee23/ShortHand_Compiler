#include "runtime/ImmutableModelInternal.h"
#include "runtime/ShorthandRuntime.h"

#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
namespace ai = shorthand::ai;
namespace iv = shorthand::runtime::immutable_v1;

void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

std::string readBytes(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    check(static_cast<bool>(in), "failed_to_open_model_fixture");
    return {std::istreambuf_iterator<char>(in), {}};
}

void runCachedInference(const std::string &model_path) {
    check(short_ai_register_tensor("x", "float32", "1", "1", "1") == SHORTHAND_RUNTIME_OK,
          "register_input_tensor_failed");
    check(short_ai_register_tensor("y", "float32", "1", "1", "1") == SHORTHAND_RUNTIME_OK,
          "register_output_tensor_failed");
    check(short_ai_register_model("identity_exit", "onnx", model_path.c_str(), "identity",
                                  "float32", "1", "1", "onnxruntime_cpu") == SHORTHAND_RUNTIME_OK,
          "register_model_failed");

    float input = 42.0f;
    float output = -1.0f;
    int count = -1;
    check(short_ai_infer_f32("identity_exit", "x", &input, 1, "y", &output, 1, &count) ==
              SHORTHAND_RUNTIME_OK,
          "first_cached_infer_failed");
    check(count == 1 && std::fabs(output - 42.0f) < 1e-5f, "first_cached_output_mismatch");

    input = 7.5f;
    output = -1.0f;
    count = -1;
    check(short_ai_infer_f32("identity_exit", "x", &input, 1, "y", &output, 1, &count) ==
              SHORTHAND_RUNTIME_OK,
          "second_cached_infer_failed");
    check(count == 1 && std::fabs(output - 7.5f) < 1e-5f, "second_cached_output_mismatch");
    check(std::strstr(short_runtime_last_infer_telemetry_json(), "\"hit\":true") != nullptr,
          "expected_prepared_cache_hit");
}

void runHandleInference(const std::string &model_path) {
    check(short_ai_register_tensor("hx", "float32", "1", "1", "1") == SHORTHAND_RUNTIME_OK,
          "register_handle_input_tensor_failed");
    check(short_ai_register_tensor("hy", "float32", "1", "1", "1") == SHORTHAND_RUNTIME_OK,
          "register_handle_output_tensor_failed");
    check(short_ai_register_model("identity_handle_exit", "onnx", model_path.c_str(), "identity",
                                  "float32", "1", "1", "onnxruntime_cpu") == SHORTHAND_RUNTIME_OK,
          "register_handle_model_failed");

    void *handle = nullptr;
    check(short_ai_prepare_handle("identity_handle_exit", "hx", "hy", &handle) ==
                  SHORTHAND_RUNTIME_OK &&
              handle != nullptr,
          "prepare_handle_failed");

    float input = 42.0f;
    float output = -1.0f;
    int count = -1;
    check(short_ai_infer_f32_handle(handle, &input, 1, &output, 1, &count) == SHORTHAND_RUNTIME_OK,
          "handle_infer_failed");
    check(count == 1 && std::fabs(output - 42.0f) < 1e-5f, "handle_output_mismatch");
}

void runImmutableInference(const std::string &model_path, const std::string &sha256) {
    const std::string bytes = readBytes(model_path);
    ai::ModelSpec spec;
    spec.name = "identity_immutable_exit";
    spec.path = "immutable-exit-teardown.onnx";
    spec.format = ai::ModelFormat::Onnx;
    spec.precision = "float32";
    spec.backend_preference = {ai::BackendKind::OnnxRuntimeCPU};
    spec.allow_fallback = false;
    spec.input.name = "X";
    spec.input.element_type = ai::ElementType::Float32;
    spec.input.shape = {1};
    spec.input.element_count = 1;
    spec.output = spec.input;
    spec.output.name = "Y";

    const auto binding = iv::bind(spec, bytes.data(), bytes.size(), sha256);
    check(binding.handle.generation != 0, binding.error.c_str());

    const float input = -13.25f;
    float output = 0.0f;
    const auto result = iv::infer(binding.handle, &input, 1, &output, 1);
    check(result.status == ai::InferenceStatus::Success && result.output_elements == 1,
          "immutable_infer_failed");
    check(std::fabs(output - input) < 1e-5f, "immutable_output_mismatch");
}
} // namespace

int main(int argc, char **argv) {
    try {
        check(
            argc == 4,
            "usage: test_onnx_exit_teardown <cached|handle|immutable|both> <model.onnx> <sha256>");
        const std::string mode = argv[1];
        const std::string model_path = argv[2];
        const std::string sha256 = argv[3];

        if (mode == "cached") {
            runCachedInference(model_path);
        } else if (mode == "handle") {
            runHandleInference(model_path);
        } else if (mode == "immutable") {
            runImmutableInference(model_path, sha256);
        } else if (mode == "both") {
            runCachedInference(model_path);
            runHandleInference(model_path);
            runImmutableInference(model_path, sha256);
        } else {
            throw std::runtime_error("unknown_mode");
        }

        // Intentionally exit without calling short_runtime_reset() or
        // immutable_v1::release() so process teardown destroys namespace-scope
        // prepared_cache and immutable_slot after ortEnv()'s local static.
        std::cout << "PASS onnx exit teardown mode=" << mode << "\n";
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "FAIL onnx exit teardown: " << ex.what() << "\n";
        return 1;
    }
}
