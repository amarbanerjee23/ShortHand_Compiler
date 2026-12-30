#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/src"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT
CXX_BIN="${CXX:-g++}"

cat > "${WORK_DIR}/test_cuda_openvino_energy_plan.cpp" <<'EOF'
#include "ai_runtime/AI_Runtime.h"
#include "ai_runtime/ProductionBackendQualification.h"
#include "runtime/ShorthandRuntime.h"
#include <cassert>
#include <iostream>
#include <string>

int main() {
    using namespace shorthand::ai;

    // 1. AIRuntime registers OnnxRuntimeCUDA and OpenVINO alongside CPU backends
    AIRuntime runtime;
    const auto caps = runtime.capabilities();
    bool saw_cpu = false, saw_cuda = false, saw_openvino = false;
    for (const auto &cap : caps) {
        if (cap.kind == BackendKind::OnnxRuntimeCPU) saw_cpu = true;
        if (cap.kind == BackendKind::OnnxRuntimeCUDA) saw_cuda = true;
        if (cap.kind == BackendKind::OpenVINO) saw_openvino = true;
    }
    assert(saw_cpu);
    assert(saw_cuda);
    assert(saw_openvino);

    // 2. ProductionBackendQualification: CUDA and OpenVINO fail closed until live parity passes
    invalidateLiveBackendQualifications();
#if defined(__linux__) && (defined(__x86_64__) || defined(_M_X64))
    assert(productionBackendDeviceQualified(BackendKind::OnnxRuntimeCPU, DeviceClass::CPU));
    assert(!productionBackendDeviceQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU));
    assert(!productionBackendDeviceQualified(BackendKind::OpenVINO, DeviceClass::CPU));
    assert(!productionBackendDeviceQualified(BackendKind::OpenVINO, DeviceClass::GPU));
    assert(!productionBackendDeviceQualified(BackendKind::OpenVINO, DeviceClass::NPU));

    // Failed parity record must NOT qualify
    LiveBackendQualificationRecord failed_rec;
    failed_rec.model_sha256 = "model_hash_1";
    failed_rec.hardware_fingerprint = "hw_fp_1";
    failed_rec.backend_version = "ort-cuda-1.19";
    failed_rec.quality_score = 0.5;
    failed_rec.quality_threshold = 1.0;
    failed_rec.maximum_absolute_error = 1e-2;
    failed_rec.maximum_relative_error = 1e-1;
    failed_rec.numerical_parity_passed = false;
    assert(!recordLiveBackendQualification(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU, failed_rec));
    assert(!productionBackendDeviceQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU));

    // Passing live numerical parity against CPU FP32 baseline explicitly qualifies CUDA GPU
    LiveBackendQualificationRecord cuda_rec = failed_rec;
    cuda_rec.maximum_absolute_error = 1e-6;
    cuda_rec.maximum_relative_error = 1e-5;
    cuda_rec.quality_score = 1.0;
    cuda_rec.numerical_parity_passed = true;
    assert(recordLiveBackendQualification(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU, cuda_rec));
    assert(productionBackendDeviceQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU));
    assert(isLiveBackendQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU,
                                  "model_hash_1", "hw_fp_1", "ort-cuda-1.19", 1.0));
    // Cache invalidation on model hash / hardware / backend version / quality threshold change
    assert(!isLiveBackendQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU,
                                   "model_hash_2", "hw_fp_1", "ort-cuda-1.19", 1.0));
    assert(!isLiveBackendQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU,
                                   "model_hash_1", "hw_fp_2", "ort-cuda-1.19", 1.0));
    assert(!isLiveBackendQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU,
                                   "model_hash_1", "hw_fp_1", "ort-cuda-1.20", 1.0));
    assert(!isLiveBackendQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU,
                                   "model_hash_1", "hw_fp_1", "ort-cuda-1.19", 1.01));

    // OpenVINO CPU qualifies independently of OpenVINO GPU
    LiveBackendQualificationRecord ov_rec;
    ov_rec.model_sha256 = "model_hash_1";
    ov_rec.hardware_fingerprint = "hw_fp_1";
    ov_rec.backend_version = "openvino-2024.4";
    ov_rec.quality_score = 1.0;
    ov_rec.quality_threshold = 1.0;
    ov_rec.numerical_parity_passed = true;
    assert(recordLiveBackendQualification(BackendKind::OpenVINO, DeviceClass::CPU, ov_rec));
    assert(productionBackendDeviceQualified(BackendKind::OpenVINO, DeviceClass::CPU));
    assert(!productionBackendDeviceQualified(BackendKind::OpenVINO, DeviceClass::GPU));

    invalidateLiveBackendQualifications();
    assert(!productionBackendDeviceQualified(BackendKind::OnnxRuntimeCUDA, DeviceClass::GPU));
    assert(!productionBackendDeviceQualified(BackendKind::OpenVINO, DeviceClass::CPU));
#endif

    // 3. Runtime contract binding via short_greenai_register_contract
    assert(short_runtime_reset() == SHORTHAND_RUNTIME_OK);
    const int reg_ok = short_greenai_register_contract(
        "vision_eco",
        "1000_inferences",
        "latency_p95 <= 10ms",
        "compute,memory",
        "direct_measured",
        "primary",
        "412.5",
        "evidence_only;energy_budget_j=50;carbon_budget_gco2e=12.5;quality_guardrail=accuracy >= 0.95;policy=BALANCED");
    assert(reg_ok == SHORTHAND_RUNTIME_OK);
    assert(short_runtime_contract_count() == 1);

    const std::string obs = short_runtime_observability_json();
    assert(obs.find("\"schema\":\"shorthand.energy.execution_plan.v1\"") != std::string::npos);
    assert(obs.find("\"bound\":true") != std::string::npos);
    assert(obs.find("\"contract_name\":\"vision_eco\"") != std::string::npos);
    assert(obs.find("\"policy\":\"BALANCED\"") != std::string::npos);
    assert(obs.find("\"energy_budget_j\":50") != std::string::npos);
    assert(obs.find("\"carbon_budget_gco2e\":12.5") != std::string::npos);
    assert(obs.find("\"quality_guardrail\":\"accuracy >= 0.95\"") != std::string::npos);
    assert(obs.find("\"selected_backend\":\"cpu_fp32_baseline\"") != std::string::npos);
    assert(obs.find("\"comparative_energy_claim\":false") != std::string::npos);

    // Invalid numeric budgets and unknown policies fail closed
    assert(short_greenai_register_contract(
        "bad_budget", "1_inf", "ok", "compute", "measured", "primary", "400",
        "evidence_only;energy_budget_j=-5") == SHORTHAND_RUNTIME_INVALID_ARGUMENT);
    assert(short_greenai_register_contract(
        "bad_policy", "1_inf", "ok", "compute", "measured", "primary", "400",
        "evidence_only;policy=ULTRA") == SHORTHAND_RUNTIME_INVALID_ARGUMENT);

    assert(short_runtime_reset() == SHORTHAND_RUNTIME_OK);
    const std::string obs_reset = short_runtime_observability_json();
    assert(obs_reset.find("\"bound\":false") != std::string::npos);

    std::cout << "PASS CUDA/OpenVINO registration, live parity qualification, and runtime energy execution plan binding\n";
    return 0;
}
EOF

"${CXX_BIN}" -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -pthread \
  -I"${SRC_DIR}" \
  "${WORK_DIR}/test_cuda_openvino_energy_plan.cpp" \
  "${SRC_DIR}/ai_runtime/AI_Runtime.cpp" \
  "${SRC_DIR}/ai_runtime/AI_Backend.cpp" \
  "${SRC_DIR}/ai_runtime/AI_Types.cpp" \
  "${SRC_DIR}/ai_runtime/AI_Telemetry.cpp" \
  "${SRC_DIR}/ai_runtime/backends/FallbackBackend.cpp" \
  "${SRC_DIR}/ai_runtime/backends/OnnxRuntimeBackend.cpp" \
  "${SRC_DIR}/ai_runtime/backends/TensorRTBackend.cpp" \
  "${SRC_DIR}/ai_runtime/backends/OpenVINOBackend.cpp" \
  "${SRC_DIR}/ai_runtime/backends/LibTorchBackend.cpp" \
  "${SRC_DIR}/ai_runtime/backends/LlamaCppBackend.cpp" \
  "${SRC_DIR}/runtime/ShorthandRuntime.cpp" \
  -o "${WORK_DIR}/test_cuda_openvino_energy_plan"

"${WORK_DIR}/test_cuda_openvino_energy_plan"

# Verify MLIR lowering contract anchors
grep -Fq 'shorthand.energy.execution_plan.v1' "${ROOT_DIR}/mlir/lib/LowerToLLVM.cpp"
grep -Fq 'getEnergyBudgetJ' "${ROOT_DIR}/mlir/lib/LowerToLLVM.cpp"
grep -Fq 'getCarbonBudgetGco2e' "${ROOT_DIR}/mlir/lib/LowerToLLVM.cpp"
grep -Fq 'getQualityGuardrail' "${ROOT_DIR}/mlir/lib/LowerToLLVM.cpp"
grep -Fq 'buildContractClaimsDirective' "${ROOT_DIR}/mlir/lib/LowerToLLVM.cpp"
echo "PASS MLIR LowerToLLVM energy execution plan v1 lowering anchors"
