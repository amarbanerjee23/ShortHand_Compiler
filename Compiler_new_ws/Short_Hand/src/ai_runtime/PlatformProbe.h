#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>

#if defined(__linux__)
#include <sys/resource.h>
#elif defined(__APPLE__)
#include <dlfcn.h>
#include <sys/resource.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#endif

namespace shorthand::ai::platform {

inline constexpr const char *hostPlatformOs() {
#if defined(__linux__)
    return "linux";
#elif defined(__APPLE__)
    return "macos";
#elif defined(_WIN32)
    return "windows";
#else
    return "unknown";
#endif
}

inline constexpr const char *hostPlatformArch() {
#if defined(__x86_64__) || defined(_M_X64) || defined(_M_AMD64)
    return "x64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "arm64";
#else
    return "unknown";
#endif
}

inline std::string hostPlatformTuple() {
    return std::string(hostPlatformOs()) + "-" + hostPlatformArch();
}

inline constexpr bool platformSupportsLinuxPowercapRapl() {
#if defined(__linux__)
    return true;
#else
    return false;
#endif
}

#if defined(_WIN32)
// Implemented out-of-line in AI_Runtime.cpp to keep Windows SDK headers
// (<windows.h>, <dxgi.h>, <psapi.h>) out of public headers and avoid
// C++17 std::byte vs rpcndr.h byte ambiguity or macro pollution.
std::size_t hostTotalMemoryMb();
std::uint64_t processPeakMemoryBytes();
#else
inline std::size_t hostTotalMemoryMb() {
#if defined(__linux__)
    std::ifstream input("/proc/meminfo");
    std::string key;
    std::size_t value_kb = 0;
    std::string unit;
    while (input >> key >> value_kb >> unit) {
        if (key == "MemTotal:") {
            return value_kb / 1024;
        }
    }
    return 0;
#elif defined(__APPLE__)
    int mib[2] = {CTL_HW, HW_MEMSIZE};
    std::uint64_t mem_bytes = 0;
    std::size_t length = sizeof(mem_bytes);
    if (sysctl(mib, 2, &mem_bytes, &length, nullptr, 0) == 0 && length == sizeof(mem_bytes)) {
        return static_cast<std::size_t>(mem_bytes / (1024ULL * 1024ULL));
    }
    return 0;
#else
    return 0;
#endif
}

inline std::uint64_t processPeakMemoryBytes() {
#if defined(__linux__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0 && usage.ru_maxrss >= 0) {
        return static_cast<std::uint64_t>(usage.ru_maxrss) * 1024ULL;
    }
    return 0;
#elif defined(__APPLE__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0 && usage.ru_maxrss >= 0) {
        return static_cast<std::uint64_t>(usage.ru_maxrss);
    }
    return 0;
#else
    return 0;
#endif
}
#endif

struct PlatformAcceleratorSignals {
    bool gpu_detected = false;
    bool gpu_accessible = false;
    std::string gpu_provider = "unknown";
    std::size_t gpu_memory_mb = 0;

    bool tpu_detected = false;
    bool tpu_accessible = false;
    std::string tpu_provider = "google";

    bool npu_detected = false;
    bool npu_accessible = false;
    std::string npu_provider = "unknown";
};

namespace detail {

inline bool pathExistsNoThrow(const char *path) {
    std::error_code error;
    return std::filesystem::exists(path, error);
}

#if defined(__APPLE__)
struct MacOSAcceleratorProbeCache {
    bool metal_gpu = false;
    bool apple_silicon = false;
    bool apple_ane_accessible = false;
};

inline const MacOSAcceleratorProbeCache &cachedMacOSAcceleratorProbe() {
    static const MacOSAcceleratorProbeCache cached = [] {
        MacOSAcceleratorProbeCache result;
#if defined(__aarch64__)
        result.apple_silicon = true;
#endif
        void *metal_handle = dlopen("/System/Library/Frameworks/Metal.framework/Metal", RTLD_LAZY);
        if (metal_handle) {
            void *sym = dlsym(metal_handle, "MTLCreateSystemDefaultDevice");
            if (sym) {
                using CreateDeviceFn = void *(*)();
                CreateDeviceFn create_device = nullptr;
                std::memcpy(&create_device, &sym, sizeof(create_device));
                if (create_device) {
                    void *device = create_device();
                    if (device != nullptr) {
                        result.metal_gpu = true;
                    }
                }
            }
        }
        if (result.apple_silicon) {
            result.apple_ane_accessible =
                pathExistsNoThrow("/System/Library/Frameworks/CoreML.framework/CoreML") ||
                pathExistsNoThrow("/System/Library/PrivateFrameworks/AppleNeuralEngine.framework");
        }
        return result;
    }();
    return cached;
}
#endif

} // namespace detail

#if defined(_WIN32)
unsigned platformAcceleratorSignalBits();
PlatformAcceleratorSignals probePlatformAccelerators();
#else
inline unsigned platformAcceleratorSignalBits() {
#if defined(__linux__)
    constexpr std::array<const char *, 7> paths = {
        "/dev/nvidia0", "/dev/nvidiactl",    "/dev/kfd",    "/dev/dri/renderD128",
        "/dev/accel0",  "/dev/accel/accel0", "/dev/apex_0",
    };
    unsigned bits = 0;
    for (std::size_t i = 0; i < paths.size(); ++i) {
        if (detail::pathExistsNoThrow(paths[i])) {
            bits |= (1U << i);
        }
    }
    return bits;
#elif defined(__APPLE__)
    const auto &probe = detail::cachedMacOSAcceleratorProbe();
    unsigned bits = 0;
    if (probe.metal_gpu)
        bits |= (1U << 0);
    if (probe.apple_silicon)
        bits |= (1U << 1);
    if (probe.apple_ane_accessible)
        bits |= (1U << 2);
    return bits;
#else
    return 0;
#endif
}

inline PlatformAcceleratorSignals probePlatformAccelerators() {
    PlatformAcceleratorSignals signals;
#if defined(__linux__)
    const bool nvidia_node =
        detail::pathExistsNoThrow("/dev/nvidia0") || detail::pathExistsNoThrow("/dev/nvidiactl");
    const bool amd_node = detail::pathExistsNoThrow("/dev/kfd");
    const bool render_node = detail::pathExistsNoThrow("/dev/dri/renderD128");
    signals.gpu_detected = nvidia_node || amd_node || render_node;
    signals.gpu_accessible = signals.gpu_detected;
    if (nvidia_node) {
        signals.gpu_provider = "nvidia";
    } else if (amd_node) {
        signals.gpu_provider = "amd";
    } else if (render_node) {
        signals.gpu_provider = "drm";
    }

    const bool tpu_node = detail::pathExistsNoThrow("/dev/accel0");
    signals.tpu_detected = tpu_node;
    signals.tpu_accessible = tpu_node;

    const bool npu_node =
        detail::pathExistsNoThrow("/dev/accel/accel0") || detail::pathExistsNoThrow("/dev/apex_0");
    signals.npu_detected = npu_node;
    signals.npu_accessible = npu_node;
    if (npu_node) {
        signals.npu_provider = "system_accelerator";
    }
#elif defined(__APPLE__)
    const auto &probe = detail::cachedMacOSAcceleratorProbe();
    if (probe.metal_gpu) {
        signals.gpu_detected = true;
        signals.gpu_accessible = true;
        signals.gpu_provider = probe.apple_silicon ? "apple_metal" : "metal";
    }
    if (probe.apple_silicon) {
        signals.npu_detected = true;
        signals.npu_accessible = probe.apple_ane_accessible;
        signals.npu_provider = "apple";
    }
#endif
    return signals;
}
#endif

} // namespace shorthand::ai::platform
