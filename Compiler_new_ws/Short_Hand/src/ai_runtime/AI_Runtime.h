#ifndef SHORT_AI_RUNTIME_H
#define SHORT_AI_RUNTIME_H

#include "AI_Backend.h"
#include "HardwareDiscovery.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

struct TensorData { std::vector<int64_t> shape; std::vector<float> data; };

namespace shorthand::ai {
// Thread-safe single-entry prepared session cache.
// Only self-contained ONNX FP32 models <=16 MiB are cached. Warm calls validate
// file identity and timestamps via stat metadata without rereading model bytes
// or retaining duplicate model buffers in memory.
class PreparedInferenceCache {
public:
    struct FileFingerprint {
        std::uint64_t dev=0;
        std::uint64_t ino=0;
        std::uint64_t size=0;
        std::int64_t mtime_ns=0;
        std::int64_t ctime_ns=0;
        bool valid=false;
        bool operator==(const FileFingerprint &other) const {
            return valid && other.valid && dev==other.dev && ino==other.ino &&
                   size==other.size && mtime_ns==other.mtime_ns && ctime_ns==other.ctime_ns;
        }
    };
    void clear() {
        std::shared_ptr<PreparedInference> stale;
        {
            std::lock_guard<std::mutex> guard(mutex_);
            stale = std::move(session_);
            fingerprint_ = FileFingerprint{};
            model_ = ModelSpec{};
        }
        stale.reset();
    }
    void reset() {
        std::shared_ptr<PreparedInference> stale;
        {
            std::lock_guard<std::mutex> guard(mutex_);
            stale = std::move(session_);
            fingerprint_ = FileFingerprint{};
            model_ = ModelSpec{};
            preparations_ = 0;
        }
        stale.reset();
    }
    std::uint64_t preparations() const {
        std::lock_guard<std::mutex> guard(mutex_);
        return preparations_;
    }
    PreparedInference *preparedSession() const {
        std::lock_guard<std::mutex> guard(mutex_);
        return session_.get();
    }
private:
    friend class AIRuntime;
    mutable std::mutex mutex_;
    ModelSpec model_;
    FileFingerprint fingerprint_;
    std::shared_ptr<PreparedInference> session_;
    std::uint64_t preparations_=0;
};
class AIRuntime {
public:
    AIRuntime();
    AIRuntime(std::shared_ptr<HardwareProbe> hardware_probe, HardwareRoutingPolicy hardware_policy);
    InferenceResult infer(const ModelSpec &model, const TensorBuffer &input);
    InferenceResult inferMulti(const ModelSpec &model, const std::vector<TensorBuffer> &inputs);
    // Preserves request-time routing qualification while reusing an unchanged
    // inventory/route generation. Unsupported models use the existing uncached
    // backend, with its original failure semantics.
    InferenceResult inferCached(const ModelSpec &,const TensorBuffer &,PreparedInferenceCache &);
    InferenceResult inferMultiCached(const ModelSpec &,const std::vector<TensorBuffer> &,PreparedInferenceCache &);
    // Same public validation and model-content checks as inferCached, but can
    // bind backend output into caller-supplied scratch. Transactional callers
    // must use private/runtime-owned scratch and commit only after success.
    InferenceResult inferCachedInto(const ModelSpec &,const TensorBuffer &,PreparedInferenceCache &,
                                    float *output,std::size_t output_elements);
    // The serialized C bridge retains this runtime, while environment policy
    // remains request-scoped. Explicit-policy application runtimes opt in only.
    void refreshPolicyFromEnvironment();
    std::unique_ptr<PreparedInference> prepare(const ModelSpec &,const InferenceConfiguration &,std::string &error);
    // Internal immutable binding path: caller owns the exact prepared CPU
    // session and supplies private scratch. Rechecks current route/policy,
    // retains input validation and hardware evidence, and never opens a model.
    InferenceResult inferPreparedCPUInto(const ModelSpec &,const TensorBuffer &,
                                        PreparedInference &,float *,std::size_t);
    std::vector<BackendCapabilities> capabilities() const;

private:
    struct ResolvedRoute {
        std::shared_ptr<const HardwareRoute> route;
        bool cache_hit=false;
        std::uint64_t hardware_probes=0;
    };
    InferenceResult inferImpl(const ModelSpec &,const TensorBuffer &,PreparedInferenceCache *,
                              float *output,std::size_t output_elements);
    ResolvedRoute routeForModel(const ModelSpec &);
    BackendRegistry registry;
    std::shared_ptr<HardwareProbe> hardware_probe_;
    HardwareRoutingPolicy hardware_policy_;
    HardwareRoutingPolicyEnvironmentState policy_environment_state_{};
    bool policy_environment_state_valid_=false;
    std::uint64_t hardware_generation_token_=0;
    std::vector<HardwareDeviceCapability> hardware_devices_;
    bool hardware_inventory_valid_=false;
    ModelSpec route_model_;
    std::shared_ptr<const HardwareRoute> route_cache_;
    std::uint64_t hardware_probe_count_=0;
    mutable std::mutex state_mutex_;
};
}

class AI_Runtime {
public:
    AI_Runtime(){}
    bool loadModel(const std::string &model_path);
    bool run(const TensorData &input_tensor, std::vector<float> &output);
    std::string getLastError() const;

private:
    std::string model_path_;
    std::string last_error_;
};
#endif
