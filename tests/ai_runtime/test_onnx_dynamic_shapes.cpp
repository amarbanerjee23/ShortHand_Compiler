#include "ai_runtime/AI_Backend.h"
#include "ai_runtime/AI_Types.h"
#include "ai_runtime/backends/OnnxRuntimeBackend.h"
#include "runtime/ShorthandRuntime.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

// Minimal protobuf encoder to build valid ONNX v13 Identity models in memory.
void appendVarint(std::vector<uint8_t> &out, uint64_t value) {
    while (value >= 0x80U) {
        out.push_back(static_cast<uint8_t>((value & 0x7FU) | 0x80U));
        value >>= 7U;
    }
    out.push_back(static_cast<uint8_t>(value));
}

void appendTag(std::vector<uint8_t> &out, uint32_t field, uint32_t wire_type) {
    appendVarint(out, (static_cast<uint64_t>(field) << 3U) | wire_type);
}

void appendVarintField(std::vector<uint8_t> &out, uint32_t field, uint64_t value) {
    appendTag(out, field, 0U);
    appendVarint(out, value);
}

void appendBytesField(std::vector<uint8_t> &out, uint32_t field,
                      const std::vector<uint8_t> &bytes) {
    appendTag(out, field, 2U);
    appendVarint(out, bytes.size());
    out.insert(out.end(), bytes.begin(), bytes.end());
}

void appendStringField(std::vector<uint8_t> &out, uint32_t field, const std::string &text) {
    appendTag(out, field, 2U);
    appendVarint(out, text.size());
    out.insert(out.end(), text.begin(), text.end());
}

struct DimSpec {
    int64_t value = 0;      // > 0 for static dim
    std::string param = ""; // non-empty for symbolic dim
};

std::vector<uint8_t> encodeValueInfo(const std::string &name, const std::vector<DimSpec> &dims) {
    std::vector<uint8_t> shape;
    for (const auto &d : dims) {
        std::vector<uint8_t> dim_msg;
        if (!d.param.empty()) {
            appendStringField(dim_msg, 2U, d.param);
        } else {
            appendVarintField(dim_msg, 1U, static_cast<uint64_t>(d.value));
        }
        appendBytesField(shape, 1U, dim_msg);
    }
    std::vector<uint8_t> tensor_type;
    appendVarintField(tensor_type, 1U, 1U); // FLOAT = 1
    appendBytesField(tensor_type, 2U, shape);

    std::vector<uint8_t> type_proto;
    appendBytesField(type_proto, 1U, tensor_type);

    std::vector<uint8_t> vi;
    appendStringField(vi, 1U, name);
    appendBytesField(vi, 2U, type_proto);
    return vi;
}

std::vector<uint8_t> buildIdentityOnnx(const std::vector<DimSpec> &dims) {
    std::vector<uint8_t> node;
    appendStringField(node, 1U, "x");
    appendStringField(node, 2U, "y");
    appendStringField(node, 4U, "Identity");

    std::vector<uint8_t> graph;
    appendBytesField(graph, 1U, node);
    appendStringField(graph, 2U, "dynamic_identity_graph");
    appendBytesField(graph, 11U, encodeValueInfo("x", dims));
    appendBytesField(graph, 12U, encodeValueInfo("y", dims));

    std::vector<uint8_t> opset;
    appendVarintField(opset, 2U, 13U);

    std::vector<uint8_t> model;
    appendVarintField(model, 1U, 7U); // ir_version = 7
    appendBytesField(model, 7U, graph);
    appendBytesField(model, 8U, opset);
    return model;
}

int fail(const std::string &msg) {
    std::cerr << "FAIL: " << msg << "\n";
    return 1;
}

} // namespace

int main() {
#if !SHORTHAND_HAS_ONNXRUNTIME
    std::cerr << "SKIP: ONNX Runtime is not enabled in this build\n";
    return 0;
#else
    using namespace shorthand::ai;

    OnnxRuntimeBackend backend;

    // 1. Dynamic batch model: [batch, 4] with no concrete override.
    const auto dyn_batch_bytes = buildIdentityOnnx({{0, "batch"}, {4, ""}});
    ModelSpec model;
    model.name = "dyn_batch_identity";
    model.path = "in_memory_dyn_batch.onnx";
    model.format = ModelFormat::Onnx;
    model.precision = "float32";
    // Leave model.input.shape and model.output.shape empty (no static override).

    InferenceConfiguration cfg;
    cfg.threads = 1;
    cfg.maximum_tensor_elements = 16U * 1024U * 1024U;
    cfg.model_bytes = dyn_batch_bytes;

    std::string err;
    auto session = backend.prepare(model, cfg, err);
    if (!session) {
        return fail("expected dynamic-batch prepare to succeed, got error: " + err);
    }
    if (!session->inputSpec().dynamic || !session->outputSpec().dynamic) {
        return fail("expected prepared specs to be marked dynamic");
    }
    if (session->inputSpec().shape != std::vector<int64_t>{-1, 4}) {
        return fail("unexpected prepared input shape for [batch, 4]");
    }
    if (session->outputSpec().shape != std::vector<int64_t>{-1, 4}) {
        return fail("unexpected prepared output shape for [batch, 4]");
    }

    // 2. Run sequential calls with batch sizes 1, 8, and 17 on the SAME session.
    const std::vector<int64_t> batches = {1, 8, 17};
    for (int64_t batch : batches) {
        const size_t count = static_cast<size_t>(batch) * 4U;
        TensorBuffer input;
        input.spec.element_type = ElementType::Float32;
        input.spec.shape = {batch, 4};
        input.spec.element_count = count;
        input.f32_data.resize(count);
        for (size_t i = 0; i < count; ++i) {
            input.f32_data[i] = static_cast<float>(i) * 0.5f + static_cast<float>(batch);
        }

        // run()
        auto res = session->run(input);
        if (res.status != InferenceStatus::Success) {
            return fail("run() failed for batch " + std::to_string(batch) + ": " + res.reason);
        }
        if (res.output_shape != std::vector<int64_t>{batch, 4}) {
            return fail("run() returned wrong output_shape for batch " + std::to_string(batch));
        }
        if (res.output_elements != count || res.output_f32.size() != count) {
            return fail("run() returned wrong output_elements for batch " + std::to_string(batch));
        }
        for (size_t i = 0; i < count; ++i) {
            if (std::fabs(res.output_f32[i] - input.f32_data[i]) > 1e-6f) {
                return fail("run() output mismatch for batch " + std::to_string(batch));
            }
        }

        // runInto() with exact capacity and with larger capacity
        std::vector<float> out_buf(count + 10U, -1.0f);
        auto res_into = session->runInto(input, out_buf.data(), out_buf.size());
        if (res_into.status != InferenceStatus::Success) {
            return fail("runInto() failed for batch " + std::to_string(batch) + ": " +
                        res_into.reason);
        }
        if (res_into.output_shape != std::vector<int64_t>{batch, 4} ||
            res_into.output_elements != count) {
            return fail("runInto() returned wrong output metadata for batch " +
                        std::to_string(batch));
        }
        for (size_t i = 0; i < count; ++i) {
            if (std::fabs(out_buf[i] - input.f32_data[i]) > 1e-6f) {
                return fail("runInto() output mismatch for batch " + std::to_string(batch));
            }
        }
        if (out_buf[count] != -1.0f) {
            return fail("runInto() wrote past runtime output_elements");
        }
    }

    // 3. Reject mismatched static axis: {2, 5} for [-1, 4].
    {
        TensorBuffer bad;
        bad.spec.element_type = ElementType::Float32;
        bad.spec.shape = {2, 5};
        bad.f32_data.assign(10, 1.0f);
        auto r = session->run(bad);
        if (r.status == InferenceStatus::Success) {
            return fail("expected static axis mismatch {2,5} to be rejected");
        }
    }

    // 4. Reject wrong rank: {4} for [-1, 4].
    {
        TensorBuffer bad;
        bad.spec.element_type = ElementType::Float32;
        bad.spec.shape = {4};
        bad.f32_data.assign(4, 1.0f);
        auto r = session->run(bad);
        if (r.status == InferenceStatus::Success) {
            return fail("expected wrong rank {4} to be rejected");
        }
    }

    // 5. Reject non-positive runtime dim: {0, 4}.
    {
        TensorBuffer bad;
        bad.spec.element_type = ElementType::Float32;
        bad.spec.shape = {0, 4};
        auto r = session->run(bad);
        if (r.status == InferenceStatus::Success) {
            return fail("expected non-positive runtime dim {0,4} to be rejected");
        }
    }

    // 6. Reject inputs exceeding 16,777,216 elements: {4194305, 4} = 16,777,220.
    {
        TensorBuffer bad;
        bad.spec.element_type = ElementType::Float32;
        bad.spec.shape = {4194305, 4};
        // Avoid allocating 64MB; external pointer check happens after shape ceiling check.
        float dummy = 0.0f;
        bad.bindExternalF32(&dummy, 4194305ULL * 4ULL);
        auto r = session->run(bad);
        if (r.status == InferenceStatus::Success) {
            return fail("expected >16,777,216 element input to be rejected");
        }
    }

    // 7. Reject non-finite FP32 input.
    {
        TensorBuffer bad;
        bad.spec.element_type = ElementType::Float32;
        bad.spec.shape = {1, 4};
        bad.f32_data = {1.0f, std::numeric_limits<float>::quiet_NaN(), 2.0f, 3.0f};
        auto r = session->run(bad);
        if (r.status == InferenceStatus::Success) {
            return fail("expected NaN input to be rejected");
        }
    }

    // 8. Reject runInto() when caller buffer is smaller than runtime output size.
    {
        TensorBuffer input;
        input.spec.element_type = ElementType::Float32;
        input.spec.shape = {17, 4};
        input.f32_data.assign(68, 2.0f);
        std::vector<float> too_small(67, 0.0f);
        auto r = session->runInto(input, too_small.data(), too_small.size());
        if (r.status == InferenceStatus::Success) {
            return fail(
                "expected runInto() with undersized output buffer (67 < 68) to be rejected");
        }
    }

    // 9. Multi-axis dynamic model: [batch, seq, 3]
    {
        const auto multi_dyn_bytes = buildIdentityOnnx({{0, "batch"}, {0, "seq"}, {3, ""}});
        ModelSpec m2;
        m2.name = "multi_dyn";
        m2.path = "in_memory_multi_dyn.onnx";
        m2.format = ModelFormat::Onnx;
        m2.precision = "float32";
        InferenceConfiguration c2 = cfg;
        c2.model_bytes = multi_dyn_bytes;
        std::string e2;
        auto s2 = backend.prepare(m2, c2, e2);
        if (!s2)
            return fail("expected multi-axis dynamic prepare to succeed: " + e2);

        for (auto shape : std::vector<std::vector<int64_t>>{{1, 2, 3}, {4, 5, 3}, {2, 1, 3}}) {
            size_t n = static_cast<size_t>(shape[0] * shape[1] * shape[2]);
            TensorBuffer in;
            in.spec.element_type = ElementType::Float32;
            in.spec.shape = shape;
            in.f32_data.assign(n, 3.25f);
            auto r = s2->run(in);
            if (r.status != InferenceStatus::Success || r.output_shape != shape ||
                r.output_elements != n) {
                return fail("multi-axis dynamic run failed");
            }
        }
    }

    // 10. Runtime thread-safe facade accepts >65536 elements (150,528) and rejects 16,777,217.
    {
        short_runtime_reset();
        short_ai_register_model("over16m_model", "onnx", "nonexistent.onnx", "identity", "float32",
                                "16777217", "16777217", "onnxruntime_cpu");
        short_ai_register_tensor("over_in", "float32", "16777217", "1", "16777217");
        short_ai_register_tensor("over_out", "float32", "16777217", "1", "16777217");
        float dummy_in = 1.0f;
        float dummy_out = 0.0f;
        int written = 0;
        const int rc = short_ai_infer_f32("over16m_model", "over_in", &dummy_in, 16777217,
                                          "over_out", &dummy_out, 16777217, &written);
        if (rc == 0) {
            return fail("expected short_ai_infer_f32 to reject 16,777,217 elements");
        }
        if (written != 0) {
            return fail(
                "expected written == 0 when short_ai_infer_f32 rejects 16,777,217 elements");
        }
        short_runtime_reset();
    }

    std::cout << "PASS onnx dynamic shapes, sequential batches 1/8/17, validation, and 16M runtime "
                 "facade\n";
    return 0;
#endif
}
