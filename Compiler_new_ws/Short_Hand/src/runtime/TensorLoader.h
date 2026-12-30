#pragma once

#include "ShorthandRuntime.h"

#include <cstddef>
#include <string>

namespace shorthand::runtime {

constexpr std::size_t kMaxTensorElements = 16U * 1024U * 1024U;
constexpr std::size_t kStaticTensorThreshold = 65536U;

bool loadTensorF32File(const std::string &path,
                       const std::string &format,
                       float *dst,
                       std::size_t expected_elements,
                       std::string &error);

} // namespace shorthand::runtime

#ifdef __cplusplus
extern "C" {
#endif

SHORTHAND_RUNTIME_API int shorthand_tensor_load_f32(const char *path,
                                                    const char *format,
                                                    float *dst,
                                                    int expected_elements);

#ifdef __cplusplus
}
#endif
