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
#include <windows.h>
#ifdef ERROR
#undef ERROR
#endif
#endif

#include "AotSupport.h"
#include "../ai_runtime/ProductionBackendQualification.h"
#include <atomic>
#include <cfenv>
#include <cstddef>
#include <cstring>
#include <limits>
#if defined(__x86_64__) || defined(_M_X64)
#include <emmintrin.h>
#endif

namespace {
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559,
              "AOT v1 requires IEEE-754 binary32");
struct Region { uintptr_t begin=0,end=0; };
constexpr uint64_t maxTensorElements = 65536;
constexpr uint64_t maxWorkspaceElements = 3ULL * maxTensorElements;
bool region(const void *pointer, uint64_t count, Region &r, uint64_t limit = maxTensorElements) {
    if (!pointer || count == 0 || count > limit)
        return false;
    r.begin=reinterpret_cast<uintptr_t>(pointer);
    if(r.begin%alignof(float) || count>(UINTPTR_MAX-r.begin)/sizeof(float)) return false;
    r.end=r.begin+static_cast<uintptr_t>(count)*sizeof(float);
    return true;
}
bool overlaps(const Region &a,const Region &b) { return a.begin<b.end && b.begin<a.end; }
bool finite(const float *values,uint64_t count) {
    uint64_t i = 0;
    uint32_t non_finite = 0;
#if defined(__x86_64__) || defined(_M_X64)
    const __m128i exp_mask = _mm_set1_epi32(static_cast<int>(0x7f800000U));
    __m128i nf_acc = _mm_setzero_si128();
    for (; i + 4 <= count; i += 4) {
        const __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i *>(values + i));
        nf_acc = _mm_or_si128(nf_acc, _mm_cmpeq_epi32(_mm_and_si128(v, exp_mask), exp_mask));
    }
    non_finite = static_cast<uint32_t>(_mm_movemask_epi8(nf_acc));
#endif
    for (; i < count; ++i) {
        uint32_t bits; std::memcpy(&bits,values+i,sizeof(bits));
        non_finite |= static_cast<uint32_t>((bits & 0x7f800000U) == 0x7f800000U);
    }
    return non_finite == 0;
}
bool finiteAndBounded(const float *values, uint64_t count, uint32_t bound_bits,
                      bool &within_bound) {
    uint64_t i = 0;
    uint32_t non_finite = 0;
    uint32_t exceeds = 0;
#if defined(__x86_64__) || defined(_M_X64)
    const __m128i abs_mask = _mm_set1_epi32(static_cast<int>(0x7fffffffU));
    const __m128i exp_mask = _mm_set1_epi32(static_cast<int>(0x7f800000U));
    const __m128i bound_v = _mm_set1_epi32(static_cast<int>(bound_bits));
    __m128i nf_acc = _mm_setzero_si128();
    __m128i ex_acc = _mm_setzero_si128();
    for (; i + 4 <= count; i += 4) {
        const __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i *>(values + i));
        const __m128i abs_v = _mm_and_si128(v, abs_mask);
        nf_acc = _mm_or_si128(nf_acc, _mm_cmpeq_epi32(_mm_and_si128(abs_v, exp_mask), exp_mask));
        // Both abs_v and bound_v have sign bit 0, so signed int32 > matches unsigned uint32 >.
        ex_acc = _mm_or_si128(ex_acc, _mm_cmpgt_epi32(abs_v, bound_v));
    }
    non_finite = static_cast<uint32_t>(_mm_movemask_epi8(nf_acc));
    exceeds = static_cast<uint32_t>(_mm_movemask_epi8(ex_acc));
#endif
    for (; i < count; ++i) {
        uint32_t bits;
        std::memcpy(&bits, values + i, sizeof(bits));
        const uint32_t abs_bits = bits & 0x7fffffffU;
        non_finite |= static_cast<uint32_t>((bits & 0x7f800000U) == 0x7f800000U);
        exceeds |= static_cast<uint32_t>(abs_bits > bound_bits);
    }
    within_bound = (exceeds == 0);
    return non_finite == 0;
}
std::atomic<uint64_t> g_policy_generation{1};
// Packed (generation << 2) | state, where state: 0=uncached, 1=denied, 2=allowed.
std::atomic<uint64_t> g_policy_cache{0};
std::size_t aotHostMemoryMb() {
#if defined(_WIN32)
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) {
        return static_cast<std::size_t>(status.ullTotalPhys / (1024ULL * 1024ULL));
    }
    return 0;
#else
    return shorthand::ai::hardware_detail::hostMemoryMb();
#endif
}

bool evaluateCpuAllowed() {
    using namespace shorthand::ai;
    // Reuse the runtime's platform override and policy parser. No backend is
    // advertised as ORT: this is an explicitly requested experimental kernel.
    if(!productionBackendPlatformQualified() && !allowUnqualifiedBackendHardwareFromEnvironment()) return false;
    bool configured=false;
    for(const char *name:hardwareRoutingPolicyEnvironmentNames()) {
        if (std::strcmp(name, "SHORTHAND_ALLOW_UNQUALIFIED_BACKEND_HARDWARE") == 0)
            continue;
        const char *value=std::getenv(name); configured|=value && *value;
    }
    if(!configured) return true; // default path allocates nothing and reads no files
    const auto policy=hardwareRoutingPolicyFromEnvironment();
    const auto order=hardware_detail::routingOrder(policy);
    if(std::find(order.begin(),order.end(),DeviceClass::CPU)==order.end()) return false;
    HardwareDeviceCapability cpu;
    cpu.device_class=DeviceClass::CPU;
    if (policy.minimum_memory_mb)
        cpu.memory_mb = aotHostMemoryMb();
    return hardware_detail::policyAllowsDevice(policy,cpu);
}
bool cpuAllowed() {
    const uint64_t gen = g_policy_generation.load(std::memory_order_acquire);
    const uint64_t cached = g_policy_cache.load(std::memory_order_acquire);
    if ((cached >> 2) == gen)
        return (cached & 3U) == 2U;
    const bool allowed = evaluateCpuAllowed();
    const uint64_t desired = (gen << 2) | (allowed ? 2U : 1U);
    uint64_t current = g_policy_cache.load(std::memory_order_relaxed);
    while ((current >> 2) < gen) {
        if (g_policy_cache.compare_exchange_weak(current, desired, std::memory_order_release,
                                                 std::memory_order_relaxed))
            break;
    }
    return allowed;
}
bool fpEnvironment() {
#if defined(__x86_64__) || defined(_M_X64)
    // MXCSR: bits 13..14 = rounding control (00 = round-to-nearest),
    // bit 15 = FTZ (0x8000), bit 6 = DAZ (0x0040).
    constexpr unsigned int kMxcsrRequiredZeroMask = 0x6000U | 0x8000U | 0x0040U;
    return (_mm_getcsr() & kMxcsrRequiredZeroMask) == 0U;
#else
    if(std::fegetround()!=FE_TONEAREST) return false;
    // Detect input/output flushing without architecture-specific control words.
    volatile float tiny=std::numeric_limits<float>::denorm_min();
    volatile float one=1.0f;
    const float value=tiny*one;
    uint32_t bits; std::memcpy(&bits,&value,sizeof(bits));
    return bits==1;
#endif
}
int32_t validatePreparePrefix(const float *input, uint64_t input_count, float *output,
                              uint64_t output_count, float *workspace, uint64_t workspace_count,
                              uint64_t expected_input, uint64_t expected_output, Region &in,
                              Region &out) {
    Region scratch;
    if (input_count != expected_input || output_count != expected_output ||
        workspace_count < expected_output || !region(input, input_count, in) ||
        !region(output, output_count, out) ||
        !region(workspace, workspace_count, scratch, maxWorkspaceElements) ||
        overlaps(in, scratch) || overlaps(out, scratch))
        return 1;
    try { if(!cpuAllowed()) return 3; } catch(...) { return 3; }
    if(!fpEnvironment()) return 4;
    return 0;
}
} // namespace
extern "C" void sh_aot_v1_refresh_policy(void) {
    g_policy_generation.fetch_add(1, std::memory_order_acq_rel);
}
extern "C" int32_t sh_aot_v1_prepare(const float *input, uint64_t input_count, float *output,
                                     uint64_t output_count, float *workspace,
                                     uint64_t workspace_count, uint64_t expected_input,
                                     uint64_t expected_output) {
    Region in, out;
    const int32_t status =
        validatePreparePrefix(input, input_count, output, output_count, workspace, workspace_count,
                              expected_input, expected_output, in, out);
    if (status != 0)
        return status;
    return finite(input, input_count) ? 0 : 2;
}
extern "C" int32_t sh_aot_v1_prepare_direct(const float *input, uint64_t input_count, float *output,
                                            uint64_t output_count, float *workspace,
                                            uint64_t workspace_count, uint64_t expected_input,
                                            uint64_t expected_output, float safe_input_bound,
                                            int32_t *direct_out) {
    if (!direct_out)
        return 1;
    *direct_out = 0;
    Region in, out;
    const int32_t status =
        validatePreparePrefix(input, input_count, output, output_count, workspace, workspace_count,
                              expected_input, expected_output, in, out);
    if (status != 0)
        return status;
    uint32_t bound_bits = 0;
    std::memcpy(&bound_bits, &safe_input_bound, sizeof(bound_bits));
    if (!overlaps(in, out) && bound_bits < 0x7f800000U) {
        bool within_bound = false;
        if (!finiteAndBounded(input, input_count, bound_bits, within_bound))
            return 2;
        *direct_out = within_bound ? 1 : 0;
        return 0;
    }
    return finite(input,input_count)?0:2;
}
extern "C" int32_t sh_aot_v1_commit(float *output,uint64_t output_count,
                                   const float *workspace,uint64_t workspace_count) {
    Region out,scratch;
    if(output_count!=workspace_count || !region(output,output_count,out) ||
       !region(workspace,workspace_count,scratch) || overlaps(out,scratch)) return 1;
    if(!finite(workspace,workspace_count)) return 2;
    std::memcpy(output,workspace,static_cast<size_t>(output_count)*sizeof(float));
    return 0;
}
