#pragma once
#include "ShortHand/SemanticIR.h"
#include <cstddef>
#include <optional>
#include <string>
namespace shorthand::aot {
struct CostModelConfig {
    // Select AOT in compile-hybrid iff estimated_aot_us < threshold_ratio * estimated_ort_us.
    double threshold_ratio = 1.0;
    double aot_base_us = 0.04;
    double aot_layer_overhead_us = 0.02;
    double aot_us_per_mac = 0.00038;
    double aot_transcendental_us_per_elem = 0.012;
    double ort_base_us = 1.15;
    double ort_layer_overhead_us = 0.05;
    double ort_us_per_mac = 0.000090;
    double ort_transcendental_us_per_elem = 0.002;
};
struct CostEstimate {
    double aot_us = 0.0;
    double ort_us = 0.0;
    double threshold_ratio = 1.0;
    std::size_t batch = 0;
    std::size_t total_macs = 0;
    std::size_t layer_count = 0;
    bool prefer_aot = false;
    std::string reason;
};
CostModelConfig defaultCostModelConfigFromEnvironment();
CostEstimate estimateCost(const semantic_ir::AffineKernel &kernel,
                          const CostModelConfig &config = defaultCostModelConfigFromEnvironment());
CostEstimate estimateAffineShapeCost(std::size_t batch, std::size_t m, std::size_t k, std::size_t n,
                                     std::size_t layers = 1,
                                     const CostModelConfig &config = defaultCostModelConfigFromEnvironment());
bool prepare(semantic_ir::ProgramIR &program, bool hybrid, std::string &error,
             std::optional<double> threshold_override = std::nullopt);
}
