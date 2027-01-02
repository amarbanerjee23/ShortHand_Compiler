#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/src"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT
CXX_BIN="${CXX:-g++}"

COMMON_SRCS=(
  "${SRC_DIR}/ai_runtime/AI_Types.cpp"
  "${SRC_DIR}/ai_runtime/AI_Telemetry.cpp"
  "${SRC_DIR}/ai_runtime/AI_Backend.cpp"
  "${SRC_DIR}/ai_runtime/backends/OpenVINOBackend.cpp"
)

# ---------------------------------------------------------------------------
# 1. Unavailable build (SHORTHAND_HAS_OPENVINO=0, SHORTHAND_HAS_ONNXRUNTIME=0)
# ---------------------------------------------------------------------------
cat > "${WORK_DIR}/test_unavailable.cpp" <<'CPP'
#include "ai_runtime/backends/OpenVINOBackend.h"
#include <cassert>
#include <iostream>
#include <string>

int main() {
    using namespace shorthand::ai;
    OpenVINOBackend backend;
    const auto caps = backend.capabilities();
    assert(!caps.available);
    assert(!caps.unavailable_reason.empty());

    ModelSpec model;
    model.name = "m";
    model.path = "m.onnx";
    model.format = ModelFormat::Onnx;
    assert(!backend.canLoad(model));

    std::string err;
    InferenceConfiguration cfg;
    auto session = backend.prepare(model, cfg, err);
    assert(session == nullptr);
    assert(!err.empty());

    TensorBuffer input;
    input.spec.element_type = ElementType::Float32;
    input.spec.shape = {1, 2};
    input.spec.element_count = 2;
    input.f32_data = {1.0f, 2.0f};
    const auto res = backend.infer(model, input);
    assert(res.status == InferenceStatus::BackendUnavailable);
    assert(!res.reason.empty());
    assert(!res.telemetry_json_fragment.empty());

    std::cout << "PASS unavailable OpenVINO diagnostics\n";
    return 0;
}
CPP

"${CXX_BIN}" -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -pthread \
  -DSHORTHAND_HAS_OPENVINO=0 -DSHORTHAND_HAS_ONNXRUNTIME=0 \
  -I"${SRC_DIR}" \
  "${WORK_DIR}/test_unavailable.cpp" \
  "${COMMON_SRCS[@]}" \
  -o "${WORK_DIR}/test_unavailable"
"${WORK_DIR}/test_unavailable"

# ---------------------------------------------------------------------------
# 2. Stub ORT-EP build (OpenVINOExecutionProvider present & absent)
# ---------------------------------------------------------------------------
mkdir -p "${WORK_DIR}/stub_ort"
cat > "${WORK_DIR}/stub_ort/onnxruntime_cxx_api.h" <<'HPP'
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#define ORT_API_VERSION 18

enum OrtLoggingLevel { ORT_LOGGING_LEVEL_WARNING = 2 };
enum GraphOptimizationLevel {
    ORT_DISABLE_ALL = 0,
    ORT_ENABLE_BASIC = 1,
    ORT_ENABLE_EXTENDED = 2,
    ORT_ENABLE_ALL = 99
};
enum OrtAllocatorType { OrtArenaAllocator = 0 };
enum OrtMemType { OrtMemTypeDefault = 0 };
enum ONNXTensorElementDataType {
    ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED = 0,
    ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT = 1,
    ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32 = 6
};

struct OrtApiBase {
    const char *GetVersionString() const { return "1.30.0-stub"; }
};
inline const OrtApiBase *OrtGetApiBase() {
    static const OrtApiBase base{};
    return &base;
}

namespace stub_ort_state {
inline bool provider_available = true;
inline std::string last_device_type;
inline std::string last_num_threads;
inline int append_ov_v2_calls = 0;
inline bool throw_ort_exception_on_run = false;
inline bool emit_nan_output = false;
inline bool emit_inf_output = false;
inline bool emit_int32_output = false;
inline bool emit_non_tensor_output = false;
} // namespace stub_ort_state

namespace Ort {

class Exception : public std::runtime_error {
  public:
    explicit Exception(const std::string &msg) : std::runtime_error(msg) {}
};

inline std::vector<std::string> GetAvailableProviders() {
    if (stub_ort_state::provider_available) {
        return {"OpenVINOExecutionProvider", "CPUExecutionProvider"};
    }
    return {"CPUExecutionProvider"};
}

class Env {
  public:
    Env(OrtLoggingLevel, const char *) {}
    void DisableTelemetryEvents() {}
};

class AllocatorWithDefaultOptions {};

class AllocatedStringPtr {
  public:
    explicit AllocatedStringPtr(std::string s) : s_(std::move(s)) {}
    const char *get() const { return s_.c_str(); }
    explicit operator bool() const { return !s_.empty(); }

  private:
    std::string s_;
};

class MemoryInfo {
  public:
    static MemoryInfo CreateCpu(OrtAllocatorType, OrtMemType) { return MemoryInfo{}; }
};

class RunOptions {
  public:
    explicit RunOptions(std::nullptr_t) {}
};

class SessionOptions {
  public:
    void SetIntraOpNumThreads(int) {}
    void SetInterOpNumThreads(int) {}
    void SetGraphOptimizationLevel(GraphOptimizationLevel) {}
    void AppendExecutionProvider_OpenVINO_V2(
        const std::unordered_map<std::string, std::string> &opts) {
        ++stub_ort_state::append_ov_v2_calls;
        auto it = opts.find("device_type");
        stub_ort_state::last_device_type = (it != opts.end()) ? it->second : "";
        auto tit = opts.find("num_of_threads");
        stub_ort_state::last_num_threads = (tit != opts.end()) ? tit->second : "";
    }
};

class TensorTypeAndShapeInfo {
  public:
    TensorTypeAndShapeInfo(ONNXTensorElementDataType dtype, std::vector<int64_t> shape,
                           size_t count)
        : dtype_(dtype), shape_(std::move(shape)), count_(count) {}
    ONNXTensorElementDataType GetElementType() const { return dtype_; }
    std::vector<int64_t> GetShape() const { return shape_; }
    size_t GetElementCount() const { return count_; }

  private:
    ONNXTensorElementDataType dtype_;
    std::vector<int64_t> shape_;
    size_t count_;
};

class TypeInfo {
  public:
    explicit TypeInfo(TensorTypeAndShapeInfo info) : info_(std::move(info)) {}
    TensorTypeAndShapeInfo GetTensorTypeAndShapeInfo() const { return info_; }

  private:
    TensorTypeAndShapeInfo info_;
};

class Value {
  public:
    Value() = default;
    template <typename T>
    static Value CreateTensor(const MemoryInfo &, T *data, size_t count, const int64_t *shape,
                              size_t rank) {
        Value v;
        v.is_tensor_ = true;
        v.dtype_ = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT;
        v.shape_.assign(shape, shape + rank);
        v.f32_.assign(data, data + count);
        return v;
    }
    static Value MakeOutput(std::vector<float> data, std::vector<int64_t> shape,
                            ONNXTensorElementDataType dtype, bool is_tensor) {
        Value v;
        v.is_tensor_ = is_tensor;
        v.dtype_ = dtype;
        v.shape_ = std::move(shape);
        v.f32_ = std::move(data);
        return v;
    }
    bool IsTensor() const { return is_tensor_; }
    TensorTypeAndShapeInfo GetTensorTypeAndShapeInfo() const {
        return TensorTypeAndShapeInfo(dtype_, shape_, f32_.size());
    }
    template <typename T> const T *GetTensorData() const {
        return reinterpret_cast<const T *>(f32_.data());
    }

  private:
    bool is_tensor_ = false;
    ONNXTensorElementDataType dtype_ = ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED;
    std::vector<int64_t> shape_;
    std::vector<float> f32_;
};

class Session {
  public:
    Session(Env &, const char *path, const SessionOptions &) {
        if (!path || path[0] == '\0')
            throw Exception("empty_path");
    }
    Session(Env &, const void *bytes, size_t len, const SessionOptions &) {
        if (!bytes || len == 0)
            throw Exception("empty_bytes");
    }
    size_t GetInputCount() const { return 1; }
    size_t GetOutputCount() const { return 1; }
    AllocatedStringPtr GetInputNameAllocated(size_t, AllocatorWithDefaultOptions &) const {
        return AllocatedStringPtr("x");
    }
    AllocatedStringPtr GetOutputNameAllocated(size_t, AllocatorWithDefaultOptions &) const {
        return AllocatedStringPtr("y");
    }
    TypeInfo GetInputTypeInfo(size_t) const {
        return TypeInfo(TensorTypeAndShapeInfo(ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT, {1, 3}, 3));
    }
    TypeInfo GetOutputTypeInfo(size_t) const {
        return TypeInfo(TensorTypeAndShapeInfo(ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT, {1, 3}, 3));
    }
    std::vector<Value> Run(const RunOptions &, const char *const *, const Value *inputs, size_t,
                           const char *const *, size_t) {
        if (stub_ort_state::throw_ort_exception_on_run) {
            throw Exception("simulated_ort_ep_failure");
        }
        const auto info = inputs[0].GetTensorTypeAndShapeInfo();
        const float *in = inputs[0].GetTensorData<float>();
        std::vector<float> out(info.GetElementCount());
        for (size_t i = 0; i < out.size(); ++i) {
            out[i] = in[i] * 2.0f + 1.0f;
        }
        if (stub_ort_state::emit_nan_output && !out.empty()) {
            out[0] = std::numeric_limits<float>::quiet_NaN();
        }
        if (stub_ort_state::emit_inf_output && !out.empty()) {
            out[0] = std::numeric_limits<float>::infinity();
        }
        const auto dtype = stub_ort_state::emit_int32_output
                               ? ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32
                               : ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT;
        return {Value::MakeOutput(std::move(out), info.GetShape(), dtype,
                                  !stub_ort_state::emit_non_tensor_output)};
    }
};

} // namespace Ort
HPP

cat > "${WORK_DIR}/test_ort_ep_stub.cpp" <<'CPP'
#include "ai_runtime/backends/OpenVINOBackend.h"
#include <onnxruntime_cxx_api.h>

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>

int main() {
    using namespace shorthand::ai;
    OpenVINOBackend backend;

    // 1. Capabilities with OpenVINOExecutionProvider present
    stub_ort_state::provider_available = true;
    const auto caps = backend.capabilities();
    assert(caps.available);
    assert(caps.supports_onnx);
    assert(!caps.supports_openvino_ir);

    ModelSpec ir_model;
    ir_model.name = "ir";
    ir_model.path = "model.xml";
    ir_model.format = ModelFormat::OpenVINOIR;
    assert(!backend.canLoad(ir_model));

    ModelSpec onnx_model;
    onnx_model.name = "onnx";
    onnx_model.path = "model.onnx";
    onnx_model.format = ModelFormat::Onnx;
    assert(backend.canLoad(onnx_model));

    // Reject OpenVINO IR in prepare() and infer() with non-empty diagnostics
    std::string err;
    InferenceConfiguration cfg;
    assert(backend.prepare(ir_model, cfg, err) == nullptr);
    assert(!err.empty());

    TensorBuffer valid_in;
    valid_in.spec.element_type = ElementType::Float32;
    valid_in.spec.shape = {1, 3};
    valid_in.spec.element_count = 3;
    valid_in.f32_data = {1.0f, 2.0f, 3.0f};

    const auto ir_res = backend.infer(ir_model, valid_in);
    assert(ir_res.status == InferenceStatus::RuntimeError);
    assert(!ir_res.reason.empty());
    assert(!ir_res.telemetry_json_fragment.empty());

    // 2. Device target normalization & ORT-EP configuration
    cfg.target_device = "npu";
    cfg.threads = 4;
    auto session = backend.prepare(onnx_model, cfg, err);
    assert(session != nullptr);
    assert(err.empty());
    assert(stub_ort_state::append_ov_v2_calls == 1);
    assert(stub_ort_state::last_device_type == "NPU");
    assert(stub_ort_state::last_num_threads == "4");

    // 3. Valid execution via prepared session and direct infer()
    const auto ok_res = session->run(valid_in);
    assert(ok_res.status == InferenceStatus::Success);
    assert(ok_res.reason == "executed");
    assert(ok_res.output_f32.size() == 3);
    assert(std::fabs(ok_res.output_f32[0] - 3.0f) < 1e-6f);
    assert(std::fabs(ok_res.output_f32[1] - 5.0f) < 1e-6f);
    assert(std::fabs(ok_res.output_f32[2] - 7.0f) < 1e-6f);
    assert(!ok_res.telemetry_json_fragment.empty());

    const auto infer_res = backend.infer(onnx_model, valid_in);
    assert(infer_res.status == InferenceStatus::Success);
    assert(infer_res.output_f32 == ok_res.output_f32);

    // 4. NaN and Inf input rejection
    for (float bad : {std::numeric_limits<float>::quiet_NaN(),
                      std::numeric_limits<float>::infinity(),
                      -std::numeric_limits<float>::infinity()}) {
        TensorBuffer bad_in = valid_in;
        bad_in.f32_data[1] = bad;
        const auto r = session->run(bad_in);
        assert(r.status == InferenceStatus::InvalidInput);
        assert(r.reason == "nonfinite_float_input");
        assert(r.output_f32.empty());
        assert(!r.telemetry_json_fragment.empty());
    }

    // 5. NaN and Inf output rejection
    stub_ort_state::emit_nan_output = true;
    {
        const auto r = session->run(valid_in);
        assert(r.status == InferenceStatus::RuntimeError);
        assert(r.reason == "nonfinite_float_output");
        assert(r.output_f32.empty());
        assert(r.output_elements == 0);
        assert(!r.telemetry_json_fragment.empty());
    }
    stub_ort_state::emit_nan_output = false;

    stub_ort_state::emit_inf_output = true;
    {
        const auto r = session->run(valid_in);
        assert(r.status == InferenceStatus::RuntimeError);
        assert(r.reason == "nonfinite_float_output");
        assert(r.output_f32.empty());
        assert(r.output_elements == 0);
    }
    stub_ort_state::emit_inf_output = false;

    // 6. Ort::Exception handling
    stub_ort_state::throw_ort_exception_on_run = true;
    {
        const auto r = session->run(valid_in);
        assert(r.status == InferenceStatus::RuntimeError);
        assert(r.reason.find("simulated_ort_ep_failure") != std::string::npos);
        assert(r.output_f32.empty());
        assert(!r.telemetry_json_fragment.empty());
    }
    stub_ort_state::throw_ort_exception_on_run = false;

    // 7. Provider absent -> capabilities unavailable & non-empty errors
    stub_ort_state::provider_available = false;
    const auto unavail_caps = backend.capabilities();
    assert(!unavail_caps.available);
    assert(unavail_caps.supports_onnx);
    assert(!unavail_caps.supports_openvino_ir);
    assert(!unavail_caps.unavailable_reason.empty());
    assert(!backend.canLoad(onnx_model));
    assert(backend.prepare(onnx_model, cfg, err) == nullptr);
    assert(!err.empty());
    const auto unavail_res = backend.infer(onnx_model, valid_in);
    assert(unavail_res.status == InferenceStatus::BackendUnavailable);
    assert(!unavail_res.reason.empty());
    assert(!unavail_res.telemetry_json_fragment.empty());

    std::cout << "PASS ORT-EP OpenVINO stub execution, validation, and diagnostics\n";
    return 0;
}
CPP

"${CXX_BIN}" -std=c++17 -O1 -g -Wall -Wextra -Wpedantic -Werror -pthread \
  -fsanitize=address,undefined \
  -DSHORTHAND_HAS_OPENVINO=1 -DSHORTHAND_HAS_ONNXRUNTIME=1 \
  -I"${WORK_DIR}/stub_ort" -I"${SRC_DIR}" \
  "${WORK_DIR}/test_ort_ep_stub.cpp" \
  "${COMMON_SRCS[@]}" \
  -o "${WORK_DIR}/test_ort_ep_stub"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  "${WORK_DIR}/test_ort_ep_stub"

# ---------------------------------------------------------------------------
# 3. Real ONNX Runtime CPU headers (if available via ONNXRUNTIME_ROOT or /tmp)
# ---------------------------------------------------------------------------
ORT_ROOT="${ONNXRUNTIME_ROOT:-}"
if [[ -z "${ORT_ROOT}" && -f "/tmp/onnxruntime-cpu/include/onnxruntime_cxx_api.h" ]]; then
  ORT_ROOT="/tmp/onnxruntime-cpu"
fi
if [[ -n "${ORT_ROOT}" && -f "${ORT_ROOT}/include/onnxruntime_cxx_api.h" ]]; then
  cat > "${WORK_DIR}/test_ort_ep_real_headers.cpp" <<'CPP'
#include "ai_runtime/AI_Runtime.h"
#include "ai_runtime/backends/OpenVINOBackend.h"
#include <cassert>
#include <iostream>
#include <string>

int main() {
    using namespace shorthand::ai;
    OpenVINOBackend backend;
    const auto caps = backend.capabilities();
    // Standard CPU-only ORT SDK does not ship OpenVINOExecutionProvider
    assert(!caps.available);
    assert(caps.supports_onnx);
    assert(!caps.supports_openvino_ir);
    assert(!caps.unavailable_reason.empty());

    ModelSpec model;
    model.name = "onnx_model";
    model.path = "missing.onnx";
    model.format = ModelFormat::Onnx;
    assert(!backend.canLoad(model));

    std::string err;
    InferenceConfiguration cfg;
    assert(backend.prepare(model, cfg, err) == nullptr);
    assert(!err.empty());

    TensorBuffer input;
    input.spec.element_type = ElementType::Float32;
    input.spec.shape = {1, 2};
    input.spec.element_count = 2;
    input.f32_data = {1.0f, 2.0f};
    const auto res = backend.infer(model, input);
    assert(res.status == InferenceStatus::BackendUnavailable);
    assert(!res.reason.empty());
    assert(!res.telemetry_json_fragment.empty());

    // AIRuntime should report OpenVINO unavailable and OnnxRuntimeCPU available
    AIRuntime runtime;
    bool ov_unavailable = false;
    bool ort_cpu_available = false;
    for (const auto &c : runtime.capabilities()) {
        if (c.kind == BackendKind::OpenVINO) {
            assert(!c.available);
            assert(!c.supports_openvino_ir);
            assert(c.supports_onnx);
            assert(!c.unavailable_reason.empty());
            ov_unavailable = true;
        }
        if (c.kind == BackendKind::OnnxRuntimeCPU) {
            assert(c.available);
            ort_cpu_available = true;
        }
    }
    assert(ov_unavailable && ort_cpu_available);

    std::cout << "PASS real ORT headers OpenVINO ORT-EP build and absent-provider routing\n";
    return 0;
}
CPP

  "${CXX_BIN}" -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -pthread \
    -DSHORTHAND_HAS_OPENVINO=1 -DSHORTHAND_HAS_ONNXRUNTIME=1 \
    -DSHORTHAND_HAS_TENSORRT=0 -DSHORTHAND_HAS_LIBTORCH=0 -DSHORTHAND_HAS_LLAMACPP=0 \
    -I"${ORT_ROOT}/include" -I"${SRC_DIR}" \
    "${WORK_DIR}/test_ort_ep_real_headers.cpp" \
    "${SRC_DIR}/ai_runtime/AI_Runtime.cpp" \
    "${SRC_DIR}/ai_runtime/backends/FallbackBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/OnnxRuntimeBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/TensorRTBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/LibTorchBackend.cpp" \
    "${SRC_DIR}/ai_runtime/backends/LlamaCppBackend.cpp" \
    "${COMMON_SRCS[@]}" \
    -L"${ORT_ROOT}/lib" -Wl,-rpath,"${ORT_ROOT}/lib" -lonnxruntime \
    -o "${WORK_DIR}/test_ort_ep_real_headers"
  "${WORK_DIR}/test_ort_ep_real_headers"
fi

# ---------------------------------------------------------------------------
# 4. Native OpenVINO stub: InferRequest pool concurrency (TSan + ASan/UBSan),
#    RAII exception return, and float32 finiteness checks
# ---------------------------------------------------------------------------
mkdir -p "${WORK_DIR}/stub_ov/openvino"
cat > "${WORK_DIR}/stub_ov/openvino/openvino.hpp" <<'HPP'
#pragma once
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace stub_ov_state {
inline std::atomic<int> created_requests{0};
inline std::atomic<int> active_infer_calls{0};
inline std::atomic<bool> throw_ov_exception{false};
inline std::atomic<bool> emit_nan_output{false};
inline std::atomic<bool> emit_inf_output{false};
} // namespace stub_ov_state

namespace ov {

class Exception : public std::runtime_error {
  public:
    explicit Exception(const std::string &msg) : std::runtime_error(msg) {}
};

using Shape = std::vector<size_t>;
using AnyMap = std::map<std::string, int32_t>;

namespace element {
constexpr int f32 = 1;
}

struct InferenceNumThreadsProperty {
    const char *name() const { return "INFERENCE_NUM_THREADS"; }
};
inline const InferenceNumThreadsProperty inference_num_threads{};

struct Version {
    const char *buildNumber = "2024.4-stub";
};
inline Version get_openvino_version() { return Version{}; }

class Tensor {
  public:
    Tensor() = default;
    Tensor(int, Shape shape, float *ptr) : shape_(std::move(shape)) {
        size_t n = 1;
        for (size_t d : shape_)
            n *= d;
        data_.assign(ptr, ptr + n);
    }
    explicit Tensor(std::vector<float> data, Shape shape)
        : shape_(std::move(shape)), data_(std::move(data)) {}
    template <typename T> const float *data() const { return data_.data(); }
    size_t get_size() const { return data_.size(); }
    const Shape &get_shape() const { return shape_; }

  private:
    Shape shape_;
    std::vector<float> data_;
};

class InferRequest {
  public:
    InferRequest() = default;
    explicit InferRequest(int id) : state_(std::make_shared<State>(id)) {}

    void set_input_tensor(const Tensor &t) {
        if (!state_)
            throw Exception("null_infer_request");
        // Detect unsynchronized concurrent mutation of the same InferRequest!
        if (state_->in_use.exchange(true, std::memory_order_acq_rel)) {
            std::abort();
        }
        state_->input = t;
    }

    void infer() {
        if (!state_)
            throw Exception("null_infer_request");
        stub_ov_state::active_infer_calls.fetch_add(1, std::memory_order_relaxed);
        // Yield briefly to encourage thread interleaving under TSan
        std::this_thread::yield();
        if (stub_ov_state::throw_ov_exception.load(std::memory_order_acquire)) {
            stub_ov_state::active_infer_calls.fetch_sub(1, std::memory_order_relaxed);
            state_->in_use.store(false, std::memory_order_release);
            throw Exception("simulated_ov_infer_failure");
        }
        const float *in = state_->input.data<const float>();
        const size_t n = state_->input.get_size();
        std::vector<float> out(n);
        for (size_t i = 0; i < n; ++i) {
            out[i] = in[i] * 3.0f - 0.5f;
        }
        if (stub_ov_state::emit_nan_output.load(std::memory_order_acquire) && !out.empty()) {
            out[0] = std::numeric_limits<float>::quiet_NaN();
        }
        if (stub_ov_state::emit_inf_output.load(std::memory_order_acquire) && !out.empty()) {
            out[0] = std::numeric_limits<float>::infinity();
        }
        state_->output = Tensor(std::move(out), state_->input.get_shape());
        stub_ov_state::active_infer_calls.fetch_sub(1, std::memory_order_relaxed);
    }

    Tensor get_output_tensor() {
        if (!state_)
            throw Exception("null_infer_request");
        Tensor out = state_->output;
        state_->in_use.store(false, std::memory_order_release);
        return out;
    }

  private:
    struct State {
        explicit State(int i) : id(i) {}
        int id;
        std::atomic<bool> in_use{false};
        Tensor input;
        Tensor output;
    };
    std::shared_ptr<State> state_;
};

class Port {
  public:
    explicit Port(Shape s) : shape_(std::move(s)) {}
    const Shape &get_shape() const { return shape_; }

  private:
    Shape shape_;
};

class CompiledModel {
  public:
    InferRequest create_infer_request() {
        const int id = stub_ov_state::created_requests.fetch_add(1, std::memory_order_relaxed);
        return InferRequest(id);
    }
    Port input() const { return Port({1, 4}); }
    Port output() const { return Port({1, 4}); }
};

class Model {};

class Core {
  public:
    std::shared_ptr<Model> read_model(const std::string &path) {
        if (path.empty())
            throw Exception("empty_model_path");
        return std::make_shared<Model>();
    }
    CompiledModel compile_model(const std::shared_ptr<Model> &, const std::string &,
                                const AnyMap &) {
        return CompiledModel{};
    }
};

} // namespace ov
HPP

cat > "${WORK_DIR}/test_native_ov_hardening.cpp" <<'CPP'
#include "ai_runtime/backends/OpenVINOBackend.h"
#include <openvino/openvino.hpp>

#include <atomic>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <thread>
#include <vector>

int main() {
    using namespace shorthand::ai;
    OpenVINOBackend backend;
    const auto caps = backend.capabilities();
    assert(caps.available);
    assert(caps.supports_onnx);
    assert(caps.supports_openvino_ir);

    ModelSpec model;
    model.name = "ov_ir";
    model.path = "model.xml";
    model.format = ModelFormat::OpenVINOIR;

    InferenceConfiguration cfg;
    cfg.target_device = "cpu";
    cfg.threads = 2;
    std::string err;
    auto session = backend.prepare(model, cfg, err);
    assert(session != nullptr);
    assert(err.empty());
    // Requests are created on demand, so pool starts empty before first run()
    assert(stub_ov_state::created_requests.load() == 0);

    // 1. Concurrent stress test on one shared PreparedInference
    constexpr int kThreads = 8;
    constexpr int kIterations = 50;
    std::atomic<int> failures{0};
    std::vector<std::thread> workers;
    workers.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t) {
        workers.emplace_back([&, t]() {
            for (int iter = 0; iter < kIterations; ++iter) {
                TensorBuffer in;
                in.spec.element_type = ElementType::Float32;
                in.spec.shape = {1, 4};
                in.spec.element_count = 4;
                const float base = static_cast<float>(t * 100 + iter);
                in.f32_data = {base, base + 1.0f, base + 2.0f, base + 3.0f};
                const auto res = session->run(in);
                if (res.status != InferenceStatus::Success || res.output_f32.size() != 4) {
                    failures.fetch_add(1);
                    return;
                }
                for (size_t i = 0; i < 4; ++i) {
                    const float expected = in.f32_data[i] * 3.0f - 0.5f;
                    if (std::fabs(res.output_f32[i] - expected) > 1e-4f) {
                        failures.fetch_add(1);
                        return;
                    }
                }
            }
        });
    }
    for (auto &w : workers)
        w.join();
    assert(failures.load() == 0);
    // Pool must reuse requests: total created <= number of concurrent threads
    const int created_after_stress = stub_ov_state::created_requests.load();
    assert(created_after_stress >= 1 && created_after_stress <= kThreads);

    // 2. RAII pool return on ov::Exception
    TensorBuffer valid_in;
    valid_in.spec.element_type = ElementType::Float32;
    valid_in.spec.shape = {1, 4};
    valid_in.spec.element_count = 4;
    valid_in.f32_data = {1.0f, 2.0f, 3.0f, 4.0f};

    stub_ov_state::throw_ov_exception.store(true);
    {
        const auto res = session->run(valid_in);
        assert(res.status == InferenceStatus::RuntimeError);
        assert(res.reason.find("simulated_ov_infer_failure") != std::string::npos);
        assert(res.output_f32.empty());
        assert(!res.telemetry_json_fragment.empty());
    }
    stub_ov_state::throw_ov_exception.store(false);
    // Subsequent sequential call must reuse pooled request (no new request created)
    {
        const auto res = session->run(valid_in);
        assert(res.status == InferenceStatus::Success);
        assert(stub_ov_state::created_requests.load() == created_after_stress);
    }

    // 3. NaN and Inf input rejection
    for (float bad : {std::numeric_limits<float>::quiet_NaN(),
                      std::numeric_limits<float>::infinity(),
                      -std::numeric_limits<float>::infinity()}) {
        TensorBuffer bad_in = valid_in;
        bad_in.f32_data[2] = bad;
        const auto res = session->run(bad_in);
        assert(res.status == InferenceStatus::InvalidInput);
        assert(res.reason == "nonfinite_float_input");
        assert(res.output_f32.empty());
        assert(!res.telemetry_json_fragment.empty());
    }

    // 4. NaN and Inf output rejection
    stub_ov_state::emit_nan_output.store(true);
    {
        const auto res = session->run(valid_in);
        assert(res.status == InferenceStatus::RuntimeError);
        assert(res.reason == "nonfinite_float_output");
        assert(res.output_f32.empty());
        assert(res.output_elements == 0);
        assert(!res.telemetry_json_fragment.empty());
    }
    stub_ov_state::emit_nan_output.store(false);

    stub_ov_state::emit_inf_output.store(true);
    {
        const auto res = session->run(valid_in);
        assert(res.status == InferenceStatus::RuntimeError);
        assert(res.reason == "nonfinite_float_output");
        assert(res.output_f32.empty());
        assert(res.output_elements == 0);
    }
    stub_ov_state::emit_inf_output.store(false);

    std::cout << "PASS native OpenVINO InferRequest pool concurrency, RAII exception return, and finiteness checks (created="
              << created_after_stress << ")\n";
    return 0;
}
CPP

# Run under ThreadSanitizer
"${CXX_BIN}" -std=c++17 -O1 -g -Wall -Wextra -Wpedantic -Werror -pthread \
  -fsanitize=thread \
  -DSHORTHAND_HAS_OPENVINO=1 -DSHORTHAND_HAS_ONNXRUNTIME=0 \
  -I"${WORK_DIR}/stub_ov" -I"${SRC_DIR}" \
  "${WORK_DIR}/test_native_ov_hardening.cpp" \
  "${COMMON_SRCS[@]}" \
  -o "${WORK_DIR}/test_native_ov_tsan"
TSAN_OPTIONS=halt_on_error=1 "${WORK_DIR}/test_native_ov_tsan"

# Run under AddressSanitizer + UndefinedBehaviorSanitizer
"${CXX_BIN}" -std=c++17 -O1 -g -Wall -Wextra -Wpedantic -Werror -pthread \
  -fsanitize=address,undefined \
  -DSHORTHAND_HAS_OPENVINO=1 -DSHORTHAND_HAS_ONNXRUNTIME=0 \
  -I"${WORK_DIR}/stub_ov" -I"${SRC_DIR}" \
  "${WORK_DIR}/test_native_ov_hardening.cpp" \
  "${COMMON_SRCS[@]}" \
  -o "${WORK_DIR}/test_native_ov_asan"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  "${WORK_DIR}/test_native_ov_asan"

echo "PASS OpenVINO ORT-EP execution and native session hardening suite"
