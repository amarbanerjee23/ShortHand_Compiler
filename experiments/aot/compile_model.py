#!/usr/bin/env python3
"""Experimental, opt-in ONNX MatMul+Add -> standalone CPU C++ artifact.

This is a bounded AOT feasibility tool, not the ShortHand source lowering path.
It never loads external tensor data or silently substitutes an SDK backend.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import pathlib

MAX_MODEL_BYTES = 16 * 1024 * 1024
MAX_ELEMENTS = 65536
MAX_WEIGHTS = 1024 * 1024


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def static_shape(value):
    import onnx
    require(value.type.WhichOneof('value') == 'tensor_type', 'tensor type required')
    tensor = value.type.tensor_type
    require(tensor.elem_type == onnx.TensorProto.FLOAT, 'only FP32 tensors are supported')
    require(tensor.HasField('shape'), 'static shape required')
    dims = tensor.shape.dim
    require(len(dims) == 2 and all(d.WhichOneof('value') == 'dim_value' and 0 < d.dim_value <= 1024 for d in dims),
            'only positive static rank-2 shapes bounded by 1024 are supported')
    shape = tuple(d.dim_value for d in dims)
    require(math.prod(shape) <= MAX_ELEMENTS, 'tensor element limit exceeded')
    return shape


def inspect_model(data):
    import numpy as np
    import onnx
    from onnx import numpy_helper
    require(0 < len(data) <= MAX_MODEL_BYTES, 'model byte limit exceeded')
    model = onnx.load_model_from_string(data)  # No external-data resolution.
    recognized = onnx.ModelProto()
    recognized.CopyFrom(model)
    recognized.DiscardUnknownFields()
    require(recognized.SerializeToString(deterministic=True) == model.SerializeToString(deterministic=True),
            'unknown protobuf fields are unsupported')
    require(8 <= model.ir_version <= 10, 'supported ONNX IR versions are 8 through 10')
    require(len(model.opset_import) == 1 and model.opset_import[0].domain == ''
            and model.opset_import[0].version == 13, 'only standard-domain opset 13 is supported')
    require(not model.functions and not model.training_info, 'functions/training graphs are unsupported')
    require(not model.configuration, 'multi-device configurations are unsupported')
    graph = model.graph
    require(len(graph.input) == len(graph.output) == 1, 'one input and one output required')
    require(not graph.sparse_initializer and not graph.quantization_annotation, 'sparse/quantized graphs are unsupported')
    require(len(graph.node) == 2 and len(graph.initializer) == 2, 'exactly MatMul+Add and two constants required')
    mm, add = graph.node
    require(mm.op_type == 'MatMul' and add.op_type == 'Add', 'only ordered MatMul then Add is supported')
    require(all(not n.domain and not n.overload and not n.device_configurations and not n.attribute
                and len(n.input) == 2 and len(n.output) == 1 for n in graph.node),
            'custom domains, overloads, device configurations, attributes or nonbinary nodes are unsupported')
    x, y = graph.input[0], graph.output[0]
    m, k = static_shape(x)
    out_m, n = static_shape(y)
    require(m == out_m, 'batch shape mismatch')
    constants = {t.name: t for t in graph.initializer}
    require(len(constants) == 2 and all(constants), 'unique named constants required')
    require(mm.input[0] == x.name and mm.input[1] in constants, 'MatMul must consume input and constant weights')
    bias_names = set(constants) - {mm.input[1]}
    bias_name = next(iter(bias_names))
    require(list(add.input) in ([mm.output[0], bias_name], [bias_name, mm.output[0]])
            and add.output[0] == y.name, 'unsupported graph wiring')
    require(len({x.name, y.name, mm.output[0], *constants}) == 5
            and all((x.name, y.name, mm.output[0])), 'aliased or empty graph value names')
    for value in graph.value_info:
        require(value.name == mm.output[0] and static_shape(value) == (m, n), 'unsupported intermediate metadata')
    arrays = []
    for name, dims in ((mm.input[1], (k, n)), (bias_name, (n,))):
        t = constants[name]
        require(t.data_type == onnx.TensorProto.FLOAT and tuple(t.dims) == dims, 'constant FP32 shape mismatch')
        require(math.prod(dims) <= MAX_WEIGHTS, 'constant element limit exceeded')
        require(t.data_location == onnx.TensorProto.DEFAULT and not t.external_data and not t.HasField('segment'),
                'external or segmented constants are unsupported')
        require(not t.double_data and not t.int32_data and not t.int64_data and not t.uint64_data and not t.string_data,
                'mixed constant encodings are unsupported')
        require(bool(t.raw_data) != bool(t.float_data), 'exactly one FP32 constant encoding required')
        if t.raw_data:
            require(len(t.raw_data) == math.prod(dims) * 4, 'raw constant byte count mismatch')
        else:
            require(len(t.float_data) == math.prod(dims), 'constant element count mismatch')
        a = numpy_helper.to_array(t)
        require(np.isfinite(a).all(), 'nonfinite constants are unsupported')
        arrays.append(a.copy())
    # Validate ONNX schema/type/shape semantics as well as this stricter subset.
    onnx.checker.check_model(model, full_check=True)
    return (m, k, n), arrays


HEADER = '''#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Experimental artifact-local interface, not the frozen ShortHand runtime ABI.
 * FP32 native-endian contiguous buffers; counts are elements. Workspace must
 * be disjoint from input/output; input/output may overlap. Caller owns storage
 * and must prevent concurrent mutation. Use separate workspace per call.
 * Returns 0 on success, 1 on bad buffers, 2 on nonfinite input/result.
 * Output is committed only on success; workspace is unspecified on failure. */
int sh_aot_infer(const float *input, size_t input_count, float *output,
                 size_t output_count, float *workspace, size_t workspace_count);
#ifdef __cplusplus
}
#endif
'''


def source(shape, arrays):
    m, k, n = shape
    vec_width = 8
    n_pad = ((n + vec_width - 1) // vec_width) * vec_width
    full_cols = (n // vec_width) * vec_width
    rem_cols = n - full_cols
    tail_width = 4 if rem_cols <= 4 else vec_width
    w_arr, b_arr = arrays
    padded_w = []
    for ki in range(k):
        row_vals = [float(v).hex() + 'f' for v in w_arr[ki]]
        row_vals.extend(['0x0.0p+0f'] * (n_pad - n))
        padded_w.extend(row_vals)
    padded_b = [float(v).hex() + 'f' for v in b_arr]
    padded_b.extend(['0x0.0p+0f'] * (n_pad - n))
    weights = ','.join(padded_w)
    bias = ','.join(padded_b)

    def emit_row_block_4():
        lines = []
        if full_cols == vec_width and rem_cols > 0:
            lines.append(f'''        {{
            alignas(32) float acc0[16]={{}},acc1[16]={{}},acc2[16]={{}},acc3[16]={{}};
            for(std::size_t inner=0;inner<{k};++inner) {{
                const float x0=in0[inner],x1=in1[inner],x2=in2[inner],x3=in3[inner];
                const float *__restrict__ w_row=weights+inner*{n_pad};
                for(std::size_t c=0;c<16;++c) {{
                    const float wv=w_row[c];
                    acc0[c]+=x0*wv; acc1[c]+=x1*wv; acc2[c]+=x2*wv; acc3[c]+=x3*wv;
                }}
            }}
            for(std::size_t c=0;c<16;++c) {{
                const float bv=bias[c];
                acc0[c]+=bv; acc1[c]+=bv; acc2[c]+=bv; acc3[c]+=bv;
            }}
            for(std::size_t c=0;c<{n};++c) {{
                work[(row+0)*{n}+c]=acc0[c];
                work[(row+1)*{n}+c]=acc1[c];
                work[(row+2)*{n}+c]=acc2[c];
                work[(row+3)*{n}+c]=acc3[c];
            }}
        }}''')
            return '\n'.join(lines)
        if full_cols > 0:
            lines.append(f'''        for(std::size_t col_base=0;col_base<{full_cols};col_base+={vec_width}) {{
            alignas(32) float acc0[{vec_width}]={{}},acc1[{vec_width}]={{}},acc2[{vec_width}]={{}},acc3[{vec_width}]={{}};
            for(std::size_t inner=0;inner<{k};++inner) {{
                const float x0=in0[inner],x1=in1[inner],x2=in2[inner],x3=in3[inner];
                const float *__restrict__ w_row=weights+inner*{n_pad}+col_base;
                for(std::size_t c=0;c<{vec_width};++c) {{
                    const float wv=w_row[c];
                    acc0[c]+=x0*wv; acc1[c]+=x1*wv; acc2[c]+=x2*wv; acc3[c]+=x3*wv;
                }}
            }}
            const float *__restrict__ b_tile=bias+col_base;
            for(std::size_t c=0;c<{vec_width};++c) {{
                const float bv=b_tile[c];
                work[(row+0)*{n}+col_base+c]=acc0[c]+bv;
                work[(row+1)*{n}+col_base+c]=acc1[c]+bv;
                work[(row+2)*{n}+col_base+c]=acc2[c]+bv;
                work[(row+3)*{n}+col_base+c]=acc3[c]+bv;
            }}
        }}''')
        if rem_cols > 0:
            lines.append(f'''        {{
            alignas(32) float acc0[{tail_width}]={{}},acc1[{tail_width}]={{}},acc2[{tail_width}]={{}},acc3[{tail_width}]={{}};
            for(std::size_t inner=0;inner<{k};++inner) {{
                const float x0=in0[inner],x1=in1[inner],x2=in2[inner],x3=in3[inner];
                const float *__restrict__ w_row=weights+inner*{n_pad}+{full_cols};
                for(std::size_t c=0;c<{tail_width};++c) {{
                    const float wv=w_row[c];
                    acc0[c]+=x0*wv; acc1[c]+=x1*wv; acc2[c]+=x2*wv; acc3[c]+=x3*wv;
                }}
            }}
            const float *__restrict__ b_tile=bias+{full_cols};
            for(std::size_t c=0;c<{tail_width};++c) {{
                const float bv=b_tile[c];
                acc0[c]+=bv; acc1[c]+=bv; acc2[c]+=bv; acc3[c]+=bv;
            }}
            for(std::size_t c=0;c<{rem_cols};++c) {{
                work[(row+0)*{n}+{full_cols}+c]=acc0[c];
                work[(row+1)*{n}+{full_cols}+c]=acc1[c];
                work[(row+2)*{n}+{full_cols}+c]=acc2[c];
                work[(row+3)*{n}+{full_cols}+c]=acc3[c];
            }}
        }}''')
        return '\n'.join(lines)

    def emit_row_block_1():
        lines = []
        if full_cols > 0:
            lines.append(f'''        for(std::size_t col_base=0;col_base<{full_cols};col_base+={vec_width}) {{
            alignas(32) float acc[{vec_width}]={{}};
            for(std::size_t inner=0;inner<{k};++inner) {{
                const float x0=in0[inner];
                const float *__restrict__ w_row=weights+inner*{n_pad}+col_base;
                for(std::size_t c=0;c<{vec_width};++c) acc[c]+=x0*w_row[c];
            }}
            const float *__restrict__ b_tile=bias+col_base;
            for(std::size_t c=0;c<{vec_width};++c) work[row*{n}+col_base+c]=acc[c]+b_tile[c];
        }}''')
        if rem_cols > 0:
            lines.append(f'''        {{
            alignas(32) float acc[{tail_width}]={{}};
            for(std::size_t inner=0;inner<{k};++inner) {{
                const float x0=in0[inner];
                const float *__restrict__ w_row=weights+inner*{n_pad}+{full_cols};
                for(std::size_t c=0;c<{tail_width};++c) acc[c]+=x0*w_row[c];
            }}
            const float *__restrict__ b_tile=bias+{full_cols};
            for(std::size_t c=0;c<{tail_width};++c) acc[c]+=b_tile[c];
            for(std::size_t c=0;c<{rem_cols};++c) work[row*{n}+{full_cols}+c]=acc[c];
        }}''')
        return '\n'.join(lines)

    m_full = (m // 4) * 4
    kernel_body_parts = []
    if m_full > 0:
        kernel_body_parts.append(f'''    for(std::size_t row=0;row<{m_full};row+=4) {{
        const float *__restrict__ in0=input+(row+0)*{k};
        const float *__restrict__ in1=input+(row+1)*{k};
        const float *__restrict__ in2=input+(row+2)*{k};
        const float *__restrict__ in3=input+(row+3)*{k};
{emit_row_block_4()}
    }}''')
    if m_full < m:
        kernel_body_parts.append(f'''    for(std::size_t row={m_full};row<{m};++row) {{
        const float *__restrict__ in0=input+row*{k};
{emit_row_block_1()}
    }}''')
    kernel_body = '\n'.join(kernel_body_parts)

    return f'''// Generated immutable model constants; no ONNX Runtime dependency.
#include "model.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559, "IEEE FP32 required");
namespace {{
alignas(32) constexpr float weights[{k * n_pad}] = {{{weights}}};
alignas(32) constexpr float bias[{n_pad}] = {{{bias}}};
bool region(const float *p, std::size_t count) {{
    const auto start=reinterpret_cast<std::uintptr_t>(p);
    return p && start % alignof(float)==0 && count <= (UINTPTR_MAX-start)/sizeof(float);
}}
bool overlap(const float *a,std::size_t an,const float *b,std::size_t bn) {{
    const auto x=reinterpret_cast<std::uintptr_t>(a),y=reinterpret_cast<std::uintptr_t>(b);
    return x < y+bn*sizeof(float) && y < x+an*sizeof(float);
}}
bool all_finite(const float *__restrict__ values,std::size_t count) {{
    std::uint32_t bad=0;
    for(std::size_t i=0;i<count;++i) {{
        std::uint32_t bits;
        std::memcpy(&bits,values+i,sizeof(bits));
        bad|=((bits&0x7f800000U)==0x7f800000U)?~0U:0U;
    }}
    return bad==0;
}}
// Strict increasing-k FP32 reduction; input and work are proven disjoint by sh_aot_infer.
void compute_kernel(const float *__restrict__ input,float *__restrict__ work) {{
{kernel_body}
}}
}}
extern "C" int sh_aot_infer(const float *input,std::size_t input_count,float *output,
                           std::size_t output_count,float *work,std::size_t work_count) {{
    if(input_count!={m*k} || output_count!={m*n} || work_count!={m*n} ||
       !region(input,input_count) || !region(output,output_count) || !region(work,work_count) ||
       overlap(work,work_count,input,input_count) || overlap(work,work_count,output,output_count)) return 1;
    if(!all_finite(input,input_count)) return 2;
    compute_kernel(input,work);
    if(!all_finite(work,work_count)) return 2;
    std::memcpy(output,work,output_count*sizeof(float));
    return 0;
}}
'''


def emit(model_path, output):
    # Read one bounded snapshot; record its digest rather than reopening it.
    with model_path.open('rb') as stream:
        data = stream.read(MAX_MODEL_BYTES + 1)
    shape, arrays = inspect_model(data)
    output.mkdir(parents=True, exist_ok=True)
    require(not any(output.iterdir()), 'use a fresh output directory')
    (output / 'model.h').write_text(HEADER)
    (output / 'model.cpp').write_text(source(shape, arrays))
    (output / 'model.onnx').write_bytes(data)
    manifest = dict(schema='shorthand.aot.static_affine.v1', experimental=True,
                    backend='C++17 source AOT; not MLIR/source-language integration',
                    shape=dict(batch=shape[0], inputs=shape[1], outputs=shape[2]),
                    model_sha256=hashlib.sha256(data).hexdigest(),
                    workspace_bytes=shape[0]*shape[2]*4,
                    precision='FP32; fast-math and contraction must be disabled',
                    source_sha256=hashlib.sha256((output/'model.cpp').read_bytes()).hexdigest(),
                    header_sha256=hashlib.sha256((output/'model.h').read_bytes()).hexdigest(),
                    latency_claim_authorized=False, energy_claim_authorized=False)
    (output/'manifest.json').write_text(json.dumps(manifest, indent=2, sort_keys=True)+'\n')
    return manifest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('model', type=pathlib.Path)
    parser.add_argument('--output', type=pathlib.Path, required=True)
    args = parser.parse_args()
    emit(args.model, args.output)


if __name__ == '__main__':
    main()
