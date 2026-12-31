#include "ShorthandRuntimeV2.h"
#include "ShorthandRuntime.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

#ifndef SHORTHAND_HAS_ONNXRUNTIME
#define SHORTHAND_HAS_ONNXRUNTIME 0
#endif

#if SHORTHAND_HAS_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif

namespace {

std::size_t dtypeByteSize(int32_t dtype) {
    switch (dtype) {
    case SHORT_TENSOR_DTYPE_FP64:
        return 8;
    case SHORT_TENSOR_DTYPE_FP32:
    case SHORT_TENSOR_DTYPE_INT32:
        return 4;
    case SHORT_TENSOR_DTYPE_FP16:
    case SHORT_TENSOR_DTYPE_BF16:
        return 2;
    case SHORT_TENSOR_DTYPE_INT8:
        return 1;
    default:
        return 0;
    }
}

bool validateTensorDesc(const short_tensor_desc_v2 &desc) {
    const std::size_t elem_size = dtypeByteSize(desc.dtype);
    if (elem_size == 0 || desc.rank <= 0 || desc.dims == nullptr || desc.data == nullptr ||
        desc.element_count <= 0) {
        return false;
    }
    int64_t prod = 1;
    for (int32_t i = 0; i < desc.rank; ++i) {
        if (desc.dims[i] <= 0)
            return false;
        if (prod > INT64_MAX / desc.dims[i])
            return false;
        prod *= desc.dims[i];
    }
    return prod == desc.element_count;
}

#if SHORTHAND_HAS_ONNXRUNTIME
std::mutex &ortV2Mutex() {
    static std::mutex m;
    return m;
}

Ort::Env &ortV2Env() {
    static const bool telemetry_disabled = [] {
#ifdef _WIN32
        return _putenv_s("ORT_DISABLE_TELEMETRY", "1") == 0;
#else
        return setenv("ORT_DISABLE_TELEMETRY", "1", 1) == 0;
#endif
    }();
    (void)telemetry_disabled;
    static Ort::Env env = [] {
        Ort::Env value(ORT_LOGGING_LEVEL_WARNING, "shorthand_onnxruntime_v2");
        value.DisableTelemetryEvents();
        return value;
    }();
    return env;
}

ONNXTensorElementDataType toOrtElementType(int32_t dtype) {
    switch (dtype) {
    case SHORT_TENSOR_DTYPE_FP32:
        return ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT;
    case SHORT_TENSOR_DTYPE_FP64:
        return ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE;
    case SHORT_TENSOR_DTYPE_FP16:
        return ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16;
    case SHORT_TENSOR_DTYPE_INT32:
        return ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32;
    case SHORT_TENSOR_DTYPE_INT8:
        return ONNX_TENSOR_ELEMENT_DATA_TYPE_INT8;
    default:
        return ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED;
    }
}

std::string getSessionInputName(Ort::Session &session, size_t index,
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

std::string getSessionOutputName(Ort::Session &session, size_t index,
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
#endif

} // namespace

extern "C" int short_ai_infer_v2(const char *model_path, const char *backend_preference,
                                 const short_tensor_desc_v2 *inputs, int32_t input_count,
                                 short_tensor_desc_v2 *outputs, int32_t output_count) {
    (void)backend_preference;
    if (model_path == nullptr || *model_path == '\0' || inputs == nullptr || input_count <= 0 ||
        outputs == nullptr || output_count <= 0) {
        return SHORTHAND_RUNTIME_INVALID_ARGUMENT;
    }
    for (int32_t i = 0; i < input_count; ++i) {
        if (!validateTensorDesc(inputs[i]))
            return SHORTHAND_RUNTIME_INVALID_INPUT;
    }
    for (int32_t i = 0; i < output_count; ++i) {
        if (!validateTensorDesc(outputs[i]))
            return SHORTHAND_RUNTIME_INVALID_INPUT;
    }

#if SHORTHAND_HAS_ONNXRUNTIME
    std::lock_guard<std::mutex> lock(ortV2Mutex());
    try {
        Ort::SessionOptions session_options;
        session_options.SetIntraOpNumThreads(1);
        session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_BASIC);

        const auto native_path = std::filesystem::u8path(model_path);
        Ort::Session session(ortV2Env(), native_path.c_str(), session_options);
        Ort::AllocatorWithDefaultOptions allocator;

        if (session.GetInputCount() != static_cast<size_t>(input_count) ||
            session.GetOutputCount() != static_cast<size_t>(output_count)) {
            return SHORTHAND_RUNTIME_INVALID_INPUT;
        }

        std::vector<std::string> input_name_storage(static_cast<size_t>(input_count));
        std::vector<const char *> input_names(static_cast<size_t>(input_count));
        for (int32_t i = 0; i < input_count; ++i) {
            input_name_storage[i] = getSessionInputName(session, static_cast<size_t>(i), allocator);
            if (input_name_storage[i].empty())
                return SHORTHAND_RUNTIME_RUNTIME_ERROR;
            input_names[i] = input_name_storage[i].c_str();
        }

        std::vector<std::string> output_name_storage(static_cast<size_t>(output_count));
        std::vector<const char *> output_names(static_cast<size_t>(output_count));
        for (int32_t i = 0; i < output_count; ++i) {
            output_name_storage[i] =
                getSessionOutputName(session, static_cast<size_t>(i), allocator);
            if (output_name_storage[i].empty())
                return SHORTHAND_RUNTIME_RUNTIME_ERROR;
            output_names[i] = output_name_storage[i].c_str();
        }

        Ort::MemoryInfo memory_info =
            Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        std::vector<Ort::Value> ort_inputs;
        ort_inputs.reserve(static_cast<size_t>(input_count));
        for (int32_t i = 0; i < input_count; ++i) {
            const auto &in = inputs[i];
            const auto ort_type = toOrtElementType(in.dtype);
            if (ort_type == ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED) {
                return SHORTHAND_RUNTIME_INVALID_INPUT;
            }
            const std::size_t bytes =
                static_cast<std::size_t>(in.element_count) * dtypeByteSize(in.dtype);
            ort_inputs.push_back(Ort::Value::CreateTensor(memory_info, in.data, bytes, in.dims,
                                                          static_cast<size_t>(in.rank), ort_type));
        }

        auto ort_outputs = session.Run(Ort::RunOptions{nullptr}, input_names.data(),
                                       ort_inputs.data(), static_cast<size_t>(input_count),
                                       output_names.data(), static_cast<size_t>(output_count));

        if (ort_outputs.size() != static_cast<size_t>(output_count)) {
            return SHORTHAND_RUNTIME_RUNTIME_ERROR;
        }

        // Validate all outputs before committing to caller buffers.
        for (int32_t i = 0; i < output_count; ++i) {
            if (!ort_outputs[i].IsTensor())
                return SHORTHAND_RUNTIME_RUNTIME_ERROR;
            auto info = ort_outputs[i].GetTensorTypeAndShapeInfo();
            if (info.GetElementType() != toOrtElementType(outputs[i].dtype)) {
                return SHORTHAND_RUNTIME_INVALID_INPUT;
            }
            if (static_cast<int64_t>(info.GetElementCount()) != outputs[i].element_count) {
                return SHORTHAND_RUNTIME_INVALID_INPUT;
            }
        }

        for (int32_t i = 0; i < output_count; ++i) {
            const std::size_t bytes = static_cast<std::size_t>(outputs[i].element_count) *
                                      dtypeByteSize(outputs[i].dtype);
            const void *src = ort_outputs[i].GetTensorRawData();
            if (src == nullptr)
                return SHORTHAND_RUNTIME_RUNTIME_ERROR;
            std::memcpy(outputs[i].data, src, bytes);
        }
        return SHORTHAND_RUNTIME_OK;
    } catch (...) {
        return SHORTHAND_RUNTIME_RUNTIME_ERROR;
    }
#else
    return SHORTHAND_RUNTIME_BACKEND_UNAVAILABLE;
#endif
}
