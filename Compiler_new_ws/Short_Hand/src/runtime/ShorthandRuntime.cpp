#ifndef SHORTHAND_RUNTIME_PRIVATE_IMPLEMENTATION
#define SHORTHAND_RUNTIME_PRIVATE_IMPLEMENTATION 1
#endif
#include "ShorthandRuntime.h"
#include "RuntimePhaseProfile.h"
#include "../util/JsonEscape.h"

#ifndef SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
#define SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE 0
#endif

#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
#include "AIRuntimeBridgeAdapter.h"
#include "ai_runtime/AI_Runtime.h"
#endif

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {
struct ModelRecord {
    std::string name;
    std::string format;
    std::string path;
    std::string task;
    std::string precision;
    std::string input_shape;
    std::string output_shape;
    std::string backend_preference;
    bool operator==(const ModelRecord &b) const {
        return std::tie(name,format,path,task,precision,input_shape,output_shape,backend_preference)==
               std::tie(b.name,b.format,b.path,b.task,b.precision,b.input_shape,b.output_shape,b.backend_preference);
    }
};

struct TensorRecord {
    std::string name;
    std::string element_type;
    std::string shape;
    std::string rank;
    std::string total_elements;
    bool operator==(const TensorRecord &b) const {
        return std::tie(name,element_type,shape,rank,total_elements)==
               std::tie(b.name,b.element_type,b.shape,b.rank,b.total_elements);
    }
};

struct ContractRecord {
    std::string name;
    std::string functional_unit;
    std::string success_criteria;
    std::string boundary;
    std::string measurement_quality;
    std::string data_quality;
    std::string carbon_factor;
    std::string claims_mode;
    std::string base_claims_mode;
    std::string quality_guardrail;
    std::string policy = "ECO";
    double carbon_factor_gco2e_per_kwh = 0.0;
    double energy_budget_j = 0.0;
    double carbon_budget_gco2e = 0.0;
    bool has_energy_budget = false;
    bool has_carbon_budget = false;
};

struct ActiveEnergyPlanBinding {
    bool bound = false;
    std::string contract_name;
    std::string policy = "ECO";
    std::string quality_guardrail;
    double energy_budget_j = 0.0;
    double carbon_budget_gco2e = 0.0;
    double carbon_factor_gco2e_per_kwh = 0.0;
    bool has_energy_budget = false;
    bool has_carbon_budget = false;
    std::string selected_backend = "cpu_fp32_baseline";
    std::string fallback_reason = "physical_energy_telemetry_unavailable_or_unqualified";
    bool comparative_energy_claim = false;
};

struct MeasurementRecord {
    std::string workload;
    std::string backend;
    std::string inferences;
    std::string watts;
    std::string seconds;
};

struct RuntimeCounters {
    std::atomic<int> models{0};
    std::atomic<int> tensors{0};
    std::atomic<int> contracts{0};
    std::atomic<int> measurements{0};
    std::atomic<int> infer_calls{0};
    std::atomic<int> infer_success{0};
    std::atomic<int> infer_not_executed{0};
    std::atomic<int> infer_backend_unavailable{0};
    std::atomic<int> infer_invalid_input{0};
    std::atomic<int> last_infer_status{SHORTHAND_RUNTIME_NOT_EXECUTED};
};

// Lock order: registry_mutex -> cache_mutex -> prepared_cache.mutex_
//             registry_mutex -> handle_mutex -> slot_mutex
//             registry_mutex -> telemetry_mutex
// Never acquire registry_mutex while holding cache_mutex, handle_mutex,
// slot_mutex, or telemetry_mutex. Never hold registry_mutex, handle_mutex,
// or slot_mutex across backend inference execution.
std::shared_mutex registry_mutex;
std::map<std::string, ModelRecord> models;
std::map<std::string, TensorRecord> tensors;
std::map<std::string, ContractRecord> contracts;
ActiveEnergyPlanBinding active_energy_plan;
std::vector<MeasurementRecord> measurements;
std::uint64_t registry_epoch = 0;
RuntimeCounters counters;

#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
std::mutex cache_mutex;
// Shared handles allow in-flight inferences to finish safely after reset or
// re-registration while keeping session preparation and execution outside locks.
std::shared_ptr<shorthand::ai::PreparedInferenceCache> bridge_prepared_cache;
std::shared_ptr<shorthand::ai::AIRuntime> bridge_runtime;
struct BridgeDescriptor {
    std::uint64_t epoch = 0;
    std::string model_name, input_name, output_name;
    shorthand::ai::ModelSpec spec;
};
std::optional<BridgeDescriptor> bridge_descriptor;
#endif

std::mutex telemetry_mutex;
std::mutex handle_mutex;

struct PreparedHandleSlot {
    std::uint32_t generation = 0;
    bool active = false;
    ModelRecord model;
    TensorRecord input;
    TensorRecord output;
    long long expected_input = 0;
    long long expected_output = 0;
    std::string requested_backend;
    bool infer_log_enabled = false;
#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
    shorthand::ai::ModelSpec model_spec;
    std::size_t model_input_elements = 0;
    bool bridge_ready_static = false;
    shorthand::ai::PreparedInferenceCache prepared_cache;
    mutable std::mutex slot_mutex;
    std::string cached_backend;
    std::string cached_reason;
    std::string cached_warm_telemetry_fragment;
#endif
};

std::vector<std::shared_ptr<PreparedHandleSlot>> prepared_handles;
std::uint32_t handle_generation_counter = 1;

void *encode_handle(std::size_t index, std::uint32_t generation) {
    if constexpr (sizeof(std::uintptr_t) >= 8) {
        const std::uintptr_t token =
            (static_cast<std::uintptr_t>(generation) << 32) |
            static_cast<std::uintptr_t>(static_cast<std::uint32_t>(index + 1));
        return reinterpret_cast<void *>(token);
    } else {
        const std::uintptr_t token = ((static_cast<std::uintptr_t>(generation) & 0xFFFFu) << 16) |
                                     static_cast<std::uintptr_t>((index + 1) & 0xFFFFu);
        return reinterpret_cast<void *>(token);
    }
}

std::shared_ptr<PreparedHandleSlot> resolve_handle(void *handle, std::size_t &out_index) {
    if (!handle)
        return nullptr;
    const std::uintptr_t token = reinterpret_cast<std::uintptr_t>(handle);
    std::size_t index = 0;
    std::uint32_t generation = 0;
    if constexpr (sizeof(std::uintptr_t) >= 8) {
        const std::uint32_t slot_id = static_cast<std::uint32_t>(token & 0xFFFFFFFFu);
        generation = static_cast<std::uint32_t>(token >> 32);
        if (slot_id == 0 || generation == 0)
            return nullptr;
        index = static_cast<std::size_t>(slot_id - 1);
    } else {
        const std::uint32_t slot_id = static_cast<std::uint32_t>(token & 0xFFFFu);
        generation = static_cast<std::uint32_t>((token >> 16) & 0xFFFFu);
        if (slot_id == 0 || generation == 0)
            return nullptr;
        index = static_cast<std::size_t>(slot_id - 1);
    }
    std::lock_guard<std::mutex> hguard(handle_mutex);
    if (index >= prepared_handles.size() || !prepared_handles[index])
        return nullptr;
    const auto &slot = prepared_handles[index];
    if (!slot->active || slot->generation != generation)
        return nullptr;
    out_index = index;
    return slot;
}
int last_infer_status = SHORTHAND_RUNTIME_NOT_EXECUTED;
std::string last_infer_backend = "none";
std::string last_infer_reason = "not_run";
const char *last_infer_backend_cstr = nullptr;
const char *last_infer_reason_cstr = nullptr;
std::string last_infer_ai_telemetry_fragment;
bool last_infer_telemetry_populated = false;

enum class LazyBridgeRequestKind { None, CompiledMetadataOnly, TypedBuffer, HandleRef };
struct LazyBridgeRequestState {
    LazyBridgeRequestKind kind = LazyBridgeRequestKind::None;
    ModelRecord model;
    TensorRecord input;
    TensorRecord output;
    std::string backend;
    int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    std::string reason;
    std::size_t handle_index = 0;
    std::uint32_t handle_generation = 0;
    const char *backend_cstr = nullptr;
    const char *reason_cstr = nullptr;
    int input_count = 0;
    int output_capacity = 0;
    long long expected_input_elements = 0;
    long long expected_output_elements = 0;
    int output_count = 0;
};
LazyBridgeRequestState lazy_bridge_request;

void invalidate_prepared_handles() {
    std::vector<std::shared_ptr<PreparedHandleSlot>> old_handles;
    {
        std::lock_guard<std::mutex> hguard(handle_mutex);
        old_handles = std::move(prepared_handles);
        if (++handle_generation_counter == 0)
            handle_generation_counter = 1;
    }
    old_handles.clear();
    {
        std::lock_guard<std::mutex> tguard(telemetry_mutex);
        if (lazy_bridge_request.kind == LazyBridgeRequestKind::HandleRef) {
            lazy_bridge_request.kind = LazyBridgeRequestKind::None;
        }
    }
}

#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
void release_bridge_sessions_at_exit() noexcept {
    try {
        std::shared_ptr<shorthand::ai::PreparedInferenceCache> old_cache;
        std::shared_ptr<shorthand::ai::AIRuntime> old_runtime;
        {
            std::lock_guard<std::mutex> cache_lock(cache_mutex);
            old_cache = std::move(bridge_prepared_cache);
            old_runtime = std::move(bridge_runtime);
            bridge_descriptor.reset();
        }
        old_cache.reset();
        old_runtime.reset();
        std::vector<std::shared_ptr<PreparedHandleSlot>> old_handles;
        {
            std::lock_guard<std::mutex> hguard(handle_mutex);
            old_handles = std::move(prepared_handles);
            if (++handle_generation_counter == 0)
                handle_generation_counter = 1;
        }
        old_handles.clear();
    } catch (...) {
    }
}

void ensure_bridge_exit_cleanup_registered() {
    static const int registered = std::atexit(release_bridge_sessions_at_exit);
    (void)registered;
}

void invalidate_bridge_registration() {
    std::shared_ptr<shorthand::ai::PreparedInferenceCache> cache;
    {
        std::lock_guard<std::mutex> guard(cache_mutex);
        cache = bridge_prepared_cache;
        bridge_descriptor.reset();
    }
    if (cache)
        cache->clear();
    invalidate_prepared_handles();
}
#endif

const char *safe(const char *value) { return value ? value : ""; }
std::string s(const char *value) { return std::string(safe(value)); }
bool blank(const char *value) { return s(value).empty(); }

[[maybe_unused]] bool infer_logging_enabled() {
    const char *value=std::getenv("SHORTHAND_RUNTIME_INFER_LOG");
    if (!value || !*value) return false;
    const std::string enabled(value);
    return enabled!="0" && enabled!="false" && enabled!="no" && enabled!="off";
}

std::string prometheus_label_escape(const std::string &value) {
    std::string out;
    for (char c : value) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

bool parse_positive_ll(const std::string &token, long long &out) {
    if (token.empty())
        return false;
    errno = 0;
    char *end = nullptr;
    long long value = std::strtoll(token.c_str(), &end, 10);
    if (errno != 0 || end == token.c_str() || *end != '\0' || value <= 0)
        return false;
    out = value;
    return true;
}

std::vector<long long> parse_shape(const std::string &csv) {
    if (csv.empty() || csv.back() == ',')
        return {};
    std::vector<long long> out;
    std::stringstream ss(csv);
    std::string token;
    while (std::getline(ss, token, ',')) {
        long long value = 0;
        if (!parse_positive_ll(token, value))
            return {};
        out.push_back(value);
    }
    return out;
}

long long shape_product(const std::vector<long long> &shape) {
    if (shape.empty()) return 0;
    long long product = 1;
    for (long long dim : shape) {
        if (dim <= 0) return 0;
        if (dim > std::numeric_limits<long long>::max() / product)
            return 0;
        product *= dim;
    }
    return product;
}

bool shape_is_valid(const std::string &csv) { return shape_product(parse_shape(csv)) > 0; }

long long declared_element_count(const TensorRecord &tensor) {
    if (!tensor.total_elements.empty()) {
        long long value = 0;
        if (!parse_positive_ll(tensor.total_elements, value))
            return 0;
        return value;
    }
    return shape_product(parse_shape(tensor.shape));
}

std::string status_name(int status) {
    switch (status) {
        case SHORTHAND_RUNTIME_OK: return "success";
        case SHORTHAND_RUNTIME_INVALID_ARGUMENT: return "invalid_argument";
        case SHORTHAND_RUNTIME_MODEL_NOT_FOUND: return "model_not_found";
        case SHORTHAND_RUNTIME_TENSOR_NOT_FOUND: return "tensor_not_found";
        case SHORTHAND_RUNTIME_OUTPUT_TENSOR_NOT_FOUND: return "output_tensor_not_found";
        case SHORTHAND_RUNTIME_BACKEND_UNAVAILABLE: return "backend_unavailable";
        case SHORTHAND_RUNTIME_NOT_EXECUTED: return "not_executed";
        case SHORTHAND_RUNTIME_INVALID_INPUT: return "invalid_input";
        case SHORTHAND_RUNTIME_RUNTIME_ERROR: return "runtime_error";
    }
    return "runtime_error";
}

void update_stats(int status) {
    counters.infer_calls.fetch_add(1, std::memory_order_relaxed);
    if (status == SHORTHAND_RUNTIME_OK)
        counters.infer_success.fetch_add(1, std::memory_order_relaxed);
    else if (status == SHORTHAND_RUNTIME_NOT_EXECUTED)
        counters.infer_not_executed.fetch_add(1, std::memory_order_relaxed);
    else if (status == SHORTHAND_RUNTIME_BACKEND_UNAVAILABLE)
        counters.infer_backend_unavailable.fetch_add(1, std::memory_order_relaxed);
    else if (status == SHORTHAND_RUNTIME_INVALID_INPUT ||
             status == SHORTHAND_RUNTIME_INVALID_ARGUMENT)
        counters.infer_invalid_input.fetch_add(1, std::memory_order_relaxed);
}

void set_last_infer_locked(int status, const std::string &backend, const std::string &reason) {
    last_infer_status = status;
    counters.last_infer_status.store(status, std::memory_order_release);
    last_infer_backend = backend.empty() ? "none" : backend;
    last_infer_reason = reason.empty() ? "unspecified" : reason;
    last_infer_backend_cstr = nullptr;
    last_infer_reason_cstr = nullptr;
    last_infer_ai_telemetry_fragment.clear();
    last_infer_telemetry_populated = true;
    lazy_bridge_request.kind = LazyBridgeRequestKind::None;
}

void set_last_infer(int status, const std::string &backend, const std::string &reason) {
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        set_last_infer_locked(status, backend, reason);
    }
    update_stats(status);
}

void set_last_infer_fast(int status, const char *backend, const char *reason) {
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        set_last_infer_locked(status, (backend && *backend) ? backend : "none",
                              (reason && *reason) ? reason : "unspecified");
        lazy_bridge_request.kind = LazyBridgeRequestKind::None;
    }
    update_stats(status);
}

std::string build_compiled_infer_bridge_request(const ModelRecord &model,
                                                const TensorRecord &input,
                                                const TensorRecord &output,
                                                const std::string &backend,
                                                int status,
                                                const std::string &reason) {
    std::ostringstream out;
    out << "{\"schema\":\"shorthand.runtime.compiled_infer_bridge_request.v1\"" << ",\"status\":\""
        << shorthand::util::jsonEscape(status_name(status)) << "\""
        << ",\"bridge_status\":\"candidate_request_only\"" << ",\"execution_ready\":false"
        << ",\"reason\":\"" << shorthand::util::jsonEscape(reason) << "\""
        << ",\"runtime_target\":\"AI_Runtime\"" << ",\"input_buffer_required\":true"
        << ",\"model\":{\"name\":\"" << shorthand::util::jsonEscape(model.name)
        << "\",\"format\":\"" << shorthand::util::jsonEscape(model.format) << "\",\"path\":\""
        << shorthand::util::jsonEscape(model.path) << "\",\"task\":\""
        << shorthand::util::jsonEscape(model.task) << "\",\"precision\":\""
        << shorthand::util::jsonEscape(model.precision) << "\",\"input_shape\":\""
        << shorthand::util::jsonEscape(model.input_shape) << "\",\"output_shape\":\""
        << shorthand::util::jsonEscape(model.output_shape) << "\",\"backend_preference\":\""
        << shorthand::util::jsonEscape(backend) << "\"}" << ",\"input\":{\"name\":\""
        << shorthand::util::jsonEscape(input.name) << "\",\"element_type\":\""
        << shorthand::util::jsonEscape(input.element_type) << "\",\"shape\":\""
        << shorthand::util::jsonEscape(input.shape) << "\",\"rank\":\""
        << shorthand::util::jsonEscape(input.rank) << "\",\"total_elements\":\""
        << shorthand::util::jsonEscape(input.total_elements) << "\"}" << ",\"output\":{\"name\":\""
        << shorthand::util::jsonEscape(output.name) << "\",\"element_type\":\""
        << shorthand::util::jsonEscape(output.element_type) << "\",\"shape\":\""
        << shorthand::util::jsonEscape(output.shape) << "\",\"rank\":\""
        << shorthand::util::jsonEscape(output.rank) << "\",\"total_elements\":\""
        << shorthand::util::jsonEscape(output.total_elements) << "\"}}";
    return out.str();
}

std::string build_typed_buffer_bridge_request(const ModelRecord &model,
                                              const TensorRecord &input,
                                              const TensorRecord &output,
                                              const std::string &backend,
                                              int status,
                                              const std::string &reason,
                                              int input_count,
                                              int output_capacity,
                                              long long expected_input_elements,
                                              long long expected_output_elements,
                                              int output_count) {
    const bool pending = reason == "ai_runtime_typed_buffer_bridge_pending";
    const bool rejected = reason == "ai_runtime_adapter_request_not_execution_ready";
    const bool execution_ready = !pending && !rejected;
    const char *bridge_status = pending
        ? "typed_buffer_received_execution_pending"
        : (rejected ? "typed_buffer_received_execution_rejected" : (status == SHORTHAND_RUNTIME_OK ? "ai_runtime_execution_succeeded" : "ai_runtime_execution_attempted"));

    std::ostringstream out;
    out << "{\"schema\":\"shorthand.runtime.typed_infer_buffer_bridge_request.v1\""
        << ",\"parent_schema\":\"shorthand.runtime.compiled_infer_bridge_request.v1\""
        << ",\"status\":\"" << shorthand::util::jsonEscape(status_name(status)) << "\""
        << ",\"bridge_status\":\"" << bridge_status << "\""
        << ",\"execution_ready\":" << (execution_ready ? "true" : "false")
        << ",\"runtime_target\":\"AI_Runtime\"" << ",\"input_buffer_available\":true"
        << ",\"input_element_count\":" << input_count
        << ",\"expected_input_elements\":" << expected_input_elements
        << ",\"output_capacity\":" << output_capacity
        << ",\"expected_output_elements\":" << expected_output_elements
        << ",\"output_count\":" << output_count << ",\"reason\":\""
        << shorthand::util::jsonEscape(reason) << "\"" << ",\"model\":{\"name\":\""
        << shorthand::util::jsonEscape(model.name) << "\",\"format\":\""
        << shorthand::util::jsonEscape(model.format) << "\",\"path\":\""
        << shorthand::util::jsonEscape(model.path) << "\",\"task\":\""
        << shorthand::util::jsonEscape(model.task) << "\",\"precision\":\""
        << shorthand::util::jsonEscape(model.precision) << "\",\"backend_preference\":\""
        << shorthand::util::jsonEscape(backend) << "\"}" << ",\"input\":{\"name\":\""
        << shorthand::util::jsonEscape(input.name) << "\",\"element_type\":\""
        << shorthand::util::jsonEscape(input.element_type) << "\",\"shape\":\""
        << shorthand::util::jsonEscape(input.shape) << "\"}" << ",\"output\":{\"name\":\""
        << shorthand::util::jsonEscape(output.name) << "\",\"element_type\":\""
        << shorthand::util::jsonEscape(output.element_type) << "\",\"shape\":\""
        << shorthand::util::jsonEscape(output.shape) << "\"}}";
    return out.str();
}

void format_last_infer_telemetry_json(std::string &out, bool populated, int status,
                                      const std::string &backend, const std::string &reason,
                                      const std::string &ai_fragment) {
    if (!populated) {
        out = "{}";
        return;
    }
    out.clear();
    out.reserve(128 + ai_fragment.size());
    out += "{\"schema\":\"shorthand.runtime.infer_telemetry.v1\",\"status\":\"";
    out += shorthand::util::jsonEscape(status_name(status));
    out += "\",\"backend\":\"";
    out += shorthand::util::jsonEscape(backend);
    out += "\",\"reason\":\"";
    out += shorthand::util::jsonEscape(reason);
    if (!ai_fragment.empty()) {
        out += "\",\"ai_runtime_telemetry\":";
        out += ai_fragment;
        out += "}";
    } else {
        out += "\"}";
    }
}

std::string format_infer_bridge_request_json(const LazyBridgeRequestState &req) {
    if (req.kind == LazyBridgeRequestKind::CompiledMetadataOnly) {
        return build_compiled_infer_bridge_request(req.model, req.input, req.output, req.backend,
                                                   req.status, req.reason);
    }
    if (req.kind == LazyBridgeRequestKind::TypedBuffer) {
        return build_typed_buffer_bridge_request(req.model, req.input, req.output, req.backend,
                                                 req.status, req.reason, req.input_count,
                                                 req.output_capacity, req.expected_input_elements,
                                                 req.expected_output_elements, req.output_count);
    }
    if (req.kind == LazyBridgeRequestKind::HandleRef) {
        std::shared_ptr<PreparedHandleSlot> slot;
        {
            std::lock_guard<std::mutex> hguard(handle_mutex);
            if (req.handle_index < prepared_handles.size() && prepared_handles[req.handle_index] &&
                prepared_handles[req.handle_index]->active &&
                prepared_handles[req.handle_index]->generation == req.handle_generation) {
                slot = prepared_handles[req.handle_index];
            }
        }
        if (slot) {
            return build_typed_buffer_bridge_request(
                slot->model, slot->input, slot->output, req.backend.empty() ? "none" : req.backend,
                req.status, req.reason.empty() ? "unspecified" : req.reason, req.input_count,
                req.output_capacity, slot->expected_input, slot->expected_output, req.output_count);
        }
    }
    return "{}";
}

void record_compiled_infer_telemetry(int status, const std::string &backend,
                                     const std::string &reason, const ModelRecord &model,
                                     const TensorRecord &input, const TensorRecord &output,
                                     const std::string &bridge_reason) {
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        set_last_infer_locked(status, backend, reason);
        lazy_bridge_request.kind = LazyBridgeRequestKind::CompiledMetadataOnly;
        lazy_bridge_request.model = model;
        lazy_bridge_request.input = input;
        lazy_bridge_request.output = output;
        lazy_bridge_request.backend = backend;
        lazy_bridge_request.status = status;
        lazy_bridge_request.reason = bridge_reason;
    }
    update_stats(status);
}

void record_typed_buffer_infer_telemetry(int status, const std::string &backend,
                                         const std::string &reason,
                                         std::string ai_telemetry_fragment,
                                         const ModelRecord &model, const TensorRecord &input,
                                         const TensorRecord &output, int input_count,
                                         int output_capacity, long long expected_input_elements,
                                         long long expected_output_elements, int output_count) {
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        set_last_infer_locked(status, backend, reason);
        if (!ai_telemetry_fragment.empty()) {
            last_infer_ai_telemetry_fragment = std::move(ai_telemetry_fragment);
        }
        lazy_bridge_request.kind = LazyBridgeRequestKind::TypedBuffer;
        lazy_bridge_request.model = model;
        lazy_bridge_request.input = input;
        lazy_bridge_request.output = output;
        lazy_bridge_request.backend = backend;
        lazy_bridge_request.status = status;
        lazy_bridge_request.reason = reason;
        lazy_bridge_request.input_count = input_count;
        lazy_bridge_request.output_capacity = output_capacity;
        lazy_bridge_request.expected_input_elements = expected_input_elements;
        lazy_bridge_request.expected_output_elements = expected_output_elements;
        lazy_bridge_request.output_count = output_count;
    }
    update_stats(status);
}

void record_lazy_handle_bridge_request(std::size_t handle_index, std::uint32_t handle_generation,
                                       const char *backend, int status, const char *reason,
                                       int input_count, int output_capacity, int output_count) {
    std::lock_guard<std::mutex> guard(telemetry_mutex);
    lazy_bridge_request.kind = LazyBridgeRequestKind::HandleRef;
    lazy_bridge_request.handle_index = handle_index;
    lazy_bridge_request.handle_generation = handle_generation;
    lazy_bridge_request.backend = (backend && *backend) ? backend : "none";
    lazy_bridge_request.status = status;
    lazy_bridge_request.reason = (reason && *reason) ? reason : "unspecified";
    lazy_bridge_request.input_count = input_count;
    lazy_bridge_request.output_capacity = output_capacity;
    lazy_bridge_request.output_count = output_count;
}

#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
void record_handle_infer_telemetry(int status, const char *backend, const char *reason,
                                   std::string ai_telemetry_fragment, std::size_t handle_index,
                                   std::uint32_t handle_generation, int input_count,
                                   int output_capacity, int output_count) {
    const char *safe_backend = (backend && *backend) ? backend : "none";
    const char *safe_reason = (reason && *reason) ? reason : "unspecified";
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        set_last_infer_locked(status, safe_backend, safe_reason);
        if (!ai_telemetry_fragment.empty()) {
            last_infer_ai_telemetry_fragment = std::move(ai_telemetry_fragment);
        }
        lazy_bridge_request.kind = LazyBridgeRequestKind::HandleRef;
        lazy_bridge_request.handle_index = handle_index;
        lazy_bridge_request.handle_generation = handle_generation;
        lazy_bridge_request.backend = safe_backend;
        lazy_bridge_request.status = status;
        lazy_bridge_request.reason = safe_reason;
        lazy_bridge_request.input_count = input_count;
        lazy_bridge_request.output_capacity = output_capacity;
        lazy_bridge_request.output_count = output_count;
    }
    update_stats(status);
}
#endif

#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
shorthand::runtime_bridge::RuntimeBridgeModelInput bridge_model_input(const ModelRecord &model) {
    return {model.name.c_str(), model.format.c_str(), model.path.c_str(), model.task.c_str(), model.precision.c_str(), model.input_shape.c_str(), model.output_shape.c_str(), model.backend_preference.c_str(), true};
}

shorthand::runtime_bridge::RuntimeBridgeTensorInput bridge_tensor_input(const TensorRecord &tensor) {
    return {tensor.name.c_str(), tensor.element_type.c_str(), tensor.shape.c_str(), tensor.rank.c_str(), tensor.total_elements.c_str()};
}

int execute_typed_buffer_through_ai_runtime(const ModelRecord &model, const TensorRecord &input,
                                            const TensorRecord &output, std::uint64_t epoch,
                                            const float *input_values, int input_count,
                                            float *output_values, int output_capacity,
                                            int *output_count, long long expected_input,
                                            long long expected_output) {
    SHORTHAND_PHASE_SCOPE(descriptor_input);
    shorthand::ai::ModelSpec model_spec;
    std::shared_ptr<shorthand::ai::AIRuntime> runtime;
    std::shared_ptr<shorthand::ai::PreparedInferenceCache> cache;
    bool descriptor_hit = false;
    {
        std::lock_guard<std::mutex> guard(cache_mutex);
        if (bridge_descriptor && bridge_descriptor->epoch == epoch &&
            bridge_descriptor->model_name == model.name &&
            bridge_descriptor->input_name == input.name &&
            bridge_descriptor->output_name == output.name) {
            model_spec = bridge_descriptor->spec;
            descriptor_hit = true;
        }
        if (!bridge_runtime)
            bridge_runtime = std::make_shared<shorthand::ai::AIRuntime>();
        if (!bridge_prepared_cache)
            bridge_prepared_cache = std::make_shared<shorthand::ai::PreparedInferenceCache>();
        runtime = bridge_runtime;
        cache = bridge_prepared_cache;
    }
    if (!descriptor_hit) {
        model_spec = shorthand::runtime_bridge::buildModelSpec(
            bridge_model_input(model), bridge_tensor_input(input), bridge_tensor_input(output));
        std::lock_guard<std::mutex> guard(cache_mutex);
        if (!bridge_descriptor || bridge_descriptor->epoch <= epoch) {
            bridge_descriptor =
                BridgeDescriptor{epoch, model.name, input.name, output.name, model_spec};
        }
    }

    thread_local shorthand::ai::TensorBuffer tls_input_buffer;
    shorthand::ai::TensorBuffer local_input;
    // Retain bounded per-thread descriptor metadata only (<= 65536 floats).
    // Input floats are borrowed for this synchronous invocation.
    auto &input_buffer = input_count <= 65536 ? tls_input_buffer : local_input;
    input_buffer.spec = model_spec.input;
    // Do not retain caller pointers after this invocation, including adapter
    // rejection and exceptions.
    struct InputBorrow {
        shorthand::ai::TensorBuffer &buffer;
        ~InputBorrow() { buffer.clearExternalF32(); }
    } borrow{input_buffer};
    input_buffer.bindExternalF32(input_values, static_cast<std::size_t>(input_count));
    const std::string requested_backend = model.backend_preference.empty() ? "fallback" : model.backend_preference;

    if (!shorthand::runtime_bridge::bridgeRequestIsExecutionReady(model_spec, input_buffer, output_capacity)) {
        const int status = SHORTHAND_RUNTIME_INVALID_INPUT;
        const std::string reason = "ai_runtime_adapter_request_not_execution_ready";
        *output_count = 0;
        record_typed_buffer_infer_telemetry(status, requested_backend, reason, {}, model, input,
                                            output, input_count, output_capacity, expected_input,
                                            expected_output, *output_count);
        if (infer_logging_enabled())
            std::fprintf(stderr,
                         "[shorthand-runtime] infer_f32 model=%s input=%s output=%s status=invalid_input backend_preference=%s reason=%s ai_runtime_bridge=rejected\n",
                         model.name.c_str(), input.name.c_str(), output.name.c_str(), requested_backend.c_str(), reason.c_str());
        return status;
    }

    SHORTHAND_PHASE_NEXT(policy_refresh);
    runtime->refreshPolicyFromEnvironment();
    const auto scratch_count = static_cast<std::size_t>(expected_output);
    thread_local std::vector<float> tls_output_buffer;
    std::vector<float> local_output;
    // Keep per-thread retained scratch bounded to 65536 floats.
    // Larger legacy ABI calls use call-local storage without growing TLS.
    auto &output_buffer = scratch_count <= 65536 ? tls_output_buffer : local_output;
    if (output_buffer.size() < scratch_count)
        output_buffer.resize(scratch_count);
    auto result = runtime->inferCachedInto(model_spec, input_buffer, *cache, output_buffer.data(),
                                           scratch_count);
    if (cache->preparedSession() != nullptr)
        ensure_bridge_exit_cleanup_registered();
    SHORTHAND_PHASE_NEXT(bridge_output);
    int status = shorthand::runtime_bridge::runtimeStatusFromInferenceStatus(result.status);
    std::string backend = result.backend_name.empty() ? shorthand::ai::backendKindToString(result.backend) : result.backend_name;
    std::string reason = result.reason.empty() ? shorthand::ai::inferenceStatusToString(result.status) : result.reason;

    *output_count = 0;
    if (status == SHORTHAND_RUNTIME_OK) {
        if (result.output_elements != scratch_count ||
            result.output_elements > static_cast<std::size_t>(output_capacity)) {
            status = SHORTHAND_RUNTIME_RUNTIME_ERROR;
            reason = "ai_runtime_output_exceeds_registered_capacity";
        } else if (!std::all_of(output_buffer.begin(),
                                output_buffer.begin() +
                                    static_cast<std::ptrdiff_t>(result.output_elements),
                                [](float value) { return std::isfinite(value); })) {
            status = SHORTHAND_RUNTIME_RUNTIME_ERROR;
            reason = "ai_runtime_nonfinite_output";
        } else {
            std::memcpy(output_values, output_buffer.data(), result.output_elements * sizeof(float));
            *output_count = static_cast<int>(result.output_elements);
        }
    }

    SHORTHAND_PHASE_NEXT(bridge_telemetry_log);
    record_typed_buffer_infer_telemetry(
        status, backend, reason, std::move(result.telemetry_json_fragment), model, input, output,
        input_count, output_capacity, expected_input, expected_output, *output_count);
    if (infer_logging_enabled())
        std::fprintf(stderr,
                     "[shorthand-runtime] infer_f32 model=%s input=%s output=%s status=%s backend=%s reason=%s ai_runtime_bridge=attempted output_count=%d\n",
                     model.name.c_str(), input.name.c_str(), output.name.c_str(), status_name(status).c_str(), backend.c_str(), reason.c_str(), *output_count);
    return status;
}

int execute_multi_typed_through_ai_runtime(const ModelRecord &model,
                                           const std::vector<TensorRecord> &input_records,
                                           const void *const *input_buffers,
                                           const int *input_element_counts,
                                           const std::vector<TensorRecord> &output_records,
                                           void *const *output_buffers,
                                           const int *output_capacities, int *output_element_counts,
                                           const std::vector<long long> &expected_outputs) {
    SHORTHAND_PHASE_SCOPE(descriptor_input);
    std::vector<shorthand::runtime_bridge::RuntimeBridgeTensorInput> bridge_inputs;
    std::vector<shorthand::runtime_bridge::RuntimeBridgeTensorInput> bridge_outputs;
    bridge_inputs.reserve(input_records.size());
    bridge_outputs.reserve(output_records.size());
    for (const auto &rec : input_records)
        bridge_inputs.push_back(bridge_tensor_input(rec));
    for (const auto &rec : output_records)
        bridge_outputs.push_back(bridge_tensor_input(rec));

    auto model_spec = shorthand::runtime_bridge::buildModelSpecMulti(bridge_model_input(model),
                                                                     bridge_inputs, bridge_outputs);
    model_spec.allow_fallback = false;

    std::vector<shorthand::ai::TensorBuffer> inputs;
    inputs.reserve(input_records.size());
    for (std::size_t i = 0; i < input_records.size(); ++i) {
        inputs.push_back(shorthand::runtime_bridge::buildTypedInputTensorBuffer(
            bridge_inputs[i], input_buffers[i], input_element_counts[i]));
    }
    std::vector<int> caps(output_capacities, output_capacities + output_records.size());
    const std::string requested_backend =
        model.backend_preference.empty() ? "fallback" : model.backend_preference;

    if (!shorthand::runtime_bridge::bridgeMultiRequestIsExecutionReady(model_spec, inputs, caps)) {
        const int status = SHORTHAND_RUNTIME_INVALID_INPUT;
        const std::string reason = "ai_runtime_multi_adapter_request_not_execution_ready";
        set_last_infer(status, requested_backend, reason);
        return status;
    }

    SHORTHAND_PHASE_NEXT(policy_refresh);
    std::shared_ptr<shorthand::ai::AIRuntime> runtime;
    std::shared_ptr<shorthand::ai::PreparedInferenceCache> cache;
    {
        std::lock_guard<std::mutex> cache_lock(cache_mutex);
        if (!bridge_runtime)
            bridge_runtime = std::make_shared<shorthand::ai::AIRuntime>();
        if (!bridge_prepared_cache)
            bridge_prepared_cache = std::make_shared<shorthand::ai::PreparedInferenceCache>();
        runtime = bridge_runtime;
        cache = bridge_prepared_cache;
    }
    runtime->refreshPolicyFromEnvironment();
    auto result = runtime->inferMultiCached(model_spec, inputs, *cache);
    if (cache->preparedSession() != nullptr)
        ensure_bridge_exit_cleanup_registered();
    SHORTHAND_PHASE_NEXT(bridge_output);

    int status = shorthand::runtime_bridge::runtimeStatusFromInferenceStatus(result.status);
    std::string backend = result.backend_name.empty()
                              ? shorthand::ai::backendKindToString(result.backend)
                              : result.backend_name;
    std::string reason = result.reason.empty()
                             ? shorthand::ai::inferenceStatusToString(result.status)
                             : result.reason;

    if (status == SHORTHAND_RUNTIME_OK) {
        if (result.outputs.size() != output_records.size()) {
            status = SHORTHAND_RUNTIME_RUNTIME_ERROR;
            reason = "ai_runtime_multi_output_count_mismatch";
        } else {
            // Validate all outputs before committing any output buffer.
            for (std::size_t i = 0; i < output_records.size(); ++i) {
                const auto &out_buf = result.outputs[i];
                const auto expected_et = model_spec.outputs[i].element_type;
                const std::size_t expected_count = static_cast<std::size_t>(expected_outputs[i]);
                if (out_buf.spec.element_type != expected_et ||
                    out_buf.elementCount() != expected_count ||
                    out_buf.elementCount() > static_cast<std::size_t>(output_capacities[i])) {
                    status = SHORTHAND_RUNTIME_RUNTIME_ERROR;
                    reason = "ai_runtime_multi_output_type_or_size_mismatch";
                    break;
                }
                if (expected_et == shorthand::ai::ElementType::Float32 &&
                    !std::all_of(out_buf.f32_data.begin(), out_buf.f32_data.end(),
                                 [](float v) { return std::isfinite(v); })) {
                    status = SHORTHAND_RUNTIME_RUNTIME_ERROR;
                    reason = "ai_runtime_multi_output_non_finite_f32";
                    break;
                }
            }
        }
        if (status == SHORTHAND_RUNTIME_OK) {
            for (std::size_t i = 0; i < output_records.size(); ++i) {
                const auto &out_buf = result.outputs[i];
                const std::size_t n = out_buf.elementCount();
                switch (out_buf.spec.element_type) {
                case shorthand::ai::ElementType::Float32:
                    std::memcpy(output_buffers[i], out_buf.f32_data.data(), n * sizeof(float));
                    break;
                case shorthand::ai::ElementType::Int8:
                    std::memcpy(output_buffers[i], out_buf.i8_data.data(), n * sizeof(std::int8_t));
                    break;
                case shorthand::ai::ElementType::UInt8:
                    std::memcpy(output_buffers[i], out_buf.u8_data.data(),
                                n * sizeof(std::uint8_t));
                    break;
                case shorthand::ai::ElementType::Int32:
                    std::memcpy(output_buffers[i], out_buf.i32_data.data(),
                                n * sizeof(std::int32_t));
                    break;
                case shorthand::ai::ElementType::Int64:
                    std::memcpy(output_buffers[i], out_buf.i64_data.data(),
                                n * sizeof(std::int64_t));
                    break;
                case shorthand::ai::ElementType::Bool:
                    std::memcpy(output_buffers[i], out_buf.bool_data.data(),
                                n * sizeof(std::uint8_t));
                    break;
                default:
                    break;
                }
                output_element_counts[i] = static_cast<int>(n);
            }
        }
    }

    SHORTHAND_PHASE_NEXT(bridge_telemetry_log);
    if (!input_records.empty() && !output_records.empty()) {
        record_typed_buffer_infer_telemetry(
            status, backend, reason, std::move(result.telemetry_json_fragment), model,
            input_records[0], output_records[0], input_element_counts[0], output_capacities[0],
            declared_element_count(input_records[0]), expected_outputs[0],
            output_element_counts[0]);
    } else {
        {
            std::lock_guard<std::mutex> guard(telemetry_mutex);
            set_last_infer_locked(status, backend, reason);
            if (!result.telemetry_json_fragment.empty()) {
                last_infer_ai_telemetry_fragment = std::move(result.telemetry_json_fragment);
            }
        }
        update_stats(status);
    }
    if (infer_logging_enabled())
        std::fprintf(stderr,
                     "[shorthand-runtime] infer_typed model=%s inputs=%zu outputs=%zu status=%s "
                     "backend=%s reason=%s\n",
                     model.name.c_str(), input_records.size(), output_records.size(),
                     status_name(status).c_str(), backend.c_str(), reason.c_str());
    return status;
}
#endif

bool parse_nonnegative_double(const std::string &text, double &out) {
    if (text.empty())
        return false;
    char *end = nullptr;
    const double val = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0' || !std::isfinite(val) || val < 0.0)
        return false;
    out = val;
    return true;
}

std::string normalize_policy_token(const std::string &raw) {
    std::string upper;
    upper.reserve(raw.size());
    for (unsigned char c : raw)
        upper.push_back(static_cast<char>(std::toupper(c)));
    if (upper == "FAST" || upper == "BALANCED" || upper == "ECO")
        return upper;
    return "";
}

std::string format_runtime_double(double value) {
    if (!std::isfinite(value))
        return "0";
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(17) << value;
    return out.str();
}

bool parse_contract_claims_directives(const std::string &claims_mode, ContractRecord &record) {
    record.base_claims_mode = claims_mode;
    record.policy = "ECO";
    record.quality_guardrail.clear();
    record.energy_budget_j = 0.0;
    record.carbon_budget_gco2e = 0.0;
    record.has_energy_budget = false;
    record.has_carbon_budget = false;
    if (claims_mode.find(';') == std::string::npos)
        return true;

    std::stringstream ss(claims_mode);
    std::string segment;
    bool first = true;
    while (std::getline(ss, segment, ';')) {
        if (first) {
            record.base_claims_mode = segment;
            first = false;
            continue;
        }
        if (segment.empty())
            continue;
        const auto eq = segment.find('=');
        if (eq == std::string::npos)
            continue;
        const std::string key = segment.substr(0, eq);
        const std::string val = segment.substr(eq + 1);
        if (key == "energy_budget_j") {
            double parsed = 0.0;
            if (!parse_nonnegative_double(val, parsed))
                return false;
            record.energy_budget_j = parsed;
            record.has_energy_budget = true;
        } else if (key == "carbon_budget_gco2e") {
            double parsed = 0.0;
            if (!parse_nonnegative_double(val, parsed))
                return false;
            record.carbon_budget_gco2e = parsed;
            record.has_carbon_budget = true;
        } else if (key == "quality_guardrail") {
            record.quality_guardrail = val;
        } else if (key == "policy") {
            const std::string normalized = normalize_policy_token(val);
            if (normalized.empty())
                return false;
            record.policy = normalized;
        }
    }
    return true;
}

std::string build_active_energy_plan_json() {
    ActiveEnergyPlanBinding plan;
    {
        std::shared_lock<std::shared_mutex> reg_lock(registry_mutex);
        plan = active_energy_plan;
    }
    std::ostringstream out;
    out << "{\"schema\":\"shorthand.energy.execution_plan.v1\""
        << ",\"bound\":" << (plan.bound ? "true" : "false") << ",\"contract_name\":\""
        << shorthand::util::jsonEscape(plan.contract_name) << "\"" << ",\"policy\":\""
        << shorthand::util::jsonEscape(plan.policy) << "\""
        << ",\"energy_budget_j\":" << format_runtime_double(plan.energy_budget_j)
        << ",\"carbon_budget_gco2e\":" << format_runtime_double(plan.carbon_budget_gco2e)
        << ",\"carbon_factor_gco2e_per_kwh\":"
        << format_runtime_double(plan.carbon_factor_gco2e_per_kwh)
        << ",\"has_energy_budget\":" << (plan.has_energy_budget ? "true" : "false")
        << ",\"has_carbon_budget\":" << (plan.has_carbon_budget ? "true" : "false")
        << ",\"quality_guardrail\":\"" << shorthand::util::jsonEscape(plan.quality_guardrail)
        << "\"" << ",\"selected_backend\":\"" << shorthand::util::jsonEscape(plan.selected_backend)
        << "\""
        << ",\"comparative_energy_claim\":" << (plan.comparative_energy_claim ? "true" : "false")
        << ",\"fallback_reason\":\"" << shorthand::util::jsonEscape(plan.fallback_reason) << "\"}";
    return out.str();
}

void log_status(const char *operation, int status, const std::string &message) {
    std::fprintf(stderr, "[shorthand-runtime] %s status=%d %s\n", operation, status, message.c_str());
}
} // namespace

extern "C" int short_runtime_reset(void) {
#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
    std::shared_ptr<shorthand::ai::PreparedInferenceCache> old_cache;
    std::shared_ptr<shorthand::ai::AIRuntime> old_runtime;
#endif
    {
        std::unique_lock<std::shared_mutex> reg_lock(registry_mutex);
        models.clear();
        tensors.clear();
        contracts.clear();
        active_energy_plan = ActiveEnergyPlanBinding{};
        measurements.clear();
        ++registry_epoch;
        counters.models.store(0, std::memory_order_release);
        counters.tensors.store(0, std::memory_order_release);
        counters.contracts.store(0, std::memory_order_release);
        counters.measurements.store(0, std::memory_order_release);
#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
        {
            std::lock_guard<std::mutex> cache_lock(cache_mutex);
            old_cache = std::move(bridge_prepared_cache);
            old_runtime = std::move(bridge_runtime);
            bridge_descriptor.reset();
        }
#endif
        {
            std::lock_guard<std::mutex> tel_lock(telemetry_mutex);
            last_infer_status = SHORTHAND_RUNTIME_NOT_EXECUTED;
            last_infer_backend = "none";
            last_infer_reason = "not_run";
            last_infer_ai_telemetry_fragment.clear();
            last_infer_telemetry_populated = false;
            lazy_bridge_request = LazyBridgeRequestState{};
            counters.last_infer_status.store(SHORTHAND_RUNTIME_NOT_EXECUTED,
                                             std::memory_order_release);
            counters.infer_calls.store(0, std::memory_order_release);
            counters.infer_success.store(0, std::memory_order_release);
            counters.infer_not_executed.store(0, std::memory_order_release);
            counters.infer_backend_unavailable.store(0, std::memory_order_release);
            counters.infer_invalid_input.store(0, std::memory_order_release);
        }
    }
#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
    old_cache.reset();
    old_runtime.reset();
#endif
    invalidate_prepared_handles();
    return SHORTHAND_RUNTIME_OK;
}

extern "C" int short_runtime_model_count(void) {
    return counters.models.load(std::memory_order_acquire);
}
extern "C" int short_runtime_tensor_count(void) {
    return counters.tensors.load(std::memory_order_acquire);
}
extern "C" int short_runtime_contract_count(void) {
    return counters.contracts.load(std::memory_order_acquire);
}
extern "C" int short_runtime_measurement_count(void) {
    return counters.measurements.load(std::memory_order_acquire);
}
extern "C" int short_runtime_infer_count(void) {
    return counters.infer_calls.load(std::memory_order_acquire);
}
extern "C" int short_runtime_infer_success_count(void) {
    return counters.infer_success.load(std::memory_order_acquire);
}
extern "C" int short_runtime_infer_not_executed_count(void) {
    return counters.infer_not_executed.load(std::memory_order_acquire);
}
extern "C" int short_runtime_infer_backend_unavailable_count(void) {
    return counters.infer_backend_unavailable.load(std::memory_order_acquire);
}
extern "C" int short_runtime_infer_invalid_input_count(void) {
    return counters.infer_invalid_input.load(std::memory_order_acquire);
}
extern "C" int short_runtime_last_infer_status(void) {
    return counters.last_infer_status.load(std::memory_order_acquire);
}

extern "C" const char *short_runtime_last_infer_backend(void) {
    thread_local std::string tls_backend;
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        tls_backend = last_infer_backend;
    }
    return tls_backend.c_str();
}

extern "C" const char *short_runtime_last_infer_reason(void) {
    thread_local std::string tls_reason;
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        tls_reason = last_infer_reason;
    }
    return tls_reason.c_str();
}

extern "C" const char *short_runtime_last_infer_telemetry_json(void) {
    thread_local std::string tls_telemetry_json;
    bool populated = false;
    int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    std::string backend;
    std::string reason;
    std::string ai_fragment;
    LazyBridgeRequestState req;
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        populated = last_infer_telemetry_populated;
        status = last_infer_status;
        backend = last_infer_backend;
        reason = last_infer_reason;
        ai_fragment = last_infer_ai_telemetry_fragment;
        req = lazy_bridge_request;
    }
#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
    if (ai_fragment.empty() && status == SHORTHAND_RUNTIME_OK &&
        req.kind == LazyBridgeRequestKind::HandleRef) {
        std::shared_ptr<PreparedHandleSlot> slot;
        {
            std::lock_guard<std::mutex> hguard(handle_mutex);
            if (req.handle_index < prepared_handles.size() && prepared_handles[req.handle_index] &&
                prepared_handles[req.handle_index]->active &&
                prepared_handles[req.handle_index]->generation == req.handle_generation) {
                slot = prepared_handles[req.handle_index];
            }
        }
        if (slot) {
            std::lock_guard<std::mutex> sguard(slot->slot_mutex);
            ai_fragment = slot->cached_warm_telemetry_fragment;
        }
    }
#endif
    format_last_infer_telemetry_json(tls_telemetry_json, populated, status, backend, reason,
                                     ai_fragment);
    return tls_telemetry_json.c_str();
}

extern "C" const char *short_runtime_infer_bridge_request_json(void) {
    thread_local std::string tls_bridge_request_json;
    LazyBridgeRequestState req;
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        req = lazy_bridge_request;
    }
    tls_bridge_request_json = format_infer_bridge_request_json(req);
    return tls_bridge_request_json.c_str();
}

extern "C" const char *short_runtime_observability_json(void) {
    thread_local std::string tls_observability_json;
    int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    std::string backend;
    std::string reason;
    LazyBridgeRequestState req;
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        status = last_infer_status;
        backend = last_infer_backend;
        reason = last_infer_reason;
        req = lazy_bridge_request;
    }
    const int model_count = counters.models.load(std::memory_order_acquire);
    const int tensor_count = counters.tensors.load(std::memory_order_acquire);
    const int contract_count = counters.contracts.load(std::memory_order_acquire);
    const int measurement_count = counters.measurements.load(std::memory_order_acquire);
    const int infer_calls = counters.infer_calls.load(std::memory_order_acquire);
    const int infer_success = counters.infer_success.load(std::memory_order_acquire);
    const int infer_not_executed = counters.infer_not_executed.load(std::memory_order_acquire);
    const int infer_backend_unavailable =
        counters.infer_backend_unavailable.load(std::memory_order_acquire);
    const int infer_invalid_input = counters.infer_invalid_input.load(std::memory_order_acquire);
    const std::string bridge_json = format_infer_bridge_request_json(req);

    std::ostringstream out;
    out << "{\"schema\":\"shorthand.runtime.observability.v1\"" << ",\"models\":" << model_count
        << ",\"tensors\":" << tensor_count << ",\"contracts\":" << contract_count
        << ",\"measurements\":" << measurement_count << ",\"infer_calls\":" << infer_calls
        << ",\"infer_success\":" << infer_success
        << ",\"infer_not_executed\":" << infer_not_executed
        << ",\"infer_backend_unavailable\":" << infer_backend_unavailable
        << ",\"infer_invalid_input\":" << infer_invalid_input << ",\"last_status\":\""
        << shorthand::util::jsonEscape(status_name(status)) << "\"" << ",\"last_backend\":\""
        << shorthand::util::jsonEscape(backend) << "\"" << ",\"last_reason\":\""
        << shorthand::util::jsonEscape(reason) << "\""
        << ",\"energy_execution_plan\":" << build_active_energy_plan_json()
        << ",\"infer_bridge_request\":" << bridge_json << "}";
    tls_observability_json = out.str();
    return tls_observability_json.c_str();
}

extern "C" const char *short_runtime_prometheus_metrics(void) {
    thread_local std::string tls_prometheus_metrics;
    int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    std::string backend;
    std::string reason;
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        status = last_infer_status;
        backend = last_infer_backend;
        reason = last_infer_reason;
    }
    const int model_count = counters.models.load(std::memory_order_acquire);
    const int tensor_count = counters.tensors.load(std::memory_order_acquire);
    const int contract_count = counters.contracts.load(std::memory_order_acquire);
    const int measurement_count = counters.measurements.load(std::memory_order_acquire);
    const int infer_calls = counters.infer_calls.load(std::memory_order_acquire);
    const int infer_success = counters.infer_success.load(std::memory_order_acquire);
    const int infer_not_executed = counters.infer_not_executed.load(std::memory_order_acquire);
    const int infer_backend_unavailable =
        counters.infer_backend_unavailable.load(std::memory_order_acquire);
    const int infer_invalid_input = counters.infer_invalid_input.load(std::memory_order_acquire);

    std::ostringstream out;
    out << "# HELP shorthand_runtime_models Registered model count\n";
    out << "# TYPE shorthand_runtime_models gauge\n";
    out << "shorthand_runtime_models " << model_count << "\n";
    out << "# HELP shorthand_runtime_tensors Registered tensor count\n";
    out << "# TYPE shorthand_runtime_tensors gauge\n";
    out << "shorthand_runtime_tensors " << tensor_count << "\n";
    out << "# HELP shorthand_runtime_contracts Registered GreenAI contract count\n";
    out << "# TYPE shorthand_runtime_contracts gauge\n";
    out << "shorthand_runtime_contracts " << contract_count << "\n";
    out << "# HELP shorthand_runtime_measurements Recorded GreenAI measurement count\n";
    out << "# TYPE shorthand_runtime_measurements gauge\n";
    out << "shorthand_runtime_measurements " << measurement_count << "\n";
    out << "# HELP shorthand_runtime_infer_total Total infer calls observed by the runtime hook\n";
    out << "# TYPE shorthand_runtime_infer_total counter\n";
    out << "shorthand_runtime_infer_total " << infer_calls << "\n";
    out << "shorthand_runtime_infer_success_total " << infer_success << "\n";
    out << "shorthand_runtime_infer_not_executed_total " << infer_not_executed << "\n";
    out << "shorthand_runtime_infer_backend_unavailable_total " << infer_backend_unavailable
        << "\n";
    out << "shorthand_runtime_infer_invalid_input_total " << infer_invalid_input << "\n";
    out << "# HELP shorthand_runtime_last_infer_info Last infer status labels; value is always 1\n";
    out << "# TYPE shorthand_runtime_last_infer_info gauge\n";
    out << "shorthand_runtime_last_infer_info{status=\""
        << prometheus_label_escape(status_name(status)) << "\",backend=\""
        << prometheus_label_escape(backend) << "\",reason=\"" << prometheus_label_escape(reason)
        << "\"} 1\n";
    tls_prometheus_metrics = out.str();
    return tls_prometheus_metrics.c_str();
}

extern "C" const char *short_runtime_otlp_spans_json(void) {
    thread_local std::string tls_otlp_spans_json;
    bool populated = false;
    int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    std::string backend;
    std::string reason;
    std::string ai_fragment;
    LazyBridgeRequestState req;
    {
        std::lock_guard<std::mutex> guard(telemetry_mutex);
        populated = last_infer_telemetry_populated;
        status = last_infer_status;
        backend = last_infer_backend;
        reason = last_infer_reason;
        ai_fragment = last_infer_ai_telemetry_fragment;
        req = lazy_bridge_request;
    }
    const int model_count = counters.models.load(std::memory_order_acquire);
    const int tensor_count = counters.tensors.load(std::memory_order_acquire);
    const int contract_count = counters.contracts.load(std::memory_order_acquire);
    const int measurement_count = counters.measurements.load(std::memory_order_acquire);
    const int infer_calls = counters.infer_calls.load(std::memory_order_acquire);
    const int infer_success = counters.infer_success.load(std::memory_order_acquire);
    const int infer_not_executed = counters.infer_not_executed.load(std::memory_order_acquire);
    const int infer_backend_unavailable =
        counters.infer_backend_unavailable.load(std::memory_order_acquire);
    const int infer_invalid_input = counters.infer_invalid_input.load(std::memory_order_acquire);
    std::string telemetry_json;
    format_last_infer_telemetry_json(telemetry_json, populated, status, backend, reason,
                                     ai_fragment);
    const std::string bridge_json = format_infer_bridge_request_json(req);

    std::ostringstream out;
    out << "{\"schema\":\"shorthand.runtime.otlp_spans.v1\""
        << ",\"resource\":{\"service.name\":\"shorthand-runtime\"}"
        << ",\"spans\":[{\"name\":\"short_ai_infer\"" << ",\"kind\":\"INTERNAL\""
        << ",\"status\":\"" << shorthand::util::jsonEscape(status_name(status)) << "\""
        << ",\"attributes\":{" << "\"runtime.models\":" << model_count
        << ",\"runtime.tensors\":" << tensor_count << ",\"runtime.contracts\":" << contract_count
        << ",\"runtime.measurements\":" << measurement_count
        << ",\"runtime.infer.calls\":" << infer_calls
        << ",\"runtime.infer.success\":" << infer_success
        << ",\"runtime.infer.not_executed\":" << infer_not_executed
        << ",\"runtime.infer.backend_unavailable\":" << infer_backend_unavailable
        << ",\"runtime.infer.invalid_input\":" << infer_invalid_input
        << ",\"runtime.last_backend\":\"" << shorthand::util::jsonEscape(backend) << "\""
        << ",\"runtime.last_reason\":\"" << shorthand::util::jsonEscape(reason) << "\"}"
        << ",\"last_infer_telemetry\":" << telemetry_json
        << ",\"infer_bridge_request\":" << bridge_json << "}]}";
    tls_otlp_spans_json = out.str();
    return tls_otlp_spans_json.c_str();
}

extern "C" int short_ai_register_model(const char *name,
                                        const char *format,
                                        const char *path,
                                        const char *task,
                                        const char *precision,
                                        const char *input_shape,
                                        const char *output_shape,
                                        const char *backend_preference) {
    SHORTHAND_PHASE_SCOPE(registration);
    if (blank(name)) {
        log_status("model", SHORTHAND_RUNTIME_INVALID_ARGUMENT, "reason=missing_name");
        return SHORTHAND_RUNTIME_INVALID_ARGUMENT;
    }

    ModelRecord record{s(name), s(format), s(path), s(task), s(precision), s(input_shape), s(output_shape), s(backend_preference)};
    {
        std::unique_lock<std::shared_mutex> reg_lock(registry_mutex);
        const auto existing = models.find(record.name);
        if (existing != models.end() && existing->second == record)
            return SHORTHAND_RUNTIME_OK;
        ++registry_epoch;
        models[record.name] = record;
        counters.models.store(static_cast<int>(models.size()), std::memory_order_release);
#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
        invalidate_bridge_registration();
#else
        invalidate_prepared_handles();
#endif
    }
    std::fprintf(stderr,
                 "[shorthand-runtime] model name=%s format=%s path=%s task=%s precision=%s input_shape=%s output_shape=%s backend_preference=%s status=registered\n",
                 record.name.c_str(), record.format.c_str(), record.path.c_str(), record.task.c_str(), record.precision.c_str(), record.input_shape.c_str(), record.output_shape.c_str(), record.backend_preference.c_str());
    return SHORTHAND_RUNTIME_OK;
}

extern "C" int short_ai_register_tensor(const char *name,
                                         const char *element_type,
                                         const char *shape,
                                         const char *rank,
                                         const char *total_elements) {
    SHORTHAND_PHASE_SCOPE(registration);
    if (blank(name)) {
        log_status("tensor", SHORTHAND_RUNTIME_INVALID_ARGUMENT, "reason=missing_name");
        return SHORTHAND_RUNTIME_INVALID_ARGUMENT;
    }

    TensorRecord record{s(name), s(element_type), s(shape), s(rank), s(total_elements)};
    {
        std::unique_lock<std::shared_mutex> reg_lock(registry_mutex);
        const auto existing = tensors.find(record.name);
        if (existing != tensors.end() && existing->second == record)
            return SHORTHAND_RUNTIME_OK;
        ++registry_epoch;
        tensors[record.name] = record;
        counters.tensors.store(static_cast<int>(tensors.size()), std::memory_order_release);
#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
        invalidate_bridge_registration();
#else
        invalidate_prepared_handles();
#endif
    }
    std::fprintf(stderr,
                 "[shorthand-runtime] tensor name=%s element_type=%s shape=%s rank=%s total_elements=%s status=registered\n",
                 record.name.c_str(), record.element_type.c_str(), record.shape.c_str(), record.rank.c_str(), record.total_elements.c_str());
    return SHORTHAND_RUNTIME_OK;
}

extern "C" int short_greenai_register_contract(const char *name,
                                                const char *functional_unit,
                                                const char *success_criteria,
                                                const char *boundary,
                                                const char *measurement_quality,
                                                const char *data_quality,
                                                const char *carbon_factor,
                                                const char *claims_mode) {
    if (blank(name)) {
        log_status("greenai_contract", SHORTHAND_RUNTIME_INVALID_ARGUMENT, "reason=missing_name");
        return SHORTHAND_RUNTIME_INVALID_ARGUMENT;
    }

    ContractRecord record{s(name),
                          s(functional_unit),
                          s(success_criteria),
                          s(boundary),
                          s(measurement_quality),
                          s(data_quality),
                          s(carbon_factor),
                          s(claims_mode),
                          {},
                          {},
                          "ECO",
                          0.0,
                          0.0,
                          0.0,
                          false,
                          false};
    if (!record.carbon_factor.empty()) {
        double parsed_cf = 0.0;
        if (parse_nonnegative_double(record.carbon_factor, parsed_cf)) {
            record.carbon_factor_gco2e_per_kwh = parsed_cf;
        }
    }
    if (!parse_contract_claims_directives(record.claims_mode, record)) {
        log_status("greenai_contract", SHORTHAND_RUNTIME_INVALID_ARGUMENT,
                   "reason=invalid_contract_budget_or_policy");
        return SHORTHAND_RUNTIME_INVALID_ARGUMENT;
    }
    {
        std::unique_lock<std::shared_mutex> reg_lock(registry_mutex);
        contracts[record.name] = record;
        counters.contracts.store(static_cast<int>(contracts.size()), std::memory_order_release);
        active_energy_plan.bound = true;
        active_energy_plan.contract_name = record.name;
        active_energy_plan.policy = record.policy;
        active_energy_plan.quality_guardrail = record.quality_guardrail;
        active_energy_plan.energy_budget_j = record.energy_budget_j;
        active_energy_plan.carbon_budget_gco2e = record.carbon_budget_gco2e;
        active_energy_plan.carbon_factor_gco2e_per_kwh = record.carbon_factor_gco2e_per_kwh;
        active_energy_plan.has_energy_budget = record.has_energy_budget;
        active_energy_plan.has_carbon_budget = record.has_carbon_budget;
        active_energy_plan.selected_backend = "cpu_fp32_baseline";
        active_energy_plan.comparative_energy_claim = false;
        active_energy_plan.fallback_reason = "physical_energy_telemetry_unavailable_or_unqualified";
    }
    std::fprintf(
        stderr,
        "[shorthand-runtime] greenai_contract name=%s functional_unit=%s success_criteria=%s "
        "boundary=%s measurement_quality=%s data_quality=%s carbon_factor=%s claims_mode=%s "
        "policy=%s energy_budget_j=%s carbon_budget_gco2e=%s status=registered\n",
        record.name.c_str(), record.functional_unit.c_str(), record.success_criteria.c_str(),
        record.boundary.c_str(), record.measurement_quality.c_str(), record.data_quality.c_str(),
        record.carbon_factor.c_str(), record.claims_mode.c_str(), record.policy.c_str(),
        format_runtime_double(record.energy_budget_j).c_str(),
        format_runtime_double(record.carbon_budget_gco2e).c_str());
    return SHORTHAND_RUNTIME_OK;
}

extern "C" int short_greenai_record_measurement(const char *workload,
                                                 const char *backend,
                                                 const char *inferences,
                                                 const char *watts,
                                                 const char *seconds) {
    if (blank(workload)) {
        log_status("greenai_measure", SHORTHAND_RUNTIME_INVALID_ARGUMENT, "reason=missing_workload");
        return SHORTHAND_RUNTIME_INVALID_ARGUMENT;
    }

    MeasurementRecord record{s(workload), s(backend), s(inferences), s(watts), s(seconds)};
    {
        std::unique_lock<std::shared_mutex> reg_lock(registry_mutex);
        measurements.push_back(record);
        counters.measurements.store(static_cast<int>(measurements.size()),
                                    std::memory_order_release);
    }
    std::fprintf(stderr,
                 "[shorthand-runtime] greenai_measure workload=%s backend=%s inferences=%s watts=%s seconds=%s status=recorded\n",
                 record.workload.c_str(), record.backend.c_str(), record.inferences.c_str(), record.watts.c_str(), record.seconds.c_str());
    return SHORTHAND_RUNTIME_OK;
}

extern "C" int short_ai_infer(const char *model_name,
                               const char *input_name,
                               const char *output_name) {
    if (blank(model_name) || blank(input_name) || blank(output_name)) {
        const int status = SHORTHAND_RUNTIME_INVALID_ARGUMENT;
        set_last_infer(status, "none", "missing_model_input_or_output");
        log_status("infer", status, "reason=missing_model_input_or_output");
        return status;
    }

    const std::string model_key = s(model_name);
    const std::string input_key = s(input_name);
    const std::string output_key = s(output_name);

    ModelRecord model_copy;
    TensorRecord input_copy;
    TensorRecord output_copy;
    {
        std::shared_lock<std::shared_mutex> reg_lock(registry_mutex);
        auto model_it = models.find(model_key);
        if (model_it == models.end()) {
            reg_lock.unlock();
            const int status = SHORTHAND_RUNTIME_MODEL_NOT_FOUND;
            set_last_infer(status, "none", "model_not_registered");
            log_status("infer", status, "model=" + model_key + " reason=model_not_registered");
            return status;
        }

        auto input_it = tensors.find(input_key);
        if (input_it == tensors.end()) {
            reg_lock.unlock();
            const int status = SHORTHAND_RUNTIME_TENSOR_NOT_FOUND;
            set_last_infer(status, "none", "input_tensor_not_registered");
            log_status("infer", status,
                       "model=" + model_key + " input=" + input_key +
                           " reason=input_tensor_not_registered");
            return status;
        }

        auto output_it = tensors.find(output_key);
        if (output_it == tensors.end()) {
            reg_lock.unlock();
            const int status = SHORTHAND_RUNTIME_OUTPUT_TENSOR_NOT_FOUND;
            set_last_infer(status, "none", "output_tensor_not_registered");
            log_status("infer", status,
                       "model=" + model_key + " output=" + output_key +
                           " reason=output_tensor_not_registered");
            return status;
        }

        model_copy = model_it->second;
        input_copy = input_it->second;
        output_copy = output_it->second;
    }

    if (!shape_is_valid(input_copy.shape) || !shape_is_valid(output_copy.shape)) {
        const int status = SHORTHAND_RUNTIME_INVALID_INPUT;
        set_last_infer(status, "none", "registered_tensor_shape_invalid");
        std::fprintf(stderr,
                     "[shorthand-runtime] infer model=%s input=%s output=%s status=invalid_input reason=registered_tensor_shape_invalid\n",
                     model_key.c_str(), input_key.c_str(), output_key.c_str());
        return status;
    }

    const int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    const std::string backend =
        model_copy.backend_preference.empty() ? "fallback" : model_copy.backend_preference;
    const std::string reason = "ai_runtime_execution_bridge_pending";
    record_compiled_infer_telemetry(status, backend, reason, model_copy, input_copy, output_copy,
                                    "input_buffer_required_for_ai_runtime_execution");
    std::fprintf(stderr,
                 "[shorthand-runtime] infer model=%s input=%s output=%s status=not_executed backend_preference=%s reason=%s bridge_request=created\n",
                 model_key.c_str(), input_key.c_str(), output_key.c_str(), backend.c_str(), reason.c_str());
    return status;
}

extern "C" int short_ai_infer_f32(const char *model_name,
                                  const char *input_name,
                                  const float *input_values,
                                  int input_count,
                                  const char *output_name,
                                  float *output_values,
                                  int output_capacity,
                                  int *output_count) {
    SHORTHAND_PHASE_SCOPE(bridge_validation);
    if (output_count) *output_count = 0;

    if (blank(model_name) || blank(input_name) || blank(output_name) ||
        input_values == nullptr || output_values == nullptr || output_count == nullptr ||
        input_count <= 0 || output_capacity <= 0) {
        const int status = SHORTHAND_RUNTIME_INVALID_ARGUMENT;
        set_last_infer(status, "none", "missing_or_invalid_typed_buffer_arguments");
        log_status("infer_f32", status, "reason=missing_or_invalid_typed_buffer_arguments");
        return status;
    }

    const std::string model_key = s(model_name);
    const std::string input_key = s(input_name);
    const std::string output_key = s(output_name);

    ModelRecord model_copy;
    TensorRecord input_copy;
    TensorRecord output_copy;
    [[maybe_unused]] std::uint64_t snapshot_epoch = 0;
    {
        std::shared_lock<std::shared_mutex> reg_lock(registry_mutex);
        auto model_it = models.find(model_key);
        if (model_it == models.end()) {
            reg_lock.unlock();
            const int status = SHORTHAND_RUNTIME_MODEL_NOT_FOUND;
            set_last_infer(status, "none", "model_not_registered");
            log_status("infer_f32", status, "model=" + model_key + " reason=model_not_registered");
            return status;
        }

        auto input_it = tensors.find(input_key);
        if (input_it == tensors.end()) {
            reg_lock.unlock();
            const int status = SHORTHAND_RUNTIME_TENSOR_NOT_FOUND;
            set_last_infer(status, "none", "input_tensor_not_registered");
            log_status("infer_f32", status,
                       "model=" + model_key + " input=" + input_key +
                           " reason=input_tensor_not_registered");
            return status;
        }

        auto output_it = tensors.find(output_key);
        if (output_it == tensors.end()) {
            reg_lock.unlock();
            const int status = SHORTHAND_RUNTIME_OUTPUT_TENSOR_NOT_FOUND;
            set_last_infer(status, "none", "output_tensor_not_registered");
            log_status("infer_f32", status,
                       "model=" + model_key + " output=" + output_key +
                           " reason=output_tensor_not_registered");
            return status;
        }

        model_copy = model_it->second;
        input_copy = input_it->second;
        output_copy = output_it->second;
        snapshot_epoch = registry_epoch;
    }

    const long long expected_input = declared_element_count(input_copy);
    const long long expected_output = declared_element_count(output_copy);
    if (expected_input <= 0 || expected_output <= 0 ||
        input_count != expected_input || output_capacity < expected_output) {
        const int status = SHORTHAND_RUNTIME_INVALID_INPUT;
        set_last_infer(status, "none", "typed_buffer_shape_or_capacity_mismatch");
        std::fprintf(stderr,
                     "[shorthand-runtime] infer_f32 model=%s input=%s output=%s status=invalid_input reason=typed_buffer_shape_or_capacity_mismatch input_count=%d expected_input=%lld output_capacity=%d expected_output=%lld\n",
                     model_key.c_str(), input_key.c_str(), output_key.c_str(), input_count, expected_input, output_capacity, expected_output);
        return status;
    }

#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
    return execute_typed_buffer_through_ai_runtime(
        model_copy, input_copy, output_copy, snapshot_epoch, input_values, input_count,
        output_values, output_capacity, output_count, expected_input, expected_output);
#else
    const int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    const std::string backend =
        model_copy.backend_preference.empty() ? "fallback" : model_copy.backend_preference;
    const std::string reason = "ai_runtime_typed_buffer_bridge_pending";
    *output_count = 0;
    record_typed_buffer_infer_telemetry(status, backend, reason, {}, model_copy, input_copy,
                                        output_copy, input_count, output_capacity, expected_input,
                                        expected_output, *output_count);
    std::fprintf(stderr,
                 "[shorthand-runtime] infer_f32 model=%s input=%s output=%s status=not_executed backend_preference=%s reason=%s typed_buffer_bridge=created\n",
                 model_key.c_str(), input_key.c_str(), output_key.c_str(), backend.c_str(), reason.c_str());
    return status;
#endif
}

extern "C" int short_ai_prepare_handle(const char *model_name, const char *input_name,
                                       const char *output_name, void **out_handle) {
    SHORTHAND_PHASE_SCOPE(registration);
    if (out_handle)
        *out_handle = nullptr;
    if (blank(model_name) || blank(input_name) || blank(output_name) || out_handle == nullptr) {
        log_status("prepare_handle", SHORTHAND_RUNTIME_INVALID_ARGUMENT,
                   "reason=missing_arguments");
        return SHORTHAND_RUNTIME_INVALID_ARGUMENT;
    }

    const std::string model_key = s(model_name);
    const std::string input_key = s(input_name);
    const std::string output_key = s(output_name);

    ModelRecord model_copy;
    TensorRecord input_copy;
    TensorRecord output_copy;
    {
        std::shared_lock<std::shared_mutex> reg_lock(registry_mutex);
        auto model_it = models.find(model_key);
        if (model_it == models.end()) {
            reg_lock.unlock();
            log_status("prepare_handle", SHORTHAND_RUNTIME_MODEL_NOT_FOUND,
                       "model=" + model_key + " reason=model_not_registered");
            return SHORTHAND_RUNTIME_MODEL_NOT_FOUND;
        }
        auto input_it = tensors.find(input_key);
        if (input_it == tensors.end()) {
            reg_lock.unlock();
            log_status("prepare_handle", SHORTHAND_RUNTIME_TENSOR_NOT_FOUND,
                       "input=" + input_key + " reason=input_tensor_not_registered");
            return SHORTHAND_RUNTIME_TENSOR_NOT_FOUND;
        }
        auto output_it = tensors.find(output_key);
        if (output_it == tensors.end()) {
            reg_lock.unlock();
            log_status("prepare_handle", SHORTHAND_RUNTIME_OUTPUT_TENSOR_NOT_FOUND,
                       "output=" + output_key + " reason=output_tensor_not_registered");
            return SHORTHAND_RUNTIME_OUTPUT_TENSOR_NOT_FOUND;
        }
        model_copy = model_it->second;
        input_copy = input_it->second;
        output_copy = output_it->second;
    }

    const long long expected_input = declared_element_count(input_copy);
    const long long expected_output = declared_element_count(output_copy);
    if (expected_input <= 0 || expected_output <= 0) {
        log_status("prepare_handle", SHORTHAND_RUNTIME_INVALID_INPUT,
                   "reason=registered_tensor_shape_invalid");
        return SHORTHAND_RUNTIME_INVALID_INPUT;
    }

    // Reuse an existing active handle for the exact same (model, input, output) binding.
    {
        std::lock_guard<std::mutex> hguard(handle_mutex);
        for (std::size_t i = 0; i < prepared_handles.size(); ++i) {
            if (!prepared_handles[i])
                continue;
            const auto &existing = *prepared_handles[i];
            if (existing.active && existing.model == model_copy && existing.input == input_copy &&
                existing.output == output_copy) {
                *out_handle = encode_handle(i, existing.generation);
                return SHORTHAND_RUNTIME_OK;
            }
        }
    }

    auto slot = std::make_shared<PreparedHandleSlot>();
    slot->active = true;
    slot->model = std::move(model_copy);
    slot->input = std::move(input_copy);
    slot->output = std::move(output_copy);
    slot->expected_input = expected_input;
    slot->expected_output = expected_output;
    slot->requested_backend =
        slot->model.backend_preference.empty() ? "fallback" : slot->model.backend_preference;
    slot->infer_log_enabled = infer_logging_enabled();
#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
    slot->model_spec = shorthand::runtime_bridge::buildModelSpec(bridge_model_input(slot->model),
                                                                 bridge_tensor_input(slot->input),
                                                                 bridge_tensor_input(slot->output));
    slot->model_input_elements = shorthand::ai::productOfShape(slot->model_spec.input.shape);
    slot->bridge_ready_static =
        !slot->model_spec.name.empty() && !slot->model_spec.path.empty() &&
        slot->model_spec.format != shorthand::ai::ModelFormat::Unknown &&
        slot->model_spec.input.element_type == shorthand::ai::ElementType::Float32 &&
        slot->model_spec.output.element_type == shorthand::ai::ElementType::Float32 &&
        shorthand::ai::validateShape(slot->model_spec.input.shape) &&
        shorthand::ai::validateShape(slot->model_spec.output.shape) &&
        slot->model_input_elements > 0;
    std::shared_ptr<shorthand::ai::AIRuntime> runtime;
    {
        std::lock_guard<std::mutex> guard(cache_mutex);
        if (!bridge_runtime)
            bridge_runtime = std::make_shared<shorthand::ai::AIRuntime>();
        runtime = bridge_runtime;
    }
    runtime->refreshPolicyFromEnvironment();
    slot->cached_backend.reserve(32);
    slot->cached_reason.reserve(64);
#endif
    {
        std::lock_guard<std::mutex> hguard(handle_mutex);
        for (std::size_t i = 0; i < prepared_handles.size(); ++i) {
            if (!prepared_handles[i])
                continue;
            const auto &existing = *prepared_handles[i];
            if (existing.active && existing.model == slot->model && existing.input == slot->input &&
                existing.output == slot->output) {
                *out_handle = encode_handle(i, existing.generation);
                return SHORTHAND_RUNTIME_OK;
            }
        }
        const std::uint32_t generation = handle_generation_counter;
        slot->generation = generation;
        const std::size_t index = prepared_handles.size();
        prepared_handles.push_back(std::move(slot));
        *out_handle = encode_handle(index, generation);
    }
    return SHORTHAND_RUNTIME_OK;
}

extern "C" int short_ai_infer_f32_handle(void *handle, const float *input_values, int input_count,
                                         float *output_values, int output_capacity,
                                         int *output_count) {
    SHORTHAND_PHASE_SCOPE(bridge_validation);
    if (output_count)
        *output_count = 0;

    if (handle == nullptr || input_values == nullptr || output_values == nullptr ||
        output_count == nullptr || input_count <= 0 || output_capacity <= 0) {
        const int status = SHORTHAND_RUNTIME_INVALID_ARGUMENT;
        set_last_infer_fast(status, "none", "missing_or_invalid_typed_buffer_arguments");
        return status;
    }

    std::size_t handle_index = 0;
    std::shared_ptr<PreparedHandleSlot> slot = resolve_handle(handle, handle_index);
    if (!slot) {
        const int status = SHORTHAND_RUNTIME_INVALID_ARGUMENT;
        set_last_infer_fast(status, "none", "invalid_or_stale_inference_handle");
        return status;
    }

    if (input_count != slot->expected_input || output_capacity < slot->expected_output) {
        const int status = SHORTHAND_RUNTIME_INVALID_INPUT;
        set_last_infer_fast(status, "none", "typed_buffer_shape_or_capacity_mismatch");
        return status;
    }

#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
    SHORTHAND_PHASE_NEXT(descriptor_input);
    const bool request_ready =
        slot->bridge_ready_static && input_values != nullptr && input_count > 0 &&
        static_cast<std::size_t>(input_count) == slot->model_input_elements &&
        output_capacity > 0 &&
        static_cast<std::size_t>(output_capacity) >= slot->model_spec.output.element_count;
    if (!request_ready) {
        const int status = SHORTHAND_RUNTIME_INVALID_INPUT;
        const char *reason = "ai_runtime_adapter_request_not_execution_ready";
        set_last_infer_fast(status, slot->requested_backend.c_str(), reason);
        *output_count = 0;
        record_lazy_handle_bridge_request(handle_index, slot->generation,
                                          slot->requested_backend.c_str(), status, reason,
                                          input_count, output_capacity, 0);
        if (slot->infer_log_enabled)
            std::fprintf(
                stderr,
                "[shorthand-runtime] infer_f32_handle model=%s input=%s output=%s "
                "status=invalid_input backend_preference=%s reason=%s ai_runtime_bridge=rejected\n",
                slot->model.name.c_str(), slot->input.name.c_str(), slot->output.name.c_str(),
                slot->requested_backend.c_str(), reason);
        return status;
    }

    const auto scratch_count = static_cast<std::size_t>(slot->expected_output);
    const auto in_begin = reinterpret_cast<std::uintptr_t>(input_values);
    const auto in_end = in_begin + static_cast<std::size_t>(input_count) * sizeof(float);
    const auto out_begin = reinterpret_cast<std::uintptr_t>(output_values);
    const auto out_end = out_begin + scratch_count * sizeof(float);
    const bool aliased = (out_begin < in_end) && (in_begin < out_end);

    thread_local std::vector<float> tls_output_scratch;
    std::vector<float> local_output_scratch;
    float *target_buffer = output_values;
    if (aliased) {
        auto &output_scratch = scratch_count <= 65536 ? tls_output_scratch : local_output_scratch;
        if (output_scratch.size() < scratch_count)
            output_scratch.resize(scratch_count);
        target_buffer = output_scratch.data();
    }

    if (auto prepared = slot->prepared_cache.preparedSession()) {
        const char *fast_reason = "executed";
        const auto fast_status =
            prepared->runIntoFast(input_values, static_cast<std::size_t>(input_count),
                                  target_buffer, scratch_count, &fast_reason);
        if (fast_status != shorthand::ai::InferenceStatus::BackendUnavailable) {
            SHORTHAND_PHASE_NEXT(bridge_output);
            int status = shorthand::runtime_bridge::runtimeStatusFromInferenceStatus(fast_status);
            *output_count = 0;
            if (status == SHORTHAND_RUNTIME_OK) {
                if (aliased) {
                    std::memcpy(output_values, target_buffer, scratch_count * sizeof(float));
                }
                *output_count = static_cast<int>(scratch_count);
            }
            SHORTHAND_PHASE_NEXT(bridge_telemetry_log);
            char backend_buf[64];
            {
                std::lock_guard<std::mutex> sguard(slot->slot_mutex);
                const char *src =
                    slot->cached_backend.empty() ? "onnxruntime_cpu" : slot->cached_backend.c_str();
                const std::size_t n =
                    std::min<std::size_t>(std::strlen(src), sizeof(backend_buf) - 1);
                std::memcpy(backend_buf, src, n);
                backend_buf[n] = '\0';
            }
            const char *backend_cstr = backend_buf;
            const char *reason_cstr = fast_reason ? fast_reason : "executed";
            set_last_infer_fast(status, backend_cstr, reason_cstr);
            record_lazy_handle_bridge_request(handle_index, slot->generation, backend_cstr, status,
                                              reason_cstr, input_count, output_capacity,
                                              *output_count);
            if (slot->infer_log_enabled)
                std::fprintf(
                    stderr,
                    "[shorthand-runtime] infer_f32_handle model=%s input=%s output=%s status=%s "
                    "backend=%s reason=%s ai_runtime_bridge=attempted output_count=%d\n",
                    slot->model.name.c_str(), slot->input.name.c_str(), slot->output.name.c_str(),
                    status_name(status).c_str(), backend_cstr, reason_cstr, *output_count);
            return status;
        }
    }

    shorthand::ai::TensorBuffer input_buffer;
    input_buffer.spec = slot->model_spec.input;
    struct InputBorrow {
        shorthand::ai::TensorBuffer &buffer;
        ~InputBorrow() { buffer.clearExternalF32(); }
    } borrow{input_buffer};
    input_buffer.bindExternalF32(input_values, static_cast<std::size_t>(input_count));

    std::shared_ptr<shorthand::ai::AIRuntime> runtime;
    {
        std::lock_guard<std::mutex> cache_lock(cache_mutex);
        if (!bridge_runtime)
            bridge_runtime = std::make_shared<shorthand::ai::AIRuntime>();
        runtime = bridge_runtime;
    }

    auto result = runtime->inferCachedInto(slot->model_spec, input_buffer, slot->prepared_cache,
                                           target_buffer, scratch_count);
    if (slot->prepared_cache.preparedSession() != nullptr)
        ensure_bridge_exit_cleanup_registered();
    SHORTHAND_PHASE_NEXT(bridge_output);
    int status = shorthand::runtime_bridge::runtimeStatusFromInferenceStatus(result.status);
    std::string backend_copy = result.backend_name.empty()
                                   ? shorthand::ai::backendKindToString(result.backend)
                                   : result.backend_name;
    std::string reason_copy = result.reason.empty()
                                  ? shorthand::ai::inferenceStatusToString(result.status)
                                  : result.reason;

    *output_count = 0;
    if (status == SHORTHAND_RUNTIME_OK) {
        if (result.output_elements != scratch_count ||
            result.output_elements > static_cast<std::size_t>(output_capacity)) {
            status = SHORTHAND_RUNTIME_RUNTIME_ERROR;
            reason_copy = "ai_runtime_output_exceeds_registered_capacity";
        } else {
            if (aliased) {
                std::memcpy(output_values, target_buffer, result.output_elements * sizeof(float));
            }
            *output_count = static_cast<int>(result.output_elements);
        }
    }

    SHORTHAND_PHASE_NEXT(bridge_telemetry_log);
    std::string warm_fragment;
    if (status == SHORTHAND_RUNTIME_OK && !result.telemetry_json_fragment.empty()) {
        warm_fragment = result.telemetry_json_fragment;
        auto replace_first = [&](const std::string &from, const std::string &to) {
            const std::size_t pos = warm_fragment.find(from);
            if (pos != std::string::npos)
                warm_fragment.replace(pos, from.size(), to);
        };
        replace_first("\"hit\":false", "\"hit\":true");
        replace_first("\"route_cache_hit\":false", "\"route_cache_hit\":true");
    }
    {
        std::lock_guard<std::mutex> sguard(slot->slot_mutex);
        if (slot->cached_backend != backend_copy)
            slot->cached_backend = backend_copy;
        if (slot->cached_reason != reason_copy)
            slot->cached_reason = reason_copy;
        if (!warm_fragment.empty())
            slot->cached_warm_telemetry_fragment = std::move(warm_fragment);
    }
    record_handle_infer_telemetry(status, backend_copy.c_str(), reason_copy.c_str(),
                                  std::move(result.telemetry_json_fragment), handle_index,
                                  slot->generation, input_count, output_capacity, *output_count);
    if (slot->infer_log_enabled)
        std::fprintf(stderr,
                     "[shorthand-runtime] infer_f32_handle model=%s input=%s output=%s status=%s "
                     "backend=%s reason=%s ai_runtime_bridge=attempted output_count=%d\n",
                     slot->model.name.c_str(), slot->input.name.c_str(), slot->output.name.c_str(),
                     status_name(status).c_str(), backend_copy.c_str(), reason_copy.c_str(),
                     *output_count);
    return status;
#else
    const int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    const char *backend_cstr = slot->requested_backend.c_str();
    const char *reason_cstr = "ai_runtime_typed_buffer_bridge_pending";
    set_last_infer_fast(status, backend_cstr, reason_cstr);
    *output_count = 0;
    record_lazy_handle_bridge_request(handle_index, slot->generation, backend_cstr, status,
                                      reason_cstr, input_count, output_capacity, 0);
    if (slot->infer_log_enabled)
        std::fprintf(
            stderr,
            "[shorthand-runtime] infer_f32_handle model=%s input=%s output=%s status=not_executed "
            "backend_preference=%s reason=%s typed_buffer_bridge=created\n",
            slot->model.name.c_str(), slot->input.name.c_str(), slot->output.name.c_str(),
            backend_cstr, reason_cstr);
    return status;
#endif
}

extern "C" int short_ai_infer_legacy(const char *model_path,
                                      const char *shape_csv,
                                      const char *input_csv) {
    if (blank(model_path) || blank(shape_csv) || blank(input_csv)) {
        const int status = SHORTHAND_RUNTIME_INVALID_ARGUMENT;
        set_last_infer(status, "none", "missing_model_shape_or_input");
        log_status("infer_legacy", status, "reason=missing_model_shape_or_input");
        return status;
    }

    const int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    set_last_infer(status, "legacy", "legacy_runtime_bridge_pending");
    std::fprintf(stderr,
                 "[shorthand-runtime] infer_legacy model_path=%s shape=%s input=%s status=not_executed reason=legacy_runtime_bridge_pending\n",
                 safe(model_path), safe(shape_csv), safe(input_csv));
    return status;
}

extern "C" int shorthand_ai_infer_typed(const char *model_name, int input_count,
                                        const char *const *input_names,
                                        const void *const *input_buffers,
                                        const int *input_element_counts, int output_count,
                                        const char *const *output_names,
                                        void *const *output_buffers, const int *output_capacities,
                                        int *output_element_counts) {
    SHORTHAND_PHASE_SCOPE(bridge_validation);
    if (output_element_counts && output_count > 0) {
        for (int i = 0; i < output_count; ++i)
            output_element_counts[i] = 0;
    }

    if (blank(model_name) || input_count <= 0 || output_count <= 0 || !input_names ||
        !input_buffers || !input_element_counts || !output_names || !output_buffers ||
        !output_capacities || !output_element_counts) {
        const int status = SHORTHAND_RUNTIME_INVALID_ARGUMENT;
        set_last_infer(status, "none", "missing_or_invalid_typed_multi_arguments");
        log_status("infer_typed", status, "reason=missing_or_invalid_typed_multi_arguments");
        return status;
    }

    const std::string model_key = s(model_name);
    ModelRecord model_copy;
    std::vector<TensorRecord> input_records;
    std::vector<TensorRecord> output_records;
    std::vector<long long> expected_outputs;
    input_records.reserve(static_cast<std::size_t>(input_count));
    output_records.reserve(static_cast<std::size_t>(output_count));
    expected_outputs.reserve(static_cast<std::size_t>(output_count));
    {
        std::shared_lock<std::shared_mutex> reg_lock(registry_mutex);
        auto model_it = models.find(model_key);
        if (model_it == models.end()) {
            reg_lock.unlock();
            const int status = SHORTHAND_RUNTIME_MODEL_NOT_FOUND;
            set_last_infer(status, "none", "model_not_registered");
            log_status("infer_typed", status,
                       "model=" + model_key + " reason=model_not_registered");
            return status;
        }
        model_copy = model_it->second;

        for (int i = 0; i < input_count; ++i) {
            if (blank(input_names[i]) || !input_buffers[i] || input_element_counts[i] <= 0) {
                reg_lock.unlock();
                const int status = SHORTHAND_RUNTIME_INVALID_ARGUMENT;
                set_last_infer(status, "none", "invalid_input_buffer_entry");
                return status;
            }
            auto it = tensors.find(s(input_names[i]));
            if (it == tensors.end()) {
                reg_lock.unlock();
                const int status = SHORTHAND_RUNTIME_TENSOR_NOT_FOUND;
                set_last_infer(status, "none", "input_tensor_not_registered");
                return status;
            }
            const long long expected = declared_element_count(it->second);
            if (expected <= 0 || input_element_counts[i] != expected) {
                reg_lock.unlock();
                const int status = SHORTHAND_RUNTIME_INVALID_INPUT;
                set_last_infer(status, "none", "typed_input_shape_or_count_mismatch");
                return status;
            }
            input_records.push_back(it->second);
        }

        for (int i = 0; i < output_count; ++i) {
            if (blank(output_names[i]) || !output_buffers[i] || output_capacities[i] <= 0) {
                reg_lock.unlock();
                const int status = SHORTHAND_RUNTIME_INVALID_ARGUMENT;
                set_last_infer(status, "none", "invalid_output_buffer_entry");
                return status;
            }
            auto it = tensors.find(s(output_names[i]));
            if (it == tensors.end()) {
                reg_lock.unlock();
                const int status = SHORTHAND_RUNTIME_OUTPUT_TENSOR_NOT_FOUND;
                set_last_infer(status, "none", "output_tensor_not_registered");
                return status;
            }
            const long long expected = declared_element_count(it->second);
            if (expected <= 0 || output_capacities[i] < expected) {
                reg_lock.unlock();
                const int status = SHORTHAND_RUNTIME_INVALID_INPUT;
                set_last_infer(status, "none", "typed_output_capacity_mismatch");
                return status;
            }
            output_records.push_back(it->second);
            expected_outputs.push_back(expected);
        }
    }

#if SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE
    return execute_multi_typed_through_ai_runtime(
        model_copy, input_records, input_buffers, input_element_counts, output_records,
        output_buffers, output_capacities, output_element_counts, expected_outputs);
#else
    const int status = SHORTHAND_RUNTIME_NOT_EXECUTED;
    const std::string backend =
        model_copy.backend_preference.empty() ? "fallback" : model_copy.backend_preference;
    const std::string reason = "ai_runtime_typed_buffer_bridge_pending";
    set_last_infer(status, backend, reason);
    return status;
#endif
}
