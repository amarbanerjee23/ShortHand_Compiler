#include "SemanticIRBuilder.h"
#include "../ast/SourceRange.h"
#include "../util/StringUnescape.h"
#include <charconv>
#include <iomanip>
#include <sstream>

namespace sir = shorthand::semantic_ir;
namespace {
sir::ScalarType scalar(ShortType type) {
    switch (type) {
    case ShortType::Int: return sir::ScalarType::Int32;
    case ShortType::Boolean: return sir::ScalarType::Bool;
    case ShortType::Float: return sir::ScalarType::Float64;
    case ShortType::String: return sir::ScalarType::String;
    case ShortType::Void: return sir::ScalarType::Void;
    case ShortType::Composite:
        return sir::ScalarType::Composite;
    }
    return sir::ScalarType::Void;
}
std::string unquote(std::string s) { return shorthand::util::unescapeShortStringLiteral(s); }
sir::TensorShape shape(const std::string &text) {
    sir::TensorShape result;
    std::istringstream in(text);
    std::string item;
    while (std::getline(in, item, ',')) {
        const auto first=item.find_first_not_of(" \t\r\n"),last=item.find_last_not_of(" \t\r\n");
        item=first==std::string::npos?std::string():item.substr(first,last-first+1);
        if(!item.empty() && item.front()=='+') item.erase(0,1);
        std::int64_t n = 0;
        auto parsed = std::from_chars(item.data(), item.data()+item.size(), n);
        if (parsed.ec != std::errc{} || parsed.ptr != item.data()+item.size() || n <= 0) return {};
        result.dims.push_back(n);
    }
    return result;
}
sir::ElementType element(const std::string &s) {
    // Tensor/model `float` is the runtime's FP32 spelling. Scalar language
    // floats remain Float64; this mapping applies only to AI tensor elements.
    if (s == "float" || s == "float32" || s == "f32" || s == "fp32") return sir::ElementType::Float32;
    if (s == "float64" || s == "f64" || s == "fp64" || s == "double")
        return sir::ElementType::Float64;
    if (s == "float16" || s == "f16" || s == "fp16") return sir::ElementType::Float16;
    if (s == "bfloat16" || s == "bf16") return sir::ElementType::BFloat16;
    if (s == "int8" || s == "i8") return sir::ElementType::Int8;
    if (s == "uint8" || s == "u8")
        return sir::ElementType::UInt8;
    if (s == "int4" || s == "i4") return sir::ElementType::Int4;
    if (s == "int32" || s == "i32") return sir::ElementType::Int32;
    if (s == "int64" || s == "i64")
        return sir::ElementType::Int64;
    if (s == "bool" || s == "boolean")
        return sir::ElementType::Bool;
    return sir::ElementType::Unknown;
}
sir::ScalarType tensorElementScalarType(sir::ElementType t) {
    switch (t) {
    case sir::ElementType::Int32:
    case sir::ElementType::Int8:
    case sir::ElementType::Int4:
        return sir::ScalarType::Int32;
    default:
        return sir::ScalarType::Float64;
    }
}
sir::ModelFormat format(const std::string &s) {
    if (s == "onnx") return sir::ModelFormat::Onnx;
    if (s == "tensorrt" || s == "tensorrt_engine") return sir::ModelFormat::TensorRTEngine;
    if (s == "torchscript") return sir::ModelFormat::TorchScript;
    if (s == "openvino" || s == "openvino_ir") return sir::ModelFormat::OpenVINOIR;
    if (s == "gguf") return sir::ModelFormat::GGUF;
    return sir::ModelFormat::Unknown;
}
bool backend(const std::string &s, sir::BackendKind &result) {
    const std::map<std::string, sir::BackendKind> kinds = {
        {"fallback", sir::BackendKind::Fallback}, {"onnxruntime_cpu", sir::BackendKind::OnnxRuntimeCPU},
        {"onnxruntime_cuda", sir::BackendKind::OnnxRuntimeCUDA}, {"onnxruntime_tensorrt", sir::BackendKind::OnnxRuntimeTensorRT},
        {"tensorrt", sir::BackendKind::TensorRT}, {"openvino", sir::BackendKind::OpenVINO},
        {"libtorch", sir::BackendKind::LibTorch}, {"llamacpp", sir::BackendKind::LlamaCpp}};
    auto found = kinds.find(s);
    if (found == kinds.end()) return false;
    result = found->second;
    return true;
}
std::string guardrail(const QualityGuardrail &g) {
    std::ostringstream out;
    out << unquote(g.metric) << ' ' << g.op << ' ' << std::setprecision(17) << g.threshold;
    return out.str();
}
}

sir::SourceRange SemanticIRBuilder::range(const void *node) const {
    const auto r = shorthand_get_ast_source_range(node);
    return {{file_, r.begin.line, r.begin.column}, {file_, r.end.line, r.end.column}};
}
std::vector<SemanticIRBuilder::Var>
SemanticIRBuilder::declarations(AST_DATA_DECLARATION_BLOCK *node, bool is_global) {
    std::vector<Var> result;
    if (!node) return result;
    for (const auto &v : node->typed_scalars) {
        const std::string name =
            (is_global && !v.resolved_symbol.empty()) ? v.resolved_symbol : v.name;
        const std::string comp = v.type == ShortType::Composite ? (v.resolved_composite_name.empty()
                                                                       ? v.composite_type_name
                                                                       : v.resolved_composite_name)
                                                                : std::string();
        result.push_back({name, scalar(v.type), 0, range(node), comp});
    }
    for (const auto &v : node->typed_arrays) {
        const std::string name =
            (is_global && !v.resolved_symbol.empty()) ? v.resolved_symbol : v.name;
        result.push_back({name, scalar(v.type), v.size, range(node), {}});
    }
    return result;
}
void SemanticIRBuilder::signatures(AST_PROGRAM *node) {
    if (!node) { error_ = "missing semantic program"; return; }
    if (node->decl_block) {
        for (const auto &c : node->decl_block->composite_types) {
            const std::string key = c.mangled_name.empty() ? c.name : c.mangled_name;
            if (!composites_.emplace(key, c).second)
                continue;
            sir::Composite sc;
            sc.name = key;
            switch (c.kind) {
            case CompositeTypeKind::Record:
                sc.kind = sir::Composite::Kind::Record;
                for (const auto &f : c.fields) {
                    sc.fields.push_back(scalar(f.type));
                    sc.names.push_back(f.name);
                }
                break;
            case CompositeTypeKind::Enum:
                sc.kind = sir::Composite::Kind::Enum;
                sc.names = c.variants;
                break;
            case CompositeTypeKind::Option:
                sc.kind = sir::Composite::Kind::Option;
                sc.fields = {scalar(c.payload_type)};
                sc.names = {"value"};
                break;
            case CompositeTypeKind::Result:
                sc.kind = sir::Composite::Kind::Result;
                sc.fields = {scalar(c.payload_type), scalar(c.error_type)};
                sc.names = {"ok", "error"};
                break;
            case CompositeTypeKind::Slice:
                sc.kind = sir::Composite::Kind::Slice;
                sc.fields = {scalar(c.payload_type)};
                sc.names = {"element"};
                break;
            }
            result_.composites.push_back(std::move(sc));
        }
    }
    for (const auto &v : declarations(node->decl_block, true))
        globals_[v.name] = {v.type, v.composite};
    if (node->functions) {
        for (auto *f : node->functions->functions) {
            const std::string sym =
                f->resolved_symbol.empty() ? std::string(f->function_name) : f->resolved_symbol;
            const std::string rcomp = f->type == ShortType::Composite
                                          ? (f->resolved_return_composite_name.empty()
                                                 ? f->return_composite_name
                                                 : f->resolved_return_composite_name)
                                          : std::string();
            returns_[sym] = {scalar(f->type), rcomp};
        }
    }
}
void SemanticIRBuilder::functions(AST_PROGRAM *node) {
    auto vars = declarations(node->decl_block, true);
    result_.globals.insert(result_.globals.end(), vars.begin(), vars.end());
    if (!node->functions) return;
    for (auto *f : node->functions->functions) {
        sir::Function function;
        function.name =
            f->resolved_symbol.empty() ? std::string(f->function_name) : f->resolved_symbol;
        function.result = scalar(f->type);
        if (f->type == ShortType::Composite) {
            function.result_composite = f->resolved_return_composite_name.empty()
                                            ? f->return_composite_name
                                            : f->resolved_return_composite_name;
        }
        function.parameters = declarations(f->parameters, false);
        function.source_range = range(f);
        scopes_.push_back({});
        for (const auto &v : function.parameters)
            scopes_.back()[v.name] = {v.type, v.composite};
        function.body = statement(f->block_statement);
        scopes_.pop_back();
        result_.functions.push_back(std::move(function));
    }
}
SemanticIRBuilder::TypedSym SemanticIRBuilder::variableType(const std::string &name) {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end())
            return found->second;
    }
    auto found = globals_.find(name);
    if (found != globals_.end())
        return found->second;
    error_ = "unresolved variable in SemanticIR: " + name;
    return {Type::Void, ""};
}
SemanticIRBuilder::Expr SemanticIRBuilder::defaultScalarExpr(Type t, const sir::SourceRange &r) {
    Expr e;
    e.source_range = r;
    e.type = t;
    switch (t) {
    case Type::Bool:
        e.kind = Expr::Kind::Boolean;
        e.integer = 0;
        break;
    case Type::Float64:
        e.kind = Expr::Kind::Float;
        e.decimal = 0.0;
        break;
    case Type::String:
        e.kind = Expr::Kind::String;
        e.name = "";
        break;
    default:
        e.kind = Expr::Kind::Integer;
        e.integer = 0;
        break;
    }
    return e;
}
SemanticIRBuilder::Expr SemanticIRBuilder::expression(AST_EXPRESSION_RULE *node) {
    Expr e;
    e.source_range = range(node);
    if (auto *n = dynamic_cast<AST_LITERAL *>(node)) {
        e.integer = n->int_literal;
    } else if (auto *n = dynamic_cast<AST_BOOL_LITERAL *>(node)) {
        e.kind = Expr::Kind::Boolean;
        e.type = Type::Bool;
        e.integer = n->value ? 1 : 0;
    } else if (auto *n = dynamic_cast<AST_FLOAT_LITERAL *>(node)) {
        e.kind = Expr::Kind::Float;
        e.type = Type::Float64;
        e.decimal = n->value;
    } else if (auto *n = dynamic_cast<AST_STRING_LITERAL *>(node)) {
        e.kind = Expr::Kind::String;
        e.type = Type::String;
        e.name = unquote(n->string_literal);
    } else if (auto *n = dynamic_cast<AST_SIMPLE_VARIABLE *>(node)) {
        if (tensors_.count(n->variable_name)) {
            e.kind = Expr::Kind::TensorRef;
            e.name = n->variable_name;
            e.type = Type::Void;
        } else {
            e.kind = Expr::Kind::Variable;
            e.name = n->resolved_symbol.empty() ? n->variable_name : n->resolved_symbol;
            const auto sym = variableType(e.name);
            e.type = sym.type;
            e.composite = sym.composite;
        }
    } else if (auto *n = dynamic_cast<AST_ARRAY_VARIABLE *>(node)) {
        e.name = n->resolved_symbol.empty() ? n->array_name : n->resolved_symbol;
        if (n->tensor_element) {
            e.kind = Expr::Kind::TensorIndex;
            auto tf = tensors_.find(e.name);
            e.type = tf != tensors_.end() ? tensorElementScalarType(tf->second) : Type::Float64;
            if (!n->indices.empty()) {
                for (auto *idx : n->indices)
                    e.operands.push_back(expression(idx));
            } else if (n->index) {
                e.operands.push_back(expression(n->index));
            }
        } else if (n->slice_element) {
            e.kind = Expr::Kind::SliceIndex;
            e.type = scalar(n->slice_element_type);
            e.operands.push_back(expression(n->index));
        } else {
            e.kind = Expr::Kind::Index;
            e.type = variableType(e.name).type;
            e.operands.push_back(expression(n->index));
        }
    } else if (auto *n = dynamic_cast<AST_MEMBER_VARIABLE *>(node)) {
        switch (n->resolved_kind) {
        case AST_MEMBER_VARIABLE::ResolvedKind::ModuleGlobal: {
            e.kind = Expr::Kind::Variable;
            e.name = n->resolved_symbol;
            const auto sym = variableType(e.name);
            e.type = sym.type;
            e.composite = sym.composite;
            break;
        }
        case AST_MEMBER_VARIABLE::ResolvedKind::EnumVariant: {
            e.kind = Expr::Kind::Construct;
            e.type = Type::Composite;
            e.composite = n->resolved_composite_name;
            Expr tag;
            tag.kind = Expr::Kind::Integer;
            tag.type = Type::Int32;
            tag.integer = n->field_index;
            tag.source_range = e.source_range;
            e.operands.push_back(std::move(tag));
            break;
        }
        case AST_MEMBER_VARIABLE::ResolvedKind::OptionNone: {
            e.kind = Expr::Kind::Construct;
            e.type = Type::Composite;
            e.composite = n->resolved_composite_name;
            Expr tag;
            tag.kind = Expr::Kind::Integer;
            tag.type = Type::Int32;
            tag.integer = 0;
            tag.source_range = e.source_range;
            e.operands.push_back(std::move(tag));
            const auto cit = composites_.find(n->resolved_composite_name);
            const Type payload_t =
                cit == composites_.end() ? Type::Int32 : scalar(cit->second.payload_type);
            e.operands.push_back(defaultScalarExpr(payload_t, e.source_range));
            break;
        }
        case AST_MEMBER_VARIABLE::ResolvedKind::FieldProject: {
            e.kind = Expr::Kind::Project;
            e.type = scalar(n->field_type);
            e.integer = n->field_index;
            Expr base;
            base.kind = Expr::Kind::Variable;
            base.name = n->resolved_base_symbol;
            const auto sym = variableType(base.name);
            base.type = sym.type;
            base.composite = sym.composite;
            base.source_range = e.source_range;
            e.operands.push_back(std::move(base));
            break;
        }
        case AST_MEMBER_VARIABLE::ResolvedKind::Unresolved:
            error_ = "unresolved member expression in SemanticIR: " + n->base_name + "." +
                     n->member_name;
            break;
        }
    } else if (auto *n = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(node)) {
        e.kind = Expr::Kind::Binary;
        e.opcode = n->op;
        e.operands.push_back(expression(n->left));
        e.operands.push_back(expression(n->right));
        e.type = e.opcode >= AST_BINARY_EXPRESSION_RULE::LESS ? Type::Bool : e.operands[0].type;
    } else if (auto *n = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(node)) {
        e.kind = Expr::Kind::Unary;
        e.opcode = n->op;
        e.operands.push_back(expression(n->expression));
        if (n->op == AST_UNARY_EXPRESSION_RULE::NOT)
            e.type = Type::Bool;
        else if (n->op == AST_UNARY_EXPRESSION_RULE::TO_INT)
            e.type = Type::Int32;
        else if (n->op == AST_UNARY_EXPRESSION_RULE::TO_FLOAT)
            e.type = Type::Float64;
        else
            e.type = e.operands[0].type;
    } else if (auto *n = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(node)) {
        if (n->resolved_kind == AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::RecordConstruct) {
            e.kind = Expr::Kind::Construct;
            e.type = Type::Composite;
            e.composite = n->resolved_composite_name;
            for (auto *arg : n->arguments)
                e.operands.push_back(expression(arg));
        } else if (n->resolved_kind == AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::SliceConstruct) {
            e.kind = Expr::Kind::Slice;
            e.type = Type::Composite;
            e.composite = n->resolved_composite_name;
            e.name = n->slice_owner_symbol;
            e.operands.push_back(expression(n->arguments[1]));
            e.operands.push_back(expression(n->arguments[2]));
        } else {
            e.kind = Expr::Kind::Call;
            e.name = n->resolved_symbol.empty() ? n->function_name : n->resolved_symbol;
            for (auto *arg : n->arguments)
                e.operands.push_back(expression(arg));
            if (e.name == "std.math.sqrt" || e.name == "std.math.exp" || e.name == "std.math.log" ||
                e.name == "std.math.sin" || e.name == "std.math.cos") {
                e.type = Type::Float64;
            } else if (e.name == "std.math.abs" || e.name == "std.math.min" ||
                       e.name == "std.math.max") {
                e.type = e.operands.empty() ? Type::Float64 : e.operands[0].type;
            } else if (e.name == "std.str.length") {
                e.type = Type::Int32;
            } else if (e.name == "std.str.slice" || e.name == "std.str.concat" ||
                       e.name == "std.str.from_utf8" || e.name == "std.str.create") {
                e.type = Type::String;
            } else if (e.name == "std.tensor.add" || e.name == "std.tensor.sub" ||
                       e.name == "std.tensor.mul" || e.name == "std.tensor.scale" ||
                       e.name == "std.tensor.matmul") {
                e.type = Type::Void;
            } else {
                auto found = returns_.find(e.name);
                if (found == returns_.end())
                    error_ = "unresolved function in SemanticIR: " + e.name;
                else {
                    e.type = found->second.type;
                    e.composite = found->second.composite;
                }
            }
        }
    } else if (auto *n = dynamic_cast<AST_MEMBER_CALL_EXPRESSION *>(node)) {
        switch (n->resolved_kind) {
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ModuleCall: {
            e.kind = Expr::Kind::Call;
            e.name = n->resolved_symbol;
            auto found = returns_.find(e.name);
            if (found == returns_.end())
                error_ = "unresolved module function in SemanticIR: " + e.name;
            else {
                e.type = found->second.type;
                e.composite = found->second.composite;
            }
            for (auto *arg : n->arguments)
                e.operands.push_back(expression(arg));
            break;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::OptionSome: {
            e.kind = Expr::Kind::Construct;
            e.type = Type::Composite;
            e.composite = n->resolved_composite_name;
            Expr tag;
            tag.kind = Expr::Kind::Integer;
            tag.type = Type::Int32;
            tag.integer = 1;
            tag.source_range = e.source_range;
            e.operands.push_back(std::move(tag));
            e.operands.push_back(expression(n->arguments[0]));
            break;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultOk: {
            e.kind = Expr::Kind::Construct;
            e.type = Type::Composite;
            e.composite = n->resolved_composite_name;
            Expr tag;
            tag.kind = Expr::Kind::Integer;
            tag.type = Type::Int32;
            tag.integer = 0;
            tag.source_range = e.source_range;
            e.operands.push_back(std::move(tag));
            e.operands.push_back(expression(n->arguments[0]));
            const auto cit = composites_.find(n->resolved_composite_name);
            const Type err_t =
                cit == composites_.end() ? Type::Int32 : scalar(cit->second.error_type);
            e.operands.push_back(defaultScalarExpr(err_t, e.source_range));
            break;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultError: {
            e.kind = Expr::Kind::Construct;
            e.type = Type::Composite;
            e.composite = n->resolved_composite_name;
            Expr tag;
            tag.kind = Expr::Kind::Integer;
            tag.type = Type::Int32;
            tag.integer = 1;
            tag.source_range = e.source_range;
            e.operands.push_back(std::move(tag));
            const auto cit = composites_.find(n->resolved_composite_name);
            const Type ok_t =
                cit == composites_.end() ? Type::Int32 : scalar(cit->second.payload_type);
            e.operands.push_back(defaultScalarExpr(ok_t, e.source_range));
            e.operands.push_back(expression(n->arguments[0]));
            break;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::SliceView: {
            e.kind = Expr::Kind::Slice;
            e.type = Type::Composite;
            e.composite = n->resolved_composite_name;
            e.name = n->slice_owner_symbol;
            e.operands.push_back(expression(n->arguments[1]));
            e.operands.push_back(expression(n->arguments[2]));
            break;
        }
        case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::Unresolved:
            error_ =
                "unresolved qualified call in SemanticIR: " + n->qualifier + "." + n->member_name;
            break;
        }
    } else {
        error_ = "unsupported expression in SemanticIR";
    }
    return e;
}
SemanticIRBuilder::Stmt SemanticIRBuilder::statement(AST_STATEMENT_RULE *node) {
    Stmt s;
    s.source_range = range(node);
    if (auto *n = dynamic_cast<AST_STATEMENTS_BLOCK *>(node)) {
        s.lexical_scope = n->lexical_scope;
        if (s.lexical_scope)
            scopes_.push_back({});
        for (auto *child : n->statements)
            s.body.push_back(statement(child));
        if (s.lexical_scope)
            scopes_.pop_back();
    } else if (auto *n = dynamic_cast<AST_DATA_DECLARATION_BLOCK *>(node)) {
        s.kind = Stmt::Kind::Declare;
        s.variables = declarations(n, false);
        for (const auto &v : s.variables)
            scopes_.back()[v.name] = {v.type, v.composite};
    } else if (auto *n = dynamic_cast<AST_ASSIGNMENT_RULE *>(node)) {
        if (auto *m = dynamic_cast<AST_MEMBER_VARIABLE *>(n->variable);
            m != nullptr && m->resolved_kind == AST_MEMBER_VARIABLE::ResolvedKind::FieldProject) {
            s.kind = Stmt::Kind::Update;
            s.declaration = static_cast<std::size_t>(m->field_index);
            Expr base;
            base.kind = Expr::Kind::Variable;
            base.name = m->resolved_base_symbol;
            const auto sym = variableType(base.name);
            base.type = sym.type;
            base.composite = sym.composite;
            base.source_range = range(m);
            s.expressions = {std::move(base), expression(n->expression)};
        } else {
            s.kind = Stmt::Kind::Assign;
            s.expressions = {expression(n->variable), expression(n->expression)};
        }
    } else if (auto *n = dynamic_cast<AST_EXPRESSION_STATEMENT_RULE *>(node)) {
        s.kind = Stmt::Kind::Expression;
        s.expressions = {expression(n->expression)};
    } else if (auto *n = dynamic_cast<AST_FUNCTION_CALL_RULE *>(node)) {
        s.kind = Stmt::Kind::Expression;
        Expr e;
        e.kind = Expr::Kind::Call;
        e.name = n->resolved_symbol.empty() ? std::string(n->function_name) : n->resolved_symbol;
        e.source_range = range(n);
        auto found = returns_.find(e.name);
        if (found == returns_.end())
            error_ = "unresolved function in SemanticIR: " + e.name;
        else {
            e.type = found->second.type;
            e.composite = found->second.composite;
        }
        for (auto *arg : n->parameters->variables)
            e.operands.push_back(expression(arg));
        s.expressions.push_back(std::move(e));
    } else if (auto *n = dynamic_cast<AST_IF_STATEMENT *>(node)) {
        s.kind=Stmt::Kind::If; s.expressions={expression(n->condition)}; s.body={statement(n->if_block)};
    } else if (auto *n = dynamic_cast<AST_IF_ELSE_STATEMENT *>(node)) {
        s.kind=Stmt::Kind::If; s.expressions={expression(n->condition)}; s.body={statement(n->if_block)}; s.alternative={statement(n->else_block)};
    } else if (auto *n = dynamic_cast<AST_WHILE_LOOP_STATEMENT_RULE *>(node)) {
        s.kind=Stmt::Kind::While; s.expressions={expression(n->condition)}; s.body={statement(n->while_block)};
    } else if (auto *n = dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(node)) {
        s.kind=Stmt::Kind::For; s.expressions={expression(n->variable),expression(n->from),expression(n->step),expression(n->to)}; s.body={statement(n->for_block)};
    } else if (dynamic_cast<AST_BREAK *>(node))
        s.kind = Stmt::Kind::Break;
    else if (dynamic_cast<AST_CONTINUE *>(node)) s.kind=Stmt::Kind::Continue;
    else if (auto *n=dynamic_cast<AST_RETURN_STATEMENT *>(node)) { s.kind=Stmt::Kind::Return; if(n->expression) s.expressions={expression(n->expression)}; }
    else if (auto *n=dynamic_cast<AST_LABEL_RULE *>(node)) { s.kind=Stmt::Kind::Label; s.name=n->label; }
    else if (auto *n=dynamic_cast<AST_GOTO_STATEMENT_RULE *>(node)) { s.kind=Stmt::Kind::Goto; s.name=n->label; if(n->condition) s.expressions={expression(n->condition)}; }
    else if (auto *n=dynamic_cast<AST_READ_RULE *>(node)) { s.kind=Stmt::Kind::Read; for(auto *v:n->variables) s.expressions.push_back(expression(v)); }
    else if (auto *n=dynamic_cast<AST_PRINT_RULE *>(node)) {
        s.kind=Stmt::Kind::Print;
        for(const auto &p:n->printables) s.expressions.push_back(expression(p.expression?p.expression:static_cast<AST_EXPRESSION_RULE *>(p.string_literal)));
    } else if (auto *n=dynamic_cast<AST_MODEL_DECLARATION *>(node)) {
        s.kind=Stmt::Kind::Model; s.declaration=result_.models.size(); const auto &d=n->data;
        sir::ModelOp op(d.name,s.source_range); op.format=format(d.format); op.path=unquote(d.path); op.task=unquote(d.task);
        op.precision=element(d.precision); op.input_shape=shape(d.input_shape); op.output_shape=shape(d.output_shape);
        for (const auto &s_csv : d.input_shapes)
            op.input_shapes.push_back(shape(s_csv));
        for (const auto &s_csv : d.output_shapes)
            op.output_shapes.push_back(shape(s_csv));
        op.quality_guardrail=d.has_quality_guardrail?guardrail(d.quality_guardrail):"";
        for(const auto &b:d.backend_preference) { sir::BackendKind kind; if(!backend(b,kind)) error_="unknown SemanticIR backend: "+b; else op.backend_preference.push_back(kind); }
        result_.models.push_back(std::move(op));
    } else if (auto *n=dynamic_cast<AST_TENSOR_DECLARATION *>(node)) {
        s.kind=Stmt::Kind::Tensor; s.declaration=result_.tensors.size(); const auto &d=n->data;
        sir::ElementType et = element(d.element_type);
        tensors_[d.name] = et;
        sir::TensorShape ts;
        if (!d.dynamic_dims.empty()) {
            for (auto *dimExpr : d.dynamic_dims) {
                s.expressions.push_back(expression(dimExpr));
                ts.dims.push_back(-1);
            }
        } else {
            ts = shape(d.shape_csv);
        }
        result_.tensors.emplace_back(d.name, et, ts, s.source_range);
        result_.tensors.back().values=d.values;
        result_.tensors.back().dynamic = d.dynamic || !d.dynamic_dims.empty();
        result_.tensors.back().rank = static_cast<int>(ts.dims.size());
    } else if (auto *n=dynamic_cast<AST_INFER_STATEMENT *>(node)) {
        s.kind = Stmt::Kind::Infer;
        s.declaration = result_.inferences.size();
        if (!n->input_names.empty() || !n->output_names.empty()) {
            result_.inferences.emplace_back(n->model_name, n->input_names, n->output_names,
                                            s.source_range);
        } else {
            result_.inferences.emplace_back(n->model_name, n->input_name, n->output_name,
                                            s.source_range);
        }
    } else if (auto *n = dynamic_cast<AST_LOAD_TENSOR_STATEMENT *>(node)) {
        s.kind = Stmt::Kind::LoadTensor;
        s.name = n->tensor_name;
        s.expressions.push_back(expression(n->path_expr));
        if (n->format_expr)
            s.expressions.push_back(expression(n->format_expr));
    } else if (auto *n = dynamic_cast<AST_GREENAI_CONTRACT *>(node)) {
        s.kind=Stmt::Kind::Contract; s.declaration=result_.contracts.size(); const auto &d=n->data;
        sir::GreenAIContractOp op(d.name,s.source_range); op.functional_unit=unquote(d.functional_unit); op.success_criteria=unquote(d.success_criteria);
        op.boundary=d.boundary; op.measurement_quality=d.measurement_quality; op.data_quality=d.data_quality; op.carbon_factor=d.carbon_factor;
        op.claims_mode=d.claims_mode; op.quality_guardrail=d.has_quality_guardrail?guardrail(d.quality_guardrail):"";
        op.energy_budget_j=d.energy_budget_j; op.carbon_budget_gco2e=d.carbon_budget_gco2e; result_.contracts.push_back(std::move(op));
    } else if (auto *n = dynamic_cast<AST_GREENAI_MEASUREMENT *>(node)) {
        s.kind=Stmt::Kind::Measurement; s.declaration=result_.measurements.size(); const auto &d=n->data;
        sir::GreenAIMeasurementOp op(d.workload,s.source_range); op.backend=d.backend; op.inferences=d.inferences; op.watts=d.watts; op.seconds=d.seconds;
        result_.measurements.push_back(std::move(op));
    } else if (auto *n = dynamic_cast<AST_AI_INFER_RULE *>(node)) {
        s.kind=Stmt::Kind::LegacyInfer; s.strings={unquote(n->model_path),unquote(n->shape_csv),unquote(n->input_csv)};
    } else if (auto *n = dynamic_cast<AST_GREENAI_REPORT_RULE *>(node)) {
        s.kind=Stmt::Kind::GreenReport; s.name=n->workload_name; s.expressions={expression(n->inferences),expression(n->watts),expression(n->seconds)};
    } else if (auto *n = dynamic_cast<AST_C3ECO_DECLARATION *>(node)) {
        s.kind=Stmt::Kind::Evidence; s.name=n->data.name; s.strings.push_back(c3EcoDeclarationKindName(n->data.kind));
        for(const auto &f:n->data.fields) { s.strings.push_back(f.name); for(const auto &v:f.values) s.strings.push_back(std::string(c3EcoValueKindName(v.kind))+":"+v.text); }
    } else {
        error_ = "unsupported statement in SemanticIR";
    }
    return s;
}
bool SemanticIRBuilder::build(const std::vector<std::pair<AST_PROGRAM *, std::string>> &libraries,
                              AST_PROGRAM *entry,const std::string &file,sir::ProgramIR &result,std::string &error) {
    result_ = {};
    globals_.clear();
    returns_.clear();
    tensors_.clear();
    composites_.clear();
    scopes_.clear();
    error_.clear();
    for(const auto &unit:libraries) signatures(unit.first);
    signatures(entry);
    if(!error_.empty()) { error=error_; return false; }
    for(const auto &unit:libraries) { file_=unit.second; functions(unit.first); }
    file_=file; functions(entry); scopes_.push_back({}); result_.body=statement(entry->code_block->block_statement); scopes_.pop_back();
    // Compact model declarations derive a signature from their checked uses.
    for(auto &model:result_.models) for(const auto &infer:result_.inferences) if(infer.model_name==model.name) {
        for(const auto &tensor:result_.tensors) {
            if(model.input_shape.dims.empty() && tensor.name==infer.input_tensor_name) model.input_shape=tensor.shape;
            if(model.output_shape.dims.empty() && tensor.name==infer.output_tensor_name) model.output_shape=tensor.shape;
        }
        if (model.input_shapes.empty() && !infer.input_tensor_names.empty()) {
            for (const auto &in_name : infer.input_tensor_names) {
                for (const auto &tensor : result_.tensors) {
                    if (tensor.name == in_name) {
                        model.input_shapes.push_back(tensor.shape);
                        break;
                    }
                }
            }
        }
        if (model.output_shapes.empty() && !infer.output_tensor_names.empty()) {
            for (const auto &out_name : infer.output_tensor_names) {
                for (const auto &tensor : result_.tensors) {
                    if (tensor.name == out_name) {
                        model.output_shapes.push_back(tensor.shape);
                        break;
                    }
                }
            }
        }
    }
    if(!error_.empty()) { error=error_; return false; }
    result=std::move(result_); error.clear(); return true;
}
