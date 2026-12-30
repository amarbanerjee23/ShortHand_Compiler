#pragma once

#include "ShorthandRuntime.h"
#include "ai_runtime/AI_Types.h"

#include <vector>

namespace shorthand::runtime_bridge {

struct RuntimeBridgeModelInput {
    const char *name;
    const char *format;
    const char *path;
    const char *task;
    const char *precision;
    const char *input_shape;
    const char *output_shape;
    const char *backend_preference;
    bool allow_fallback;
};

struct RuntimeBridgeTensorInput {
    const char *name;
    const char *element_type;
    const char *shape;
    const char *rank;
    const char *total_elements;
};

const char *bridgeAdapterContractVersion();

ai::ModelSpec buildModelSpec(const RuntimeBridgeModelInput &model,
                             const RuntimeBridgeTensorInput &input,
                             const RuntimeBridgeTensorInput &output);

ai::ModelSpec buildModelSpecMulti(const RuntimeBridgeModelInput &model,
                                  const std::vector<RuntimeBridgeTensorInput> &inputs,
                                  const std::vector<RuntimeBridgeTensorInput> &outputs);

ai::TensorBuffer buildInputTensorBuffer(const RuntimeBridgeTensorInput &input,
                                        const float *input_values,
                                        int input_count);

ai::TensorBuffer buildTypedInputTensorBuffer(const RuntimeBridgeTensorInput &input,
                                             const void *input_buffer,
                                             int input_element_count);

int runtimeStatusFromInferenceStatus(ai::InferenceStatus status);

bool bridgeRequestIsExecutionReady(const ai::ModelSpec &model,
                                   const ai::TensorBuffer &input,
                                   int output_capacity);

bool bridgeMultiRequestIsExecutionReady(const ai::ModelSpec &model,
                                        const std::vector<ai::TensorBuffer> &inputs,
                                        const std::vector<int> &output_capacities);

} // namespace shorthand::runtime_bridge
