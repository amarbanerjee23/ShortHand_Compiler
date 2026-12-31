#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/src"
BUILD_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/build"
RUNTIME_LIB="${BUILD_DIR}/libshorthand_runtime.a"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

make -C "${SRC_DIR}" runtime_lib >/tmp/shorthand_runtime_state_make.out 2>&1 || {
  cat /tmp/shorthand_runtime_state_make.out >&2 || true
  exit 1
}

cat > "${WORK_DIR}/runtime_state_thread_safety.cpp" <<'CPP'
#include "runtime/ShorthandRuntime.h"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {
[[noreturn]] void fail(int code, const std::string &message) {
    std::cerr << "error: " << message << "\n";
    std::exit(code);
}

void require(bool condition, int code, const std::string &message) {
    if (!condition) fail(code, message);
}

bool contains(const std::string &value, const std::string &needle) {
    return value.find(needle) != std::string::npos;
}
}

int main() {
    constexpr int kThreads = 8;
    require(short_runtime_reset() == SHORTHAND_RUNTIME_OK, 1, "initial reset failed");

    std::atomic<int> registration_failures{0};
    std::vector<std::thread> workers;
    workers.reserve(kThreads);
    for (int i = 0; i < kThreads; ++i) {
        workers.emplace_back([i, &registration_failures] {
            const std::string suffix = std::to_string(i);
            const std::string model = "model_" + suffix;
            const std::string input = "input_" + suffix;
            const std::string output = "output_" + suffix;
            const std::string contract = "contract_" + suffix;
            const std::string workload = "workload_" + suffix;

            if (short_ai_register_model(model.c_str(), "onnx", "models/not_present.onnx",
                                        "inference", "float32", "1", "1", "fallback") != SHORTHAND_RUNTIME_OK) {
                ++registration_failures;
            }
            if (short_ai_register_tensor(input.c_str(), "float32", "1", "1", "1") != SHORTHAND_RUNTIME_OK) {
                ++registration_failures;
            }
            if (short_ai_register_tensor(output.c_str(), "float32", "1", "1", "1") != SHORTHAND_RUNTIME_OK) {
                ++registration_failures;
            }
            if (short_greenai_register_contract(contract.c_str(), "inference", "completed",
                                                "runtime", "measured", "declared",
                                                "location_based", "candidate_only") != SHORTHAND_RUNTIME_OK) {
                ++registration_failures;
            }
            if (short_greenai_record_measurement(workload.c_str(), "fallback", "1", "10", "1") != SHORTHAND_RUNTIME_OK) {
                ++registration_failures;
            }
        });
    }
    for (auto &worker : workers) worker.join();

    require(registration_failures.load() == 0, 2, "concurrent registration returned failures");
    require(short_runtime_model_count() == kThreads, 3, "model count is not linearizable");
    require(short_runtime_tensor_count() == kThreads * 2, 4, "tensor count is not linearizable");
    require(short_runtime_contract_count() == kThreads, 5, "contract count is not linearizable");
    require(short_runtime_measurement_count() == kThreads, 6, "measurement count is not linearizable");

    std::atomic<int> inference_failures{0};
    workers.clear();
    for (int i = 0; i < kThreads; ++i) {
        workers.emplace_back([i, &inference_failures] {
            const std::string suffix = std::to_string(i);
            const std::string model = "model_" + suffix;
            const std::string input = "input_" + suffix;
            const std::string output = "output_" + suffix;
            const int status = short_ai_infer(model.c_str(), input.c_str(), output.c_str());
            if (status != SHORTHAND_RUNTIME_NOT_EXECUTED) ++inference_failures;
        });
    }
    for (auto &worker : workers) worker.join();

    require(inference_failures.load() == 0, 7, "concurrent fallback inference returned an unexpected status");
    require(short_runtime_infer_count() == kThreads, 8, "inference count mismatch");
    require(short_runtime_infer_not_executed_count() == kThreads, 9, "not-executed count mismatch");
    require(short_runtime_infer_success_count() == 0, 10, "fallback path reported success");

    std::atomic<int> snapshot_failures{0};
    workers.clear();
    for (int i = 0; i < 4; ++i) {
        workers.emplace_back([&snapshot_failures] {
            for (int iteration = 0; iteration < 100; ++iteration) {
                const std::string observability = short_runtime_observability_json();
                const std::string prometheus = short_runtime_prometheus_metrics();
                const std::string otlp = short_runtime_otlp_spans_json();
                const std::string telemetry = short_runtime_last_infer_telemetry_json();
                if (!contains(observability, "shorthand.runtime.observability.v1") ||
                    !contains(prometheus, "shorthand_runtime_infer_total") ||
                    !contains(otlp, "shorthand.runtime.otlp_spans.v1") ||
                    !contains(telemetry, "shorthand.runtime.infer_telemetry.v1")) {
                    ++snapshot_failures;
                    return;
                }
            }
        });
    }
    for (auto &worker : workers) worker.join();
    require(snapshot_failures.load() == 0, 11, "concurrent evidence snapshot was malformed");

    std::atomic<bool> captured{false};
    std::atomic<bool> changed{false};
    std::atomic<int> pointer_failures{0};
    std::thread snapshot_owner([&] {
        const char *reason_pointer = short_runtime_last_infer_reason();
        const std::string expected = reason_pointer ? reason_pointer : "";
        captured.store(true, std::memory_order_release);
        while (!changed.load(std::memory_order_acquire)) std::this_thread::yield();
        if (reason_pointer == nullptr || std::string(reason_pointer) != expected) ++pointer_failures;
    });
    std::thread state_changer([&] {
        while (!captured.load(std::memory_order_acquire)) std::this_thread::yield();
        (void)short_ai_infer("", "", "");
        changed.store(true, std::memory_order_release);
    });
    snapshot_owner.join();
    state_changer.join();
    require(pointer_failures.load() == 0, 12, "another thread invalidated a string snapshot");

    std::atomic<int> reset_reader_failures{0};
    workers.clear();
    for (int i = 0; i < 4; ++i) {
        workers.emplace_back([&reset_reader_failures] {
            for (int iteration = 0; iteration < 100; ++iteration) {
                const char *json = short_runtime_observability_json();
                if (json == nullptr || !contains(json, "shorthand.runtime.observability.v1")) {
                    ++reset_reader_failures;
                    return;
                }
            }
        });
    }
    workers.emplace_back([] { (void)short_runtime_reset(); });
    for (auto &worker : workers) worker.join();
    require(reset_reader_failures.load() == 0, 13, "reset raced with an invalid observability snapshot");

    require(short_runtime_reset() == SHORTHAND_RUNTIME_OK, 14, "final reset failed");
    require(short_runtime_model_count() == 0, 15, "models remained after reset");
    require(short_runtime_tensor_count() == 0, 16, "tensors remained after reset");
    require(short_runtime_contract_count() == 0, 17, "contracts remained after reset");
    require(short_runtime_measurement_count() == 0, 18, "measurements remained after reset");
    require(short_runtime_infer_count() == 0, 19, "inference counters remained after reset");

    // Shape overflow and strict CSV / total_elements validation regressions.
    require(short_ai_register_model("shape_guard_model", "onnx", "models/not_present.onnx",
                                    "inference", "float32", "1", "1", "fallback") == SHORTHAND_RUNTIME_OK,
            20, "shape guard model registration failed");
    require(short_ai_register_tensor("good_out", "float32", "1", "1", "1") == SHORTHAND_RUNTIME_OK,
            21, "good_out registration failed");

    float in_buf[2] = {1.0f, 2.0f};
    float out_buf[2] = {0.0f, 0.0f};
    int out_count = -1;

    const char *bad_shapes[] = {
        "3037000500,3037000500",
        "3,6148914691236517206",
        "9223372036854775807,2",
        "9223372036854775808",
        "2,3,",
        "1,2abc",
        "1,0"
    };
    for (const char *bad_shape : bad_shapes) {
        require(short_ai_register_tensor("bad_shape_in", "float32", bad_shape, "2", "") == SHORTHAND_RUNTIME_OK,
                22, "bad_shape_in registration failed");
        require(short_ai_infer("shape_guard_model", "bad_shape_in", "good_out") == SHORTHAND_RUNTIME_INVALID_INPUT,
                23, std::string("short_ai_infer accepted invalid/overflowing shape: ") + bad_shape);
        require(short_ai_infer_f32("shape_guard_model", "bad_shape_in", in_buf, 2,
                                   "good_out", out_buf, 2, &out_count) == SHORTHAND_RUNTIME_INVALID_INPUT,
                24, std::string("short_ai_infer_f32 accepted invalid/overflowing shape: ") + bad_shape);
    }

    const char *bad_totals[] = {"1abc", "9223372036854775808", "not_a_number", "0", "-4"};
    for (const char *bad_total : bad_totals) {
        require(short_ai_register_tensor("bad_total_in", "float32", "1,1", "2", bad_total) == SHORTHAND_RUNTIME_OK,
                25, "bad_total_in registration failed");
        require(short_ai_infer_f32("shape_guard_model", "bad_total_in", in_buf, 1,
                                   "good_out", out_buf, 2, &out_count) == SHORTHAND_RUNTIME_INVALID_INPUT,
                26, std::string("short_ai_infer_f32 accepted malformed total_elements: ") + bad_total);
    }

    require(short_runtime_reset() == SHORTHAND_RUNTIME_OK, 27, "post-shape-guard reset failed");

    std::cout << "RUNTIME_STATE context=process_wide synchronization=serialized_public_abi\n";
    std::cout << "RUNTIME_STATE string_snapshots=thread_local tenant_isolation=process_boundary\n";
    std::cout << "PASS runtime state isolation and thread-safety gate\n";
    return 0;
}
CPP

${CXX:-g++} -std=c++17 -Wall -Wextra -Wpedantic -pthread \
  -I"${SRC_DIR}" \
  "${WORK_DIR}/runtime_state_thread_safety.cpp" \
  "${RUNTIME_LIB}" \
  -o "${WORK_DIR}/runtime_state_thread_safety"

"${WORK_DIR}/runtime_state_thread_safety" \
  >/tmp/shorthand_runtime_state_thread_safety.out \
  2>/tmp/shorthand_runtime_state_thread_safety.err

grep -q 'PASS runtime state isolation and thread-safety gate' /tmp/shorthand_runtime_state_thread_safety.out
grep -q 'context=process_wide synchronization=serialized_public_abi' /tmp/shorthand_runtime_state_thread_safety.out
grep -q 'string_snapshots=thread_local tenant_isolation=process_boundary' /tmp/shorthand_runtime_state_thread_safety.out

cat > "${WORK_DIR}/ffi_exception_containment.cpp" <<'CPP'
#include "runtime/ShorthandRuntime.h"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

static_assert(noexcept(short_runtime_reset()), "short_runtime_reset must be noexcept");
static_assert(noexcept(short_runtime_model_count()), "short_runtime_model_count must be noexcept");
static_assert(noexcept(short_runtime_last_infer_backend()), "short_runtime_last_infer_backend must be noexcept");
static_assert(noexcept(short_ai_infer_f32(nullptr, nullptr, nullptr, 0, nullptr, nullptr, 0, nullptr)),
              "short_ai_infer_f32 must be noexcept");

extern "C" {
int shimpl_runtime_reset(void) { throw std::runtime_error("reset_boom"); }
int shimpl_runtime_model_count(void) { throw std::runtime_error("model_count_boom"); }
int shimpl_runtime_tensor_count(void) { throw 42; }
int shimpl_runtime_contract_count(void) { throw std::bad_alloc(); }
int shimpl_runtime_measurement_count(void) { throw std::runtime_error("measurement_count_boom"); }
int shimpl_runtime_infer_count(void) { throw std::runtime_error("infer_count_boom"); }
int shimpl_runtime_infer_success_count(void) { throw std::runtime_error("infer_success_boom"); }
int shimpl_runtime_infer_not_executed_count(void) { throw std::runtime_error("infer_not_executed_boom"); }
int shimpl_runtime_infer_backend_unavailable_count(void) { throw std::runtime_error("infer_unavailable_boom"); }
int shimpl_runtime_infer_invalid_input_count(void) { throw std::runtime_error("infer_invalid_boom"); }
int shimpl_runtime_last_infer_status(void) { throw std::runtime_error("last_status_boom"); }
const char *shimpl_runtime_last_infer_backend(void) { throw std::runtime_error("backend_boom"); }
const char *shimpl_runtime_last_infer_reason(void) { throw 99; }
const char *shimpl_runtime_last_infer_telemetry_json(void) { throw std::bad_alloc(); }
const char *shimpl_runtime_infer_bridge_request_json(void) { throw std::runtime_error("bridge_boom"); }
const char *shimpl_runtime_observability_json(void) { throw std::runtime_error("obs_boom"); }
const char *shimpl_runtime_prometheus_metrics(void) { throw std::runtime_error("prom_boom"); }
const char *shimpl_runtime_otlp_spans_json(void) { throw std::runtime_error("otlp_boom"); }
int shimpl_ai_register_model(const char *, const char *, const char *, const char *,
                             const char *, const char *, const char *, const char *) {
    throw std::runtime_error("register_model_boom");
}
int shimpl_ai_register_tensor(const char *, const char *, const char *, const char *, const char *) {
    throw std::runtime_error("register_tensor_boom");
}
int shimpl_greenai_register_contract(const char *, const char *, const char *, const char *,
                                     const char *, const char *, const char *, const char *) {
    throw std::runtime_error("register_contract_boom");
}
int shimpl_greenai_record_measurement(const char *, const char *, const char *, const char *, const char *) {
    throw std::runtime_error("record_measurement_boom");
}
int shimpl_ai_infer(const char *, const char *, const char *) {
    throw std::runtime_error("ai_infer_boom");
}
int shimpl_ai_infer_f32(const char *, const char *, const float *, int,
                        const char *, float *, int, int *) {
    throw std::bad_alloc();
}
int shimpl_ai_prepare_handle(const char *, const char *, const char *, void **) {
    throw std::runtime_error("prepare_handle_boom");
}
int shimpl_ai_infer_f32_handle(void *, const float *, int, float *, int, int *) {
    throw std::bad_alloc();
}
int shimpl_ai_infer_legacy(const char *, const char *, const char *) {
    throw 7;
}
int shimpl_ai_infer_typed(const char *, int, const char *const *, const void *const *,
                          const int *, int, const char *const *, void *const *, const int *,
                          int *) {
    throw std::runtime_error("infer_typed_boom");
}
}

namespace {
void require(bool condition, int code, const char *message) {
    if (!condition) {
        std::cerr << "error: " << message << "\n";
        std::exit(code);
    }
}
} // namespace

int main() {
    require(short_runtime_reset() == SHORTHAND_RUNTIME_RUNTIME_ERROR, 1, "reset did not contain exception");
    require(short_runtime_last_infer_status() == SHORTHAND_RUNTIME_RUNTIME_ERROR, 2, "last_infer_status did not contain exception");
    require(short_ai_register_model("m", "onnx", "p", "t", "fp32", "1", "1", "cpu") == SHORTHAND_RUNTIME_RUNTIME_ERROR, 3, "register_model did not contain exception");
    require(short_ai_register_tensor("t", "fp32", "1", "1", "1") == SHORTHAND_RUNTIME_RUNTIME_ERROR, 4, "register_tensor did not contain exception");
    require(short_greenai_register_contract("c", "u", "s", "b", "m", "d", "f", "mode") == SHORTHAND_RUNTIME_RUNTIME_ERROR, 5, "register_contract did not contain exception");
    require(short_greenai_record_measurement("w", "b", "1", "1", "1") == SHORTHAND_RUNTIME_RUNTIME_ERROR, 6, "record_measurement did not contain exception");
    require(short_ai_infer("m", "i", "o") == SHORTHAND_RUNTIME_RUNTIME_ERROR, 7, "ai_infer did not contain exception");
    float v = 1.0f;
    int out_count = 0;
    require(short_ai_infer_f32("m", "i", &v, 1, "o", &v, 1, &out_count) == SHORTHAND_RUNTIME_RUNTIME_ERROR, 8, "ai_infer_f32 did not contain exception");
    void *handle = nullptr;
    require(short_ai_prepare_handle("m", "i", "o", &handle) == SHORTHAND_RUNTIME_RUNTIME_ERROR, 20, "ai_prepare_handle did not contain exception");
    require(short_ai_infer_f32_handle(handle, &v, 1, &v, 1, &out_count) == SHORTHAND_RUNTIME_RUNTIME_ERROR, 21, "ai_infer_f32_handle did not contain exception");
    require(short_ai_infer_legacy("m", "1", "1.0") == SHORTHAND_RUNTIME_RUNTIME_ERROR, 9, "ai_infer_legacy did not contain exception");
    const char *in_name = "i";
    const void *in_ptr = &v;
    int in_cnt = 1;
    const char *out_name = "o";
    void *out_ptr = &v;
    int out_cap = 1;
    require(shorthand_ai_infer_typed("m", 1, &in_name, &in_ptr, &in_cnt, 1, &out_name, &out_ptr, &out_cap, &out_count) == SHORTHAND_RUNTIME_RUNTIME_ERROR, 22, "ai_infer_typed did not contain exception");

    require(short_runtime_model_count() == 0, 10, "model_count did not return 0");
    require(short_runtime_tensor_count() == 0, 11, "tensor_count did not return 0");
    require(short_runtime_contract_count() == 0, 12, "contract_count did not return 0");
    require(short_runtime_measurement_count() == 0, 13, "measurement_count did not return 0");
    require(short_runtime_infer_count() == 0, 14, "infer_count did not return 0");
    require(short_runtime_infer_success_count() == 0, 15, "infer_success_count did not return 0");
    require(short_runtime_infer_not_executed_count() == 0, 16, "infer_not_executed_count did not return 0");
    require(short_runtime_infer_backend_unavailable_count() == 0, 17, "infer_backend_unavailable_count did not return 0");
    require(short_runtime_infer_invalid_input_count() == 0, 18, "infer_invalid_input_count did not return 0");

    const char *snapshots[] = {
        short_runtime_last_infer_backend(),
        short_runtime_last_infer_reason(),
        short_runtime_last_infer_telemetry_json(),
        short_runtime_infer_bridge_request_json(),
        short_runtime_observability_json(),
        short_runtime_prometheus_metrics(),
        short_runtime_otlp_spans_json()
    };
    for (const char *snap : snapshots) {
        require(snap != nullptr && std::strcmp(snap, "") == 0, 19, "snapshot did not return static empty string");
    }
    return 0;
}
CPP

${CXX:-g++} -std=c++17 -Wall -Wextra -Wpedantic -pthread \
  -I"${SRC_DIR}" \
  "${SRC_DIR}/runtime/RuntimeThreadSafeFacade.cpp" \
  "${WORK_DIR}/ffi_exception_containment.cpp" \
  -o "${WORK_DIR}/ffi_exception_containment"

"${WORK_DIR}/ffi_exception_containment"

public_symbol_count="$(nm -g --defined-only "${RUNTIME_LIB}" | awk '{print $NF}' | grep '^short_' | sort -u | wc -l | tr -d ' ')"
if [[ "${public_symbol_count}" != "27" ]]; then
  echo "error: synchronized runtime changed the frozen ABI v1.1 symbol count: ${public_symbol_count}" >&2
  nm -g --defined-only "${RUNTIME_LIB}" >&2 || true
  exit 1
fi

cat /tmp/shorthand_runtime_state_thread_safety.out
