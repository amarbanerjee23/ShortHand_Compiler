#include "AIRuntimeBridgeAdapter.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace shorthand::runtime_bridge {
namespace {
std::string safe(const char *value) { return value ? std::string(value) : std::string(); }

ai::TensorSpec buildTensorSpec(const RuntimeBridgeTensorInput &input) {
    ai::TensorSpec spec;
    spec.name = safe(input.name);
    spec.element_type = ai::parseElementType(safe(input.element_type));
    spec.shape = ai::parseShapeCsv(safe(input.shape));
    spec.element_count = ai::productOfShape(spec.shape);
    spec.dynamic = spec.shape.empty();
    return spec;
}
} // namespace

const char *bridgeAdapterContractVersion() {
    return "shorthand.runtime.ai_runtime_execution_adapter.v1";
}

ai::ModelSpec buildModelSpec(const RuntimeBridgeModelInput &model,
                             const RuntimeBridgeTensorInput &input,
                             const RuntimeBridgeTensorInput &output) {
    ai::ModelSpec spec;
    spec.name = safe(model.name);
    spec.format = ai::parseModelFormat(safe(model.format));
    spec.path = safe(model.path);
    spec.task = safe(model.task);
    spec.precision = safe(model.precision);
    spec.input = buildTensorSpec(input);
    spec.output = buildTensorSpec(output);
    spec.allow_fallback = model.allow_fallback;

    const std::string backend = safe(model.backend_preference);
    if (!backend.empty()) {
        spec.backend_preference.push_back(ai::parseBackendKind(backend));
    }
    if (spec.backend_preference.empty() && spec.allow_fallback) {
        spec.backend_preference.push_back(ai::BackendKind::Fallback);
    }

    return spec;
}

ai::ModelSpec buildModelSpecMulti(const RuntimeBridgeModelInput &model,
                                  const std::vector<RuntimeBridgeTensorInput> &inputs,
                                  const std::vector<RuntimeBridgeTensorInput> &outputs) {
    ai::ModelSpec spec;
    spec.name = safe(model.name);
    spec.format = ai::parseModelFormat(safe(model.format));
    spec.path = safe(model.path);
    spec.task = safe(model.task);
    spec.precision = safe(model.precision);
    spec.allow_fallback = model.allow_fallback;

    for (const auto &in : inputs) spec.inputs.push_back(buildTensorSpec(in));
    for (const auto &out : outputs) spec.outputs.push_back(buildTensorSpec(out));
    if (!spec.inputs.empty()) spec.input = spec.inputs.front();
    if (!spec.outputs.empty()) spec.output = spec.outputs.front();

    const std::string backend = safe(model.backend_preference);
    if (!backend.empty()) {
        spec.backend_preference.push_back(ai::parseBackendKind(backend));
    }
    if (spec.backend_preference.empty() && spec.allow_fallback) {
        spec.backend_preference.push_back(ai::BackendKind::Fallback);
    }

    return spec;
}

ai::TensorBuffer buildInputTensorBuffer(const RuntimeBridgeTensorInput &input,
                                        const float *input_values,
                                        int input_count) {
    ai::TensorBuffer buffer;
    buffer.spec = buildTensorSpec(input);
    if (input_values && input_count > 0) {
        buffer.f32_data.assign(input_values, input_values + input_count);
    }
    return buffer;
}

ai::TensorBuffer buildTypedInputTensorBuffer(const RuntimeBridgeTensorInput &input,
                                             const void *input_buffer,
                                             int input_element_count) {
    ai::TensorBuffer buffer;
    buffer.spec = buildTensorSpec(input);
    if (!input_buffer || input_element_count <= 0) return buffer;
    const std::size_t n = static_cast<std::size_t>(input_element_count);
    switch (buffer.spec.element_type) {
        case ai::ElementType::Float32: {
            const auto *p = static_cast<const float *>(input_buffer);
            buffer.f32_data.assign(p, p + n);
            break;
        }
        case ai::ElementType::Int8: {
            const auto *p = static_cast<const std::int8_t *>(input_buffer);
            buffer.i8_data.assign(p, p + n);
            break;
        }
        case ai::ElementType::UInt8: {
            const auto *p = static_cast<const std::uint8_t *>(input_buffer);
            buffer.u8_data.assign(p, p + n);
            break;
        }
        case ai::ElementType::Int32: {
            const auto *p = static_cast<const std::int32_t *>(input_buffer);
            buffer.i32_data.assign(p, p + n);
            break;
        }
        case ai::ElementType::Int64: {
            const auto *p = static_cast<const std::int64_t *>(input_buffer);
            buffer.i64_data.assign(p, p + n);
            break;
        }
        case ai::ElementType::Bool: {
            const auto *p = static_cast<const std::uint8_t *>(input_buffer);
            buffer.bool_data.resize(n);
            for (std::size_t i = 0; i < n; ++i) buffer.bool_data[i] = p[i] ? 1 : 0;
            break;
        }
        default:
            break;
    }
    return buffer;
}

int runtimeStatusFromInferenceStatus(ai::InferenceStatus status) {
    switch (status) {
        case ai::InferenceStatus::Success:
            return SHORTHAND_RUNTIME_OK;
        case ai::InferenceStatus::BackendUnavailable:
            return SHORTHAND_RUNTIME_BACKEND_UNAVAILABLE;
        case ai::InferenceStatus::InvalidInput:
            return SHORTHAND_RUNTIME_INVALID_INPUT;
        case ai::InferenceStatus::RuntimeError:
            return SHORTHAND_RUNTIME_RUNTIME_ERROR;
        case ai::InferenceStatus::NotExecuted:
            return SHORTHAND_RUNTIME_NOT_EXECUTED;
    }
    return SHORTHAND_RUNTIME_RUNTIME_ERROR;
}

bool bridgeRequestIsExecutionReady(const ai::ModelSpec &model,
                                   const ai::TensorBuffer &input,
                                   int output_capacity) {
    if (model.name.empty() || model.path.empty()) return false;
    if (model.format == ai::ModelFormat::Unknown) return false;
    if (model.input.element_type != ai::ElementType::Float32) return false;
    if (model.output.element_type != ai::ElementType::Float32) return false;
    if (!ai::validateShape(model.input.shape) || !ai::validateShape(model.output.shape)) return false;
    if (!ai::validateInputMatchesShape(input)) return false;
    if (!input.f32Data() || !input.f32Size()) return false;
    if (output_capacity <= 0) return false;
    return static_cast<std::size_t>(output_capacity) >= model.output.element_count;
}

bool bridgeMultiRequestIsExecutionReady(const ai::ModelSpec &model,
                                        const std::vector<ai::TensorBuffer> &inputs,
                                        const std::vector<int> &output_capacities) {
    if (model.name.empty() || model.path.empty()) return false;
    if (model.format == ai::ModelFormat::Unknown) return false;
    const auto expected_inputs = model.effectiveInputs();
    const auto expected_outputs = model.effectiveOutputs();
    if (expected_inputs.empty() || expected_outputs.empty()) return false;
    if (inputs.size() != expected_inputs.size()) return false;
    if (output_capacities.size() != expected_outputs.size()) return false;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (!ai::isSupportedCpuElementType(inputs[i].spec.element_type)) return false;
        if (!ai::validateShape(inputs[i].spec.shape)) return false;
        if (!ai::validateInputMatchesShape(inputs[i])) return false;
    }
    for (std::size_t i = 0; i < expected_outputs.size(); ++i) {
        if (!ai::isSupportedCpuElementType(expected_outputs[i].element_type)) return false;
        if (!ai::validateShape(expected_outputs[i].shape)) return false;
        if (output_capacities[i] <= 0) return false;
        if (static_cast<std::size_t>(output_capacities[i]) < expected_outputs[i].element_count) return false;
    }
    return true;
}

} // namespace shorthand::runtime_bridge
