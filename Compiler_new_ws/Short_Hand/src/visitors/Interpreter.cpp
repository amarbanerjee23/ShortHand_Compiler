#include "Interpreter.h"
#include "../runtime/TensorLoader.h"

#include "../ai_runtime/AI_Runtime.h"
#include "../ast/SourceRange.h"
#include "../util/StringUnescape.h"
#include "DiagnosticCodes.h"
#include "Diagnostics.h"

#include <cstdint>
#include <algorithm>
#include <cmath>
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

Interpreter::RuntimeValue Interpreter::defaultCompositeValue(const std::string &composite_name) const
{
    RuntimeValue value;
    value.type = ShortType::Composite;
    value.composite_name = composite_name;
    const auto it = composite_types.find(composite_name);
    if (it == composite_types.end()) return value;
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
                                                      AST_EXPRESSION_RULE *length_expr)
{
    const IntValue offset = evaluate(offset_expr).int_value;
    if (runtime_failed) return defaultCompositeValue(composite_name);
    const IntValue length = evaluate(length_expr).int_value;
    if (runtime_failed) return defaultCompositeValue(composite_name);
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
        if (!frame.arrays.emplace(sym, vector<RuntimeValue>(
                static_cast<std::size_t>(entry.size), defaultValue(entry.type))).second) {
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
    const std::string callee = !function->resolved_symbol.empty()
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
                             "module global assignment target is not declared: `" + member->resolved_symbol + "`");
                return 1;
            }
            return 0;
        }
        if (member->resolved_kind == AST_MEMBER_VARIABLE::ResolvedKind::FieldProject) {
            RuntimeValue base;
            if (!readScalar(member->resolved_base_symbol, base) ||
                base.type != ShortType::Composite ||
                base.composite_kind != CompositeTypeKind::Record ||
                member->field_index < 0 ||
                static_cast<std::size_t>(member->field_index) >= base.fields.size()) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "invalid record field assignment target `" + member->base_name + "." + member->member_name + "`");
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
        auto &buf = tensorValues.at(str);
        const std::size_t idx = static_cast<std::size_t>(num);
        switch (buf.spec.element_type) {
        case shorthand::ai::ElementType::Float32:
            if (!std::isfinite(value.float_value) ||
                std::abs(value.float_value) > std::numeric_limits<float>::max()) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "tensor store is outside the finite FP32 range");
                return 1;
            }
            buf.f32_data.at(idx) = static_cast<float>(value.float_value);
            return 0;
        case shorthand::ai::ElementType::Int8:
            if (value.int_value < -128 || value.int_value > 127) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "tensor store is outside the int8 range [-128, 127]");
                return 1;
            }
            buf.i8_data.at(idx) = static_cast<std::int8_t>(value.int_value);
            return 0;
        case shorthand::ai::ElementType::UInt8:
            if (value.int_value < 0 || value.int_value > 255) {
                runtimeError(assignment_statement, diag::RuntimeInvalidState,
                             "tensor store is outside the uint8 range [0, 255]");
                return 1;
            }
            buf.u8_data.at(idx) = static_cast<std::uint8_t>(value.int_value);
            return 0;
        case shorthand::ai::ElementType::Int32:
            buf.i32_data.at(idx) = static_cast<std::int32_t>(value.int_value);
            return 0;
        case shorthand::ai::ElementType::Int64:
            buf.i64_data.at(idx) = static_cast<std::int64_t>(value.int_value);
            return 0;
        case shorthand::ai::ElementType::Bool:
            buf.bool_data.at(idx) = static_cast<std::uint8_t>(value.int_value != 0 ? 1 : 0);
            return 0;
        default:
            runtimeError(assignment_statement, diag::RuntimeInvalidState,
                         "unsupported tensor element type for store");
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
        if (runtime_failed) return 0;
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
        if (runtime_failed) return 0;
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
        case AST_BINARY_EXPRESSION_RULE::NOT_EQUAL: return current_value.int_value = left != right;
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
    num = evaluate(variable->index).int_value;
    str = variable->resolved_symbol.empty() ? variable->array_name : variable->resolved_symbol;
    if (runtime_failed) return 0;
    if (variable->tensor_element) {
        auto values = tensorValues.find(str);
        if (values == tensorValues.end()) {
            runtimeError(variable, diag::RuntimeInvalidState, "tensor declaration has not executed"); return 0;
        }
        const auto &buf = values->second;
        if (num < 0 || static_cast<std::size_t>(num) >= buf.elementCount()) {
            runtimeError(variable, diag::RuntimeArrayBounds, "tensor index is outside bounds");
            return 0;
        }
        const std::size_t idx = static_cast<std::size_t>(num);
        switch (buf.spec.element_type) {
        case shorthand::ai::ElementType::Float32:
            current_value = defaultValue(ShortType::Float);
            current_value.float_value = buf.f32_data[idx];
            return 0;
        case shorthand::ai::ElementType::Int8:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = static_cast<IntValue>(buf.i8_data[idx]);
            return current_value.int_value;
        case shorthand::ai::ElementType::UInt8:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = static_cast<IntValue>(buf.u8_data[idx]);
            return current_value.int_value;
        case shorthand::ai::ElementType::Int32:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = static_cast<IntValue>(buf.i32_data[idx]);
            return current_value.int_value;
        case shorthand::ai::ElementType::Int64:
            current_value = defaultValue(ShortType::Int);
            current_value.int_value = static_cast<IntValue>(buf.i64_data[idx]);
            return current_value.int_value;
        case shorthand::ai::ElementType::Bool:
            current_value = defaultValue(ShortType::Boolean);
            current_value.int_value = buf.bool_data[idx] ? 1 : 0;
            return current_value.int_value;
        default:
            runtimeError(variable, diag::RuntimeInvalidState,
                         "unsupported tensor element type for read");
            return 0;
        }
    }
    if (variable->slice_element) {
        RuntimeValue slice_val;
        if (!readScalar(str, slice_val) ||
            slice_val.type != ShortType::Composite ||
            slice_val.composite_kind != CompositeTypeKind::Slice) {
            runtimeError(variable, diag::RuntimeInvalidState, "slice variable is not declared: `" + str + "`");
            return 0;
        }
        if (num < 0 || num >= slice_val.slice_length) {
            runtimeError(variable, diag::RuntimeArrayBounds,
                         "slice index is outside bounds for `" + variable->array_name + "`");
            return 0;
        }
        const auto owner_it = globalFrame().arrays.find(slice_val.slice_owner);
        const std::int64_t phys = static_cast<std::int64_t>(slice_val.slice_offset) + static_cast<std::int64_t>(num);
        if (owner_it == globalFrame().arrays.end() ||
            phys < 0 || static_cast<std::size_t>(phys) >= owner_it->second.size()) {
            runtimeError(variable, diag::RuntimeArrayBounds,
                         "slice element is outside backing array bounds");
            return 0;
        }
        current_value = owner_it->second[static_cast<std::size_t>(phys)];
        return current_value.int_value;
    }
    RuntimeValue value;
    if (!readArray(str, num, value)) {
        runtimeError(variable, diag::RuntimeArrayBounds,
                     "array index is outside declared bounds for `" + str + "`");
        return 0;
    }
    current_value = value;
    return value.int_value;
}

int Interpreter::visit(AST_MEMBER_VARIABLE *member)
{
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
                             "composite variable is not declared: `" + member->resolved_base_symbol + "`");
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
                         "unresolved member variable reached runtime: `" + member->base_name + "." + member->member_name + "`");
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
    if (call->resolved_kind == AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::RecordConstruct) {
        RuntimeValue rec = defaultCompositeValue(call->resolved_composite_name);
        rec.fields.clear();
        for (AST_EXPRESSION_RULE *argument : call->arguments) {
            rec.fields.push_back(evaluate(argument));
            if (runtime_failed) return 0;
        }
        current_value = std::move(rec);
        return 0;
    }
    if (call->resolved_kind == AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::SliceConstruct) {
        current_value = constructSlice(call,
                                       call->resolved_composite_name,
                                       call->slice_owner_symbol,
                                       call->arguments[1],
                                       call->arguments[2]);
        return 0;
    }
    vector<RuntimeValue> arguments;
    for (AST_EXPRESSION_RULE *argument : call->arguments) {
        arguments.push_back(evaluate(argument));
        if (runtime_failed) return 0;
    }
    RuntimeValue result = defaultValue(ShortType::Void);
    const std::string callee = call->resolved_symbol.empty() ? call->function_name : call->resolved_symbol;
    if (invokeFunction(call, callee, arguments, result) != 0) return 0;
    current_value = result;
    return result.int_value;
}

int Interpreter::visit(AST_MEMBER_CALL_EXPRESSION *call)
{
    switch (call->resolved_kind) {
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ModuleCall: {
            vector<RuntimeValue> arguments;
            for (AST_EXPRESSION_RULE *argument : call->arguments) {
                arguments.push_back(evaluate(argument));
                if (runtime_failed) return 0;
            }
            RuntimeValue result = defaultValue(ShortType::Void);
            if (invokeFunction(call, call->resolved_symbol, arguments, result) != 0) return 0;
            current_value = result;
            return result.int_value;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::OptionSome: {
            RuntimeValue payload = evaluate(call->arguments[0]);
            if (runtime_failed) return 0;
            RuntimeValue opt = defaultCompositeValue(call->resolved_composite_name);
            opt.tag = 1;
            opt.fields[0] = std::move(payload);
            current_value = std::move(opt);
            return 0;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultOk: {
            RuntimeValue payload = evaluate(call->arguments[0]);
            if (runtime_failed) return 0;
            RuntimeValue res = defaultCompositeValue(call->resolved_composite_name);
            res.tag = 0;
            res.fields[0] = std::move(payload);
            current_value = std::move(res);
            return 0;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultError: {
            RuntimeValue err = evaluate(call->arguments[0]);
            if (runtime_failed) return 0;
            RuntimeValue res = defaultCompositeValue(call->resolved_composite_name);
            res.tag = 1;
            res.fields[1] = std::move(err);
            current_value = std::move(res);
            return 0;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::SliceView:
            current_value = constructSlice(call,
                                           call->resolved_composite_name,
                                           call->slice_owner_symbol,
                                           call->arguments[1],
                                           call->arguments[2]);
            return 0;
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::Unresolved:
            runtimeError(call, diag::RuntimeInvalidState,
                         "unresolved qualified call reached runtime: `" + call->qualifier + "." + call->member_name + "`");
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
    const auto &d=n->data;
    const auto et = shorthand::ai::parseElementType(d.element_type);
    if (shorthand::ai::isSupportedCpuElementType(et) && !d.dynamic && d.total_elements > 0 &&
        d.total_elements <= 16777216) {
        shorthand::ai::TensorBuffer buf;
        buf.spec.name = d.name;
        buf.spec.element_type = et;
        buf.spec.shape = shorthand::ai::parseShapeCsv(d.shape_csv);
        buf.spec.element_count = static_cast<std::size_t>(d.total_elements);
        const std::size_t count = static_cast<std::size_t>(d.total_elements);
        switch (et) {
        case shorthand::ai::ElementType::Float32:
            buf.f32_data.assign(count, 0.0f);
            for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
                buf.f32_data[i] = static_cast<float>(d.values[i]);
            break;
        case shorthand::ai::ElementType::Int8:
            buf.i8_data.assign(count, 0);
            for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
                buf.i8_data[i] = static_cast<std::int8_t>(d.values[i]);
            break;
        case shorthand::ai::ElementType::UInt8:
            buf.u8_data.assign(count, 0);
            for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
                buf.u8_data[i] = static_cast<std::uint8_t>(d.values[i]);
            break;
        case shorthand::ai::ElementType::Int32:
            buf.i32_data.assign(count, 0);
            for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
                buf.i32_data[i] = static_cast<std::int32_t>(d.values[i]);
            break;
        case shorthand::ai::ElementType::Int64:
            buf.i64_data.assign(count, 0);
            for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
                buf.i64_data[i] = static_cast<std::int64_t>(d.values[i]);
            break;
        case shorthand::ai::ElementType::Bool:
            buf.bool_data.assign(count, 0);
            for (std::size_t i = 0; i < d.values.size() && i < count; ++i)
                buf.bool_data[i] = static_cast<std::uint8_t>(d.values[i] != 0.0 ? 1 : 0);
            break;
        default:
            break;
        }
        tensorValues[d.name] = std::move(buf);
    }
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
        for (const auto &in_name : in_names) {
            if (tensorValues.count(in_name) == 0) {
                runtimeError(n, diag::RuntimeInvalidState,
                             "inference input tensor declaration has not executed: " + in_name);
                return 1;
            }
        }
        for (const auto &out_name : out_names) {
            if (tensorValues.count(out_name) == 0) {
                runtimeError(n, diag::RuntimeInvalidState,
                             "inference output tensor declaration has not executed: " + out_name);
                return 1;
            }
        }
        auto model = toModelSpec(modelIt->second);
        model.allow_fallback = false;
        model.inputs.clear();
        std::vector<shorthand::ai::TensorBuffer> inputs;
        inputs.reserve(in_names.size());
        for (const auto &in_name : in_names) {
            const auto &buf = tensorValues.at(in_name);
            model.inputs.push_back(buf.spec);
            inputs.push_back(buf);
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
                actual.elementCount() != expected.elementCount()) {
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
            const auto expected_spec = dest.spec;
            dest = result.outputs[i];
            dest.spec = expected_spec;
        }
        return 0;
    }

    auto tensorIt = aiTensors.find(n->input_name);
    if (modelIt == aiModels.end()) {
        runtimeError(n, diag::RuntimeInvalidState,
                     "AI inference failed for unknown model `" + n->model_name +
                         "` (unknown_model): " + explainAIReason("unknown_model"));
        return 1;
    }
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
