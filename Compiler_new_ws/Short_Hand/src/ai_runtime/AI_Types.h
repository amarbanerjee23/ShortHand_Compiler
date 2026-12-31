#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace shorthand::ai {

enum class ElementType {
    Float32,
    Float64,
    Float16,
    BFloat16,
    Int8,
    UInt8,
    Int4,
    Int32,
    Int64,
    Bool,
    Unknown
};
enum class ModelFormat { Onnx, TensorRTEngine, TorchScript, OpenVINOIR, GGUF, Unknown };
enum class BackendKind { TensorRT, OnnxRuntimeTensorRT, OnnxRuntimeCUDA, OnnxRuntimeCPU, OpenVINO, LibTorch, LlamaCpp, Fallback };
enum class InferenceStatus { Success, NotExecuted, BackendUnavailable, InvalidInput, RuntimeError };
enum class GraphOptimizationPolicy : std::uint8_t { Basic = 0, Extended = 1, All = 2 };
enum class TelemetryMode : std::uint8_t { Disabled = 0, Sampled = 1, Full = 2 };

// Lightweight POD execution status for steady-state pre-bound inference calls.
// Avoids per-call std::string and std::vector allocations while preserving
// status, backend identity, element counts, and optional sampled latency.
struct CompactExecutionStatus {
    InferenceStatus status = InferenceStatus::NotExecuted;
    BackendKind backend = BackendKind::Fallback;
    const char *reason_code = "backend_not_available";
    std::size_t input_elements = 0;
    std::size_t output_elements = 0;
    long long latency_ns = 0;
    bool latency_sampled = false;
};

struct TensorSpec { std::string name; ElementType element_type = ElementType::Unknown; std::vector<int64_t> shape; bool dynamic = false; size_t element_count = 0; };
struct TensorBuffer {
    TensorSpec spec;
    std::vector<float> f32_data;
    std::vector<int8_t> i8_data;
    std::vector<uint8_t> u8_data;
    std::vector<int32_t> i32_data;
    std::vector<int64_t> i64_data;
    std::vector<uint8_t> bool_data;
    // Synchronous read-only borrow: storage must stay alive and unchanged until
    // inference returns. Copies of a view borrow the same storage; owned
    // buffers keep their existing vector semantics.
    const float *external_f32_data = nullptr;
    std::size_t external_f32_count = 0;
    bool external_f32_bound = false;
    void bindExternalF32(const float *data, std::size_t count) noexcept {
        f32_data.clear();
        external_f32_data = data;
        external_f32_count = count;
        external_f32_bound = true;
    }
    void clearExternalF32() noexcept {
        external_f32_data = nullptr;
        external_f32_count = 0;
        external_f32_bound = false;
    }
    bool hasF32() const noexcept { return external_f32_bound || !f32_data.empty(); }
    const float *f32Data() const noexcept { return external_f32_bound ? external_f32_data : f32_data.data(); }
    std::size_t f32Size() const noexcept { return external_f32_bound ? external_f32_count : f32_data.size(); }
    std::size_t elementCount() const noexcept {
        switch (spec.element_type) {
        case ElementType::Float32:
            return f32Size();
        case ElementType::Int8:
            return i8_data.size();
        case ElementType::UInt8:
            return u8_data.size();
        case ElementType::Int32:
            return i32_data.size();
        case ElementType::Int64:
            return i64_data.size();
        case ElementType::Bool:
            return bool_data.size();
        default:
            break;
        }
        if (hasF32())
            return f32Size();
        if (!i8_data.empty())
            return i8_data.size();
        if (!u8_data.empty())
            return u8_data.size();
        if (!i32_data.empty())
            return i32_data.size();
        if (!i64_data.empty())
            return i64_data.size();
        if (!bool_data.empty())
            return bool_data.size();
        return 0;
    }
    bool hasData() const noexcept { return elementCount() > 0; }
};
struct ModelSpec {
    std::string name;
    std::string path;
    ModelFormat format = ModelFormat::Unknown;
    std::string task;
    std::string precision;
    TensorSpec input;
    TensorSpec output;
    std::vector<TensorSpec> inputs;
    std::vector<TensorSpec> outputs;
    std::vector<BackendKind> backend_preference;
    bool compact = false;
    bool allow_fallback = true;
    std::string quality_metric;
    std::string quality_op;
    double quality_threshold = 0.0;
    std::vector<TensorSpec> effectiveInputs() const {
        if (!inputs.empty())
            return inputs;
        if (!input.name.empty() || !input.shape.empty() ||
            input.element_type != ElementType::Unknown)
            return {input};
        return {};
    }
    std::vector<TensorSpec> effectiveOutputs() const {
        if (!outputs.empty())
            return outputs;
        if (!output.name.empty() || !output.shape.empty() ||
            output.element_type != ElementType::Unknown)
            return {output};
        return {};
    }
};
struct BackendCapabilities { BackendKind kind = BackendKind::Fallback; std::string name; bool available = false; bool supports_onnx = false; bool supports_engine = false; bool supports_torchscript = false; bool supports_openvino_ir = false; bool supports_gguf = false; std::vector<std::string> supported_precisions; std::string unavailable_reason; };
struct InferenceResult {
    InferenceStatus status = InferenceStatus::NotExecuted;
    BackendKind backend = BackendKind::Fallback;
    std::string backend_name = "fallback";
    std::string provider_name = "none";
    std::string reason = "backend_not_available";
    std::vector<float> output_f32;
    std::vector<int64_t> output_shape;
    std::vector<TensorBuffer> outputs;
    std::string evidence_json_fragment;
    std::string telemetry_json_fragment;
    std::string hardware_inventory_json = "{}";
    std::string hardware_selection_json = "{}";
    std::string selected_device_class = "none";
    std::string selected_device_id = "none";
    long long latency_ns = 0;
    size_t input_elements = 0;
    size_t output_elements = 0;
    double measured_energy_kwh = 0.0;
    bool measured_energy_available = false;
};

ElementType parseElementType(const std::string &value);
std::string elementTypeToString(ElementType type);
bool isSupportedCpuElementType(ElementType type);
ModelFormat parseModelFormat(const std::string &value);
BackendKind parseBackendKind(const std::string &value);
std::string backendKindToString(BackendKind kind);
std::string modelFormatToString(ModelFormat format);
std::string inferenceStatusToString(InferenceStatus status);
std::vector<int64_t> parseShapeCsv(const std::string &csv);
std::vector<float> parseFloatCsv(const std::string &csv);
size_t productOfShape(const std::vector<int64_t> &shape);
bool validateShape(const std::vector<int64_t> &shape);
bool validateInputMatchesShape(const TensorBuffer &input);
bool backendSupportsFormat(const BackendCapabilities &caps, ModelFormat format);

} // namespace shorthand::ai
