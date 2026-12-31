#include "Interpreter.h"
#include "../runtime/TensorLoader.h"

#include "../ai_runtime/AI_Runtime.h"
#include "../ast/SourceRange.h"
#include "../runtime/ShorthandRuntimeV2.h"
#include "../type_system/ProductionTypeSystem.h"
#include "../../../../abi/shorthand_core_ffi_v1.h"
#include "../util/StringUnescape.h"
#include "DiagnosticCodes.h"
#include "Diagnostics.h"

#include <cstdint>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

namespace diag = shorthand::diagnostics;
using std::cerr;
using std::cin;
using std::cout;
using std::endl;
using std::string;
using std::vector;

static std::uint16_t float32ToFloat16(float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    const std::uint32_t sign = (bits >> 16) & 0x8000u;
    std::int32_t exp = static_cast<std::int32_t>((bits >> 23) & 0xFFu) - 127 + 15;
    std::uint32_t mant = bits & 0x007FFFFFu;
    if (exp <= 0) {
        if (exp < -10)
            return static_cast<std::uint16_t>(sign);
        mant |= 0x00800000u;
        const std::uint32_t shift = static_cast<std::uint32_t>(14 - exp);
        std::uint32_t half_mant = mant >> shift;
        if ((mant >> (shift - 1)) & 1u)
            half_mant += 1u;
        return static_cast<std::uint16_t>(sign | half_mant);
    }
    if (exp >= 31) {
        if (exp == 143 && mant != 0)
            return static_cast<std::uint16_t>(sign | 0x7E00u);
        return static_cast<std::uint16_t>(sign | 0x7C00u);
    }
    std::uint32_t half = sign | (static_cast<std::uint32_t>(exp) << 10) | (mant >> 13);
    if (mant & 0x00001000u)
        half += 1u;
    return static_cast<std::uint16_t>(half);
}

static float float16ToFloat32(std::uint16_t h) {
    const std::uint32_t sign = (static_cast<std::uint32_t>(h & 0x8000u)) << 16;
    const std::uint32_t exp = (h >> 10) & 0x1Fu;
    std::uint32_t mant = h & 0x03FFu;
    std::uint32_t bits = 0;
    if (exp == 0) {
        if (mant == 0) {
            bits = sign;
        } else {
            int e = -14;
            while ((mant & 0x0400u) == 0) {
                mant <<= 1;
                --e;
            }
            mant &= 0x03FFu;
            bits = sign | (static_cast<std::uint32_t>(e + 127) << 23) | (mant << 13);
        }
    } else if (exp == 31) {
        bits = sign | 0x7F800000u | (mant << 13);
    } else {
        bits = sign | ((exp + 112u) << 23) | (mant << 13);
    }
    float out = 0.0f;
    std::memcpy(&out, &bits, sizeof(out));
    return out;
}

static bool checkedTensorProduct(const std::vector<std::int64_t> &dims, std::size_t elem_bytes,
                                 std::int64_t &total_elements) {
    if (dims.empty())
        return false;
    std::uint64_t prod = 1;
    constexpr std::uint64_t kMaxBytes = 1ULL << 30;
    for (std::int64_t d : dims) {
        if (d <= 0)
            return false;
        const std::uint64_t ud = static_cast<std::uint64_t>(d);
        if (prod > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) / ud)
            return false;
        prod *= ud;
        if (elem_bytes > 0 && prod > kMaxBytes / elem_bytes)
            return false;
    }
    total_elements = static_cast<std::int64_t>(prod);
    return true;
}

static std::size_t elementByteWidth(shorthand::ai::ElementType dtype) {
    switch (dtype) {
    case shorthand::ai::ElementType::Float64:
    case shorthand::ai::ElementType::Int64:
        return 8;
    case shorthand::ai::ElementType::Float32:
        return 4;
    case shorthand::ai::ElementType::Float16:
        return 2;
    case shorthand::ai::ElementType::Int32:
        return 4;
    case shorthand::ai::ElementType::Int8:
    case shorthand::ai::ElementType::UInt8:
    case shorthand::ai::ElementType::Bool:
        return 1;
    default:
        return 0;
    }
}

static int32_t toRuntimeV2Dtype(shorthand::ai::ElementType dtype) {
    switch (dtype) {
    case shorthand::ai::ElementType::Float32:
        return SHORT_TENSOR_DTYPE_FP32;
    case shorthand::ai::ElementType::Float64:
        return SHORT_TENSOR_DTYPE_FP64;
    case shorthand::ai::ElementType::Float16:
        return SHORT_TENSOR_DTYPE_FP16;
    case shorthand::ai::ElementType::Int32:
        return SHORT_TENSOR_DTYPE_INT32;
    case shorthand::ai::ElementType::Int8:
        return SHORT_TENSOR_DTYPE_INT8;
    default:
        return SHORT_TENSOR_DTYPE_UNKNOWN;
    }
}

static string unquoteShortString(const string &value)
{
    return shorthand::util::unescapeShortStringLiteral(value);
}

static vector<float> parseShortFloatCsv(const string &csv)
{
    vector<float> values;
    std::stringstream ss(csv);
    string token;
    while (getline(ss, token, ',')) {
        if (!token.empty()) values.push_back(stof(token));
    }
    return values;
}

static vector<int64_t> parseShortShapeCsv(const string &csv)
{
    return shorthand::ai::parseShapeCsv(csv);
}

static string extractAIReasonToken(const string &raw) {
    const std::size_t first = raw.find(':');
    if (first == string::npos)
        return raw;
    const std::size_t second = raw.find(':', first + 1);
    if (second == string::npos)
        return raw;
    return raw.substr(second + 1);
}

static string explainAIReason(const string &raw_reason) {
    const string token = extractAIReasonToken(raw_reason);
    if (token == "backend_not_available") {
        return "no compatible native AI backend (such as ONNX Runtime CPU) is available for this "
               "build or device policy. "
               "Next step: rebuild with ONNXRUNTIME_ROOT=/path/to/onnxruntime (or enable "
               "SHORTHAND_ENABLE_ONNXRUNTIME) "
               "and verify SHORTHAND_DEVICE_DENY and SHORTHAND_ALLOW_CPU_FALLBACK allow CPU "
               "execution.";
    }
    if (token == "no_execution_ready_hardware_backend") {
        return "no execution-ready hardware backend was found for this model (for example, ONNX "
               "Runtime CPU was not built in "
               "or the requested device is unavailable/denied). "
               "Next step: build with ONNXRUNTIME_ROOT=/path/to/onnxruntime for Linux x86_64 CPU "
               "execution, "
               "check SHORTHAND_DEVICE_DENY / SHORTHAND_DEVICE_OVERRIDE, or include `fallback` in "
               "`backend_preference`.";
    }
    if (token == "backend_device_not_production_qualified") {
        return "the selected backend/device is not production-qualified; ShortHand v1 only "
               "qualifies `onnxruntime_cpu` "
               "on Linux x86_64 CPU hosts for production execution. "
               "Next step: target `onnxruntime_cpu` on Linux x86_64, or set "
               "SHORTHAND_ALLOW_UNQUALIFIED_BACKEND_HARDWARE=1 "
               "to opt into experimental unqualified hardware execution.";
    }
    if (token == "unknown_model") {
        return "the model referenced by `infer` has not been declared or executed yet. "
               "Next step: declare `model <name> { ... };` before the `infer` statement and check "
               "that the model name matches.";
    }
    if (token == "unknown_tensor") {
        return "the input tensor referenced by `infer` has not been declared or executed yet. "
               "Next step: declare `tensor <name> <type> \"<shape>\";` before the `infer` "
               "statement and check that the tensor name matches.";
    }
    if (token == "missing_model_path") {
        return "the model file path is empty. "
               "Next step: provide a valid `.onnx` model path (for example, "
               "`examples/models/demo_linear.onnx`).";
    }
    if (token == "input_shape_mismatch") {
        return "the input data element count does not match the declared tensor shape. "
               "Next step: ensure the number of input values equals the product of the declared "
               "shape dimensions.";
    }
    if (token.rfind("onnxruntime_exception:", 0) == 0) {
        return "ONNX Runtime failed while loading or executing the model (" + token.substr(22) +
               "). "
               "Next step: verify that the `.onnx` file exists, is readable, and matches the "
               "declared float32 input/output shapes.";
    }
    return "AI inference failed (" + raw_reason +
           "). "
           "Next step: verify the model path, tensor shapes, and backend configuration (for "
           "example, ONNXRUNTIME_ROOT).";
}

static shorthand::ai::ModelSpec toModelSpec(const ModelDeclarationData &d)
{
    shorthand::ai::ModelSpec spec;
    spec.name = d.name;
    spec.path = d.path;
    spec.format = shorthand::ai::parseModelFormat(d.format);
    spec.task = d.task;
    const auto elem = shorthand::ai::parseElementType(d.precision);
    spec.precision = elem == shorthand::ai::ElementType::Float32 ? "float32" : d.precision;
    spec.input = {"input", elem, shorthand::ai::parseShapeCsv(d.input_shape)};
    spec.input.element_count = shorthand::ai::productOfShape(spec.input.shape);
    spec.output = {"output", elem, shorthand::ai::parseShapeCsv(d.output_shape)};
    spec.output.element_count = shorthand::ai::productOfShape(spec.output.shape);
    for (std::size_t i = 0; i < d.input_shapes.size(); ++i) {
        shorthand::ai::TensorSpec ts;
        ts.name = "input_" + std::to_string(i);
        ts.element_type = elem;
        ts.shape = shorthand::ai::parseShapeCsv(d.input_shapes[i]);
        ts.element_count = shorthand::ai::productOfShape(ts.shape);
        spec.inputs.push_back(std::move(ts));
    }
    for (std::size_t i = 0; i < d.output_shapes.size(); ++i) {
        shorthand::ai::TensorSpec ts;
        ts.name = "output_" + std::to_string(i);
        ts.element_type = elem;
        ts.shape = shorthand::ai::parseShapeCsv(d.output_shapes[i]);
        ts.element_count = shorthand::ai::productOfShape(ts.shape);
        spec.outputs.push_back(std::move(ts));
    }
    for (const auto &backend : d.backend_preference)
        spec.backend_preference.push_back(shorthand::ai::parseBackendKind(backend));
    spec.compact = d.compact;
    spec.allow_fallback = true;
    if (d.has_quality_guardrail) {
        spec.quality_metric = d.quality_guardrail.metric;
        spec.quality_op = d.quality_guardrail.op;
        spec.quality_threshold = d.quality_guardrail.threshold;
    }
    return spec;
}

Interpreter::Interpreter(const std::string &source_path)
    : entry_source(source_path), active_source(source_path)
{
    frames.push_back(Frame{});
}

Interpreter::Frame &Interpreter::globalFrame()
{
    if (frames.empty()) frames.push_back(Frame{});
    return frames.front();
}

Interpreter::RuntimeValue Interpreter::defaultValue(ShortType type)
{
    RuntimeValue value;
    value.type = type;
    return value;
}

Interpreter::RuntimeValue
Interpreter::defaultCompositeValue(const std::string &composite_name) const {
    RuntimeValue value;
    value.type = ShortType::Composite;
    value.composite_name = composite_name;
    const auto it = composite_types.find(composite_name);
    if (it == composite_types.end())
        return value;
    const auto &decl = it->second;
    value.composite_kind = decl.kind;
    switch (decl.kind) {
    case CompositeTypeKind::Record:
        for (const auto &field : decl.fields) {
            value.fields.push_back(defaultValue(field.type));
        }
        break;
    case CompositeTypeKind::Enum:
        value.tag = 0;
        break;
    case CompositeTypeKind::Option:
        value.tag = 0;
        value.fields.push_back(defaultValue(decl.payload_type));
        break;
    case CompositeTypeKind::Result:
        value.tag = 0;
        value.fields.push_back(defaultValue(decl.payload_type));
        value.fields.push_back(defaultValue(decl.error_type));
        break;
    case CompositeTypeKind::Slice:
        value.slice_offset = 0;
        value.slice_length = 0;
        break;
    }
    return value;
}

Interpreter::RuntimeValue Interpreter::constructSlice(const void *node,
                                                      const std::string &composite_name,
                                                      const std::string &owner_symbol,
                                                      AST_EXPRESSION_RULE *offset_expr,
                                                      AST_EXPRESSION_RULE *length_expr) {
    const IntValue offset = evaluate(offset_expr).int_value;
    if (runtime_failed)
        return defaultCompositeValue(composite_name);
    const IntValue length = evaluate(length_expr).int_value;
    if (runtime_failed)
        return defaultCompositeValue(composite_name);
    const auto owner_it = globalFrame().arrays.find(owner_symbol);
    if (owner_it == globalFrame().arrays.end()) {
        runtimeError(node, diag::RuntimeInvalidState,
                     "slice owner array is not declared: `" + owner_symbol + "`");
        return defaultCompositeValue(composite_name);
    }
    const std::int64_t owner_extent = static_cast<std::int64_t>(owner_it->second.size());
    if (offset < 0 || length < 0 ||
        static_cast<std::int64_t>(offset) + static_cast<std::int64_t>(length) > owner_extent) {
        runtimeError(node, diag::RuntimeArrayBounds,
                     "slice range is outside owner array bounds for `" + owner_symbol + "`");
        return defaultCompositeValue(composite_name);
    }
    RuntimeValue slice = defaultCompositeValue(composite_name);
    slice.slice_owner = owner_symbol;
    slice.slice_offset = offset;
    slice.slice_length = length;
    return slice;
}

bool Interpreter::truthy(const RuntimeValue &value)
{
    if (value.type == ShortType::Float) return value.float_value != 0.0;
    if (value.type == ShortType::String) return !value.string_value.empty();
    return value.int_value != 0;
}

Interpreter::RuntimeValue Interpreter::evaluate(AST_EXPRESSION_RULE *expression)
{
    current_value = defaultValue(ShortType::Int);
    if (expression != nullptr) expression->accept(*this);
    return current_value;
}

void Interpreter::initializeDeclarationsInto(AST_DATA_DECLARATION_BLOCK *decl_block, Frame &frame)
{
    if (decl_block == nullptr) return;
    for (const auto &comp : decl_block->composite_types) {
        const std::string key = comp.mangled_name.empty() ? comp.name : comp.mangled_name;
        composite_types[key] = comp;
    }
    for (const auto &entry : decl_block->typed_scalars) {
        const std::string sym = entry.resolved_symbol.empty() ? entry.name : entry.resolved_symbol;
        RuntimeValue init = entry.type == ShortType::Composite
                                ? defaultCompositeValue(entry.resolved_composite_name.empty()
                                                            ? entry.composite_type_name
                                                            : entry.resolved_composite_name)
                                : defaultValue(entry.type);
        if (!frame.scalars.emplace(sym, std::move(init)).second) {
            runtimeError(decl_block, diag::RuntimeInvalidState,
                         "duplicate scalar declaration reached runtime: `" + sym + "`");
            return;
        }
    }
    for (const auto &entry : decl_block->typed_arrays) {
        const std::string sym = entry.resolved_symbol.empty() ? entry.name : entry.resolved_symbol;
        if (!frame.arrays
                 .emplace(sym, vector<RuntimeValue>(static_cast<std::size_t>(entry.size),
                                                    defaultValue(entry.type)))
                 .second) {
            runtimeError(decl_block, diag::RuntimeInvalidState,
                         "duplicate array declaration reached runtime: `" + sym + "`");
            return;
        }
    }
}

void Interpreter::initializeDeclarations(AST_DATA_DECLARATION_BLOCK *decl_block)
{
    if (frames.empty()) frames.push_back(Frame{});
    initializeDeclarationsInto(decl_block, frames.back());
}

void Interpreter::registerFunctions(AST_FUNCTION_LIST_RULE *list, const std::string &source_path)
{
    if (list == nullptr) return;
    for (AST_FUNCTION_RULE *function : list->functions) {
        if (function == nullptr || function->function_name == nullptr) continue;
        const std::string sym = function->resolved_symbol.empty()
                                    ? std::string(function->function_name)
                                    : function->resolved_symbol;
        functions[sym] = function;
        function_sources[function] = source_path;
    }
}

bool Interpreter::addLibraryProgram(AST_PROGRAM *program, const std::string &source_path)
{
    if (program == nullptr) return false;
    initializeDeclarationsInto(program->decl_block, globalFrame());
    registerFunctions(program->functions, source_path);
    return true;
}

bool Interpreter::readScalar(const std::string &name, RuntimeValue &value) const
{
    for (auto it = frames.rbegin(); it != frames.rend(); ++it) {
        auto found = it->scalars.find(name);
        if (found != it->scalars.end()) {
            value = found->second;
            return true;
        }
    }
    return false;
}

bool Interpreter::writeScalar(const std::string &name, const RuntimeValue &value)
{
    for (auto it = frames.rbegin(); it != frames.rend(); ++it) {
        auto found = it->scalars.find(name);
        if (found != it->scalars.end()) {
            if (found->second.type != value.type) return false;
            found->second = value;
            return true;
        }
    }
    return false;
}

bool Interpreter::readArray(const std::string &name, int index, RuntimeValue &value) const
{
    for (auto it = frames.rbegin(); it != frames.rend(); ++it) {
        auto found = it->arrays.find(name);
        if (found == it->arrays.end()) continue;
        if (index < 0 || static_cast<std::size_t>(index) >= found->second.size()) return false;
        value = found->second[static_cast<std::size_t>(index)];
        return true;
    }
    return false;
}

bool Interpreter::writeArray(const std::string &name, int index, const RuntimeValue &value)
{
    for (auto it = frames.rbegin(); it != frames.rend(); ++it) {
        auto found = it->arrays.find(name);
        if (found == it->arrays.end()) continue;
        if (index < 0 || static_cast<std::size_t>(index) >= found->second.size()) return false;
        if (found->second[static_cast<std::size_t>(index)].type != value.type) return false;
        found->second[static_cast<std::size_t>(index)] = value;
        return true;
    }
    return false;
}

void Interpreter::runtimeError(const void *node, const char *code, const std::string &message)
{
    runtime_failed = true;
    SourceRange range = shorthand_get_ast_source_range(node);
    if (!range.valid()) {
        range.begin.line = range.end.line = 1;
        range.begin.column = range.end.column = 1;
    }
    const string source = active_source.empty() ? (entry_source.empty() ? "<runtime>" : entry_source) : active_source;
    Diagnostics diagnostics;
    diagnostics.setSourceFile(source);
    diagnostics.errorAtRange(range, code == nullptr ? "" : code, message);
    diagnostics.print();
}

static Interpreter::IntValue fromUnsigned32(std::uint32_t value)
{
    if (value <= static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
        return static_cast<std::int32_t>(value);
    const std::uint32_t distance = std::numeric_limits<std::uint32_t>::max() - value;
    return static_cast<std::int32_t>(-1 - static_cast<std::int64_t>(distance));
}

Interpreter::IntValue Interpreter::wrapAdd(IntValue left, IntValue right)
{
    return fromUnsigned32(static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right));
}

Interpreter::IntValue Interpreter::wrapSub(IntValue left, IntValue right)
{
    return fromUnsigned32(static_cast<std::uint32_t>(left) - static_cast<std::uint32_t>(right));
}

Interpreter::IntValue Interpreter::wrapMul(IntValue left, IntValue right)
{
    return fromUnsigned32(static_cast<std::uint32_t>(left) * static_cast<std::uint32_t>(right));
}

bool Interpreter::invokeBuiltin(const void *call_node, const std::string &name,
                                const std::vector<AST_EXPRESSION_RULE *> &arg_nodes,
                                RuntimeValue &result) {
    if (name.rfind("std.math.", 0) == 0) {
        const std::string op = name.substr(9);
        vector<RuntimeValue> args;
        args.reserve(arg_nodes.size());
        for (AST_EXPRESSION_RULE *a : arg_nodes) {
            args.push_back(evaluate(a));
            if (runtime_failed)
                return true;
        }
        if (op == "sqrt" || op == "exp" || op == "log" || op == "sin" || op == "cos") {
            const double x = args[0].float_value;
            if ((op == "sqrt" && x < 0.0) || (op == "log" && x <= 0.0)) {
                runtimeError(call_node, diag::RuntimeArithmeticDomainError,
                             name + " domain error for input value");
                return true;
            }
            result = defaultValue(ShortType::Float);
            if (op == "sqrt")
                result.float_value = std::sqrt(x);
            else if (op == "exp")
                result.float_value = std::exp(x);
            else if (op == "log")
                result.float_value = std::log(x);
            else if (op == "sin")
                result.float_value = std::sin(x);
            else
                result.float_value = std::cos(x);
            return true;
        }
        if (op == "abs") {
            if (args[0].type == ShortType::Float) {
                result = defaultValue(ShortType::Float);
                result.float_value = std::fabs(args[0].float_value);
            } else {
                result = defaultValue(ShortType::Int);
                if (args[0].int_value == std::numeric_limits<IntValue>::min()) {
                    result.int_value = args[0].int_value;
                } else {
                    result.int_value =
                        args[0].int_value < 0 ? -args[0].int_value : args[0].int_value;
                }
            }
            return true;
        }
        if (op == "min" || op == "max") {
            if (args[0].type == ShortType::Float) {
                result = defaultValue(ShortType::Float);
                result.float_value = (op == "min")
                                         ? std::fmin(args[0].float_value, args[1].float_value)
                                         : std::fmax(args[0].float_value, args[1].float_value);
            } else {
                result = defaultValue(ShortType::Int);
                result.int_value = (op == "min") ? std::min(args[0].int_value, args[1].int_value)
                                                 : std::max(args[0].int_value, args[1].int_value);
            }
            return true;
        }
        runtimeError(call_node, diag::RuntimeInvalidState, "unknown std.math builtin: " + name);
        return true;
    }

    if (name.rfind("std.str.", 0) == 0) {
        const std::string op = name.substr(8);
        vector<RuntimeValue> args;
        args.reserve(arg_nodes.size());
        for (AST_EXPRESSION_RULE *a : arg_nodes) {
            args.push_back(evaluate(a));
            if (runtime_failed)
                return true;
        }
        auto makeValidatedString = [&](const std::string &raw, std::string &out) -> bool {
            short_core_string *handle = nullptr;
            const short_core_status status =
                short_core_string_create(raw.data(), raw.size(), &handle);
            if (status != SHORT_CORE_OK || handle == nullptr) {
                runtimeError(call_node, diag::RuntimeInvalidState,
                             name + " failed UTF-8 validation via ShorthandCore: " +
                                 std::string(short_core_status_name(status)));
                return false;
            }
            short_core_string_view view{nullptr, 0};
            const short_core_status view_status = short_core_string_view_get(handle, &view);
            if (view_status != SHORT_CORE_OK) {
                short_core_string_destroy(handle);
                runtimeError(call_node, diag::RuntimeInvalidState,
                             "ShorthandCore string view failed");
                return false;
            }
            out.assign(view.data, view.length);
            short_core_string_destroy(handle);
            return true;
        };
        if (op == "length") {
            short_core_string *handle = nullptr;
            const short_core_status status = short_core_string_create(
                args[0].string_value.data(), args[0].string_value.size(), &handle);
            if (status != SHORT_CORE_OK || handle == nullptr) {
                runtimeError(call_node, diag::RuntimeInvalidState,
                             "std.str.length failed ShorthandCore UTF-8 validation");
                return true;
            }
            short_core_string_view view{nullptr, 0};
            short_core_string_view_get(handle, &view);
            result = defaultValue(ShortType::Int);
            result.int_value = static_cast<IntValue>(view.length);
            short_core_string_destroy(handle);
            return true;
        }
        if (op == "from_utf8" || op == "create") {
            result = defaultValue(ShortType::String);
            makeValidatedString(args[0].string_value, result.string_value);
            return true;
        }
        if (op == "concat") {
            std::string combined = args[0].string_value + args[1].string_value;
            result = defaultValue(ShortType::String);
            makeValidatedString(combined, result.string_value);
            return true;
        }
        if (op == "slice") {
            const std::string &src = args[0].string_value;
            const std::int64_t start = args[1].int_value;
            const std::int64_t len = args[2].int_value;
            if (start < 0 || len < 0 ||
                static_cast<std::uint64_t>(start) + static_cast<std::uint64_t>(len) > src.size()) {
                runtimeError(call_node, diag::RuntimeArrayBounds,
                             "std.str.slice bounds out of range");
                return true;
            }
            std::string sliced =
                src.substr(static_cast<std::size_t>(start), static_cast<std::size_t>(len));
            result = defaultValue(ShortType::String);
            makeValidatedString(sliced, result.string_value);
            return true;
        }
        runtimeError(call_node, diag::RuntimeInvalidState, "unknown std.str builtin: " + name);
        return true;
    }

    if (name.rfind("std.tensor.", 0) == 0) {
        const std::string op = name.substr(11);
        auto getTensor = [&](AST_EXPRESSION_RULE *node) -> RuntimeTensor * {
            auto *var = dynamic_cast<AST_SIMPLE_VARIABLE *>(node);
            if (!var) {
                runtimeError(call_node, diag::RuntimeInvalidState,
                             name + " expects tensor identifier");
                return nullptr;
            }
            auto it = tensorValues.find(var->variable_name);
            if (it == tensorValues.end()) {
                runtimeError(call_node, diag::RuntimeInvalidState,
                             "tensor `" + var->variable_name + "` has not been initialized");
                return nullptr;
            }
            return &it->second;
        };
        auto readElemDouble = [](const RuntimeTensor &t, std::size_t idx) -> double {
            const auto dt = shorthand::ai::parseElementType(t.element_type);
            switch (dt) {
            case shorthand::ai::ElementType::Float32:
                return static_cast<double>(t.f32_data[idx]);
            case shorthand::ai::ElementType::Float64:
                return t.f64_data[idx];
            case shorthand::ai::ElementType::Float16:
                return static_cast<double>(float16ToFloat32(t.f16_data[idx]));
            case shorthand::ai::ElementType::Int32:
                return static_cast<double>(t.i32_data[idx]);
            case shorthand::ai::ElementType::Int8:
                return static_cast<double>(t.i8_data[idx]);
            default:
                return 0.0;
            }
        };
        auto writeElemDouble = [](RuntimeTensor &t, std::size_t idx, double v) {
            const auto dt = shorthand::ai::parseElementType(t.element_type);
            switch (dt) {
            case shorthand::ai::ElementType::Float32:
                t.f32_data[idx] = static_cast<float>(v);
                break;
            case shorthand::ai::ElementType::Float64:
                t.f64_data[idx] = v;
                break;
            case shorthand::ai::ElementType::Float16:
                t.f16_data[idx] = float32ToFloat16(static_cast<float>(v));
                break;
            case shorthand::ai::ElementType::Int32:
                t.i32_data[idx] = static_cast<std::int32_t>(v);
                break;
            case shorthand::ai::ElementType::Int8:
                t.i8_data[idx] = static_cast<std::int8_t>(v);
                break;
            default:
                break;
            }
        };

        result = defaultValue(ShortType::Void);
        if (op == "add" || op == "sub" || op == "mul") {
            RuntimeTensor *a = getTensor(arg_nodes[0]);
            RuntimeTensor *b = getTensor(arg_nodes[1]);
            RuntimeTensor *out = getTensor(arg_nodes[2]);
            if (!a || !b || !out)
                return true;
            if (a->dims != b->dims || a->dims != out->dims ||
                a->total_elements != out->total_elements) {
                runtimeError(call_node, diag::RuntimeArrayBounds,
                             name + " runtime tensor shape mismatch");
                return true;
            }
            const auto dt = shorthand::ai::parseElementType(a->element_type);
            const std::size_t n = static_cast<std::size_t>(a->total_elements);
            for (std::size_t i = 0; i < n; ++i) {
                if (dt == shorthand::ai::ElementType::Int32) {
                    const std::int32_t av = a->i32_data[i];
                    const std::int32_t bv = b->i32_data[i];
                    if (op == "add")
                        out->i32_data[i] = wrapAdd(av, bv);
                    else if (op == "sub")
                        out->i32_data[i] = wrapSub(av, bv);
                    else
                        out->i32_data[i] = wrapMul(av, bv);
                } else if (dt == shorthand::ai::ElementType::Int8) {
                    const std::int32_t av = a->i8_data[i];
                    const std::int32_t bv = b->i8_data[i];
                    std::int32_t r =
                        (op == "add") ? (av + bv) : (op == "sub" ? (av - bv) : (av * bv));
                    out->i8_data[i] = static_cast<std::int8_t>(r);
                } else {
                    const double av = readElemDouble(*a, i);
                    const double bv = readElemDouble(*b, i);
                    const double r =
                        (op == "add") ? (av + bv) : (op == "sub" ? (av - bv) : (av * bv));
                    writeElemDouble(*out, i, r);
                }
            }
            return true;
        }
        if (op == "scale") {
            RuntimeTensor *a = getTensor(arg_nodes[0]);
            const RuntimeValue s = evaluate(arg_nodes[1]);
            if (runtime_failed)
                return true;
            RuntimeTensor *out = getTensor(arg_nodes[2]);
            if (!a || !out)
                return true;
            if (a->dims != out->dims || a->total_elements != out->total_elements) {
                runtimeError(call_node, diag::RuntimeArrayBounds,
                             "std.tensor.scale runtime tensor shape mismatch");
                return true;
            }
            const auto dt = shorthand::ai::parseElementType(a->element_type);
            const std::size_t n = static_cast<std::size_t>(a->total_elements);
            for (std::size_t i = 0; i < n; ++i) {
                if (dt == shorthand::ai::ElementType::Int32) {
                    out->i32_data[i] = wrapMul(a->i32_data[i], s.int_value);
                } else if (dt == shorthand::ai::ElementType::Int8) {
                    out->i8_data[i] = static_cast<std::int8_t>(
                        static_cast<std::int32_t>(a->i8_data[i]) * s.int_value);
                } else {
                    writeElemDouble(*out, i, readElemDouble(*a, i) * s.float_value);
                }
            }
            return true;
        }
        if (op == "matmul") {
            RuntimeTensor *a = getTensor(arg_nodes[0]);
            RuntimeTensor *b = getTensor(arg_nodes[1]);
            RuntimeTensor *out = getTensor(arg_nodes[2]);
            if (!a || !b || !out)
                return true;
            if (a->dims.size() != 2 || b->dims.size() != 2 || out->dims.size() != 2 ||
                a->dims[1] != b->dims[0] || out->dims[0] != a->dims[0] ||
                out->dims[1] != b->dims[1]) {
                runtimeError(call_node, diag::RuntimeArrayBounds,
                             "std.tensor.matmul runtime shape mismatch");
                return true;
            }
            const std::size_t M = static_cast<std::size_t>(a->dims[0]);
            const std::size_t K = static_cast<std::size_t>(a->dims[1]);
            const std::size_t N = static_cast<std::size_t>(b->dims[1]);
            const auto dt = shorthand::ai::parseElementType(a->element_type);
            for (std::size_t i = 0; i < M; ++i) {
                for (std::size_t j = 0; j < N; ++j) {
                    if (dt == shorthand::ai::ElementType::Int32) {
                        std::int32_t acc = 0;
                        for (std::size_t k = 0; k < K; ++k) {
                            acc = wrapAdd(acc,
                                          wrapMul(a->i32_data[i * K + k], b->i32_data[k * N + j]));
                        }
                        out->i32_data[i * N + j] = acc;
                    } else if (dt == shorthand::ai::ElementType::Int8) {
                        std::int32_t acc = 0;
                        for (std::size_t k = 0; k < K; ++k) {
                            acc += static_cast<std::int32_t>(a->i8_data[i * K + k]) *
                                   static_cast<std::int32_t>(b->i8_data[k * N + j]);
                        }
                        out->i8_data[i * N + j] = static_cast<std::int8_t>(acc);
                    } else {
                        double acc = 0.0;
                        for (std::size_t k = 0; k < K; ++k) {
                            acc += readElemDouble(*a, i * K + k) * readElemDouble(*b, k * N + j);
                        }
                        writeElemDouble(*out, i * N + j, acc);
                    }
                }
            }
            return true;
        }
        runtimeError(call_node, diag::RuntimeInvalidState, "unknown std.tensor builtin: " + name);
        return true;
    }

    return false;
}

int Interpreter::invokeFunction(const void *call_node,
                                const std::string &name,
                                const std::vector<RuntimeValue> &arguments,
                                RuntimeValue &result)
{
    auto found = functions.find(name);
    if (found == functions.end() || found->second == nullptr) {
        runtimeError(call_node, diag::RuntimeInvalidState, "function registry missing `" + name + "`");
        return 1;
    }
    AST_FUNCTION_RULE *function = found->second;
    if (function->parameters == nullptr || !function->parameters->array_ints.empty()) {
        runtimeError(call_node, diag::RuntimeInvalidState,
                     "unsupported function parameter layout for `" + name + "`");
        return 1;
    }
    if (function->parameters->single_ints.size() != arguments.size()) {
        runtimeError(call_node, diag::SemanticFunctionArityMismatch,
                     "function " + name + " arity changed after semantic validation");
        return 1;
    }
    if (call_depth >= kMaxCallDepth) {
        runtimeError(call_node, diag::RuntimeInvalidState,
                     "maximum deterministic function call depth exceeded");
        return 1;
    }

    Frame frame;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        if (i >= function->parameters->typed_scalars.size() ||
            function->parameters->typed_scalars[i].type != arguments[i].type) {
            runtimeError(call_node, diag::RuntimeInvalidState,
                         "function argument type mismatch reached runtime after semantic validation");
            return 1;
        }
        frame.scalars[function->parameters->typed_scalars[i].name] = arguments[i];
    }

    const FlowSignal caller_flow = flow;
    const string caller_goto_target = goto_target;
    const RuntimeValue caller_return = return_value;
    const string caller_source = active_source;
    frames.push_back(std::move(frame));
    ++call_depth;
    flow = FlowSignal::Normal;
    goto_target.clear();
    return_value = function->type == ShortType::Composite
                       ? defaultCompositeValue(function->resolved_return_composite_name.empty()
                                                   ? function->return_composite_name
                                                   : function->resolved_return_composite_name)
                       : defaultValue(function->type);
    auto source = function_sources.find(function);
    if (source != function_sources.end()) active_source = source->second;

    if (function->block_statement) function->block_statement->accept(*this);

    if (flow == FlowSignal::Break || flow == FlowSignal::Continue || flow == FlowSignal::Goto) {
        runtimeError(function, diag::RuntimeInvalidState,
                     "control-flow signal escaped function `" + name + "`");
    }
    if (!runtime_failed && function->type != ShortType::Void && flow != FlowSignal::Return) {
        runtimeError(function, diag::RuntimeInvalidState,
                     "non-void function completed without a return value: `" + name + "`");
    }
    result = flow == FlowSignal::Return ? return_value : defaultValue(function->type);

    --call_depth;
    frames.pop_back();
    active_source = caller_source;
    flow = caller_flow;
    goto_target = caller_goto_target;
    return_value = caller_return;
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_PROGRAM *program)
{
    initializeDeclarations(program->decl_block);
    registerFunctions(program->functions, entry_source);
    if (program->code_block) program->code_block->accept(*this);
    if (!runtime_failed && flow != FlowSignal::Normal)
        runtimeError(program, diag::RuntimeInvalidState, "control-flow signal escaped the top-level program");
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_DATA_DECLARATION_BLOCK *decl_block)
{
    initializeDeclarations(decl_block);
    return 0;
}

int Interpreter::visit(AST_FUNCTION_LIST_RULE *list)
{
    registerFunctions(list, active_source.empty() ? entry_source : active_source);
    return 0;
}

int Interpreter::visit(AST_LOGIC_BLOCK *code_block)
{
    if (code_block->block_statement) code_block->block_statement->accept(*this);
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_FUNCTION_RULE *) { return 0; }

int Interpreter::visit(AST_FUNCTION_CALL_RULE *function)
{
    vector<RuntimeValue> arguments;
    if (function->parameters) {
        for (AST_VARIABLE_RULE *parameter : function->parameters->variables) {
            arguments.push_back(evaluate(parameter));
            if (runtime_failed) return 1;
        }
    }
    RuntimeValue ignored = defaultValue(ShortType::Void);
    const std::string callee =
        !function->resolved_symbol.empty()
            ? function->resolved_symbol
            : (function->function_name == nullptr ? string() : string(function->function_name));
    return invokeFunction(function, callee, arguments, ignored);
}

int Interpreter::visit(AST_EXPRESSION_STATEMENT_RULE *expression_statement)
{
    if (expression_statement->expression) evaluate(expression_statement->expression);
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_ASSIGNMENT_RULE *assignment_statement)
{
    const RuntimeValue value = evaluate(assignment_statement->expression);
    if (runtime_failed) return 1;
    if (auto *member = dynamic_cast<AST_MEMBER_VARIABLE *>(assignment_statement->variable)) {
        if (member->resolved_kind == AST_MEMBER_VARIABLE::ResolvedKind::ModuleGlobal) {
            if (!writeScalar(member->resolved_symbol, value)) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "module global assignment target is not declared: `" +
                                 member->resolved_symbol + "`");
                return 1;
            }
            return 0;
        }
        if (member->resolved_kind == AST_MEMBER_VARIABLE::ResolvedKind::FieldProject) {
            RuntimeValue base;
            if (!readScalar(member->resolved_base_symbol, base) ||
                base.type != ShortType::Composite ||
                base.composite_kind != CompositeTypeKind::Record || member->field_index < 0 ||
                static_cast<std::size_t>(member->field_index) >= base.fields.size()) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "invalid record field assignment target `" + member->base_name + "." +
                                 member->member_name + "`");
                return 1;
            }
            base.fields[static_cast<std::size_t>(member->field_index)] = value;
            if (!writeScalar(member->resolved_base_symbol, base)) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "failed to update record `" + member->resolved_base_symbol + "`");
                return 1;
            }
            return 0;
        }
        runtimeError(assignment_statement, diag::RuntimeInvalidState,
                     "member expression is not assignable");
        return 1;
    }
    assignment_statement->variable->accept(*this);
    if (runtime_failed) return 1;
    if (auto *tensor=dynamic_cast<AST_ARRAY_VARIABLE *>(assignment_statement->variable); tensor && tensor->tensor_element) {
        auto it = tensorValues.find(str);
        if (it == tensorValues.end()) {
            runtimeError(assignment_statement, diag::RuntimeInvalidState,
                         "tensor declaration has not executed");
            return 1;
        }
        RuntimeTensor &rt = it->second;
        const std::size_t idx = static_cast<std::size_t>(last_tensor_linear_index);
        const auto dt = shorthand::ai::parseElementType(rt.element_type);
        switch (dt) {
        case shorthand::ai::ElementType::Float32:
            if (!std::isfinite(value.float_value) ||
                std::abs(value.float_value) > std::numeric_limits<float>::max()) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "tensor store is outside the finite FP32 range");
                return 1;
            }
            rt.f32_data.at(idx) = static_cast<float>(value.float_value);
            return 0;
        case shorthand::ai::ElementType::Float64:
            if (!std::isfinite(value.float_value)) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "tensor store is outside the finite FP64 range");
                return 1;
            }
            rt.f64_data.at(idx) = value.float_value;
            return 0;
        case shorthand::ai::ElementType::Float16:
            if (!std::isfinite(value.float_value) || std::abs(value.float_value) > 65504.0) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "tensor store is outside the finite FP16 range");
                return 1;
            }
            rt.f16_data.at(idx) = float32ToFloat16(static_cast<float>(value.float_value));
            return 0;
        case shorthand::ai::ElementType::Int32:
            rt.i32_data.at(idx) = value.int_value;
            return 0;
        case shorthand::ai::ElementType::Int8:
            if (value.int_value < -128 || value.int_value > 127) {
                runtimeError(assignment_statement, diag::SemanticInvalidConversion,
                             "tensor store is outside the INT8 range [-128, 127]");
                return 1;
            }
            rt.i8_data.at(idx) = static_cast<std::int8_t>(value.int_value);
            return 0;
        case shorthand::ai::ElementType::UInt8:
            if (value.int_value < 0 || value.int_value > 255) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "tensor store is outside the uint8 range [0, 255]");
                return 1;
            }
            rt.u8_data.at(idx) = static_cast<std::uint8_t>(value.int_value);
            return 0;
        case shorthand::ai::ElementType::Int64:
            rt.i64_data.at(idx) = static_cast<std::int64_t>(value.int_value);
            return 0;
        case shorthand::ai::ElementType::Bool:
            rt.bool_data.at(idx) = static_cast<std::uint8_t>(value.int_value != 0 ? 1 : 0);
            return 0;
        default:
            runtimeError(assignment_statement, diag::RuntimeInvalidState,
                         "unsupported tensor element type at runtime");
            return 1;
        }
    }
    if (assignment_statement->variable->type == "array") {
        if (!writeArray(str, num, value)) {
            runtimeError(assignment_statement, diag::RuntimeArrayBounds,
                         "array write is outside declared bounds for `" + str + "`");
            return 1;
        }
    } else if (!writeScalar(str, value)) {
        runtimeError(assignment_statement, diag::RuntimeInvalidState,
                     "assignment target is not declared: `" + str + "`");
        return 1;
    }
    return 0;
}

int Interpreter::visit(AST_STATEMENTS_BLOCK *block_statement)
{
    if (block_statement == nullptr) return 0;
    if (block_statement->lexical_scope) frames.push_back(Frame{});

    std::map<std::string, std::size_t> labels;
    for (std::size_t i = 0; i < block_statement->statements.size(); ++i) {
        auto *label = dynamic_cast<AST_LABEL_RULE *>(block_statement->statements[i]);
        if (label != nullptr) labels.emplace(label->label, i);
    }

    std::size_t pc = 0;
    while (pc < block_statement->statements.size() && !runtime_failed) {
        if (flow != FlowSignal::Normal) break;
        AST_STATEMENT_RULE *statement = block_statement->statements[pc];
        if (statement) statement->accept(*this);
        if (runtime_failed) break;
        if (flow == FlowSignal::Goto) {
            const auto target = labels.find(goto_target);
            if (target == labels.end()) {
                runtimeError(statement, diag::RuntimeInvalidState,
                             "goto target escaped its validated lexical block: `" + goto_target + "`");
                break;
            }
            if (++goto_transfers > kMaxGotoTransfers) {
                runtimeError(statement, diag::RuntimeInvalidState,
                             "maximum deterministic goto transfer budget exceeded");
                break;
            }
            flow = FlowSignal::Normal;
            goto_target.clear();
            pc = target->second + 1;
            continue;
        }
        if (flow != FlowSignal::Normal) break;
        ++pc;
    }
    if (block_statement->lexical_scope) frames.pop_back();
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_IF_STATEMENT *if_statement)
{
    const RuntimeValue value = evaluate(if_statement->condition);
    if (!runtime_failed && truthy(value) && if_statement->if_block) if_statement->if_block->accept(*this);
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_IF_ELSE_STATEMENT *ifelse_statement)
{
    const RuntimeValue value = evaluate(ifelse_statement->condition);
    if (runtime_failed) return 1;
    if (truthy(value)) {
        if (ifelse_statement->if_block) ifelse_statement->if_block->accept(*this);
    } else if (ifelse_statement->else_block) {
        ifelse_statement->else_block->accept(*this);
    }
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_FOR_LOOP_STATEMENT_RULE *for_statement)
{
    const IntValue initial = evaluate(for_statement->from).int_value;
    if (runtime_failed) return 1;
    for_statement->variable->accept(*this);
    if (runtime_failed) return 1;
    if (for_statement->variable->type == "array") {
        if (!writeArray(str, num, RuntimeValue::makeInt(initial))) {
            runtimeError(for_statement, diag::RuntimeArrayBounds, "loop variable array index out of bounds");
            return 1;
        }
    } else if (!writeScalar(str, RuntimeValue::makeInt(initial))) {
        runtimeError(for_statement, diag::RuntimeInvalidState, "loop variable is not declared");
        return 1;
    }

    while (!runtime_failed) {
        const IntValue current = evaluate(for_statement->variable).int_value;
        if (runtime_failed) break;
        const IntValue step = evaluate(for_statement->step).int_value;
        if (runtime_failed) break;
        if (step == 0) {
            runtimeError(for_statement->step, diag::RuntimeLoopStepZero,
                         "loop step must be non-zero");
            break;
        }
        const IntValue limit = evaluate(for_statement->to).int_value;
        if (runtime_failed) break;
        const bool in_range = step > 0 ? current < limit : current > limit;
        if (!in_range) break;

        if (for_statement->for_block) for_statement->for_block->accept(*this);
        if (runtime_failed || flow == FlowSignal::Return) break;
        if (flow == FlowSignal::Break) {
            flow = FlowSignal::Normal;
            break;
        }
        if (flow == FlowSignal::Continue) flow = FlowSignal::Normal;

        const IntValue after_body = evaluate(for_statement->variable).int_value;
        if (runtime_failed) break;
        const IntValue next = wrapAdd(after_body, step);
        if (for_statement->variable->type == "array") {
            if (!writeArray(str, num, RuntimeValue::makeInt(next))) {
                runtimeError(for_statement, diag::RuntimeArrayBounds, "loop variable array index out of bounds");
                break;
            }
        } else if (!writeScalar(str, RuntimeValue::makeInt(next))) {
            runtimeError(for_statement, diag::RuntimeInvalidState, "loop variable is not declared");
            break;
        }
    }
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_WHILE_LOOP_STATEMENT_RULE *while_statement)
{
    while (!runtime_failed) {
        const RuntimeValue value = evaluate(while_statement->condition);
        if (runtime_failed || !truthy(value)) break;
        if (while_statement->while_block) while_statement->while_block->accept(*this);
        if (runtime_failed || flow == FlowSignal::Return) break;
        if (flow == FlowSignal::Break) {
            flow = FlowSignal::Normal;
            break;
        }
        if (flow == FlowSignal::Continue) flow = FlowSignal::Normal;
    }
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_GOTO_STATEMENT_RULE *goto_statement)
{
    if (goto_statement->condition != nullptr) {
        const RuntimeValue condition = evaluate(goto_statement->condition);
        if (runtime_failed || !truthy(condition)) return runtime_failed ? 1 : 0;
    }
    goto_target = goto_statement->label;
    flow = FlowSignal::Goto;
    return 0;
}

int Interpreter::visit(AST_BREAK *)
{
    flow = FlowSignal::Break;
    return 0;
}

int Interpreter::visit(AST_CONTINUE *)
{
    flow = FlowSignal::Continue;
    return 0;
}

int Interpreter::visit(AST_RETURN_STATEMENT *statement)
{
    if (call_depth == 0) {
        runtimeError(statement, diag::RuntimeInvalidState, "return reached top-level runtime");
        return 1;
    }
    if (statement->expression != nullptr) return_value = evaluate(statement->expression);
    if (!runtime_failed) flow = FlowSignal::Return;
    return runtime_failed ? 1 : 0;
}

int Interpreter::visit(AST_READ_RULE *read_statement)
{
    for (AST_VARIABLE_RULE *variable : read_statement->variables) {
        variable->accept(*this);
        if (runtime_failed) return 1;
        RuntimeValue value = current_value;
        if (value.type == ShortType::Float) cin >> value.float_value;
        else cin >> value.int_value;
        if (!cin) {
            runtimeError(read_statement, diag::RuntimeInvalidState, "read failed to parse typed input");
            return 1;
        }
        if (auto *tensor = dynamic_cast<AST_ARRAY_VARIABLE *>(variable);
            tensor && tensor->tensor_element) {
            auto &buf = tensorValues.at(str);
            const std::size_t idx = static_cast<std::size_t>(num);
            switch (buf.spec.element_type) {
            case shorthand::ai::ElementType::Float32:
                if (!std::isfinite(value.float_value) ||
                    std::abs(value.float_value) > std::numeric_limits<float>::max()) {
                    runtimeError(read_statement, diag::RuntimeInvalidState,
                                 "tensor store is outside the finite FP32 range");
                    return 1;
                }
                buf.f32_data.at(idx) = static_cast<float>(value.float_value);
                break;
            case shorthand::ai::ElementType::Int8:
                buf.i8_data.at(idx) = static_cast<std::int8_t>(value.int_value);
                break;
            case shorthand::ai::ElementType::UInt8:
                buf.u8_data.at(idx) = static_cast<std::uint8_t>(value.int_value);
                break;
            case shorthand::ai::ElementType::Int32:
                buf.i32_data.at(idx) = static_cast<std::int32_t>(value.int_value);
                break;
            case shorthand::ai::ElementType::Int64:
                buf.i64_data.at(idx) = static_cast<std::int64_t>(value.int_value);
                break;
            case shorthand::ai::ElementType::Bool:
                buf.bool_data.at(idx) = static_cast<std::uint8_t>(value.int_value != 0 ? 1 : 0);
                break;
            default:
                runtimeError(read_statement, diag::RuntimeInvalidState,
                             "unsupported tensor element type for read");
                return 1;
            }
            continue;
        }
        if (variable->type == "array") {
            if (!writeArray(str, num, value)) {
                runtimeError(read_statement, diag::RuntimeArrayBounds, "read target array index out of bounds");
                return 1;
            }
        } else if (!writeScalar(str, value)) {
            runtimeError(read_statement, diag::RuntimeInvalidState, "read target is not declared");
            return 1;
        }
    }
    return 0;
}

int Interpreter::visit(AST_PRINT_RULE *print_statement)
{
    for (std::size_t i = 0; i < print_statement->printables.size(); ++i) {
        if (i != 0) cout << ' ';
        AST_PRINTABLE_ITEM &item = print_statement->printables[i];
        if (item.expression) {
            const RuntimeValue value = evaluate(item.expression);
            if (runtime_failed) return 1;
            if (value.type == ShortType::Float) cout << std::setprecision(17) << value.float_value;
            else if (value.type == ShortType::String) cout << value.string_value;
            else cout << value.int_value;
        } else if (item.string_literal) {
            const RuntimeValue value = evaluate(item.string_literal);
            cout << value.string_value;
        }
    }
    cout << endl;
    return 0;
}

int Interpreter::visit(AST_LABEL_RULE *) { return 0; }

int Interpreter::visit(AST_GREENAI_REPORT_RULE *greenai_report)
{
    const IntValue inferences = evaluate(greenai_report->inferences).int_value;
    const IntValue watts = evaluate(greenai_report->watts).int_value;
    const IntValue seconds = evaluate(greenai_report->seconds).int_value;
    if (runtime_failed) return 1;
    const IntValue energy_joules = wrapMul(watts, seconds);
    if (inferences == std::numeric_limits<IntValue>::min() && energy_joules == -1) {
        runtimeError(greenai_report, diag::RuntimeArithmeticDomainError,
                     "greenai report division overflow for INT_MIN / -1");
        return 1;
    }
    const IntValue inferences_per_joule = energy_joules == 0 ? 0 : inferences / energy_joules;
    cout << "GreenAI workload " << unquoteShortString(greenai_report->workload_name)
         << ": inferences=" << inferences
         << " energy_j=" << energy_joules
         << " inf_per_j=" << inferences_per_joule << endl;
    return 0;
}

int Interpreter::visit(AST_AI_INFER_RULE *ai_infer)
{
    string model_path = unquoteShortString(ai_infer->model_path);
    string shape_csv = unquoteShortString(ai_infer->shape_csv);
    string input_csv = unquoteShortString(ai_infer->input_csv);
    TensorData tensor;
    tensor.shape = parseShortShapeCsv(shape_csv);
    tensor.data = parseShortFloatCsv(input_csv);
    AI_Runtime runtime;
    if (!runtime.loadModel(model_path)) {
        const string err = runtime.getLastError();
        runtimeError(ai_infer, diag::RuntimeInferenceFailure,
                     "AI inference failed to load model `" + model_path + "` (" + err +
                         "): " + explainAIReason(err));
        return 1;
    }
    vector<float> output;
    if (!runtime.run(tensor, output)) {
        const string err = runtime.getLastError();
        runtimeError(ai_infer, diag::RuntimeInferenceFailure,
                     "AI inference failed for model `" + model_path + "` (" + err +
                         "): " + explainAIReason(err));
        return 1;
    }
    cout << "AI inference output:";
    for (float value : output) cout << ' ' << value;
    cout << endl;
    return 0;
}

int Interpreter::visit(AST_BINARY_EXPRESSION_RULE *expression)
{
    const RuntimeValue left_value = evaluate(expression->left);
    if (runtime_failed) return 0;

    if (expression->op == AST_BINARY_EXPRESSION_RULE::AND) {
        current_value = defaultValue(ShortType::Boolean);
        if (left_value.int_value == 0) {
            current_value.int_value = 0;
            return 0;
        }
        const RuntimeValue right_value = evaluate(expression->right);
        if (runtime_failed)
            return 0;
        current_value = defaultValue(ShortType::Boolean);
        current_value.int_value = (right_value.int_value != 0) ? 1 : 0;
        return current_value.int_value;
    }
    if (expression->op == AST_BINARY_EXPRESSION_RULE::OR) {
        current_value = defaultValue(ShortType::Boolean);
        if (left_value.int_value != 0) {
            current_value.int_value = 1;
            return 1;
        }
        const RuntimeValue right_value = evaluate(expression->right);
        if (runtime_failed)
            return 0;
        current_value = defaultValue(ShortType::Boolean);
        current_value.int_value = (right_value.int_value != 0) ? 1 : 0;
        return current_value.int_value;
    }

    const RuntimeValue right_value = evaluate(expression->right);
    if (runtime_failed) return 0;

    current_value = defaultValue(ShortType::Boolean);
    if (left_value.type == ShortType::Float) {
        const double left = left_value.float_value;
        const double right = right_value.float_value;
        if (expression->op == AST_BINARY_EXPRESSION_RULE::PLUS ||
            expression->op == AST_BINARY_EXPRESSION_RULE::MINUS ||
            expression->op == AST_BINARY_EXPRESSION_RULE::MULTIPLY ||
            expression->op == AST_BINARY_EXPRESSION_RULE::DIVIDE) {
            if (expression->op == AST_BINARY_EXPRESSION_RULE::DIVIDE && right == 0.0) {
                runtimeError(expression, diag::RuntimeArithmeticDomainError,
                             "float division by zero is forbidden");
                return 0;
            }
            current_value = defaultValue(ShortType::Float);
            if (expression->op == AST_BINARY_EXPRESSION_RULE::PLUS) current_value.float_value = left + right;
            else if (expression->op == AST_BINARY_EXPRESSION_RULE::MINUS) current_value.float_value = left - right;
            else if (expression->op == AST_BINARY_EXPRESSION_RULE::MULTIPLY) current_value.float_value = left * right;
            else current_value.float_value = left / right;
            return 0;
        }
        if (expression->op == AST_BINARY_EXPRESSION_RULE::LESS) current_value.int_value = left < right;
        else if (expression->op == AST_BINARY_EXPRESSION_RULE::GREATER) current_value.int_value = left > right;
        else if (expression->op == AST_BINARY_EXPRESSION_RULE::LESS_OR_EQUAL) current_value.int_value = left <= right;
        else if (expression->op == AST_BINARY_EXPRESSION_RULE::GREATER_OR_EQUAL) current_value.int_value = left >= right;
        else if (expression->op == AST_BINARY_EXPRESSION_RULE::EQUAL) current_value.int_value = left == right;
        else if (expression->op == AST_BINARY_EXPRESSION_RULE::NOT_EQUAL) current_value.int_value = left != right;
        return current_value.int_value;
    }
    if (left_value.type == ShortType::String) {
        if (expression->op == AST_BINARY_EXPRESSION_RULE::EQUAL)
            current_value.int_value = left_value.string_value == right_value.string_value;
        else if (expression->op == AST_BINARY_EXPRESSION_RULE::NOT_EQUAL)
            current_value.int_value = left_value.string_value != right_value.string_value;
        return current_value.int_value;
    }

    const IntValue left = left_value.int_value;
    const IntValue right = right_value.int_value;

    switch (expression->op) {
        case AST_BINARY_EXPRESSION_RULE::PLUS:
            current_value = defaultValue(ShortType::Int);
            return current_value.int_value = wrapAdd(left, right);
        case AST_BINARY_EXPRESSION_RULE::MINUS:
            current_value = defaultValue(ShortType::Int);
            return current_value.int_value = wrapSub(left, right);
        case AST_BINARY_EXPRESSION_RULE::MULTIPLY:
            current_value = defaultValue(ShortType::Int);
            return current_value.int_value = wrapMul(left, right);
        case AST_BINARY_EXPRESSION_RULE::DIVIDE:
            if (right == 0 || (left == std::numeric_limits<IntValue>::min() && right == -1)) {
                runtimeError(expression, diag::RuntimeArithmeticDomainError,
                             "integer division has an invalid divisor or overflow case");
                return 0;
            }
            current_value = defaultValue(ShortType::Int);
            return current_value.int_value = left / right;
        case AST_BINARY_EXPRESSION_RULE::MODULO:
            if (right == 0 || (left == std::numeric_limits<IntValue>::min() && right == -1)) {
                runtimeError(expression, diag::RuntimeArithmeticDomainError,
                             "integer remainder has an invalid divisor or overflow case");
                return 0;
            }
            current_value = defaultValue(ShortType::Int);
            return current_value.int_value = left % right;
        case AST_BINARY_EXPRESSION_RULE::LESS: return current_value.int_value = left < right;
        case AST_BINARY_EXPRESSION_RULE::GREATER: return current_value.int_value = left > right;
        case AST_BINARY_EXPRESSION_RULE::LESS_OR_EQUAL: return current_value.int_value = left <= right;
        case AST_BINARY_EXPRESSION_RULE::GREATER_OR_EQUAL: return current_value.int_value = left >= right;
        case AST_BINARY_EXPRESSION_RULE::EQUAL: return current_value.int_value = left == right;
        case AST_BINARY_EXPRESSION_RULE::NOT_EQUAL:
            return current_value.int_value = left != right;
        default:
            runtimeError(expression, diag::RuntimeInvalidState, "unsupported binary operator reached runtime");
            return 0;
    }
}

int Interpreter::visit(AST_UNARY_EXPRESSION_RULE *expression)
{
    const RuntimeValue value = evaluate(expression->expression);
    if (runtime_failed) return 0;
    if (expression->op == AST_UNARY_EXPRESSION_RULE::UMINUS) {
        current_value = value;
        if (value.type == ShortType::Float) {
            current_value.float_value = -value.float_value;
            return 0;
        }
        return current_value.int_value = wrapSub(0, value.int_value);
    }
    if (expression->op == AST_UNARY_EXPRESSION_RULE::NOT) {
        current_value = defaultValue(ShortType::Boolean);
        current_value.int_value = truthy(value) ? 0 : 1;
        return current_value.int_value;
    }
    if (expression->op == AST_UNARY_EXPRESSION_RULE::TO_INT) {
        current_value = defaultValue(ShortType::Int);
        if (value.type == ShortType::Int || value.type == ShortType::Boolean) {
            current_value.int_value = value.int_value;
            return current_value.int_value;
        }
        if (value.type == ShortType::Float) {
            std::int32_t converted = 0;
            std::string diag_msg;
            if (!shorthand::types::checkedFloatToInt(value.float_value, converted, diag_msg)) {
                runtimeError(expression, diag::SemanticInvalidConversion, diag_msg);
                return 0;
            }
            current_value.int_value = converted;
            return current_value.int_value;
        }
        runtimeError(expression, diag::SemanticInvalidConversion,
                     "unsupported int() conversion operand");
        return 0;
    }
    if (expression->op == AST_UNARY_EXPRESSION_RULE::TO_FLOAT) {
        current_value = defaultValue(ShortType::Float);
        if (value.type == ShortType::Float) {
            current_value.float_value = value.float_value;
            return 0;
        }
        if (value.type == ShortType::Int || value.type == ShortType::Boolean) {
            current_value.float_value = static_cast<double>(value.int_value);
            return 0;
        }
        runtimeError(expression, diag::SemanticInvalidConversion,
                     "unsupported float() conversion operand");
        return 0;
    }
    runtimeError(expression, diag::RuntimeInvalidState, "unsupported unary operator reached runtime");
    return 0;
}

int Interpreter::visit(AST_SIMPLE_VARIABLE *variable)
{
    str = variable->resolved_symbol.empty() ? variable->variable_name : variable->resolved_symbol;
    RuntimeValue value;
    if (!readScalar(str, value)) {
        runtimeError(variable, diag::RuntimeInvalidState, "scalar is not declared: `" + str + "`");
        return 0;
    }
    current_value = value;
    return value.int_value;
}

int Interpreter::visit(AST_ARRAY_VARIABLE *variable)
{
    const std::string array_name =
        variable->resolved_symbol.empty() ? variable->array_name : variable->resolved_symbol;
    if (variable->tensor_element) {
        auto values = tensorValues.find(array_name);
        if (values == tensorValues.end()) {
            runtimeError(variable, diag::RuntimeInvalidState,
                         "tensor declaration has not executed");
            return 0;
        }
        const RuntimeTensor &rt = values->second;
        std::vector<AST_EXPRESSION_RULE *> idx_exprs = variable->indices;
        if (idx_exprs.empty() && variable->index != nullptr)
            idx_exprs.push_back(variable->index);
        std::int64_t linear = 0;
        if (idx_exprs.size() == 1U) {
            const std::int64_t idx = evaluate(idx_exprs[0]).int_value;
            if (runtime_failed)
                return 0;
            if (idx < 0 || idx >= rt.total_elements) {
                runtimeError(variable, diag::RuntimeArrayBounds, "tensor index is outside bounds");
                return 0;
            }
            linear = idx;
        } else {
            if (idx_exprs.size() != rt.dims.size()) {
                runtimeError(variable, diag::RuntimeArrayBounds, "tensor index rank mismatch");
                return 0;
            }
            for (std::size_t d = 0; d < idx_exprs.size(); ++d) {
                const std::int64_t idx = evaluate(idx_exprs[d]).int_value;
                if (runtime_failed)
                    return 0;
                if (idx < 0 || idx >= rt.dims[d]) {
                    runtimeError(variable, diag::RuntimeArrayBounds,
                                 "tensor multi-dimensional index is outside bounds");
                    return 0;
                }
                linear = linear * rt.dims[d] + idx;
            }
        }
        str = array_name;
        last_tensor_linear_index = linear;
        num = static_cast<int>(linear);
        const std::size_t ulinear = static_cast<std::size_t>(linear);
        const auto dt = shorthand::ai::parseElementType(rt.element_type);
        switch (dt) {
        case shorthand::ai::ElementType::Float32:
            current_value = defaultValue(ShortType::Float);
            current_value.float_value = static_cast<double>(rt.f32_data[ulinear]);
            return 0;
        case shorthand::ai::ElementType::Float64:
            current_value = defaultValue(ShortType::Float);
            current_value.float_value = rt.f64_data[ulinear];
            return 0;
        case shorthand::ai::ElementType::Float16:
            current_value = defaultValue(ShortType::Float);
            current_value.float_value = static_cast<double>(float16ToFloat32(rt.f16_data[ulinear]));
            return 0;
        case shorthand::ai::ElementType::Int32:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = rt.i32_data[ulinear];
            return current_value.int_value;
        case shorthand::ai::ElementType::Int8:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = static_cast<IntValue>(rt.i8_data[ulinear]);
            return current_value.int_value;
        case shorthand::ai::ElementType::UInt8:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = static_cast<IntValue>(rt.u8_data[ulinear]);
            return current_value.int_value;
        case shorthand::ai::ElementType::Int64:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = static_cast<IntValue>(rt.i64_data[ulinear]);
            return current_value.int_value;
        case shorthand::ai::ElementType::Bool:
            current_value = defaultValue(ShortType::Boolean);
            current_value.int_value = rt.bool_data[ulinear] ? 1 : 0;
            return current_value.int_value;
        default:
            runtimeError(variable, diag::RuntimeInvalidState, "unsupported tensor element type");
            return 0;
        }
    }
    if (variable->slice_element) {
        const int slice_idx = evaluate(variable->index).int_value;
        if (runtime_failed)
            return 0;
        str = array_name;
        num = slice_idx;
        RuntimeValue slice_val;
        if (!readScalar(str, slice_val) || slice_val.type != ShortType::Composite ||
            slice_val.composite_kind != CompositeTypeKind::Slice) {
            runtimeError(variable, diag::RuntimeInvalidState,
                         "slice variable is not declared: `" + str + "`");
            return 0;
        }
        if (num < 0 || num >= slice_val.slice_length) {
            runtimeError(variable, diag::RuntimeArrayBounds,
                         "slice index is outside bounds for `" + variable->array_name + "`");
            return 0;
        }
        const auto owner_it = globalFrame().arrays.find(slice_val.slice_owner);
        const std::int64_t phys =
            static_cast<std::int64_t>(slice_val.slice_offset) + static_cast<std::int64_t>(num);
        if (owner_it == globalFrame().arrays.end() || phys < 0 ||
            static_cast<std::size_t>(phys) >= owner_it->second.size()) {
            runtimeError(variable, diag::RuntimeArrayBounds,
                         "slice element is outside backing array bounds");
            return 0;
        }
        current_value = owner_it->second[static_cast<std::size_t>(phys)];
        return current_value.int_value;
    }
    const int idx = evaluate(variable->index).int_value;
    if (runtime_failed)
        return 0;
    str = array_name;
    num = idx;
    RuntimeValue value;
    if (!readArray(array_name, idx, value)) {
        runtimeError(variable, diag::RuntimeArrayBounds,
                     "array index is outside declared bounds for `" + array_name + "`");
        return 0;
    }
    current_value = value;
    return value.int_value;
}

int Interpreter::visit(AST_MEMBER_VARIABLE *member) {
    switch (member->resolved_kind) {
    case AST_MEMBER_VARIABLE::ResolvedKind::ModuleGlobal: {
        str = member->resolved_symbol;
        RuntimeValue value;
        if (!readScalar(str, value)) {
            runtimeError(member, diag::RuntimeInvalidState,
                         "module global is not declared: `" + str + "`");
            return 0;
        }
        current_value = value;
        return value.int_value;
    }
    case AST_MEMBER_VARIABLE::ResolvedKind::EnumVariant: {
        RuntimeValue val = defaultCompositeValue(member->resolved_composite_name);
        val.tag = member->field_index;
        current_value = std::move(val);
        return 0;
    }
    case AST_MEMBER_VARIABLE::ResolvedKind::OptionNone: {
        RuntimeValue val = defaultCompositeValue(member->resolved_composite_name);
        val.tag = 0;
        current_value = std::move(val);
        return 0;
    }
    case AST_MEMBER_VARIABLE::ResolvedKind::FieldProject: {
        RuntimeValue base;
        if (!readScalar(member->resolved_base_symbol, base) || base.type != ShortType::Composite) {
            runtimeError(member, diag::RuntimeInvalidState,
                         "composite variable is not declared: `" + member->resolved_base_symbol +
                             "`");
            return 0;
        }
        switch (base.composite_kind) {
        case CompositeTypeKind::Record:
            if (member->field_index < 0 ||
                static_cast<std::size_t>(member->field_index) >= base.fields.size()) {
                runtimeError(member, diag::RuntimeInvalidState, "record field index out of range");
                return 0;
            }
            current_value = base.fields[static_cast<std::size_t>(member->field_index)];
            return current_value.int_value;
        case CompositeTypeKind::Enum: {
            const auto it = composite_types.find(base.composite_name);
            if (it == composite_types.end() || base.tag < 0 ||
                static_cast<std::size_t>(base.tag) >= it->second.variants.size()) {
                runtimeError(member, diag::RuntimeCompositeTag,
                             "enum tag is outside declared variant range");
                return 0;
            }
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = base.tag;
            return current_value.int_value;
        }
        case CompositeTypeKind::Option:
            if (member->field_index == 0) {
                current_value = defaultValue(ShortType::Int);
                current_value.int_value = base.tag;
                return current_value.int_value;
            }
            if (base.tag != 1) {
                runtimeError(member, diag::RuntimeCompositeTag,
                             "option `.value` projection requires active `some` tag");
                return 0;
            }
            current_value = base.fields[0];
            return current_value.int_value;
        case CompositeTypeKind::Result:
            if (member->field_index == 0) {
                current_value = defaultValue(ShortType::Int);
                current_value.int_value = base.tag;
                return current_value.int_value;
            }
            if (member->field_index == 1) {
                if (base.tag != 0) {
                    runtimeError(member, diag::RuntimeCompositeTag,
                                 "result `.ok` projection requires active `ok` tag");
                    return 0;
                }
                current_value = base.fields[0];
                return current_value.int_value;
            }
            if (base.tag != 1) {
                runtimeError(member, diag::RuntimeCompositeTag,
                             "result `.error` projection requires active `error` tag");
                return 0;
            }
            current_value = base.fields[1];
            return current_value.int_value;
        case CompositeTypeKind::Slice:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = base.slice_length;
            return current_value.int_value;
        }
        break;
    }
    case AST_MEMBER_VARIABLE::ResolvedKind::Unresolved:
        runtimeError(member, diag::RuntimeInvalidState,
                     "unresolved member variable reached runtime: `" + member->base_name + "." +
                         member->member_name + "`");
        return 0;
    }
    return 0;
}

int Interpreter::visit(AST_LITERAL *literal) {
    current_value = defaultValue(ShortType::Int);
    current_value.int_value = literal->int_literal;
    return current_value.int_value;
}

int Interpreter::visit(AST_STRING_LITERAL *literal)
{
    str = literal->string_literal;
    current_value = defaultValue(ShortType::String);
    current_value.string_value = unquoteShortString(str);
    return 0;
}

int Interpreter::visit(AST_BOOL_LITERAL *literal) {
    current_value = defaultValue(ShortType::Boolean);
    current_value.int_value = literal->value ? 1 : 0;
    return current_value.int_value;
}

int Interpreter::visit(AST_FLOAT_LITERAL *literal)
{
    current_value = defaultValue(ShortType::Float);
    current_value.float_value = literal->value;
    return 0;
}

int Interpreter::visit(AST_FUNCTION_CALL_EXPRESSION *call)
{
    RuntimeValue result = defaultValue(ShortType::Void);
    if (invokeBuiltin(call, call->function_name, call->arguments, result)) {
        if (runtime_failed)
            return 0;
        current_value = result;
        return result.int_value;
    }
    if (call->resolved_kind == AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::RecordConstruct) {
        RuntimeValue rec = defaultCompositeValue(call->resolved_composite_name);
        rec.fields.clear();
        for (AST_EXPRESSION_RULE *argument : call->arguments) {
            rec.fields.push_back(evaluate(argument));
            if (runtime_failed)
                return 0;
        }
        current_value = std::move(rec);
        return 0;
    }
    if (call->resolved_kind == AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::SliceConstruct) {
        current_value =
            constructSlice(call, call->resolved_composite_name, call->slice_owner_symbol,
                           call->arguments[1], call->arguments[2]);
        return 0;
    }
    vector<RuntimeValue> arguments;
    for (AST_EXPRESSION_RULE *argument : call->arguments) {
        arguments.push_back(evaluate(argument));
        if (runtime_failed) return 0;
    }
    const std::string callee =
        call->resolved_symbol.empty() ? call->function_name : call->resolved_symbol;
    if (invokeFunction(call, callee, arguments, result) != 0)
        return 0;
    current_value = result;
    return result.int_value;
}

int Interpreter::visit(AST_MEMBER_CALL_EXPRESSION *call) {
    switch (call->resolved_kind) {
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ModuleCall: {
        vector<RuntimeValue> arguments;
        for (AST_EXPRESSION_RULE *argument : call->arguments) {
            arguments.push_back(evaluate(argument));
            if (runtime_failed)
                return 0;
        }
        RuntimeValue result = defaultValue(ShortType::Void);
        if (invokeFunction(call, call->resolved_symbol, arguments, result) != 0)
            return 0;
        current_value = result;
        return result.int_value;
    }
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::OptionSome: {
        RuntimeValue payload = evaluate(call->arguments[0]);
        if (runtime_failed)
            return 0;
        RuntimeValue opt = defaultCompositeValue(call->resolved_composite_name);
        opt.tag = 1;
        opt.fields[0] = std::move(payload);
        current_value = std::move(opt);
        return 0;
    }
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultOk: {
        RuntimeValue payload = evaluate(call->arguments[0]);
        if (runtime_failed)
            return 0;
        RuntimeValue res = defaultCompositeValue(call->resolved_composite_name);
        res.tag = 0;
        res.fields[0] = std::move(payload);
        current_value = std::move(res);
        return 0;
    }
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultError: {
        RuntimeValue err = evaluate(call->arguments[0]);
        if (runtime_failed)
            return 0;
        RuntimeValue res = defaultCompositeValue(call->resolved_composite_name);
        res.tag = 1;
        res.fields[1] = std::move(err);
        current_value = std::move(res);
        return 0;
    }
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::SliceView:
        current_value =
            constructSlice(call, call->resolved_composite_name, call->slice_owner_symbol,
                           call->arguments[1], call->arguments[2]);
        return 0;
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::Unresolved:
        runtimeError(call, diag::RuntimeInvalidState,
                     "unresolved qualified call reached runtime: `" + call->qualifier + "." +
                         call->member_name + "`");
        return 0;
    }
    return 0;
}

int Interpreter::visit(AST_MODEL_DECLARATION *n)
{
    aiModels[n->data.name] = n->data;
    cout << "Registered model " << n->data.name << " (fallback-capable)" << endl;
    return 0;
}

int Interpreter::visit(AST_TENSOR_DECLARATION *n)
{
    aiTensors[n->data.name] = n->data;
    const auto &d = n->data;
    const auto dt = shorthand::ai::parseElementType(d.element_type);
    const std::size_t elem_bytes = elementByteWidth(dt);
    if (elem_bytes == 0)
        return 0;

    std::vector<std::int64_t> dims;
    if (!d.dynamic_dims.empty()) {
        dims.reserve(d.dynamic_dims.size());
        for (AST_EXPRESSION_RULE *dim_expr : d.dynamic_dims) {
            const IntValue dim_val = evaluate(dim_expr).int_value;
            if (runtime_failed)
                return 1;
            if (dim_val <= 0) {
                runtimeError(n, diag::SemanticStorageOverflow,
                             "dynamic tensor dimension must be positive for `" + d.name + "`");
                return 1;
            }
            dims.push_back(static_cast<std::int64_t>(dim_val));
        }
    } else if (!d.dynamic) {
        dims = shorthand::ai::parseShapeCsv(d.shape_csv);
    } else {
        return 0;
    }

    std::int64_t total = 0;
    if (!checkedTensorProduct(dims, elem_bytes, total)) {
        runtimeError(n, diag::SemanticStorageOverflow,
                     "tensor shape multiplication overflow or exceeds memory limit for `" + d.name +
                         "`");
        return 1;
    }

    RuntimeTensor rt;
    rt.spec.name = d.name;
    rt.spec.element_type = dt;
    rt.spec.shape = dims;
    rt.spec.element_count = static_cast<std::size_t>(total);
    rt.element_type = d.element_type;
    rt.dims = dims;
    rt.total_elements = total;
    const std::size_t count = static_cast<std::size_t>(total);
    switch (dt) {
    case shorthand::ai::ElementType::Float32:
        rt.f32_data.assign(count, 0.0f);
        for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
            rt.f32_data[i] = static_cast<float>(d.values[i]);
        break;
    case shorthand::ai::ElementType::Float64:
        rt.f64_data.assign(count, 0.0);
        for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
            rt.f64_data[i] = d.values[i];
        break;
    case shorthand::ai::ElementType::Float16:
        rt.f16_data.assign(count, 0);
        for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
            rt.f16_data[i] = float32ToFloat16(static_cast<float>(d.values[i]));
        break;
    case shorthand::ai::ElementType::Int32:
        rt.i32_data.assign(count, 0);
        for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
            rt.i32_data[i] = static_cast<std::int32_t>(d.values[i]);
        break;
    case shorthand::ai::ElementType::Int8:
        rt.i8_data.assign(count, 0);
        for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
            rt.i8_data[i] = static_cast<std::int8_t>(d.values[i]);
        break;
    case shorthand::ai::ElementType::UInt8:
        rt.u8_data.assign(count, 0);
        for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
            rt.u8_data[i] = static_cast<std::uint8_t>(d.values[i]);
        break;
    case shorthand::ai::ElementType::Int64:
        rt.i64_data.assign(count, 0);
        for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
            rt.i64_data[i] = static_cast<std::int64_t>(d.values[i]);
        break;
    case shorthand::ai::ElementType::Bool:
        rt.bool_data.assign(count, 0);
        for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
            rt.bool_data[i] = static_cast<std::uint8_t>(d.values[i] != 0.0 ? 1 : 0);
        break;
    default:
        break;
    }
    tensorValues[d.name] = std::move(rt);
    return 0;
}

int Interpreter::visit(AST_GREENAI_CONTRACT *n)
{
    cout << "GreenAI contract " << n->data.name << " evidence_only" << endl;
    return 0;
}

int Interpreter::visit(AST_GREENAI_MEASUREMENT *n)
{
    cout << "GreenAI workload " << n->data.workload << " measurement_status=declared_budget_only" << endl;
    return 0;
}

int Interpreter::visit(AST_C3ECO_DECLARATION *)
{
    return 0;
}

int Interpreter::visit(AST_INFER_STATEMENT *n)
{
    const std::vector<std::string> in_names =
        !n->input_names.empty() ? n->input_names : std::vector<std::string>{n->input_name};
    const std::vector<std::string> out_names =
        !n->output_names.empty() ? n->output_names : std::vector<std::string>{n->output_name};

    bool typed = in_names.size() > 1 || out_names.size() > 1;
    for (const auto *d : n->input_declarations)
        if (d && (d->initialized || d->accessed))
            typed = true;
    for (const auto *d : n->output_declarations)
        if (d && (d->initialized || d->accessed))
            typed = true;
    if (!typed && ((n->input_declaration &&
                    (n->input_declaration->initialized || n->input_declaration->accessed)) ||
                   (n->output_declaration &&
                    (n->output_declaration->initialized || n->output_declaration->accessed)))) {
        typed = true;
    }

    auto modelIt = aiModels.find(n->model_name);
    if (typed) {
        if (modelIt == aiModels.end()) {
            runtimeError(n, diag::RuntimeInvalidState, "inference declaration has not executed");
            return 1;
        }
        bool all_cpu_supported = true;
        for (const auto &in_name : in_names) {
            if (tensorValues.count(in_name) == 0) {
                runtimeError(n, diag::RuntimeInvalidState,
                             "inference input tensor declaration has not executed: " + in_name);
                return 1;
            }
            const auto &rt = tensorValues.at(in_name);
            if (!shorthand::ai::isSupportedCpuElementType(rt.spec.element_type) ||
                rt.total_elements > 16777216) {
                all_cpu_supported = false;
            }
        }
        for (const auto &out_name : out_names) {
            if (tensorValues.count(out_name) == 0) {
                runtimeError(n, diag::RuntimeInvalidState,
                             "inference output tensor declaration has not executed: " + out_name);
                return 1;
            }
            const auto &rt = tensorValues.at(out_name);
            if (!shorthand::ai::isSupportedCpuElementType(rt.spec.element_type) ||
                rt.total_elements > 16777216) {
                all_cpu_supported = false;
            }
        }
        if (!all_cpu_supported) {
            auto makeDesc = [&](const std::string &nm) -> short_tensor_desc_v2 {
                RuntimeTensor &rt = tensorValues.at(nm);
                short_tensor_desc_v2 desc{};
                desc.name = nm.c_str();
                const auto dt = shorthand::ai::parseElementType(rt.element_type);
                desc.dtype = toRuntimeV2Dtype(dt);
                desc.dims = rt.dims.data();
                desc.rank = static_cast<int32_t>(rt.dims.size());
                desc.element_count = rt.total_elements;
                switch (dt) {
                case shorthand::ai::ElementType::Float32:
                    desc.data = rt.f32_data.data();
                    break;
                case shorthand::ai::ElementType::Float64:
                    desc.data = rt.f64_data.data();
                    break;
                case shorthand::ai::ElementType::Float16:
                    desc.data = rt.f16_data.data();
                    break;
                case shorthand::ai::ElementType::Int32:
                    desc.data = rt.i32_data.data();
                    break;
                case shorthand::ai::ElementType::Int8:
                    desc.data = rt.i8_data.data();
                    break;
                default:
                    desc.data = nullptr;
                    break;
                }
                return desc;
            };
            std::vector<short_tensor_desc_v2> in_descs, out_descs;
            in_descs.reserve(in_names.size());
            out_descs.reserve(out_names.size());
            for (const auto &nm : in_names)
                in_descs.push_back(makeDesc(nm));
            for (const auto &nm : out_names)
                out_descs.push_back(makeDesc(nm));
            std::string backend_pref;
            for (std::size_t i = 0; i < modelIt->second.backend_preference.size(); ++i) {
                if (i != 0)
                    backend_pref += ",";
                backend_pref += modelIt->second.backend_preference[i];
            }
            const int status =
                short_ai_infer_v2(modelIt->second.path.c_str(), backend_pref.c_str(),
                                  in_descs.data(), static_cast<int32_t>(in_descs.size()),
                                  out_descs.data(), static_cast<int32_t>(out_descs.size()));
            if (status != 0) {
                runtimeError(n, diag::RuntimeInferenceFailure,
                             "typed v2 inference failed with status " + std::to_string(status));
                return 1;
            }
            return 0;
        }
        auto model = toModelSpec(modelIt->second);
        model.allow_fallback = false;
        model.inputs.clear();
        std::vector<shorthand::ai::TensorBuffer> inputs;
        inputs.reserve(in_names.size());
        for (const auto &in_name : in_names) {
            const auto &rt = tensorValues.at(in_name);
            shorthand::ai::TensorBuffer buf;
            buf.spec = rt.spec;
            buf.f32_data = rt.f32_data;
            buf.i8_data = rt.i8_data;
            buf.u8_data = rt.u8_data;
            buf.i32_data = rt.i32_data;
            buf.i64_data = rt.i64_data;
            buf.bool_data = rt.bool_data;
            model.inputs.push_back(buf.spec);
            inputs.push_back(std::move(buf));
        }
        model.outputs.clear();
        for (const auto &out_name : out_names) {
            model.outputs.push_back(tensorValues.at(out_name).spec);
        }
        if (model.inputs.size() == 1)
            model.input = model.inputs[0];
        if (model.outputs.size() == 1)
            model.output = model.outputs[0];

        shorthand::ai::AIRuntime runtime;
        auto result = runtime.inferMulti(model, inputs);
        if (result.status != shorthand::ai::InferenceStatus::Success ||
            result.outputs.size() != out_names.size()) {
            runtimeError(n, diag::RuntimeInferenceFailure,
                         "typed inference failed: " + result.reason);
            return 1;
        }
        // Validate all outputs before committing any output tensor
        for (std::size_t i = 0; i < out_names.size(); ++i) {
            const auto &expected = tensorValues.at(out_names[i]);
            const auto &actual = result.outputs[i];
            if (actual.spec.element_type != expected.spec.element_type ||
                actual.elementCount() != static_cast<std::size_t>(expected.total_elements)) {
                runtimeError(n, diag::RuntimeInferenceFailure,
                             "typed inference output mismatch for tensor " + out_names[i]);
                return 1;
            }
            if (actual.spec.element_type == shorthand::ai::ElementType::Float32 &&
                !std::all_of(actual.f32_data.begin(), actual.f32_data.end(),
                             [](float v) { return std::isfinite(v); })) {
                runtimeError(n, diag::RuntimeInferenceFailure,
                             "typed inference produced non-finite FP32 output for tensor " +
                                 out_names[i]);
                return 1;
            }
        }
        for (std::size_t i = 0; i < out_names.size(); ++i) {
            auto &dest = tensorValues.at(out_names[i]);
            const auto &src = result.outputs[i];
            dest.f32_data = src.f32_data;
            dest.i8_data = src.i8_data;
            dest.u8_data = src.u8_data;
            dest.i32_data = src.i32_data;
            dest.i64_data = src.i64_data;
            dest.bool_data = src.bool_data;
        }
        return 0;
    }

    if (modelIt == aiModels.end()) {
        runtimeError(n, diag::RuntimeInvalidState,
                     "AI inference failed for unknown model `" + n->model_name +
                         "` (unknown_model): " + explainAIReason("unknown_model"));
        return 1;
    }

    auto tensorIt = aiTensors.find(n->input_name);
    if (tensorIt == aiTensors.end()) {
        runtimeError(n, diag::RuntimeInvalidState,
                     "AI inference failed for model `" + n->model_name + "` with unknown tensor `" +
                         n->input_name +
                         "` (unknown_tensor): " + explainAIReason("unknown_tensor"));
        return 1;
    }
    auto model = toModelSpec(modelIt->second);
    shorthand::ai::TensorBuffer input;
    input.spec.name = tensorIt->second.name;
    input.spec.element_type = shorthand::ai::parseElementType(tensorIt->second.element_type);
    input.spec.shape = shorthand::ai::parseShapeCsv(tensorIt->second.shape_csv);
    input.spec.element_count = shorthand::ai::productOfShape(input.spec.shape);
    input.f32_data.assign(input.spec.element_count, 0.0f);
    cerr << "warning: untyped `infer` for model `" << n->model_name
         << "` is using zero-filled placeholder input tensor `" << n->input_name << "` ("
         << input.spec.element_count
         << " elements); initialize and access typed tensors to pass real input values.\n";
    shorthand::ai::AIRuntime runtime;
    auto result = runtime.infer(model, input);
    if (result.status == shorthand::ai::InferenceStatus::Success) {
        cout << "AI inference success: model=" << n->model_name
             << " runtime_backend=" << result.backend_name
             << " provider=" << result.provider_name
             << " outputs=" << result.output_f32.size() << endl;
        cerr << "note: untyped `infer` discarded " << result.output_f32.size()
             << " output element(s) for `" << n->output_name << "`; declare and access `"
             << n->output_name << "` as a typed tensor to inspect output values.\n";
    } else if (result.backend == shorthand::ai::BackendKind::Fallback ||
               result.status == shorthand::ai::InferenceStatus::NotExecuted) {
        cout << "AI inference fallback: model=" << n->model_name
             << " runtime_backend=fallback inference_status="
             << shorthand::ai::inferenceStatusToString(result.status)
             << " reason=" << result.reason << endl;
        cout << "AI inference guidance: " << explainAIReason(result.reason) << endl;
    } else {
        runtimeError(n, diag::RuntimeInferenceFailure,
                     "AI inference failed for model `" + n->model_name + "` on backend `" +
                         result.backend_name + "` (" + result.reason +
                         "): " + explainAIReason(result.reason));
        return 1;
    }
    return 0;
}

int Interpreter::visit(AST_LOAD_TENSOR_STATEMENT *n) {
    auto valuesIt = tensorValues.find(n->tensor_name);
    if (valuesIt == tensorValues.end()) {
        runtimeError(n, diag::RuntimeInvalidState, "tensor declaration has not executed");
        return 1;
    }
    const RuntimeValue path_val = evaluate(n->path_expr);
    if (runtime_failed)
        return 1;
    std::string format;
    if (n->format_expr) {
        const RuntimeValue fmt_val = evaluate(n->format_expr);
        if (runtime_failed)
            return 1;
        format = fmt_val.string_value;
    }
    if (valuesIt->second.spec.element_type != shorthand::ai::ElementType::Float32) {
        runtimeError(n, diag::RuntimeInvalidState,
                     "load_tensor currently requires a float32 tensor");
        return 1;
    }
    std::string error;
    if (!shorthand::runtime::loadTensorF32File(path_val.string_value, format,
                                               valuesIt->second.f32_data.data(),
                                               valuesIt->second.f32_data.size(), error)) {
        runtimeError(n, diag::RuntimeInvalidState, error);
        return 1;
    }
    return 0;
}
