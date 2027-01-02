#include "runtime/ShorthandRuntime.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {
[[noreturn]] void fail(const char *message) {
    std::cerr << "error: " << message << '\n';
    std::exit(2);
}

bool isJsonObject(const char *value) {
    if (!value)
        return false;
    const std::size_t len = std::strlen(value);
    return len >= 2 && value[0] == '{' && value[len - 1] == '}';
}

void registerModelAndTensors(const std::string &model_name, const std::string &model_path,
                             const std::string &backend_pref) {
    (void)short_ai_register_model(model_name.c_str(), "onnx", model_path.c_str(), "inference",
                                  "float32", "1,4", "1,4", backend_pref.c_str());
    (void)short_ai_register_tensor("x", "float32", "1,4", "2", "4");
    (void)short_ai_register_tensor("y", "float32", "1,4", "2", "4");
    (void)short_ai_register_tensor("x2", "float32", "1,4", "2", "4");
    (void)short_ai_register_tensor("y2", "float32", "1,4", "2", "4");
}
} // namespace

int main(int argc, char **argv) {
    const bool has_real_model = argc >= 2 && argv[1] && argv[1][0] != '\0';
    const std::string model_path = has_real_model ? std::string(argv[1]) : "missing.onnx";
    const std::string backend_pref = has_real_model ? "onnxruntime_cpu" : "fallback";

    if (short_runtime_reset() != SHORTHAND_RUNTIME_OK)
        fail("initial reset failed");

    // Phase 1: Concurrent prepare_handle + shared-handle infer_f32_handle (non-aliased & aliased)
    //          + concurrent telemetry reads.
    registerModelAndTensors("shared_model", model_path, backend_pref);

    constexpr int kPrepareThreads = 6;
    std::vector<void *> prepared_handles(kPrepareThreads, nullptr);
    std::atomic<int> prepare_failures{0};
    {
        std::vector<std::thread> prep_workers;
        prep_workers.reserve(kPrepareThreads);
        for (int t = 0; t < kPrepareThreads; ++t) {
            prep_workers.emplace_back([t, &prepared_handles, &prepare_failures] {
                void *h = nullptr;
                if (short_ai_prepare_handle("shared_model", "x", "y", &h) != SHORTHAND_RUNTIME_OK ||
                    h == nullptr) {
                    ++prepare_failures;
                    return;
                }
                prepared_handles[static_cast<std::size_t>(t)] = h;
            });
        }
        for (auto &w : prep_workers)
            w.join();
    }
    if (prepare_failures.load() != 0)
        fail("concurrent short_ai_prepare_handle failed");
    void *shared_handle = prepared_handles[0];
    for (int t = 1; t < kPrepareThreads; ++t) {
        if (prepared_handles[static_cast<std::size_t>(t)] != shared_handle)
            fail("concurrent short_ai_prepare_handle returned mismatched handles");
    }

    std::atomic<bool> phase1_stop{false};
    std::atomic<int> phase1_failures{0};
    {
        constexpr int kInferWorkers = 6;
        constexpr int kInferIters = 150;
        std::vector<std::thread> workers;
        workers.reserve(kInferWorkers + 2);

        for (int t = 0; t < kInferWorkers; ++t) {
            workers.emplace_back([t, shared_handle, has_real_model, &phase1_failures] {
                const float base = 1.0f + static_cast<float>(t) * 10.0f;
                for (int i = 0; i < kInferIters; ++i) {
                    float in_buf[4] = {base + 0.1f, base + 0.2f, base + 0.3f, base + 0.4f};
                    float out_buf[4] = {-1.0f, -1.0f, -1.0f, -1.0f};
                    int out_count = -1;
                    const bool aliased = (i % 2) == 1;
                    float *dst = aliased ? in_buf : out_buf;
                    const int st =
                        short_ai_infer_f32_handle(shared_handle, in_buf, 4, dst, 4, &out_count);
                    if (has_real_model) {
                        if (st != SHORTHAND_RUNTIME_OK || out_count != 4) {
                            ++phase1_failures;
                            return;
                        }
                        for (int k = 0; k < 4; ++k) {
                            const float expected = base + 0.1f * static_cast<float>(k + 1);
                            if (std::fabs(dst[k] - expected) > 1e-4f) {
                                ++phase1_failures;
                                return;
                            }
                        }
                    } else if (st == SHORTHAND_RUNTIME_INVALID_ARGUMENT) {
                        ++phase1_failures;
                        return;
                    }
                }
            });
        }

        for (int r = 0; r < 2; ++r) {
            workers.emplace_back([&phase1_stop, &phase1_failures] {
                while (!phase1_stop.load(std::memory_order_acquire)) {
                    if (!isJsonObject(short_runtime_last_infer_telemetry_json()) ||
                        !isJsonObject(short_runtime_infer_bridge_request_json()) ||
                        !isJsonObject(short_runtime_observability_json())) {
                        ++phase1_failures;
                        return;
                    }
                }
            });
        }

        for (int t = 0; t < kInferWorkers; ++t)
            workers[static_cast<std::size_t>(t)].join();
        phase1_stop.store(true, std::memory_order_release);
        for (std::size_t t = kInferWorkers; t < workers.size(); ++t)
            workers[t].join();
    }
    if (phase1_failures.load() != 0)
        fail("phase 1 shared-handle concurrency failed");

    // Phase 2: Concurrent prepare_handle, infer_f32_handle, shorthand_ai_infer_typed,
    //          telemetry inspection, and short_runtime_reset + re-registration.
    std::atomic<bool> phase2_stop{false};
    std::atomic<void *> active_handle{shared_handle};
    std::atomic<int> phase2_failures{0};
    {
        std::vector<std::thread> workers;
        workers.reserve(7);

        // 2 handle prepare + infer workers
        for (int w = 0; w < 2; ++w) {
            workers.emplace_back([w, &phase2_stop, &active_handle, &phase2_failures] {
                void *last_seen = nullptr;
                int iter = 0;
                while (!phase2_stop.load(std::memory_order_acquire)) {
                    void *h = nullptr;
                    if (short_ai_prepare_handle("shared_model", "x", "y", &h) ==
                            SHORTHAND_RUNTIME_OK &&
                        h != nullptr) {
                        last_seen = h;
                    }
                    void *target = (iter % 2 == 0) ? active_handle.load(std::memory_order_acquire)
                                                   : last_seen;
                    if (target != nullptr) {
                        float in_buf[4] = {static_cast<float>(w + 1), 2.0f, 3.0f, 4.0f};
                        float out_buf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                        int out_count = 0;
                        float *dst = (iter % 3 == 0) ? in_buf : out_buf;
                        (void)short_ai_infer_f32_handle(target, in_buf, 4, dst, 4, &out_count);
                    }
                    ++iter;
                }
            });
        }

        // 2 typed multi-I/O inference workers
        for (int w = 0; w < 2; ++w) {
            workers.emplace_back([w, &phase2_stop] {
                int iter = 0;
                while (!phase2_stop.load(std::memory_order_acquire)) {
                    float in1[4] = {1.0f, 2.0f, 3.0f, static_cast<float>(w)};
                    float in2[4] = {4.0f, 3.0f, 2.0f, 1.0f};
                    float out1[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                    float out2[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                    const char *in_names_1[1] = {"x"};
                    const void *in_ptrs_1[1] = {in1};
                    const int in_counts_1[1] = {4};
                    const char *out_names_1[1] = {"y"};
                    void *out_ptrs_1[1] = {out1};
                    const int out_caps_1[1] = {4};
                    int out_counts_1[1] = {0};

                    if (iter % 2 == 0) {
                        (void)shorthand_ai_infer_typed("shared_model", 1, in_names_1, in_ptrs_1,
                                                       in_counts_1, 1, out_names_1, out_ptrs_1,
                                                       out_caps_1, out_counts_1);
                    } else {
                        const char *in_names_2[2] = {"x", "x2"};
                        const void *in_ptrs_2[2] = {in1, in2};
                        const int in_counts_2[2] = {4, 4};
                        const char *out_names_2[2] = {"y", "y2"};
                        void *out_ptrs_2[2] = {out1, out2};
                        const int out_caps_2[2] = {4, 4};
                        int out_counts_2[2] = {0, 0};
                        (void)shorthand_ai_infer_typed("shared_model", 2, in_names_2, in_ptrs_2,
                                                       in_counts_2, 2, out_names_2, out_ptrs_2,
                                                       out_caps_2, out_counts_2);
                    }
                    ++iter;
                }
            });
        }

        // 2 telemetry inspection workers
        for (int w = 0; w < 2; ++w) {
            workers.emplace_back([&phase2_stop, &phase2_failures] {
                while (!phase2_stop.load(std::memory_order_acquire)) {
                    const char *tel = short_runtime_last_infer_telemetry_json();
                    const char *req = short_runtime_infer_bridge_request_json();
                    const char *obs = short_runtime_observability_json();
                    const char *backend = short_runtime_last_infer_backend();
                    const char *reason = short_runtime_last_infer_reason();
                    if (!isJsonObject(tel) || !isJsonObject(req) || !isJsonObject(obs) ||
                        !backend || !reason) {
                        ++phase2_failures;
                        return;
                    }
                }
            });
        }

        // Control thread: reset + re-register + prepare loop
        for (int turn = 0; turn < 50; ++turn) {
            if (short_runtime_reset() != SHORTHAND_RUNTIME_OK) {
                ++phase2_failures;
                break;
            }
            registerModelAndTensors("shared_model", model_path, backend_pref);
            void *fresh = nullptr;
            if (short_ai_prepare_handle("shared_model", "x", "y", &fresh) == SHORTHAND_RUNTIME_OK &&
                fresh != nullptr) {
                active_handle.store(fresh, std::memory_order_release);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }

        phase2_stop.store(true, std::memory_order_release);
        for (auto &w : workers)
            w.join();
    }
    if (phase2_failures.load() != 0)
        fail("phase 2 reset/re-registration concurrency failed");

    // Phase 3: Stale handle after reset must return SHORTHAND_RUNTIME_INVALID_ARGUMENT.
    if (short_runtime_reset() != SHORTHAND_RUNTIME_OK)
        fail("phase 3 pre-reset failed");
    registerModelAndTensors("shared_model", model_path, backend_pref);
    void *stale_handle = nullptr;
    if (short_ai_prepare_handle("shared_model", "x", "y", &stale_handle) != SHORTHAND_RUNTIME_OK ||
        stale_handle == nullptr) {
        fail("phase 3 prepare_handle failed");
    }
    if (short_runtime_reset() != SHORTHAND_RUNTIME_OK)
        fail("phase 3 reset failed");
    float in_buf[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    float out_buf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    int out_count = -1;
    if (short_ai_infer_f32_handle(stale_handle, in_buf, 4, out_buf, 4, &out_count) !=
        SHORTHAND_RUNTIME_INVALID_ARGUMENT) {
        fail("stale handle did not return SHORTHAND_RUNTIME_INVALID_ARGUMENT");
    }

    std::cout << "PASS handle and typed concurrency stress\n";
    return 0;
}
