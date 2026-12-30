#pragma once
#include "AI_Telemetry.h"
#include "AI_Types.h"
#include <algorithm>
#include <cstdint>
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
    GraphOptimizationPolicy graph_optimization=GraphOptimizationPolicy::Basic;
    TelemetryMode telemetry_mode=TelemetryMode::Disabled;
    std::uint64_t telemetry_sample_every=1;
    // Optional immutable, self-contained ONNX snapshot. Session construction
    // consumes these exact bytes; it must not reopen a potentially changed path.
    std::vector<unsigned char> model_bytes;
};
// Caller-owned opaque binding workspace for reusing backend tensor wrappers
// across repeated fixed-shape invocations. Never shared concurrently across
// threads; automatically rebinds when input/output addresses or sizes change.
class PreparedInferenceBinding {
public:
    virtual ~PreparedInferenceBinding() = default;
    virtual void reset() noexcept = 0;
    virtual std::uint64_t bindCount() const noexcept { return 0; }
    virtual const void *ownerTag() const noexcept { return nullptr; }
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
    virtual std::unique_ptr<PreparedInferenceBinding> createBinding() { return nullptr; }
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
    // Zero-allocation steady-state handle fast path. Retains finite-value and
    // shape/size checks while avoiding per-call string/JSON allocations.
    virtual InferenceStatus runIntoFast(const float *,std::size_t,float *,std::size_t,const char **reason_out) {
        if (reason_out) *reason_out="fast_path_unsupported";
        return InferenceStatus::BackendUnavailable;
    }

    // Generic pre-bound output path returning lightweight status without
    // per-call InferenceResult/TelemetryTimer string churn. Retains all public
    // input validation performed by runInto().
    virtual CompactExecutionStatus runBound(const TensorBuffer &input,float *output,std::size_t output_elements,
                                            PreparedInferenceBinding *binding,
                                            std::string *error_detail=nullptr,
                                            SampledTelemetry *telemetry=nullptr) {
        (void)binding;
        if (error_detail) error_detail->clear();
        const auto result=runInto(input,output,output_elements);
        CompactExecutionStatus status;
        status.status=result.status;
        status.backend=result.backend;
        status.reason_code=result.status==InferenceStatus::Success?"executed":"runtime_error";
        status.input_elements=input.f32Size();
        status.output_elements=result.output_f32.empty()?result.output_elements:0;
        status.latency_ns=result.latency_ns;
        status.latency_sampled=result.latency_ns>0;
        if (result.status!=InferenceStatus::Success && error_detail) *error_detail=result.reason;
        if (telemetry) {
            telemetry->record(status.status==InferenceStatus::Success,status.input_elements,
                              status.output_elements,status.latency_ns,status.latency_sampled);
        }
        return status;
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
    virtual CompactExecutionStatus runApplicationValidatedBound(const TensorBuffer &input,
                                                                const ApplicationValidatedInput &validated,
                                                                float *output,std::size_t output_elements,
                                                                PreparedInferenceBinding *binding,
                                                                std::string *error_detail=nullptr,
                                                                SampledTelemetry *telemetry=nullptr) {
        (void)binding;
        if (error_detail) error_detail->clear();
        const auto result=runApplicationValidatedInto(input,validated,output,output_elements);
        CompactExecutionStatus status;
        status.status=result.status;
        status.backend=result.backend;
        status.reason_code=result.status==InferenceStatus::Success?"executed":"runtime_error";
        status.input_elements=input.f32Size();
        status.output_elements=result.output_f32.empty()?result.output_elements:0;
        status.latency_ns=result.latency_ns;
        status.latency_sampled=result.latency_ns>0;
        if (result.status!=InferenceStatus::Success && error_detail) *error_detail=result.reason;
        if (telemetry) {
            telemetry->record(status.status==InferenceStatus::Success,status.input_elements,
                              status.output_elements,status.latency_ns,status.latency_sampled);
        }
        return status;
    }
    virtual CompactExecutionStatus runApplicationValidatedBoundProfiled(const TensorBuffer &input,
                                                                        const ApplicationValidatedInput &validated,
                                                                        float *output,std::size_t output_elements,
                                                                        PreparedInferenceBinding *binding,
                                                                        PreparedInferenceProfile &profile,
                                                                        std::string *error_detail=nullptr,
                                                                        SampledTelemetry *telemetry=nullptr) {
        (void)binding;
        if (error_detail) error_detail->clear();
        const auto result=runApplicationValidatedIntoProfiled(input,validated,output,output_elements,profile);
        CompactExecutionStatus status;
        status.status=result.status;
        status.backend=result.backend;
        status.reason_code=result.status==InferenceStatus::Success?"executed":"runtime_error";
        status.input_elements=input.f32Size();
        status.output_elements=result.output_f32.empty()?result.output_elements:0;
        status.latency_ns=result.latency_ns;
        status.latency_sampled=result.latency_ns>0;
        if (result.status!=InferenceStatus::Success && error_detail) *error_detail=result.reason;
        if (telemetry) {
            telemetry->record(status.status==InferenceStatus::Success,status.input_elements,
                              status.output_elements,status.latency_ns,status.latency_sampled);
        }
        return status;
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
