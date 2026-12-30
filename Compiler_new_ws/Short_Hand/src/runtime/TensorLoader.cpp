#include "TensorLoader.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

namespace shorthand::runtime {
namespace {

std::string normalizeFormat(const std::string &format) {
    std::string out = format;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

bool isDelimiter(unsigned char c) {
    return c == ',' || c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool parseFiniteFloat32(const std::string &token, float &out) {
    if (token.empty()) return false;
    errno = 0;
    char *end = nullptr;
    const double value = std::strtod(token.c_str(), &end);
    if (errno == ERANGE || end == token.c_str() || *end != '\0') return false;
    if (!std::isfinite(value) || std::fabs(value) > static_cast<double>(std::numeric_limits<float>::max())) {
        return false;
    }
    const float f32 = static_cast<float>(value);
    if (!std::isfinite(f32)) return false;
    out = f32;
    return true;
}

bool loadTextTensor(std::FILE *fp,
                    std::size_t expected_elements,
                    std::vector<float> &staging,
                    std::string &error) {
    staging.clear();
    staging.reserve(expected_elements);
    std::vector<char> chunk(65536);
    std::string token;
    token.reserve(64);

    auto flush_token = [&]() -> bool {
        if (token.empty()) return true;
        if (staging.size() >= expected_elements) {
            error = "tensor bulk load text file contains more elements than tensor capacity";
            return false;
        }
        float parsed = 0.0f;
        if (!parseFiniteFloat32(token, parsed)) {
            error = "tensor bulk load encountered invalid or non-finite FP32 value: " + token;
            return false;
        }
        staging.push_back(parsed);
        token.clear();
        return true;
    };

    for (;;) {
        const std::size_t n = std::fread(chunk.data(), 1, chunk.size(), fp);
        for (std::size_t i = 0; i < n; ++i) {
            const unsigned char c = static_cast<unsigned char>(chunk[i]);
            if (isDelimiter(c)) {
                if (!flush_token()) return false;
            } else {
                if (token.size() >= 128) {
                    error = "tensor bulk load encountered excessively long numeric token";
                    return false;
                }
                token.push_back(static_cast<char>(c));
            }
        }
        if (n < chunk.size()) {
            if (std::ferror(fp)) {
                error = "tensor bulk load failed while reading text file";
                return false;
            }
            break;
        }
    }

    if (!flush_token()) return false;
    if (staging.size() != expected_elements) {
        error = "tensor bulk load element count mismatch: expected " +
                std::to_string(expected_elements) + ", got " + std::to_string(staging.size());
        return false;
    }
    return true;
}

bool loadBinaryTensor(std::FILE *fp,
                      std::size_t expected_elements,
                      std::vector<float> &staging,
                      std::string &error) {
    staging.resize(expected_elements);
    const std::size_t read_count = std::fread(staging.data(), sizeof(float), expected_elements, fp);
    if (read_count != expected_elements || std::ferror(fp)) {
        error = "tensor bulk load binary file size mismatch (short read)";
        return false;
    }
    if (std::fgetc(fp) != EOF) {
        error = "tensor bulk load binary file contains trailing bytes beyond tensor capacity";
        return false;
    }
    for (std::size_t i = 0; i < expected_elements; ++i) {
        if (!std::isfinite(staging[i])) {
            error = "tensor bulk load binary file contains non-finite FP32 value";
            return false;
        }
    }
    return true;
}

} // namespace

bool loadTensorF32File(const std::string &path,
                       const std::string &format,
                       float *dst,
                       std::size_t expected_elements,
                       std::string &error) {
    if (path.empty() || dst == nullptr || expected_elements == 0 || expected_elements > kMaxTensorElements) {
        error = "invalid tensor bulk load arguments";
        return false;
    }

    const std::string fmt = normalizeFormat(format);
    const bool is_text = fmt.empty() || fmt == "text" || fmt == "csv" || fmt == "tsv" || fmt == "whitespace";
    const bool is_binary = fmt == "bin" || fmt == "binary" || fmt == "raw" || fmt == "f32" || fmt == "fp32" || fmt == "float32";
    if (!is_text && !is_binary) {
        error = "unsupported tensor bulk load format: " + format;
        return false;
    }

    std::FILE *fp = std::fopen(path.c_str(), "rb");
    if (!fp) {
        error = "failed to open tensor file: " + path;
        return false;
    }

    std::vector<float> staging;
    const bool ok = is_binary
        ? loadBinaryTensor(fp, expected_elements, staging, error)
        : loadTextTensor(fp, expected_elements, staging, error);
    std::fclose(fp);
    if (!ok) return false;

    std::memcpy(dst, staging.data(), expected_elements * sizeof(float));
    error.clear();
    return true;
}

} // namespace shorthand::runtime

extern "C" int shorthand_tensor_load_f32(const char *path,
                                         const char *format,
                                         float *dst,
                                         int expected_elements) {
    if (!path || !dst || expected_elements <= 0) return SHORTHAND_RUNTIME_INVALID_ARGUMENT;
    std::string error;
    const bool ok = shorthand::runtime::loadTensorF32File(
        std::string(path),
        format ? std::string(format) : std::string(),
        dst,
        static_cast<std::size_t>(expected_elements),
        error);
    return ok ? SHORTHAND_RUNTIME_OK : SHORTHAND_RUNTIME_INVALID_INPUT;
}
