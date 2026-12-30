#ifndef SHORTHAND_RUNTIME_ABI_V2_H
#define SHORTHAND_RUNTIME_ABI_V2_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SHORTHAND_RUNTIME_ABI_V2_VERSION_MAJOR 2
#define SHORTHAND_RUNTIME_ABI_V2_VERSION_MINOR 0
#define SHORTHAND_RUNTIME_ABI_V2_VERSION_PATCH 0
#define SHORTHAND_RUNTIME_ABI_V2_VERSION_STRING "2.0.0"

enum short_tensor_dtype_v2 {
    SHORT_TENSOR_DTYPE_UNKNOWN = 0,
    SHORT_TENSOR_DTYPE_FP32 = 1,
    SHORT_TENSOR_DTYPE_FP16 = 2,
    SHORT_TENSOR_DTYPE_BF16 = 3,
    SHORT_TENSOR_DTYPE_INT8 = 4,
    SHORT_TENSOR_DTYPE_INT4 = 5,
    SHORT_TENSOR_DTYPE_INT32 = 6,
    SHORT_TENSOR_DTYPE_FP64 = 7
};

typedef struct short_tensor_desc_v2 {
    const char *name;
    int32_t dtype;
    const int64_t *dims;
    int32_t rank;
    void *data;
    int64_t element_count;
} short_tensor_desc_v2;

/* Additive runtime ABI v2 entry point for multi-input, multi-output, and
 * multi-dtype (fp32, fp64, fp16, int32, int8) tensor inference.
 * Preserves frozen runtime ABI 1.0.0 (25 public symbols) unmodified.
 */
int short_ai_infer_v2(const char *model_path,
                      const char *backend_preference,
                      const short_tensor_desc_v2 *inputs,
                      int32_t input_count,
                      short_tensor_desc_v2 *outputs,
                      int32_t output_count);

#ifdef __cplusplus
}
#endif

#endif
