#pragma once
#include "energy/EnergyMeasurement.h"
#include <string>
#include <vector>
namespace shorthand::ai {
enum class ExecutionPolicy { Fast, Balanced, Eco };
std::string executionPolicyToString(ExecutionPolicy);
ExecutionPolicy parseExecutionPolicy(const std::string &);

struct NumericalValidation {
    bool valid=false, shape_equal=false, dtype_equal=false;
    double maximum_absolute_error=0, maximum_relative_error=0, quality_score=0;
    std::size_t nonfinite_values=0;
    std::string reason;
};
struct QualificationProtocol {
    std::string workload, functional_unit="successful_inference", quality_metric="output_agreement";
    std::string device_policy="cpu_first", precision="float32", math_policy="preserve_fp32_no_quantization";
    std::string guardrail_evidence_ref, profile_sha256;
    ExecutionPolicy execution_policy=ExecutionPolicy::Eco;
    unsigned batch_size=1, warmups=2, repetitions=5, trials=3;
    std::uint64_t units_per_trial=5, maximum_memory_bytes=1024ULL*1024ULL*1024ULL;
    double absolute_tolerance=1e-5, relative_tolerance=1e-4, quality_threshold=1;
    double maximum_latency_ms=0, maximum_uncertainty_percent=20;
    double energy_budget_j=0, carbon_budget_gco2e=0, carbon_factor_gco2e_per_kwh=0;
    bool require_measured_energy=false;
};
struct ExecutionCandidate {
    std::string id, backend="onnxruntime_cpu", device="cpu", device_id="cpu:0";
    std::string precision="float32", math_policy="preserve_fp32_no_quantization";
    std::string model_sha256, model_format="onnx", backend_version;
    std::string execution_path="ort", graph_optimization_level="basic";
    std::string hardware_fingerprint;
    unsigned threads=1, batch_size=1;
    double quality_threshold=1.0;
    bool execution_ready=false;
};
struct ExecutionTrial {
    bool success=false;
    std::string reason;
    double latency_ms_per_fu=0;
    NumericalValidation numerical;
    energy::EnergyMeasurement energy;
};
struct Distribution { double mean=0, median=0, standard_deviation=0, minimum=0, maximum=0; };
struct CandidateQualification {
    ExecutionCandidate candidate;
    std::vector<ExecutionTrial> trials;
    std::vector<std::pair<std::string,energy::EnergyMeasurement>> phases;
    bool execution_valid=false, energy_valid=false;
    std::string reason;
    Distribution latency_ms, joules_per_fu;
    double expanded_uncertainty_percent=0;
};
struct EnergyAwareExecutionPlan {
    std::string schema="shorthand.energy.execution_plan.v1";
    ExecutionPolicy policy=ExecutionPolicy::Eco;
    std::vector<CandidateQualification> candidates;
    std::optional<std::size_t> selected_candidate;
    std::string selection_reason="unavailable";
    std::string fallback_candidate_id;
    std::string fallback_reason;
    std::string model_sha256;
    std::string hardware_fingerprint;
    std::string backend_version;
    double quality_threshold=1.0;
    bool energy_telemetry_available=false;
    bool comparative_energy_claim=false, synthetic_test=false;
    double reduction_percent=0, baseline_joules_per_fu=0, selected_joules_per_fu=0;
};
void validateProtocol(const QualificationProtocol &);
NumericalValidation validateNumerical(const std::vector<float> &,const std::vector<float> &,
    const std::vector<std::int64_t> &,const std::vector<std::int64_t> &,const std::string &,const QualificationProtocol &);
Distribution summarize(const std::vector<double> &);
EnergyAwareExecutionPlan selectEnergyPlan(std::vector<CandidateQualification>,const QualificationProtocol &);
// Unit-test-only simulation produces synthetic_test decisions and never claims.
EnergyAwareExecutionPlan simulateEnergyPlan(std::vector<CandidateQualification>,const QualificationProtocol &);
bool isPlanCacheValid(const EnergyAwareExecutionPlan &plan,
                      const std::string &model_sha256,
                      const std::string &hardware_fingerprint,
                      const std::string &backend_version,
                      double quality_threshold);
std::string serializeEnergyExecutionPlanJson(const EnergyAwareExecutionPlan &plan);
unsigned availableCpuThreads();
std::vector<unsigned> cpuThreadCandidates(const std::vector<unsigned> &requested={});
std::string hardwareFingerprint();
}
