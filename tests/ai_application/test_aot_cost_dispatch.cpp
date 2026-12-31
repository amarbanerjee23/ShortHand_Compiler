#include "aot/PrepareAot.h"
#include "ShortHand/Conversion/Lowering.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

namespace sir = shorthand::semantic_ir;
namespace aot = shorthand::aot;

static void setEnv(const char *name, const char *value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

static sir::ProgramIR makeProgram(const std::string &path, int64_t batch, int64_t inputs,
                                  int64_t outputs) {
    sir::ProgramIR p;
    sir::ModelOp m("affine");
    m.format = sir::ModelFormat::Onnx;
    m.path = path;
    m.task = "aot_cost_test";
    m.precision = sir::ElementType::Float32;
    m.input_shape.dims = {batch, inputs};
    m.output_shape.dims = {batch, outputs};
    m.backend_preference = {sir::BackendKind::OnnxRuntimeCPU};
    m.quality_guardrail = "accuracy >= 1";
    p.models.push_back(m);

    p.tensors.emplace_back("x", sir::ElementType::Float32, sir::TensorShape{{batch, inputs}});
    p.tensors.emplace_back("y", sir::ElementType::Float32, sir::TensorShape{{batch, outputs}});
    p.inferences.emplace_back("affine", "x", "y");

    sir::Statement s0;
    s0.kind = sir::Statement::Kind::Tensor;
    s0.declaration = 0;
    sir::Statement s1;
    s1.kind = sir::Statement::Kind::Tensor;
    s1.declaration = 1;
    sir::Statement s2;
    s2.kind = sir::Statement::Kind::Infer;
    s2.declaration = 0;
    p.body.body = {s0, s1, s2};
    return p;
}

int main(int argc, char **argv) {
    assert(argc == 4);
    const std::string path_b1 = argv[1];
    const std::string path_b16 = argv[2];
    const std::string path_b32 = argv[3];

    setEnv("SHORTHAND_AOT_COST_THRESHOLD", nullptr);
    const auto defCfg = aot::defaultCostModelConfigFromEnvironment();
    assert(defCfg.threshold_ratio == 1.0);

    // 1. Direct cost-model unit checks across (batch, M, K, N) points.
    const auto c1 = aot::estimateAffineShapeCost(1, 1, 64, 10, 1, defCfg);
    const auto c8 = aot::estimateAffineShapeCost(8, 8, 64, 10, 1, defCfg);
    const auto c16 = aot::estimateAffineShapeCost(16, 16, 64, 10, 1, defCfg);
    const auto c32 = aot::estimateAffineShapeCost(32, 32, 64, 10, 1, defCfg);

    assert(c1.prefer_aot && c1.aot_us < c1.ort_us);
    assert(!c8.prefer_aot && c8.aot_us >= c8.ort_us);
    assert(!c16.prefer_aot && c16.aot_us > c16.ort_us);
    assert(!c32.prefer_aot && c32.aot_us > c32.ort_us);
    assert(c1.total_macs == 640 && c16.total_macs == 10240 && c32.total_macs == 20480);

    // Multi-layer batch=1 small MLP prefers AOT; batch=16 prefers ORT.
    const auto mlp_b1 = aot::estimateAffineShapeCost(1, 1, 64, 16, 3, defCfg);
    const auto mlp_b16 = aot::estimateAffineShapeCost(16, 16, 64, 16, 3, defCfg);
    assert(mlp_b1.prefer_aot);
    assert(!mlp_b16.prefer_aot);

    // Environment threshold override.
    setEnv("SHORTHAND_AOT_COST_THRESHOLD", "3.0");
    const auto envCfg = aot::defaultCostModelConfigFromEnvironment();
    assert(envCfg.threshold_ratio == 3.0);
    assert(aot::estimateAffineShapeCost(16, 16, 64, 10, 1, envCfg).prefer_aot);
    setEnv("SHORTHAND_AOT_COST_THRESHOLD", "invalid");
    assert(aot::defaultCostModelConfigFromEnvironment().threshold_ratio == 1.0);
    setEnv("SHORTHAND_AOT_COST_THRESHOLD", nullptr);

    // 2. Prepare + MLIR emission checks for batch=1, batch=16, batch=32.
    std::string error;
    {
        auto p = makeProgram(path_b1, 1, 64, 10);
        assert(aot::prepare(p, /*hybrid=*/true, error));
        assert(p.models[0].aot.has_value());
        assert(p.models[0].aot_dispatch.has_value());
        assert(p.models[0].aot_dispatch->backend == "aot");
        assert(p.models[0].aot_dispatch->reason.find("cost_model_aot_preferred") !=
               std::string::npos);

        std::ostringstream mlirOut;
        assert(shorthand::lowering::emitProgram(p, mlirOut, /*llvmIR=*/false, error));
        const std::string mlirText = mlirOut.str();
        assert(mlirText.find("shorthand.dispatch_backend = \"aot\"") != std::string::npos);
        assert(mlirText.find("shorthand.dispatch_reason = \"cost_model_aot_preferred") !=
               std::string::npos);
        assert(mlirText.find("shorthand.estimated_aot_us =") != std::string::npos);
        assert(mlirText.find("shorthand.estimated_ort_us =") != std::string::npos);
        assert(mlirText.find("__sh_aot_v1_") != std::string::npos);
        assert(mlirText.find("short_ai_infer_f32") == std::string::npos);
    }
    for (const auto &[path, batch] :
         std::vector<std::pair<std::string, int64_t>>{{path_b16, 16}, {path_b32, 32}}) {
        auto p = makeProgram(path, batch, 64, 10);
        assert(aot::prepare(p, /*hybrid=*/true, error));
        assert(!p.models[0].aot.has_value());
        assert(p.models[0].aot_dispatch.has_value());
        assert(p.models[0].aot_dispatch->backend == "onnxruntime_cpu");
        assert(p.models[0].aot_dispatch->reason.find("cost_model_ort_preferred") !=
               std::string::npos);

        std::ostringstream mlirOut;
        assert(shorthand::lowering::emitProgram(p, mlirOut, /*llvmIR=*/false, error));
        const std::string mlirText = mlirOut.str();
        assert(mlirText.find("shorthand.execution = \"onnxruntime_cpu_cost_dispatch\"") !=
               std::string::npos);
        assert(mlirText.find("shorthand.dispatch_backend = \"onnxruntime_cpu\"") !=
               std::string::npos);
        assert(mlirText.find("shorthand.dispatch_reason = \"cost_model_ort_preferred") !=
               std::string::npos);
        assert(mlirText.find("shorthand.estimated_aot_us =") != std::string::npos);
        assert(mlirText.find("shorthand.estimated_ort_us =") != std::string::npos);
        assert(mlirText.find("short_ai_infer_f32") != std::string::npos);
        assert(mlirText.find("__sh_aot_v1_") == std::string::npos);

        // Unconditional compile-aot (hybrid=false) still attaches AOT.
        auto forced = makeProgram(path, batch, 64, 10);
        assert(aot::prepare(forced, /*hybrid=*/false, error));
        assert(forced.models[0].aot.has_value());
        assert(forced.models[0].aot_dispatch->reason == "forced_aot_only");
    }

    // 3. Explicit threshold override flips batch=16 to AOT and batch=1 to ORT.
    {
        auto p16 = makeProgram(path_b16, 16, 64, 10);
        assert(aot::prepare(p16, /*hybrid=*/true, error, 5.0));
        assert(p16.models[0].aot.has_value());
        assert(p16.models[0].aot_dispatch->backend == "aot");

        auto p1 = makeProgram(path_b1, 1, 64, 10);
        assert(aot::prepare(p1, /*hybrid=*/true, error, 0.0));
        assert(!p1.models[0].aot.has_value());
        assert(p1.models[0].aot_dispatch->backend == "onnxruntime_cpu");

        auto bad = makeProgram(path_b1, 1, 64, 10);
        assert(!aot::prepare(bad, /*hybrid=*/true, error, -1.0));
    }

    std::cout << "PASS AOT/ORT cost dispatch unit test: batch=1/8/16/32, MLIR ModelOp attributes, "
                 "threshold overrides\n";
    return 0;
}
