#pragma once
#include "EnergyMeasurement.h"
#include <cstdint>
#include <functional>

namespace shorthand::energy {

// Fail-closed NVIDIA NVML energy collector using nvmlDeviceGetTotalEnergyConsumption
// (loaded dynamically via libnvidia-ml.so.1 on Linux so no build-time CUDA SDK is needed).
// Never estimates energy from TDP, utilization, or latency.
class NvmlEnergyCollector final : public EnergyCollector {
  public:
    using Clock = std::function<std::chrono::steady_clock::time_point()>;
    // Test reader returns total energy consumption in millijoules for device_index.
    using EnergyReader = std::function<std::uint64_t(unsigned device_index)>;

    explicit NvmlEnergyCollector(Instrument = {}, unsigned device_index = 0);
    // Synthetic test collector: never claimEligible().
    static NvmlEnergyCollector forTesting(EnergyReader reader, Instrument = {}, Clock = {},
                                          unsigned device_index = 0);

    EnergySample begin() override;
    EnergyMeasurement end(const EnergySample &, std::uint64_t functional_units) override;

  private:
    NvmlEnergyCollector(Instrument, EvidenceClass, unsigned device_index, EnergyReader, Clock);
    std::uint64_t readMillijoules() const;

    Instrument instrument_;
    EvidenceClass evidence_class_;
    unsigned device_index_ = 0;
    EnergyReader reader_;
    Clock clock_ = [] { return std::chrono::steady_clock::now(); };
};

} // namespace shorthand::energy
