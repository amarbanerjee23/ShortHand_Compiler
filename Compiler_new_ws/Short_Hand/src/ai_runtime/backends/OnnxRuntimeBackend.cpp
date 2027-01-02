#include "OnnxRuntimeBackend.h"
#include "../AI_Telemetry.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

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
std::shared_ptr<Ort::Env> ortEnv() {
    static const std::shared_ptr<Ort::Env> env = [] {
        auto value =
            std::make_shared<Ort::Env>(ORT_LOGGING_LEVEL_WARNING, "shorthand_onnxruntime_cpu");
        value->DisableTelemetryEvents();
        return value;
    }();
    return env;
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

ElementType elementTypeFromOrt(ONNXTensorElementDataType type) {
    switch (type) {
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT:
        return ElementType::Float32;
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT8:
        return ElementType::Int8;
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_UINT8:
        return ElementType::UInt8;
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32:
        return ElementType::Int32;
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64:
        return ElementType::Int64;
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_BOOL:
        return ElementType::Bool;
    default:
        return ElementType::Unknown;
    }
}

ElementType effectiveBufferElementType(const TensorBuffer &buf) {
    if (buf.spec.element_type != ElementType::Unknown)
        return buf.spec.element_type;
    if (buf.hasF32())
        return ElementType::Float32;
    if (!buf.i8_data.empty())
        return ElementType::Int8;
    if (!buf.u8_data.empty())
        return ElementType::UInt8;
    if (!buf.i32_data.empty())
        return ElementType::Int32;
    if (!buf.i64_data.empty())
        return ElementType::Int64;
    if (!buf.bool_data.empty())
        return ElementType::Bool;
    return ElementType::Unknown;
}

bool resolveInputBindingOrder(const std::vector<std::string> &session_names,
                              const std::vector<TensorBuffer> &inputs, std::vector<size_t> &order) {
    const size_t n = session_names.size();
    if (inputs.size() != n)
        return false;
    order.resize(n);
    std::unordered_map<std::string, size_t> by_name;
    for (size_t i = 0; i < n; ++i) {
        if (!inputs[i].spec.name.empty()) {
            if (!by_name.emplace(inputs[i].spec.name, i).second) {
                by_name.clear();
                break;
            }
        }
    }
    bool all_named_match = (by_name.size() == n);
    if (all_named_match) {
        for (size_t i = 0; i < n; ++i) {
            auto it = by_name.find(session_names[i]);
            if (it == by_name.end()) {
                all_named_match = false;
                break;
            }
            order[i] = it->second;
        }
    }
    if (!all_named_match) {
        for (size_t i = 0; i < n; ++i)
            order[i] = i;
    }
    return true;
}

Ort::Value createTypedOrtTensor(const Ort::MemoryInfo &memory_info, const TensorBuffer &input,
                                const std::vector<int64_t> &shape, ElementType expected_type,
                                bool check_finite,
                                std::vector<std::unique_ptr<bool[]>> &bool_scratch) {
    const ElementType actual_type = effectiveBufferElementType(input);
    if (actual_type != expected_type) {
        throw std::runtime_error("onnxruntime_input_dtype_mismatch");
    }
    const size_t expected_count = productOfShape(shape);
    if (expected_count == 0 || input.spec.shape != shape) {
        throw std::runtime_error("onnxruntime_input_shape_mismatch");
    }
    switch (expected_type) {
    case ElementType::Float32: {
        if (input.f32Data() == nullptr || input.f32Size() != expected_count) {
            throw std::runtime_error("onnxruntime_input_buffer_size_mismatch");
        }
        if (check_finite) {
            const float *ptr = input.f32Data();
            for (size_t i = 0; i < expected_count; ++i) {
                if (!std::isfinite(ptr[i]))
                    throw std::runtime_error("nonfinite_float_input");
            }
        }
        return Ort::Value::CreateTensor<float>(memory_info, const_cast<float *>(input.f32Data()),
                                               expected_count, shape.data(), shape.size());
    }
    case ElementType::Int8: {
        if (input.i8_data.size() != expected_count) {
            throw std::runtime_error("onnxruntime_input_buffer_size_mismatch");
        }
        return Ort::Value::CreateTensor<int8_t>(memory_info,
                                                const_cast<int8_t *>(input.i8_data.data()),
                                                expected_count, shape.data(), shape.size());
    }
    case ElementType::UInt8: {
        if (input.u8_data.size() != expected_count) {
            throw std::runtime_error("onnxruntime_input_buffer_size_mismatch");
        }
        return Ort::Value::CreateTensor<uint8_t>(memory_info,
                                                 const_cast<uint8_t *>(input.u8_data.data()),
                                                 expected_count, shape.data(), shape.size());
    }
    case ElementType::Int32: {
        if (input.i32_data.size() != expected_count) {
            throw std::runtime_error("onnxruntime_input_buffer_size_mismatch");
        }
        return Ort::Value::CreateTensor<int32_t>(memory_info,
                                                 const_cast<int32_t *>(input.i32_data.data()),
                                                 expected_count, shape.data(), shape.size());
    }
    case ElementType::Int64: {
        if (input.i64_data.size() != expected_count) {
            throw std::runtime_error("onnxruntime_input_buffer_size_mismatch");
        }
        return Ort::Value::CreateTensor<int64_t>(memory_info,
                                                 const_cast<int64_t *>(input.i64_data.data()),
                                                 expected_count, shape.data(), shape.size());
    }
    case ElementType::Bool: {
        if (input.bool_data.size() != expected_count) {
            throw std::runtime_error("onnxruntime_input_buffer_size_mismatch");
        }
        auto buf = std::make_unique<bool[]>(expected_count);
        for (size_t i = 0; i < expected_count; ++i)
            buf[i] = (input.bool_data[i] != 0);
        bool *raw = buf.get();
        bool_scratch.push_back(std::move(buf));
        return Ort::Value::CreateTensor<bool>(memory_info, raw, expected_count, shape.data(),
                                              shape.size());
    }
    default:
        throw std::runtime_error("onnxruntime_unsupported_input_dtype");
    }
}

TensorBuffer extractTypedOrtTensor(const Ort::Value &value, const std::string &name,
                                   bool check_finite) {
    if (!value.IsTensor())
        throw std::runtime_error("onnxruntime_output_not_tensor");
    auto type_info = value.GetTensorTypeAndShapeInfo();
    const ElementType elem_type = elementTypeFromOrt(type_info.GetElementType());
    if (elem_type == ElementType::Unknown) {
        throw std::runtime_error("onnxruntime_output_unsupported_dtype");
    }
    const size_t count = type_info.GetElementCount();
    TensorBuffer out;
    out.spec.name = name;
    out.spec.element_type = elem_type;
    out.spec.shape = type_info.GetShape();
    out.spec.element_count = count;
    switch (elem_type) {
    case ElementType::Float32: {
        const float *data = value.GetTensorData<float>();
        if (check_finite) {
            for (size_t i = 0; i < count; ++i) {
                if (!std::isfinite(data[i]))
                    throw std::runtime_error("nonfinite_float_output");
            }
        }
        out.f32_data.assign(data, data + count);
        break;
    }
    case ElementType::Int8: {
        const int8_t *data = value.GetTensorData<int8_t>();
        out.i8_data.assign(data, data + count);
        break;
    }
    case ElementType::UInt8: {
        const uint8_t *data = value.GetTensorData<uint8_t>();
        out.u8_data.assign(data, data + count);
        break;
    }
    case ElementType::Int32: {
        const int32_t *data = value.GetTensorData<int32_t>();
        out.i32_data.assign(data, data + count);
        break;
    }
    case ElementType::Int64: {
        const int64_t *data = value.GetTensorData<int64_t>();
        out.i64_data.assign(data, data + count);
        break;
    }
    case ElementType::Bool: {
        const bool *data = value.GetTensorData<bool>();
        out.bool_data.resize(count);
        for (size_t i = 0; i < count; ++i)
            out.bool_data[i] = data[i] ? 1 : 0;
        break;
    }
    default:
        throw std::runtime_error("onnxruntime_output_unsupported_dtype");
    }
    return out;
}
#endif

#if SHORTHAND_HAS_ONNXRUNTIME
bool ortProviderAvailable(const char *provider_name) {
    try {
        const auto providers = Ort::GetAvailableProviders();
        for (const auto &provider : providers) {
            if (provider == provider_name)
                return true;
        }
    } catch (...) {
        return false;
    }
    return false;
}

bool ortCudaProviderAvailable() { return ortProviderAvailable("CUDAExecutionProvider"); }
#endif

} // namespace

BackendKind OnnxRuntimeBackend::kind() const { return BackendKind::OnnxRuntimeCPU; }

std::string OnnxRuntimeBackend::name() const { return "onnxruntime_cpu"; }

BackendCapabilities OnnxRuntimeBackend::capabilities() const {
    BackendCapabilities c;
    c.kind = kind();
    c.name = name();
    c.supports_onnx = true;
    c.supported_precisions = {"float32", "int8", "uint8", "int32", "int64", "bool"};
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
    return inferMulti(model, {input});
}

InferenceResult OnnxRuntimeBackend::inferMulti(const ModelSpec &model,
                                               const std::vector<TensorBuffer> &inputs) {
    InferenceResult r;
    r.backend = kind();
    r.backend_name = name();
    r.provider_name = "onnxruntime_cpu";
    TelemetryTimer telemetry_timer(name(), model.name.empty() ? stripQuotes(model.path) : model.name);

    size_t total_input_elements = 0;
    for (const auto &in : inputs)
        total_input_elements += in.elementCount();

    if (inputs.empty()) {
        r.status = InferenceStatus::InvalidInput;
        r.reason = "input_shape_mismatch";
        attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason, 0, 0));
        return r;
    }

    for (const auto &in : inputs) {
        if (!validateInputMatchesShape(in)) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "input_shape_mismatch";
            attachTelemetry(
                r, telemetry_timer.finish("invalid_input", r.reason, total_input_elements, 0));
            return r;
        }
        if (!in.hasData()) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "onnxruntime_cpu_missing_input_data";
            attachTelemetry(
                r, telemetry_timer.finish("invalid_input", r.reason, total_input_elements, 0));
            return r;
        }
    }

    if (model.format != ModelFormat::Onnx) {
        r.status = InferenceStatus::InvalidInput;
        r.reason = "onnxruntime_cpu_requires_onnx_model";
        attachTelemetry(r,
                        telemetry_timer.finish("invalid_input", r.reason, total_input_elements, 0));
        return r;
    }

#if SHORTHAND_HAS_ONNXRUNTIME
    try {
        const std::string model_path = stripQuotes(model.path);
        if (model_path.empty()) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "missing_model_path";
            attachTelemetry(
                r, telemetry_timer.finish("invalid_input", r.reason, total_input_elements, 0));
            return r;
        }

        Ort::SessionOptions session_options;
        session_options.SetIntraOpNumThreads(1);
        session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_BASIC);

        const auto native_path = std::filesystem::u8path(model_path);
        const auto env = ortEnv();
        Ort::Session session(*env, native_path.c_str(), session_options);
        Ort::AllocatorWithDefaultOptions allocator;

        const size_t input_count = session.GetInputCount();
        const size_t output_count = session.GetOutputCount();
        if (input_count == 0 || output_count == 0) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnx_model_missing_input_or_output";
            attachTelemetry(
                r, telemetry_timer.finish("runtime_error", r.reason, total_input_elements, 0));
            return r;
        }
        if (inputs.size() != input_count) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "onnxruntime_input_count_mismatch";
            attachTelemetry(
                r, telemetry_timer.finish("invalid_input", r.reason, total_input_elements, 0));
            return r;
        }

        std::vector<std::string> session_in_names(input_count);
        std::vector<const char *> input_name_ptrs(input_count);
        for (size_t i = 0; i < input_count; ++i) {
            session_in_names[i] = sessionInputName(session, i, allocator);
            if (session_in_names[i].empty()) {
                r.status = InferenceStatus::RuntimeError;
                r.reason = "onnxruntime_failed_to_read_io_names";
                attachTelemetry(
                    r, telemetry_timer.finish("runtime_error", r.reason, total_input_elements, 0));
                return r;
            }
            input_name_ptrs[i] = session_in_names[i].c_str();
        }

        std::vector<std::string> session_out_names(output_count);
        std::vector<const char *> output_name_ptrs(output_count);
        for (size_t i = 0; i < output_count; ++i) {
            session_out_names[i] = sessionOutputName(session, i, allocator);
            if (session_out_names[i].empty()) {
                r.status = InferenceStatus::RuntimeError;
                r.reason = "onnxruntime_failed_to_read_io_names";
                attachTelemetry(
                    r, telemetry_timer.finish("runtime_error", r.reason, total_input_elements, 0));
                return r;
            }
            output_name_ptrs[i] = session_out_names[i].c_str();
        }

        std::vector<size_t> binding_order;
        if (!resolveInputBindingOrder(session_in_names, inputs, binding_order)) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "onnxruntime_input_count_mismatch";
            attachTelemetry(
                r, telemetry_timer.finish("invalid_input", r.reason, total_input_elements, 0));
            return r;
        }

        Ort::MemoryInfo memory_info =
            Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        std::vector<Ort::Value> input_tensors;
        input_tensors.reserve(input_count);
        std::vector<std::unique_ptr<bool[]>> bool_scratch;
        for (size_t i = 0; i < input_count; ++i) {
            const TensorBuffer &bound = inputs[binding_order[i]];
            auto input_type_info = session.GetInputTypeInfo(i);
            auto type_info = input_type_info.GetTensorTypeAndShapeInfo();
            const ElementType expected_type = elementTypeFromOrt(type_info.GetElementType());
            if (expected_type == ElementType::Unknown) {
                r.status = InferenceStatus::RuntimeError;
                r.reason = "onnxruntime_unsupported_input_dtype";
                attachTelemetry(
                    r, telemetry_timer.finish("runtime_error", r.reason, total_input_elements, 0));
                return r;
            }
            const auto expected_shape = type_info.GetShape();
            if (!expected_shape.empty()) {
                if (expected_shape.size() != bound.spec.shape.size()) {
                    r.status = InferenceStatus::InvalidInput;
                    r.reason = "onnxruntime_input_shape_mismatch";
                    attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason,
                                                              total_input_elements, 0));
                    return r;
                }
                for (size_t d = 0; d < expected_shape.size(); ++d) {
                    if (expected_shape[d] > 0 && expected_shape[d] != bound.spec.shape[d]) {
                        r.status = InferenceStatus::InvalidInput;
                        r.reason = "onnxruntime_input_shape_mismatch";
                        attachTelemetry(r, telemetry_timer.finish("invalid_input", r.reason,
                                                                  total_input_elements, 0));
                        return r;
                    }
                }
            }
            input_tensors.push_back(createTypedOrtTensor(memory_info, bound, bound.spec.shape,
                                                         expected_type, true, bool_scratch));
        }

        auto output_tensors =
            session.Run(Ort::RunOptions{nullptr}, input_name_ptrs.data(), input_tensors.data(),
                        input_tensors.size(), output_name_ptrs.data(), output_name_ptrs.size());

        if (output_tensors.size() != output_count) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_count_mismatch";
            attachTelemetry(
                r, telemetry_timer.finish("runtime_error", r.reason, total_input_elements, 0));
            return r;
        }

        const auto declared_outputs = model.effectiveOutputs();
        if (!declared_outputs.empty() && declared_outputs.size() != output_count) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_count_mismatch";
            attachTelemetry(
                r, telemetry_timer.finish("runtime_error", r.reason, total_input_elements, 0));
            return r;
        }

        r.outputs.clear();
        r.outputs.reserve(output_count);
        size_t total_output_elements = 0;
        for (size_t j = 0; j < output_count; ++j) {
            TensorBuffer out_buf =
                extractTypedOrtTensor(output_tensors[j], session_out_names[j], true);
            if (j < declared_outputs.size()) {
                if (validateShape(declared_outputs[j].shape) &&
                    out_buf.spec.shape != declared_outputs[j].shape) {
                    r.status = InferenceStatus::RuntimeError;
                    r.reason = "onnxruntime_output_shape_mismatch";
                    r.outputs.clear();
                    attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason,
                                                              total_input_elements, 0));
                    return r;
                }
                if (declared_outputs[j].element_type != ElementType::Unknown &&
                    out_buf.spec.element_type != declared_outputs[j].element_type) {
                    r.status = InferenceStatus::RuntimeError;
                    r.reason = "onnxruntime_output_dtype_mismatch";
                    r.outputs.clear();
                    attachTelemetry(r, telemetry_timer.finish("runtime_error", r.reason,
                                                              total_input_elements, 0));
                    return r;
                }
            }
            total_output_elements += out_buf.spec.element_count;
            r.outputs.push_back(std::move(out_buf));
        }

        if (!r.outputs.empty() && r.outputs.front().spec.element_type == ElementType::Float32) {
            r.output_f32 = r.outputs.front().f32_data;
        }

        r.status = InferenceStatus::Success;
        r.reason = "executed";
        attachTelemetry(r, telemetry_timer.finish("success", r.reason, total_input_elements,
                                                  total_output_elements));
        r.evidence_json_fragment =
            "{\"runtime_backend\":\"onnxruntime_cpu\",\"provider\":\"CPUExecutionProvider\","
            "\"inference_status\":\"success\",\"input_shape\":\"" +
            shapeToString(inputs.front().spec.shape) +
            "\",\"output_elements\":" + std::to_string(total_output_elements) +
            ",\"telemetry\":" + r.telemetry_json_fragment + "}";
        return r;
    } catch (const Ort::Exception &ex) {
        r.status = InferenceStatus::RuntimeError;
        r.reason = std::string("onnxruntime_exception:") + ex.what();
        attachTelemetry(r,
                        telemetry_timer.finish("runtime_error", r.reason, total_input_elements, 0));
        return r;
    } catch (const std::exception &ex) {
        r.status = InferenceStatus::RuntimeError;
        r.reason = std::string("std_exception:") + ex.what();
        attachTelemetry(r,
                        telemetry_timer.finish("runtime_error", r.reason, total_input_elements, 0));
        return r;
    }
#else
    r.status = InferenceStatus::BackendUnavailable;
    r.reason = capabilities().unavailable_reason;
    attachTelemetry(
        r, telemetry_timer.finish("backend_unavailable", r.reason, total_input_elements, 0));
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
    c.unavailable_reason = "ONNX Runtime CUDA backend not built. Set ONNXRUNTIME_ROOT with CUDA EP "
                           "and enable SHORTHAND_ENABLE_ONNXRUNTIME.";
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
    TelemetryTimer telemetry_timer(name(),
                                   model.name.empty() ? stripQuotes(model.path) : model.name);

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
        attachTelemetry(
            r, telemetry_timer.finish("backend_unavailable", r.reason, input.f32Size(), 0));
        return r;
    }
    try {
        const std::string model_path = stripQuotes(model.path);
        if (model_path.empty()) {
            r.status = InferenceStatus::InvalidInput;
            r.reason = "missing_model_path";
            attachTelemetry(r,
                            telemetry_timer.finish("invalid_input", r.reason, input.f32Size(), 0));
            return r;
        }

        Ort::SessionOptions session_options;
        session_options.SetIntraOpNumThreads(1);
        session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
        OrtCUDAProviderOptions cuda_options{};
        cuda_options.device_id = 0;
        session_options.AppendExecutionProvider_CUDA(cuda_options);

        const auto native_path = std::filesystem::u8path(model_path);
        Ort::Session session(*ortEnv(), native_path.c_str(), session_options);
        Ort::AllocatorWithDefaultOptions allocator;

        if (session.GetInputCount() == 0 || session.GetOutputCount() == 0) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnx_model_missing_input_or_output";
            attachTelemetry(r,
                            telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        std::string input_name = sessionInputName(session, 0, allocator);
        std::string output_name = sessionOutputName(session, 0, allocator);
        if (input_name.empty() || output_name.empty()) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_failed_to_read_io_names";
            attachTelemetry(r,
                            telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        std::vector<int64_t> input_shape = input.spec.shape;
        Ort::MemoryInfo memory_info =
            Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
            memory_info, const_cast<float *>(input.f32Data()), input.f32Size(), input_shape.data(),
            input_shape.size());

        const char *input_names[] = {input_name.c_str()};
        const char *output_names[] = {output_name.c_str()};
        auto output_tensors =
            session.Run(Ort::RunOptions{nullptr}, input_names, &input_tensor, 1, output_names, 1);

        if (output_tensors.empty() || !output_tensors.front().IsTensor()) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_not_tensor";
            attachTelemetry(r,
                            telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        auto type_info = output_tensors.front().GetTensorTypeAndShapeInfo();
        if (type_info.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_not_float32";
            attachTelemetry(r,
                            telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }

        const size_t count = type_info.GetElementCount();
        if (validateShape(model.output.shape) && type_info.GetShape() != model.output.shape) {
            r.status = InferenceStatus::RuntimeError;
            r.reason = "onnxruntime_output_shape_mismatch";
            attachTelemetry(r,
                            telemetry_timer.finish("runtime_error", r.reason, input.f32Size(), 0));
            return r;
        }
        float *output_data = output_tensors.front().GetTensorMutableData<float>();
        r.output_f32.assign(output_data, output_data + count);
        r.status = InferenceStatus::Success;
        r.reason = "executed";
        attachTelemetry(r, telemetry_timer.finish("success", r.reason, input.f32Size(), count));
        r.evidence_json_fragment =
            "{\"runtime_backend\":\"onnxruntime_cuda\",\"provider\":\"CUDAExecutionProvider\","
            "\"inference_status\":\"success\",\"input_shape\":\"" +
            shapeToString(input_shape) + "\",\"output_elements\":" + std::to_string(count) +
            ",\"telemetry\":" + r.telemetry_json_fragment + "}";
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
