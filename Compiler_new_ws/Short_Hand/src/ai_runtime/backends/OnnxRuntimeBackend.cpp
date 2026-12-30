#include "OnnxRuntimeBackend.h"
#include "../AI_Telemetry.h"

#include <exception>
#include <filesystem>
#include <cstdlib>
#include <stdexcept>
#include <sstream>
#include <string>

#if SHORTHAND_HAS_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif

namespace shorthand::ai {
namespace {

std::string stripQuotes(std::string value) {
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
        return value.substr(1, value.size() - 2);
    }
    return value;
}

#if SHORTHAND_HAS_ONNXRUNTIME
std::string shapeToString(const std::vector<int64_t> &shape) {
    std::ostringstream out;
    for (size_t i = 0; i < shape.size(); ++i) {
        if (i) out << ",";
        out << shape[i];
    }
    return out.str();
}
#endif

void attachTelemetryScalars(InferenceResult &result, const TelemetryRecord &record) {
    result.latency_ns = record.latency_ns;
    result.input_elements = record.input_elements;
    result.output_elements = record.output_elements;
    result.measured_energy_kwh = record.measured_energy_kwh;
    result.measured_energy_available = record.measured_energy_available;
}

void attachTelemetry(InferenceResult &result, const TelemetryRecord &record) {
    attachTelemetryScalars(result, record);
    result.telemetry_json_fragment = telemetryToJson(record);
}

#if SHORTHAND_HAS_ONNXRUNTIME
// Set the SDK's full process opt-out before main/worker threads and before any
// OrtEnv exists. ORT 1.30 otherwise creates a vendor uploader on POSIX hosts.
// This disables only vendor telemetry, not ShortHand's local evidence records.
const bool vendorTelemetryDisabled = [] {
#ifdef _WIN32
    return _putenv_s("ORT_DISABLE_TELEMETRY", "1") == 0;
#else
    return setenv("ORT_DISABLE_TELEMETRY", "1", 1) == 0;
#endif
}();
Ort::Env &ortEnv() {
    if (!vendorTelemetryDisabled) throw std::runtime_error("onnx_vendor_telemetry_opt_out_failed");
    static Ort::Env env = [] {
        Ort::Env value(ORT_LOGGING_LEVEL_WARNING, "shorthand_onnxruntime_cpu");
        value.DisableTelemetryEvents();
        return value;
    }();
    return env;
}

std::string firstInputName(Ort::Session &session, Ort::AllocatorWithDefaultOptions &allocator) {
#if ORT_API_VERSION >= 12
    auto allocated = session.GetInputNameAllocated(0, allocator);
    return allocated ? allocated.get() : "";
#else
    char *name = session.GetInputName(0, allocator);
    std::string out = name ? name : "";
    allocator.Free(name);
    return out;
#endif
}

std::string firstOutputName(Ort::Session &session, Ort::AllocatorWithDefaultOptions &allocator) {
#if ORT_API_VERSION >= 12
    auto allocated = session.GetOutputNameAllocated(0, allocator);
    return allocated ? allocated.get() : "";
#else
    char *name = session.GetOutputName(0, allocator);
    std::string out = name ? name : "";
    allocator.Free(name);
    return out;
#endif
}
#endif

#if SHORTHAND_HAS_ONNXRUNTIME
bool ortProviderAvailable(const char *provider_name) {
    try {
        const auto providers = Ort::GetAvailableProviders();
        for (const auto &provider : providers) {
            if (provider == provider_name) return true;
        }
    } catch (...) {
        return false;
    }
    return false;
}

bool ortCudaProviderAvailable() {
    return ortProviderAvailable("CUDAExecutionProvider");
}
#endif

} // namespace

BackendKind OnnxRuntimeBackend::kind() const { return BackendKind::OnnxRuntimeCPU; }

std::string OnnxRuntimeBackend::name() const { return "onnxruntime_cpu"; }

BackendCapabilities OnnxRuntimeBackend::capabilities() const {
    BackendCapabilities c;
    c.kind = kind();
    c.name = name();
    c.supports_onnx = true;
    c.supported_precisions = {"float32", "float16", "int8", "int32"};
#if SHORTHAND_HAS_ONNXRUNTIME
    c.available = true;
#else
    c.available = false;
    c.unavailable_reason = "ONNX Runtime backend not built. Set ONNXRUNTIME_ROOT and enable SHORTHAND_ENABLE_ONNXRUNTIME.";
#endif
    return c;
}

bool OnnxRuntimeBackend::canLoad(const ModelSpec &m) const {
    auto c = capabilities();
    return c.available && backendSupportsFormat(c, m.format);
}

InferenceResult OnnxRuntimeBackend::infer(const ModelSpec &model, const TensorBuffer &input) {
    InferenceResult r;
    r.backend = kind();
    r.backend_name = name();
    r.provider_name = "onnxruntime_cpu";
    TelemetryTimer telemetry_timer(name(), model.name.empty() ? stripQuotes(model.path) : model.name);

    if (!validateInputMatchesShape(input)) {
        r.status = InferenceStatus::InvalidInput;
        r.reason = "input_shape_mismatch";
        attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
        return r;
    }

    if (model.format != ModelFormat::Onnx) {
        r.status = InferenceStatus::InvalidInput;
        r.reason = "onnxruntime_cpu_requires_onnx_model";
        attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
        return r;
    }

    if ((input.f32Data()==nullptr || input.f32Size()==0)) {
        r.status = InferenceStatus::InvalidInput;
        r.reason = "onnxruntime_cpu_currently_requires_float32_input";
        attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
        return r;
    }

#if SHORTHAND_HAS_ONNXRUNTIME
    try {
        const std::string model_path = stripQuotes(model.path);
        if (model_path.empty()) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "missing_model_path";
            attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
            return r;
        }

        Ort::SessionOptions session_options;
        session_options.SetIntraOpNumThreads(1);
        session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_BASIC);

        const auto native_path = std::filesystem::u8path(model_path);
        Ort::Session session(ortEnv(), native_path.c_str(), session_options);
        Ort::AllocatorWithDefaultOptions allocator;

        if (session.GetInputCount() == 0 || session.GetOutputCount() == 0) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnx_model_missing_input_or_output";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        std::string input_name = firstInputName(session, allocator);
        std::string output_name = firstOutputName(session, allocator);
        if (input_name.empty() || output_name.empty()) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_failed_to_read_io_names";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        std::vector<int64_t> input_shape = input.spec.shape;
        Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
            memory_info,
            const_cast<float *>(input.f32Data()),
            input.f32Size(),
            input_shape.data(),
            input_shape.size());

        const char *input_names[] = {input_name.c_str()};
        const char *output_names[] = {output_name.c_str()};
        auto output_tensors = session.Run(
            Ort::RunOptions{nullptr},
            input_names,
            &input_tensor,
            1,
            output_names,
            1);

        if (output_tensors.empty() || !output_tensors.front().IsTensor()) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_not_tensor";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        auto type_info = output_tensors.front().GetTensorTypeAndShapeInfo();
        if (type_info.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_not_float32";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        const size_t count = type_info.GetElementCount();
        // A failed preparation can fall back to this path. Concrete output
        // declarations must keep the same shape contract as prepared sessions.
        if (validateShape(model.output.shape) && type_info.GetShape()!=model.output.shape) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_shape_mismatch";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }
        float *output_data = output_tensors.front().GetTensorMutableData<float>();
        r.output_f32.assign(output_data, output_data + count);
        r.status = InferenceStatus::Success;
        r.reason = "executed";
        attachTelemetry(r, telemetry_timer.finish("success", r.reason, input.f32Size(), count));
        r.evidence_json_fragment = "{\"runtime_backend\":\"onnxruntime_cpu\",\"provider\":\"CPUExecutionProvider\",\"inference_status\":\"success\",\"input_shape\":\"" + shapeToString(input_shape) + "\",\"output_elements\":" + std::to_string(count) + ",\"telemetry\":" + r.telemetry_json_fragment + "}";
        return r;
    } catch (const Ort::Exception &ex) {
        r.status = InferenceStatus::RuntimeError;
        r.reason = std::string("onnxruntime_exception:") + ex.what();
        attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
        return r;
    } catch (const std::exception &ex) {
        r.status = InferenceStatus::RuntimeError;
        r.reason = std::string("std_exception:") + ex.what();
        attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
        return r;
    }
#else
    r.status = InferenceStatus::BackendUnavailable;
    r.reason = capabilities().unavailable_reason;
    attachTelemetry(r, telemetry_timer.finish("backend_unavailable", r.reason, input.f32Size(), 0));
    return r;
#endif
}

BackendKind OnnxRuntimeCudaBackend::kind() const { return BackendKind::OnnxRuntimeCUDA; }

std::string OnnxRuntimeCudaBackend::name() const { return "onnxruntime_cuda"; }

BackendCapabilities OnnxRuntimeCudaBackend::capabilities() const {
    BackendCapabilities c;
    c.kind = kind();
    c.name = name();
    c.supports_onnx = true;
    c.supported_precisions = {"float32", "float16", "int8", "int32"};
#if SHORTHAND_HAS_ONNXRUNTIME
    if (ortCudaProviderAvailable()) {
        c.available = true;
    } else {
        c.available = false;
        c.unavailable_reason = "ONNX Runtime CUDAExecutionProvider not available in this SDK/host.";
    }
#else
    c.available = false;
    c.unavailable_reason = "ONNX Runtime CUDA backend not built. Set ONNXRUNTIME_ROOT with CUDA EP and enable SHORTHAND_ENABLE_ONNXRUNTIME.";
#endif
    return c;
}

bool OnnxRuntimeCudaBackend::canLoad(const ModelSpec &m) const {
    auto c = capabilities();
    return c.available && backendSupportsFormat(c, m.format);
}

InferenceResult OnnxRuntimeCudaBackend::infer(const ModelSpec &model, const TensorBuffer &input) {
    InferenceResult r;
    r.backend = kind();
    r.backend_name = name();
    r.provider_name = "CUDAExecutionProvider";
    TelemetryTimer telemetry_timer(name(), model.name.empty() ? stripQuotes(model.path) : model.name);

    if (!validateInputMatchesShape(input)) {
        r.status = InferenceStatus::InvalidInput;
        r.reason = "input_shape_mismatch";
        attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
        return r;
    }

    if (model.format != ModelFormat::Onnx) {
        r.status = InferenceStatus::InvalidInput;
        r.reason = "onnxruntime_cuda_requires_onnx_model";
        attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
        return r;
    }

    if (input.f32Data() == nullptr || input.f32Size() == 0) {
        r.status = InferenceStatus::InvalidInput;
        r.reason = "onnxruntime_cuda_currently_requires_float32_input";
        attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
        return r;
    }

#if SHORTHAND_HAS_ONNXRUNTIME
    if (!ortCudaProviderAvailable()) {
        r.status = InferenceStatus::BackendUnavailable;
        r.reason = capabilities().unavailable_reason;
        attachTelemetry(r, telemetry_timer.finish("backend_unavailable", r.reason, input.f32Size(), 0));
        return r;
    }
    try {
        const std::string model_path = stripQuotes(model.path);
        if (model_path.empty()) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "missing_model_path";
            attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
            return r;
        }

        Ort::SessionOptions session_options;
        session_options.SetIntraOpNumThreads(1);
        session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
        OrtCUDAProviderOptions cuda_options{};
        cuda_options.device_id = 0;
        session_options.AppendExecutionProvider_CUDA(cuda_options);

        const auto native_path = std::filesystem::u8path(model_path);
        Ort::Session session(ortEnv(), native_path.c_str(), session_options);
        Ort::AllocatorWithDefaultOptions allocator;

        if (session.GetInputCount() == 0 || session.GetOutputCount() == 0) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnx_model_missing_input_or_output";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        std::string input_name = firstInputName(session, allocator);
        std::string output_name = firstOutputName(session, allocator);
        if (input_name.empty() || output_name.empty()) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_failed_to_read_io_names";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        std::vector<int64_t> input_shape = input.spec.shape;
        Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
            memory_info,
            const_cast<float *>(input.f32Data()),
            input.f32Size(),
            input_shape.data(),
            input_shape.size());

        const char *input_names[] = {input_name.c_str()};
        const char *output_names[] = {output_name.c_str()};
        auto output_tensors = session.Run(
            Ort::RunOptions{nullptr},
            input_names,
            &input_tensor,
            1,
            output_names,
            1);

        if (output_tensors.empty() || !output_tensors.front().IsTensor()) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_not_tensor";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        auto type_info = output_tensors.front().GetTensorTypeAndShapeInfo();
        if (type_info.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_not_float32";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        const size_t count = type_info.GetElementCount();
        if (validateShape(model.output.shape) && type_info.GetShape() != model.output.shape) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_shape_mismatch";
            attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }
        float *output_data = output_tensors.front().GetTensorMutableData<float>();
        r.output_f32.assign(output_data, output_data + count);
        r.status = InferenceStatus::Success;
        r.reason = "executed";
        attachTelemetry(r, telemetry_timer.finish("success", r.reason, input.f32Size(), count));
        r.evidence_json_fragment = "{\"runtime_backend\":\"onnxruntime_cuda\",\"provider\":\"CUDAExecutionProvider\",\"inference_status\":\"success\",\"input_shape\":\"" + shapeToString(input_shape) + "\",\"output_elements\":" + std::to_string(count) + ",\"telemetry\":" + r.telemetry_json_fragment + "}";
        return r;
    } catch (const Ort::Exception &ex) {
        r.status = InferenceStatus::RuntimeError;
        r.reason = std::string("onnxruntime_cuda_exception:") + ex.what();
        attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
        return r;
    } catch (const std::exception &ex) {
        r.status = InferenceStatus::RuntimeError;
        r.reason = std::string("std_exception:") + ex.what();
        attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
        return r;
    }
#else
    r.status = InferenceStatus::BackendUnavailable;
    r.reason = capabilities().unavailable_reason;
    attachTelemetry(r, telemetry_timer.finish("backend_unavailable", r.reason, input.f32Size(), 0));
    return r;
#endif
}

} // namespace shorthand::ai

// The opt-in prepared-session path is isolated from legacy infer semantics.
#include "OnnxPreparedSession.h"
