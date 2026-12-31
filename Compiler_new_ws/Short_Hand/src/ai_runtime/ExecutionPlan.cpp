#include "ExecutionPlan.h"
#include "../module/Sha256.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <tuple>
#ifdef __linux__
#include <sched.h>
#include <sys/utsname.h>
#elif defined(__APPLE__)
#include <sys/utsname.h>
#include <sys/sysctl.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace shorthand::ai {
std::string executionPolicyToString(ExecutionPolicy policy) {
    switch (policy) {
    case ExecutionPolicy::Fast:
        return "FAST";
    case ExecutionPolicy::Balanced:
        return "BALANCED";
    case ExecutionPolicy::Eco:
        return "ECO";
    }
    return "ECO";
}
ExecutionPolicy parseExecutionPolicy(const std::string &raw) {
    std::string upper;
    upper.reserve(raw.size());
    for (unsigned char ch : raw)
        upper.push_back(static_cast<char>(std::toupper(ch)));
    if (upper == "FAST")
        return ExecutionPolicy::Fast;
    if (upper == "BALANCED")
        return ExecutionPolicy::Balanced;
    if (upper == "ECO" || upper.empty())
        return ExecutionPolicy::Eco;
    throw std::runtime_error("invalid_execution_policy");
}
void validateProtocol(const QualificationProtocol &p) {
    if (p.workload.empty() || p.workload.size() > 256 || p.functional_unit.empty() ||
        p.functional_unit.size() > 256 ||
        (p.device_policy != "cpu_first" && p.device_policy != "cpu_only" &&
         p.device_policy != "accelerator_first" && p.device_policy != "heterogeneous") ||
        p.precision != "float32" || p.math_policy != "preserve_fp32_no_quantization")
        throw std::runtime_error("invalid_workload_or_precision_contract");
    if (!p.batch_size || p.batch_size>1024 || !p.warmups || p.warmups>1000 || !p.repetitions || p.repetitions>10000 ||
        p.trials<2 || p.trials>100 || !p.units_per_trial || p.units_per_trial>10000000 ||
        !p.maximum_memory_bytes || p.maximum_memory_bytes>8ULL*1024ULL*1024ULL*1024ULL)
        throw std::runtime_error("qualification_protocol_limit");
    if (!std::isfinite(p.absolute_tolerance) || p.absolute_tolerance < 0 ||
        p.absolute_tolerance > 1e-3 || !std::isfinite(p.relative_tolerance) ||
        p.relative_tolerance < 0 || p.relative_tolerance > 1e-2 ||
        !std::isfinite(p.quality_threshold) || p.quality_threshold < 0 || p.quality_threshold > 1 ||
        !std::isfinite(p.maximum_latency_ms) || p.maximum_latency_ms < 0 ||
        !std::isfinite(p.maximum_uncertainty_percent) || p.maximum_uncertainty_percent <= 0 ||
        p.maximum_uncertainty_percent > 100 || !std::isfinite(p.energy_budget_j) ||
        p.energy_budget_j < 0 || !std::isfinite(p.carbon_budget_gco2e) ||
        p.carbon_budget_gco2e < 0 || !std::isfinite(p.carbon_factor_gco2e_per_kwh) ||
        p.carbon_factor_gco2e_per_kwh < 0)
        throw std::runtime_error("invalid_quality_or_sla_contract");
    if (p.quality_metric!="output_agreement" && p.quality_metric!="top1_agreement" && p.quality_metric!="cosine_similarity" &&
        p.quality_metric!="detector_tensor_agreement" && p.quality_metric!="validation_accuracy")
        throw std::runtime_error("unsupported_quality_metric");
}
NumericalValidation validateNumerical(const std::vector<float> &r,const std::vector<float> &a,
    const std::vector<std::int64_t> &rs,const std::vector<std::int64_t> &as,const std::string &dtype,const QualificationProtocol &p) {
    NumericalValidation n; n.shape_equal=rs==as && r.size()==a.size() && !r.empty(); n.dtype_equal=dtype==p.precision;
    n.reason="shape_or_dtype_mismatch";
    if (!n.shape_equal || !n.dtype_equal) return n;
    bool close=true; double dot=0,rn=0,an=0;
    for (std::size_t i=0;i<r.size();++i) {
        if (!std::isfinite(r[i]) || !std::isfinite(a[i])) { ++n.nonfinite_values; close=false; continue; }
        double e=std::abs(double(a[i])-r[i]);
        n.maximum_absolute_error=std::max(n.maximum_absolute_error,e);
        n.maximum_relative_error=std::max(n.maximum_relative_error,e/std::max(std::abs(double(r[i])),1e-30));
        if (e>p.absolute_tolerance+p.relative_tolerance*std::abs(double(r[i]))) close=false;
        dot+=double(r[i])*a[i]; rn+=double(r[i])*r[i]; an+=double(a[i])*a[i];
    }
    n.quality_score=close?1:0;
    if (p.quality_metric=="top1_agreement") {
        if (r.size()%p.batch_size) return n;
        const auto w=r.size()/p.batch_size; unsigned matches=0;
        for (unsigned b=0;b<p.batch_size;++b) {
            auto ri=std::max_element(r.begin()+b*w,r.begin()+(b+1)*w)-(r.begin()+b*w);
            auto ai=std::max_element(a.begin()+b*w,a.begin()+(b+1)*w)-(a.begin()+b*w);
            if (ri==ai) ++matches;
        }
        n.quality_score=double(matches)/p.batch_size;
    } else if (p.quality_metric=="cosine_similarity")
        n.quality_score=rn>0 && an>0?std::clamp(dot/std::sqrt(rn*an),0.0,1.0):(rn==an?1:0);
    n.valid=close && !n.nonfinite_values && n.quality_score>=p.quality_threshold;
    n.reason=n.valid?"numerical_and_quality_contract_satisfied":"numerical_or_quality_contract_failed"; return n;
}
Distribution summarize(const std::vector<double> &values) {
    if (values.empty()) throw std::runtime_error("empty_distribution");
    auto s=values; long double sum=0;
    for (double x:s) { if (!std::isfinite(x) || x<0) throw std::runtime_error("invalid_distribution_value"); sum+=x; }
    std::sort(s.begin(),s.end()); Distribution d; d.minimum=s.front(); d.maximum=s.back(); d.mean=double(sum/s.size());
    d.median=s.size()%2?s[s.size()/2]:s[s.size()/2-1]/2+s[s.size()/2]/2;
    long double variance=0; for (double x:s) variance+=(static_cast<long double>(x)-d.mean)*(x-d.mean);
    d.standard_deviation=s.size()>1?std::sqrt(double(variance/(s.size()-1))):0;
    if (!std::isfinite(d.mean) || !std::isfinite(d.standard_deviation)) throw std::runtime_error("distribution_overflow");
    return d;
}
namespace {
bool measured(const energy::EnergyMeasurement &m,bool simulation) {
    if (!simulation) return m.claimEligible();
    return m.available && m.evidence_class==energy::EvidenceClass::SyntheticTest &&
        std::isfinite(m.joules_per_fu) && m.joules_per_fu>0 && m.instrument.uncertainty_percent &&
        std::isfinite(*m.instrument.uncertainty_percent) && *m.instrument.uncertainty_percent>=0;
}
bool validExecutionPath(const std::string &path) {
    return path.empty() || path == "ort" || path == "aot";
}
bool validGraphOptLevel(const std::string &level) {
    return level.empty() || level == "disable" || level == "basic" || level == "extended" ||
           level == "all";
}
bool deviceAllowed(const std::string &device, const std::string &device_policy) {
    if (device_policy == "cpu_only")
        return device == "cpu";
    return true;
}
std::string escapePlanJson(const std::string &input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (unsigned char c : input) {
        if (c == '"' || c == '\\') {
            out.push_back('\\');
            out.push_back(static_cast<char>(c));
        } else if (c == '\n')
            out += "\\n";
        else if (c == '\r')
            out += "\\r";
        else if (c == '\t')
            out += "\\t";
        else if (c >= 32 && c != 127)
            out.push_back(static_cast<char>(c));
    }
    return out;
}
std::string formatJsonDouble(double v) {
    if (!std::isfinite(v))
        return "0";
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::setprecision(17) << v;
    return s.str();
}
void qualify(CandidateQualification &c,const QualificationProtocol &p,bool simulation) {
    c.execution_valid=c.energy_valid=false; c.reason="candidate_execution_or_quality_failed";
    if (!c.candidate.execution_ready || c.candidate.precision != p.precision ||
        c.candidate.math_policy != p.math_policy || c.candidate.batch_size != p.batch_size ||
        c.trials.size() != p.trials || !c.candidate.threads ||
        !validExecutionPath(c.candidate.execution_path) ||
        !validGraphOptLevel(c.candidate.graph_optimization_level))
        return;
    std::vector<double> l,e; double uncertainty=0; std::string boundary,source,instrument;
    for (const auto &t:c.trials) {
        if (!t.success || !t.numerical.valid || !t.numerical.shape_equal || !t.numerical.dtype_equal || t.numerical.nonfinite_values ||
            !std::isfinite(t.numerical.quality_score) || t.numerical.quality_score<p.quality_threshold ||
            !std::isfinite(t.latency_ms_per_fu) || t.latency_ms_per_fu<=0 ||
            (p.maximum_latency_ms>0 && t.latency_ms_per_fu>p.maximum_latency_ms)) return;
        l.push_back(t.latency_ms_per_fu); const auto &m=t.energy;
        if (!measured(m,simulation) || m.functional_units!=p.units_per_trial) continue;
        if (!e.empty() && (boundary!=m.instrument.boundary || source!=m.source_kind || instrument!=m.instrument.id)) continue;
        boundary=m.instrument.boundary; source=m.source_kind; instrument=m.instrument.id;
        e.push_back(m.joules_per_fu); uncertainty=std::max(uncertainty,*m.instrument.uncertainty_percent);
    }
    c.execution_valid=true; c.latency_ms=summarize(l); c.reason="direct_energy_unavailable_or_unqualified";
    if (e.size()!=c.trials.size()) return;
    c.joules_per_fu=summarize(e);
    c.expanded_uncertainty_percent=uncertainty+200*c.joules_per_fu.standard_deviation/c.joules_per_fu.mean;
    if (!std::isfinite(c.expanded_uncertainty_percent) || c.expanded_uncertainty_percent>p.maximum_uncertainty_percent) {
        c.reason="measurement_uncertainty_exceeds_contract"; return;
    }
    if (!simulation && p.guardrail_evidence_ref.empty()) { c.reason="guardrail_evidence_missing"; return; }
    if (p.energy_budget_j > 0 && c.joules_per_fu.mean > p.energy_budget_j) {
        c.reason = "energy_budget_exceeded";
        return;
    }
    if (p.carbon_budget_gco2e > 0 && p.carbon_factor_gco2e_per_kwh > 0) {
        const double carbon_gco2e =
            (c.joules_per_fu.mean / 3600000.0) * p.carbon_factor_gco2e_per_kwh;
        if (!std::isfinite(carbon_gco2e) || carbon_gco2e > p.carbon_budget_gco2e) {
            c.reason = "carbon_budget_exceeded";
            return;
        }
    }
    c.energy_valid=true; c.reason=simulation?"synthetic_test_candidate":"valid_measured_candidate";
}
bool hasUncertaintySeparatedEnergyReduction(const CandidateQualification &selected,
                                            const CandidateQualification &baseline,
                                            bool simulation) {
    if (simulation || !selected.energy_valid || !baseline.energy_valid)
        return false;
    return selected.joules_per_fu.mean * (1 + selected.expanded_uncertainty_percent / 100) <
           baseline.joules_per_fu.mean * (1 - baseline.expanded_uncertainty_percent / 100);
}
EnergyAwareExecutionPlan select(std::vector<CandidateQualification> candidates,const QualificationProtocol &p,bool simulation) {
    validateProtocol(p);
    EnergyAwareExecutionPlan plan;
    plan.policy = p.execution_policy;
    plan.quality_threshold = p.quality_threshold;
    plan.candidates = std::move(candidates);
    plan.synthetic_test = simulation;
    if (plan.candidates.empty() || plan.candidates.size()>16) throw std::runtime_error("invalid_candidate_count");
    std::set<std::string> ids;
    std::optional<std::size_t> baseline;
    for (std::size_t i=0;i<plan.candidates.size();++i) {
        auto &c=plan.candidates[i];
        if (c.candidate.id.empty() || !ids.insert(c.candidate.id).second) throw std::runtime_error("duplicate_candidate_id");
        qualify(c,p,simulation);
        if (c.candidate.device == "cpu" && c.candidate.threads == 1 && c.execution_valid) {
            if (!baseline || (plan.candidates[*baseline].candidate.execution_path != "ort" &&
                              c.candidate.execution_path == "ort"))
                baseline = i;
        }
    }
    if (!baseline) {
        plan.selection_reason = "cpu_baseline_failed";
        plan.fallback_reason = "cpu_baseline_failed";
        return plan;
    }
    const auto &b=plan.candidates[*baseline];
    plan.fallback_candidate_id = b.candidate.id;
    plan.model_sha256 = b.candidate.model_sha256;
    plan.hardware_fingerprint = b.candidate.hardware_fingerprint;
    plan.backend_version = b.candidate.backend_version;

    // Enforce identical measurement boundaries across all energy-valid candidates.
    std::size_t comparable_energy_count = 0;
    for (std::size_t i=0;i<plan.candidates.size();++i) {
        auto &c=plan.candidates[i];
        if (!c.energy_valid)
            continue;
        if (!deviceAllowed(c.candidate.device, p.device_policy))
            continue;
        const auto &m=c.trials.front().energy, &bm=b.trials.front().energy;
        if (c.candidate.model_sha256 != b.candidate.model_sha256 ||
            c.candidate.model_format != b.candidate.model_format || !b.energy_valid ||
            m.instrument.boundary != bm.instrument.boundary || m.source_kind != bm.source_kind ||
            m.instrument.id != bm.instrument.id) {
            c.energy_valid = false;
            c.reason = "model_or_measurement_boundary_not_comparable";
            continue;
        }
        ++comparable_energy_count;
    }
    plan.energy_telemetry_available = b.energy_valid && comparable_energy_count > 0;

    if (p.execution_policy == ExecutionPolicy::Fast) {
        const bool need_energy =
            p.require_measured_energy || p.energy_budget_j > 0 || p.carbon_budget_gco2e > 0;
        for (std::size_t i = 0; i < plan.candidates.size(); ++i) {
            const auto &c = plan.candidates[i];
            if (!c.execution_valid || !deviceAllowed(c.candidate.device, p.device_policy))
                continue;
            if (need_energy && !c.energy_valid)
                continue;
            auto key = [](const CandidateQualification &x) {
                return std::make_tuple(x.latency_ms.mean,
                                       x.energy_valid ? x.joules_per_fu.mean
                                                      : std::numeric_limits<double>::infinity(),
                                       x.candidate.device != "cpu", x.candidate.id);
            };
            if (!plan.selected_candidate || key(c) < key(plan.candidates[*plan.selected_candidate]))
                plan.selected_candidate = i;
        }
        if (plan.selected_candidate) {
            const auto &s = plan.candidates[*plan.selected_candidate];
            plan.selection_reason =
                simulation ? "synthetic_test_fast_minimum_latency" : "fast_minimum_latency";
            if (b.energy_valid && s.energy_valid) {
                plan.baseline_joules_per_fu = b.joules_per_fu.mean;
                plan.selected_joules_per_fu = s.joules_per_fu.mean;
                if (plan.baseline_joules_per_fu <= 0)
                    throw std::runtime_error("invalid_energy_baseline");
                plan.reduction_percent =
                    (plan.baseline_joules_per_fu - plan.selected_joules_per_fu) /
                    plan.baseline_joules_per_fu * 100;
                plan.comparative_energy_claim =
                    *plan.selected_candidate != *baseline &&
                    hasUncertaintySeparatedEnergyReduction(s, b, simulation);
            } else {
                plan.comparative_energy_claim = false;
                plan.fallback_reason = "physical_energy_telemetry_unavailable_or_unqualified";
            }
        } else if (!p.require_measured_energy) {
            plan.selected_candidate = baseline;
            plan.selection_reason = "cpu_baseline_without_energy_optimization";
            plan.fallback_reason = "no_fast_candidate_satisfied_contract";
        } else {
            plan.selection_reason = "required_measured_energy_unavailable";
            plan.fallback_reason = "required_measured_energy_unavailable";
        }
    } else if (p.execution_policy == ExecutionPolicy::Balanced) {
        std::vector<std::size_t> eligible;
        if (b.energy_valid) {
            for (std::size_t i = 0; i < plan.candidates.size(); ++i) {
                const auto &c = plan.candidates[i];
                if (!c.energy_valid || !deviceAllowed(c.candidate.device, p.device_policy))
                    continue;
                if (c.joules_per_fu.mean > b.joules_per_fu.mean)
                    continue;
                eligible.push_back(i);
            }
        }
        // Filter to Pareto-optimal frontier over (latency_ms.mean, joules_per_fu.mean).
        std::vector<std::size_t> pareto;
        for (std::size_t idx : eligible) {
            const auto &c = plan.candidates[idx];
            bool dominated = false;
            for (std::size_t other_idx : eligible) {
                if (other_idx == idx)
                    continue;
                const auto &o = plan.candidates[other_idx];
                if (o.latency_ms.mean <= c.latency_ms.mean &&
                    o.joules_per_fu.mean <= c.joules_per_fu.mean &&
                    (o.latency_ms.mean < c.latency_ms.mean ||
                     o.joules_per_fu.mean < c.joules_per_fu.mean)) {
                    dominated = true;
                    break;
                }
            }
            if (!dominated)
                pareto.push_back(idx);
        }
        for (std::size_t idx : pareto) {
            const auto &c = plan.candidates[idx];
            auto score = [&b](const CandidateQualification &x) {
                const double norm_lat = x.latency_ms.mean / std::max(b.latency_ms.mean, 1e-12);
                const double norm_eng =
                    x.joules_per_fu.mean / std::max(b.joules_per_fu.mean, 1e-12);
                return std::make_tuple(norm_lat + norm_eng, x.joules_per_fu.mean, x.latency_ms.mean,
                                       x.candidate.device != "cpu", x.candidate.id);
            };
            if (!plan.selected_candidate ||
                score(c) < score(plan.candidates[*plan.selected_candidate]))
                plan.selected_candidate = idx;
        }
        if (plan.selected_candidate) {
            const auto &s = plan.candidates[*plan.selected_candidate];
            plan.selection_reason =
                simulation ? "synthetic_test_balanced_energy_latency" : "balanced_energy_latency";
            plan.baseline_joules_per_fu = b.joules_per_fu.mean;
            plan.selected_joules_per_fu = s.joules_per_fu.mean;
            if (plan.baseline_joules_per_fu <= 0)
                throw std::runtime_error("invalid_energy_baseline");
            plan.reduction_percent = (plan.baseline_joules_per_fu - plan.selected_joules_per_fu) /
                                     plan.baseline_joules_per_fu * 100;
            plan.comparative_energy_claim =
                *plan.selected_candidate != *baseline &&
                hasUncertaintySeparatedEnergyReduction(s, b, simulation);
        } else if (!p.require_measured_energy) {
            plan.selected_candidate = baseline;
            plan.selection_reason = "cpu_baseline_without_energy_optimization";
            plan.fallback_reason = "physical_energy_telemetry_unavailable_or_unqualified";
        } else {
            plan.selection_reason = "required_measured_energy_unavailable";
            plan.fallback_reason = "required_measured_energy_unavailable";
        }
    } else {
        // ExecutionPolicy::Eco (default)
        for (std::size_t i = 0; i < plan.candidates.size(); ++i) {
            auto &c = plan.candidates[i];
            if (!c.energy_valid || !deviceAllowed(c.candidate.device, p.device_policy))
                continue;
            if (c.candidate.device != "cpu" && c.joules_per_fu.mean >= b.joules_per_fu.mean)
                continue;
            auto key = [](const CandidateQualification &x) {
                return std::make_tuple(x.joules_per_fu.mean, x.expanded_uncertainty_percent,
                                       x.latency_ms.mean, x.candidate.device != "cpu",
                                       x.candidate.id);
            };
            if (!plan.selected_candidate || key(c) < key(plan.candidates[*plan.selected_candidate]))
                plan.selected_candidate = i;
        }
        if (plan.selected_candidate) {
            const auto &s = plan.candidates[*plan.selected_candidate];
            plan.selection_reason = simulation ? "synthetic_test_minimum_energy"
                                               : "minimum_measured_joules_per_functional_unit";
            plan.baseline_joules_per_fu = b.joules_per_fu.mean;
            plan.selected_joules_per_fu = s.joules_per_fu.mean;
            if (plan.baseline_joules_per_fu <= 0)
                throw std::runtime_error("invalid_energy_baseline");
            plan.reduction_percent = (plan.baseline_joules_per_fu - plan.selected_joules_per_fu) /
                                     plan.baseline_joules_per_fu * 100;
            plan.comparative_energy_claim =
                *plan.selected_candidate != *baseline &&
                hasUncertaintySeparatedEnergyReduction(s, b, simulation);
        } else if (!p.require_measured_energy) {
            plan.selected_candidate = baseline;
            plan.selection_reason = "cpu_baseline_without_energy_optimization";
            plan.fallback_reason = "physical_energy_telemetry_unavailable_or_unqualified";
        } else {
            plan.selection_reason = "required_measured_energy_unavailable";
            plan.fallback_reason = "required_measured_energy_unavailable";
        }
    }

    if (plan.selected_candidate) {
        const auto &s=plan.candidates[*plan.selected_candidate];
        if (!s.candidate.backend_version.empty())
            plan.backend_version = s.candidate.backend_version;
        if (!s.candidate.hardware_fingerprint.empty())
            plan.hardware_fingerprint = s.candidate.hardware_fingerprint;
        if (!s.candidate.model_sha256.empty())
            plan.model_sha256 = s.candidate.model_sha256;
    }
    return plan;
}
}
EnergyAwareExecutionPlan selectEnergyPlan(std::vector<CandidateQualification> c,const QualificationProtocol &p) { return select(std::move(c),p,false); }
EnergyAwareExecutionPlan simulateEnergyPlan(std::vector<CandidateQualification> c,const QualificationProtocol &p) { return select(std::move(c),p,true); }
bool isPlanCacheValid(const EnergyAwareExecutionPlan &plan, const std::string &model_sha256,
                      const std::string &hardware_fingerprint, const std::string &backend_version,
                      double quality_threshold) {
    if (!plan.selected_candidate || *plan.selected_candidate >= plan.candidates.size())
        return false;
    if (!std::isfinite(quality_threshold) || !std::isfinite(plan.quality_threshold))
        return false;
    if (plan.model_sha256 != model_sha256)
        return false;
    if (plan.hardware_fingerprint != hardware_fingerprint)
        return false;
    if (plan.backend_version != backend_version)
        return false;
    if (std::abs(plan.quality_threshold - quality_threshold) > 1e-12)
        return false;
    return true;
}
std::string serializeEnergyExecutionPlanJson(const EnergyAwareExecutionPlan &plan) {
    std::ostringstream out;
    out << "{\"schema\":\"" << escapePlanJson(plan.schema) << "\"" << ",\"policy\":\""
        << executionPolicyToString(plan.policy) << "\"";
    if (plan.selected_candidate && *plan.selected_candidate < plan.candidates.size()) {
        const auto &s = plan.candidates[*plan.selected_candidate].candidate;
        out << ",\"selected_candidate_id\":\"" << escapePlanJson(s.id) << "\""
            << ",\"selected_backend\":\"" << escapePlanJson(s.backend) << "\""
            << ",\"selected_device\":\"" << escapePlanJson(s.device) << "\""
            << ",\"selected_execution_path\":\"" << escapePlanJson(s.execution_path) << "\""
            << ",\"selected_graph_optimization_level\":\""
            << escapePlanJson(s.graph_optimization_level) << "\""
            << ",\"selected_threads\":" << s.threads;
    } else {
        out << ",\"selected_candidate_id\":null" << ",\"selected_backend\":null"
            << ",\"selected_device\":null" << ",\"selected_execution_path\":null"
            << ",\"selected_graph_optimization_level\":null" << ",\"selected_threads\":0";
    }
    out << ",\"selection_reason\":\"" << escapePlanJson(plan.selection_reason) << "\""
        << ",\"fallback_candidate_id\":\"" << escapePlanJson(plan.fallback_candidate_id) << "\""
        << ",\"fallback_reason\":\"" << escapePlanJson(plan.fallback_reason) << "\""
        << ",\"model_sha256\":\"" << escapePlanJson(plan.model_sha256) << "\""
        << ",\"hardware_fingerprint\":\"" << escapePlanJson(plan.hardware_fingerprint) << "\""
        << ",\"backend_version\":\"" << escapePlanJson(plan.backend_version) << "\""
        << ",\"quality_threshold\":" << formatJsonDouble(plan.quality_threshold)
        << ",\"energy_telemetry_available\":"
        << (plan.energy_telemetry_available ? "true" : "false")
        << ",\"comparative_energy_claim\":" << (plan.comparative_energy_claim ? "true" : "false")
        << ",\"synthetic_test\":" << (plan.synthetic_test ? "true" : "false")
        << ",\"baseline_joules_per_fu\":" << formatJsonDouble(plan.baseline_joules_per_fu)
        << ",\"selected_joules_per_fu\":" << formatJsonDouble(plan.selected_joules_per_fu)
        << ",\"reduction_percent\":" << formatJsonDouble(plan.reduction_percent)
        << ",\"candidates\":[";
    for (std::size_t i = 0; i < plan.candidates.size(); ++i) {
        if (i > 0)
            out << ",";
        const auto &cq = plan.candidates[i];
        out << "{\"id\":\"" << escapePlanJson(cq.candidate.id) << "\"" << ",\"backend\":\""
            << escapePlanJson(cq.candidate.backend) << "\"" << ",\"device\":\""
            << escapePlanJson(cq.candidate.device) << "\"" << ",\"execution_path\":\""
            << escapePlanJson(cq.candidate.execution_path) << "\""
            << ",\"graph_optimization_level\":\""
            << escapePlanJson(cq.candidate.graph_optimization_level) << "\""
            << ",\"threads\":" << cq.candidate.threads
            << ",\"execution_valid\":" << (cq.execution_valid ? "true" : "false")
            << ",\"energy_valid\":" << (cq.energy_valid ? "true" : "false")
            << ",\"latency_ms_mean\":" << formatJsonDouble(cq.latency_ms.mean)
            << ",\"joules_per_fu_mean\":" << formatJsonDouble(cq.joules_per_fu.mean)
            << ",\"reason\":\"" << escapePlanJson(cq.reason) << "\"}";
    }
    out << "]}";
    return out.str();
}
unsigned availableCpuThreads() {
    unsigned n=std::max(1U,std::thread::hardware_concurrency());
#ifdef __linux__
    cpu_set_t set; CPU_ZERO(&set);
    if (sched_getaffinity(0,sizeof(set),&set)==0 && CPU_COUNT(&set)>0) n=std::min(n,static_cast<unsigned>(CPU_COUNT(&set)));
#endif
    return std::min(n,256U);
}
std::vector<unsigned> cpuThreadCandidates(const std::vector<unsigned> &requested) {
    std::set<unsigned> v{1}; unsigned cpus=availableCpuThreads();
    if (requested.empty()) { for (unsigned n:{2U,4U,8U}) if (n<=cpus) v.insert(n); }
    else for (unsigned n:requested) { if (!n || n>cpus) throw std::runtime_error("thread_candidate_exceeds_available_cpus"); v.insert(n); }
    if (v.size()>16) throw std::runtime_error("too_many_thread_candidates");
    return {v.begin(),v.end()};
}
std::string hardwareFingerprint() {
    std::ostringstream out; out<<"cpu_threads="<<availableCpuThreads()<<'\n';
#ifdef __linux__
    struct utsname host{}; if (uname(&host)==0) out<<host.sysname<<':'<<host.release<<':'<<host.machine<<'\n';
    std::ifstream cpu("/proc/cpuinfo"); std::string line;
    while (std::getline(cpu,line)) {
        if (line.rfind("model name",0)==0 || line.rfind("vendor_id",0)==0 || line.rfind("flags",0)==0 || line.rfind("Features",0)==0) out<<line<<'\n';
        if (out.tellp()>1024*1024) break;
    }
    std::ifstream governor("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"); if (std::getline(governor,line)) out<<line;
#elif defined(_WIN32)
    SYSTEM_INFO info{}; GetNativeSystemInfo(&info);
    char host[MAX_COMPUTERNAME_LENGTH+1]{}; DWORD length=sizeof(host);
    if (!GetComputerNameA(host,&length)) throw std::runtime_error("hardware_identity_unavailable");
    out<<"windows:"<<host<<':'<<info.wProcessorArchitecture<<':'<<info.wProcessorLevel<<':'<<info.wProcessorRevision<<':'<<info.dwNumberOfProcessors;
#elif defined(__APPLE__)
    struct utsname host{}; if (uname(&host)!=0) throw std::runtime_error("hardware_identity_unavailable");
    out<<host.sysname<<':'<<host.release<<':'<<host.machine<<':'<<host.nodename;
    char model[256]{}; std::size_t size=sizeof(model);
    if (sysctlbyname("hw.model",model,&size,nullptr,0)!=0 || !size || size>sizeof(model)) throw std::runtime_error("hardware_identity_unavailable");
    out<<':'<<std::string(model,size);
#else
    out<<"unsupported_platform";
#endif
    return shorthand::crypto::sha256(out.str());
}
}
