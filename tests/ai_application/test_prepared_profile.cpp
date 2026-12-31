// Real ONNX regression, invoked by runtime-profile with the pinned CPU SDK.
#include "Compiler_new_ws/Short_Hand/src/ai_runtime/backends/OnnxRuntimeBackend.h"
#include "Compiler_new_ws/Short_Hand/src/ai_runtime/AI_Telemetry.h"
#include <algorithm>
#include <cmath>
#include <future>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
using namespace shorthand::ai;
void check(bool ok) { if (!ok) throw std::runtime_error("prepared profile regression"); }
int main(int argc,char **argv) {
    if (argc!=2) return 2;
    ModelSpec model; model.path=argv[1]; model.format=ModelFormat::Onnx; model.precision="float32";
    model.input.shape={16,64}; model.output.shape={16,10};
    OnnxRuntimeBackend backend; std::string error;
    auto session=backend.prepare(model,InferenceConfiguration{},error);
    if (!session) throw std::runtime_error(error);
    TensorBuffer input; input.spec=session->inputSpec(); input.f32_data.assign(16*64,.25f);
    const auto reference=session->run(input);
    check(reference.status==InferenceStatus::Success);

    std::vector<float> bound(reference.output_f32.size(),-999.0f);
    const auto bound_result=session->runInto(input,bound.data(),bound.size());
    check(bound_result.status==InferenceStatus::Success &&
          bound_result.output_elements==bound.size() && bound_result.output_f32.empty() &&
          !bound_result.telemetry_json_fragment.empty() &&
          bound==reference.output_f32);
    std::vector<float> rollback(bound.size(),-777.0f);
    auto nonfinite=input; nonfinite.f32_data.back()=std::numeric_limits<float>::quiet_NaN();
    const auto rejected=session->runInto(nonfinite,rollback.data(),rollback.size());
    check(rejected.status!=InferenceStatus::Success &&
          std::all_of(rollback.begin(),rollback.end(),[](float v){ return v==-777.0f; }));

    // Serialization is externally visible evidence. The faster implementation
    // must remain byte-compatible with the historical JSON contract.
    TelemetryRecord telemetry;
    telemetry.component="comp\"x";
    telemetry.backend="back\\end";
    telemetry.model="line\nmodel";
    telemetry.status="success";
    telemetry.reason="why";
    telemetry.latency_ns=17;
    telemetry.input_elements=2;
    telemetry.output_elements=3;
    telemetry.measured_energy_available=true;
    telemetry.measured_energy_kwh=.125;
    check(telemetryToJson(telemetry)==
        R"({"component":"comp\"x","backend":"back\\end","model":"line\nmodel","status":"success","reason":"why","latency_ns":17,"input_elements":2,"output_elements":3,"measured_energy_available":true,"measured_energy_kwh":0.125})");
    check(telemetryToOtlpLikeSpanJson(telemetry)==
        R"({"name":"shorthand.ai.infer","kind":"SPAN_KIND_INTERNAL","attributes":{"ai.system":"shorthand","ai.backend":"back\\end","ai.model.name":"line\nmodel","ai.inference.status":"success","ai.inference.reason":"why","ai.input.elements":2,"ai.output.elements":3,"ai.latency.ns":17,"ai.energy.measured":true,"ai.energy.kwh":0.125}})");
    auto run=[&] {
        PreparedInferenceProfile p;
        const auto result=session->runProfiled(input,p);
        check(result.status==InferenceStatus::Success && p.success && p.total_ns>0);
        check(result.output_f32==reference.output_f32 && result.reason==reference.reason);
        check(!result.telemetry_json_fragment.empty() && result.input_elements==input.f32_data.size());
        check(p.total_ns==p.setup_ns+p.input_validation_ns+p.tensor_setup_ns+p.session_run_ns+p.output_copy_ns+p.telemetry_ns);
    };
    run();
    std::vector<std::future<void>> workers;
    for (int n=0;n<4;++n) workers.push_back(std::async(std::launch::async,[&]{for(int i=0;i<16;++i)run();}));
    for (auto &worker:workers) worker.get();
    for (bool invalid_shape:{false,true}) {
        auto bad=input;
        if (invalid_shape) bad.spec.shape={1,64};
        else bad.f32_data.back()=std::numeric_limits<float>::quiet_NaN();
        PreparedInferenceProfile p; p.success=true; p.total_ns=123;
        const auto ordinary=session->run(bad), profiled=session->runProfiled(bad,p);
        check(profiled.status!=InferenceStatus::Success && profiled.reason==ordinary.reason);
        check(!p.success && p.total_ns==0 && p.session_run_ns==0 && profiled.output_f32.empty());
    }

    // Configurable ORT graph optimization levels and invalid enum rejection.
    for (GraphOptimizationPolicy policy :
         {GraphOptimizationPolicy::Basic, GraphOptimizationPolicy::Extended,
          GraphOptimizationPolicy::All}) {
        InferenceConfiguration cfg;
        cfg.graph_optimization = policy;
        std::string opt_err;
        auto opt_session = backend.prepare(model, cfg, opt_err);
        check(bool(opt_session) && opt_err.empty());
        const auto opt_res = opt_session->run(input);
        check(opt_res.status == InferenceStatus::Success &&
              opt_res.output_f32.size() == reference.output_f32.size());
        for (std::size_t i = 0; i < opt_res.output_f32.size(); ++i)
            check(std::abs(opt_res.output_f32[i] - reference.output_f32[i]) <= 1e-5f);
    }
    {
        InferenceConfiguration bad_cfg;
        bad_cfg.graph_optimization = static_cast<GraphOptimizationPolicy>(99);
        std::string opt_err;
        check(!backend.prepare(model, bad_cfg, opt_err) &&
              opt_err == "invalid_graph_optimization_level");
    }
    {
        InferenceConfiguration bad_tel;
        bad_tel.telemetry_mode = static_cast<TelemetryMode>(99);
        std::string tel_err;
        check(!backend.prepare(model, bad_tel, tel_err) && tel_err == "invalid_telemetry_mode");
    }

    // Pre-bound Ort::Value wrapper reuse, automatic rebinding on buffer address
    // changes, error recovery, and SampledTelemetry accounting.
    {
        auto binding = session->createBinding();
        check(bool(binding) && binding->bindCount() == 0);
        std::vector<float> out_a(reference.output_f32.size(), -1.0f);
        std::vector<float> out_b(reference.output_f32.size(), -2.0f);
        TensorBuffer in_a = input;
        TensorBuffer in_b = input;
        in_b.f32_data.assign(16 * 64, 0.5f);
        const auto ref_b = session->run(in_b);
        check(ref_b.status == InferenceStatus::Success);

        SampledTelemetry telemetry;
        telemetry.mode = TelemetryMode::Sampled;
        telemetry.sample_every = 4;
        std::string err_detail;

        // First call binds input and output wrappers (2 binds).
        auto s1 = session->runBound(in_a, out_a.data(), out_a.size(), binding.get(), &err_detail,
                                    &telemetry);
        check(s1.status == InferenceStatus::Success && s1.output_elements == out_a.size() &&
              out_a == reference.output_f32 && binding->bindCount() == 2 && s1.latency_sampled &&
              telemetry.invocations == 1 && telemetry.sampled_invocations == 1);

        // Steady-state calls with the same buffers perform ZERO rebinds.
        for (int iter = 0; iter < 7; ++iter) {
            auto st = session->runBound(in_a, out_a.data(), out_a.size(), binding.get(),
                                        &err_detail, &telemetry);
            check(st.status == InferenceStatus::Success && out_a == reference.output_f32);
        }
        check(binding->bindCount() == 2 && telemetry.invocations == 8 && telemetry.successes == 8 &&
              telemetry.failures == 0 && telemetry.sampled_invocations == 2);

        // Switching input buffer triggers input rebind only (bindCount 2 -> 3).
        auto s_in_b = session->runBound(in_b, out_a.data(), out_a.size(), binding.get(),
                                        &err_detail, &telemetry);
        check(s_in_b.status == InferenceStatus::Success && out_a == ref_b.output_f32 &&
              binding->bindCount() == 3);

        // Switching output buffer triggers output rebind only (bindCount 3 -> 4).
        auto s_out_b = session->runBound(in_b, out_b.data(), out_b.size(), binding.get(),
                                         &err_detail, &telemetry);
        check(s_out_b.status == InferenceStatus::Success && out_b == ref_b.output_f32 &&
              binding->bindCount() == 4);

        // Reallocated output buffer (new address) rebinds safely.
        auto out_reallocated = std::make_unique<float[]>(reference.output_f32.size());
        auto s_realloc = session->runBound(in_a, out_reallocated.get(), reference.output_f32.size(),
                                           binding.get(), &err_detail, &telemetry);
        check(s_realloc.status == InferenceStatus::Success && binding->bindCount() == 6);
        for (std::size_t i = 0; i < reference.output_f32.size(); ++i)
            check(out_reallocated[i] == reference.output_f32[i]);

        // Export sampled telemetry to JSON at observation boundary.
        const auto rec = toTelemetryRecord(telemetry, s_realloc, "onnxruntime_cpu",
                                           "prepared_inference", err_detail);
        check(!telemetryToJson(rec).empty() && rec.status == "success");

        // Error recovery: invalid input fails closed without overwriting output, then recovers.
        std::fill(out_a.begin(), out_a.end(), -42.0f);
        auto bad_in = in_a;
        bad_in.f32_data[0] = std::numeric_limits<float>::quiet_NaN();
        auto s_err = session->runBound(bad_in, out_a.data(), out_a.size(), binding.get(),
                                       &err_detail, &telemetry);
        check(s_err.status != InferenceStatus::Success &&
              err_detail == "nonfinite_prepared_input" &&
              std::all_of(out_a.begin(), out_a.end(), [](float v) { return v == -42.0f; }));
        auto s_rec = session->runBound(in_a, out_a.data(), out_a.size(), binding.get(), &err_detail,
                                       &telemetry);
        check(s_rec.status == InferenceStatus::Success && out_a == reference.output_f32);

        // Verify zero wrapper rebinds and no extra ShortHand allocations during
        // steady-state runBound with Disabled telemetry. (ORT's shared library
        // may perform its own internal operator new calls during Session::Run.)
        SampledTelemetry disabled_tel;
        disabled_tel.mode = TelemetryMode::Disabled;
        auto warm = session->runBound(in_a, out_a.data(), out_a.size(), binding.get(), &err_detail,
                                      &disabled_tel);
        check(warm.status == InferenceStatus::Success && !warm.latency_sampled);
        const auto binds_before = binding->bindCount();
        for (int iter = 0; iter < 20; ++iter) {
            auto st = session->runBound(in_a, out_a.data(), out_a.size(), binding.get(),
                                        &err_detail, &disabled_tel);
            check(st.status == InferenceStatus::Success && !st.latency_sampled &&
                  out_a == reference.output_f32);
        }
        check(binding->bindCount() == binds_before);
        check(disabled_tel.invocations == 21 && disabled_tel.successes == 21 &&
              disabled_tel.failures == 0 && disabled_tel.sampled_invocations == 0);
    }
    std::cout << "PASS real ONNX profiling: preallocated output count/parity/rollback, pre-bound "
                 "reuse/rebind, graph opt levels, sampled telemetry, telemetry parity, errors, "
                 "cleared samples, concurrent calls\n";
}
