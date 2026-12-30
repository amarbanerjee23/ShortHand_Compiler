#pragma once
#include "Qualification.h"
#include "../serving/ServingRuntime.h"
#include <iosfwd>

namespace shorthand::ai {
// Additive native host API. Neither configuration nor model paths are accepted
// from serving requests. Hosts supply verified, immutable deployment artifacts.
struct ApplicationConfiguration {
    QualificationConfiguration qualification;
    std::string configuration_sha256, dataset_path, dataset_sha256, dataset_id;
    std::string dataset_source, dataset_license, dataset_split;
    unsigned features=0, classes=0, top_k=1, threads=1, workers=1;
    unsigned request_timeout_ms=1000;
    double input_min=0, input_max=1, offset=0, scale=1, minimum_accuracy=0;
    GraphOptimizationPolicy graph_optimization = GraphOptimizationPolicy::Basic;
    TelemetryMode telemetry_mode = TelemetryMode::Disabled;
};
struct LabeledDataset {
    std::vector<float> values;
    std::vector<unsigned> labels;
};
struct ClassificationBatch {
    std::vector<float> scores;
    std::vector<unsigned> predictions, top_k;
};
// One workspace per concurrent caller/worker. Reusable storage is bounded by
// the validated application shape; never shared implicitly or kept in TLS.
class ClassificationWorkspace {
    friend class ClassificationApplication;
    TensorBuffer input_;
    std::vector<float> output_scratch_;
    std::unique_ptr<PreparedInferenceBinding> binding_;
    SampledTelemetry telemetry_;
    const PreparedInference *bound_session_ = nullptr;
    std::size_t configured_input_elements_ = 0;
    std::size_t configured_output_elements_ = 0;
    bool telemetry_configured_ = false;

  public:
    const SampledTelemetry &telemetry() const noexcept { return telemetry_; }
    void configureTelemetry(TelemetryMode mode, std::uint64_t sample_every = 1) noexcept {
        telemetry_ = SampledTelemetry{};
        telemetry_.mode = mode;
        telemetry_.sample_every = sample_every ? sample_every : 1;
        telemetry_configured_ = true;
    }
    std::uint64_t bindingCount() const noexcept { return binding_ ? binding_->bindCount() : 0; }
};
ApplicationConfiguration readApplicationConfiguration(const std::string &);
LabeledDataset readLabeledDataset(const ApplicationConfiguration &);
// Diagnostic clock partition, never energy or uninstrumented latency evidence.
struct ClassificationProfile {
    PreparedInferenceProfile backend;
    std::uint64_t preprocessing_ns=0, prepared_call_ns=0, output_validation_ns=0;
    std::uint64_t postprocessing_ns=0, total_ns=0, completed=0;
    bool success=false;
};
class ClassificationApplication {
public:
    explicit ClassificationApplication(ApplicationConfiguration);
    // Concurrent calls use the same prepared session and local request buffers.
    ClassificationBatch classify(const std::vector<float> &) const;
    // Resident host path: append directly into caller-owned aggregate buffers.
    // This avoids per-batch result-vector allocation/copy while preserving the
    // same validation, numerical and top-k semantics as classify().
    void classifyAppend(const std::vector<float> &,std::vector<float> &scores,
                        std::vector<unsigned> &predictions,std::vector<unsigned> &top_k) const;
    void classifyAppend(const float *,std::size_t,ClassificationWorkspace &,
                        std::vector<float> &scores,std::vector<unsigned> &predictions,
                        std::vector<unsigned> &top_k) const;
    ClassificationBatch classifyProfiled(const std::vector<float> &,ClassificationProfile &) const;
    ClassificationBatch classifyProfiled(const std::vector<float> &,ClassificationProfile &,ClassificationWorkspace &) const;
    serving::HandlerResult handle(const serving::Request &,const serving::CancellationToken &) const;
    std::string runtimeVersion() const;
private:
    ApplicationConfiguration configuration_;
    std::unique_ptr<PreparedInference> session_;
    bool normalization_guaranteed_finite_ = false;
    bool exact_f32_scale_only_ = false;
    float input_min_f32_ = 0.0f, input_max_f32_ = 0.0f, scale_f32_ = 1.0f;
};
shorthand::c3eco::Json profileApplication(const ApplicationConfiguration &);
shorthand::c3eco::Json evaluateApplication(const ApplicationConfiguration &,bool serving);
shorthand::c3eco::Json describeApplication(const ApplicationConfiguration &);
void serveApplicationStream(const ApplicationConfiguration &,std::istream &,std::ostream &);
// Reuses the native physical-meter parser/integrator for independent runners.
shorthand::c3eco::Json applicationMeterWindow(const ApplicationConfiguration &,double,double,std::uint64_t);
}
