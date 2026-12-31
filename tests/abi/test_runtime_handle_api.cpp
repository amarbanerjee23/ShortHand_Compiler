#include "runtime/ShorthandRuntime.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <limits>
#include <new>

namespace {
std::atomic<bool> g_track_allocs{false};
std::atomic<std::uint64_t> g_shorthand_alloc_count{0};

bool is_external_ort_caller(void *caller) {
    Dl_info info{};
    if (dladdr(caller, &info) != 0 && info.dli_fname != nullptr) {
        return std::strstr(info.dli_fname, "libonnxruntime") != nullptr;
    }
    return false;
}
} // namespace

#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define SHORTHAND_TEST_HAS_ASAN 1
#endif
#endif
#if !defined(SHORTHAND_TEST_HAS_ASAN) && defined(__SANITIZE_ADDRESS__)
#define SHORTHAND_TEST_HAS_ASAN 1
#endif

#if !defined(SHORTHAND_TEST_HAS_ASAN)
void *operator new(std::size_t size) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
        if (!is_external_ort_caller(__builtin_return_address(0))) {
            g_shorthand_alloc_count.fetch_add(1, std::memory_order_relaxed);
        }
    }
    void *ptr = std::malloc(size == 0 ? 1 : size);
    if (!ptr)
        throw std::bad_alloc();
    return ptr;
}

void *operator new[](std::size_t size) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
        if (!is_external_ort_caller(__builtin_return_address(0))) {
            g_shorthand_alloc_count.fetch_add(1, std::memory_order_relaxed);
        }
    }
    void *ptr = std::malloc(size == 0 ? 1 : size);
    if (!ptr)
        throw std::bad_alloc();
    return ptr;
}

void operator delete(void *ptr) noexcept { std::free(ptr); }

void operator delete[](void *ptr) noexcept { std::free(ptr); }

void operator delete(void *ptr, std::size_t) noexcept { std::free(ptr); }

void operator delete[](void *ptr, std::size_t) noexcept { std::free(ptr); }
#endif

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <identity.onnx>\n", argv[0]);
        return 1;
    }
    const char *model_path = argv[1];

    if (short_runtime_reset() != 0)
        return 2;

    // 1. Register model and tensors (identity_float32_v13.onnx has shape [1]).
    if (short_ai_register_model("id", "onnx", model_path, "identity", "float32", "1", "1",
                                "onnxruntime_cpu") != 0)
        return 3;
    if (short_ai_register_tensor("x", "float32", "1", "1", "1") != 0)
        return 4;
    if (short_ai_register_tensor("y", "float32", "1", "1", "1") != 0)
        return 5;

    // 2. Reject invalid prepare arguments fail-closed.
    void *handle = nullptr;
    if (short_ai_prepare_handle(nullptr, "x", "y", &handle) == 0)
        return 6;
    if (short_ai_prepare_handle("id", "x", "y", nullptr) == 0)
        return 7;
    if (short_ai_prepare_handle("missing", "x", "y", &handle) == 0)
        return 8;
    if (short_ai_prepare_handle("id", "missing", "y", &handle) == 0)
        return 9;

    // 3. Prepare valid handle.
    if (short_ai_prepare_handle("id", "x", "y", &handle) != 0 || handle == nullptr)
        return 10;

    // 4. Warm up once so ORT session is initialized.
    const float in[1] = {42.0f};
    float out[1] = {0.0f};
    int count = 0;
    if (short_ai_infer_f32_handle(handle, in, 1, out, 1, &count) != 0 || count != 1)
        return 11;
    if (std::fabs(out[0] - 42.0f) > 1e-6f)
        return 12;

    // 5. Steady-state zero-heap-allocation check across 100 calls.
    g_shorthand_alloc_count.store(0, std::memory_order_seq_cst);
    g_track_allocs.store(true, std::memory_order_seq_cst);
    for (int iter = 0; iter < 100; ++iter) {
        int c = 0;
        if (short_ai_infer_f32_handle(handle, in, 1, out, 1, &c) != 0 || c != 1) {
            g_track_allocs.store(false, std::memory_order_seq_cst);
            return 13;
        }
    }
    g_track_allocs.store(false, std::memory_order_seq_cst);
    const std::uint64_t steady_allocs = g_shorthand_alloc_count.load(std::memory_order_seq_cst);
    if (steady_allocs != 0) {
        std::fprintf(
            stderr, "FAIL steady-state short_ai_infer_f32_handle performed %llu heap allocations\n",
            static_cast<unsigned long long>(steady_allocs));
        return 14;
    }

    // 6. Verify observability is preserved after handle fast-path calls.
    if (short_runtime_infer_success_count() != 101)
        return 15;
    if (std::strcmp(short_runtime_last_infer_backend(), "onnxruntime_cpu") != 0)
        return 16;
    const char *bridge_json = short_runtime_infer_bridge_request_json();
    if (!bridge_json || !std::strstr(bridge_json, "ai_runtime_execution_succeeded"))
        return 17;
    const char *telemetry_json = short_runtime_last_infer_telemetry_json();
    if (!telemetry_json || !std::strstr(telemetry_json, "onnxruntime_cpu"))
        return 18;

    // 7. Verify aliased input == output works safely.
    float aliased[1] = {19.5f};
    if (short_ai_infer_f32_handle(handle, aliased, 1, aliased, 1, &count) != 0 || count != 1)
        return 19;
    if (std::fabs(aliased[0] - 19.5f) > 1e-6f)
        return 20;

    // 8. Verify non-finite input is rejected fail-closed.
    const float bad_in[1] = {std::numeric_limits<float>::quiet_NaN()};
    if (short_ai_infer_f32_handle(handle, bad_in, 1, out, 1, &count) == 0)
        return 21;

    // 9. Verify invalid/fabricated handles are rejected cleanly without crashing.
    if (short_ai_infer_f32_handle(nullptr, in, 1, out, 1, &count) == 0)
        return 22;
    if (short_ai_infer_f32_handle(reinterpret_cast<void *>(0x1234), in, 1, out, 1, &count) == 0)
        return 23;
    if (short_ai_infer_f32_handle(
            reinterpret_cast<void *>(static_cast<std::uintptr_t>(0xdeadbeefULL)), in, 1, out, 1,
            &count) == 0)
        return 24;

    // 10. Verify short_runtime_reset invalidates all prepared handles cleanly.
    if (short_runtime_reset() != 0)
        return 25;
    if (short_ai_infer_f32_handle(handle, in, 1, out, 1, &count) == 0)
        return 26;

    // 11. Re-register after reset: old handle must STILL be rejected (generation mismatch),
    // and legacy short_ai_infer_f32 remains backward compatible.
    if (short_ai_register_model("id", "onnx", model_path, "identity", "float32", "1", "1",
                                "onnxruntime_cpu") != 0)
        return 27;
    if (short_ai_register_tensor("x", "float32", "1", "1", "1") != 0)
        return 28;
    if (short_ai_register_tensor("y", "float32", "1", "1", "1") != 0)
        return 29;
    void *new_handle = nullptr;
    if (short_ai_prepare_handle("id", "x", "y", &new_handle) != 0 || new_handle == nullptr)
        return 30;
    if (new_handle == handle)
        return 31;
    if (short_ai_infer_f32_handle(handle, in, 1, out, 1, &count) == 0)
        return 32;
    if (short_ai_infer_f32_handle(new_handle, in, 1, out, 1, &count) != 0 || count != 1)
        return 33;
    if (short_ai_infer_f32("id", "x", in, 1, "y", out, 1, &count) != 0 || count != 1)
        return 34;

    std::printf(
        "PASS runtime handle API: steady_allocs=0 invalid_and_reset_rejected=1 legacy_compat=1\n");
    return 0;
}
