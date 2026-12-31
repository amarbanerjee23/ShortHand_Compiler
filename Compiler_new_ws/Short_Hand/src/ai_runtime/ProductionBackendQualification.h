#pragma once

#include "HardwareDiscovery.h"
#include "PlatformProbe.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace shorthand::ai {

inline constexpr const char *kProductionBackendQualificationSchema =
    "shorthand.backend_hardware_qualification.v1";

inline bool productionBackendPlatformQualified(std::string_view os, std::string_view arch) {
    const bool supported_os = (os == "linux" || os == "macos" || os == "windows");
    const bool supported_arch = (arch == "x64" || arch == "arm64");
    return supported_os && supported_arch;
}

struct LiveBackendQualificationRecord {
    bool numerical_parity_passed = false;
    std::string model_sha256;
    std::string hardware_fingerprint;
    std::string backend_version;
    double maximum_absolute_error = 0.0;
    double maximum_relative_error = 0.0;
    double quality_score = 0.0;
    double quality_threshold = 1.0;
};

namespace qualification_detail {

inline bool acceleratorTupleEligibleForLiveQualification(BackendKind backend, DeviceClass device) {
    if (backend == BackendKind::OnnxRuntimeCUDA) {
        return device == DeviceClass::GPU;
    }
    if (backend == BackendKind::OpenVINO) {
        return device == DeviceClass::CPU || device == DeviceClass::GPU || device == DeviceClass::NPU;
    }
    return false;
}

inline std::mutex &liveQualificationMutex() {
    static std::mutex mutex;
    return mutex;
}

inline std::map<std::pair<BackendKind, DeviceClass>, LiveBackendQualificationRecord> &liveQualificationRegistry() {
    static std::map<std::pair<BackendKind, DeviceClass>, LiveBackendQualificationRecord> registry;
    return registry;
}

inline bool recordValid(const LiveBackendQualificationRecord &record) {
    return record.numerical_parity_passed &&
           !record.model_sha256.empty() &&
           !record.hardware_fingerprint.empty() &&
           !record.backend_version.empty() &&
           std::isfinite(record.maximum_absolute_error) && record.maximum_absolute_error >= 0.0 &&
           std::isfinite(record.maximum_relative_error) && record.maximum_relative_error >= 0.0 &&
           std::isfinite(record.quality_score) && std::isfinite(record.quality_threshold) &&
           record.quality_score >= record.quality_threshold;
}

} // namespace qualification_detail
inline bool productionBackendPlatformQualified() {
    return productionBackendPlatformQualified(platform::hostPlatformOs(),
                                              platform::hostPlatformArch());
}

inline bool recordLiveBackendQualification(BackendKind backend,
                                           DeviceClass device,
                                           const LiveBackendQualificationRecord &record) {
    if (!productionBackendPlatformQualified()) return false;
    if (!qualification_detail::acceleratorTupleEligibleForLiveQualification(backend, device)) return false;
    if (!qualification_detail::recordValid(record)) return false;
    std::lock_guard<std::mutex> guard(qualification_detail::liveQualificationMutex());
    qualification_detail::liveQualificationRegistry()[{backend, device}] = record;
    return true;
}

inline void invalidateLiveBackendQualification(BackendKind backend, DeviceClass device) {
    std::lock_guard<std::mutex> guard(qualification_detail::liveQualificationMutex());
    qualification_detail::liveQualificationRegistry().erase({backend, device});
}

inline void invalidateLiveBackendQualifications() {
    std::lock_guard<std::mutex> guard(qualification_detail::liveQualificationMutex());
    qualification_detail::liveQualificationRegistry().clear();
}

inline bool isLiveBackendQualified(BackendKind backend,
                                   DeviceClass device,
                                   const std::string &model_sha256,
                                   const std::string &hardware_fingerprint,
                                   const std::string &backend_version,
                                   double required_quality_threshold) {
    if (!productionBackendPlatformQualified()) return false;
    if (backend == BackendKind::OnnxRuntimeCPU && device == DeviceClass::CPU) return true;
    if (!qualification_detail::acceleratorTupleEligibleForLiveQualification(backend, device)) return false;
    std::lock_guard<std::mutex> guard(qualification_detail::liveQualificationMutex());
    const auto &registry = qualification_detail::liveQualificationRegistry();
    const auto it = registry.find({backend, device});
    if (it == registry.end()) return false;
    const auto &rec = it->second;
    if (!qualification_detail::recordValid(rec)) return false;
    if (rec.model_sha256 != model_sha256 ||
        rec.hardware_fingerprint != hardware_fingerprint ||
        rec.backend_version != backend_version ||
        rec.quality_threshold < required_quality_threshold ||
        rec.quality_score < required_quality_threshold) {
        return false;
    }
    return true;
}

inline bool productionBackendDeviceQualified(BackendKind backend, DeviceClass device) {
    // The v1 production support contract qualifies ONNX Runtime CPU on the host
    // CPU across supported Linux, macOS, and Windows x64/arm64 platforms.
    // CUDA and OpenVINO device tuples qualify explicitly only after passing
    // live numerical parity checks against the CPU FP32 baseline.
    if (!productionBackendPlatformQualified()) return false;
    if (backend == BackendKind::OnnxRuntimeCPU && device == DeviceClass::CPU) return true;
    if (qualification_detail::acceleratorTupleEligibleForLiveQualification(backend, device)) {
        std::lock_guard<std::mutex> guard(qualification_detail::liveQualificationMutex());
        const auto &registry = qualification_detail::liveQualificationRegistry();
        const auto it = registry.find({backend, device});
        return it != registry.end() && qualification_detail::recordValid(it->second);
    }
    return false;
}

inline bool allowUnqualifiedBackendHardwareFromEnvironment() {
    const char *raw = std::getenv("SHORTHAND_ALLOW_UNQUALIFIED_BACKEND_HARDWARE");
    if (!raw) return false;
    std::string value(raw);
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value == "1" || value == "true" || value == "yes" || value == "on";
}

inline HardwareRoute enforceProductionBackendQualification(HardwareRoute route) {
    const bool experimental_override = allowUnqualifiedBackendHardwareFromEnvironment();
    const bool qualified = route.selected &&
                           productionBackendDeviceQualified(route.backend, route.device_class);

    const std::string original_device_class =
        route.selected ? deviceClassToString(route.device_class) : "none";
    const std::string original_device_id = route.device_id;
    const std::string original_backend = route.backend_name;

    if (route.selected && !qualified && !experimental_override) {
        route.selected = false;
        route.device_class = DeviceClass::Unknown;
        route.device_id = "none";
        route.backend = BackendKind::Fallback;
        route.backend_name = "none";
        route.reason = "backend_device_not_production_qualified";
    }

    std::ostringstream selection;
    selection << "{\"schema\":\"shorthand.hardware.selection.v1\""
              << ",\"qualification_schema\":\"" << kProductionBackendQualificationSchema << "\""
              << ",\"platform_qualified\":" << (productionBackendPlatformQualified() ? "true" : "false")
              << ",\"selected\":" << (route.selected ? "true" : "false")
              << ",\"device_class\":\""
              << (route.selected ? deviceClassToString(route.device_class) : "none") << "\""
              << ",\"device_id\":\"" << hardware_detail::jsonEscape(route.device_id) << "\""
              << ",\"backend\":\"" << hardware_detail::jsonEscape(route.backend_name) << "\""
              << ",\"production_qualified\":" << (qualified ? "true" : "false")
              << ",\"experimental_override\":" << (experimental_override ? "true" : "false")
              << ",\"reason\":\"" << hardware_detail::jsonEscape(route.reason) << "\"";

    if (!qualified && original_backend != "none") {
        selection << ",\"rejected_device_class\":\""
                  << hardware_detail::jsonEscape(original_device_class) << "\""
                  << ",\"rejected_device_id\":\""
                  << hardware_detail::jsonEscape(original_device_id) << "\""
                  << ",\"rejected_backend\":\""
                  << hardware_detail::jsonEscape(original_backend) << "\"";
    }
    selection << "}";
    route.selection_json = selection.str();
    return route;
}

inline std::string productionBackendHardwareSupportMatrixJson(std::string_view os,
                                                              std::string_view arch) {
    const std::string platform_tuple = std::string(os) + "-" + std::string(arch);
    const std::string scope = platform_tuple + "-cpu-v1";
    const char *cpu_status = productionBackendPlatformQualified(os, arch)
                                 ? "production_supported_live_qualification_required"
                                 : "not_production_supported_unqualified_platform";
    return std::string("{\"schema\":\"") + kProductionBackendQualificationSchema +
           "\",\"production_scope\":\"" + hardware_detail::jsonEscape(scope) +
           "\",\"rows\":["
           "{\"backend\":\"onnxruntime_cpu\",\"device_class\":\"cpu\",\"platform\":\"" +
           hardware_detail::jsonEscape(platform_tuple) + "\",\"status\":\"" + cpu_status +
           "\"},"
           "{\"backend\":\"onnxruntime_cuda\",\"device_class\":\"gpu\",\"status\":\"not_production_"
           "supported_live_fixture_required\"},"
           "{\"backend\":\"onnxruntime_tensorrt\",\"device_class\":\"gpu\",\"status\":\"not_"
           "production_supported_live_fixture_required\"},"
           "{\"backend\":\"tensorrt\",\"device_class\":\"gpu\",\"status\":\"not_production_"
           "supported_live_fixture_required\"},"
           "{\"backend\":\"openvino\",\"device_class\":\"npu\",\"status\":\"not_production_"
           "supported_live_fixture_required\"},"
           "{\"backend\":\"libtorch\",\"device_class\":\"gpu\",\"status\":\"not_production_"
           "supported_live_fixture_required\"},"
           "{\"backend\":\"llamacpp\",\"device_class\":\"gpu\",\"status\":\"not_production_"
           "supported_live_fixture_required\"},"
           "{\"backend\":\"none\",\"device_class\":\"tpu\",\"status\":\"not_production_supported_"
           "no_backend\"}]}";
}

inline std::string productionBackendHardwareSupportMatrixJson() {
    return productionBackendHardwareSupportMatrixJson(platform::hostPlatformOs(),
                                                      platform::hostPlatformArch());
}

} // namespace shorthand::ai
