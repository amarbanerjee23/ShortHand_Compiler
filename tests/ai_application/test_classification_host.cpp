#include "Compiler_new_ws/Short_Hand/src/ai_runtime/ApplicationQualification.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <future>
#include <iostream>
#include <limits>
#include <new>
#include <numeric>
#include <stdexcept>
using namespace shorthand::ai;

#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
#define SHORTHAND_TEST_COUNT_ALLOCS 0
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
#define SHORTHAND_TEST_COUNT_ALLOCS 0
#else
#define SHORTHAND_TEST_COUNT_ALLOCS 1
#endif
#else
#define SHORTHAND_TEST_COUNT_ALLOCS 1
#endif

#if SHORTHAND_TEST_COUNT_ALLOCS
namespace {
std::atomic<bool> g_count_allocs{false};
std::atomic<std::uint64_t> g_alloc_count{0};
} // namespace
void *operator new(std::size_t sz) {
    if (g_count_allocs.load(std::memory_order_relaxed))
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    if (void *p = std::malloc(sz ? sz : 1))
        return p;
    throw std::bad_alloc();
}
void *operator new[](std::size_t sz) { return ::operator new(sz); }
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif
[[gnu::noinline]] void operator delete(void *p) noexcept { std::free(p); }
[[gnu::noinline]] void operator delete[](void *p) noexcept { std::free(p); }
[[gnu::noinline]] void operator delete(void *p, std::size_t) noexcept { std::free(p); }
[[gnu::noinline]] void operator delete[](void *p, std::size_t) noexcept { std::free(p); }
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
#endif

thread_local int fault=0;
thread_local const float *input_address=nullptr;
thread_local std::vector<float> observed_input;
thread_local std::vector<float> custom_output_scores;
thread_local unsigned session_classes = 3;
namespace shorthand::c3eco {
void require(bool ok,const std::string &message) { if (!ok) throw std::runtime_error(message); }
}
class Session final: public PreparedInference {
public:
TensorSpec inputSpec() const override { TensorSpec s; s.shape={2,2}; s.element_count=4; s.element_type=ElementType::Float32; return s; }
TensorSpec outputSpec() const override {
    TensorSpec s;
    s.shape = {2, session_classes};
    s.element_count = 2 * session_classes;
    s.element_type = ElementType::Float32;
    return s;
}
std::string runtimeVersion() const override { return "test-double"; }
InferenceResult run(const TensorBuffer &input) override {
    input_address=input.f32_data.data(); observed_input=input.f32_data;
    InferenceResult r; r.status=InferenceStatus::Success;
    if (!custom_output_scores.empty()) {
        r.output_f32 = custom_output_scores;
    } else {
        r.output_f32 = {input.f32_data[0], 1, 1, input.f32_data[2], 1, 1};
    }
    if(fault==1) r.output_f32.back()=std::numeric_limits<float>::quiet_NaN();
    if(fault==2) r.output_f32.pop_back();
    if(fault==3) {r.status=InferenceStatus::RuntimeError; r.reason="test_failure";}
    return r;
}
CompactExecutionStatus
runApplicationValidatedBound(const TensorBuffer &input, const ApplicationValidatedInput &validated,
                             float *output, std::size_t output_elements,
                             PreparedInferenceBinding *binding, std::string *error_detail = nullptr,
                             SampledTelemetry *telemetry = nullptr) override {
    if (fault != 0 || !custom_output_scores.empty()) {
        return PreparedInference::runApplicationValidatedBound(
            input, validated, output, output_elements, binding, error_detail, telemetry);
    }
    input_address = input.f32_data.data();
#if SHORTHAND_TEST_COUNT_ALLOCS
    if (!g_count_allocs.load(std::memory_order_relaxed))
        observed_input = input.f32_data;
#else
    observed_input = input.f32_data;
#endif
    const float *in = input.f32Data();
    output[0] = in[0];
    output[1] = 1.0f;
    output[2] = 1.0f;
    output[3] = in[2];
    output[4] = 1.0f;
    output[5] = 1.0f;
    CompactExecutionStatus status;
    status.status = InferenceStatus::Success;
    status.backend = BackendKind::Fallback;
    status.reason_code = "executed";
    status.input_elements = input.f32Size();
    status.output_elements = output_elements;
    if (telemetry)
        telemetry->record(true, status.input_elements, output_elements, 0, false);
    return status;
}
InferenceResult runProfiled(const TensorBuffer &input,PreparedInferenceProfile &p) override {
    if (fault==4) return PreparedInference::runProfiled(input,p);
    p={}; const auto start=std::chrono::steady_clock::now();
    auto r=run(input);
    p.session_run_ns=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count());
    p.total_ns=p.session_run_ns; p.success=r.status==InferenceStatus::Success;
    if (fault==5) ++p.total_ns; // Corrupt a synthetic partition to test rejection.
    return r;
}
};
namespace shorthand::ai {
AIRuntime::AIRuntime(std::shared_ptr<HardwareProbe>,HardwareRoutingPolicy) {}
std::unique_ptr<PreparedInference> AIRuntime::prepare(const ModelSpec &,const InferenceConfiguration &,std::string &) { return std::make_unique<Session>(); }
}
void check(bool ok) { if(!ok) throw std::runtime_error("regression"); }
template<class F> void rejects(F f,const std::string &reason) {
    try { f(); } catch(const std::runtime_error &e) { check(e.what()==reason); return; }
    throw std::runtime_error("expected rejection: "+reason);
}
int main() {
    ApplicationConfiguration c; c.features=2;c.classes=3;c.top_k=3;c.input_max=16;c.scale=.5;
    c.qualification.protocol.batch_size=2;c.qualification.model.input.shape={2,2};c.qualification.model.output.shape={2,3};
    ClassificationApplication app(c);
    auto full=app.classify({4,0,0,0});
    check(full.scores==std::vector<float>({2,1,1,0,1,1}));
    check(full.predictions==std::vector<unsigned>({0,1}));
    check(full.top_k==std::vector<unsigned>({0,1,2,1,2,0}));
    auto partial=app.classify({0,0});check(partial.scores.size()==3 && partial.top_k.size()==3);
    check(app.classify({4,0,0,0}).scores==full.scores);
    // Caller-owned resident aggregates append atomically. Failures must roll all
    // output vectors back to their exact prior state.
    std::vector<float> aggregate_scores=full.scores;
    std::vector<unsigned> aggregate_predictions=full.predictions,aggregate_top=full.top_k;
    app.classifyAppend({0,0},aggregate_scores,aggregate_predictions,aggregate_top);
    check(aggregate_scores.size()==full.scores.size()+3);
    check(aggregate_predictions.size()==full.predictions.size()+1);
    check(aggregate_top.size()==full.top_k.size()+3);
    const auto stable_scores=aggregate_scores;
    const auto stable_predictions=aggregate_predictions;
    const auto stable_top=aggregate_top;
    for(int mode:{1,2,3}) {
        fault=mode;
        const std::string reason=mode==1?"nonfinite_application_output":
            mode==2?"application_output_count_mismatch":"application_inference_failed:test_failure";
        rejects([&]{app.classifyAppend({0,0},aggregate_scores,aggregate_predictions,aggregate_top);},reason);
        check(aggregate_scores==stable_scores && aggregate_predictions==stable_predictions && aggregate_top==stable_top);
    }
    fault=0;
    ClassificationWorkspace workspace;
    std::vector<float> raw={4,0,8,0}, reused_scores;
    std::vector<unsigned> reused_predictions,reused_top;
    app.classifyAppend(raw.data(),raw.size(),workspace,reused_scores,reused_predictions,reused_top);
    const auto *allocated=input_address;
    raw={0,0};
    app.classifyAppend(raw.data(),raw.size(),workspace,reused_scores,reused_predictions,reused_top);
    check(input_address==allocated && observed_input==std::vector<float>({0,0,0,0}));
    const auto saved_scores=reused_scores;
    const auto saved_predictions=reused_predictions,saved_top=reused_top;
    for (int mode:{1,2,3}) {
        fault=mode;
        rejects([&]{app.classifyAppend(raw.data(),raw.size(),workspace,reused_scores,reused_predictions,reused_top);},
            mode==1?"nonfinite_application_output":mode==2?"application_output_count_mismatch":"application_inference_failed:test_failure");
        check(reused_scores==saved_scores && reused_predictions==saved_predictions && reused_top==saved_top);
    }
    fault=0;
    rejects([&]{app.classifyAppend(nullptr,2,workspace,reused_scores,reused_predictions,reused_top);},"invalid_application_batch");
    raw={4,0,0,0};
    app.classifyAppend(raw.data(),raw.size(),workspace,reused_scores,reused_predictions,reused_top);
    check(input_address==allocated && reused_predictions.back()==1);
    for(auto raw: {std::vector<float>{}, {1}, {1,2,3,4,5,6}})
        rejects([&]{app.classify(raw);},"invalid_application_batch");
    for(float bad:{-1.f,17.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
        rejects([&]{app.classify({bad,0});},"application_input_outside_range");
    fault=1;rejects([&]{app.classify({0,0});},"nonfinite_application_output");
    fault=2;rejects([&]{app.classify({0,0});},"application_output_count_mismatch");
    fault=3;rejects([&]{app.classify({0,0});},"application_inference_failed:test_failure");fault=0;
    ClassificationProfile profile;
    auto profiled=app.classifyProfiled({4,0,0,0},profile);
    check(profile.success && profile.completed==2);
    check(profile.backend.success && profile.backend.total_ns<=profile.prepared_call_ns);
    check(profile.total_ns==profile.preprocessing_ns+profile.prepared_call_ns+
          profile.output_validation_ns+profile.postprocessing_ns);
    check(profiled.scores==full.scores && profiled.predictions==full.predictions && profiled.top_k==full.top_k);
    check(app.classifyProfiled({0,0},profile).scores.size()==3 && profile.completed==1);
    rejects([&]{app.classifyProfiled({17,0},profile);},"application_input_outside_range");
    check(!profile.success && !profile.completed && !profile.total_ns);
    for (int mode:{1,2,3}) {
        fault=mode; profile.success=true;profile.total_ns=123;
        const std::string reason=mode==1?"nonfinite_application_output":
            mode==2?"application_output_count_mismatch":"application_inference_failed:test_failure";
        rejects([&]{app.classifyProfiled({0,0},profile);},reason);
        check(!profile.success && !profile.completed && !profile.total_ns && !profile.backend.success && !profile.backend.total_ns);
    }
    fault=4;
    check(app.classify({0,0}).scores.size()==3); // Ordinary calls never invoke profiling.
    rejects([&]{app.classifyProfiled({0,0},profile);},"application_inference_failed:prepared_profiling_unavailable");
    check(!profile.success && !profile.backend.success);
    fault=5;
    rejects([&]{app.classifyProfiled({0,0},profile);},"invalid_prepared_profile");
    check(!profile.success && !profile.backend.success);
    fault=0;
    // A long alternating full/tail sequence catches retained input pollution.
    // Caller result vectors are bounded independently from workspace storage.
    for(int n=0;n<2000;++n) {
        raw={float(n%17),0,float((n+1)%17),0};
        if(n%2) raw.resize(2);
        reused_scores.clear(); reused_predictions.clear(); reused_top.clear();
        app.classifyAppend(raw.data(),raw.size(),workspace,reused_scores,reused_predictions,reused_top);
        check(input_address==allocated);
        check(observed_input==std::vector<float>({raw[0]*.5f,0,raw.size()==4?raw[2]*.5f:0,0}));
        check(reused_scores.size()==raw.size()/2*3 && reused_predictions.size()==raw.size()/2);
        const auto scores=reused_scores; const auto predictions=reused_predictions,top=reused_top;
        if(n%25==0) {
            raw[0]=17;
            rejects([&]{app.classifyAppend(raw.data(),raw.size(),workspace,reused_scores,reused_predictions,reused_top);},"application_input_outside_range");
            check(reused_scores==scores && reused_predictions==predictions && reused_top==top);
        }
    }
    std::cout<<"PASS workspace soak: 2000 alternating full/tail calls, 80 rejected-input rollbacks\n";
    // Verify zero steady-state heap allocations in classifyAppend after warmup.
    {
        ClassificationWorkspace zero_alloc_ws;
        std::vector<float> zraw = {4, 0, 8, 0};
        std::vector<float> zscores;
        std::vector<unsigned> zpreds, ztop;
        zscores.reserve(6);
        zpreds.reserve(2);
        ztop.reserve(6);
        app.classifyAppend(zraw.data(), zraw.size(), zero_alloc_ws, zscores, zpreds,
                           ztop); // warmup
#if SHORTHAND_TEST_COUNT_ALLOCS
        g_alloc_count.store(0, std::memory_order_relaxed);
        g_count_allocs.store(true, std::memory_order_relaxed);
        for (int iter = 0; iter < 50; ++iter) {
            zscores.clear();
            zpreds.clear();
            ztop.clear();
            app.classifyAppend(zraw.data(), zraw.size(), zero_alloc_ws, zscores, zpreds, ztop);
        }
        g_count_allocs.store(false, std::memory_order_relaxed);
        check(g_alloc_count.load(std::memory_order_relaxed) == 0);
#endif
    }
    // Verify specialized top-k matches std::partial_sort bit-for-bit across
    // boundary k values (1, 2, 3, 4, 5, 8, classes), ties, negative scores, and -0.0/+0.0.
    {
        const unsigned test_classes = 10;
        session_classes = test_classes;
        const std::vector<std::vector<float>> score_cases = {
            {-0.0f, 0.0f, -0.0f, 0.0f, -1.0f, -1.0f, -2.0f, -2.0f, -3.0f, -3.0f,
             -10.f, -5.f, -5.f,  -1.f, -20.f, -1.f,  -5.f,  -0.5f, -0.5f, -100.f},
            {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f,
             0.f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f},
            {9.f, 8.f, 7.f, 6.f, 5.f, 4.f, 3.f, 2.f, 1.f, 0.f,
             3.f, 7.f, 7.f, 2.f, 9.f, 9.f, 1.f, 7.f, 4.f, 9.f}};
        for (unsigned k : {1U, 2U, 3U, 4U, 5U, 8U, test_classes}) {
            ApplicationConfiguration tk_cfg = c;
            tk_cfg.classes = test_classes;
            tk_cfg.top_k = k;
            tk_cfg.qualification.model.output.shape = {2, test_classes};
            ClassificationApplication tk_app(tk_cfg);
            for (const auto &sc : score_cases) {
                custom_output_scores = sc;
                auto res = tk_app.classify({0, 0, 0, 0});
                for (unsigned row = 0; row < 2; ++row) {
                    std::vector<unsigned> ref(test_classes);
                    std::iota(ref.begin(), ref.end(), 0U);
                    std::partial_sort(ref.begin(), ref.begin() + k, ref.end(),
                                      [&](unsigned a, unsigned b_lbl) {
                                          const float x = sc[row * test_classes + a];
                                          const float y = sc[row * test_classes + b_lbl];
                                          return x == y ? a < b_lbl : x > y;
                                      });
                    check(res.predictions[row] == ref[0]);
                    for (unsigned m = 0; m < k; ++m)
                        check(res.top_k[row * k + m] == ref[m]);
                }
            }
        }
        custom_output_scores.clear();
        session_classes = 3;
    }
    std::vector<std::future<void>> workers;
    for(int i=0;i<4;++i) workers.push_back(std::async(std::launch::async,[&]{ClassificationWorkspace own;for(int n=0;n<100;++n) {ClassificationProfile local;check(app.classifyProfiled({4,0,0,0},local,own).scores==full.scores && local.success);}}));
    for(auto &worker:workers) worker.get();
    std::cout<<"PASS host classification: full/partial batches, ties, error preservation, padding validation, concurrent calls (test backend; not ONNX or energy evidence)\n";
}
