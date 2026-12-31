#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef NOGDI
#define NOGDI
#endif
#ifndef PSAPI_VERSION
#define PSAPI_VERSION 2
#endif
#include <windows.h>
#include <dxgi.h>
#include <psapi.h>
#ifdef ERROR
#undef ERROR
#endif
#endif

#include "AI_Runtime.h"
#include "../runtime/RuntimePhaseProfile.h"
#include "ProductionBackendQualification.h"
#include "backends/FallbackBackend.h"
#include "backends/LibTorchBackend.h"
#include "backends/LlamaCppBackend.h"
#include "backends/OnnxRuntimeBackend.h"
#include "backends/OpenVINOBackend.h"
#include "backends/TensorRTBackend.h"

#include <sstream>
#include <fstream>
#include <sys/stat.h>
#include <utility>

namespace shorthand::ai {
namespace {

bool sameTensor(const TensorSpec &a,const TensorSpec &b) {
    return a.name==b.name && a.element_type==b.element_type && a.shape==b.shape &&
           a.dynamic==b.dynamic && a.element_count==b.element_count;
}
bool sameTensors(const std::vector<TensorSpec> &a, const std::vector<TensorSpec> &b) {
    if (a.size() != b.size())
        return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!sameTensor(a[i], b[i]))
            return false;
    return true;
}
bool sameModel(const ModelSpec &a,const ModelSpec &b) {
    return a.name == b.name && a.path == b.path && a.format == b.format && a.task == b.task &&
           a.precision == b.precision && sameTensor(a.input, b.input) &&
           sameTensor(a.output, b.output) && sameTensors(a.inputs, b.inputs) &&
           sameTensors(a.outputs, b.outputs) && a.backend_preference == b.backend_preference &&
           a.compact == b.compact && a.allow_fallback == b.allow_fallback &&
           a.quality_metric == b.quality_metric && a.quality_op == b.quality_op &&
           a.quality_threshold == b.quality_threshold;
}
constexpr std::uint64_t kMaxCacheableModelBytes = 16ULL * 1024ULL * 1024ULL;

bool statCacheableModel(const ModelSpec &model, PreparedInferenceCache::FileFingerprint &out) {
    out = {};
    if (model.format != ModelFormat::Onnx || model.precision != "float32" || model.path.empty())
        return false;
#ifdef _WIN32
    struct _stat64 st {};
    if (::_stat64(model.path.c_str(), &st) != 0 || (st.st_mode & _S_IFREG) == 0)
        return false;
    if (st.st_size <= 0 || static_cast<std::uint64_t>(st.st_size) > kMaxCacheableModelBytes)
        return false;
    out.dev = static_cast<std::uint64_t>(st.st_dev);
    out.ino = static_cast<std::uint64_t>(st.st_ino);
    out.size = static_cast<std::uint64_t>(st.st_size);
    out.mtime_ns = static_cast<std::int64_t>(st.st_mtime) * 1000000000LL;
    out.ctime_ns = static_cast<std::int64_t>(st.st_ctime) * 1000000000LL;
#else
    struct stat st {};
    if (::stat(model.path.c_str(), &st) != 0 || !S_ISREG(st.st_mode))
        return false;
    if (st.st_size <= 0 || static_cast<std::uint64_t>(st.st_size) > kMaxCacheableModelBytes)
        return false;
    out.dev = static_cast<std::uint64_t>(st.st_dev);
    out.ino = static_cast<std::uint64_t>(st.st_ino);
    out.size = static_cast<std::uint64_t>(st.st_size);
#if defined(__APPLE__)
    out.mtime_ns = static_cast<std::int64_t>(st.st_mtimespec.tv_sec) * 1000000000LL +
                   static_cast<std::int64_t>(st.st_mtimespec.tv_nsec);
    out.ctime_ns = static_cast<std::int64_t>(st.st_ctimespec.tv_sec) * 1000000000LL +
                   static_cast<std::int64_t>(st.st_ctimespec.tv_nsec);
#else
    out.mtime_ns = static_cast<std::int64_t>(st.st_mtim.tv_sec) * 1000000000LL +
                   static_cast<std::int64_t>(st.st_mtim.tv_nsec);
    out.ctime_ns = static_cast<std::int64_t>(st.st_ctim.tv_sec) * 1000000000LL +
                   static_cast<std::int64_t>(st.st_ctim.tv_nsec);
#endif
#endif
    out.valid = true;
    return true;
}

bool readCacheableSnapshot(const ModelSpec &model,std::vector<unsigned char> &bytes) {
    if (model.format != ModelFormat::Onnx)
        return false;
    if (!model.precision.empty() && !isSupportedCpuElementType(parseElementType(model.precision)))
        return false;
    std::ifstream file(model.path,std::ios::binary|std::ios::ate);
    if (!file) return false;
    const auto size=file.tellg();
    if (size <= 0 || static_cast<std::uint64_t>(size) > kMaxCacheableModelBytes)
        return false;
    const auto count=static_cast<std::size_t>(size);
    bytes.resize(count);
    file.seekg(0);
    file.read(reinterpret_cast<char *>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    return bool(file) && file.peek()==std::char_traits<char>::eof();
}

void registerBackends(BackendRegistry &registry) {
    registry.registerBackend(std::make_unique<TensorRTBackend>());
    registry.registerBackend(std::make_unique<OnnxRuntimeCudaBackend>());
    registry.registerBackend(std::make_unique<OnnxRuntimeBackend>());
    registry.registerBackend(std::make_unique<OpenVINOBackend>());
    registry.registerBackend(std::make_unique<LibTorchBackend>());
    registry.registerBackend(std::make_unique<LlamaCppBackend>());
    registry.registerBackend(std::make_unique<FallbackBackend>());
}

InferenceResult attachHardwareEvidence(InferenceResult result, const HardwareRoute &route) {
    SHORTHAND_PHASE_SCOPE(runtime_telemetry);
    result.hardware_inventory_json = route.inventory_json;
    result.hardware_selection_json = route.selection_json;
    result.selected_device_class = route.selected ? deviceClassToString(route.device_class) : "none";
    result.selected_device_id = route.selected ? route.device_id : "none";

    std::ostringstream telemetry;
    telemetry << "{\"schema\":\"shorthand.ai_runtime.telemetry.v2\""
              << ",\"hardware_inventory\":" << route.inventory_json
              << ",\"hardware_selection\":" << route.selection_json;
    if (!result.telemetry_json_fragment.empty() && result.telemetry_json_fragment != "{}") {
        telemetry << ",\"backend_telemetry\":" << result.telemetry_json_fragment;
    }
    if (!result.evidence_json_fragment.empty())
        telemetry << ",\"execution_evidence\":" << result.evidence_json_fragment;
    telemetry << "}";
    result.telemetry_json_fragment = telemetry.str();
    return result;
}

InferenceResult writeRequestedOutput(InferenceResult result,float *output,std::size_t output_elements) {
    if (!output) return result;
    if (result.status!=InferenceStatus::Success) return result;
    if (!output_elements || result.output_f32.size()!=output_elements) {
        result.status=InferenceStatus::RuntimeError;
        result.reason="runtime_output_size_mismatch";
        result.output_f32.clear();
        result.output_elements=0;
        return result;
    }
    std::copy(result.output_f32.begin(),result.output_f32.end(),output);
    result.output_f32.clear();
    result.output_elements=output_elements;
    return result;
}

InferenceResult unavailableResult(const std::string &reason) {
    InferenceResult result;
    result.status = InferenceStatus::BackendUnavailable;
    result.backend = BackendKind::Fallback;
    result.backend_name = "none";
    result.provider_name = "none";
    result.reason = reason;
    result.output_f32.clear();
    return result;
}

} // namespace

AIRuntime::AIRuntime()
    : AIRuntime(std::make_shared<SystemHardwareProbe>(), hardwareRoutingPolicyFromEnvironment()) {
    captureHardwareRoutingPolicyEnvironment(policy_environment_state_);
    policy_environment_state_valid_=true;
}

AIRuntime::AIRuntime(std::shared_ptr<HardwareProbe> hardware_probe, HardwareRoutingPolicy hardware_policy)
    : hardware_probe_(hardware_probe ? std::move(hardware_probe) : std::make_shared<SystemHardwareProbe>()),
      hardware_policy_(std::move(hardware_policy)) {
    registerBackends(registry);
}

std::vector<BackendCapabilities> AIRuntime::capabilities() const {
    return registry.capabilities();
}

std::unique_ptr<PreparedInference> AIRuntime::prepare(const ModelSpec &model,
    const InferenceConfiguration &configuration,std::string &error) {
    const auto resolved=routeForModel(model);
    const auto &route=*resolved.route;
    if (!route.selected) { error=route.reason; return nullptr; }
    auto routed=model; routed.backend_preference={route.backend}; routed.allow_fallback=false;
    auto *backend=registry.select(routed);
    if (!backend) { error="prepared_backend_unavailable"; return nullptr; }
    return backend->prepare(routed,configuration,error);
}

InferenceResult AIRuntime::infer(const ModelSpec &model, const TensorBuffer &input) {
    return inferImpl(model,input,nullptr,nullptr,0);
}

InferenceResult AIRuntime::inferMulti(const ModelSpec &model,
                                      const std::vector<TensorBuffer> &inputs) {
    if (inputs.size() == 1 && inputs.front().spec.element_type == ElementType::Float32 &&
        model.inputs.size() <= 1 && model.outputs.size() <= 1) {
        return inferImpl(model, inputs.front(), nullptr, nullptr, 0);
    }
    const auto resolved = routeForModel(model);
    const auto &route = *resolved.route;
    if (inputs.empty()) {
        InferenceResult result;
        result.status = InferenceStatus::InvalidInput;
        result.backend = BackendKind::Fallback;
        result.backend_name = "none";
        result.provider_name = "none";
        result.reason = "missing_inputs";
        return attachHardwareEvidence(std::move(result), route);
    }
    for (const auto &in : inputs) {
        if (!validateInputMatchesShape(in)) {
            InferenceResult result;
            result.status = InferenceStatus::InvalidInput;
            result.backend = BackendKind::Fallback;
            result.backend_name = "none";
            result.provider_name = "none";
            result.reason = "input_shape_mismatch";
            return attachHardwareEvidence(std::move(result), route);
        }
    }
    if (route.selected) {
        ModelSpec routed_model = model;
        routed_model.backend_preference = {route.backend};
        routed_model.allow_fallback = false;
        auto *backend = registry.select(routed_model);
        if (backend) {
            auto result = backend->inferMulti(routed_model, inputs);
            return attachHardwareEvidence(std::move(result), route);
        }
    }
    if (model.allow_fallback) {
        InferenceResult result;
        result.status = InferenceStatus::NotExecuted;
        result.backend = BackendKind::Fallback;
        result.backend_name = "fallback";
        result.provider_name = "none";
        result.reason = route.reason == "backend_device_not_production_qualified"
                            ? route.reason
                            : "backend_not_available";
        return attachHardwareEvidence(std::move(result), route);
    }
    return attachHardwareEvidence(
        unavailableResult(route.reason == "backend_device_not_production_qualified"
                              ? route.reason
                              : "no_execution_ready_hardware_backend"),
        route);
}

InferenceResult AIRuntime::inferMultiCached(const ModelSpec &model,
                                            const std::vector<TensorBuffer> &inputs,
                                            PreparedInferenceCache &cache) {
    if (inputs.size() == 1 && inputs.front().spec.element_type == ElementType::Float32 &&
        model.inputs.size() <= 1 && model.outputs.size() <= 1) {
        return inferImpl(model, inputs.front(), &cache, nullptr, 0);
    }
    const auto resolved = routeForModel(model);
    const auto &route = *resolved.route;
    if (inputs.empty()) {
        InferenceResult result;
        result.status = InferenceStatus::InvalidInput;
        result.backend = BackendKind::Fallback;
        result.backend_name = "none";
        result.provider_name = "none";
        result.reason = "missing_inputs";
        return attachHardwareEvidence(std::move(result), route);
    }
    for (const auto &in : inputs) {
        if (!validateInputMatchesShape(in)) {
            InferenceResult result;
            result.status = InferenceStatus::InvalidInput;
            result.backend = BackendKind::Fallback;
            result.backend_name = "none";
            result.provider_name = "none";
            result.reason = "input_shape_mismatch";
            return attachHardwareEvidence(std::move(result), route);
        }
    }
    if (route.selected) {
        ModelSpec routed_model = model;
        routed_model.backend_preference = {route.backend};
        routed_model.allow_fallback = false;
        auto *backend = registry.select(routed_model);
        if (backend) {
            if (route.backend == BackendKind::OnnxRuntimeCPU) {
                PreparedInferenceCache::FileFingerprint fingerprint;
                if (statCacheableModel(routed_model, fingerprint)) {
                    std::shared_ptr<PreparedInference> session;
                    std::size_t preparations = 0;
                    bool hit = false;
                    {
                        std::lock_guard<std::mutex> guard(cache.mutex_);
                        if (cache.session_ && sameModel(cache.model_, routed_model) &&
                            cache.fingerprint_ == fingerprint) {
                            session = cache.session_;
                            preparations = cache.preparations_;
                            hit = true;
                        }
                    }
                    if (!hit) {
                        InferenceConfiguration configuration;
                        std::shared_ptr<PreparedInference> prepared;
                        if (readCacheableSnapshot(routed_model, configuration.model_bytes)) {
                            std::string error;
                            prepared.reset(
                                backend->prepare(routed_model, configuration, error).release());
                        }
                        std::shared_ptr<PreparedInference> stale;
                        {
                            std::lock_guard<std::mutex> guard(cache.mutex_);
                            if (prepared) {
                                if (cache.session_ && sameModel(cache.model_, routed_model) &&
                                    cache.fingerprint_ == fingerprint) {
                                    session = cache.session_;
                                    preparations = cache.preparations_;
                                    hit = true;
                                    stale = std::move(prepared);
                                } else {
                                    stale = std::move(cache.session_);
                                    cache.session_ = prepared;
                                    cache.model_ = routed_model;
                                    cache.fingerprint_ = fingerprint;
                                    preparations = ++cache.preparations_;
                                    session = std::move(prepared);
                                }
                            } else {
                                stale = std::move(cache.session_);
                                cache.fingerprint_ = PreparedInferenceCache::FileFingerprint{};
                                cache.model_ = ModelSpec{};
                            }
                        }
                        stale.reset();
                    }
                    if (session) {
                        auto result = session->runMulti(inputs);
                        result.evidence_json_fragment =
                            std::string("{\"schema\":\"shorthand.prepared_cache.v1\",\"hit\":") +
                            (hit ? "true" : "false") +
                            ",\"preparations\":" + std::to_string(preparations) +
                            ",\"route_cache_hit\":" + (resolved.cache_hit ? "true" : "false") +
                            ",\"hardware_probes\":" + std::to_string(resolved.hardware_probes) +
                            ",\"preallocated_output\":false}";
                        if (result.status != InferenceStatus::Success) {
                            std::shared_ptr<PreparedInference> stale;
                            {
                                std::lock_guard<std::mutex> guard(cache.mutex_);
                                if (cache.session_ == session) {
                                    stale = std::move(cache.session_);
                                    cache.fingerprint_ = PreparedInferenceCache::FileFingerprint{};
                                    cache.model_ = ModelSpec{};
                                }
                            }
                            stale.reset();
                        }
                        return attachHardwareEvidence(std::move(result), route);
                    }
                } else {
                    cache.clear();
                }
            } else {
                cache.clear();
            }
            auto result = backend->inferMulti(routed_model, inputs);
            return attachHardwareEvidence(std::move(result), route);
        }
    }
    cache.clear();
    if (model.allow_fallback) {
        InferenceResult result;
        result.status = InferenceStatus::NotExecuted;
        result.backend = BackendKind::Fallback;
        result.backend_name = "fallback";
        result.provider_name = "none";
        result.reason = route.reason == "backend_device_not_production_qualified"
                            ? route.reason
                            : "backend_not_available";
        return attachHardwareEvidence(std::move(result), route);
    }
    return attachHardwareEvidence(
        unavailableResult(route.reason == "backend_device_not_production_qualified"
                              ? route.reason
                              : "no_execution_ready_hardware_backend"),
        route);
}

InferenceResult AIRuntime::inferPreparedCPUInto(const ModelSpec &model,const TensorBuffer &input,
    PreparedInference &session,float *output,std::size_t count) {
    const auto resolved=routeForModel(model);
    const auto &route=*resolved.route;
    if(!route.selected || route.backend!=BackendKind::OnnxRuntimeCPU)
        return attachHardwareEvidence(unavailableResult(route.reason),route);
    if(!validateInputMatchesShape(input)) {
        InferenceResult result;
        result.status=InferenceStatus::InvalidInput; result.reason="input_shape_mismatch";
        return attachHardwareEvidence(std::move(result),route);
    }
    return attachHardwareEvidence(session.runInto(input,output,count),route);
}

InferenceResult AIRuntime::inferCached(const ModelSpec &model,const TensorBuffer &input,PreparedInferenceCache &cache) {
    return inferImpl(model,input,&cache,nullptr,0);
}

InferenceResult AIRuntime::inferCachedInto(const ModelSpec &model,const TensorBuffer &input,PreparedInferenceCache &cache,
                                           float *output,std::size_t output_elements) {
    if (!output || !output_elements) {
        InferenceResult result;
        result.status=InferenceStatus::InvalidInput;
        result.reason="invalid_preallocated_output";
        return result;
    }
    return inferImpl(model,input,&cache,output,output_elements);
}

void AIRuntime::refreshPolicyFromEnvironment() {
    std::lock_guard<std::mutex> guard(state_mutex_);
    if (policy_environment_state_valid_ &&
        hardwareRoutingPolicyEnvironmentMatches(policy_environment_state_)) return;
    hardware_policy_=hardwareRoutingPolicyFromEnvironment();
    captureHardwareRoutingPolicyEnvironment(policy_environment_state_);
    policy_environment_state_valid_=true;
    route_cache_.reset();
}

AIRuntime::ResolvedRoute AIRuntime::routeForModel(const ModelSpec &model) {
    std::lock_guard<std::mutex> guard(state_mutex_);
    const auto generation=hardware_probe_->generationToken();
    if (generation==0 || !hardware_inventory_valid_ || generation!=hardware_generation_token_) {
        hardware_devices_=hardware_probe_->probe();
        hardware_generation_token_=generation;
        hardware_inventory_valid_=true;
        route_cache_.reset();
        ++hardware_probe_count_;
    }

    const bool hit=route_cache_ && sameModel(route_model_,model);
    if (!hit) {
        route_cache_=std::make_shared<HardwareRoute>(enforceProductionBackendQualification(
            selectHardwareRoute(hardware_devices_,registry.capabilities(),model,hardware_policy_)));
        route_model_=model;
    }
    return {route_cache_,hit,hardware_probe_count_};
}

InferenceResult AIRuntime::inferImpl(const ModelSpec &model,const TensorBuffer &input,PreparedInferenceCache *cache,
                                     float *output,std::size_t output_elements) {
    SHORTHAND_PHASE_SCOPE(hardware_probe);
    const auto resolved=routeForModel(model);
    SHORTHAND_PHASE_NEXT(routing);
    const auto &route=*resolved.route;

    SHORTHAND_PHASE_NEXT(runtime_validation);
    if (!validateInputMatchesShape(input)) {
        InferenceResult result;
        result.status = InferenceStatus::InvalidInput;
        result.backend = BackendKind::Fallback;
        result.backend_name = "none";
        result.provider_name = "none";
        result.reason = "input_shape_mismatch";
        return attachHardwareEvidence(std::move(result), route);
    }

    if (route.selected) {
        ModelSpec routed_model = model;
        routed_model.backend_preference = {route.backend};
        routed_model.allow_fallback = false;
        auto *backend = registry.select(routed_model);
        if (backend) {
            if (cache && route.backend==BackendKind::OnnxRuntimeCPU) {
                SHORTHAND_PHASE_NEXT(snapshot);
                PreparedInferenceCache::FileFingerprint fingerprint;
                if (statCacheableModel(routed_model, fingerprint)) {
                    std::shared_ptr<PreparedInference> session;
                    bool hit = false;
                    std::uint64_t preparations = 0;
                    {
                        std::lock_guard<std::mutex> guard(cache->mutex_);
                        if (cache->session_ && sameModel(cache->model_, routed_model) &&
                            cache->fingerprint_ == fingerprint) {
                            session = cache->session_;
                            preparations = cache->preparations_;
                            hit = true;
                        }
                    }
                    if (!hit) {
                        InferenceConfiguration configuration;
                        std::shared_ptr<PreparedInference> prepared;
                        if (readCacheableSnapshot(routed_model, configuration.model_bytes)) {
                            SHORTHAND_PHASE_SCOPE(session_prepare);
                            std::string error;
                            prepared.reset(
                                backend->prepare(routed_model, configuration, error).release());
                        }
                        std::shared_ptr<PreparedInference> stale;
                        {
                            std::lock_guard<std::mutex> guard(cache->mutex_);
                            if (prepared) {
                                if (cache->session_ && sameModel(cache->model_, routed_model) &&
                                    cache->fingerprint_ == fingerprint) {
                                    session = cache->session_;
                                    preparations = cache->preparations_;
                                    hit = true;
                                    stale = std::move(prepared);
                                } else {
                                    stale = std::move(cache->session_);
                                    cache->session_ = prepared;
                                    cache->model_ = routed_model;
                                    cache->fingerprint_ = fingerprint;
                                    preparations = ++cache->preparations_;
                                    session = std::move(prepared);
                                }
                            } else {
                                stale = std::move(cache->session_);
                                cache->fingerprint_ = PreparedInferenceCache::FileFingerprint{};
                                cache->model_ = ModelSpec{};
                            }
                        }
                        stale.reset();
                    }
                    if (session) {
                        SHORTHAND_PHASE_NEXT(backend_other);
                        auto result =
                            output ? session->runInto(input, output, output_elements)
                                   : session->run(
                                         input); // Public finite/shape checks remain mandatory.
                        SHORTHAND_PHASE_NEXT(runtime_telemetry);
                        result.evidence_json_fragment =
                            std::string("{\"schema\":\"shorthand.prepared_cache.v1\",\"hit\":") +
                            (hit ? "true" : "false") +
                            ",\"preparations\":" + std::to_string(preparations) +
                            ",\"route_cache_hit\":" + (resolved.cache_hit ? "true" : "false") +
                            ",\"hardware_probes\":" + std::to_string(resolved.hardware_probes) +
                            ",\"preallocated_output\":" + (output ? "true" : "false") + "}";
                        if (result.status != InferenceStatus::Success) {
                            std::shared_ptr<PreparedInference> stale;
                            {
                                std::lock_guard<std::mutex> guard(cache->mutex_);
                                if (cache->session_ == session) {
                                    stale = std::move(cache->session_);
                                    cache->fingerprint_ = PreparedInferenceCache::FileFingerprint{};
                                    cache->model_ = ModelSpec{};
                                }
                            }
                            stale.reset();
                        }
                        return attachHardwareEvidence(std::move(result),route);
                    }
                    // Memory loading rejects external-data models. They retain
                    // path-based inference, so changes to external weights are
                    // never hidden behind a stale prepared session.
                } else
                    cache->clear();
            } else if (cache) cache->clear();
            SHORTHAND_PHASE_NEXT(backend_other);
            auto result = writeRequestedOutput(backend->infer(routed_model, input),output,output_elements);
            return attachHardwareEvidence(std::move(result), route);
        }
    }

    if (cache) cache->clear();

    if (model.allow_fallback) {
        ModelSpec fallback_model = model;
        fallback_model.backend_preference = {BackendKind::Fallback};
        fallback_model.allow_fallback = true;
        auto *backend = registry.select(fallback_model);
        if (backend) {
            auto result = backend->infer(fallback_model, input);
            result.status = InferenceStatus::NotExecuted;
            result.backend = BackendKind::Fallback;
            result.backend_name = "fallback";
            result.provider_name = "none";
            result.reason = route.reason == "backend_device_not_production_qualified"
                                ? route.reason
                                : "backend_not_available";
            result.output_f32.clear();
            return attachHardwareEvidence(std::move(result), route);
        }
    }

    return attachHardwareEvidence(
        unavailableResult(route.reason == "backend_device_not_production_qualified"
                              ? route.reason
                              : "no_execution_ready_hardware_backend"),
        route);
}

} // namespace shorthand::ai

bool AI_Runtime::loadModel(const std::string &model_path){
    model_path_=model_path;
    last_error_.clear();
    if(model_path_.empty()){
        last_error_="missing_model_path";
        return false;
    }
    return true;
}

bool AI_Runtime::run(const TensorData &input_tensor, std::vector<float> &output){
    output.clear();

    shorthand::ai::TensorBuffer input;
    input.spec.name="input";
    input.spec.element_type=shorthand::ai::ElementType::Float32;
    input.spec.shape=input_tensor.shape;
    input.spec.element_count=shorthand::ai::productOfShape(input.spec.shape);
    input.f32_data=input_tensor.data;

    shorthand::ai::ModelSpec model;
    model.name="legacy_onnx_model";
    model.path=model_path_;
    model.format=shorthand::ai::ModelFormat::Onnx;
    model.task="inference";
    model.precision="float32";
    model.input=input.spec;
    model.output.name="output";
    model.output.element_type=shorthand::ai::ElementType::Float32;
    model.backend_preference={shorthand::ai::BackendKind::OnnxRuntimeCPU};
    model.allow_fallback=false;

    shorthand::ai::AIRuntime runtime;
    auto result=runtime.infer(model,input);
    if(result.status==shorthand::ai::InferenceStatus::Success){
        output=result.output_f32;
        last_error_.clear();
        return true;
    }

    last_error_=result.backend_name+":"+shorthand::ai::inferenceStatusToString(result.status)+":"+result.reason;
    return false;
}

std::string AI_Runtime::getLastError() const { return last_error_; }

#if defined(_WIN32)
namespace shorthand::ai::platform {
namespace {

struct WindowsAcceleratorProbeCache {
    bool gpu_detected = false;
    bool gpu_accessible = false;
    std::string gpu_provider = "unknown";
    std::size_t gpu_memory_mb = 0;
};

const WindowsAcceleratorProbeCache &cachedWindowsAcceleratorProbe() {
    static const WindowsAcceleratorProbeCache cached = [] {
        WindowsAcceleratorProbeCache result;

        // Probe NVIDIA CUDA driver if present.
        HMODULE cuda_mod = LoadLibraryA("nvcuda.dll");
        if (cuda_mod) {
            using CuInitFn = int(__stdcall *)(unsigned int);
            using CuDeviceGetCountFn = int(__stdcall *)(int *);
            auto cu_init = reinterpret_cast<CuInitFn>(GetProcAddress(cuda_mod, "cuInit"));
            auto cu_device_get_count =
                reinterpret_cast<CuDeviceGetCountFn>(GetProcAddress(cuda_mod, "cuDeviceGetCount"));
            if (cu_init && cu_device_get_count && cu_init(0) == 0) {
                int count = 0;
                if (cu_device_get_count(&count) == 0 && count > 0) {
                    result.gpu_detected = true;
                    result.gpu_accessible = true;
                    result.gpu_provider = "nvidia";
                }
            }
            FreeLibrary(cuda_mod);
        }

        // Probe DXGI hardware adapters (also populates VRAM for CUDA GPUs when available).
        HMODULE dxgi_mod = LoadLibraryA("dxgi.dll");
        if (dxgi_mod) {
            using CreateFactory1Fn = HRESULT(WINAPI *)(REFIID, void **);
            auto create_factory =
                reinterpret_cast<CreateFactory1Fn>(GetProcAddress(dxgi_mod, "CreateDXGIFactory1"));
            if (create_factory) {
                // IID_IDXGIFactory1 = {770aae78-f26f-4dba-a829-253c83d1b387}
                static const GUID kIidDxgiFactory1 = {
                    0x770aae78, 0xf26f, 0x4dba, {0xa8, 0x29, 0x25, 0x3c, 0x83, 0xd1, 0xb3, 0x87}};
                IDXGIFactory1 *factory = nullptr;
                if (SUCCEEDED(
                        create_factory(kIidDxgiFactory1, reinterpret_cast<void **>(&factory))) &&
                    factory != nullptr) {
                    for (UINT idx = 0;; ++idx) {
                        IDXGIAdapter1 *adapter = nullptr;
                        if (factory->EnumAdapters1(idx, &adapter) == DXGI_ERROR_NOT_FOUND) {
                            break;
                        }
                        if (!adapter)
                            continue;
                        DXGI_ADAPTER_DESC1 desc{};
                        if (SUCCEEDED(adapter->GetDesc1(&desc)) &&
                            (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0) {
                            const std::size_t vram_mb = static_cast<std::size_t>(
                                desc.DedicatedVideoMemory / (1024ULL * 1024ULL));
                            if (!result.gpu_detected) {
                                result.gpu_detected = true;
                                result.gpu_accessible = true;
                                if (desc.VendorId == 0x10DE) {
                                    result.gpu_provider = "nvidia";
                                } else if (desc.VendorId == 0x1002 || desc.VendorId == 0x1022) {
                                    result.gpu_provider = "amd";
                                } else if (desc.VendorId == 0x8086) {
                                    result.gpu_provider = "intel";
                                } else {
                                    result.gpu_provider = "dxgi";
                                }
                            }
                            if (vram_mb > result.gpu_memory_mb) {
                                result.gpu_memory_mb = vram_mb;
                            }
                        }
                        adapter->Release();
                    }
                    factory->Release();
                }
            }
            FreeLibrary(dxgi_mod);
        }

        return result;
    }();
    return cached;
}

} // namespace

std::size_t hostTotalMemoryMb() {
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) {
        return static_cast<std::size_t>(status.ullTotalPhys / (1024ULL * 1024ULL));
    }
    return 0;
}

std::uint64_t processPeakMemoryBytes() {
    PROCESS_MEMORY_COUNTERS counters{};
    counters.cb = sizeof(counters);
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters))) {
        return static_cast<std::uint64_t>(counters.PeakWorkingSetSize);
    }
    return 0;
}

unsigned platformAcceleratorSignalBits() {
    const auto &probe = cachedWindowsAcceleratorProbe();
    unsigned bits = 0;
    if (probe.gpu_detected)
        bits |= (1U << 0);
    if (probe.gpu_accessible)
        bits |= (1U << 1);
    return bits;
}

PlatformAcceleratorSignals probePlatformAccelerators() {
    PlatformAcceleratorSignals signals;
    const auto &probe = cachedWindowsAcceleratorProbe();
    signals.gpu_detected = probe.gpu_detected;
    signals.gpu_accessible = probe.gpu_accessible;
    signals.gpu_provider = probe.gpu_provider;
    signals.gpu_memory_mb = probe.gpu_memory_mb;
    return signals;
}

} // namespace shorthand::ai::platform
#endif

// shorthand_runtime_hook_integration_ready:
// AI_Runtime owns SDK-backed C++ inference. The public compiled-hook C ABI is
// owned by runtime/ShorthandRuntime.* so future linked builds do not get duplicate
// C symbols such as short_ai_infer or short_ai_infer_f32.
