#pragma once
#include <stdint.h>

// Experimental, artifact-local v1 support. Not part of the frozen runtime ABI.
// Callers own live, suitably aligned FP32 arrays for the duration of the call.
// Workspace must be disjoint from both arrays. Input/output may overlap.
#ifdef __cplusplus
extern "C" {
#endif
// 0 success, 1 invalid region/count, 2 non-finite data, 3 CPU policy denied,
// 4 unsupported floating-point environment. Failure never changes output.
int32_t sh_aot_v1_prepare(const float *input, uint64_t input_count,
                        float *output, uint64_t output_count,
                        float *workspace, uint64_t workspace_count,
                        uint64_t expected_input, uint64_t expected_output);
// Like sh_aot_v1_prepare, and sets *direct_out to 1 when output is disjoint
// from input and every input magnitude stays within safe_input_bound (so the
// caller may write directly to output and skip sh_aot_v1_commit), or 0 to use
// the staged workspace path.
int32_t sh_aot_v1_prepare_direct(const float *input, uint64_t input_count,
                                 float *output, uint64_t output_count,
                                 float *workspace, uint64_t workspace_count,
                                 uint64_t expected_input, uint64_t expected_output,
                                 float safe_input_bound, int32_t *direct_out);
int32_t sh_aot_v1_commit(float *output, uint64_t output_count,
                       const float *workspace, uint64_t workspace_count);
// Invalidate cached CPU routing policy after runtime SHORTHAND_* environment
// changes. Callers mutating those variables must refresh before AOT calls.
void sh_aot_v1_refresh_policy(void);
#ifdef __cplusplus
}
#endif
