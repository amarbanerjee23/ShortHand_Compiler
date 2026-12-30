#pragma once

#include "AI_Types.h"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

namespace shorthand::ai {

struct TelemetryRecord {
    std::string component;
    std::string backend;
    std::string model;
    std::string status;
    std::string reason;
    long long latency_ns = 0;
    size_t input_elements = 0;
    size_t output_elements = 0;
    double measured_energy_kwh = 0.0;
    bool measured_energy_available = false;
};

// Allocation-free scalar telemetry accumulator for resident hot paths.
// Records invocation counts and optional sampled latency without constructing
// std::string fields or reading steady_clock when mode == TelemetryMode::Disabled.
struct SampledTelemetry {
    TelemetryMode mode = TelemetryMode::Disabled;
    std::uint64_t sample_every = 1;
    std::uint64_t invocations = 0;
    std::uint64_t successes = 0;
    std::uint64_t failures = 0;
    std::uint64_t sampled_invocations = 0;
    long long last_latency_ns = 0;
    long long total_sampled_latency_ns = 0;
    std::size_t last_input_elements = 0;
    std::size_t last_output_elements = 0;
    std::size_t total_input_elements = 0;
    std::size_t total_output_elements = 0;

    bool shouldTimeNext() const noexcept {
        if (mode == TelemetryMode::Full) return true;
        if (mode == TelemetryMode::Sampled) {
            const std::uint64_t stride = sample_every ? sample_every : 1;
            return (invocations % stride) == 0;
        }
        return false;
    }

    void record(bool ok, std::size_t in_elems, std::size_t out_elems,
                long long latency_ns, bool timed) noexcept {
        ++invocations;
        if (ok) ++successes;
        else ++failures;
        last_input_elements = in_elems;
        last_output_elements = out_elems;
        total_input_elements += in_elems;
        total_output_elements += out_elems;
        if (timed) {
            ++sampled_invocations;
            last_latency_ns = latency_ns;
            total_sampled_latency_ns += latency_ns;
        }
    }
};

class TelemetryTimer {
public:
    TelemetryTimer(std::string backend, std::string model);
    TelemetryRecord finish(std::string status, std::string reason, size_t input_elements, size_t output_elements) const;

private:
    std::string backend_;
    std::string model_;
    std::chrono::steady_clock::time_point start_;
};

TelemetryRecord toTelemetryRecord(const SampledTelemetry &sampled,
                                  const CompactExecutionStatus &status,
                                  const std::string &backend,
                                  const std::string &model,
                                  const std::string &error_detail = {});
std::string telemetryToJson(const TelemetryRecord &record);
std::string telemetryToOtlpLikeSpanJson(const TelemetryRecord &record);

} // namespace shorthand::ai
