#include "OpenVINOBackend.h"
#include "../AI_Telemetry.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <sstream>
#include <string>

#if SHORTHAND_HAS_OPENVINO
#if defined(__has_include)
#if __has_include(<openvino/openvino.hpp>)
#define SHORTHAND_OPENVINO_NATIVE_HEADERS 1
#include <openvino/openvino.hpp>
#else
#define SHORTHAND_OPENVINO_NATIVE_HEADERS 0
#endif
#else
#define SHORTHAND_OPENVINO_NATIVE_HEADERS 0
#endif
#else
#define SHORTHAND_OPENVINO_NATIVE_HEADERS 0
#endif

#if !SHORTHAND_OPENVINO_NATIVE_HEADERS && SHORTHAND_HAS_OPENVINO && SHORTHAND_HAS_ONNXRUNTIME
#define SHORTHAND_OPENVINO_ORT_EP 1
#include <onnxruntime_cxx_api.h>
#else
#define SHORTHAND_OPENVINO_ORT_EP 0
#endif

namespace shorthand::ai {
namespace {

[[maybe_unused]] std::string stripQuotes(std::string value) {
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
        return value.substr(1, value.size() - 2);
    }
    return value;
}

[[maybe_unused]] std::string normalizeDeviceTarget(std::string device) {
    std::transform(device.begin(), device.end(), device.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    if (device == "GPU" || device == "NPU" || device == "CPU")
        return device;
    return "CPU";
}

#if SHORTHAND_OPENVINO_ORT_EP
bool ortOpenVinoProviderAvailable() {
    try {
        const auto providers = Ort::GetAvailableProviders();
        for (const auto &p : providers) {
            if (p == "OpenVINOExecutionProvider")
                return true;
        }
    } catch (...) {
        return false;
    }
    return false;
}
#endif

#if SHORTHAND_OPENVINO_NATIVE_HEADERS
class OpenVINOPreparedSession final : public PreparedInference {
  public:
    OpenVINOPreparedSession(const ModelSpec &model, const InferenceConfiguration &config)
        : target_device_(normalizeDeviceTarget(config.target_device)) {
        const std::string path = stripQuotes(model.path);
        if (path.empty())
            throw std::runtime_error("missing_model_path");
        ov::Core core;
        auto ov_model = core.read_model(path);
        ov::AnyMap properties;
        if (target_device_ == "CPU" && config.threads > 0) {
            properties[ov::inference_num_threads.name()] = static_cast<int32_t>(config.threads);
        }
        compiled_ = core.compile_model(ov_model, target_device_, properties);
        request_ = compiled_.create_infer_request();
        in_spec_ = model.input;
        out_spec_ = model.output;
        if (in_spec_.shape.empty()) {
            const auto &shape = compiled_.input().get_shape();
            in_spec_.shape.assign(shape.begin(), shape.end());
            in_spec_.element_count = productOfShape(in_spec_.shape);
        }
        if (out_spec_.shape.empty()) {
            const auto &shape = compiled_.output().get_shape();
            out_spec_.shape.assign(shape.begin(), shape.end());
            out_spec_.element_count = productOfShape(out_spec_.shape);
        }
    }

    TensorSpec inputSpec() const override { return in_spec_; }
    TensorSpec outputSpec() const override { return out_spec_; }
    std::string runtimeVersion() const override { return ov::get_openvino_version().buildNumber; }

    InferenceResult run(const TensorBuffer &input) override {
        InferenceResult r;
        r.backend = BackendKind::OpenVINO;
        r.backend_name = "openvino";
        r.provider_name = "openvino_" + target_device_;
        TelemetryTimer timer("openvino", "prepared_inference");
        if (!validateInputMatchesShape(input) || !input.f32Data() || input.f32Size() == 0) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "input_shape_mismatch";
            const auto rec = timer.finish("invalid_input", r.reason, input.f32Size(), 0);
            r.latency_ns = rec.latency_ns;
            r.telemetry_json_fragment = telemetryToJson(rec);
            return r;
        }
        try {
            ov::Shape ov_shape;
            ov_shape.reserve(input.spec.shape.size());
            for (int64_t d : input.spec.shape)
                ov_shape.push_back(static_cast<size_t>(d));
            ov::Tensor in_tensor(ov::element::f32, ov_shape, const_cast<float *>(input.f32Data()));
            request_.set_input_tensor(in_tensor);
            request_.infer();
            auto out_tensor = request_.get_output_tensor();
            const float *out_data = out_tensor.data<const float>();
            const size_t out_count = out_tensor.get_size();
            r.output_f32.assign(out_data, out_data + out_count);
            r.output_elements = out_count;
            r.status = InferenceStatus::Success;
            r.reason = "executed";
            const auto rec = timer.finish("success", r.reason, input.f32Size(), out_count);
            r.latency_ns = rec.latency_ns;
            r.input_elements = rec.input_elements;
            r.telemetry_json_fragment = telemetryToJson(rec);
            return r;
        } catch (const std::exception &ex) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = std::string("openvino_exception:") + ex.what();
            const auto rec = timer.finish("runtime_error", r.reason, input.f32Size(), 0);
            r.latency_ns = rec.latency_ns;
            r.telemetry_json_fragment = telemetryToJson(rec);
            return r;
        }
    }

  private:
    std::string target_device_;
    ov::CompiledModel compiled_;
    ov::InferRequest request_;
    TensorSpec in_spec_, out_spec_;
};
#endif

} // namespace

BackendKind OpenVINOBackend::kind() const { return BackendKind::OpenVINO; }
std::string OpenVINOBackend::name() const { return "openvino"; }

BackendCapabilities OpenVINOBackend::capabilities() const {
    BackendCapabilities c;
    c.kind = kind();
    c.name = name();
    c.supports_openvino_ir = true;
    c.supports_onnx = true;
    c.supported_precisions = {"float32", "float16", "int8"};
#if SHORTHAND_OPENVINO_NATIVE_HEADERS
    c.available = true;
#elif SHORTHAND_OPENVINO_ORT_EP
    if (ortOpenVinoProviderAvailable()) {
        c.available = true;
    } else {
        c.available = false;
        c.unavailable_reason = "OpenVINO SDK detected but direct execution is not yet enabled";
    }
#elif SHORTHAND_HAS_OPENVINO
    c.available = false;
    c.unavailable_reason = "OpenVINO SDK detected but direct execution is not yet enabled";
#else
    c.available = false;
    c.unavailable_reason =
        "openvino backend not built. Set SDK root and enable the matching SHORTHAND_ENABLE option.";
#endif
    return c;
}

bool OpenVINOBackend::canLoad(const ModelSpec &m) const {
    auto c = capabilities();
    return c.available && backendSupportsFormat(c, m.format);
}

std::unique_ptr<PreparedInference> OpenVINOBackend::prepare(const ModelSpec &model,
                                                            const InferenceConfiguration &config,
                                                            std::string &error) {
#if SHORTHAND_OPENVINO_NATIVE_HEADERS
    try {
        auto session = std::make_unique<OpenVINOPreparedSession>(model, config);
        error.clear();
        return session;
    } catch (const std::exception &ex) {
        error = ex.what();
        return nullptr;
    }
#else
    (void)model;
    (void)config;
    error = capabilities().unavailable_reason;
    return nullptr;
#endif
}

InferenceResult OpenVINOBackend::infer(const ModelSpec &model, const TensorBuffer &input) {
    InferenceResult r;
    r.backend = kind();
    r.backend_name = name();
    r.provider_name = "openvino";
#if SHORTHAND_OPENVINO_NATIVE_HEADERS
    InferenceConfiguration config;
    std::string error;
    auto session = prepare(model, config, error);
    if (!session) {
        r.status = InferenceStatus::RuntimeError;
        r.reason = error.empty() ? "openvino_prepare_failed" : error;
        return r;
    }
    return session->run(input);
#else
    (void)model;
    (void)input;
    r.status = InferenceStatus::BackendUnavailable;
    r.reason = capabilities().unavailable_reason;
    return r;
#endif
}

} // namespace shorthand::ai
