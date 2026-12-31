#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace shorthand::aot {
enum class ImportDisposition { Supported, RequiresBackendValidation, Rejected };
enum class ActivationKind { None, Relu, Sigmoid, Gelu, GeluTanh };
struct StaticAffineLayer {
    std::size_t m = 0;
    std::size_t inputs = 0;
    std::size_t outputs = 0;
    std::vector<float> weights;
    std::vector<float> bias;
    float alpha = 1.0f;
    float beta = 1.0f;
    bool trans_a = false;
    bool trans_b = false;
    ActivationKind activation = ActivationKind::None;
};
struct ImportResult;
class StaticAffineModel {
    friend ImportResult inspectStaticAffine(std::vector<unsigned char>);
    // Owned immutable bytes and digest identify exactly what was inspected.
    std::vector<unsigned char> snapshot_;
    std::string sha256_;
    std::size_t batch_=0,inputs_=0,outputs_=0;
    std::size_t input_rows_ = 0, input_cols_ = 0, output_rows_ = 0, output_cols_ = 0;
    std::size_t scratch_elements_ = 0;
    std::vector<float> weights_,bias_;
    std::vector<StaticAffineLayer> layers_;

  public:
    const std::vector<unsigned char> &snapshot() const { return snapshot_; }
    const std::string &sha256() const { return sha256_; }
    std::size_t batch() const { return batch_; }
    std::size_t inputs() const { return inputs_; }
    std::size_t outputs() const { return outputs_; }
    std::size_t inputRows() const { return input_rows_; }
    std::size_t inputCols() const { return input_cols_; }
    std::size_t outputRows() const { return output_rows_; }
    std::size_t outputCols() const { return output_cols_; }
    std::size_t scratchElements() const { return scratch_elements_; }
    const std::vector<float> &weights() const { return weights_; }
    const std::vector<float> &bias() const { return bias_; }
    const std::vector<StaticAffineLayer> &layers() const { return layers_; }
};
struct ImportResult {
    ImportDisposition disposition=ImportDisposition::Rejected;
    std::string reason;
    StaticAffineModel model;
};
// No file access, protobuf SDK, ONNX SDK, Python, runtime routing or execution.
// RequiresBackendValidation is NOT proof of ONNX semantic validity: hybrid
// callers must independently validate/prepare with a qualified real backend.
// Rejected input must never be retried as a successful fallback.
ImportResult inspectStaticAffine(std::vector<unsigned char> snapshot);
}
