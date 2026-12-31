#include "Compiler_new_ws/Short_Hand/src/ai_runtime/ExecutionPlan.h"
#include "Compiler_new_ws/Short_Hand/src/ai_runtime/TorchTrainer.h"
#include "Compiler_new_ws/Short_Hand/src/ai_runtime/energy/ExternalMeterCollector.h"
#include "Compiler_new_ws/Short_Hand/src/ai_runtime/energy/NvmlEnergyCollector.h"
#include "Compiler_new_ws/Short_Hand/src/ai_runtime/energy/PowercapEnergyCollector.h"
#include "Compiler_new_ws/Short_Hand/src/module/Sha256.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace shorthand::ai;
using namespace shorthand::energy;
namespace fs=std::filesystem;
unsigned assertions=0;
void check(bool b,const char *reason) { ++assertions; if (!b) throw std::runtime_error(reason); }
template<class F> void rejects(F f,const char *reason) { bool failed=false; try { f(); } catch (const std::exception &) { failed=true; } check(failed,reason); }
void write(const fs::path &p,const std::string &s) { std::ofstream f(p); f<<s; if (!f) throw std::runtime_error("fixture_write_failed"); }
Instrument instrument() {
    Instrument i; i.id="test-meter"; i.calibration_id="test-cal"; i.calibration_date="2026-01-01";
    i.validation_ref="synthetic_test"; i.isolation="unit fixture"; i.uncertainty_percent=1; return i;
}
CandidateQualification candidate(unsigned threads,double joules,double latency) {
    CandidateQualification c; c.candidate.id="cpu-"+std::to_string(threads); c.candidate.threads=threads;
    c.candidate.execution_ready=true; c.candidate.model_sha256="same_model";
    for (int j=0;j<3;++j) {
        ExecutionTrial t; t.success=true; t.latency_ms_per_fu=latency;
        t.numerical.valid=t.numerical.shape_equal=t.numerical.dtype_equal=true; t.numerical.quality_score=1;
        t.energy.available=true; t.energy.evidence_class=EvidenceClass::SyntheticTest; t.energy.source_kind="physical_meter";
        t.energy.instrument=instrument(); t.energy.start_unix_seconds=1780000000+j*2; t.energy.end_unix_seconds=t.energy.start_unix_seconds+1;
        t.energy.elapsed_seconds=1; t.energy.joules=joules; normalize(t.energy,5); c.trials.push_back(t);
    }
    return c;
}
int main(int argc,char **argv) {
    try {
        if (argc!=2) throw std::runtime_error("temporary fixture directory required");
        check(counterDelta(10,40,100)==30,"counter_delta"); check(counterDelta(90,5,100)==15,"counter_wrap");
        rejects([]{counterDelta(90,5,{});},"missing_wrap_range"); rejects([]{counterDelta(100,5,100);},"impossible_counter");
        rejects([]{counterDelta(0,0,0);},"zero_range");
        EnergyMeasurement m; m.joules=200; m.elapsed_seconds=10; normalize(m,5);
        check(m.average_watts==20 && m.joules_per_fu==40,"watts_joules_fu");
        rejects([&]{normalize(m,0);},"zero_fu"); m.elapsed_seconds=-1; rejects([&]{normalize(m,5);},"negative_time");
        m.elapsed_seconds=1; m.joules=std::numeric_limits<double>::infinity(); rejects([&]{normalize(m,1);},"nonfinite_energy");
        auto meter=integratePowerSamples({{1780000000,20},{1780000001,40},{1780000003,60}},2,instrument(),EvidenceClass::SyntheticTest);
        check(meter.joules==130 && meter.joules_per_fu==65,"trapezoid"); check(!meter.claimEligible(),"synthetic_not_claim_eligible");
        auto window=integrateMeterWindow({{1780000000,20},{1780000001,40},{1780000003,60}},1780000000.5,1780000002,1,instrument());
        check(window.joules==62.5 && window.power_samples.size()==3,"meter_window_interpolation");
        check(window.source_sample_count==1 && window.maximum_source_gap_seconds==2,"real_samples_exclude_interpolated_endpoints");
        auto sparse=integrateMeterWindow({{1780000000,20},{1780000010,20}},1780000001,1780000002,1,instrument());
        check(sparse.source_sample_count==0 && sparse.sample_count==2 && sparse.maximum_source_gap_seconds==10,
            "sparse_source_gap_survives_window_clipping");
        auto exact=integrateMeterWindow({{1780000000,20},{1780000001,20},{1780000010,20}},1780000000,1780000001,1,instrument());
        check(exact.source_sample_count==2 && exact.maximum_source_gap_seconds==1,"exact_source_endpoints_count_once");
        rejects([&]{integrateMeterWindow({{1780000000,20},{1780000001,40}},1780000000.5,1780000002,1,instrument());},"meter_window_not_bracketed");
        auto malformed=window; malformed.end_unix_seconds=NAN; check(!malformed.claimEligible(),"nan_end_rejected");
        malformed=window; malformed.joules_per_fu=1; check(!malformed.claimEligible(),"inconsistent_fu_rejected");
        rejects([&]{integratePowerSamples({{1780000000,1}},1,instrument(),EvidenceClass::SyntheticTest);},"single_sample");
        rejects([&]{integratePowerSamples({{1780000000,1},{1780000000,2}},1,instrument(),EvidenceClass::SyntheticTest);},"nonmonotonic");
        rejects([&]{integratePowerSamples({{1780000000,-1},{1780000001,2}},1,instrument(),EvidenceClass::SyntheticTest);},"negative_watts");
        check(validDate("2024-02-29") && !validDate("2026-02-29") && !validDate("2026-13-01"),"calendar");
        fs::path root=argv[1]; fs::create_directories(root/"intel-rapl_0"/"intel-rapl_0_0");
        // Verify LF and CRLF external meter CSV parsing preserves raw-byte trace_sha256.
        {
            const std::string lf_csv =
                "unix_time_s,power_w\n1780000000,20\n1780000001,40\n1780000003,60\n";
            const std::string crlf_csv =
                "unix_time_s,power_w\r\n1780000000,20\r\n1780000001,40\r\n1780000003,60\r\n";
            const auto lf_path = root / "meter_lf.csv";
            const auto crlf_path = root / "meter_crlf.csv";
            {
                std::ofstream f(lf_path, std::ios::binary);
                f.write(lf_csv.data(), static_cast<std::streamsize>(lf_csv.size()));
            }
            {
                std::ofstream f(crlf_path, std::ios::binary);
                f.write(crlf_csv.data(), static_cast<std::streamsize>(crlf_csv.size()));
            }
            const auto m_lf = importPhysicalMeter(lf_path.string(), 2, instrument());
            const auto m_crlf = importPhysicalMeter(crlf_path.string(), 2, instrument());
            check(m_lf.available && m_lf.joules == 130 &&
                      m_lf.trace_sha256 == shorthand::crypto::sha256(lf_csv),
                  "meter_lf_csv");
            check(m_crlf.available && m_crlf.joules == 130 &&
                      m_crlf.trace_sha256 == shorthand::crypto::sha256(crlf_csv),
                  "meter_crlf_csv");
            check(m_lf.trace_sha256 != m_crlf.trace_sha256, "meter_raw_bytes_hash_distinct");
            const auto bad_hdr = root / "meter_bad_hdr.csv";
            const std::string bad_hdr_csv =
                "unix_time_s,power_w\r\r\n1780000000,20\r\n1780000001,40\r\n";
            {
                std::ofstream f(bad_hdr, std::ios::binary);
                f.write(bad_hdr_csv.data(), static_cast<std::streamsize>(bad_hdr_csv.size()));
            }
            rejects([&] { importPhysicalMeter(bad_hdr.string(), 1, instrument()); },
                    "meter_bad_crlf_header");
            const auto bad_row = root / "meter_bad_row.csv";
            const std::string bad_row_csv =
                "unix_time_s,power_w\r\n1780000000,20\r\n1780000001,bad\r\n";
            {
                std::ofstream f(bad_row, std::ios::binary);
                f.write(bad_row_csv.data(), static_cast<std::streamsize>(bad_row_csv.size()));
            }
            rejects([&] { importPhysicalMeter(bad_row.string(), 1, instrument()); },
                    "meter_bad_crlf_row");
        }
#ifdef __linux__
        check(PowercapEnergyCollector::platformSupported(), "rapl_platform_supported_linux");
#else
        check(!PowercapEnergyCollector::platformSupported(), "rapl_platform_unsupported_non_linux");
        {
            PowercapEnergyCollector native_rapl(instrument());
            const auto unsupported_sample = native_rapl.begin();
            check(!unsupported_sample.available &&
                      unsupported_sample.reason == "powercap_unsupported_platform",
                  "rapl_non_linux_unavailable_reason");
        }
#endif
        auto package=root/"intel-rapl_0", dram=package/"intel-rapl_0_0";
        write(package/"name","package-0\n"); write(package/"energy_uj","9000000\n"); write(package/"max_energy_range_uj","10000000\n");
        write(dram/"name","dram\n"); write(dram/"energy_uj","100\n"); write(dram/"max_energy_range_uj","10000000\n");
        auto collector=PowercapEnergyCollector::forTesting(root,instrument()); auto start=collector.begin();
        check(start.available && start.domains.size()==2,"domain_discovery");
        write(package/"energy_uj","1000000\n"); write(dram/"energy_uj","1000100\n");
        auto measurement=collector.end(start,2);
        check(measurement.available && measurement.joules==2 && measurement.domains.size()==2,"no_nested_double_count");
        check(!measurement.claimEligible() && measurement.evidence_class==EvidenceClass::SyntheticTest,"fake_rapl_claim_block");
        // At 1 W the 10 J range would appear safe using only the 2 s start
        // timestamp gap. A delayed ending read permits an unseen full wrap.
        auto bounded=instrument(); bounded.maximum_power_w=1;
        auto timed=[&](std::vector<int> seconds) {
            return PowercapEnergyCollector::forTesting(root,bounded,
                [seconds=std::move(seconds),index=std::size_t{0}]() mutable {
                    return std::chrono::steady_clock::time_point{}+std::chrono::seconds(seconds.at(index++));
                });
        };
        auto delayed=timed({0,1,2,12}); auto delayedStart=delayed.begin();
        write(package/"energy_uj","2000000\n");
        auto hiddenWrap=delayed.end(delayedStart,1);
        check(!hiddenWrap.available && hiddenWrap.reason=="counter_wrap_interval_unqualified" &&
              hiddenWrap.maximum_sample_gap_seconds==12 && hiddenWrap.joules==0,"delayed_read_hidden_positive_wrap");
        auto exactBound=timed({0,1,2,10}); auto exactStart=exactBound.begin();
        check(exactBound.end(exactStart,1).reason=="counter_wrap_interval_unqualified","exact_wrap_bound_rejected");
        auto qualified=timed({0,1,2,3}); auto qualifiedStart=qualified.begin();
        write(package/"energy_uj","4500000\n"); auto qualifiedResult=qualified.end(qualifiedStart,1);
        check(qualifiedResult.available && qualifiedResult.joules==2.5 &&
              qualifiedResult.maximum_sample_gap_seconds==3 && !qualifiedResult.claimEligible(),"full_window_power_bound");
        auto reset=timed({0,1,2,3}); auto resetStart=reset.begin();
        write(package/"energy_uj","0\n");
        check(reset.end(resetStart,1).reason=="counter_delta_exceeds_validated_power_bound","implausible_reset_rejected");
        auto changed=timed({0,1,2,3}); auto changedStart=changed.begin();
        write(package/"max_energy_range_uj","20000000\n");
        check(changed.end(changedStart,1).reason=="powercap_domains_changed","counter_range_change_rejected");
        write(package/"max_energy_range_uj","10000000\n");
        auto backwards=timed({0,2,1,3}); auto backwardsStart=backwards.begin();
        check(backwards.end(backwardsStart,1).reason=="invalid_counter_read_window","overlapping_counter_windows_rejected");
        write(package/"energy_uj","nan\n"); check(!collector.begin().available,"malformed_telemetry");
        write(package/"energy_uj","0\n"); write(package/"name","package-0\tspoof\n"); check(!collector.begin().available,"control_character");
        write(package/"name","package-0\n");
#ifndef _WIN32
        fs::create_directory_symlink(root.parent_path(),root/"rapl_escape"); check(!collector.begin().available,"symlink_escape"); fs::remove(root/"rapl_escape");
#endif
        QualificationProtocol p; p.workload="unit_workload";
        check(validateNumerical({1,2},{1,2},{1,2},{1,2},"float32",p).valid,"numeric_equal");
        check(!validateNumerical({1},{1},{1},{1},"float16",p).valid,"precision_change");
        check(!validateNumerical({1},{1},{1},{1,1},"float32",p).valid,"shape_change");
        check(!validateNumerical({1},{2},{1},{1},"float32",p).valid,"wrong_result");
        check(!validateNumerical({NAN},{NAN},{1},{1},"float32",p).valid,"nan_behavior");
        check(!validateNumerical({INFINITY},{INFINITY},{1},{1},"float32",p).valid,"inf_behavior");
        auto d=summarize({1,2,3}); check(d.mean==2 && d.median==2 && d.standard_deviation==1,"distribution");
        auto a=candidate(1,10,10), b=candidate(2,8,12), c=candidate(4,9,8);
        auto plan=simulateEnergyPlan({a,b,c},p);
        check(plan.selected_candidate==1 && !plan.comparative_energy_claim && plan.synthetic_test,"energy_not_latency");
        b.trials[0].numerical.quality_score=0.5; check(simulateEnergyPlan({a,b,c},p).selected_candidate==2,"quality_guardrail");
        b=candidate(2,8,12); b.candidate.precision="float16"; check(simulateEnergyPlan({a,b,c},p).selected_candidate==2,"precision_guardrail");
        b=candidate(2,8,12); p.maximum_latency_ms=11; check(simulateEnergyPlan({a,b,c},p).selected_candidate==2,"sla_guardrail"); p.maximum_latency_ms=0;
        b=candidate(2,8,12); b.trials[0].energy.instrument.boundary="gpu_only";
        check(simulateEnergyPlan({a,b,c},p).selected_candidate==2,"boundary_guardrail");
        b=candidate(2,8,12); b.candidate.model_sha256="different_model";
        check(simulateEnergyPlan({a,b,c},p).selected_candidate==2,"model_guardrail");
        b=candidate(2,8,12); b.candidate.device="gpu";
        check(simulateEnergyPlan({a,b},p).selected_candidate==1,"qualified_gpu_simulation");
        b.candidate.execution_ready=false; check(simulateEnergyPlan({a,b},p).selected_candidate==0,"gpu_presence_not_execution");
        auto honest=selectEnergyPlan({a,c},p); check(honest.selected_candidate==0 && !honest.comparative_energy_claim &&
            honest.selection_reason=="cpu_baseline_without_energy_optimization","no_fake_winner");
        p.require_measured_energy=true; check(!selectEnergyPlan({a,c},p).selected_candidate,"required_meter_fails_closed");
        rejects([]{cpuThreadCandidates({0});},"invalid_threads");
        ReferenceCNN cnn(42); std::array<float,64> image{}; for (unsigned i=0;i<64;++i) image[i]=(i%2)?0.8f:-0.8f;
        std::vector<float> grad; cnn.lossAndGradient(image,0,&grad);
        for (unsigned i:{0U,35U,40U,150U,336U,353U}) {
            float saved=cnn.parameters[i], eps=0.002f;
            cnn.parameters[i]=saved+eps; float plus=cnn.lossAndGradient(image,0);
            cnn.parameters[i]=saved-eps; float minus=cnn.lossAndGradient(image,0); cnn.parameters[i]=saved;
            check(std::abs((plus-minus)/(2*eps)-grad[i])<0.002,"finite_difference_gradient");
        }
        UnavailableCollector unavailable; TrainingConfiguration tc; TorchTrainer trainer;
        auto train=trainer.trainQualification(tc,unavailable);
        check(train.success && train.validation_accuracy>=0.95 && train.final_loss<train.initial_loss,"nontrivial_cpu_training");
        check(train.samples_processed==1024 && train.optimizer_steps==128 && train.epochs.size()==16 && train.steps.size()==128,"training_accounting");
        check(!train.total_energy.available && !train.total_energy.claimEligible(),"training_without_telemetry");
        auto again=trainer.trainQualification(tc,unavailable); check(train.parameters==again.parameters,"deterministic_seed");
        if (availableCpuThreads()>=2) {
            tc.threads=2; auto threaded=trainer.trainQualification(tc,unavailable);
            check(train.parameters==threaded.parameters && threaded.success,"deterministic_threaded_training");
        }
        tc.epochs=1; tc.learning_rate=1e-7f; tc.target_accuracy=1;
        check(!trainer.trainQualification(tc,unavailable).success,"training_quality_failure");
        tc.learning_rate=NAN; rejects([&]{trainer.trainQualification(tc,unavailable);},"training_invalid_hyperparameter");

        // NVML collector tests (synthetic test double + live fail-closed check)
        {
            Instrument gpu_inst = instrument();
            gpu_inst.id = "nvml-gpu-0";
            gpu_inst.boundary = "gpu_package";
            gpu_inst.maximum_power_w = 350;
            std::uint64_t mj = 100000;
            auto t0 = std::chrono::steady_clock::now();
            auto now = t0;
            auto nvml = NvmlEnergyCollector::forTesting([&](unsigned) { return mj; }, gpu_inst,
                                                        [&] { return now; }, 0);
            auto s0 = nvml.begin();
            mj = 110000;
            now = t0 + std::chrono::seconds(1); // +10 J in 1 s = 10 W
            auto r_nvml = nvml.end(s0, 5);
            check(r_nvml.available && r_nvml.source_kind == "accelerator_counter" &&
                      r_nvml.evidence_class == EvidenceClass::SyntheticTest &&
                      !r_nvml.claimEligible(),
                  "nvml_synthetic_valid");
            check(std::abs(r_nvml.joules - 10.0) < 1e-6 &&
                      std::abs(r_nvml.joules_per_fu - 2.0) < 1e-6,
                  "nvml_joules_delta");

            // Non-monotonic counter fails closed
            auto s_dec = nvml.begin();
            mj = 105000;
            now += std::chrono::seconds(1);
            auto r_dec = nvml.end(s_dec, 5);
            check(!r_dec.available && !r_dec.claimEligible(), "nvml_nonmonotonic_rejected");

            // Implausible power bound fails closed
            Instrument tight_inst = gpu_inst;
            tight_inst.maximum_power_w = 10.0;
            std::uint64_t mj2 = 200000;
            auto nvml_tight = NvmlEnergyCollector::forTesting([&](unsigned) { return mj2; },
                                                              tight_inst, [&] { return now; }, 0);
            auto s_tight = nvml_tight.begin();
            mj2 = 5000000;
            now += std::chrono::seconds(1); // +4800 J in 1 s = 4800 W > 10 W
            auto r_tight = nvml_tight.end(s_tight, 5);
            check(!r_tight.available &&
                      r_tight.reason == "counter_delta_exceeds_validated_power_bound",
                  "nvml_power_bound_rejected");

            // Live NVML without GPU hardware must fail closed without throwing
            NvmlEnergyCollector live_nvml(gpu_inst, 0);
            auto s_live = live_nvml.begin();
            auto r_live = live_nvml.end(s_live, 5);
            check(!r_live.claimEligible(), "nvml_live_fail_closed");
        }

        // Heterogeneous FAST / BALANCED / ECO policy selection across CPU, CUDA, OpenVINO, AOT vs
        // ORT, threads, graph opt levels
        {
            auto makeHetero = [&](const std::string &id, const std::string &backend,
                                  const std::string &device, const std::string &path,
                                  const std::string &opt_level, unsigned threads, double joules,
                                  double latency, const std::string &boundary = "wall_meter",
                                  const std::string &source = "physical_meter",
                                  const std::string &inst_id = "wall-meter-0") {
                auto c = candidate(threads, joules, latency);
                c.candidate.id = id;
                c.candidate.backend = backend;
                c.candidate.device = device;
                c.candidate.execution_path = path;
                c.candidate.graph_optimization_level = opt_level;
                c.candidate.backend_version = backend + "-1.0";
                c.candidate.hardware_fingerprint = "hw_fp_abc";
                for (auto &t : c.trials) {
                    t.energy.source_kind = source;
                    t.energy.instrument.id = inst_id;
                    t.energy.instrument.boundary = boundary;
                }
                return c;
            };
            // Baseline CPU ORT 1t: 20 ms/FU, 100 J total (20 J/FU)
            auto c_cpu_base =
                makeHetero("cpu_ort_1t", "onnxruntime_cpu", "cpu", "ort", "basic", 1, 100.0, 20.0);
            // CUDA GPU ORT: fastest (2 ms/FU), higher energy (90 J total = 18 J/FU)
            auto c_cuda_fast =
                makeHetero("cuda_ort_all", "onnxruntime_cuda", "gpu", "ort", "all", 1, 90.0, 2.0);
            // OpenVINO CPU 4t extended: balanced knee (5 ms/FU, 55 J total = 11 J/FU)
            auto c_ov_balanced =
                makeHetero("openvino_4t_ext", "openvino", "cpu", "ort", "extended", 4, 55.0, 5.0);
            // CPU AOT 4t all: lowest energy (12 ms/FU, 35 J total = 7 J/FU)
            auto c_aot_eco =
                makeHetero("cpu_aot_4t", "onnxruntime_cpu", "cpu", "aot", "all", 4, 35.0, 12.0);

            QualificationProtocol proto;
            proto.workload = "hetero_policy_test";
            proto.device_policy = "heterogeneous";
            proto.guardrail_evidence_ref = "ev-ref";

            proto.execution_policy = ExecutionPolicy::Fast;
            auto plan_fast =
                simulateEnergyPlan({c_cpu_base, c_cuda_fast, c_ov_balanced, c_aot_eco}, proto);
            check(plan_fast.selected_candidate &&
                      plan_fast.candidates[*plan_fast.selected_candidate].candidate.id ==
                          "cuda_ort_all",
                  "fast_selects_cuda_min_latency");
            check(plan_fast.policy == ExecutionPolicy::Fast && !plan_fast.comparative_energy_claim,
                  "fast_policy_and_synthetic_no_claim");

            proto.execution_policy = ExecutionPolicy::Balanced;
            auto plan_bal =
                simulateEnergyPlan({c_cpu_base, c_cuda_fast, c_ov_balanced, c_aot_eco}, proto);
            check(plan_bal.selected_candidate &&
                      plan_bal.candidates[*plan_bal.selected_candidate].candidate.id ==
                          "openvino_4t_ext",
                  "balanced_selects_pareto_knee");

            proto.execution_policy = ExecutionPolicy::Eco;
            auto plan_eco =
                simulateEnergyPlan({c_cpu_base, c_cuda_fast, c_ov_balanced, c_aot_eco}, proto);
            check(plan_eco.selected_candidate &&
                      plan_eco.candidates[*plan_eco.selected_candidate].candidate.id ==
                          "cpu_aot_4t",
                  "eco_selects_min_energy_aot");
            check(plan_fast.candidates[*plan_fast.selected_candidate].candidate.id !=
                          plan_bal.candidates[*plan_bal.selected_candidate].candidate.id &&
                      plan_bal.candidates[*plan_bal.selected_candidate].candidate.id !=
                          plan_eco.candidates[*plan_eco.selected_candidate].candidate.id &&
                      plan_fast.candidates[*plan_fast.selected_candidate].candidate.id !=
                          plan_eco.candidates[*plan_eco.selected_candidate].candidate.id,
                  "distinct_fast_balanced_eco_plans");

            // Energy budget enforcement rejects candidates over budget
            QualificationProtocol budget_proto = proto;
            budget_proto.execution_policy = ExecutionPolicy::Fast;
            budget_proto.energy_budget_j =
                12.0; // per-FU budget: cuda (18) and base (20) exceed; ov (11) & aot (7) pass
            auto plan_budget = simulateEnergyPlan(
                {c_cpu_base, c_cuda_fast, c_ov_balanced, c_aot_eco}, budget_proto);
            // Because baseline exceeded budget, baseline energy_valid is false -> fail closed to
            // baseline without promotion
            check(plan_budget.selected_candidate &&
                      plan_budget.candidates[*plan_budget.selected_candidate].candidate.id ==
                          "cpu_ort_1t" &&
                      !plan_budget.comparative_energy_claim,
                  "budget_fail_closed_when_baseline_exceeds");

            budget_proto.energy_budget_j = 25.0;
            // Tight carbon budget: 18 J/FU * 400 g/kWh = 0.002 gCO2e; set budget to 0.0015 ->
            // rejects cuda (18 J/FU), allows ov (11 J/FU)
            budget_proto.carbon_factor_gco2e_per_kwh = 400.0;
            budget_proto.carbon_budget_gco2e = 0.0015;
            auto c_cpu_within = makeHetero("cpu_ort_1t", "onnxruntime_cpu", "cpu", "ort", "basic",
                                           1, 65.0, 20.0); // 13 J/FU -> 0.00144 gCO2e
            auto plan_carbon = simulateEnergyPlan(
                {c_cpu_within, c_cuda_fast, c_ov_balanced, c_aot_eco}, budget_proto);
            check(plan_carbon.selected_candidate &&
                      plan_carbon.candidates[*plan_carbon.selected_candidate].candidate.id ==
                          "openvino_4t_ext",
                  "carbon_budget_filters_cuda");

            // Mismatched measurement boundary (e.g., NVML accelerator_counter vs wall_meter) cannot
            // promote ECO
            auto c_cuda_nvml =
                makeHetero("cuda_nvml", "onnxruntime_cuda", "gpu", "ort", "all", 1, 10.0, 1.0,
                           "gpu_package", "accelerator_counter", "nvml-0");
            QualificationProtocol eco_proto = proto;
            eco_proto.execution_policy = ExecutionPolicy::Eco;
            auto plan_mismatch = simulateEnergyPlan({c_cpu_base, c_cuda_nvml}, eco_proto);
            check(plan_mismatch.selected_candidate &&
                      plan_mismatch.candidates[*plan_mismatch.selected_candidate].candidate.id ==
                          "cpu_ort_1t",
                  "mismatched_boundary_rejected");
            check(plan_mismatch.candidates[1].reason ==
                      "model_or_measurement_boundary_not_comparable",
                  "mismatched_boundary_reason");

            // Fail-closed when energy telemetry unavailable: ECO retains CPU baseline &
            // comparative_energy_claim=false
            auto c_unavail_base = c_cpu_base;
            auto c_unavail_cuda = c_cuda_fast;
            for (auto &t : c_unavail_base.trials) {
                t.energy.available = false;
            }
            for (auto &t : c_unavail_cuda.trials) {
                t.energy.available = false;
            }
            auto plan_unavail = selectEnergyPlan({c_unavail_base, c_unavail_cuda}, eco_proto);
            check(plan_unavail.selected_candidate &&
                      plan_unavail.candidates[*plan_unavail.selected_candidate].candidate.id ==
                          "cpu_ort_1t",
                  "unavail_retains_cpu_baseline");
            check(!plan_unavail.comparative_energy_claim &&
                      !plan_unavail.energy_telemetry_available &&
                      !plan_unavail.fallback_reason.empty(),
                  "unavail_fail_closed_claim_false");

            // Plan cache invalidation checks
            check(isPlanCacheValid(plan_eco, "same_model", "hw_fp_abc", "onnxruntime_cpu-1.0", 1.0),
                  "cache_valid_matching_identity");
            check(!isPlanCacheValid(plan_eco, "changed_model", "hw_fp_abc", "onnxruntime_cpu-1.0",
                                    1.0),
                  "cache_invalid_on_model_hash");
            check(
                !isPlanCacheValid(plan_eco, "same_model", "changed_hw", "onnxruntime_cpu-1.0", 1.0),
                "cache_invalid_on_hw_fp");
            check(
                !isPlanCacheValid(plan_eco, "same_model", "hw_fp_abc", "onnxruntime_cpu-2.0", 1.0),
                "cache_invalid_on_backend_version");
            check(
                !isPlanCacheValid(plan_eco, "same_model", "hw_fp_abc", "onnxruntime_cpu-1.0", 0.99),
                "cache_invalid_on_quality_threshold");

            // Serialized shorthand.energy.execution_plan.v1 JSON check
            const auto plan_json = serializeEnergyExecutionPlanJson(plan_eco);
            check(plan_json.find("\"schema\":\"shorthand.energy.execution_plan.v1\"") !=
                      std::string::npos,
                  "plan_json_schema");
            check(plan_json.find("\"policy\":\"ECO\"") != std::string::npos, "plan_json_policy");
            check(plan_json.find("\"selected_candidate_id\":\"cpu_aot_4t\"") != std::string::npos,
                  "plan_json_selected");
            check(plan_json.find("\"selected_execution_path\":\"aot\"") != std::string::npos,
                  "plan_json_path");
            check(plan_json.find("\"selected_graph_optimization_level\":\"all\"") !=
                      std::string::npos,
                  "plan_json_opt_level");
            check(plan_json.find("\"comparative_energy_claim\":false") != std::string::npos,
                  "plan_json_no_claim");
            rejects([] { parseExecutionPolicy("TURBO"); }, "invalid_policy_rejected");
        }
        std::cout<<"PASS "<<assertions<<" native energy, planner and CPU CNN assertions; accuracy="<<train.validation_accuracy<<" loss="<<train.final_loss<<'\n';
    } catch (const std::exception &e) { std::cerr<<"FAIL "<<e.what()<<'\n'; return 1; }
}
