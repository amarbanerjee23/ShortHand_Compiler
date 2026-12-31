#include "NvmlEnergyCollector.h"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#ifdef __linux__
#include <dlfcn.h>
#endif

namespace shorthand::energy {
namespace {

#ifdef __linux__
using nvmlReturn_t = int;
using nvmlDevice_t = void *;
constexpr nvmlReturn_t kNvmlSuccess = 0;

struct NvmlDynamicHandle {
    void *lib = nullptr;
    nvmlReturn_t (*init_v2)() = nullptr;
    nvmlReturn_t (*shutdown)() = nullptr;
    nvmlReturn_t (*device_get_handle_by_index)(unsigned int, nvmlDevice_t *) = nullptr;
    nvmlReturn_t (*device_get_total_energy_consumption)(nvmlDevice_t, unsigned long long *) = nullptr;
    bool initialized = false;

    NvmlDynamicHandle() {
        lib = dlopen("libnvidia-ml.so.1", RTLD_LAZY | RTLD_LOCAL);
        if (!lib) return;
        init_v2 = reinterpret_cast<nvmlReturn_t (*)()>(dlsym(lib, "nvmlInit_v2"));
        shutdown = reinterpret_cast<nvmlReturn_t (*)()>(dlsym(lib, "nvmlShutdown"));
        device_get_handle_by_index = reinterpret_cast<nvmlReturn_t (*)(unsigned int, nvmlDevice_t *)>(
            dlsym(lib, "nvmlDeviceGetHandleByIndex_v2"));
        if (!device_get_handle_by_index) {
            device_get_handle_by_index = reinterpret_cast<nvmlReturn_t (*)(unsigned int, nvmlDevice_t *)>(
                dlsym(lib, "nvmlDeviceGetHandleByIndex"));
        }
        device_get_total_energy_consumption =
            reinterpret_cast<nvmlReturn_t (*)(nvmlDevice_t, unsigned long long *)>(
                dlsym(lib, "nvmlDeviceGetTotalEnergyConsumption"));
        if (init_v2 && shutdown && device_get_handle_by_index && device_get_total_energy_consumption) {
            if (init_v2() == kNvmlSuccess) initialized = true;
        }
    }

    ~NvmlDynamicHandle() {
        if (initialized && shutdown) shutdown();
        if (lib) dlclose(lib);
    }

    NvmlDynamicHandle(const NvmlDynamicHandle &) = delete;
    NvmlDynamicHandle &operator=(const NvmlDynamicHandle &) = delete;
};

std::uint64_t readLiveNvmlMillijoules(unsigned device_index) {
    static NvmlDynamicHandle nvml;
    if (!nvml.initialized) throw std::runtime_error("nvml_unavailable");
    nvmlDevice_t device = nullptr;
    if (nvml.device_get_handle_by_index(device_index, &device) != kNvmlSuccess || !device) {
        throw std::runtime_error("nvml_device_unavailable");
    }
    unsigned long long energy_mj = 0;
    if (nvml.device_get_total_energy_consumption(device, &energy_mj) != kNvmlSuccess) {
        throw std::runtime_error("nvml_energy_counter_unsupported");
    }
    return static_cast<std::uint64_t>(energy_mj);
}
#else
std::uint64_t readLiveNvmlMillijoules(unsigned) {
    throw std::runtime_error("nvml_unsupported_platform");
}
#endif

} // namespace

NvmlEnergyCollector::NvmlEnergyCollector(Instrument i, unsigned device_index)
    : NvmlEnergyCollector(std::move(i), EvidenceClass::Measured, device_index, nullptr, nullptr) {
    if (instrument_.boundary.empty() || instrument_.boundary == "cpu_packages") {
        instrument_.boundary = "gpu_device";
    }
}

NvmlEnergyCollector::NvmlEnergyCollector(Instrument i,
                                         EvidenceClass e,
                                         unsigned device_index,
                                         EnergyReader reader,
                                         Clock clock)
    : instrument_(std::move(i)),
      evidence_class_(e),
      device_index_(device_index),
      reader_(std::move(reader)) {
    if (clock) clock_ = std::move(clock);
}

NvmlEnergyCollector NvmlEnergyCollector::forTesting(EnergyReader reader,
                                                    Instrument i,
                                                    Clock clock,
                                                    unsigned device_index) {
    if (i.boundary.empty() || i.boundary == "cpu_packages") {
        i.boundary = "gpu_device";
    }
    return NvmlEnergyCollector(std::move(i), EvidenceClass::SyntheticTest, device_index,
                               std::move(reader), std::move(clock));
}

std::uint64_t NvmlEnergyCollector::readMillijoules() const {
    if (reader_) return reader_(device_index_);
    return readLiveNvmlMillijoules(device_index_);
}

EnergySample NvmlEnergyCollector::begin() {
    EnergySample s;
    s.unix_seconds = unixSeconds();
    s.monotonic = clock_();
    try {
        const std::uint64_t energy_mj = readMillijoules();
        if (energy_mj > std::numeric_limits<std::uint64_t>::max() / 1000ULL) {
            throw std::runtime_error("nvml_counter_overflow");
        }
        DomainReading domain;
        domain.id = "nvml:gpu:" + std::to_string(device_index_);
        domain.name = "gpu-" + std::to_string(device_index_);
        domain.counter_uj = energy_mj * 1000ULL;
        domain.contributes = true;
        s.domains.push_back(std::move(domain));
        s.available = true;
        s.reason = "nvml_counter_sampled";
    } catch (const std::exception &e) {
        s.available = false;
        s.reason = e.what();
    }
    s.read_completed = clock_();
    return s;
}

EnergyMeasurement NvmlEnergyCollector::end(const EnergySample &a, std::uint64_t count) {
    if (!count) throw std::runtime_error("invalid_functional_units");
    const auto b = begin();
    EnergyMeasurement m;
    m.source_kind = "accelerator_counter";
    m.instrument = instrument_;
    m.start_unix_seconds = a.unix_seconds;
    m.end_unix_seconds = b.unix_seconds;
    m.elapsed_seconds = std::chrono::duration<double>(b.monotonic - a.monotonic).count();
    m.functional_units = count;
    m.sample_count = 2;
    m.maximum_sample_gap_seconds = std::chrono::duration<double>(b.read_completed - a.monotonic).count();
    m.reason = !a.available ? a.reason : b.reason;
    if (!a.available || !b.available) return m;

    try {
        if (a.read_completed < a.monotonic || b.monotonic < a.read_completed ||
            b.read_completed < b.monotonic || m.elapsed_seconds <= 0) {
            throw std::runtime_error("invalid_counter_read_window");
        }
        if (a.domains.size() != 1 || b.domains.size() != 1 ||
            a.domains[0].id != b.domains[0].id || a.domains[0].name != b.domains[0].name) {
            throw std::runtime_error("nvml_domains_changed");
        }
        const auto &x = a.domains[0];
        const auto &y = b.domains[0];
        const std::uint64_t delta_uj = counterDelta(x.counter_uj, y.counter_uj, x.range_uj);
        const double joules = static_cast<double>(delta_uj) / 1000000.0;
        if (instrument_.maximum_power_w > 0 && joules > m.maximum_sample_gap_seconds * instrument_.maximum_power_w) {
            throw std::runtime_error("counter_delta_exceeds_validated_power_bound");
        }
        m.joules = joules;
        m.domains.push_back({x, y, joules});
        normalize(m, count);
        m.available = true;
        m.evidence_class = evidence_class_;
        m.reason = "nvml_device_energy_not_process_attributed";
    } catch (const std::exception &e) {
        m.available = false;
        m.reason = e.what();
        m.joules = m.average_watts = m.joules_per_fu = 0;
        m.domains.clear();
    }
    return m;
}

} // namespace shorthand::energy
