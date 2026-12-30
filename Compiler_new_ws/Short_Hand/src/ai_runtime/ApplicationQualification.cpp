#include "ApplicationQualification.h"
#include "energy/ExternalMeterCollector.h"
#include "../module/Sha256.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <istream>
#include <ostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <utility>
#ifdef __linux__
#include <sys/resource.h>
#endif
#ifndef SHORTHAND_QUALIFICATION_REVISION
#define SHORTHAND_QUALIFICATION_REVISION "unversioned"
#endif
namespace shorthand::ai {
namespace {
using namespace shorthand::c3eco;
using J=Json;
using Clock=std::chrono::steady_clock;
template<class T> J numbers(const std::vector<T> &v) { J j=makeJsonArray(); for (auto n:v) j.array.push_back(makeJsonNumber(n, "nonfinite_application_report")); return j; }
unsigned integer(const J &j,const char *key,unsigned low,unsigned high) {
    double n=jsonNumber(j,key); require(n>=low && n<=high && std::floor(n)==n,"invalid_application_integer:"+std::string(key)); return static_cast<unsigned>(n);
}
bool digest(const std::string &s) { return s.size()==64 && s.find_first_not_of("0123456789abcdef")==std::string::npos; }
std::string snapshot(const std::string &path,const std::string &hash) {
    namespace fs=std::filesystem;
    require(digest(hash) && !fs::is_symlink(fs::symlink_status(path)) && fs::is_regular_file(path),"invalid_application_artifact");
    const auto bytes=readFile(path);
    require(shorthand::crypto::sha256(bytes)==hash,"application_artifact_sha256_mismatch"); return bytes;
}
void textField(const std::string &s) {
    require(!s.empty() && s.size()<=1024,"invalid_application_provenance");
    for (unsigned char c:s) require(c>=32 && c!=127,"unsafe_application_provenance");
}
std::uint64_t memoryBytes() {
#ifdef __linux__
    rusage r{}; if (getrusage(RUSAGE_SELF,&r)==0) return static_cast<std::uint64_t>(r.ru_maxrss)*1024;
#endif
    return 0;
}
double milliseconds(Clock::time_point start) { return std::chrono::duration<double,std::milli>(Clock::now()-start).count(); }
J statistics(std::vector<double> v) {
    require(!v.empty(),"missing_application_timings"); auto d=summarize(v); std::sort(v.begin(),v.end());
    return makeJsonObject({{"mean",makeJsonNumber(d.mean, "nonfinite_application_report")},{"median",makeJsonNumber(d.median, "nonfinite_application_report")},{"sample_standard_deviation",makeJsonNumber(d.standard_deviation, "nonfinite_application_report")},
        {"p95",makeJsonNumber(v[static_cast<std::size_t>(std::ceil(.95*v.size()))-1], "nonfinite_application_report")},{"raw",numbers(v)}});
}
}
ApplicationConfiguration readApplicationConfiguration(const std::string &path) {
    const auto bytes=shorthand::c3eco::readFile(path); const auto j=shorthand::c3eco::parseJson(bytes);
    requireExactKeys(j,{"schema","qualification_config","qualification_sha256","dataset_path","dataset_sha256","dataset_id",
        "dataset_source","dataset_license","dataset_split","features","classes","top_k","threads","workers","request_timeout_ms",
        "input_min","input_max","offset","scale","minimum_accuracy"},"application configuration");
    require(jsonString(j,"schema")=="shorthand.ai.application.config.v1","invalid_application_schema");
    ApplicationConfiguration c; c.configuration_sha256=shorthand::crypto::sha256(bytes);
    const auto qpath=jsonString(j,"qualification_config"), qhash=jsonString(j,"qualification_sha256"); snapshot(qpath,qhash);
    c.qualification=readQualificationConfiguration(qpath);
    require(c.qualification.configuration_sha256==qhash,"qualification_changed_during_read");
    require(c.qualification.mode=="inference","application_requires_inference");
    c.dataset_path=jsonString(j,"dataset_path"); c.dataset_sha256=jsonString(j,"dataset_sha256");
    require(digest(c.dataset_sha256),"invalid_dataset_sha256");
    c.dataset_id=jsonString(j,"dataset_id"); c.dataset_source=jsonString(j,"dataset_source");
    c.dataset_license=jsonString(j,"dataset_license"); c.dataset_split=jsonString(j,"dataset_split");
    for (const auto &s:{c.dataset_id,c.dataset_source,c.dataset_license,c.dataset_split}) textField(s);
    c.features=integer(j,"features",1,4096); c.classes=integer(j,"classes",2,256); c.top_k=integer(j,"top_k",1,c.classes);
    c.threads=integer(j,"threads",1,256); c.workers=integer(j,"workers",1,16); c.request_timeout_ms=integer(j,"request_timeout_ms",1,30000);
    c.input_min=jsonNumber(j,"input_min"); c.input_max=jsonNumber(j,"input_max"); c.offset=jsonNumber(j,"offset"); c.scale=jsonNumber(j,"scale");
    c.minimum_accuracy=jsonNumber(j,"minimum_accuracy");
    require(c.minimum_accuracy>0 && c.minimum_accuracy<=1 && c.input_min<c.input_max && c.scale!=0,"invalid_application_numeric_contract");
    for (double v:{c.input_min,c.input_max,c.offset,c.scale}) require(std::isfinite(v) && std::abs(v)<=1e6,"invalid_application_preprocessing");
    auto &q=c.qualification; const auto b=q.protocol.batch_size;
    require(q.model.input.shape==std::vector<std::int64_t>{b,c.features} && q.model.output.shape==std::vector<std::int64_t>{b,c.classes},"application_requires_batched_classifier_shapes");
    require(std::find(q.threads.begin(),q.threads.end(),c.threads)!=q.threads.end(),"application_thread_not_in_protocol");
    require(q.protocol.trials<=25 && q.protocol.warmups<=20,"application_trial_limit");
    require(std::uint64_t(c.workers)*b*c.features<=16U*1024U*1024U,"application_worker_memory_limit");
    return c;
}
LabeledDataset readLabeledDataset(const ApplicationConfiguration &c) {
    const auto bytes=snapshot(c.dataset_path,c.dataset_sha256); std::istringstream stream(bytes); std::string line;
    LabeledDataset d; std::vector<bool> represented(c.classes,false);
    while (std::getline(stream,line)) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        require(!line.empty() && line.size()<=65536,"invalid_dataset_line");
        require(d.labels.size()<100000 && (d.labels.size()+1)*c.features<=16U*1024U*1024U,"dataset_size_limit");
        std::istringstream row(line); std::string field; std::vector<double> values;
        while (std::getline(row,field,',')) {
            require(!field.empty() && field.size()<=64 && values.size()<=c.features,"invalid_dataset_columns");
            std::size_t end=0; const double v=std::stod(field,&end);
            require(end==field.size() && std::isfinite(v),"nonfinite_or_malformed_dataset_value"); values.push_back(v);
        }
        require(line.back()!=',' && values.size()==c.features+1,"invalid_dataset_columns");
        const double label=values.back(); require(label>=0 && label<c.classes && std::floor(label)==label,"invalid_dataset_label");
        d.labels.push_back(static_cast<unsigned>(label)); represented[d.labels.back()]=true;
        for (unsigned k=0;k<c.features;++k) { require(values[k]>=c.input_min && values[k]<=c.input_max,"dataset_value_outside_range"); d.values.push_back(static_cast<float>(values[k])); }
    }
    require(d.labels.size()>=c.classes && std::all_of(represented.begin(),represented.end(),[](bool v){return v;}),"dataset_requires_all_classes");
    require(d.labels.size()*std::uint64_t(c.qualification.protocol.repetitions)*c.qualification.protocol.trials<=50000000,"application_work_limit");
    const auto &p=c.qualification.protocol;
    const auto batches=(d.labels.size()+p.batch_size-1)/p.batch_size;
    require(d.labels.size()*c.classes<=262144 && batches*std::uint64_t(p.repetitions)*p.trials<=100000,"application_report_size_limit");
    return d;
}
ClassificationApplication::ClassificationApplication(ApplicationConfiguration c):configuration_(std::move(c)) {
    const auto &limits=configuration_; const auto batch=limits.qualification.protocol.batch_size;
    require(limits.features>0 && limits.features<=4096 && limits.classes>=2 && limits.classes<=256 &&
        limits.top_k>0 && limits.top_k<=limits.classes && batch>0 && batch<=1024 &&
        std::isfinite(limits.input_min) && std::isfinite(limits.input_max) && limits.input_min<limits.input_max &&
        std::isfinite(limits.offset) && std::isfinite(limits.scale) && limits.scale!=0,"invalid_application_host_configuration");
    require(limits.qualification.model.input.shape==std::vector<std::int64_t>{batch,limits.features} &&
        limits.qualification.model.output.shape==std::vector<std::int64_t>{batch,limits.classes},"invalid_application_host_shapes");
    HardwareRoutingPolicy policy; policy.preference={DeviceClass::CPU}; policy.override_device=DeviceClass::CPU;
    AIRuntime runtime(std::make_shared<SystemHardwareProbe>(),policy); std::string error;
    InferenceConfiguration p; p.threads=configuration_.threads;
    session_=runtime.prepare(configuration_.qualification.model,p,error); require(bool(session_),"application_prepare_failed:"+error);
}
std::string ClassificationApplication::runtimeVersion() const { return session_->runtimeVersion(); }
namespace {
template<bool Profiled>
void classifyBatchAppend(const float *raw,std::size_t raw_size,TensorBuffer &input,const ApplicationConfiguration &c,
                         PreparedInference &session,const ApplicationValidatedInput &validated_input,
                         std::vector<float> &scores,std::vector<unsigned> &predictions,
                         std::vector<unsigned> &top_k,ClassificationProfile *profile) {
    Clock::time_point start{},prepared{},validated{},postprocess{};
    if constexpr (Profiled) start=Clock::now();
    const auto b=c.qualification.protocol.batch_size;
    require(raw && raw_size && raw_size%c.features==0 && raw_size<=std::size_t(b)*c.features,
            "invalid_application_batch");
    const auto count=raw_size/c.features;

    input.spec=session.inputSpec();
    input.f32_data.resize(std::size_t(b)*c.features);
    for (std::size_t i=0;i<raw_size;++i) {
        if (!std::isfinite(raw[i]) || raw[i]<c.input_min || raw[i]>c.input_max)
            throw std::runtime_error("application_input_outside_range");
        input.f32_data[i]=static_cast<float>((double(raw[i])-c.offset)*c.scale);
        if (!std::isfinite(input.f32_data[i]))
            throw std::runtime_error("application_preprocessing_overflow");
    }
    // A partial batch must never see a previous request's normalized tail.
    std::fill(input.f32_data.begin()+raw_size,input.f32_data.end(),0.0f);

    const auto score_base=scores.size(), prediction_base=predictions.size(), top_base=top_k.size();
    require(score_base==prediction_base*std::size_t(c.classes) &&
            top_base==prediction_base*std::size_t(c.top_k),"misaligned_application_output_buffers");
    const auto real_score_count=count*std::size_t(c.classes);
    const auto padded_score_count=std::size_t(b)*c.classes;
    const auto real_top_count=count*std::size_t(c.top_k);
    require(score_base<=262144 && real_score_count<=262144-score_base,"application_score_output_limit");
    require(prediction_base<=100000 && count<=100000-prediction_base,"application_prediction_output_limit");
    require(top_base<=262144 && real_top_count<=262144-top_base,"application_topk_output_limit");
    constexpr std::size_t workspace_limit=16U*1024U*1024U;
    require(score_base<=workspace_limit && padded_score_count<=workspace_limit-score_base,
            "application_output_workspace_limit");

    // Grow all capacities before changing any size. The temporary score extent
    // includes padded tail rows because ORT owns the full static output shape.
    scores.reserve(score_base+padded_score_count);
    predictions.reserve(prediction_base+count);
    top_k.reserve(top_base+real_top_count);
    struct Rollback {
        std::vector<float> &scores;
        std::vector<unsigned> &predictions,&top_k;
        std::size_t scores_size,predictions_size,top_size;
        bool committed=false;
        ~Rollback() {
            if (!committed) {
                scores.resize(scores_size);
                predictions.resize(predictions_size);
                top_k.resize(top_size);
            }
        }
    } rollback{scores,predictions,top_k,score_base,prediction_base,top_base};

    scores.resize(score_base+padded_score_count);
    if constexpr (Profiled) prepared=Clock::now();
    PreparedInferenceProfile backend;
    auto result=[&] {
        float *destination=scores.data()+score_base;
        if constexpr (Profiled)
            return session.runApplicationValidatedIntoProfiled(
                input,validated_input,destination,padded_score_count,backend);
        else
            return session.runApplicationValidatedInto(
                input,validated_input,destination,padded_score_count);
    }();
    if constexpr (Profiled) validated=Clock::now();
    if (result.status!=InferenceStatus::Success)
        throw std::runtime_error("application_inference_failed:"+result.reason);
    require(result.output_f32.empty() && result.output_elements==padded_score_count,
            "application_output_count_mismatch");
    for (std::size_t i=score_base;i<score_base+padded_score_count;++i)
        if (!std::isfinite(scores[i])) throw std::runtime_error("nonfinite_application_output");

    // Padded output was validated above but is not a functional unit and must
    // not escape into the report/application result.
    scores.resize(score_base+real_score_count);
    if constexpr (Profiled) postprocess=Clock::now();
    predictions.resize(prediction_base+count);
    top_k.resize(top_base+real_top_count);
    std::array<unsigned,256> order{};
    const auto order_end=order.begin()+c.classes;
    for (std::size_t row=0;row<count;++row) {
        std::iota(order.begin(),order_end,0);
        std::partial_sort(order.begin(),order.begin()+c.top_k,order_end,[&](unsigned a,unsigned b_label){
            const float x=scores[score_base+row*c.classes+a];
            const float y=scores[score_base+row*c.classes+b_label];
            return x==y?a<b_label:x>y;
        });
        predictions[prediction_base+row]=order.front();
        std::copy_n(order.begin(),c.top_k,top_k.begin()+top_base+row*c.top_k);
    }
    if constexpr (Profiled) {
        const auto end=Clock::now();
        auto ns=[](Clock::time_point a,Clock::time_point b_time) {
            return static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(b_time-a).count());
        };
        require(backend.success && backend.total_ns<=ns(prepared,validated) &&
                backend.total_ns==backend.setup_ns+backend.input_validation_ns+backend.tensor_setup_ns+
                backend.session_run_ns+backend.output_copy_ns+backend.telemetry_ns,
                "invalid_prepared_profile");
        profile->backend=backend;
        profile->preprocessing_ns=ns(start,prepared);
        profile->prepared_call_ns=ns(prepared,validated);
        profile->output_validation_ns=ns(validated,postprocess);
        profile->postprocessing_ns=ns(postprocess,end);
        profile->total_ns=ns(start,end);
        profile->completed=count;
        profile->success=true;
    }
    rollback.committed=true;
    return;
}
} // namespace
ClassificationBatch ClassificationApplication::classify(const std::vector<float> &raw) const {
    ClassificationBatch out;
    const auto count=raw.size()/configuration_.features;
    out.scores.reserve(count*configuration_.classes);
    out.predictions.reserve(count);
    out.top_k.reserve(count*configuration_.top_k);
    classifyAppend(raw,out.scores,out.predictions,out.top_k);
    return out;
}
void ClassificationApplication::classifyAppend(const std::vector<float> &raw,std::vector<float> &scores,
                                               std::vector<unsigned> &predictions,
                                               std::vector<unsigned> &top_k) const {
    ClassificationWorkspace workspace;
    classifyAppend(raw.data(),raw.size(),workspace,scores,predictions,top_k);
}
void ClassificationApplication::classifyAppend(const float *raw,std::size_t size,ClassificationWorkspace &workspace,
                                               std::vector<float> &scores,std::vector<unsigned> &predictions,
                                               std::vector<unsigned> &top_k) const {
    const ApplicationValidatedInput validated_input;
    classifyBatchAppend<false>(raw,size,workspace.input_,configuration_,*session_,validated_input,scores,predictions,top_k,nullptr);
}
ClassificationBatch ClassificationApplication::classifyProfiled(const std::vector<float> &raw,ClassificationProfile &profile) const {
    ClassificationWorkspace workspace;
    return classifyProfiled(raw,profile,workspace);
}
ClassificationBatch ClassificationApplication::classifyProfiled(const std::vector<float> &raw,ClassificationProfile &profile,
                                                                 ClassificationWorkspace &workspace) const {
    profile={}; // A failed call must never leave an earlier successful observation.
    ClassificationBatch out;
    const auto count=raw.size()/configuration_.features;
    out.scores.reserve(count*configuration_.classes);
    out.predictions.reserve(count);
    out.top_k.reserve(count*configuration_.top_k);
    const ApplicationValidatedInput validated_input;
    classifyBatchAppend<true>(raw.data(),raw.size(),workspace.input_,configuration_,*session_,validated_input,
                              out.scores,out.predictions,out.top_k,&profile);
    return out;
}
serving::HandlerResult ClassificationApplication::handle(const serving::Request &r,const serving::CancellationToken &token) const {
    try {
        require(!token.stopRequested(),"application_cancelled"); const auto j=parseJson(r.payload);
        requireExactKeys(j,{"values"},"classification request"); const auto &a=jsonMember(j,"values");
        require(a.kind==J::Kind::Array && a.array.size()<=std::size_t(configuration_.qualification.protocol.batch_size)*configuration_.features,"invalid_application_request");
        std::vector<float> values; values.reserve(a.array.size());
        for (const auto &v:a.array) { require(v.kind==J::Kind::Number && std::isfinite(v.number) && v.number>=configuration_.input_min && v.number<=configuration_.input_max,"invalid_application_request_value"); values.push_back(static_cast<float>(v.number)); }
        const auto out=classify(values); require(!token.stopRequested(),"application_cancelled");
        return serving::HandlerResult::succeeded(qualificationJson(makeJsonObject({{"scores",numbers(out.scores)},{"predictions",numbers(out.predictions)},{"top_k",numbers(out.top_k)}})));
    } catch (const std::exception &e) { return serving::HandlerResult::failed(e.what()); }
}
J describeApplication(const ApplicationConfiguration &c) {
    const auto &q=c.qualification;
    return makeJsonObject({{"schema",makeJsonString("shorthand.ai.application.report.v1")},{"configuration_sha256",makeJsonString(c.configuration_sha256)},
        {"qualification_sha256",makeJsonString(q.configuration_sha256)},{"model_sha256",makeJsonString(q.model_sha256)},{"dataset_sha256",makeJsonString(c.dataset_sha256)},
        {"dataset_id",makeJsonString(c.dataset_id)},{"dataset_source",makeJsonString(c.dataset_source)},{"dataset_license",makeJsonString(c.dataset_license)},{"dataset_split",makeJsonString(c.dataset_split)},
        {"hardware_fingerprint",makeJsonString(hardwareFingerprint())},{"compiler_revision",makeJsonString(SHORTHAND_QUALIFICATION_REVISION)},
        {"precision",makeJsonString("float32")},{"backend",makeJsonString("onnxruntime_cpu")},{"threads",makeJsonNumber(c.threads, "nonfinite_application_report")},{"batch_size",makeJsonNumber(q.protocol.batch_size, "nonfinite_application_report")},
        {"functional_unit",makeJsonString("completed_classification")},{"minimum_accuracy",makeJsonNumber(c.minimum_accuracy, "nonfinite_application_report")},
        {"boundary",makeJsonString("resident raw FP32 rows through range validation, normalization, inference, finite checks and top-k; disk loading, session preparation, warmup and report I/O separate")},
        {"production_claim",makeJsonBoolean(false)},{"comparative_energy_claim",makeJsonBoolean(false)},{"official_certification_granted",makeJsonBoolean(false)}});
}

J profileApplication(const ApplicationConfiguration &c) {
    const auto &p=c.qualification.protocol;
    require(!p.require_measured_energy,"profiling_cannot_qualify_measured_energy");
    const auto data=readLabeledDataset(c);
    ClassificationApplication app(c);
    auto rows=[&](std::size_t start) {
        const auto end=std::min(data.labels.size(),start+p.batch_size);
        return std::vector<float>(data.values.begin()+start*c.features,data.values.begin()+end*c.features);
    };
    for (unsigned n=0;n<p.warmups;++n) app.classify(rows(0));
    // Untimed reference uses the ordinary path with identical operational checks.
    std::vector<ClassificationBatch> reference;
    std::size_t correct=0;
    for (std::size_t offset=0;offset<data.labels.size();offset+=p.batch_size) {
        reference.push_back(app.classify(rows(offset)));
        const auto &out=reference.back();
        for (std::size_t n=0;n<out.predictions.size();++n) correct+=out.predictions[n]==data.labels[offset+n];
    }
    const double accuracy=double(correct)/data.labels.size();
    require(accuracy>=c.minimum_accuracy,"profile_accuracy_below_threshold");
    ClassificationWorkspace workspace;
    J trials=makeJsonArray();
    for (unsigned trial=0;trial<p.trials;++trial) {
        ClassificationProfile sum; std::uint64_t batches=0;
        const auto observer_start=Clock::now();
        for (unsigned repeat=0;repeat<p.repetitions;++repeat) {
            std::size_t index=0;
            for (std::size_t offset=0;offset<data.labels.size();offset+=p.batch_size,++index) {
                ClassificationProfile sample;
                const auto out=app.classifyProfiled(rows(offset),sample,workspace);
                const auto &expected=reference[index];
                require(sample.success && sample.completed==expected.predictions.size(),"incomplete_profile_batch");
                require(out.predictions==expected.predictions && out.top_k==expected.top_k &&
                        out.scores.size()==expected.scores.size(),"profile_prediction_regression");
                for (std::size_t n=0;n<out.scores.size();++n)
                    if (std::abs(double(out.scores[n])-expected.scores[n])>
                        p.absolute_tolerance+p.relative_tolerance*std::abs(double(expected.scores[n])))
                        throw std::runtime_error("profile_numerical_regression");
                sum.preprocessing_ns+=sample.preprocessing_ns; sum.prepared_call_ns+=sample.prepared_call_ns;
                sum.output_validation_ns+=sample.output_validation_ns; sum.postprocessing_ns+=sample.postprocessing_ns;
                sum.total_ns+=sample.total_ns; sum.completed+=sample.completed; ++batches;
                sum.backend.setup_ns+=sample.backend.setup_ns;
                sum.backend.input_validation_ns+=sample.backend.input_validation_ns;
                sum.backend.tensor_setup_ns+=sample.backend.tensor_setup_ns;
                sum.backend.session_run_ns+=sample.backend.session_run_ns;
                sum.backend.output_copy_ns+=sample.backend.output_copy_ns;
                sum.backend.telemetry_ns+=sample.backend.telemetry_ns;
                sum.backend.total_ns+=sample.backend.total_ns;
            }
        }
        const double observer_ms=milliseconds(observer_start);
        require(sum.completed==data.labels.size()*std::uint64_t(p.repetitions),"incomplete_profile_dataset");
        require(sum.total_ns==sum.preprocessing_ns+sum.prepared_call_ns+sum.output_validation_ns+
                sum.postprocessing_ns,"profile_timing_partition_mismatch");
        trials.array.push_back(makeJsonObject({{"completed",makeJsonNumber(sum.completed, "nonfinite_application_report")},{"batches",makeJsonNumber(batches, "nonfinite_application_report")},
            {"preprocessing_ns",makeJsonNumber(sum.preprocessing_ns, "nonfinite_application_report")},{"prepared_call_ns",makeJsonNumber(sum.prepared_call_ns, "nonfinite_application_report")},
            {"output_validation_ns",makeJsonNumber(sum.output_validation_ns, "nonfinite_application_report")},{"postprocessing_ns",makeJsonNumber(sum.postprocessing_ns, "nonfinite_application_report")},
            {"backend",makeJsonObject({{"setup_ns",makeJsonNumber(sum.backend.setup_ns, "nonfinite_application_report")},
                {"input_validation_ns",makeJsonNumber(sum.backend.input_validation_ns, "nonfinite_application_report")},
                {"tensor_setup_ns",makeJsonNumber(sum.backend.tensor_setup_ns, "nonfinite_application_report")},{"session_run_ns",makeJsonNumber(sum.backend.session_run_ns, "nonfinite_application_report")},
                {"output_copy_ns",makeJsonNumber(sum.backend.output_copy_ns, "nonfinite_application_report")},{"telemetry_ns",makeJsonNumber(sum.backend.telemetry_ns, "nonfinite_application_report")},
                {"total_ns",makeJsonNumber(sum.backend.total_ns, "nonfinite_application_report")}})},
            {"prepared_call_unattributed_ns",makeJsonNumber(sum.prepared_call_ns-sum.backend.total_ns, "nonfinite_application_report")},
            {"total_ns",makeJsonNumber(sum.total_ns, "nonfinite_application_report")},{"observer_elapsed_ms",makeJsonNumber(observer_ms, "nonfinite_application_report")}}));
    }
    J report=describeApplication(c);
    report.object["schema"]=makeJsonString("shorthand.ai.application.profile.v2");
    report.object["boundary"]=makeJsonString("instrumented classify calls only; dataset slicing, reference comparisons and accumulation excluded; clock overhead included");
    report.object["prepared_call_boundary"]=makeJsonString("includes backend input validation, ONNX invocation, output copy and telemetry; not pure model-kernel time");
    report.object["backend_boundary"]=makeJsonString("opt-in nested wall clocks; session_run is the entire ORT Run API including its allocation/scheduling; tensor_setup wraps resident input without copying; output_copy stage includes output binding/materialization and metadata validation; the preallocated application path performs no output copy; telemetry includes finish and serialization; residual includes dispatch, return/destruction and observer overhead");
    report.object["success"]=makeJsonBoolean(true); report.object["diagnostic_only"]=makeJsonBoolean(true);
    report.object["measured_energy_available"]=makeJsonBoolean(false); report.object["latency_claim_eligible"]=makeJsonBoolean(false);
    report.object["rows"]=makeJsonNumber(data.labels.size(), "nonfinite_application_report"); report.object["repetitions"]=makeJsonNumber(p.repetitions, "nonfinite_application_report");
    report.object["warmups"]=makeJsonNumber(p.warmups, "nonfinite_application_report"); report.object["accuracy"]=makeJsonNumber(accuracy, "nonfinite_application_report");
    report.object["backend_version"]=makeJsonString(app.runtimeVersion()); report.object["trials"]=trials;
    return report;
}

J evaluateApplication(const ApplicationConfiguration &c,bool serve) {
    const auto &q=c.qualification; const auto &p=q.protocol; const auto data=readLabeledDataset(c);
    auto meter=qualificationCollector(q); const auto preparation_start=meter->begin(); const auto prep_clock=Clock::now();
    ClassificationApplication app(c); const auto preparation_ms=milliseconds(prep_clock); const auto prep_energy=meter->end(preparation_start,1);
    ClassificationWorkspace workspace;
    std::unique_ptr<serving::ServingRuntime> service;
    if (serve) {
        serving::RuntimeLimits limits; limits.tenant_scope="qualification"; limits.worker_threads=c.workers;
        limits.queue_capacity=2*c.workers; limits.max_in_flight=3*c.workers; limits.completed_result_capacity=4*c.workers;
        limits.max_deadline=std::chrono::milliseconds(c.request_timeout_ms);
        service=std::make_unique<serving::ServingRuntime>(limits,[&](const auto &r,const auto &token){return app.handle(r,token);});
    }
    auto rows=[&](std::size_t start) { const auto end=std::min(data.labels.size(),start+p.batch_size); return std::vector<float>(data.values.begin()+start*c.features,data.values.begin()+end*c.features); };
    auto w=meter->begin(); auto wt=Clock::now(); for (unsigned n=0;n<p.warmups;++n) app.classify(rows(0));
    const auto warmup_ms=milliseconds(wt); const auto warmup_energy=meter->end(w,p.warmups);
    J report=describeApplication(c), trials=makeJsonArray(); std::vector<double> timings; std::vector<float> reference;
    std::vector<unsigned> predictions, topk; bool all_valid=true; std::string failure; unsigned long long sequence=0;
    const bool sample_batch_latency=serve || p.maximum_latency_ms>0;
    const auto batches_per_repeat=(data.labels.size()+p.batch_size-1)/p.batch_size;
    for (unsigned trial=0;trial<p.trials;++trial) {
        const auto start=meter->begin(); const double unix_start=energy::unixSeconds(); const auto clock=Clock::now();
        std::vector<double> batch_latency;
        if (sample_batch_latency) batch_latency.reserve(batches_per_repeat*std::size_t(p.repetitions));
        std::uint64_t completed=0; bool ok=true; std::string reason="executed";
        std::vector<unsigned> trial_predictions; trial_predictions.reserve(data.labels.size());
        try {
            for (unsigned repeat=0;repeat<p.repetitions;++repeat) {
                std::vector<float> scores; std::vector<unsigned> labels, ranked;
                scores.reserve(data.labels.size()*std::size_t(c.classes));
                labels.reserve(data.labels.size());
                ranked.reserve(data.labels.size()*std::size_t(c.top_k));
                for (std::size_t offset=0;offset<data.labels.size();) {
                    const auto width=serve?c.workers:1U; std::vector<std::pair<std::string,Clock::time_point>> pending;
                    for (unsigned n=0;n<width && offset<data.labels.size();++n) {
                        const auto row_count=std::min<std::size_t>(p.batch_size,data.labels.size()-offset);
                        const float *raw_values=data.values.data()+offset*c.features;
                        offset+=row_count;
                        const auto batch_clock=sample_batch_latency?Clock::now():Clock::time_point{};
                        if (serve) {
                            const std::vector<float> raw(raw_values,raw_values+row_count*c.features);
                            const std::string id="batch-"+std::to_string(sequence++); const auto payload=qualificationJson(makeJsonObject({{"values",numbers(raw)}}));
                            auto admission=service->submit({id,"qualification",payload,std::chrono::milliseconds(c.request_timeout_ms)});
                            require(admission.accepted(),"application_admission_failed:"+admission.reason); pending.emplace_back(id,batch_clock);
                        } else {
                            const auto before=labels.size();
                            app.classifyAppend(raw_values,row_count*c.features,workspace,scores,labels,ranked);
                            const auto added=labels.size()-before;
                            require(added>0,"empty_application_batch");
                            if (sample_batch_latency) batch_latency.push_back(milliseconds(batch_clock)/added);
                            completed+=added;
                        }
                    }
                    for (const auto &request:pending) {
                        const auto found=service->wait("qualification",request.first,std::chrono::milliseconds(c.request_timeout_ms+1000));
                        require(found.status==serving::LookupStatus::Ready && found.result.status==serving::TerminalStatus::Succeeded,"application_serving_request_failed");
                        const auto out=parseJson(found.result.output);
                        batch_latency.push_back((found.result.queue_time_us+found.result.service_time_us)/1000.0/jsonMember(out,"predictions").array.size());
                        for (const auto &v:jsonMember(out,"scores").array) scores.push_back(static_cast<float>(v.number));
                        for (const auto &v:jsonMember(out,"predictions").array) { labels.push_back(static_cast<unsigned>(v.number)); ++completed; }
                        for (const auto &v:jsonMember(out,"top_k").array) ranked.push_back(static_cast<unsigned>(v.number));
                    }
                }
                require(labels.size()==data.labels.size(),"incomplete_application_dataset");
                if (reference.empty()) { reference=scores; predictions=labels; topk=ranked; }
                require(scores.size()==reference.size() && labels==predictions && ranked==topk,"application_prediction_regression");
                for (std::size_t i=0;i<scores.size();++i) require(std::abs(double(scores[i])-reference[i])<=p.absolute_tolerance+p.relative_tolerance*std::abs(double(reference[i])),"application_numerical_regression");
                trial_predictions=std::move(labels);
            }
        } catch (const std::exception &e) { ok=false; reason=e.what(); }
        const double elapsed=milliseconds(clock), unix_end=energy::unixSeconds(); const auto measurement=meter->end(start,completed);
        std::size_t correct=0; for (std::size_t i=0;i<trial_predictions.size();++i) correct+=trial_predictions[i]==data.labels[i];
        const double accuracy=double(correct)/data.labels.size();
        if (accuracy<c.minimum_accuracy) { ok=false; reason="application_accuracy_below_threshold"; }
        if (p.require_measured_energy && (!measurement.claimEligible() || *measurement.instrument.uncertainty_percent>p.maximum_uncertainty_percent)) { ok=false; reason="application_measured_energy_required"; }
        const auto peak=memoryBytes(); if (peak && peak>p.maximum_memory_bytes) { ok=false; reason="application_memory_limit"; }
        if (p.maximum_latency_ms>0 && !batch_latency.empty()) {
            auto sorted=batch_latency; std::sort(sorted.begin(),sorted.end());
            if (sorted[static_cast<std::size_t>(std::ceil(.95*sorted.size()))-1]>p.maximum_latency_ms) { ok=false; reason="application_p95_latency_limit"; }
        }
        all_valid=all_valid && ok; if (!ok) failure=reason; timings.push_back(elapsed);
        trials.array.push_back(makeJsonObject({{"success",makeJsonBoolean(ok)},{"reason",makeJsonString(reason)},{"completed",makeJsonNumber(completed, "nonfinite_application_report")},{"accuracy",makeJsonNumber(accuracy, "nonfinite_application_report")},
            {"elapsed_ms",makeJsonNumber(elapsed, "nonfinite_application_report")},{"start_unix_seconds",makeJsonNumber(unix_start, "nonfinite_application_report")},{"end_unix_seconds",makeJsonNumber(unix_end, "nonfinite_application_report")},
            {"latency_ms_per_fu",batch_latency.empty()?J{}:statistics(batch_latency)},{"energy",measurementJson(measurement)}}));
        if (!ok) break;
    }
    if (service) { require(service->shutdown(std::chrono::milliseconds(c.request_timeout_ms+1000)),"application_shutdown_failed"); report.object["serving_metrics"]=parseJson(service->healthJson()); }
    std::vector<unsigned> confusion(c.classes*c.classes,0); std::size_t correct=0,top_correct=0;
    for (std::size_t i=0;i<predictions.size();++i) {
        ++confusion[data.labels[i]*c.classes+predictions[i]]; correct+=predictions[i]==data.labels[i];
        top_correct+=std::find(topk.begin()+i*c.top_k,topk.begin()+(i+1)*c.top_k,data.labels[i])!=topk.begin()+(i+1)*c.top_k;
    }
    report.object["success"]=makeJsonBoolean(all_valid); report.object["reason"]=makeJsonString(all_valid?"qualified_execution":failure);
    report.object["runner"]=makeJsonString(serve?"shorthand_bounded_serving":"shorthand_native_application"); report.object["backend_version"]=makeJsonString(app.runtimeVersion());
    report.object["rows"]=makeJsonNumber(data.labels.size(), "nonfinite_application_report"); report.object["accuracy"]=makeJsonNumber(double(correct)/data.labels.size(), "nonfinite_application_report"); report.object["top_k_accuracy"]=makeJsonNumber(double(top_correct)/data.labels.size(), "nonfinite_application_report");
    report.object["confusion_matrix_row_major"]=numbers(confusion); report.object["scores"]=numbers(reference); report.object["predictions"]=numbers(predictions);
    report.object["top_k"]=numbers(topk);
    report.object["preparation_ms"]=makeJsonNumber(preparation_ms, "nonfinite_application_report"); report.object["preparation_energy"]=measurementJson(prep_energy);
    report.object["warmup_ms"]=makeJsonNumber(warmup_ms, "nonfinite_application_report"); report.object["warmup_energy"]=measurementJson(warmup_energy);
    report.object["trial_elapsed_ms"]=statistics(timings); report.object["trials"]=trials;
    report.object["peak_process_memory_bytes"]=memoryBytes()?makeJsonNumber(memoryBytes(), "nonfinite_application_report"):J{};
    report.object["padding_policy"]=makeJsonString("zero-normalized tail slots; excluded from functional units and quality metrics");
    return report;
}

void serveApplicationStream(const ApplicationConfiguration &c,std::istream &input,std::ostream &output) {
    ClassificationApplication app(c); serving::RuntimeLimits limits;
    limits.tenant_scope="application"; limits.worker_threads=c.workers;
    limits.queue_capacity=2*c.workers; limits.max_in_flight=3*c.workers; limits.completed_result_capacity=4*c.workers;
    limits.max_deadline=std::chrono::milliseconds(c.request_timeout_ms);
    serving::ServingRuntime service(limits,[&](const auto &r,const auto &token){return app.handle(r,token);});
    for (;;) {
        std::string line; char ch=0; bool read=false,oversize=false;
        while (input.get(ch)) {
            read=true; if (ch=='\n') break;
            if (line.size()<1024U*1024U) line+=ch; else oversize=true;
        }
        if (!read) { require(input.eof(),"application_stream_read_error"); break; }
        J response;
        try {
            require(!oversize,"application_frame_size_limit"); const auto frame=parseJson(line);
            requireExactKeys(frame,{"requests"},"application frame"); const auto &requests=jsonMember(frame,"requests");
            require(requests.kind==J::Kind::Array && !requests.array.empty() && requests.array.size()<=64,"application_frame_request_limit");
            // Validate the entire frame before accepting any request.
            std::vector<serving::Request> validated;
            for (const auto &j:requests.array) {
                requireExactKeys(j,{"id","tenant","values","timeout_ms"},"application request envelope");
                const auto id=jsonString(j,"id"),tenant=jsonString(j,"tenant");
                const auto timeout=integer(j,"timeout_ms",1,c.request_timeout_ms);
                validated.push_back({id,tenant,qualificationJson(makeJsonObject({{"values",jsonMember(j,"values")}})),std::chrono::milliseconds(timeout)});
            }
            J results=makeJsonArray(); std::vector<bool> accepted;
            for (const auto &r:validated) {
                const auto admission=service.submit(r); accepted.push_back(admission.accepted());
                results.array.push_back(makeJsonObject({{"id",makeJsonString(r.request_id)},{"admission",makeJsonString(serving::admissionStatusName(admission.status))},
                    {"detail",makeJsonString(admission.reason)},{"success",makeJsonBoolean(false)}}));
            }
            for (std::size_t n=0;n<validated.size();++n) if (accepted[n]) {
                const auto &r=validated[n]; const auto found=service.wait(r.tenant_id,r.request_id,std::chrono::milliseconds(c.request_timeout_ms+1000));
                require(found.status==serving::LookupStatus::Ready,"application_stream_result_timeout");
                auto &result=results.array[n]; result.object["terminal"]=makeJsonString(serving::terminalStatusName(found.result.status));
                result.object["detail"]=makeJsonString(found.result.detail); result.object["success"]=makeJsonBoolean(found.result.status==serving::TerminalStatus::Succeeded);
                if (found.result.status==serving::TerminalStatus::Succeeded) result.object["classification"]=parseJson(found.result.output);
            }
            response=makeJsonObject({{"schema",makeJsonString("shorthand.ai.application.responses.v1")},{"results",results},
                {"health",parseJson(service.healthJson())},{"production_claim",makeJsonBoolean(false)},{"comparative_energy_claim",makeJsonBoolean(false)}});
        } catch (const std::exception &e) { response=makeJsonObject({{"schema",makeJsonString("shorthand.ai.application.responses.v1")},{"error",makeJsonString(e.what())}}); }
        output<<qualificationJson(response)<<'\n'; output.flush(); require(bool(output),"application_stream_write_error");
    }
    service.beginDrain(); require(service.shutdown(std::chrono::milliseconds(c.request_timeout_ms+1000)),"application_stream_shutdown_failed");
}

J applicationMeterWindow(const ApplicationConfiguration &c,double start,double end,std::uint64_t units) {
    require(c.qualification.energy_source=="physical_meter","comparison_requires_physical_meter");
    return measurePhysicalWindow(c.qualification.meter_csv,c.qualification.instrument,start,end,units);
}
}
