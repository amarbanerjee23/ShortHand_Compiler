#include "OpenVINOBackend.h"
#include "../AI_Telemetry.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <exception>
#include <filesystem>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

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

[[maybe_unused]] bool allFiniteF32(const float *data, size_t count) noexcept {
    if (!data)
        return count == 0;
    for (size_t i = 0; i < count; ++i) {
        if (!std::isfinite(data[i]))
            return false;
    }
    return true;
}

std::string nonEmptyReason(const std::string &primary, const char *fallback) {
    return primary.empty() ? std::string(fallback) : primary;
}

[[maybe_unused]] std::string nonEmptyWhat(const char *what, const char *fallback) {
    return (what != nullptr && what[0] != '\0') ? std::string(what) : std::string(fallback);
}

void attachTelemetry(InferenceResult &result, const TelemetryRecord &rec) {
    result.latency_ns = rec.latency_ns;
    result.input_elements = rec.input_elements;
    result.output_elements = rec.output_elements;
    result.measured_energy_kwh = rec.measured_energy_kwh;
    result.measured_energy_available = rec.measured_energy_available;
    result.telemetry_json_fragment = telemetryToJson(rec);
}

#if SHORTHAND_OPENVINO_ORT_EP
std::shared_ptr<Ort::Env> ortOpenVinoEnv() {
    static const std::shared_ptr<Ort::Env> env = [] {
        auto value =
            std::make_shared<Ort::Env>(ORT_LOGGING_LEVEL_WARNING, "shorthand_openvino_ort_ep");
        value->DisableTelemetryEvents();
        return value;
    }();
    return env;
}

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

std::string sessionInputName(Ort::Session &session, size_t index,
                             Ort::AllocatorWithDefaultOptions &allocator) {
#if ORT_API_VERSION >= 12
    auto allocated = session.GetInputNameAllocated(index, allocator);
    return allocated ? allocated.get() : "";
#else
    char *name = session.GetInputName(index, allocator);
    std::string out = name ? name : "";
    allocator.Free(name);
    return out;
#endif
}

std::string sessionOutputName(Ort::Session &session, size_t index,
                              Ort::AllocatorWithDefaultOptions &allocator) {
#if ORT_API_VERSION >= 12
    auto allocated = session.GetOutputNameAllocated(index, allocator);
    return allocated ? allocated.get() : "";
#else
    char *name = session.GetOutputName(index, allocator);
    std::string out = name ? name : "";
    allocator.Free(name);
    return out;
#endif
}

GraphOptimizationLevel toOrtGraphOptimizationLevel(const InferenceConfiguration &config) {
    GraphOptimizationLevel level = GraphOptimizationLevel::ORT_ENABLE_BASIC;
    switch (config.graph_optimization) {
    case GraphOptimizationPolicy::Basic:
        level = GraphOptimizationLevel::ORT_ENABLE_BASIC;
        break;
    case GraphOptimizationPolicy::Extended:
        level = GraphOptimizationLevel::ORT_ENABLE_EXTENDED;
        break;
    case GraphOptimizationPolicy::All:
        level = GraphOptimizationLevel::ORT_ENABLE_ALL;
        break;
    }
    if (config.graph_optimization_level == "disable") {
        level = GraphOptimizationLevel::ORT_DISABLE_ALL;
    } else if (config.graph_optimization_level == "extended" &&
               config.graph_optimization == GraphOptimizationPolicy::Basic) {
        level = GraphOptimizationLevel::ORT_ENABLE_EXTENDED;
    } else if (config.graph_optimization_level == "all" &&
               config.graph_optimization == GraphOptimizationPolicy::Basic) {
        level = GraphOptimizationLevel::ORT_ENABLE_ALL;
    }
    return level;
}

class OpenVINOOrtPreparedSession final : public PreparedInference {
  public:
    OpenVINOOrtPreparedSession(const ModelSpec &model, const InferenceConfiguration &config)
        : env_(ortOpenVinoEnv()), target_device_(normalizeDeviceTarget(config.target_device)),
          memory_(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault)) {
        if (!ortOpenVinoProviderAvailable()) {
            throw std::runtime_error("openvino_ort_provider_unavailable");
        }
        if (model.format != ModelFormat::Onnx) {
            throw std::runtime_error("openvino_ort_ep_requires_onnx_model");
        }
        const std::string path = stripQuotes(model.path);
        if (config.model_bytes.empty() && path.empty()) {
            throw std::runtime_error("missing_model_path");
        }

        Ort::SessionOptions session_options;
        const unsigned threads = config.threads > 0 ? config.threads : 1U;
        session_options.SetIntraOpNumThreads(static_cast<int>(threads));
        session_options.SetInterOpNumThreads(1);
        session_options.SetGraphOptimizationLevel(toOrtGraphOptimizationLevel(config));

#if ORT_API_VERSION >= 18
        std::unordered_map<std::string, std::string> ov_options;
        ov_options["device_type"] = target_device_;
        if (config.threads > 0) {
            ov_options["num_of_threads"] = std::to_string(config.threads);
        }
        session_options.AppendExecutionProvider_OpenVINO_V2(ov_options);
#else
        OrtOpenVINOProviderOptions ov_options{};
        ov_options.device_type = target_device_.c_str();
        if (config.threads > 0) {
            ov_options.num_of_threads = static_cast<size_t>(config.threads);
        }
        session_options.AppendExecutionProvider_OpenVINO(ov_options);
#endif

        if (!config.model_bytes.empty()) {
            session_ = std::make_unique<Ort::Session>(*env_, config.model_bytes.data(),
                                                      config.model_bytes.size(), session_options);
        } else {
            const auto native_path = std::filesystem::u8path(path);
            session_ = std::make_unique<Ort::Session>(*env_, native_path.c_str(), session_options);
        }

        if (session_->GetInputCount() == 0 || session_->GetOutputCount() == 0) {
            throw std::runtime_error("onnx_model_missing_input_or_output");
        }

        Ort::AllocatorWithDefaultOptions allocator;
        in_name_ = sessionInputName(*session_, 0, allocator);
        out_name_ = sessionOutputName(*session_, 0, allocator);
        if (in_name_.empty() || out_name_.empty()) {
            throw std::runtime_error("openvino_ort_failed_to_read_io_names");
        }

        in_spec_ = model.input;
        out_spec_ = model.output;
        if (in_spec_.name.empty()) {
            in_spec_.name = in_name_;
        }
        if (out_spec_.name.empty()) {
            out_spec_.name = out_name_;
        }
        if (in_spec_.element_type == ElementType::Unknown) {
            in_spec_.element_type = ElementType::Float32;
        }
        if (out_spec_.element_type == ElementType::Unknown) {
            out_spec_.element_type = ElementType::Float32;
        }
        if (in_spec_.shape.empty()) {
            auto in_info = session_->GetInputTypeInfo(0);
            in_spec_.shape = in_info.GetTensorTypeAndShapeInfo().GetShape();
            in_spec_.element_count = productOfShape(in_spec_.shape);
        }
        if (out_spec_.shape.empty()) {
            auto out_info = session_->GetOutputTypeInfo(0);
            out_spec_.shape = out_info.GetTensorTypeAndShapeInfo().GetShape();
            out_spec_.element_count = productOfShape(out_spec_.shape);
        }
    }

    TensorSpec inputSpec() const override { return in_spec_; }
    TensorSpec outputSpec() const override { return out_spec_; }
    std::string runtimeVersion() const override { return OrtGetApiBase()->GetVersionString(); }

    InferenceResult run(const TensorBuffer &input) override {
        InferenceResult r;
        r.backend = BackendKind::OpenVINO;
        r.backend_name = "openvino";
        r.provider_name = "OpenVINOExecutionProvider_" + target_device_;
        TelemetryTimer timer("openvino", "prepared_inference");

        if (!validateInputMatchesShape(input) || !input.f32Data() || input.f32Size() == 0) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "input_shape_mismatch";
            attachTelemetry(r, timer.finish("invalid_input", r.reason, input.f32Size(), 0));
            return r;
        }
        if (!allFiniteF32(input.f32Data(), input.f32Size())) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "nonfinite_float_input";
            r.output_f32.clear();
            attachTelemetry(r, timer.finish("invalid_input", r.reason, input.f32Size(), 0));
            return r;
        }

        try {
            std::vector<int64_t> input_shape = input.spec.shape;
            Ort::Value in_tensor = Ort::Value::CreateTensor<float>(
                memory_, const_cast<float *>(input.f32Data()), input.f32Size(), input_shape.data(),
                input_shape.size());
            const char *input_names[] = {in_name_.c_str()};
            const char *output_names[] = {out_name_.c_str()};
            auto output_tensors = session_->Run(Ort::RunOptions{nullptr}, input_names, &in_tensor,
                                                1, output_names, 1);

            if (output_tensors.empty() || !output_tensors.front().IsTensor()) {
                r.status = InferenceStatus::RuntimeError;
                r.reason = "openvino_ort_output_not_tensor";
                r.output_f32.clear();
                attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
                return r;
            }

            auto type_info = output_tensors.front().GetTensorTypeAndShapeInfo();
            if (type_info.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
                r.status = InferenceStatus::RuntimeError;
                r.reason = "openvino_ort_output_not_float32";
                r.output_f32.clear();
                attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
                return r;
            }

            const float *out_data = output_tensors.front().GetTensorData<float>();
            const size_t out_count = type_info.GetElementCount();
            if (!allFiniteF32(out_data, out_count)) {
                r.status = InferenceStatus::RuntimeError;
                r.reason = "nonfinite_float_output";
                r.output_f32.clear();
                r.output_shape.clear();
                attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
                return r;
            }

            r.output_f32.assign(out_data, out_data + out_count);
            r.output_shape = type_info.GetShape();
            r.status = InferenceStatus::Success;
            r.reason = "executed";
            attachTelemetry(r, timer.finish("success", r.reason, input.f32Size(), out_count));
            return r;
        } catch (const Ort::Exception &ex) {
            r.status = InferenceStatus::RuntimeError;
            r.output_f32.clear();
            r.output_shape.clear();
            r.reason = std::string("openvino_ort_exception:") + nonEmptyWhat(ex.what(), "unknown");
            attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        } catch (const std::exception &ex) {
            r.status = InferenceStatus::RuntimeError;
            r.output_f32.clear();
            r.output_shape.clear();
            r.reason = std::string("openvino_exception:") + nonEmptyWhat(ex.what(), "unknown");
            attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        } catch (...) {
            r.status = InferenceStatus::RuntimeError;
            r.output_f32.clear();
            r.output_shape.clear();
            r.reason = "openvino_unknown_exception";
            attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }
    }

  private:
    // Declare env_ first so reverse member destruction releases session_ and memory_ before
    // Ort::Env.
    std::shared_ptr<Ort::Env> env_;
    std::string target_device_;
    Ort::MemoryInfo memory_;
    std::unique_ptr<Ort::Session> session_;
    std::string in_name_;
    std::string out_name_;
    TensorSpec in_spec_;
    TensorSpec out_spec_;
};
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
        in_spec_ = model.input;
        out_spec_ = model.output;
        if (in_spec_.shape.empty()) {
            const auto shape = compiled_.input().get_shape();
            in_spec_.shape.assign(shape.begin(), shape.end());
            in_spec_.element_count = productOfShape(in_spec_.shape);
        }
        if (out_spec_.shape.empty()) {
            const auto shape = compiled_.output().get_shape();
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
            attachTelemetry(r, timer.finish("invalid_input", r.reason, input.f32Size(), 0));
            return r;
        }
        if (!allFiniteF32(input.f32Data(), input.f32Size())) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "nonfinite_float_input";
            r.output_f32.clear();
            attachTelemetry(r, timer.finish("invalid_input", r.reason, input.f32Size(), 0));
            return r;
        }
        try {
            PooledInferRequest pooled(pool_mutex_, request_pool_, compiled_);
            ov::InferRequest &request = pooled.get();
            ov::Shape ov_shape;
            ov_shape.reserve(input.spec.shape.size());
            for (int64_t d : input.spec.shape)
                ov_shape.push_back(static_cast<size_t>(d));
            ov::Tensor in_tensor(ov::element::f32, ov_shape, const_cast<float *>(input.f32Data()));
            request.set_input_tensor(in_tensor);
            request.infer();
            auto out_tensor = request.get_output_tensor();
            const float *out_data = out_tensor.data<const float>();
            const size_t out_count = out_tensor.get_size();
            if (!allFiniteF32(out_data, out_count)) {
                r.status = InferenceStatus::RuntimeError;
                r.reason = "nonfinite_float_output";
                r.output_f32.clear();
                attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
                return r;
            }
            r.output_f32.assign(out_data, out_data + out_count);
            r.status = InferenceStatus::Success;
            r.reason = "executed";
            attachTelemetry(r, timer.finish("success", r.reason, input.f32Size(), out_count));
            return r;
        } catch (const ov::Exception &ex) {
            r.status = InferenceStatus::RuntimeError;
            r.output_f32.clear();
            r.reason = std::string("openvino_exception:") + nonEmptyWhat(ex.what(), "unknown");
            attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        } catch (const std::exception &ex) {
            r.status = InferenceStatus::RuntimeError;
            r.output_f32.clear();
            r.reason = std::string("openvino_exception:") + nonEmptyWhat(ex.what(), "unknown");
            attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        } catch (...) {
            r.status = InferenceStatus::RuntimeError;
            r.output_f32.clear();
            r.reason = "openvino_unknown_exception";
            attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }
    }

  private:
    class PooledInferRequest {
      public:
        PooledInferRequest(std::mutex &mutex, std::vector<ov::InferRequest> &pool,
                           ov::CompiledModel &compiled)
            : mutex_(mutex), pool_(pool) {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!pool_.empty()) {
                request_ = std::move(pool_.back());
                pool_.pop_back();
            } else {
                request_ = compiled.create_infer_request();
            }
            acquired_ = true;
        }

        ~PooledInferRequest() {
            if (!acquired_)
                return;
            try {
                std::lock_guard<std::mutex> lock(mutex_);
                pool_.push_back(std::move(request_));
            } catch (...) {
                // Never propagate exceptions out of a destructor.
            }
        }

        PooledInferRequest(const PooledInferRequest &) = delete;
        PooledInferRequest &operator=(const PooledInferRequest &) = delete;

        ov::InferRequest &get() noexcept { return request_; }

      private:
        std::mutex &mutex_;
        std::vector<ov::InferRequest> &pool_;
        ov::InferRequest request_;
        bool acquired_ = false;
    };

    std::string target_device_;
    ov::CompiledModel compiled_;
    mutable std::mutex pool_mutex_;
    std::vector<ov::InferRequest> request_pool_;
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
    c.supports_openvino_ir = false;
    c.supports_onnx = true;
    if (ortOpenVinoProviderAvailable()) {
        c.available = true;
    } else {
        c.available = false;
        c.unavailable_reason =
            "ONNX Runtime OpenVINOExecutionProvider not available in this SDK/host.";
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
    } catch (const ov::Exception &ex) {
        error = nonEmptyWhat(ex.what(), "openvino_prepare_failed");
        return nullptr;
    } catch (const std::exception &ex) {
        error = nonEmptyWhat(ex.what(), "openvino_prepare_failed");
        return nullptr;
    } catch (...) {
        error = "openvino_prepare_unknown_exception";
        return nullptr;
    }
#elif SHORTHAND_OPENVINO_ORT_EP
    if (!ortOpenVinoProviderAvailable()) {
        error =
            nonEmptyReason(capabilities().unavailable_reason, "openvino_ort_provider_unavailable");
        return nullptr;
    }
    try {
        auto session = std::make_unique<OpenVINOOrtPreparedSession>(model, config);
        error.clear();
        return session;
    } catch (const Ort::Exception &ex) {
        error = nonEmptyWhat(ex.what(), "openvino_ort_prepare_failed");
        return nullptr;
    } catch (const std::exception &ex) {
        error = nonEmptyWhat(ex.what(), "openvino_ort_prepare_failed");
        return nullptr;
    } catch (...) {
        error = "openvino_ort_prepare_unknown_exception";
        return nullptr;
    }
#else
    (void)model;
    (void)config;
    error = nonEmptyReason(capabilities().unavailable_reason, "openvino_backend_unavailable");
    return nullptr;
#endif
}

InferenceResult OpenVINOBackend::infer(const ModelSpec &model, const TensorBuffer &input) {
    InferenceResult r;
    r.backend = kind();
    r.backend_name = name();
    r.provider_name = "openvino";
#if SHORTHAND_OPENVINO_NATIVE_HEADERS || SHORTHAND_OPENVINO_ORT_EP
#if SHORTHAND_OPENVINO_ORT_EP
    if (!ortOpenVinoProviderAvailable()) {
        TelemetryTimer timer(name(), model.name.empty() ? stripQuotes(model.path) : model.name);
        r.status = InferenceStatus::BackendUnavailable;
        r.reason =
            nonEmptyReason(capabilities().unavailable_reason, "openvino_ort_provider_unavailable");
        attachTelemetry(r, timer.finish("backend_unavailable", r.reason, input.f32Size(), 0));
        return r;
    }
#endif
    InferenceConfiguration config;
    std::string error;
    auto session = prepare(model, config, error);
    if (!session) {
        TelemetryTimer timer(name(), model.name.empty() ? stripQuotes(model.path) : model.name);
        r.status = InferenceStatus::RuntimeError;
        r.reason = nonEmptyReason(error, "openvino_prepare_failed");
        attachTelemetry(r, timer.finish("runtime_error", r.reason, input.f32Size(), 0));
        return r;
    }
    return session->run(input);
#else
    TelemetryTimer timer(name(), model.name.empty() ? stripQuotes(model.path) : model.name);
    (void)model;
    r.status = InferenceStatus::BackendUnavailable;
    r.reason = nonEmptyReason(capabilities().unavailable_reason, "openvino_backend_unavailable");
    attachTelemetry(r, timer.finish("backend_unavailable", r.reason, input.f32Size(), 0));
    return r;
#endif
}

} // namespace shorthand::ai
