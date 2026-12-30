#pragma once
#include "AI_Types.h"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace shorthand::ai {
class ClassificationApplication;
// Capability token for the application host's already-finite normalized input.
// The constructor is private so external callers cannot opt out of backend
// finite validation. Shape/dtype/size checks remain mandatory in every path.
class ApplicationValidatedInput final {
private:
    ApplicationValidatedInput() = default;
    friend class ClassificationApplication;
};
struct InferenceConfiguration {
    unsigned threads=1;
    std::size_t maximum_tensor_elements=16U*1024U*1024U;
    // Optional immutable, self-contained ONNX snapshot. Session construction
    // consumes these exact bytes; it must not reopen a potentially changed path.
    std::vector<unsigned char> model_bytes;
};
// Opt-in diagnostics. These clocks never authorize latency or energy claims.
struct PreparedInferenceProfile {
    std::uint64_t setup_ns=0, input_validation_ns=0, tensor_setup_ns=0;
    std::uint64_t session_run_ns=0, output_copy_ns=0, telemetry_ns=0, total_ns=0;
    bool success=false;
};
class PreparedInference {
public:
    virtual ~PreparedInference() = default;
    virtual InferenceResult run(const TensorBuffer &) = 0;
    virtual InferenceResult runMulti(const std::vector<TensorBuffer> &inputs) {
        if (inputs.size() == 1) return run(inputs.front());
        InferenceResult result;
        result.status = InferenceStatus::RuntimeError;
        result.reason = "prepared_multi_io_unavailable";
        return result;
    }
    virtual InferenceResult runProfiled(const TensorBuffer &,PreparedInferenceProfile &profile) {
        profile={};
        // This header is also included by the exception-disabled compiler.
        InferenceResult result;
        result.status=InferenceStatus::BackendUnavailable;
        result.reason="prepared_profiling_unavailable";
        return result;
    }
    // Internal application-only fast path. The token cannot be constructed by
    // ordinary callers; backends may skip only checks already guaranteed by the
    // application host. Default implementations retain the full validation path.
    // Generic preallocated-output path. Unlike the application-only overload,
    // this retains every public input validation performed by run(). Backends
    // may override it to bind the destination directly and avoid a temporary
    // output vector. Callers that require transactional rollback must provide
    // runtime-owned scratch and commit it only after a successful result.
    virtual InferenceResult runInto(const TensorBuffer &input,float *output,std::size_t output_elements) {
        if (!output || !output_elements) {
            InferenceResult result;
            result.status=InferenceStatus::RuntimeError;
            result.reason="invalid_preallocated_output";
            return result;
        }
        auto result=run(input);
        if (result.status!=InferenceStatus::Success) return result;
        if (result.output_f32.size()!=output_elements) {
            result.status=InferenceStatus::RuntimeError;
            result.reason="prepared_output_size_mismatch";
            result.output_f32.clear();
            return result;
        }
        std::copy(result.output_f32.begin(),result.output_f32.end(),output);
        result.output_f32.clear();
        result.output_elements=output_elements;
        return result;
    }
    virtual InferenceResult runIntoProfiled(const TensorBuffer &input,float *output,std::size_t output_elements,
                                            PreparedInferenceProfile &profile) {
        profile={};
        return runInto(input,output,output_elements);
    }

    virtual InferenceResult runApplicationValidated(const TensorBuffer &input,const ApplicationValidatedInput &) {
        return run(input);
    }
    virtual InferenceResult runApplicationValidatedProfiled(const TensorBuffer &input,const ApplicationValidatedInput &,
                                                              PreparedInferenceProfile &profile) {
        return runProfiled(input,profile);
    }
    // Internal application-only output-buffer path. Backends without native
    // preallocated-output support preserve semantics through the existing
    // validated path. Invalid destinations fail closed without writing.
    virtual InferenceResult runApplicationValidatedInto(const TensorBuffer &input,const ApplicationValidatedInput &validated,
                                                        float *output,std::size_t output_elements) {
        if (!output || !output_elements) {
            InferenceResult result;
            result.status=InferenceStatus::RuntimeError;
            result.reason="invalid_preallocated_output";
            return result;
        }
        auto result=runApplicationValidated(input,validated);
        if (result.status!=InferenceStatus::Success) return result;
        if (result.output_f32.size()!=output_elements)
            return result; // Preserve the caller's historical output-count error.
        std::copy(result.output_f32.begin(),result.output_f32.end(),output);
        result.output_f32.clear();
        result.output_elements=output_elements;
        return result;
    }
    virtual InferenceResult runApplicationValidatedIntoProfiled(const TensorBuffer &input,const ApplicationValidatedInput &validated,
                                                                 float *output,std::size_t output_elements,
                                                                 PreparedInferenceProfile &profile) {
        if (!output || !output_elements) {
            profile={};
            InferenceResult result;
            result.status=InferenceStatus::RuntimeError;
            result.reason="invalid_preallocated_output";
            return result;
        }
        auto result=runApplicationValidatedProfiled(input,validated,profile);
        if (result.status!=InferenceStatus::Success) return result;
        if (result.output_f32.size()!=output_elements)
            return result; // Preserve the caller's historical output-count error.
        std::copy(result.output_f32.begin(),result.output_f32.end(),output);
        result.output_f32.clear();
        result.output_elements=output_elements;
        return result;
    }
    virtual TensorSpec inputSpec() const = 0;
    virtual TensorSpec outputSpec() const = 0;
    virtual std::vector<TensorSpec> inputSpecs() const { return {inputSpec()}; }
    virtual std::vector<TensorSpec> outputSpecs() const { return {outputSpec()}; }
    virtual std::string runtimeVersion() const = 0;
};
class AIBackend { public: virtual ~AIBackend() = default; virtual BackendKind kind() const = 0; virtual std::string name() const = 0; virtual BackendCapabilities capabilities() const = 0; virtual bool canLoad(const ModelSpec &model) const = 0; virtual InferenceResult infer(const ModelSpec &model, const TensorBuffer &input) = 0;
    virtual InferenceResult inferMulti(const ModelSpec &model, const std::vector<TensorBuffer> &inputs) {
        if (inputs.size() == 1) return infer(model, inputs.front());
        InferenceResult result;
        result.status = InferenceStatus::InvalidInput;
        result.backend = kind();
        result.backend_name = name();
        result.reason = "multi_io_not_supported_by_backend";
        return result;
    }
    virtual std::unique_ptr<PreparedInference> prepare(const ModelSpec &,const InferenceConfiguration &,std::string &error) {
        error="prepared_execution_unavailable"; return nullptr;
    }
};
class BackendRegistry { public: void registerBackend(std::unique_ptr<AIBackend> backend); AIBackend *select(const ModelSpec &model); std::vector<BackendCapabilities> capabilities() const; private: std::vector<std::unique_ptr<AIBackend>> backends; };
} // namespace shorthand::ai
