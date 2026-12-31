#pragma once
#include "../AI_Backend.h"
namespace shorthand::ai {
class OnnxRuntimeBackend final : public AIBackend {
  public:
    BackendKind kind() const override;
    std::string name() const override;
    BackendCapabilities capabilities() const override;
    bool canLoad(const ModelSpec &model) const override;
    InferenceResult infer(const ModelSpec &model, const TensorBuffer &input) override;
    InferenceResult inferMulti(const ModelSpec &model,
                               const std::vector<TensorBuffer> &inputs) override;
    std::unique_ptr<PreparedInference> prepare(const ModelSpec &,const InferenceConfiguration &,std::string &) override;
};
class OnnxRuntimeCudaBackend final : public AIBackend {
  public:
    BackendKind kind() const override;
    std::string name() const override;
    BackendCapabilities capabilities() const override;
    bool canLoad(const ModelSpec &model) const override;
    InferenceResult infer(const ModelSpec &model, const TensorBuffer &input) override;
    std::unique_ptr<PreparedInference> prepare(const ModelSpec &, const InferenceConfiguration &,
                                               std::string &) override;
};
} // namespace shorthand::ai
