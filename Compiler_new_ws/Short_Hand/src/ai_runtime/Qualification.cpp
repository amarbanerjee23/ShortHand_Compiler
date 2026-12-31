#include "Qualification.h"
#include "PlatformProbe.h"
#include "TorchTrainer.h"
#include "OnnxArtifact.h"
#include "energy/PowercapEnergyCollector.h"
#include "energy/ExternalMeterCollector.h"
#include "energy/NvmlEnergyCollector.h"
#include "../module/Sha256.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#ifndef SHORTHAND_QUALIFICATION_REVISION
#define SHORTHAND_QUALIFICATION_REVISION "unversioned"
#endif
namespace shorthand::ai {
namespace {
using namespace shorthand::c3eco;
using J = Json;
const J *optional(const J &j,const std::string &key) { auto it=j.object.find(key); return it==j.object.end()?nullptr:&it->second; }
void keys(const J &j,const std::set<std::string> &allowed) {
    require(j.kind==J::Kind::Object,"configuration_requires_object");
    for (const auto &kv:j.object) require(allowed.count(kv.first)!=0,"unknown_configuration_key:"+kv.first);
}
double number(const J &j,const std::string &key,double fallback) { return optional(j,key)?jsonNumber(j,key):fallback; }
std::string string(const J &j,const std::string &key,const std::string &fallback="") { return optional(j,key)?jsonString(j,key):fallback; }
bool boolean(const J &j,const std::string &key,bool fallback) { return optional(j,key)?jsonBoolean(j,key):fallback; }
std::uint64_t integer(const J &j,const std::string &key,std::uint64_t fallback,std::uint64_t maximum) {
    double n=number(j,key,static_cast<double>(fallback));
    require(n>=0 && n<=static_cast<double>(maximum) && std::floor(n)==n,"invalid_integer:"+key);
    return static_cast<std::uint64_t>(n);
}
bool digest(const std::string &s) { return s.size()==64 && s.find_first_not_of("0123456789abcdef")==std::string::npos; }
void clean(const std::string &s) { require(s.size()<=4096,"text_limit"); for (unsigned char c:s) require(c>=32 && c!=127,"unsafe_text"); }
std::string fileHash(const std::string &p,std::uint64_t maximum) {
    namespace fs=std::filesystem;
    require(!fs::is_symlink(fs::symlink_status(p)) && fs::is_regular_file(p) && fs::file_size(p)<=maximum,"unsafe_or_oversize_file:"+p);
    std::string hash; require(shorthand::crypto::sha256File(p,hash),"file_hash_failed"); return hash;
}
std::vector<std::int64_t> shape(const J &j,const std::string &key) {
    std::vector<std::int64_t> out; const auto *s=optional(j,key); if (!s) return out;
    require(s->kind==J::Kind::Array && s->array.size()<=8,"invalid_shape_rank");
    std::uint64_t count=1;
    for (const auto &v:s->array) {
        require(v.kind==J::Kind::Number && v.number>0 && v.number<=16*1024*1024 && std::floor(v.number)==v.number,"invalid_shape_dimension");
        auto d=static_cast<std::uint64_t>(v.number); require(count<=16*1024*1024/d,"tensor_size_limit"); count*=d; out.push_back(static_cast<std::int64_t>(d));
    }
    return out;
}
energy::Instrument instrument(const J &j) {
    keys(j,{"id","calibration_id","calibration_date","validation_ref","boundary","isolation","uncertainty_percent","maximum_power_w"});
    energy::Instrument i;
    i.id=string(j,"id"); i.calibration_id=string(j,"calibration_id"); i.calibration_date=string(j,"calibration_date");
    i.validation_ref=string(j,"validation_ref"); i.boundary=string(j,"boundary","cpu_packages");
    i.isolation=string(j,"isolation","concurrent workload state unknown");
    if (optional(j,"uncertainty_percent")) { i.uncertainty_percent=jsonNumber(j,"uncertainty_percent"); require(*i.uncertainty_percent>=0 && *i.uncertainty_percent<=100,"invalid_instrument_uncertainty"); }
    i.maximum_power_w=number(j,"maximum_power_w",0); require(i.maximum_power_w>=0 && i.maximum_power_w<=1000000,"invalid_power_bound");
    for (const auto &s:{i.id,i.calibration_id,i.calibration_date,i.validation_ref,i.boundary,i.isolation}) clean(s);
    require(i.calibration_date.empty() || energy::validDate(i.calibration_date),"invalid_calibration_date");
    return i;
}
std::unique_ptr<energy::EnergyCollector> collector(const QualificationConfiguration &c) {
    if (c.energy_source=="rapl") return std::make_unique<energy::PowercapEnergyCollector>(c.instrument);
    if (c.energy_source == "nvml")
        return std::make_unique<energy::NvmlEnergyCollector>(c.instrument);
    if (c.energy_source=="physical_meter") return std::make_unique<energy::PhysicalMeterCollector>(c.meter_csv,c.instrument);
    return std::make_unique<energy::UnavailableCollector>();
}
HardwareRoutingPolicy cpuPolicy() { HardwareRoutingPolicy p; p.preference={DeviceClass::CPU}; p.override_device=DeviceClass::CPU; return p; }
J distribution(const Distribution &d) {
    return makeJsonObject({{"mean", makeJsonNumber(d.mean, "nonfinite_report_value")},
                           {"median", makeJsonNumber(d.median, "nonfinite_report_value")},
                           {"sample_standard_deviation",
                            makeJsonNumber(d.standard_deviation, "nonfinite_report_value")},
                           {"minimum", makeJsonNumber(d.minimum, "nonfinite_report_value")},
                           {"maximum", makeJsonNumber(d.maximum, "nonfinite_report_value")}});
}
J numeric(const NumericalValidation &v) {
    return makeJsonObject(
        {{"valid", makeJsonBoolean(v.valid)},
         {"shape_equal", makeJsonBoolean(v.shape_equal)},
         {"dtype_equal", makeJsonBoolean(v.dtype_equal)},
         {"maximum_absolute_error",
          makeJsonNumber(v.maximum_absolute_error, "nonfinite_report_value")},
         {"maximum_relative_error",
          makeJsonNumber(v.maximum_relative_error, "nonfinite_report_value")},
         {"quality_score", makeJsonNumber(v.quality_score, "nonfinite_report_value")},
         {"nonfinite_values", makeJsonNumber(v.nonfinite_values, "nonfinite_report_value")},
         {"reason", makeJsonString(v.reason)}});
}
J floats(const std::vector<float> &v) {
    J a = makeJsonArray();
    for (float n : v)
        a.array.push_back(makeJsonNumber(n, "nonfinite_report_value"));
    return a;
}
std::string parameterHash(const std::vector<float> &v) {
    return shorthand::crypto::sha256(qualificationJson(floats(v)));
}
std::uint64_t peakMemoryBytes() { return platform::processPeakMemoryBytes(); }
void checkMemory(const QualificationConfiguration &c) { auto m=peakMemoryBytes(); require(!m || m<=c.protocol.maximum_memory_bytes,"process_peak_memory_limit_exceeded"); }
TensorBuffer makeInput(const TensorSpec &spec,unsigned seed) {
    TensorBuffer b; b.spec=spec; b.f32_data.reserve(spec.element_count); std::uint32_t state=seed?seed:1;
    for (std::size_t n=0;n<spec.element_count;++n) { state^=state<<13; state^=state>>17; state^=state<<5; b.f32_data.push_back(float(state%2001)/1000-1); }
    return b;
}
InferenceConfiguration preparedConfiguration(const QualificationConfiguration &c,unsigned threads) {
    InferenceConfiguration p; p.threads=threads;
    p.maximum_tensor_elements=static_cast<std::size_t>(std::min<std::uint64_t>(16*1024*1024,c.protocol.maximum_memory_bytes/16)); return p;
}
J trainingJson(const TrainingOutcome &o) {
    J epochs = makeJsonArray(), steps = makeJsonArray();
    for (const auto &e : o.epochs)
        epochs.array.push_back(makeJsonObject(
            {{"index", makeJsonNumber(e.index, "nonfinite_report_value")},
             {"samples_processed", makeJsonNumber(e.samples_processed, "nonfinite_report_value")},
             {"loss", makeJsonNumber(e.loss, "nonfinite_report_value")},
             {"validation_accuracy",
              makeJsonNumber(e.validation_accuracy, "nonfinite_report_value")},
             {"energy", measurementJson(e.energy)}}));
    for (const auto &s:o.steps) steps.array.push_back(measurementJson(s));
    return makeJsonObject(
        {{"success", makeJsonBoolean(o.success)},
         {"reason", makeJsonString(o.reason)},
         {"workload_class", makeJsonString(o.workload_class)},
         {"optimizer", makeJsonString(o.optimizer)},
         {"precision", makeJsonString(o.precision)},
         {"boundary", makeJsonString(o.boundary)},
         {"samples_processed", makeJsonNumber(o.samples_processed, "nonfinite_report_value")},
         {"optimizer_steps", makeJsonNumber(o.optimizer_steps, "nonfinite_report_value")},
         {"initial_loss", makeJsonNumber(o.initial_loss, "nonfinite_report_value")},
         {"final_loss", makeJsonNumber(o.final_loss, "nonfinite_report_value")},
         {"validation_accuracy", makeJsonNumber(o.validation_accuracy, "nonfinite_report_value")},
         {"parameter_count", makeJsonNumber(o.parameters.size(), "nonfinite_report_value")},
         {"parameters_sha256", makeJsonString(parameterHash(o.parameters))},
         {"epochs", epochs},
         {"steps", steps},
         {"total_energy", measurementJson(o.total_energy)},
         {"accounting",
          makeJsonString(
              "total overlaps step and epoch readings; use total once; checkpoint I/O excluded")}});
}
J candidateJson(const CandidateQualification &c,const J &training) {
    J trials = makeJsonArray(), phases = makeJsonArray();
    for (const auto &t : c.trials)
        trials.array.push_back(makeJsonObject(
            {{"success", makeJsonBoolean(t.success)},
             {"reason", makeJsonString(t.reason)},
             {"latency_ms_per_fu", makeJsonNumber(t.latency_ms_per_fu, "nonfinite_report_value")},
             {"numerical", numeric(t.numerical)},
             {"energy", measurementJson(t.energy)}}));
    for (const auto &p : c.phases)
        phases.array.push_back(makeJsonObject(
            {{"name", makeJsonString(p.first)},
             {"functional_unit",
              makeJsonString(p.first.find("preparation") != std::string::npos ? "prepared_session"
                                                                              : "warmup_run")},
             {"energy", measurementJson(p.second)}}));
    return makeJsonObject(
        {{"id", makeJsonString(c.candidate.id)},
         {"backend", makeJsonString(c.candidate.backend)},
         {"backend_version", makeJsonString(c.candidate.backend_version)},
         {"device", makeJsonString(c.candidate.device)},
         {"threads", makeJsonNumber(c.candidate.threads, "nonfinite_report_value")},
         {"batch_size", makeJsonNumber(c.candidate.batch_size, "nonfinite_report_value")},
         {"precision", makeJsonString(c.candidate.precision)},
         {"model_sha256", makeJsonString(c.candidate.model_sha256)},
         {"execution_ready", makeJsonBoolean(c.candidate.execution_ready)},
         {"execution_valid", makeJsonBoolean(c.execution_valid)},
         {"energy_valid", makeJsonBoolean(c.energy_valid)},
         {"reason", makeJsonString(c.reason)},
         {"latency_ms", distribution(c.latency_ms)},
         {"joules_per_fu", distribution(c.joules_per_fu)},
         {"expanded_uncertainty_percent",
          makeJsonNumber(c.expanded_uncertainty_percent, "nonfinite_report_value")},
         {"trials", trials},
         {"phases", phases},
         {"training", training}});
}
void validateProfile(const QualificationConfiguration &c,const J &r) {
    require(jsonString(r,"schema")=="shorthand.ai.cpu_qualification.v1","invalid_profile_schema");
    require(jsonString(r,"configuration_sha256")==c.configuration_sha256 && jsonString(r,"model_sha256")==c.model_sha256 &&
        jsonString(r,"hardware_sha256")==hardwareFingerprint() && jsonString(r,"compiler_revision")==SHORTHAND_QUALIFICATION_REVISION,
        "stale_or_incompatible_profile");
    require(jsonString(r,"mode")==c.mode && !jsonBoolean(r,"synthetic_energy_test"),"incompatible_profile_mode");
}
J readTrustedReport(const std::string &path,const std::string &hash) {
    require(digest(hash),"trusted_report_sha256_required"); const auto text=readFile(path);
    require(shorthand::crypto::sha256(text)==hash,"report_digest_mismatch"); return parseJson(text);
}
}
std::string qualificationJson(const shorthand::c3eco::Json &j) {
    return canonicalJson(j, "nonfinite_json", "invalid_json_kind");
}
J measurementJson(const energy::EnergyMeasurement &m) {
    const auto &i = m.instrument;
    J domains = makeJsonArray(), power = makeJsonArray();
    for (const auto &d : m.domains)
        domains.array.push_back(makeJsonObject(
            {{"id", makeJsonString(d.start.id)},
             {"name", makeJsonString(d.start.name)},
             // Counters are decimal strings: retain all uint64 bits in JSON consumers.
             {"start_uj", makeJsonString(std::to_string(d.start.counter_uj))},
             {"end_uj", makeJsonString(std::to_string(d.end.counter_uj))},
             {"range_uj",
              d.start.range_uj ? makeJsonString(std::to_string(*d.start.range_uj)) : J{}},
             {"contributes", makeJsonBoolean(d.start.contributes)},
             {"joules", makeJsonNumber(d.joules, "nonfinite_report_value")}}));
    for (const auto &s : m.power_samples)
        power.array.push_back(
            makeJsonObject({{"unix_time_s", makeJsonNumber(s.first, "nonfinite_report_value")},
                            {"power_w", makeJsonNumber(s.second, "nonfinite_report_value")}}));
    return makeJsonObject(
        {{"available", makeJsonBoolean(m.available)},
         {"evidence_class", makeJsonString(energy::evidenceClassName(m.evidence_class))},
         {"source_kind", makeJsonString(m.source_kind)},
         {"reason", makeJsonString(m.reason)},
         {"claim_eligible", makeJsonBoolean(m.claimEligible())},
         {"start_unix_seconds", makeJsonNumber(m.start_unix_seconds, "nonfinite_report_value")},
         {"end_unix_seconds", makeJsonNumber(m.end_unix_seconds, "nonfinite_report_value")},
         {"elapsed_seconds", makeJsonNumber(m.elapsed_seconds, "nonfinite_report_value")},
         {"joules", makeJsonNumber(m.joules, "nonfinite_report_value")},
         {"average_watts", makeJsonNumber(m.average_watts, "nonfinite_report_value")},
         {"joules_per_fu", makeJsonNumber(m.joules_per_fu, "nonfinite_report_value")},
         {"functional_units", makeJsonNumber(m.functional_units, "nonfinite_report_value")},
         {"sample_count", makeJsonNumber(m.sample_count, "nonfinite_report_value")},
         {"maximum_sample_gap_seconds",
          makeJsonNumber(m.maximum_sample_gap_seconds, "nonfinite_report_value")},
         {"source_sample_count", makeJsonNumber(m.source_sample_count, "nonfinite_report_value")},
         {"maximum_source_gap_seconds",
          makeJsonNumber(m.maximum_source_gap_seconds, "nonfinite_report_value")},
         {"trace_sha256", makeJsonString(m.trace_sha256)},
         {"domains", domains},
         {"power_samples", power},
         {"instrument",
          makeJsonObject({{"id", makeJsonString(i.id)},
                          {"calibration_id", makeJsonString(i.calibration_id)},
                          {"calibration_date", makeJsonString(i.calibration_date)},
                          {"validation_ref", makeJsonString(i.validation_ref)},
                          {"boundary", makeJsonString(i.boundary)},
                          {"isolation", makeJsonString(i.isolation)},
                          {"uncertainty_percent",
                           i.uncertainty_percent
                               ? makeJsonNumber(*i.uncertainty_percent, "nonfinite_report_value")
                               : J{}},
                          {"maximum_power_w",
                           makeJsonNumber(i.maximum_power_w, "nonfinite_report_value")}})}});
}
std::unique_ptr<energy::EnergyCollector> qualificationCollector(const QualificationConfiguration &c) { return collector(c); }
energy::Instrument readQualificationInstrument(const std::string &path) { return instrument(parseJson(readFile(path))); }
J measurePhysicalWindow(const std::string &trace,const energy::Instrument &i,double start,double end,std::uint64_t units) {
    const auto imported=energy::importPhysicalMeter(trace,units,i);
    auto result=energy::integrateMeterWindow(imported.power_samples,start,end,units,i);
    result.trace_sha256=imported.trace_sha256;
    require(result.claimEligible(),"physical_meter_window_not_qualified:"+result.reason);
    return measurementJson(result);
}
QualificationConfiguration readQualificationConfiguration(const std::string &path) {
    const auto text=readFile(path); const auto j=parseJson(text); QualificationConfiguration c; auto &p=c.protocol;
    keys(j, {"schema",
             "mode",
             "workload",
             "functional_unit",
             "model_path",
             "model_sha256",
             "input_shape",
             "output_shape",
             "threads",
             "seed",
             "batch_size",
             "warmups",
             "repetitions",
             "trials",
             "maximum_memory_bytes",
             "absolute_tolerance",
             "relative_tolerance",
             "quality_metric",
             "quality_threshold",
             "maximum_latency_ms",
             "maximum_uncertainty_percent",
             "require_measured_energy",
             "guardrail_evidence_ref",
             "precision",
             "device_policy",
             "execution_policy",
             "energy_budget_j",
             "carbon_budget_gco2e",
             "carbon_factor_gco2e_per_kwh",
             "energy_source",
             "meter_csv",
             "instrument",
             "training",
             "external_files"});
    require(jsonString(j,"schema")=="shorthand.ai.cpu_qualification.config.v1","invalid_configuration_schema");
    c.configuration_sha256=shorthand::crypto::sha256(text); c.mode=string(j,"mode","inference"); require(c.mode=="inference" || c.mode=="training","invalid_mode");
    p.workload=jsonString(j,"workload"); p.functional_unit=string(j,"functional_unit",c.mode=="training"?"training_sample":"successful_inference");
    p.precision=string(j,"precision","float32"); p.device_policy=string(j,"device_policy","cpu_first");
    p.execution_policy = parseExecutionPolicy(string(j, "execution_policy", "ECO"));
    p.energy_budget_j = number(j, "energy_budget_j", 0);
    p.carbon_budget_gco2e = number(j, "carbon_budget_gco2e", 0);
    p.carbon_factor_gco2e_per_kwh = number(j, "carbon_factor_gco2e_per_kwh", 0);
    p.batch_size=static_cast<unsigned>(integer(j,"batch_size",c.mode=="training"?8:1,1024));
    p.warmups=static_cast<unsigned>(integer(j,"warmups",2,1000)); p.repetitions=static_cast<unsigned>(integer(j,"repetitions",c.mode=="training"?1:5,10000));
    p.trials=static_cast<unsigned>(integer(j,"trials",3,100)); p.maximum_memory_bytes=integer(j,"maximum_memory_bytes",p.maximum_memory_bytes,8ULL*1024*1024*1024);
    p.absolute_tolerance=number(j,"absolute_tolerance",p.absolute_tolerance); p.relative_tolerance=number(j,"relative_tolerance",p.relative_tolerance);
    p.quality_metric=string(j,"quality_metric",c.mode=="training"?"validation_accuracy":"output_agreement");
    p.quality_threshold=number(j,"quality_threshold",c.mode=="training"?0.95:1);
    p.maximum_latency_ms=number(j,"maximum_latency_ms",0); p.maximum_uncertainty_percent=number(j,"maximum_uncertainty_percent",20);
    p.require_measured_energy=boolean(j,"require_measured_energy",false); p.guardrail_evidence_ref=string(j,"guardrail_evidence_ref");
    clean(p.workload); clean(p.functional_unit); clean(p.guardrail_evidence_ref);
    c.seed=static_cast<unsigned>(integer(j,"seed",42,std::numeric_limits<std::uint32_t>::max()));
    c.energy_source = string(j, "energy_source", "rapl");
    require(c.energy_source == "rapl" || c.energy_source == "nvml" ||
                c.energy_source == "unavailable" || c.energy_source == "physical_meter",
            "unsupported_energy_source");
    c.meter_csv=string(j,"meter_csv"); if (c.energy_source=="physical_meter") require(!c.meter_csv.empty(),"meter_csv_required");
    if (const auto *i=optional(j,"instrument")) c.instrument=instrument(*i);
    require(c.energy_source!="rapl" || c.instrument.boundary=="cpu_packages","rapl_package_boundary_required");
    std::vector<unsigned> requested;
    if (const auto *a=optional(j,"threads")) {
        require(a->kind==J::Kind::Array && a->array.size()<=16,"invalid_thread_candidates");
        for (const auto &v:a->array) { require(v.kind==J::Kind::Number && v.number>0 && v.number<=256 && std::floor(v.number)==v.number,"invalid_thread_count"); requested.push_back(static_cast<unsigned>(v.number)); }
    }
    c.threads=cpuThreadCandidates(requested); p.units_per_trial=std::uint64_t(p.repetitions)*p.batch_size;
    validateProtocol(p);
    if (c.mode=="inference") {
        require(!optional(j,"training") && p.quality_metric!="validation_accuracy","invalid_inference_quality_or_training_config");
        c.model.path=jsonString(j,"model_path"); c.model_sha256=jsonString(j,"model_sha256"); require(digest(c.model_sha256),"invalid_model_sha256");
        require(fileHash(c.model.path,p.maximum_memory_bytes)==c.model_sha256,"model_sha256_mismatch");
        const bool allow_non_fp32 = parseElementType(p.precision) != ElementType::Float32;
        const auto referenced =
            inspectOnnxExternalFiles(c.model.path, p.maximum_memory_bytes, allow_non_fp32);
        std::set<std::string> declared; std::uint64_t total=std::filesystem::file_size(c.model.path);
        if (const auto *files=optional(j,"external_files")) {
            require(files->kind==J::Kind::Array && files->array.size()<=32,"invalid_external_manifest");
            for (const auto &f:files->array) {
                requireExactKeys(f,{"name","sha256","size_bytes"},"external weight artifact");
                const auto name=jsonString(f,"name"), hash=jsonString(f,"sha256");
                require(referenced.count(name) && declared.insert(name).second && digest(hash),"external_manifest_name_or_digest_mismatch");
                const auto size=integer(f,"size_bytes",0,p.maximum_memory_bytes);
                require(size && size<=p.maximum_memory_bytes-total,"external_weights_memory_limit"); total+=size;
                const auto path=(std::filesystem::path(c.model.path).parent_path()/name).string();
                require(std::filesystem::file_size(path)==size && fileHash(path,size)==hash,"external_weights_sha256_mismatch");
            }
        }
        require(declared==referenced,"external_weights_manifest_required");
        c.model.name=p.workload; c.model.format=ModelFormat::Onnx; c.model.precision=p.precision; c.model.allow_fallback=false;
        c.model.backend_preference={BackendKind::OnnxRuntimeCPU}; c.model.input.shape=shape(j,"input_shape"); c.model.output.shape=shape(j,"output_shape");
        if (!c.model.input.shape.empty()) require(c.model.input.shape.front()==p.batch_size,"batch_size_shape_mismatch");
    } else {
        require(!optional(j,"model_path") && !optional(j,"model_sha256") && !optional(j,"input_shape") && !optional(j,"output_shape"),"reference_training_has_fixed_model");
        require(p.quality_metric=="validation_accuracy","training_requires_validation_accuracy");
        require(p.repetitions==1,"training_repeats_are_counted_by_trials");
        c.training.seed=c.seed; c.training.batch_size=p.batch_size; c.training.target_accuracy=p.quality_threshold;
        if (const auto *t=optional(j,"training")) {
            keys(*t,{"epochs","samples","validation_samples","learning_rate"});
            c.training.epochs=static_cast<unsigned>(integer(*t,"epochs",16,100)); c.training.samples=static_cast<unsigned>(integer(*t,"samples",64,4096));
            c.training.validation_samples=static_cast<unsigned>(integer(*t,"validation_samples",32,4096));
            c.training.learning_rate=static_cast<float>(number(*t,"learning_rate",0.1));
        }
        p.units_per_trial=std::uint64_t(c.training.epochs)*c.training.samples;
        c.model_sha256=shorthand::crypto::sha256("reference_cnn_v1:354_fp32_parameters:"+c.configuration_sha256);
        for (unsigned n:c.threads) require(n<=c.training.batch_size,"training_threads_exceed_batch_size");
    }
    validateProtocol(p); return c;
}
J qualifyWorkload(const QualificationConfiguration &c) {
    auto meter=collector(c); const auto &p=c.protocol; const auto all_start=meter->begin();
    AIRuntime runtime(std::make_shared<SystemHardwareProbe>(),cpuPolicy());
    std::vector<CandidateQualification> candidates; std::vector<J> training_records;
    std::vector<float> reference; std::vector<std::int64_t> reference_shape;
    J inventory=parseJson(selectHardwareRoute(SystemHardwareProbe{}.probe(),runtime.capabilities(),c.model,cpuPolicy()).inventory_json);
    for (unsigned threads:c.threads) {
        CandidateQualification q; auto &candidate=q.candidate;
        candidate.id="cpu_threads_"+std::to_string(threads); candidate.threads=threads; candidate.batch_size=p.batch_size;
        candidate.model_sha256=c.model_sha256; candidate.precision=p.precision;
        J training = makeJsonArray();
        std::unique_ptr<PreparedInference> session;
        TensorBuffer input;
        const auto preparation_start=meter->begin();
        try {
            if (c.mode=="inference") {
                std::string error; session=runtime.prepare(c.model,preparedConfiguration(c,threads),error); require(bool(session),"prepare_failed:"+error);
                candidate.backend_version=session->runtimeVersion();
                require(session->inputSpec().shape.front()==p.batch_size,"batch_size_model_mismatch");
                input=makeInput(session->inputSpec(),c.seed); checkMemory(c);
            } else { candidate.backend="native_cpu_reference_cnn"; candidate.backend_version="reference_cnn_v1"; candidate.model_format="native_reference_cnn"; }
            candidate.execution_ready=true;
        } catch (const std::exception &e) { q.reason=e.what(); }
        auto prep=meter->end(preparation_start,1); prep.reason+="; preparation is a separate phase, not deployment J/FU";
        q.phases.emplace_back(candidate.execution_ready?"preparation":"failed_preparation",prep);
        if (candidate.execution_ready) {
            const auto warm_start=meter->begin();
            try {
                for (unsigned w=0;w<p.warmups;++w) {
                    if (session) {
                        auto r=session->run(input); require(r.status==InferenceStatus::Success,r.reason);
                        if (threads==1 && w==0) { reference=r.output_f32; reference_shape=session->outputSpec().shape; }
                        const auto v=validateNumerical(reference,r.output_f32,reference_shape,session->outputSpec().shape,"float32",p); require(v.valid,v.reason);
                    } else {
                        auto config=c.training; config.threads=threads; energy::UnavailableCollector unmeasured;
                        TorchTrainer trainer; auto result=trainer.trainQualification(config,unmeasured); require(result.success,result.reason);
                        if (threads==1 && w==0) { reference=result.parameters; reference_shape={static_cast<std::int64_t>(reference.size())}; }
                        require(result.parameters==reference,"training_warmup_parameter_mismatch");
                    }
                }
            } catch (const std::exception &e) { candidate.execution_ready=false; q.reason=e.what(); }
            q.phases.emplace_back(candidate.execution_ready?"warmup":"failed_warmup",meter->end(warm_start,p.warmups));
        }
        if (candidate.execution_ready) for (unsigned trial=0;trial<p.trials;++trial) {
            ExecutionTrial t;
            if (session) {
                const auto start=meter->begin(); auto begin=std::chrono::steady_clock::now(); unsigned completed=0;
                try {
                    t.numerical.valid=true; t.numerical.shape_equal=true; t.numerical.dtype_equal=true; t.numerical.quality_score=1;
                    for (unsigned repetition=0;repetition<p.repetitions;++repetition) {
                        auto r=session->run(input); require(r.status==InferenceStatus::Success,r.reason);
                        auto v=validateNumerical(reference,r.output_f32,reference_shape,session->outputSpec().shape,"float32",p);
                        t.numerical.maximum_absolute_error=std::max(t.numerical.maximum_absolute_error,v.maximum_absolute_error);
                        t.numerical.maximum_relative_error=std::max(t.numerical.maximum_relative_error,v.maximum_relative_error);
                        t.numerical.quality_score=std::min(t.numerical.quality_score,v.quality_score);
                        if (!v.valid) { t.numerical=v; throw std::runtime_error(v.reason); }
                        ++completed;
                    }
                    checkMemory(c); t.success=true; t.reason="executed_and_validated"; t.numerical.reason=t.reason;
                } catch (const std::exception &e) { t.reason=e.what(); }
                t.latency_ms_per_fu=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count()/p.units_per_trial;
                t.energy=meter->end(start,std::max<std::uint64_t>(1,std::uint64_t(completed)*p.batch_size));
                if (!t.success) t.energy.reason+="; failed trial excluded from selection; energy retained as search overhead";
            } else {
                auto config=c.training; config.threads=threads; TorchTrainer trainer; auto result=trainer.trainQualification(config,*meter);
                t.success=result.success; t.reason=result.reason; t.energy=result.total_energy;
                t.latency_ms_per_fu=result.wall_seconds*1000/p.units_per_trial;
                t.numerical=validateNumerical(reference,result.parameters,reference_shape,{static_cast<std::int64_t>(result.parameters.size())},"float32",p);
                t.numerical.quality_score=result.validation_accuracy; t.numerical.valid=t.numerical.valid && result.validation_accuracy>=p.quality_threshold;
                try { checkMemory(c); } catch (const std::exception &e) { t.success=false; t.reason=e.what(); }
                training.array.push_back(trainingJson(result));
            }
            q.trials.push_back(std::move(t));
        }
        // Preserve diagnostic detail even when no executable trial was possible.
        if (!candidate.execution_ready && q.trials.empty()) { ExecutionTrial failure; failure.reason=q.reason; q.trials.push_back(failure); }
        candidates.push_back(std::move(q)); training_records.push_back(std::move(training));
    }
    const auto total = meter->end(all_start, 1);
    auto plan = selectEnergyPlan(std::move(candidates), p);
    J serialized = makeJsonArray();
    for (std::size_t n=0;n<plan.candidates.size();++n) serialized.array.push_back(candidateJson(plan.candidates[n],training_records[n]));
    J selected;
    if (plan.selected_candidate)
        selected = makeJsonNumber(*plan.selected_candidate, "nonfinite_report_value");
    return makeJsonObject(
        {{"schema", makeJsonString("shorthand.ai.cpu_qualification.v1")},
         {"mode", makeJsonString(c.mode)},
         {"workload", makeJsonString(p.workload)},
         {"configuration_sha256", makeJsonString(c.configuration_sha256)},
         {"model_sha256", makeJsonString(c.model_sha256)},
         {"hardware_sha256", makeJsonString(hardwareFingerprint())},
         {"compiler_revision", makeJsonString(SHORTHAND_QUALIFICATION_REVISION)},
         {"precision", makeJsonString(p.precision)},
         {"math_policy", makeJsonString(p.math_policy)},
         {"device_policy", makeJsonString(p.device_policy)},
         {"functional_unit", makeJsonString(p.functional_unit)},
         {"units_per_trial", makeJsonNumber(p.units_per_trial, "nonfinite_report_value")},
         {"quality_metric", makeJsonString(p.quality_metric)},
         {"dataset_class",
          makeJsonString(c.mode == "training" ? "synthetic_stripe_classification"
                                              : "synthetic_inputs_no_task_accuracy")},
         {"quality_scope",
          makeJsonString("numerical equivalence or synthetic validation only; standard dataset "
                         "accuracy and external certification remain pending")},
         {"seed", makeJsonNumber(c.seed, "nonfinite_report_value")},
         {"warmups", makeJsonNumber(p.warmups, "nonfinite_report_value")},
         {"repetitions", makeJsonNumber(p.repetitions, "nonfinite_report_value")},
         {"trials", makeJsonNumber(p.trials, "nonfinite_report_value")},
         {"inventory", inventory},
         {"accelerator_qualification", makeJsonString("unavailable; CPU execution only")},
         {"candidates", serialized},
         {"selected_candidate", selected},
         {"selection_reason", makeJsonString(plan.selection_reason)},
         {"comparative_energy_claim", makeJsonBoolean(plan.comparative_energy_claim)},
         {"reduction_percent", makeJsonNumber(plan.reduction_percent, "nonfinite_report_value")},
         {"synthetic_energy_test", makeJsonBoolean(false)},
         {"official_certification", makeJsonBoolean(false)},
         {"lowest_carbon_language_claim", makeJsonBoolean(false)},
         {"qualification_total_energy", measurementJson(total)},
         {"qualification_total_functional_unit", makeJsonString("qualification_run")},
         {"accounting_boundary",
          makeJsonString(
              "qualification total includes preparation, warmup, validation, search and failed "
              "attempts; overlaps candidate windows; artifact acquisition/hash validation and "
              "report export excluded; no idle subtraction or amortization claim")},
         {"peak_process_memory_bytes", makeJsonNumber(peakMemoryBytes(), "nonfinite_report_value")},
         {"memory_guard", makeJsonString("input/model limits and process peak memory check; "
                                         "controlled runner must also enforce an OS memory limit")},
         {"uncertainty_method", makeJsonString("instrument uncertainty plus twice sample standard "
                                               "deviation / mean; not a confidence interval")}});
}
J executeQualifiedProfile(const QualificationConfiguration &c,const std::string &path,const std::string &trusted_sha256) {
    const auto r=readTrustedReport(path,trusted_sha256); validateProfile(c,r);
    const auto &selected=jsonMember(r,"selected_candidate"), &candidates=jsonMember(r,"candidates");
    require(selected.kind==J::Kind::Number && selected.number>=0 && std::floor(selected.number)==selected.number &&
        candidates.kind==J::Kind::Array && selected.number<candidates.array.size(),"profile_has_no_selected_candidate");
    const auto &candidate=candidates.array[static_cast<std::size_t>(selected.number)];
    require(jsonBoolean(candidate,"execution_valid") && jsonString(candidate,"device")=="cpu" && jsonString(candidate,"precision")=="float32","profile_candidate_invalid");
    if (c.protocol.require_measured_energy) require(jsonBoolean(candidate,"energy_valid"),"profile_energy_unavailable");
    auto threads=static_cast<unsigned>(integer(candidate,"threads",0,256));
    require(std::find(c.threads.begin(),c.threads.end(),threads)!=c.threads.end(),"profile_thread_contract_mismatch");
    auto meter=collector(c);
    if (c.mode=="training") {
        require(jsonString(candidate,"backend_version")=="reference_cnn_v1","profile_runtime_version_mismatch");
        auto config=c.training; config.threads=threads; TorchTrainer trainer; auto result=trainer.trainQualification(config,*meter);
        require(result.success,result.reason); checkMemory(c); return trainingJson(result);
    }
    AIRuntime runtime(std::make_shared<SystemHardwareProbe>(),cpuPolicy()); std::string error;
    auto session=runtime.prepare(c.model,preparedConfiguration(c,threads),error); require(bool(session),error);
    require(session->runtimeVersion()==jsonString(candidate,"backend_version"),"profile_runtime_version_mismatch");
    const auto input = makeInput(session->inputSpec(), c.seed);
    const auto start = meter->begin();
    J outputs = makeJsonArray();
    for (unsigned n = 0; n < c.protocol.repetitions; ++n) {
        auto result = session->run(input);
        require(result.status == InferenceStatus::Success, result.reason);
        outputs.array.push_back(makeJsonString(parameterHash(result.output_f32)));
    }
    checkMemory(c); const auto m=meter->end(start,c.protocol.units_per_trial);
    return makeJsonObject(
        {{"schema", makeJsonString("shorthand.ai.cpu_execution.v1")},
         {"profile_sha256", makeJsonString(trusted_sha256)},
         {"threads", makeJsonNumber(threads, "nonfinite_report_value")},
         {"profile_search_repeated", makeJsonBoolean(false)},
         {"prepared_session_count", makeJsonNumber(1, "nonfinite_report_value")},
         {"input_class", makeJsonString("deterministic_synthetic_qualification_input")},
         {"output_sha256", outputs},
         {"energy", measurementJson(m)}});
}
void exportQualificationWorkbook(const std::string &report,const std::string &trusted_sha256,const std::string &accounting,const std::string &output) {
    const auto r=readTrustedReport(report,trusted_sha256), a=parseJson(readFile(accounting));
    require(jsonString(r,"schema")=="shorthand.ai.cpu_qualification.v1" && !jsonBoolean(r,"synthetic_energy_test"),"invalid_report_for_workbook");
    requireExactKeys(a,{"record_id","component","allocation_fraction","pue","carbon_factor_gco2e_per_kwh","factor_source","factor_date", "tariff_per_kwh","tariff_currency","tariff_source","measurement_quality","data_quality","evidence_ref"},"qualification workbook accounting");
    // Export only the disjoint outer window once, never both trials and totals.
    const auto &m=jsonMember(r,"qualification_total_energy"), &i=jsonMember(m,"instrument");
    require(jsonBoolean(m,"available") && jsonBoolean(m,"claim_eligible") && jsonString(m,"evidence_class")=="measured","measured_qualified_energy_required_for_export");
    const auto source = jsonString(m, "source_kind");
    require(source == "rapl" || source == "physical_meter" || source == "accelerator_counter",
            "unqualified_workbook_source");
    std::vector<std::string> cells;
    auto add=[&](std::string s) { clean(s); require(!s.empty(),"missing_workbook_provenance"); cells.push_back(std::move(s)); };
    auto addNumber = [&](double n) {
        add(qualificationJson(makeJsonNumber(n, "nonfinite_report_value")));
    };
    add(jsonString(a,"record_id")); add(jsonString(a,"component")); add(source); add(jsonString(i,"id"));
    add(jsonString(i,"calibration_id")); add(jsonString(i,"calibration_date")); add(energy::isoTimestamp(jsonNumber(m,"end_unix_seconds")));
    addNumber(jsonNumber(m,"joules")); addNumber(jsonNumber(a,"allocation_fraction")); addNumber(jsonNumber(a,"pue"));
    addNumber(jsonNumber(a,"carbon_factor_gco2e_per_kwh")); add(jsonString(a,"factor_source")); add(jsonString(a,"factor_date"));
    addNumber(jsonNumber(a,"tariff_per_kwh")); add(jsonString(a,"tariff_currency")); add(jsonString(a,"tariff_source"));
    addNumber(jsonNumber(i,"uncertainty_percent")); add(jsonString(a,"measurement_quality")); add(jsonString(a,"data_quality")); add(jsonString(a,"evidence_ref"));
    std::ofstream out(output); require(bool(out),"workbook_output_open_failed");
    out<<"record_id\tcomponent\tsource_kind\tinstrument_id\tcalibration_id\tcalibration_date\tmeasured_at\traw_energy_j\tallocation_fraction\tpue\tcarbon_factor_gco2e_per_kwh\tfactor_source\tfactor_date\ttariff_per_kwh\ttariff_currency\ttariff_source\tuncertainty_percent\tmeasurement_quality\tdata_quality\tevidence_ref\n";
    for (std::size_t n=0;n<cells.size();++n) { if (n) out<<'\t'; out<<cells[n]; } out<<'\n'; out.close(); require(bool(out),"workbook_write_failed");
}
}
