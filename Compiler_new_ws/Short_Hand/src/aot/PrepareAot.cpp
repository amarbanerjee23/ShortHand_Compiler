#include "PrepareAot.h"
#include "StaticAffineModel.h"
#include <cmath>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <sstream>
#include <stdexcept>
namespace shorthand::aot {
namespace {
semantic_ir::ActivationKind mapActivation(ActivationKind kind) {
    switch (kind) {
    case ActivationKind::None:
        return semantic_ir::ActivationKind::None;
    case ActivationKind::Relu:
        return semantic_ir::ActivationKind::Relu;
    case ActivationKind::Sigmoid:
        return semantic_ir::ActivationKind::Sigmoid;
    case ActivationKind::Gelu:
        return semantic_ir::ActivationKind::Gelu;
    case ActivationKind::GeluTanh:
        return semantic_ir::ActivationKind::GeluTanh;
    }
    return semantic_ir::ActivationKind::None;
}
bool isTranscendental(semantic_ir::ActivationKind kind) {
    return kind == semantic_ir::ActivationKind::Sigmoid ||
           kind == semantic_ir::ActivationKind::Gelu ||
           kind == semantic_ir::ActivationKind::GeluTanh;
}
std::string formatCostReason(bool prefer_aot, const CostEstimate &e) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(4)
      << (prefer_aot ? "cost_model_aot_preferred" : "cost_model_ort_preferred")
      << "(batch=" << e.batch << ",layers=" << e.layer_count << ",macs=" << e.total_macs
      << ",aot_us=" << e.aot_us << ",ort_us=" << e.ort_us << ",threshold=" << e.threshold_ratio
      << ")";
    return s.str();
}
} // namespace

CostModelConfig defaultCostModelConfigFromEnvironment() {
    CostModelConfig config;
    const char *raw = std::getenv("SHORTHAND_AOT_COST_THRESHOLD");
    if (raw && *raw) {
        char *end = nullptr;
        const double parsed = std::strtod(raw, &end);
        if (end && *end == '\0' && std::isfinite(parsed) && parsed >= 0.0) {
            config.threshold_ratio = parsed;
        }
    }
    return config;
}

CostEstimate estimateCost(const semantic_ir::AffineKernel &kernel, const CostModelConfig &config) {
    CostEstimate est;
    const auto layers = kernel.effectiveLayers();
    est.batch = kernel.batch;
    est.layer_count = layers.size();
    est.threshold_ratio = config.threshold_ratio;
    double aot_us = config.aot_base_us;
    double ort_us = config.ort_base_us;
    std::size_t total_macs = 0;
    for (const auto &layer : layers) {
        const std::size_t macs = layer.m * layer.inputs * layer.outputs;
        const std::size_t out_elems = layer.m * layer.outputs;
        total_macs += macs;
        aot_us += config.aot_layer_overhead_us + static_cast<double>(macs) * config.aot_us_per_mac;
        ort_us += config.ort_layer_overhead_us + static_cast<double>(macs) * config.ort_us_per_mac;
        if (isTranscendental(layer.activation)) {
            aot_us += static_cast<double>(out_elems) * config.aot_transcendental_us_per_elem;
            ort_us += static_cast<double>(out_elems) * config.ort_transcendental_us_per_elem;
        }
    }
    est.total_macs = total_macs;
    est.aot_us = aot_us;
    est.ort_us = ort_us;
    est.prefer_aot = (aot_us < config.threshold_ratio * ort_us);
    est.reason = formatCostReason(est.prefer_aot, est);
    return est;
}

CostEstimate estimateAffineShapeCost(std::size_t batch, std::size_t m, std::size_t k, std::size_t n,
                                     std::size_t layers, const CostModelConfig &config) {
    semantic_ir::AffineKernel kernel;
    const std::size_t eff_m = m > 0 ? m : batch;
    kernel.batch = batch > 0 ? batch : eff_m;
    kernel.inputs = k;
    kernel.outputs = n;
    const std::size_t count = layers > 0 ? layers : 1;
    for (std::size_t i = 0; i < count; ++i) {
        semantic_ir::AffineLayer layer;
        layer.m = eff_m;
        layer.inputs = (i == 0) ? k : n;
        layer.outputs = n;
        kernel.layers.push_back(std::move(layer));
    }
    return estimateCost(kernel, config);
}

bool prepare(semantic_ir::ProgramIR &program, bool hybrid, std::string &error,
             std::optional<double> threshold_override) {
    namespace sir = semantic_ir;
    auto fail = [&](const std::string &reason) {
        error = "AOT: " + reason;
        return false;
    };
    try {
        if (threshold_override &&
            (!std::isfinite(*threshold_override) || *threshold_override < 0.0))
            return fail("invalid AOT cost threshold override");
        CostModelConfig config = defaultCostModelConfigFromEnvironment();
        if (threshold_override)
            config.threshold_ratio = *threshold_override;
        if (program.models.size() > 16)
            return fail("at most 16 models supported");
        if (!hybrid && (!program.contracts.empty() || !program.measurements.empty()))
            return fail("runtime measurement contracts require compile-hybrid");
        std::size_t nodes = 0;
        std::function<bool(const sir::Statement &, unsigned)> legacy = [&](const sir::Statement &s,
                                                                           unsigned depth) {
            if (++nodes > 100000 || depth >= 256)
                throw std::runtime_error("source work/depth limit exceeded");
            if (s.kind == sir::Statement::Kind::LegacyInfer)
                return true;
            for (const auto &v : s.body)
                if (legacy(v, depth + 1))
                    return true;
            for (const auto &v : s.alternative)
                if (legacy(v, depth + 1))
                    return true;
            return false;
        };
        if (legacy(program.body, 0))
            return fail("legacy string inference is outside explicit tensor AOT modes");
        for (const auto &f : program.functions)
            if (legacy(f.body, 0))
                return fail("legacy string inference is outside explicit tensor AOT modes");
        auto candidate = program; // failed preparation cannot leave partial state
        candidate.aot_mode = hybrid ? sir::AotMode::Hybrid : sir::AotMode::Only;
        std::size_t total = 0;
        for (auto &m : candidate.models) {
            if (m.format != sir::ModelFormat::Onnx || m.precision != sir::ElementType::Float32 ||
                m.backend_preference !=
                    std::vector<sir::BackendKind>{sir::BackendKind::OnnxRuntimeCPU})
                return fail("FP32 ONNX with exactly onnxruntime_cpu preference required: " +
                            m.name);
            if (m.path.empty() || m.path.find('\0') != std::string::npos)
                return fail("invalid model path: " + m.name);
            std::error_code ec;
            if (!std::filesystem::is_regular_file(m.path, ec) || ec)
                return fail("readable regular model file required: " + m.name);
            const auto size = std::filesystem::file_size(m.path, ec);
            if (ec || !size || size > 16 * 1024 * 1024 || total + size > 64 * 1024 * 1024)
                return fail("16 MiB per-model / 64 MiB total snapshot limit: " + m.name);
            std::ifstream file(m.path, std::ios::binary);
            std::vector<unsigned char> bytes(size);
            if (!file.read(reinterpret_cast<char *>(bytes.data()), bytes.size()) ||
                file.peek() != std::char_traits<char>::eof())
                return fail("snapshot read failed or size changed: " + m.name);
            total += bytes.size();
            auto result = inspectStaticAffine(std::move(bytes));
            if (result.disposition == ImportDisposition::Rejected ||
                (!hybrid && result.disposition != ImportDisposition::Supported))
                return fail(m.name + ": " + result.reason);
            if (result.disposition == ImportDisposition::RequiresBackendValidation) {
                m.aot_dispatch =
                    sir::DispatchDecision{"onnxruntime_cpu",
                                          "requires_backend_validation: " + result.reason,
                                          0.0,
                                          0.0,
                                          config.threshold_ratio,
                                          false};
                continue;
            }
            const auto &a = result.model;
            if (m.input_shape.dims != std::vector<int64_t>{static_cast<int64_t>(a.inputRows()),
                                                           static_cast<int64_t>(a.inputCols())} ||
                m.output_shape.dims != std::vector<int64_t>{static_cast<int64_t>(a.outputRows()),
                                                            static_cast<int64_t>(a.outputCols())})
                return fail("source/model signature mismatch: " + m.name);
            sir::AffineKernel kernel;
            kernel.sha256 = a.sha256();
            kernel.batch = a.batch();
            kernel.inputs = a.inputs();
            kernel.outputs = a.outputs();
            kernel.weights = a.weights();
            kernel.bias = a.bias();
            kernel.scratch_elements = a.scratchElements();
            kernel.layers.reserve(a.layers().size());
            for (const auto &src_layer : a.layers()) {
                sir::AffineLayer dst;
                dst.m = src_layer.m;
                dst.inputs = src_layer.inputs;
                dst.outputs = src_layer.outputs;
                dst.weights = src_layer.weights;
                dst.bias = src_layer.bias;
                dst.alpha = src_layer.alpha;
                dst.beta = src_layer.beta;
                dst.trans_a = src_layer.trans_a;
                dst.trans_b = src_layer.trans_b;
                dst.activation = mapActivation(src_layer.activation);
                kernel.layers.push_back(std::move(dst));
            }
            const auto cost = estimateCost(kernel, config);
            if (!hybrid) {
                m.aot = std::move(kernel);
                m.aot_dispatch = sir::DispatchDecision{
                    "aot", "forced_aot_only", cost.aot_us, cost.ort_us, cost.threshold_ratio, true};
            } else if (cost.prefer_aot) {
                m.aot = std::move(kernel);
                m.aot_dispatch = sir::DispatchDecision{
                    "aot", cost.reason, cost.aot_us, cost.ort_us, cost.threshold_ratio, true};
            } else {
                m.aot.reset();
                m.aot_dispatch =
                    sir::DispatchDecision{"onnxruntime_cpu", cost.reason,          cost.aot_us,
                                          cost.ort_us,       cost.threshold_ratio, true};
            }
        }
        program = std::move(candidate);
        return true;
    } catch (const std::exception &e) {
        return fail(e.what());
    }
}
}
