#include "SemanticAnalyzer.h"
#include "DiagnosticCodes.h"
#include "../ai_runtime/AI_Types.h"
#include "../module/ModuleSymbolMangling.h"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <utility>
#include <limits>

namespace diag = shorthand::diagnostics;

static bool validShape(const std::string &s) {
    if (s == "dynamic") return true;
    const auto dims = shorthand::ai::parseShapeCsv(s);
    if (dims.empty())
        return false;
    std::int64_t total = 1;
    for (auto d : dims) {
        if (d <= 0)
            return false;
        if (total > std::numeric_limits<std::int64_t>::max() / d)
            return false;
        total *= d;
    }
    return true;
}

static bool shapeHasOverflow(const std::string &s) {
    if (s == "dynamic")
        return false;
    const auto dims = shorthand::ai::parseShapeCsv(s);
    if (dims.empty())
        return false;
    std::int64_t total = 1;
    for (auto d : dims) {
        if (d <= 0)
            return false;
        if (total > std::numeric_limits<std::int64_t>::max() / d)
            return true;
        total *= d;
    }
    return false;
}

static bool isSupportedTensorElementType(shorthand::ai::ElementType t) {
    using shorthand::ai::ElementType;
    return t == ElementType::Float32 || t == ElementType::Float64 || t == ElementType::Float16 ||
           t == ElementType::Int32 || t == ElementType::Int8 || t == ElementType::UInt8 ||
           t == ElementType::Int64 || t == ElementType::Bool;
}

static ShortType tensorElementScalarType(shorthand::ai::ElementType t) {
    using shorthand::ai::ElementType;
    if (t == ElementType::Int32 || t == ElementType::Int8 || t == ElementType::UInt8 ||
        t == ElementType::Int64)
        return ShortType::Int;
    if (t == ElementType::Bool)
        return ShortType::Boolean;
    return ShortType::Float;
}

static std::size_t tensorElementByteSize(shorthand::ai::ElementType t) {
    using shorthand::ai::ElementType;
    switch (t) {
    case ElementType::Float64:
    case ElementType::Int64:
        return 8;
    case ElementType::Float32:
    case ElementType::Int32:
        return 4;
    case ElementType::Float16:
    case ElementType::BFloat16:
        return 2;
    case ElementType::Int8:
    case ElementType::UInt8:
    case ElementType::Int4:
    case ElementType::Bool:
        return 1;
    case ElementType::Unknown:
        return 0;
    }
    return 0;
}

static bool shapeCompatible(const std::string &modelShape, const std::string &tensorShape) {
    if (modelShape.empty() || tensorShape.empty())
        return true;
    if (modelShape == "dynamic" || tensorShape == "dynamic")
        return true;
    return shorthand::ai::parseShapeCsv(modelShape) == shorthand::ai::parseShapeCsv(tensorShape);
}

static bool validateTensorInitializerValues(shorthand::ai::ElementType et,
                                            const std::vector<double> &values, std::string &error) {
    using shorthand::ai::ElementType;
    for (double v : values) {
        if (!std::isfinite(v)) {
            error = "tensor initializer contains non-finite value";
            return false;
        }
        switch (et) {
        case ElementType::Float32:
            if (std::abs(v) > std::numeric_limits<float>::max()) {
                error = "tensor initializer is outside the finite FP32 range";
                return false;
            }
            break;
        case ElementType::Float64:
            break;
        case ElementType::Float16:
            if (std::abs(v) > 65504.0) {
                error = "tensor initializer is outside the finite FP16 range";
                return false;
            }
            break;
        case ElementType::Int8:
            if (std::trunc(v) != v || v < -128.0 || v > 127.0) {
                error = "tensor initializer is outside the int8 range [-128, 127]";
                return false;
            }
            break;
        case ElementType::UInt8:
            if (std::trunc(v) != v || v < 0.0 || v > 255.0) {
                error = "tensor initializer is outside the uint8 range [0, 255]";
                return false;
            }
            break;
        case ElementType::Int32:
            if (std::trunc(v) != v || v < -2147483648.0 || v > 2147483647.0) {
                error = "tensor initializer is outside the int32 range";
                return false;
            }
            break;
        case ElementType::Int64:
            if (std::trunc(v) != v || v < -9223372036854775808.0 || v >= 9223372036854775808.0) {
                error = "tensor initializer is outside the int64 range";
                return false;
            }
            break;
        case ElementType::Bool:
            if (v != 0.0 && v != 1.0) {
                error = "bool tensor initializer must be true/false or 1/0";
                return false;
            }
            break;
        default:
            error = "unsupported tensor element type for initializer";
            return false;
        }
    }
    return true;
}

static bool singleIoElementTypeCompatible(shorthand::ai::ElementType model_precision,
                                          shorthand::ai::ElementType tensor_type) {
    using shorthand::ai::ElementType;
    if (model_precision == tensor_type)
        return true;
    // QDQ quantized ONNX models commonly declare precision int8/uint8 while
    // exposing float32 graph inputs/outputs (QuantizeLinear/DequantizeLinear).
    if ((model_precision == ElementType::Int8 || model_precision == ElementType::UInt8) &&
        tensor_type == ElementType::Float32) {
        return true;
    }
    return false;
}

static bool backendCompatibleWithFormat(shorthand::ai::ModelFormat format, shorthand::ai::BackendKind backend) {
    using shorthand::ai::BackendKind;
    using shorthand::ai::ModelFormat;
    if (backend == BackendKind::Fallback) return true;
    switch (format) {
        case ModelFormat::Onnx:
            return backend == BackendKind::OnnxRuntimeCPU || backend == BackendKind::OnnxRuntimeCUDA ||
                   backend == BackendKind::OnnxRuntimeTensorRT || backend == BackendKind::TensorRT;
        case ModelFormat::TensorRTEngine:
            return backend == BackendKind::TensorRT || backend == BackendKind::OnnxRuntimeTensorRT;
        case ModelFormat::TorchScript:
            return backend == BackendKind::LibTorch;
        case ModelFormat::OpenVINOIR:
            return backend == BackendKind::OpenVINO;
        case ModelFormat::GGUF:
            return backend == BackendKind::LlamaCpp;
        case ModelFormat::Unknown:
            return false;
    }
    return false;
}

static const char *shortTypeName(ShortType type) {
    switch (type) {
        case ShortType::Int: return "int";
        case ShortType::Boolean: return "bool";
        case ShortType::Float: return "float/double";
        case ShortType::String: return "string";
        case ShortType::Void: return "void";
        case ShortType::Composite:
            return "composite";
    }
    return "unknown";
}

static shorthand::types::TypeKind productionTypeKind(ShortType type) {
    using shorthand::types::TypeKind;
    switch (type) {
        case ShortType::Int: return TypeKind::Int32;
        case ShortType::Boolean: return TypeKind::Bool;
        case ShortType::Float: return TypeKind::Float64;
        case ShortType::String: return TypeKind::String;
        case ShortType::Void: return TypeKind::Void;
        case ShortType::Composite:
            return TypeKind::Record;
    }
    return TypeKind::Void;
}

static std::set<std::string> c3EcoRequiredFields(C3EcoDeclarationKind kind) {
    switch (kind) {
        case C3EcoDeclarationKind::CertificationProfile:
            return {"profile_version", "certification", "functional_unit", "workload", "boundary",
                    "ai_lifecycle", "guardrails", "valid_from", "valid_until"};
        case C3EcoDeclarationKind::Certification:
            return {"version", "owner", "software_class", "deployment_mode", "geography", "validity_period"};
        case C3EcoDeclarationKind::FunctionalUnit:
            return {"denominator", "success_condition", "quality_threshold"};
        case C3EcoDeclarationKind::Workload:
            return {"traffic_profile", "batch_size", "concurrency", "warmup_runs", "measured_runs", "cache_state"};
        case C3EcoDeclarationKind::Boundary:
            return {"include"};
        case C3EcoDeclarationKind::MeasurementPlan:
            return {"instrument", "carbon_factor", "sampling", "uncertainty", "retention"};
        case C3EcoDeclarationKind::AILifecycle:
            return {"role", "model_provider", "lifecycle_scope", "training_included", "fine_tuning_included", "evaluation_included"};
        case C3EcoDeclarationKind::RAGPipeline:
            return {"embedding_model", "vector_db", "retrieval_top_k", "cache_policy"};
        case C3EcoDeclarationKind::TokenBudget:
            return {"input_tokens_p95", "output_tokens_p95", "cache_hit_rate_min_percent"};
        case C3EcoDeclarationKind::ModelRouting:
            return {"route", "fallback"};
        case C3EcoDeclarationKind::Guardrails:
            return {"functional_tests", "accuracy", "p95_latency_ms", "error_rate_percent", "security_scan", "accessibility", "privacy_telemetry"};
    }
    return {};
}

static std::set<std::string> c3EcoAllowedFields(C3EcoDeclarationKind kind) {
    std::set<std::string> allowed = c3EcoRequiredFields(kind);
    if (kind == C3EcoDeclarationKind::Certification) {
        allowed.insert("release_date");
        allowed.insert("cloud_region");
    }
    if (kind == C3EcoDeclarationKind::FunctionalUnit) {
        allowed.insert("unit");
        allowed.insert("quality_metric");
        allowed.insert("latency_slo_ms");
        allowed.insert("error_rate_slo_percent");
    }
    if (kind == C3EcoDeclarationKind::Boundary) {
        allowed.insert("exclude");
        allowed.insert("evidence");
        allowed.insert("exclusion_reason");
        allowed.insert("exclusion_materiality_percent");
        allowed.insert("materiality_threshold_percent");
        allowed.insert("opaque_provider_treatment");
    }
    return allowed;
}

static bool c3EcoHasField(const C3EcoDeclarationData &data, const std::string &name) {
    for (const auto &field : data.fields) if (field.name == name) return true;
    return false;
}

static std::string c3EcoFieldText(const C3EcoDeclarationData &data, const std::string &name) {
    std::string text;
    for (const auto &field : data.fields) {
        if (field.name != name) continue;
        for (const auto &value : field.values) {
            if (!text.empty()) text += " ";
            text += value.text;
        }
    }
    return text;
}

static const C3EcoFieldData *c3EcoField(const C3EcoDeclarationData &data,
                                       const std::string &name) {
    for (const auto &field : data.fields) {
        if (field.name == name) return &field;
    }
    return nullptr;
}

static bool c3EcoParseInteger(const std::string &text, long long &value) {
    if (text.empty()) return false;
    errno = 0;
    char *end = nullptr;
    const long long parsed = std::strtoll(text.c_str(), &end, 10);
    if (errno != 0 || end == text.c_str() || *end != '\0') return false;
    value = parsed;
    return true;
}

static bool c3EcoParseDecimal(const std::string &text, double &value) {
    if (text.empty()) return false;
    errno = 0;
    char *end = nullptr;
    const double parsed = std::strtod(text.c_str(), &end);
    if (errno != 0 || end == text.c_str() || *end != '\0' || !std::isfinite(parsed)) return false;
    value = parsed;
    return true;
}

static bool c3EcoLeapYear(int year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static bool c3EcoIsoDate(const std::string &text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) return false;
    }
    const int year = std::atoi(text.substr(0, 4).c_str());
    const int month = std::atoi(text.substr(5, 2).c_str());
    const int day = std::atoi(text.substr(8, 2).c_str());
    if (year < 2000 || month < 1 || month > 12 || day < 1) return false;
    static const int month_days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const int limit = month == 2 && c3EcoLeapYear(year) ? 29 : month_days[month - 1];
    return day <= limit;
}

static bool c3EcoSemver(const std::string &text) {
    int dots = 0;
    bool digit_in_part = false;
    for (char c : text) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            digit_in_part = true;
        } else if (c == '.' && digit_in_part && dots < 2) {
            ++dots;
            digit_in_part = false;
        } else {
            return false;
        }
    }
    return dots == 2 && digit_in_part;
}

std::set<std::string> SemanticAnalyzer::functionNames(AST_PROGRAM *program) {
    std::set<std::string> names;
    if (program == nullptr || program->functions == nullptr) return names;
    for (AST_FUNCTION_RULE *function : program->functions->functions) {
        if (function != nullptr && function->function_name != nullptr)
            names.insert(function->function_name);
    }
    return names;
}

std::map<std::string, std::size_t> SemanticAnalyzer::functionArities(AST_PROGRAM *program) {
    std::map<std::string, std::size_t> arities;
    if (program == nullptr || program->functions == nullptr) return arities;
    for (AST_FUNCTION_RULE *function : program->functions->functions) {
        if (function == nullptr || function->function_name == nullptr || function->parameters == nullptr) continue;
        arities[function->function_name] =
            function->parameters->single_ints.size() + function->parameters->array_ints.size();
    }
    return arities;
}

std::map<std::string, SemanticAnalyzer::FunctionSignature>
SemanticAnalyzer::functionSignatures(AST_PROGRAM *program) {
    std::map<std::string, FunctionSignature> signatures;
    if (program == nullptr || program->functions == nullptr) return signatures;
    for (AST_FUNCTION_RULE *function : program->functions->functions) {
        if (function == nullptr || function->function_name == nullptr || function->parameters == nullptr) continue;
        FunctionSignature signature;
        signature.return_type = function->type;
        signature.return_composite_name = function->return_composite_name;
        signature.resolved_symbol = function->function_name;
        for (const auto &parameter : function->parameters->typed_scalars) {
            signature.parameter_types.push_back(parameter.type);
            signature.parameter_composite_names.push_back(parameter.composite_type_name);
        }
        for (const auto &parameter : function->parameters->typed_arrays) {
            signature.parameter_types.push_back(parameter.type);
            signature.parameter_composite_names.push_back(parameter.composite_type_name);
        }
        signatures[function->function_name] = std::move(signature);
    }
    return signatures;
}

std::set<std::string> SemanticAnalyzer::globalNames(AST_PROGRAM *program) {
    std::set<std::string> names;
    if (program == nullptr || program->decl_block == nullptr) return names;
    for (const std::string &name : program->decl_block->single_ints) names.insert(name);
    for (const auto &entry : program->decl_block->array_ints) names.insert(entry.first);
    return names;
}

SemanticAnalyzer::ModuleExports
SemanticAnalyzer::collectModuleExports(AST_PROGRAM *program, const std::string &module_name,
                                       bool mangle_symbols) {
    ModuleExports exports;
    exports.module_name = module_name;
    auto mangle = [&](const std::string &name) -> std::string {
        if (!mangle_symbols || module_name.empty())
            return name;
        return shorthand::modules::mangleModuleSymbol(module_name, name);
    };
    if (program == nullptr)
        return exports;
    if (program->decl_block != nullptr) {
        for (const auto &comp : program->decl_block->composite_types) {
            AST_COMPOSITE_TYPE_DECLARATION copy = comp;
            copy.mangled_name = mangle(comp.name);
            exports.composites[comp.name] = std::move(copy);
        }
        for (const auto &scalar : program->decl_block->typed_scalars) {
            GlobalSymbol sym;
            sym.type = scalar.type;
            if (scalar.type == ShortType::Composite) {
                auto it = exports.composites.find(scalar.composite_type_name);
                sym.composite_name = it != exports.composites.end() ? it->second.mangled_name
                                                                    : scalar.composite_type_name;
            }
            sym.is_array = false;
            sym.resolved_symbol = mangle(scalar.name);
            exports.globals[scalar.name] = std::move(sym);
        }
        for (const auto &arr : program->decl_block->typed_arrays) {
            GlobalSymbol sym;
            sym.type = arr.type;
            sym.is_array = true;
            sym.array_size = arr.size;
            sym.resolved_symbol = mangle(arr.name);
            exports.globals[arr.name] = std::move(sym);
        }
    }
    if (program->functions != nullptr) {
        for (AST_FUNCTION_RULE *function : program->functions->functions) {
            if (function == nullptr || function->function_name == nullptr ||
                function->parameters == nullptr)
                continue;
            FunctionSignature sig;
            sig.return_type = function->type;
            if (function->type == ShortType::Composite) {
                auto it = exports.composites.find(function->return_composite_name);
                sig.return_composite_name = it != exports.composites.end()
                                                ? it->second.mangled_name
                                                : function->return_composite_name;
            }
            sig.resolved_symbol = mangle(function->function_name);
            for (const auto &parameter : function->parameters->typed_scalars) {
                sig.parameter_types.push_back(parameter.type);
                std::string comp_name;
                if (parameter.type == ShortType::Composite) {
                    auto it = exports.composites.find(parameter.composite_type_name);
                    comp_name = it != exports.composites.end() ? it->second.mangled_name
                                                               : parameter.composite_type_name;
                }
                sig.parameter_composite_names.push_back(std::move(comp_name));
            }
            for (const auto &parameter : function->parameters->typed_arrays) {
                sig.parameter_types.push_back(parameter.type);
                sig.parameter_composite_names.push_back(parameter.composite_type_name);
            }
            exports.functions[function->function_name] = std::move(sig);
        }
    }
    return exports;
}

void SemanticAnalyzer::setImportedFunctions(const std::map<std::string, std::size_t> &arities,
                                            bool allow_external_calls) {
    imported_functions.clear();
    for (const auto &entry : arities) {
        imported_functions.insert(entry.first);
        functions.insert(entry.first);
        function_arity[entry.first] = entry.second;
    }
    allow_external_function_calls = allow_external_calls;
}

void SemanticAnalyzer::setImportedFunctions(
    const std::map<std::string, FunctionSignature> &signatures,
    bool allow_external_calls) {
    imported_functions.clear();
    for (const auto &entry : signatures) {
        imported_functions.insert(entry.first);
        functions.insert(entry.first);
        function_arity[entry.first] = entry.second.parameter_types.size();
        function_signatures[entry.first] = entry.second;
        function_return_types[entry.first] = entry.second.return_type;
        function_parameter_types[entry.first] = entry.second.parameter_types;
    }
    allow_external_function_calls = allow_external_calls;
}

void SemanticAnalyzer::setModuleContext(
    const std::string &current_module, bool mangle_symbols,
    const std::map<std::string, std::string> &aliases,
    const std::vector<std::string> &unaliased_import_modules,
    const std::map<std::string, ModuleExports> &all_module_exports, bool allow_external_calls) {
    current_module_name = current_module;
    mangle_module_symbols = mangle_symbols;
    alias_to_module = aliases;
    module_exports = all_module_exports;
    allow_external_function_calls = allow_external_calls;
    imported_functions.clear();
    for (const auto &mod_entry : all_module_exports) {
        for (const auto &comp_entry : mod_entry.second.composites) {
            composite_types_by_canonical[comp_entry.second.mangled_name] = comp_entry.second;
        }
    }
    for (const std::string &dep_module : unaliased_import_modules) {
        const auto found = all_module_exports.find(dep_module);
        if (found == all_module_exports.end())
            continue;
        for (const auto &fn_entry : found->second.functions) {
            imported_functions.insert(fn_entry.first);
            functions.insert(fn_entry.first);
            function_arity[fn_entry.first] = fn_entry.second.parameter_types.size();
            function_signatures[fn_entry.first] = fn_entry.second;
            function_return_types[fn_entry.first] = fn_entry.second.return_type;
            function_parameter_types[fn_entry.first] = fn_entry.second.parameter_types;
        }
        for (const auto &g_entry : found->second.globals) {
            globals.insert(g_entry.first);
            global_symbols[g_entry.first] = g_entry.second;
            if (g_entry.second.is_array) {
                global_array_types[g_entry.first] = g_entry.second.type;
            } else {
                global_types[g_entry.first] = g_entry.second.type;
            }
        }
        for (const auto &comp_entry : found->second.composites) {
            composite_types[comp_entry.first] = comp_entry.second;
            composite_types_by_canonical[comp_entry.second.mangled_name] = comp_entry.second;
        }
    }

    // Backward compatibility: if an aliased import exports a function name that
    // does not collide with the current module or any other import, also expose
    // it unqualified (colliding names require alias.fn(...) qualification).
    std::set<std::string> local_functions;
    auto self_it = all_module_exports.find(current_module);
    if (self_it != all_module_exports.end()) {
        for (const auto &fn_entry : self_it->second.functions)
            local_functions.insert(fn_entry.first);
    }
    std::map<std::string, std::size_t> aliased_fn_counts;
    std::map<std::string, FunctionSignature> aliased_fn_sigs;
    for (const auto &alias_entry : aliases) {
        const auto found = all_module_exports.find(alias_entry.second);
        if (found == all_module_exports.end())
            continue;
        for (const auto &fn_entry : found->second.functions) {
            aliased_fn_counts[fn_entry.first] += 1;
            aliased_fn_sigs[fn_entry.first] = fn_entry.second;
        }
    }
    for (const auto &count_entry : aliased_fn_counts) {
        if (count_entry.second != 1U)
            continue;
        if (local_functions.count(count_entry.first) != 0U)
            continue;
        if (functions.count(count_entry.first) != 0U)
            continue;
        const FunctionSignature &sig = aliased_fn_sigs[count_entry.first];
        imported_functions.insert(count_entry.first);
        functions.insert(count_entry.first);
        function_arity[count_entry.first] = sig.parameter_types.size();
        function_signatures[count_entry.first] = sig;
        function_return_types[count_entry.first] = sig.return_type;
        function_parameter_types[count_entry.first] = sig.parameter_types;
    }
}

std::string SemanticAnalyzer::mangleLocalSymbol(const std::string &name) const {
    if (!mangle_module_symbols || current_module_name.empty())
        return name;
    return shorthand::modules::mangleModuleSymbol(current_module_name, name);
}

bool SemanticAnalyzer::isExecutableScalarType(ShortType type) {
    return type == ShortType::Int || type == ShortType::Boolean ||
           type == ShortType::Float || type == ShortType::String;
}

bool SemanticAnalyzer::isDeclared(const std::string &name) const {
    for (auto it = local_scopes.rbegin(); it != local_scopes.rend(); ++it) {
        if (it->count(name) != 0U) return true;
    }
    return globals.count(name) != 0U;
}

bool SemanticAnalyzer::lookupVariable(const std::string &name, VariableInfo &info,
                                      bool &is_local) const {
    for (auto it = local_scopes.rbegin(); it != local_scopes.rend(); ++it) {
        const auto found = it->find(name);
        if (found != it->end()) {
            info = found->second;
            is_local = true;
            return true;
        }
    }
    const auto g = global_symbols.find(name);
    if (g != global_symbols.end()) {
        info.type = g->second.type;
        info.composite_name = g->second.composite_name;
        info.is_array = g->second.is_array;
        info.resolved_symbol = g->second.resolved_symbol;
        is_local = false;
        return true;
    }
    const auto scalar = global_types.find(name);
    if (scalar != global_types.end()) {
        info.type = scalar->second;
        info.composite_name.clear();
        info.is_array = false;
        info.resolved_symbol = name;
        is_local = false;
        return true;
    }
    const auto array = global_array_types.find(name);
    if (array != global_array_types.end()) {
        info.type = array->second;
        info.composite_name.clear();
        info.is_array = true;
        info.resolved_symbol = name;
        is_local = false;
        return true;
    }
    return false;
}

bool SemanticAnalyzer::lookupType(const std::string &name, ShortType &type, bool &is_array) const {
    VariableInfo info;
    bool is_local = false;
    if (!lookupVariable(name, info, is_local))
        return false;
    type = info.type;
    is_array = info.is_array;
    return true;
}

const AST_COMPOSITE_TYPE_DECLARATION *
SemanticAnalyzer::lookupComposite(const std::string &name) const {
    const auto local = composite_types.find(name);
    if (local != composite_types.end())
        return &local->second;
    const auto canonical = composite_types_by_canonical.find(name);
    if (canonical != composite_types_by_canonical.end())
        return &canonical->second;
    return nullptr;
}

std::string SemanticAnalyzer::resolveCompositeName(const std::string &name) const {
    const auto *decl = lookupComposite(name);
    return decl == nullptr ? std::string() : decl->mangled_name;
}

std::string SemanticAnalyzer::describeType(const ResolvedType &type) const {
    if (type.kind == ShortType::Composite) {
        if (const auto *decl = lookupComposite(type.composite_name))
            return decl->name;
        return type.composite_name.empty() ? "composite" : type.composite_name;
    }
    return shortTypeName(type.kind);
}

void SemanticAnalyzer::validateCompositeDeclaration(const void *node,
                                                    const AST_COMPOSITE_TYPE_DECLARATION &decl) {
    std::string type_diagnostic;
    shorthand::types::TypeDescriptor descriptor;
    switch (decl.kind) {
    case CompositeTypeKind::Record: {
        std::vector<shorthand::types::Field> fields;
        for (const auto &field : decl.fields) {
            if (!isExecutableScalarType(field.type)) {
                diagnostics.errorAtNode(
                    node, diag::SemanticInvalidType,
                    "record `" + decl.name + "` field `" + field.name +
                        "` must have a scalar type (bool, int, float/double, or string)");
                return;
            }
            fields.push_back(shorthand::types::Field{field.name, productionTypeKind(field.type)});
        }
        descriptor = shorthand::types::TypeDescriptor::record(decl.name, std::move(fields));
        break;
    }
    case CompositeTypeKind::Enum:
        descriptor = shorthand::types::TypeDescriptor::enumeration(decl.name, decl.variants);
        break;
    case CompositeTypeKind::Option:
        if (!isExecutableScalarType(decl.payload_type)) {
            diagnostics.errorAtNode(node, diag::SemanticInvalidType,
                                    "option `" + decl.name + "` payload must have a scalar type");
            return;
        }
        descriptor =
            shorthand::types::TypeDescriptor::option(productionTypeKind(decl.payload_type));
        break;
    case CompositeTypeKind::Result:
        if (!isExecutableScalarType(decl.payload_type) ||
            !isExecutableScalarType(decl.error_type)) {
            diagnostics.errorAtNode(node, diag::SemanticInvalidType,
                                    "result `" + decl.name +
                                        "` ok and error payloads must have scalar types");
            return;
        }
        descriptor = shorthand::types::TypeDescriptor::result(productionTypeKind(decl.payload_type),
                                                              productionTypeKind(decl.error_type));
        break;
    case CompositeTypeKind::Slice:
        if (decl.payload_type != ShortType::Int && decl.payload_type != ShortType::Float) {
            diagnostics.errorAtNode(
                node, diag::SemanticUnsupportedExecutableType,
                "slice `" + decl.name +
                    "` element type must be numeric (int/int32 or float/double/float64)");
            return;
        }
        descriptor = shorthand::types::TypeDescriptor::slice(productionTypeKind(decl.payload_type));
        break;
    }
    if (!descriptor.validate(type_diagnostic)) {
        diagnostics.errorAtNode(node, diag::SemanticInvalidType, type_diagnostic);
    }
}

SemanticAnalyzer::ResolvedType
SemanticAnalyzer::expressionResolvedType(AST_EXPRESSION_RULE *expression) {
    if (expression == nullptr)
        return ResolvedType{ShortType::Void, "", false};
    if (dynamic_cast<AST_LITERAL *>(expression) != nullptr)
        return ResolvedType{ShortType::Int, "", false};
    if (dynamic_cast<AST_BOOL_LITERAL *>(expression) != nullptr)
        return ResolvedType{ShortType::Boolean, "", false};
    if (dynamic_cast<AST_FLOAT_LITERAL *>(expression) != nullptr)
        return ResolvedType{ShortType::Float, "", false};
    if (dynamic_cast<AST_STRING_LITERAL *>(expression) != nullptr)
        return ResolvedType{ShortType::String, "", false};

    if (auto *variable = dynamic_cast<AST_SIMPLE_VARIABLE *>(expression)) {
        VariableInfo info;
        bool is_local = false;
        if (!lookupVariable(variable->variable_name, info, is_local)) {
            diagnostics.errorAtNode(variable, diag::SemanticUndeclaredVariable,
                                    "undeclared variable: " + variable->variable_name);
            return ResolvedType{ShortType::Void, "", false};
        }
        if (info.is_array) {
            diagnostics.errorAtNode(variable, diag::SemanticTypeMismatch,
                                    "fixed array `" + variable->variable_name +
                                    "` requires an index before use as a scalar value");
            return ResolvedType{ShortType::Void, "", false};
        }
        variable->resolved_symbol = is_local ? variable->variable_name : info.resolved_symbol;
        return ResolvedType{info.type, info.composite_name, false};
    }

    if (auto *array = dynamic_cast<AST_ARRAY_VARIABLE *>(expression)) {
        if (!array->qualifier.empty()) {
            const auto alias_it = alias_to_module.find(array->qualifier);
            if (alias_it == alias_to_module.end()) {
                diagnostics.errorAtNode(array, diag::SemanticUndeclaredVariable,
                                        "undeclared module alias: " + array->qualifier);
                return ResolvedType{ShortType::Void, "", false};
            }
            const auto mod_it = module_exports.find(alias_it->second);
            if (mod_it == module_exports.end()) {
                diagnostics.errorAtNode(array, diag::SemanticUndeclaredVariable,
                                        "unresolved module for alias: " + array->qualifier);
                return ResolvedType{ShortType::Void, "", false};
            }
            const auto glob_it = mod_it->second.globals.find(array->array_name);
            if (glob_it == mod_it->second.globals.end()) {
                diagnostics.errorAtNode(array, diag::SemanticUndeclaredVariable,
                                        "undeclared array `" + array->qualifier + "." +
                                            array->array_name + "`");
                return ResolvedType{ShortType::Void, "", false};
            }
            if (!glob_it->second.is_array) {
                diagnostics.errorAtNode(array, diag::SemanticTypeMismatch,
                                        "scalar `" + array->qualifier + "." + array->array_name +
                                            "` cannot be indexed");
                return ResolvedType{ShortType::Void, "", false};
            }
            array->resolved_symbol = glob_it->second.resolved_symbol;
            const ShortType index_type = expressionType(array->index);
            if (index_type != ShortType::Int) {
                diagnostics.errorAtNode(array->index, diag::SemanticTypeMismatch,
                                        "array index must have type int");
            }
            return ResolvedType{glob_it->second.type, "", false};
        }

        VariableInfo info;
        bool is_local = false;
        if (!lookupVariable(array->array_name, info, is_local)) {
            auto tensor = tensors.find(array->array_name);
            if (tensor != tensors.end()) {
                const auto &d = tensor->second;
                const auto elem_type = shorthand::ai::parseElementType(d.element_type);
                const bool has_valid_shape =
                    (!d.dynamic && d.total_elements > 0 && d.total_elements <= 16777216) ||
                    !d.dynamic_dims.empty();
                if (!isSupportedTensorElementType(elem_type) || !has_valid_shape) {
                    diagnostics.errorAtNode(
                        array, diag::SemanticUnsupportedExecutableType,
                        "tensor indexing requires a supported tensor element type and valid shape "
                        "(at most 16777216 elements)");
                    return ResolvedType{ShortType::Void, "", false};
                }
                const auto &idx_list = array->indices;
                if (idx_list.empty()) {
                    diagnostics.errorAtNode(array, diag::SemanticTypeMismatch,
                                            "tensor index list cannot be empty");
                    return ResolvedType{ShortType::Void, "", false};
                }
                if (idx_list.size() > 1 && static_cast<int>(idx_list.size()) != d.rank) {
                    diagnostics.errorAtNode(
                        array, diag::SemanticTypeMismatch,
                        "multi-dimensional tensor index rank " + std::to_string(idx_list.size()) +
                            " does not match tensor rank " + std::to_string(d.rank));
                    return ResolvedType{ShortType::Void, "", false};
                }
                array->tensor_element = true;
                array->tensor_element_type = d.element_type;
                tensor_nodes.at(array->array_name)->data.accessed = true;
                for (auto *idx_expr : idx_list) {
                    if (expressionType(idx_expr) != ShortType::Int)
                        diagnostics.errorAtNode(idx_expr, diag::SemanticTypeMismatch,
                                                "tensor index must have type int");
                }
                return ResolvedType{tensorElementScalarType(elem_type), "", false};
            }
            diagnostics.errorAtNode(array, diag::SemanticUndeclaredVariable,
                                    "undeclared array: " + array->array_name);
            return ResolvedType{ShortType::Void, "", false};
        }
        if (info.type == ShortType::Composite && !info.is_array) {
            const auto *comp = lookupComposite(info.composite_name);
            if (comp != nullptr && comp->kind == CompositeTypeKind::Slice) {
                array->slice_element = true;
                array->slice_element_type = comp->payload_type;
                array->resolved_symbol = is_local ? array->array_name : info.resolved_symbol;
                if (expressionType(array->index) != ShortType::Int) {
                    diagnostics.errorAtNode(array->index, diag::SemanticTypeMismatch,
                                            "slice index must have type int");
                }
                return ResolvedType{comp->payload_type, "", false};
            }
        }
        if (!info.is_array) {
            diagnostics.errorAtNode(array, diag::SemanticTypeMismatch,
                                    "scalar `" + array->array_name + "` cannot be indexed");
            return ResolvedType{ShortType::Void, "", false};
        }
        if (array->indices.size() != 1U) {
            diagnostics.errorAtNode(array, diag::SemanticTypeMismatch,
                                    "fixed array `" + array->array_name +
                                        "` requires exactly one index");
            return ResolvedType{ShortType::Void, "", false};
        }
        array->resolved_symbol = is_local ? array->array_name : info.resolved_symbol;
        const ShortType index_type = expressionType(array->index);
        if (index_type != ShortType::Int) {
            diagnostics.errorAtNode(array->index, diag::SemanticTypeMismatch,
                                    "array index must have type int");
        }
        return ResolvedType{info.type, "", false};
    }

    if (auto *member = dynamic_cast<AST_MEMBER_VARIABLE *>(expression)) {
        // 1. Alias-qualified module global variable: alias.sym
        const auto alias_it = alias_to_module.find(member->base_name);
        if (alias_it != alias_to_module.end()) {
            const auto mod_it = module_exports.find(alias_it->second);
            if (mod_it != module_exports.end()) {
                const auto glob_it = mod_it->second.globals.find(member->member_name);
                if (glob_it == mod_it->second.globals.end()) {
                    diagnostics.errorAtNode(member, diag::SemanticUndeclaredVariable,
                                            "undeclared module symbol: " + member->base_name + "." +
                                                member->member_name);
                    return ResolvedType{ShortType::Void, "", false};
                }
                if (glob_it->second.is_array) {
                    diagnostics.errorAtNode(member, diag::SemanticTypeMismatch,
                                            "fixed array `" + member->base_name + "." +
                                                member->member_name +
                                                "` requires an index before use as a scalar value");
                    return ResolvedType{ShortType::Void, "", false};
                }
                member->resolved_kind = AST_MEMBER_VARIABLE::ResolvedKind::ModuleGlobal;
                member->resolved_symbol = glob_it->second.resolved_symbol;
                member->resolved_composite_name = glob_it->second.composite_name;
                member->field_type = glob_it->second.type;
                return ResolvedType{glob_it->second.type, glob_it->second.composite_name, false};
            }
        }

        // 2. Field/tag/payload projection on a composite variable: var.field
        VariableInfo info;
        bool is_local = false;
        if (lookupVariable(member->base_name, info, is_local)) {
            if (info.is_array || info.type != ShortType::Composite) {
                diagnostics.errorAtNode(member, diag::SemanticTypeMismatch,
                                        "member access `" + member->base_name + "." +
                                            member->member_name +
                                            "` requires a composite variable");
                return ResolvedType{ShortType::Void, "", false};
            }
            const auto *comp = lookupComposite(info.composite_name);
            if (comp == nullptr) {
                diagnostics.errorAtNode(member, diag::SemanticInvalidType,
                                        "unknown composite type for variable `" +
                                            member->base_name + "`");
                return ResolvedType{ShortType::Void, "", false};
            }
            member->resolved_kind = AST_MEMBER_VARIABLE::ResolvedKind::FieldProject;
            member->resolved_base_symbol = is_local ? member->base_name : info.resolved_symbol;
            member->resolved_composite_name = comp->mangled_name;
            switch (comp->kind) {
            case CompositeTypeKind::Record:
                for (std::size_t i = 0; i < comp->fields.size(); ++i) {
                    if (comp->fields[i].name == member->member_name) {
                        member->field_index = static_cast<int>(i);
                        member->field_type = comp->fields[i].type;
                        return ResolvedType{comp->fields[i].type, "", false};
                    }
                }
                diagnostics.errorAtNode(member, diag::SemanticInvalidType,
                                        "record `" + comp->name + "` has no field `" +
                                            member->member_name + "`");
                return ResolvedType{ShortType::Void, "", false};
            case CompositeTypeKind::Enum:
                if (member->member_name == "tag") {
                    member->field_index = 0;
                    member->field_type = ShortType::Int;
                    return ResolvedType{ShortType::Int, "", false};
                }
                diagnostics.errorAtNode(member, diag::SemanticInvalidType,
                                        "enum `" + comp->name +
                                            "` only supports `.tag` projection");
                return ResolvedType{ShortType::Void, "", false};
            case CompositeTypeKind::Option:
                if (member->member_name == "tag") {
                    member->field_index = 0;
                    member->field_type = ShortType::Int;
                    return ResolvedType{ShortType::Int, "", false};
                }
                if (member->member_name == "value") {
                    member->field_index = 1;
                    member->field_type = comp->payload_type;
                    return ResolvedType{comp->payload_type, "", false};
                }
                diagnostics.errorAtNode(member, diag::SemanticInvalidType,
                                        "option `" + comp->name +
                                            "` only supports `.tag` and `.value` projections");
                return ResolvedType{ShortType::Void, "", false};
            case CompositeTypeKind::Result:
                if (member->member_name == "tag") {
                    member->field_index = 0;
                    member->field_type = ShortType::Int;
                    return ResolvedType{ShortType::Int, "", false};
                }
                if (member->member_name == "ok") {
                    member->field_index = 1;
                    member->field_type = comp->payload_type;
                    return ResolvedType{comp->payload_type, "", false};
                }
                if (member->member_name == "error") {
                    member->field_index = 2;
                    member->field_type = comp->error_type;
                    return ResolvedType{comp->error_type, "", false};
                }
                diagnostics.errorAtNode(
                    member, diag::SemanticInvalidType,
                    "result `" + comp->name +
                        "` only supports `.tag`, `.ok`, and `.error` projections");
                return ResolvedType{ShortType::Void, "", false};
            case CompositeTypeKind::Slice:
                if (member->member_name == "length") {
                    member->field_index = 1;
                    member->field_type = ShortType::Int;
                    return ResolvedType{ShortType::Int, "", false};
                }
                diagnostics.errorAtNode(member, diag::SemanticInvalidType,
                                        "slice `" + comp->name +
                                            "` only supports `.length` projection");
                return ResolvedType{ShortType::Void, "", false};
            }
        }

        // 3. Enum variant or Option.none constructor: Type.variant / Type.none
        if (const auto *comp = lookupComposite(member->base_name)) {
            if (comp->kind == CompositeTypeKind::Enum) {
                for (std::size_t i = 0; i < comp->variants.size(); ++i) {
                    if (comp->variants[i] == member->member_name) {
                        member->resolved_kind = AST_MEMBER_VARIABLE::ResolvedKind::EnumVariant;
                        member->resolved_composite_name = comp->mangled_name;
                        member->field_index = static_cast<int>(i);
                        member->field_type = ShortType::Int;
                        return ResolvedType{ShortType::Composite, comp->mangled_name, false};
                    }
                }
                diagnostics.errorAtNode(member, diag::SemanticInvalidType,
                                        "enum `" + comp->name + "` has no variant `" +
                                            member->member_name + "`");
                return ResolvedType{ShortType::Void, "", false};
            }
            if (comp->kind == CompositeTypeKind::Option && member->member_name == "none") {
                member->resolved_kind = AST_MEMBER_VARIABLE::ResolvedKind::OptionNone;
                member->resolved_composite_name = comp->mangled_name;
                member->field_index = 0;
                return ResolvedType{ShortType::Composite, comp->mangled_name, false};
            }
            diagnostics.errorAtNode(member, diag::SemanticInvalidType,
                                    "invalid static member `" + member->base_name + "." +
                                        member->member_name + "`");
            return ResolvedType{ShortType::Void, "", false};
        }

        diagnostics.errorAtNode(member, diag::SemanticUndeclaredVariable,
                                "undeclared identifier in member expression: " + member->base_name);
        return ResolvedType{ShortType::Void, "", false};
    }

    if (auto *unary = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expression)) {
        const ResolvedType operand = expressionResolvedType(unary->expression);
        if (unary->op == AST_UNARY_EXPRESSION_RULE::UMINUS) {
            if (operand.kind != ShortType::Int && operand.kind != ShortType::Float) {
                diagnostics.errorAtNode(unary, diag::SemanticInvalidOperator,
                                        "unary minus requires int or float operand");
                return ResolvedType{ShortType::Void, "", false};
            }
            return operand;
        }
        if (unary->op == AST_UNARY_EXPRESSION_RULE::NOT) {
            if (operand.kind != ShortType::Boolean && operand.kind != ShortType::Int) {
                diagnostics.errorAtNode(unary, diag::SemanticInvalidOperator,
                                        "unary logical negation requires bool or int operand");
                return ResolvedType{ShortType::Void, "", false};
            }
            return ResolvedType{ShortType::Boolean, "", false};
        }
        if (unary->op == AST_UNARY_EXPRESSION_RULE::TO_INT) {
            if (operand.kind != ShortType::Int && operand.kind != ShortType::Float &&
                operand.kind != ShortType::Boolean) {
                diagnostics.errorAtNode(
                    unary, diag::SemanticInvalidConversion,
                    "checked int() conversion requires int, float, or bool operand");
                return ResolvedType{ShortType::Void, "", false};
            }
            return ResolvedType{ShortType::Int, "", false};
        }
        if (unary->op == AST_UNARY_EXPRESSION_RULE::TO_FLOAT) {
            if (operand.kind != ShortType::Int && operand.kind != ShortType::Float &&
                operand.kind != ShortType::Boolean) {
                diagnostics.errorAtNode(
                    unary, diag::SemanticInvalidConversion,
                    "checked float() conversion requires int, float, or bool operand");
                return ResolvedType{ShortType::Void, "", false};
            }
            return ResolvedType{ShortType::Float, "", false};
        }
        diagnostics.errorAtNode(unary, diag::SemanticInvalidOperator, "unknown unary operator");
        return ResolvedType{ShortType::Void, "", false};
    }

    if (auto *binary = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expression)) {
        const ResolvedType left = expressionResolvedType(binary->left);
        const ResolvedType right = expressionResolvedType(binary->right);
        if (left.kind == ShortType::Void || right.kind == ShortType::Void) {
            diagnostics.errorAtNode(binary, diag::SemanticVoidValueUsed,
                                    "binary operator requires value operands and cannot consume void");
            return ResolvedType{ShortType::Void, "", false};
        }
        if (left.kind == ShortType::Composite || right.kind == ShortType::Composite) {
            diagnostics.errorAtNode(binary, diag::SemanticInvalidOperator,
                                    "composite values do not support binary operators directly; "
                                    "project scalar fields instead");
            return ResolvedType{ShortType::Void, "", false};
        }
        const int op = binary->op;
        const bool arithmetic = op == AST_BINARY_EXPRESSION_RULE::PLUS ||
                                op == AST_BINARY_EXPRESSION_RULE::MINUS ||
                                op == AST_BINARY_EXPRESSION_RULE::MULTIPLY ||
                                op == AST_BINARY_EXPRESSION_RULE::DIVIDE ||
                                op == AST_BINARY_EXPRESSION_RULE::MODULO;
        const bool equality = op == AST_BINARY_EXPRESSION_RULE::EQUAL ||
                              op == AST_BINARY_EXPRESSION_RULE::NOT_EQUAL;
        const bool ordering = op == AST_BINARY_EXPRESSION_RULE::LESS ||
                              op == AST_BINARY_EXPRESSION_RULE::GREATER ||
                              op == AST_BINARY_EXPRESSION_RULE::LESS_OR_EQUAL ||
                              op == AST_BINARY_EXPRESSION_RULE::GREATER_OR_EQUAL;
        const bool logical = op == AST_BINARY_EXPRESSION_RULE::OR ||
                             op == AST_BINARY_EXPRESSION_RULE::AND;
        if (left != right) {
            diagnostics.errorAtNode(
                binary, diag::SemanticTypeMismatch,
                std::string("operator operands must have the same type; left=") +
                    describeType(left) + " right=" + describeType(right));
            return ResolvedType{ShortType::Void, "", false};
        }
        if (arithmetic) {
            if (left.kind != ShortType::Int && left.kind != ShortType::Float) {
                diagnostics.errorAtNode(binary, diag::SemanticInvalidOperator,
                                        "arithmetic operators require int or float operands");
                return ResolvedType{ShortType::Void, "", false};
            }
            if (op == AST_BINARY_EXPRESSION_RULE::MODULO && left.kind != ShortType::Int) {
                diagnostics.errorAtNode(binary, diag::SemanticInvalidOperator,
                                        "modulo requires int operands");
                return ResolvedType{ShortType::Void, "", false};
            }
            return left;
        }
        if (equality)
            return ResolvedType{ShortType::Boolean, "", false};
        if (ordering) {
            if (left.kind != ShortType::Int && left.kind != ShortType::Float) {
                diagnostics.errorAtNode(binary, diag::SemanticInvalidOperator,
                                        "ordering operators require int or float operands");
                return ResolvedType{ShortType::Void, "", false};
            }
            return ResolvedType{ShortType::Boolean, "", false};
        }
        if (logical) {
            if (left.kind != ShortType::Boolean && left.kind != ShortType::Int) {
                diagnostics.errorAtNode(binary, diag::SemanticInvalidOperator,
                                        "logical operators require bool or int operands");
                return ResolvedType{ShortType::Void, "", false};
            }
            return ResolvedType{ShortType::Boolean, "", false};
        }
        diagnostics.errorAtNode(binary, diag::SemanticInvalidOperator,
                                "unknown expression operator");
        return ResolvedType{ShortType::Void, "", false};
    }

    if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(expression)) {
        const std::string &fn = call->function_name;
        if (fn.rfind("std.math.", 0) == 0) {
            const std::string op = fn.substr(9);
            if (op == "sqrt" || op == "exp" || op == "log" || op == "sin" || op == "cos") {
                if (call->arguments.size() != 1U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 1 argument, got " +
                                                std::to_string(call->arguments.size()));
                    return ResolvedType{ShortType::Void, "", false};
                }
                const ShortType t = expressionType(call->arguments[0]);
                if (t != ShortType::Float) {
                    diagnostics.errorAtNode(call->arguments[0], diag::SemanticTypeMismatch,
                                            fn + " expects float argument");
                    return ResolvedType{ShortType::Void, "", false};
                }
                return ResolvedType{ShortType::Float, "", false};
            }
            if (op == "abs") {
                if (call->arguments.size() != 1U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 1 argument, got " +
                                                std::to_string(call->arguments.size()));
                    return ResolvedType{ShortType::Void, "", false};
                }
                const ShortType t = expressionType(call->arguments[0]);
                if (t != ShortType::Float && t != ShortType::Int) {
                    diagnostics.errorAtNode(call->arguments[0], diag::SemanticTypeMismatch,
                                            fn + " expects int or float argument");
                    return ResolvedType{ShortType::Void, "", false};
                }
                return ResolvedType{t, "", false};
            }
            if (op == "min" || op == "max") {
                if (call->arguments.size() != 2U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 2 arguments, got " +
                                                std::to_string(call->arguments.size()));
                    return ResolvedType{ShortType::Void, "", false};
                }
                const ShortType a = expressionType(call->arguments[0]);
                const ShortType b = expressionType(call->arguments[1]);
                if ((a != ShortType::Float && a != ShortType::Int) || a != b) {
                    diagnostics.errorAtNode(
                        call, diag::SemanticTypeMismatch,
                        fn + " requires two operands of the same numeric type (int or float)");
                    return ResolvedType{ShortType::Void, "", false};
                }
                return ResolvedType{a, "", false};
            }
            diagnostics.errorAtNode(call, diag::SemanticUndefinedFunction,
                                    "unknown std.math function: " + fn);
            return ResolvedType{ShortType::Void, "", false};
        }
        if (fn.rfind("std.str.", 0) == 0) {
            const std::string op = fn.substr(8);
            if (op == "length") {
                if (call->arguments.size() != 1U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 1 argument, got " +
                                                std::to_string(call->arguments.size()));
                    return ResolvedType{ShortType::Void, "", false};
                }
                if (expressionType(call->arguments[0]) != ShortType::String) {
                    diagnostics.errorAtNode(call->arguments[0], diag::SemanticTypeMismatch,
                                            fn + " expects string argument");
                    return ResolvedType{ShortType::Void, "", false};
                }
                return ResolvedType{ShortType::Int, "", false};
            }
            if (op == "slice") {
                if (call->arguments.size() != 3U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 3 arguments, got " +
                                                std::to_string(call->arguments.size()));
                    return ResolvedType{ShortType::Void, "", false};
                }
                const ShortType s = expressionType(call->arguments[0]);
                const ShortType start = expressionType(call->arguments[1]);
                const ShortType len = expressionType(call->arguments[2]);
                if (s != ShortType::String || start != ShortType::Int || len != ShortType::Int) {
                    diagnostics.errorAtNode(call, diag::SemanticTypeMismatch,
                                            fn + " expects (string, int, int)");
                    return ResolvedType{ShortType::Void, "", false};
                }
                return ResolvedType{ShortType::String, "", false};
            }
            if (op == "concat") {
                if (call->arguments.size() != 2U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 2 arguments, got " +
                                                std::to_string(call->arguments.size()));
                    return ResolvedType{ShortType::Void, "", false};
                }
                const ShortType a = expressionType(call->arguments[0]);
                const ShortType b = expressionType(call->arguments[1]);
                if (a != ShortType::String || b != ShortType::String) {
                    diagnostics.errorAtNode(call, diag::SemanticTypeMismatch,
                                            fn + " expects (string, string)");
                    return ResolvedType{ShortType::Void, "", false};
                }
                return ResolvedType{ShortType::String, "", false};
            }
            if (op == "from_utf8" || op == "create") {
                if (call->arguments.size() != 1U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 1 argument, got " +
                                                std::to_string(call->arguments.size()));
                    return ResolvedType{ShortType::Void, "", false};
                }
                if (expressionType(call->arguments[0]) != ShortType::String) {
                    diagnostics.errorAtNode(call->arguments[0], diag::SemanticTypeMismatch,
                                            fn + " expects string argument");
                    return ResolvedType{ShortType::Void, "", false};
                }
                return ResolvedType{ShortType::String, "", false};
            }
            diagnostics.errorAtNode(call, diag::SemanticUndefinedFunction,
                                    "unknown std.str function: " + fn);
            return ResolvedType{ShortType::Void, "", false};
        }
        if (fn.rfind("std.tensor.", 0) == 0) {
            const std::string op = fn.substr(11);
            auto requireTensorArg = [&](AST_EXPRESSION_RULE *arg) -> const TensorDeclarationData * {
                auto *var = dynamic_cast<AST_SIMPLE_VARIABLE *>(arg);
                if (!var || tensors.find(var->variable_name) == tensors.end()) {
                    diagnostics.errorAtNode(arg, diag::SemanticTypeMismatch,
                                            fn + " requires declared tensor identifier arguments");
                    return nullptr;
                }
                tensor_nodes.at(var->variable_name)->data.accessed = true;
                return &tensors.at(var->variable_name);
            };
            if (op == "add" || op == "sub" || op == "mul") {
                if (call->arguments.size() != 3U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 3 tensor arguments (a, b, out)");
                    return ResolvedType{ShortType::Void, "", false};
                }
                const auto *a = requireTensorArg(call->arguments[0]);
                const auto *b = requireTensorArg(call->arguments[1]);
                const auto *out = requireTensorArg(call->arguments[2]);
                if (a && b && out) {
                    const auto ta = shorthand::ai::parseElementType(a->element_type);
                    const auto tb = shorthand::ai::parseElementType(b->element_type);
                    const auto to = shorthand::ai::parseElementType(out->element_type);
                    if (!isSupportedTensorElementType(ta) || ta != tb || ta != to) {
                        diagnostics.errorAtNode(
                            call, diag::SemanticTypeMismatch,
                            fn + " requires matching supported tensor element types");
                    } else if (!a->dynamic && !b->dynamic && !out->dynamic) {
                        const auto sa = shorthand::ai::parseShapeCsv(a->shape_csv);
                        const auto sb = shorthand::ai::parseShapeCsv(b->shape_csv);
                        const auto so = shorthand::ai::parseShapeCsv(out->shape_csv);
                        if (sa != sb || sa != so) {
                            diagnostics.errorAtNode(call, diag::AITensorInvalidShape,
                                                    fn + " requires matching tensor shapes");
                        }
                    }
                }
                return ResolvedType{ShortType::Void, "", false};
            }
            if (op == "scale") {
                if (call->arguments.size() != 3U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 3 arguments (in, scalar, out)");
                    return ResolvedType{ShortType::Void, "", false};
                }
                const auto *a = requireTensorArg(call->arguments[0]);
                const ShortType st = expressionType(call->arguments[1]);
                const auto *out = requireTensorArg(call->arguments[2]);
                if (a && out) {
                    const auto ta = shorthand::ai::parseElementType(a->element_type);
                    const auto to = shorthand::ai::parseElementType(out->element_type);
                    if (!isSupportedTensorElementType(ta) || ta != to ||
                        st != tensorElementScalarType(ta)) {
                        diagnostics.errorAtNode(
                            call, diag::SemanticTypeMismatch,
                            fn + " requires matching tensor element types and scalar type");
                    } else if (!a->dynamic && !out->dynamic &&
                               shorthand::ai::parseShapeCsv(a->shape_csv) !=
                                   shorthand::ai::parseShapeCsv(out->shape_csv)) {
                        diagnostics.errorAtNode(
                            call, diag::AITensorInvalidShape,
                            fn + " requires matching input and output tensor shapes");
                    }
                }
                return ResolvedType{ShortType::Void, "", false};
            }
            if (op == "matmul") {
                if (call->arguments.size() != 3U) {
                    diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                            fn + " expects 3 tensor arguments (a, b, out)");
                    return ResolvedType{ShortType::Void, "", false};
                }
                const auto *a = requireTensorArg(call->arguments[0]);
                const auto *b = requireTensorArg(call->arguments[1]);
                const auto *out = requireTensorArg(call->arguments[2]);
                if (a && b && out) {
                    const auto ta = shorthand::ai::parseElementType(a->element_type);
                    const auto tb = shorthand::ai::parseElementType(b->element_type);
                    const auto to = shorthand::ai::parseElementType(out->element_type);
                    if (!isSupportedTensorElementType(ta) || ta != tb || ta != to) {
                        diagnostics.errorAtNode(
                            call, diag::SemanticTypeMismatch,
                            fn + " requires matching supported tensor element types");
                    } else if (a->rank != 2 || b->rank != 2 || out->rank != 2) {
                        diagnostics.errorAtNode(call, diag::AITensorInvalidShape,
                                                fn + " requires rank-2 tensors");
                    } else if (!a->dynamic && !b->dynamic && !out->dynamic) {
                        const auto sa = shorthand::ai::parseShapeCsv(a->shape_csv);
                        const auto sb = shorthand::ai::parseShapeCsv(b->shape_csv);
                        const auto so = shorthand::ai::parseShapeCsv(out->shape_csv);
                        if (sa.size() != 2 || sb.size() != 2 || so.size() != 2 || sa[1] != sb[0] ||
                            so[0] != sa[0] || so[1] != sb[1]) {
                            diagnostics.errorAtNode(
                                call, diag::AITensorInvalidShape,
                                fn + " requires compatible 2D shapes (M,K) x (K,N) -> (M,N)");
                        }
                    }
                }
                return ResolvedType{ShortType::Void, "", false};
            }
            diagnostics.errorAtNode(call, diag::SemanticUndefinedFunction,
                                    "unknown std.tensor function: " + fn);
            return ResolvedType{ShortType::Void, "", false};
        }
        if (function_signatures.count(call->function_name) == 0U &&
            function_arity.count(call->function_name) == 0U) {
            if (const auto *comp = lookupComposite(call->function_name)) {
                if (comp->kind == CompositeTypeKind::Record) {
                    call->resolved_kind =
                        AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::RecordConstruct;
                    call->resolved_composite_name = comp->mangled_name;
                    if (call->arguments.size() != comp->fields.size()) {
                        diagnostics.errorAtNode(call, diag::SemanticFunctionArityMismatch,
                                                "record `" + comp->name + "` expects " +
                                                    std::to_string(comp->fields.size()) +
                                                    " field value(s), got " +
                                                    std::to_string(call->arguments.size()));
                    } else {
                        for (std::size_t i = 0; i < call->arguments.size(); ++i) {
                            const ResolvedType actual = expressionResolvedType(call->arguments[i]);
                            const ResolvedType expected{comp->fields[i].type, "", false};
                            if (actual != expected) {
                                diagnostics.errorAtNode(
                                    call->arguments[i], diag::SemanticTypeMismatch,
                                    "record `" + comp->name + "` field `" + comp->fields[i].name +
                                        "` expects " + describeType(expected) + " but received " +
                                        describeType(actual));
                            }
                        }
                    }
                    return ResolvedType{ShortType::Composite, comp->mangled_name, false};
                }
                if (comp->kind == CompositeTypeKind::Slice) {
                    call->resolved_kind =
                        AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::SliceConstruct;
                    call->resolved_composite_name = comp->mangled_name;
                    if (call->arguments.size() != 3U) {
                        diagnostics.errorAtNode(
                            call, diag::SemanticFunctionArityMismatch,
                            "slice `" + comp->name +
                                "` constructor expects 3 arguments (array, offset, length)");
                        return ResolvedType{ShortType::Composite, comp->mangled_name, false};
                    }
                    auto *owner = dynamic_cast<AST_SIMPLE_VARIABLE *>(call->arguments[0]);
                    if (owner == nullptr) {
                        diagnostics.errorAtNode(
                            call->arguments[0], diag::SemanticTypeMismatch,
                            "slice `" + comp->name +
                                "` owner must be a global fixed-size array identifier");
                    } else {
                        VariableInfo info;
                        bool is_local = false;
                        if (!lookupVariable(owner->variable_name, info, is_local) || is_local ||
                            !info.is_array) {
                            diagnostics.errorAtNode(
                                owner, diag::SemanticTypeMismatch,
                                "slice `" + comp->name + "` owner `" + owner->variable_name +
                                    "` must be an unshadowed global fixed-size array");
                        } else if (info.type != comp->payload_type) {
                            diagnostics.errorAtNode(owner, diag::SemanticTypeMismatch,
                                                    "slice `" + comp->name +
                                                        "` element type does not match array `" +
                                                        owner->variable_name + "`");
                        } else {
                            owner->resolved_symbol = info.resolved_symbol;
                            call->slice_owner_symbol = info.resolved_symbol;
                        }
                    }
                    if (expressionType(call->arguments[1]) != ShortType::Int) {
                        diagnostics.errorAtNode(call->arguments[1], diag::SemanticTypeMismatch,
                                                "slice offset must have type int");
                    }
                    if (expressionType(call->arguments[2]) != ShortType::Int) {
                        diagnostics.errorAtNode(call->arguments[2], diag::SemanticTypeMismatch,
                                                "slice length must have type int");
                    }
                    return ResolvedType{ShortType::Composite, comp->mangled_name, false};
                }
            }
        }
        validateCallTypes(call, call->function_name, call->arguments);
        const auto sig_it = function_signatures.find(call->function_name);
        if (sig_it != function_signatures.end()) {
            call->resolved_kind = AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::FunctionCall;
            call->resolved_symbol = sig_it->second.resolved_symbol;
            return ResolvedType{sig_it->second.return_type, sig_it->second.return_composite_name,
                                false};
        }
        call->resolved_symbol = call->function_name;
        const auto result = function_return_types.find(call->function_name);
        return ResolvedType{
            result == function_return_types.end() ? ShortType::Void : result->second, "", false};
    }

    if (auto *mcall = dynamic_cast<AST_MEMBER_CALL_EXPRESSION *>(expression)) {
        // 1. Alias-qualified module call: alias.fn(args...)
        const auto alias_it = alias_to_module.find(mcall->qualifier);
        if (alias_it != alias_to_module.end()) {
            const auto mod_it = module_exports.find(alias_it->second);
            if (mod_it != module_exports.end()) {
                const auto fn_it = mod_it->second.functions.find(mcall->member_name);
                if (fn_it == mod_it->second.functions.end()) {
                    diagnostics.errorAtNode(mcall, diag::SemanticUndefinedFunction,
                                            "undefined module function: " + mcall->qualifier + "." +
                                                mcall->member_name);
                    return ResolvedType{ShortType::Void, "", false};
                }
                mcall->resolved_kind = AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ModuleCall;
                mcall->resolved_symbol = fn_it->second.resolved_symbol;
                validateSignatureCall(mcall, mcall->qualifier + "." + mcall->member_name,
                                      fn_it->second, mcall->arguments, true);
                return ResolvedType{fn_it->second.return_type, fn_it->second.return_composite_name,
                                    false};
            }
        }

        // 2. Composite static constructors: Option.some(v), Result.ok(v), Result.error(e),
        // Slice.view(arr, off, len)
        if (const auto *comp = lookupComposite(mcall->qualifier)) {
            if (comp->kind == CompositeTypeKind::Option && mcall->member_name == "some") {
                mcall->resolved_kind = AST_MEMBER_CALL_EXPRESSION::ResolvedKind::OptionSome;
                mcall->resolved_composite_name = comp->mangled_name;
                if (mcall->arguments.size() != 1U) {
                    diagnostics.errorAtNode(mcall, diag::SemanticFunctionArityMismatch,
                                            "option `" + comp->name + ".some` expects 1 argument");
                } else {
                    const ResolvedType actual = expressionResolvedType(mcall->arguments[0]);
                    const ResolvedType expected{comp->payload_type, "", false};
                    if (actual != expected) {
                        diagnostics.errorAtNode(mcall->arguments[0], diag::SemanticTypeMismatch,
                                                "option `" + comp->name + ".some` expects " +
                                                    describeType(expected) + " but received " +
                                                    describeType(actual));
                    }
                }
                return ResolvedType{ShortType::Composite, comp->mangled_name, false};
            }
            if (comp->kind == CompositeTypeKind::Result &&
                (mcall->member_name == "ok" || mcall->member_name == "error")) {
                const bool is_ok = (mcall->member_name == "ok");
                mcall->resolved_kind = is_ok
                                           ? AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultOk
                                           : AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultError;
                mcall->resolved_composite_name = comp->mangled_name;
                if (mcall->arguments.size() != 1U) {
                    diagnostics.errorAtNode(mcall, diag::SemanticFunctionArityMismatch,
                                            "result `" + comp->name + "." + mcall->member_name +
                                                "` expects 1 argument");
                } else {
                    const ResolvedType actual = expressionResolvedType(mcall->arguments[0]);
                    const ResolvedType expected{is_ok ? comp->payload_type : comp->error_type, "",
                                                false};
                    if (actual != expected) {
                        diagnostics.errorAtNode(mcall->arguments[0], diag::SemanticTypeMismatch,
                                                "result `" + comp->name + "." + mcall->member_name +
                                                    "` expects " + describeType(expected) +
                                                    " but received " + describeType(actual));
                    }
                }
                return ResolvedType{ShortType::Composite, comp->mangled_name, false};
            }
            if (comp->kind == CompositeTypeKind::Slice && mcall->member_name == "view") {
                mcall->resolved_kind = AST_MEMBER_CALL_EXPRESSION::ResolvedKind::SliceView;
                mcall->resolved_composite_name = comp->mangled_name;
                if (mcall->arguments.size() != 3U) {
                    diagnostics.errorAtNode(
                        mcall, diag::SemanticFunctionArityMismatch,
                        "slice `" + comp->name +
                            ".view` expects 3 arguments (array, offset, length)");
                    return ResolvedType{ShortType::Composite, comp->mangled_name, false};
                }
                auto *owner = dynamic_cast<AST_SIMPLE_VARIABLE *>(mcall->arguments[0]);
                if (owner == nullptr) {
                    diagnostics.errorAtNode(
                        mcall->arguments[0], diag::SemanticTypeMismatch,
                        "slice `" + comp->name +
                            ".view` owner must be a global fixed-size array identifier");
                } else {
                    VariableInfo info;
                    bool is_local = false;
                    if (!lookupVariable(owner->variable_name, info, is_local) || is_local ||
                        !info.is_array) {
                        diagnostics.errorAtNode(
                            owner, diag::SemanticTypeMismatch,
                            "slice `" + comp->name + ".view` owner `" + owner->variable_name +
                                "` must be an unshadowed global fixed-size array");
                    } else if (info.type != comp->payload_type) {
                        diagnostics.errorAtNode(owner, diag::SemanticTypeMismatch,
                                                "slice `" + comp->name +
                                                    ".view` element type does not match array `" +
                                                    owner->variable_name + "`");
                    } else {
                        owner->resolved_symbol = info.resolved_symbol;
                        mcall->slice_owner_symbol = info.resolved_symbol;
                    }
                }
                if (expressionType(mcall->arguments[1]) != ShortType::Int) {
                    diagnostics.errorAtNode(mcall->arguments[1], diag::SemanticTypeMismatch,
                                            "slice offset must have type int");
                }
                if (expressionType(mcall->arguments[2]) != ShortType::Int) {
                    diagnostics.errorAtNode(mcall->arguments[2], diag::SemanticTypeMismatch,
                                            "slice length must have type int");
                }
                return ResolvedType{ShortType::Composite, comp->mangled_name, false};
            }
        }

        diagnostics.errorAtNode(mcall, diag::SemanticUndefinedFunction,
                                "undefined qualified call: " + mcall->qualifier + "." +
                                    mcall->member_name);
        return ResolvedType{ShortType::Void, "", false};
    }

    diagnostics.errorAtNode(expression, diag::SemanticInvalidType,
                            "expression has no production type");
    return ResolvedType{ShortType::Void, "", false};
}

ShortType SemanticAnalyzer::expressionType(AST_EXPRESSION_RULE *expression) {
    return expressionResolvedType(expression).kind;
}

bool SemanticAnalyzer::requireConditionType(const void *node, AST_EXPRESSION_RULE *expression) {
    const ShortType type = expressionType(expression);
    if (type == ShortType::Boolean || type == ShortType::Int) return true;
    diagnostics.errorAtNode(node, diag::SemanticInvalidCondition,
                            "condition must have type bool or int");
    return false;
}

bool SemanticAnalyzer::definitelyReturns(AST_STATEMENT_RULE *statement) const {
    if (statement == nullptr) return false;
    if (dynamic_cast<AST_RETURN_STATEMENT *>(statement) != nullptr) return true;
    if (auto *conditional = dynamic_cast<AST_IF_ELSE_STATEMENT *>(statement)) {
        return definitelyReturns(conditional->if_block) && definitelyReturns(conditional->else_block);
    }
    if (auto *block = dynamic_cast<AST_STATEMENTS_BLOCK *>(statement)) {
        const bool has_direct_transfer_target = std::any_of(
            block->statements.begin(), block->statements.end(),
            [](AST_STATEMENT_RULE *child) {
                return dynamic_cast<AST_LABEL_RULE *>(child) != nullptr ||
                       dynamic_cast<AST_GOTO_STATEMENT_RULE *>(child) != nullptr;
            });
        if (has_direct_transfer_target) {
            // A label can make statements after an earlier return reachable. Keep
            // the proof deliberately conservative for blocks with unstructured
            // transfers: their final statement must itself close every path.
            return !block->statements.empty() && definitelyReturns(block->statements.back());
        }
        for (AST_STATEMENT_RULE *child : block->statements) {
            if (definitelyReturns(child)) return true;
        }
    }
    return false;
}

void SemanticAnalyzer::declareInCurrentScope(AST_DATA_DECLARATION_BLOCK *block) {
    if (block == nullptr || local_scopes.empty()) return;
    auto &scope = local_scopes.back();
    for (auto &entry : block->typed_scalars) {
        std::string comp_name;
        if (entry.type == ShortType::Composite) {
            comp_name = resolveCompositeName(entry.composite_type_name);
            entry.resolved_composite_name = comp_name;
        }
        entry.resolved_symbol = entry.name;
        if (!scope.emplace(entry.name, VariableInfo{entry.type, comp_name, false, entry.name})
                 .second) {
            diagnostics.errorAtNode(block, diag::SemanticDuplicateDeclaration,
                                    "duplicate declaration in lexical scope: " + entry.name);
        }
    }
    for (auto &entry : block->typed_arrays) {
        entry.resolved_symbol = entry.name;
        if (!scope.emplace(entry.name, VariableInfo{entry.type, "", true, entry.name}).second) {
            diagnostics.errorAtNode(block, diag::SemanticDuplicateDeclaration,
                                    "duplicate declaration in lexical scope: " + entry.name);
        }
    }
}

void SemanticAnalyzer::validateCall(const void *node, const std::string &name, std::size_t arity) {
    auto signature = function_arity.find(name);
    if (name.empty() || signature == function_arity.end()) {
        diagnostics.errorAtNode(node, diag::SemanticUndefinedFunction,
                                "undefined function: " + name);
        return;
    }
    if (signature->second != arity) {
        diagnostics.errorAtNode(
            node, diag::SemanticFunctionArityMismatch,
            "function " + name + " expects " + std::to_string(signature->second) +
            " argument(s), got " + std::to_string(arity));
    }
    if (!allow_external_function_calls && imported_functions.count(name) != 0U) {
        diagnostics.errorAtNode(
            node, diag::ModuleExternalRunUnsupported,
            "interpreter execution of imported function is disabled by this execution profile: " + name);
    }
}

void SemanticAnalyzer::validateSignatureCall(const void *node, const std::string &display_name,
                                             const FunctionSignature &signature,
                                             const std::vector<AST_EXPRESSION_RULE *> &arguments,
                                             bool is_imported) {
    if (signature.parameter_types.size() != arguments.size()) {
        diagnostics.errorAtNode(node, diag::SemanticFunctionArityMismatch,
                                "function " + display_name + " expects " +
                                    std::to_string(signature.parameter_types.size()) +
                                    " argument(s), got " + std::to_string(arguments.size()));
    }
    if (!allow_external_function_calls && is_imported) {
        diagnostics.errorAtNode(
            node, diag::ModuleExternalRunUnsupported,
            "interpreter execution of imported function is disabled by this execution profile: " +
                display_name);
    }
    if (signature.parameter_types.size() != arguments.size())
        return;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const ResolvedType actual = expressionResolvedType(arguments[i]);
        const std::string expected_comp = i < signature.parameter_composite_names.size()
                                              ? signature.parameter_composite_names[i]
                                              : std::string();
        const ResolvedType expected{signature.parameter_types[i], expected_comp, false};
        if (actual.kind == ShortType::Void) {
            diagnostics.errorAtNode(arguments[i], diag::SemanticVoidValueUsed,
                                    "function " + display_name + " argument " +
                                        std::to_string(i + 1) +
                                        " requires a value but received void");
        } else if (actual != expected) {
            diagnostics.errorAtNode(
                arguments[i], diag::SemanticTypeMismatch,
                "function " + display_name + " argument " + std::to_string(i + 1) + " expects " +
                    describeType(expected) + " but received " + describeType(actual));
        }
    }
}

void SemanticAnalyzer::validateCallTypes(
    const void *node,
    const std::string &name,
    const std::vector<AST_EXPRESSION_RULE *> &arguments) {
    const auto sig_it = function_signatures.find(name);
    if (sig_it != function_signatures.end()) {
        validateSignatureCall(node, name, sig_it->second, arguments,
                              imported_functions.count(name) != 0U);
        return;
    }
    validateCall(node, name, arguments.size());
    const auto expected = function_parameter_types.find(name);
    if (expected == function_parameter_types.end() || expected->second.size() != arguments.size()) return;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const ShortType actual = expressionType(arguments[i]);
        if (actual == ShortType::Void) {
            diagnostics.errorAtNode(
                arguments[i], diag::SemanticVoidValueUsed,
                "function " + name + " argument " + std::to_string(i + 1) +
                " requires a value but received void");
        } else if (actual != expected->second[i]) {
            diagnostics.errorAtNode(
                arguments[i], diag::SemanticTypeMismatch,
                "function " + name + " argument " + std::to_string(i + 1) +
                " expects " + shortTypeName(expected->second[i]) +
                " but received " + shortTypeName(actual));
        }
    }
}

int SemanticAnalyzer::visit(AST_PROGRAM *p) {
    c3eco_declarations.clear();
    c3eco_profile_nodes.clear();
    if (p != nullptr && p->decl_block != nullptr) {
        for (auto &comp : p->decl_block->composite_types) {
            comp.mangled_name = mangleLocalSymbol(comp.name);
            composite_types[comp.name] = comp;
            composite_types_by_canonical[comp.mangled_name] = comp;
        }
        for (auto &entry : p->decl_block->typed_scalars) {
            entry.resolved_symbol = mangleLocalSymbol(entry.name);
            if (entry.type == ShortType::Composite) {
                entry.resolved_composite_name = resolveCompositeName(entry.composite_type_name);
            }
            globals.insert(entry.name);
            global_types[entry.name] = entry.type;
            global_symbols[entry.name] = GlobalSymbol{entry.type, entry.resolved_composite_name,
                                                      false, 0, entry.resolved_symbol};
        }
        for (auto &entry : p->decl_block->typed_arrays) {
            entry.resolved_symbol = mangleLocalSymbol(entry.name);
            globals.insert(entry.name);
            global_array_types[entry.name] = entry.type;
            global_symbols[entry.name] =
                GlobalSymbol{entry.type, "", true, entry.size, entry.resolved_symbol};
        }
    }
    if (p->decl_block) p->decl_block->accept(*this);
    if (p->functions) p->functions->accept(*this);
    if (p->code_block) p->code_block->accept(*this);
    for(auto *infer:tensor_inferences) {
        const auto &in_decls = infer->input_declarations;
        const auto &out_decls = infer->output_declarations;
        const bool is_multi_io = infer->input_names.size() > 1U || infer->output_names.size() > 1U;
        bool any_used = is_multi_io;
        for (const auto *d : in_decls)
            if (d && (d->initialized || d->accessed))
                any_used = true;
        for (const auto *d : out_decls)
            if (d && (d->initialized || d->accessed))
                any_used = true;
        if (any_used) {
            auto valid_tensor = [](const TensorDeclarationData *d) {
                if (!d)
                    return false;
                const auto et = shorthand::ai::parseElementType(d->element_type);
                if (!isSupportedTensorElementType(et))
                    return false;
                return (!d->dynamic && d->total_elements > 0 && d->total_elements <= 16777216) ||
                       !d->dynamic_dims.empty();
            };
            bool all_ok = !in_decls.empty() && !out_decls.empty() &&
                          in_decls.size() == infer->input_names.size() &&
                          out_decls.size() == infer->output_names.size();
            for (const auto *d : in_decls)
                if (!valid_tensor(d))
                    all_ok = false;
            for (const auto *d : out_decls)
                if (!valid_tensor(d))
                    all_ok = false;
            if (!all_ok) {
                diagnostics.errorAtNode(infer, diag::SemanticUnsupportedExecutableType,
                                        "value inference requires declared tensors with supported "
                                        "element types and valid shapes (at most 16777216 "
                                        "elements)");
            } else if (models.count(infer->model_name)) {
                const auto &model = models.at(infer->model_name);
                const auto model_prec = shorthand::ai::parseElementType(model.precision);
                bool ok = isSupportedTensorElementType(model_prec);
                if (ok && !is_multi_io) {
                    const auto in_et = shorthand::ai::parseElementType(in_decls[0]->element_type);
                    const auto out_et = shorthand::ai::parseElementType(out_decls[0]->element_type);
                    if (!singleIoElementTypeCompatible(model_prec, in_et) ||
                        !singleIoElementTypeCompatible(model_prec, out_et)) {
                        ok = false;
                    }
                }
                if (ok && !model.input_shapes.empty()) {
                    if (model.input_shapes.size() != in_decls.size())
                        ok = false;
                    for (std::size_t i = 0; ok && i < in_decls.size(); ++i) {
                        if (!shapeCompatible(model.input_shapes[i], in_decls[i]->shape_csv))
                            ok = false;
                    }
                }
                if (ok && !model.output_shapes.empty()) {
                    if (model.output_shapes.size() != out_decls.size())
                        ok = false;
                    for (std::size_t i = 0; ok && i < out_decls.size(); ++i) {
                        if (!shapeCompatible(model.output_shapes[i], out_decls[i]->shape_csv))
                            ok = false;
                    }
                }
                if (!ok) {
                    diagnostics.errorAtNode(infer, diag::SemanticUnsupportedExecutableType,
                                            "value inference requires compatible model precision, "
                                            "element types, and static tensor shapes");
                } else {
                    model_nodes.at(infer->model_name)->data.source_tensor_values = true;
                }
            }
        }
    }
    validateC3EcoProfiles();
    return diagnostics.hasErrors() ? 1 : 0;
}

int SemanticAnalyzer::visit(AST_DATA_DECLARATION_BLOCK *block) {
    if (block == nullptr) return 0;
    std::set<std::string> names;
    for (const auto &comp : block->composite_types) {
        if (!local_scopes.empty()) {
            diagnostics.errorAtNode(block, diag::SemanticInvalidType,
                                    "composite type `" + comp.name +
                                        "` must be declared in the top-level declblock");
            continue;
        }
        if (!names.insert(comp.name).second) {
            diagnostics.errorAtNode(block, diag::SemanticDuplicateDeclaration,
                                    "duplicate declaration: " + comp.name);
        }
        validateCompositeDeclaration(block, comp);
    }
    for (auto &entry : block->typed_scalars) {
        if (local_scopes.empty() && !names.insert(entry.name).second) {
            diagnostics.errorAtNode(block, diag::SemanticDuplicateDeclaration,
                                    "duplicate declaration: " + entry.name);
        }
        if (entry.type == ShortType::Composite) {
            const auto *comp = lookupComposite(entry.composite_type_name);
            if (comp == nullptr) {
                diagnostics.errorAtNode(block, diag::SemanticInvalidType,
                                        "unknown composite type `" + entry.composite_type_name +
                                            "` for declaration `" + entry.name + "`");
            } else {
                entry.resolved_composite_name = comp->mangled_name;
            }
            continue;
        }
        if (!isExecutableScalarType(entry.type)) {
            diagnostics.errorAtNode(
                block, diag::SemanticUnsupportedExecutableType,
                std::string("production executable semantics do not accept ") +
                shortTypeName(entry.type) + " declaration `" + entry.name + "`");
        }
        std::string type_diagnostic;
        const auto descriptor = shorthand::types::TypeDescriptor::scalar(productionTypeKind(entry.type));
        if (!descriptor.validate(type_diagnostic))
            diagnostics.errorAtNode(block, diag::SemanticInvalidType, type_diagnostic);
    }
    for (const auto &entry : block->typed_arrays) {
        if (local_scopes.empty() && !names.insert(entry.name).second) {
            diagnostics.errorAtNode(block, diag::SemanticDuplicateDeclaration,
                                    "duplicate declaration: " + entry.name);
        }
        if (entry.type == ShortType::Composite) {
            diagnostics.errorAtNode(block, diag::SemanticUnsupportedExecutableType,
                                    "arrays of composite values are not supported in Phase 1: `" +
                                        entry.name + "`");
            continue;
        }
        if (!isExecutableScalarType(entry.type)) {
            diagnostics.errorAtNode(
                block, diag::SemanticUnsupportedExecutableType,
                std::string("production executable semantics do not accept ") +
                shortTypeName(entry.type) + " array `" + entry.name + "`");
        }
        if (entry.type == ShortType::String) {
            diagnostics.errorAtNode(
                block, diag::SemanticUnsupportedExecutableType,
                "string arrays require owned element destruction and are not yet supported");
        }
        std::string type_diagnostic;
        const auto descriptor = shorthand::types::TypeDescriptor::array(
            productionTypeKind(entry.type), entry.size < 0 ? 0U : static_cast<std::size_t>(entry.size));
        if (!descriptor.validate(type_diagnostic))
            diagnostics.errorAtNode(block, diag::SemanticInvalidType, type_diagnostic);
    }
    declareInCurrentScope(block);
    return 0;
}

int SemanticAnalyzer::visit(AST_FUNCTION_LIST_RULE *f) {
    std::set<std::string> local_names;
    for (auto *function : f->functions) {
        if (function == nullptr || function->function_name == nullptr) continue;
        const std::string name(function->function_name);
        if (!local_names.insert(name).second || imported_functions.count(name) != 0U) {
            diagnostics.errorAtNode(function, diag::SemanticDuplicateFunction,
                                    "duplicate function definition: " + name);
        }
        function->resolved_symbol = mangleLocalSymbol(name);
        if (function->type == ShortType::Composite) {
            const auto *comp = lookupComposite(function->return_composite_name);
            if (comp == nullptr) {
                diagnostics.errorAtNode(function, diag::SemanticInvalidType,
                                        "unknown composite return type `" +
                                            function->return_composite_name + "` for function `" +
                                            name + "`");
            } else {
                function->resolved_return_composite_name = comp->mangled_name;
            }
        }
        functions.insert(name);
        const std::size_t arity = function->parameters == nullptr ? 0U :
            function->parameters->single_ints.size() + function->parameters->array_ints.size();
        function_arity[name] = arity;
        function_return_types[name] = function->type;
        FunctionSignature sig;
        sig.return_type = function->type;
        sig.return_composite_name = function->resolved_return_composite_name;
        sig.resolved_symbol = function->resolved_symbol;
        std::vector<ShortType> parameter_types;
        if (function->parameters != nullptr) {
            for (auto &parameter : function->parameters->typed_scalars) {
                parameter_types.push_back(parameter.type);
                sig.parameter_types.push_back(parameter.type);
                std::string comp_name;
                if (parameter.type == ShortType::Composite) {
                    comp_name = resolveCompositeName(parameter.composite_type_name);
                    parameter.resolved_composite_name = comp_name;
                }
                sig.parameter_composite_names.push_back(std::move(comp_name));
            }
            for (const auto &parameter : function->parameters->typed_arrays) {
                parameter_types.push_back(parameter.type);
                sig.parameter_types.push_back(parameter.type);
                sig.parameter_composite_names.push_back(parameter.composite_type_name);
            }
        }
        function_parameter_types[name] = parameter_types;
        function_signatures[name] = std::move(sig);
    }
    for (auto *function : f->functions) {
        if (function) function->accept(*this);
    }
    return 0;
}

int SemanticAnalyzer::visit(AST_FUNCTION_RULE *n) {
    if (n == nullptr) return 0;
    if (n->parameters) {
        n->parameters->accept(*this);
        if (!n->parameters->array_ints.empty()) {
            diagnostics.errorAtNode(
                n, diag::SemanticUnsupportedExecutableType,
                "array parameters are not part of the beta-0.4 executable function contract");
        }
    }

    std::map<std::string, VariableInfo> scope;
    if (n->parameters) {
        for (auto &entry : n->parameters->typed_scalars) {
            if (entry.type == ShortType::Composite && entry.resolved_composite_name.empty()) {
                entry.resolved_composite_name = resolveCompositeName(entry.composite_type_name);
            }
            entry.resolved_symbol = entry.name;
            scope.emplace(entry.name, VariableInfo{entry.type, entry.resolved_composite_name, false,
                                                   entry.name});
        }
        for (auto &entry : n->parameters->typed_arrays) {
            entry.resolved_symbol = entry.name;
            scope.emplace(entry.name, VariableInfo{entry.type, "", true, entry.name});
        }
    }
    local_scopes.push_back(scope);
    return_types.push_back(ResolvedType{n->type, n->resolved_return_composite_name, false});
    const int saved_loop_depth = loopDepth;
    loopDepth = 0;
    if (n->block_statement) n->block_statement->accept(*this);
    if (n->type != ShortType::Void && !definitelyReturns(n->block_statement)) {
        diagnostics.errorAtNode(
            n, diag::SemanticMissingReturn,
            std::string("non-void function `") +
            (n->function_name == nullptr ? "" : n->function_name) +
            "` does not return a value on every structured path");
    }
    loopDepth = saved_loop_depth;
    return_types.pop_back();
    local_scopes.pop_back();
    return 0;
}

int SemanticAnalyzer::visit(AST_LOGIC_BLOCK *b) {
    local_scopes.push_back({});
    if (b->block_statement) b->block_statement->accept(*this);
    local_scopes.pop_back();
    return 0;
}

int SemanticAnalyzer::visit(AST_STATEMENTS_BLOCK *b) {
    if (b == nullptr) return 0;
    if (b->lexical_scope) local_scopes.push_back({});

    std::set<std::string> labels;
    std::map<std::string, std::size_t> label_positions;
    for (std::size_t i = 0; i < b->statements.size(); ++i) {
        auto *label = dynamic_cast<AST_LABEL_RULE *>(b->statements[i]);
        if (label == nullptr) continue;
        if (!labels.insert(label->label).second) {
            diagnostics.errorAtNode(label, diag::SemanticDuplicateLabel,
                                    "duplicate label in lexical block: " + label->label);
        } else {
            label_positions[label->label] = i;
        }
    }
    block_label_scopes.push_back(labels);

    for (std::size_t i = 0; i < b->statements.size(); ++i) {
        auto *jump = dynamic_cast<AST_GOTO_STATEMENT_RULE *>(b->statements[i]);
        const auto target = jump == nullptr ? label_positions.end() : label_positions.find(jump->label);
        if (target != label_positions.end()) {
            const std::size_t low = std::min(i, target->second);
            const std::size_t high = std::max(i, target->second);
            for (std::size_t k = low + 1; k < high; ++k) {
                if (dynamic_cast<AST_DATA_DECLARATION_BLOCK *>(b->statements[k]) != nullptr) {
                    diagnostics.errorAtNode(
                        jump, diag::SemanticInvalidGotoScope,
                        "goto cannot cross a lexical declaration boundary: " + jump->label);
                    break;
                }
            }
        }
        if (b->statements[i]) b->statements[i]->accept(*this);
    }

    block_label_scopes.pop_back();
    if (b->lexical_scope) local_scopes.pop_back();
    return 0;
}

int SemanticAnalyzer::visit(AST_EXPRESSION_STATEMENT_RULE *n) {
    if (n->expression) n->expression->accept(*this);
    return 0;
}

int SemanticAnalyzer::visit(AST_FUNCTION_CALL_RULE *n) {
    const std::string name = n->function_name == nullptr ? std::string() : std::string(n->function_name);
    std::vector<AST_EXPRESSION_RULE *> arguments;
    if (n->parameters) {
        for (AST_VARIABLE_RULE *argument : n->parameters->variables) arguments.push_back(argument);
    }
    validateCallTypes(n, name, arguments);
    const auto sig_it = function_signatures.find(name);
    n->resolved_symbol =
        sig_it != function_signatures.end() ? sig_it->second.resolved_symbol : name;
    return 0;
}

int SemanticAnalyzer::visit(AST_ASSIGNMENT_RULE *n) {
    const ResolvedType target = expressionResolvedType(n->variable);
    const ResolvedType source = expressionResolvedType(n->expression);
    if (auto *arr = dynamic_cast<AST_ARRAY_VARIABLE *>(n->variable);
        arr != nullptr && arr->slice_element) {
        diagnostics.errorAtNode(n->variable, diag::SemanticTypeMismatch,
                                "slice elements are read-only views and cannot be assigned");
        return 0;
    }
    if (auto *member = dynamic_cast<AST_MEMBER_VARIABLE *>(n->variable)) {
        bool assignable = member->resolved_kind == AST_MEMBER_VARIABLE::ResolvedKind::ModuleGlobal;
        if (member->resolved_kind == AST_MEMBER_VARIABLE::ResolvedKind::FieldProject) {
            const auto *comp = lookupComposite(member->resolved_composite_name);
            assignable = comp != nullptr && comp->kind == CompositeTypeKind::Record;
        }
        if (!assignable) {
            diagnostics.errorAtNode(
                n->variable, diag::SemanticTypeMismatch,
                "member expression `" + member->base_name + "." + member->member_name +
                    "` is not assignable; only record fields and module globals can be assigned");
            return 0;
        }
    }
    if (target.kind != ShortType::Void && source.kind == ShortType::Void) {
        diagnostics.errorAtNode(n->expression, diag::SemanticVoidValueUsed,
                                "assignment source requires a value but received void");
    } else if (target.kind != ShortType::Void && target != source) {
        diagnostics.errorAtNode(
            n, diag::SemanticTypeMismatch,
            std::string("assignment requires identical types; target=") + describeType(target) +
                " source=" + describeType(source) +
                ". Use an explicit checked conversion when conversion syntax is available.");
    }
    return 0;
}

int SemanticAnalyzer::visit(AST_IF_STATEMENT *n) {
    requireConditionType(n, n->condition);
    if (n->if_block) n->if_block->accept(*this);
    return 0;
}

int SemanticAnalyzer::visit(AST_IF_ELSE_STATEMENT *n) {
    requireConditionType(n, n->condition);
    if (n->if_block) n->if_block->accept(*this);
    if (n->else_block) n->else_block->accept(*this);
    return 0;
}

int SemanticAnalyzer::visit(AST_MODEL_DECLARATION *n) {
    auto &d = n->data;
    if (models.count(d.name))
        diagnostics.errorAtNode(n, diag::AIModelRedeclared, "model redeclared: " + d.name);
    models[d.name] = d;
    model_nodes[d.name] = n;

    auto format = shorthand::ai::parseModelFormat(d.format);
    if (d.format.empty() || format == shorthand::ai::ModelFormat::Unknown)
        diagnostics.errorAtNode(n, diag::AIModelInvalidFormat, "model " + d.name + " missing or invalid format");
    if (shorthand::ai::parseElementType(d.precision) == shorthand::ai::ElementType::Unknown)
        diagnostics.errorAtNode(n, diag::AIModelInvalidPrecision, "model " + d.name + " has invalid precision");
    const bool has_input_shapes = !d.input_shapes.empty() || !d.input_shape.empty();
    if (!has_input_shapes) {
        if (format != shorthand::ai::ModelFormat::Onnx) {
            diagnostics.errorAtNode(n, diag::AIModelInvalidInputShape,
                                    "model " + d.name + " has invalid input_shape");
        }
    } else if (!d.input_shapes.empty()) {
        for (const auto &s : d.input_shapes) {
            if (s.empty() || !validShape(s))
                diagnostics.errorAtNode(n, diag::AIModelInvalidInputShape,
                                        "model " + d.name + " has invalid input_shape: " + s);
        }
    } else if (!validShape(d.input_shape)) {
        diagnostics.errorAtNode(n, diag::AIModelInvalidInputShape, "model " + d.name + " has invalid input_shape");
    }
    if (!d.output_shapes.empty()) {
        for (const auto &s : d.output_shapes) {
            if (s.empty() || !validShape(s))
                diagnostics.errorAtNode(n, diag::AIModelInvalidOutputShape,
                                        "model " + d.name + " has invalid output_shape: " + s);
        }
    } else if (!d.output_shape.empty() && !validShape(d.output_shape)) {
        diagnostics.errorAtNode(n, diag::AIModelInvalidOutputShape, "model " + d.name + " has invalid output_shape");
    }
    if (!d.has_quality_guardrail)
        diagnostics.errorAtNode(n, diag::AIModelMissingQualityGuardrail, "model " + d.name + " requires quality_guardrail");

    bool hasFallback = false;
    bool hasCompatibleRealBackend = false;
    for (const auto &backend : d.backend_preference) {
        auto kind = shorthand::ai::parseBackendKind(backend);
        hasFallback = hasFallback || kind == shorthand::ai::BackendKind::Fallback;
        if (kind == shorthand::ai::BackendKind::Fallback) continue;
        if (backendCompatibleWithFormat(format, kind)) {
            hasCompatibleRealBackend = true;
        } else {
            diagnostics.warningAtNode(
                n, diag::AIModelIncompatibleBackend,
                "model " + d.name + " backend_preference " + backend +
                " is not compatible with format " + d.format);
        }
    }
    if (d.backend_preference.empty())
        diagnostics.warningAtNode(
            n, diag::AIModelMissingBackendPreference,
            "model " + d.name + " has no backend_preference; fallback will be used if allowed");
    if (!d.backend_preference.empty() && !hasCompatibleRealBackend && !hasFallback)
        diagnostics.errorAtNode(
            n, diag::AIModelNoCompatibleBackend,
            "model " + d.name + " has no compatible backend_preference for format " + d.format);
    return 0;
}

int SemanticAnalyzer::visit(AST_TENSOR_DECLARATION *n) {
    if (tensors.count(n->data.name))
        diagnostics.errorAtNode(n, diag::AITensorRedeclared, "tensor redeclared: " + n->data.name);
    tensors[n->data.name] = n->data;
    tensor_nodes[n->data.name] = n;
    const auto &d = n->data;
    const auto elem_type = shorthand::ai::parseElementType(d.element_type);
    if (!d.dynamic_dims.empty()) {
        if (!isSupportedTensorElementType(elem_type)) {
            diagnostics.errorAtNode(n, diag::SemanticUnsupportedExecutableType,
                                    "unsupported tensor element type: " + d.element_type);
        }
        for (auto *dim_expr : d.dynamic_dims) {
            if (expressionType(dim_expr) != ShortType::Int) {
                diagnostics.errorAtNode(dim_expr, diag::SemanticTypeMismatch,
                                        "dynamic tensor dimension must have type int");
            }
        }
        if (d.initialized) {
            diagnostics.errorAtNode(n, diag::AITensorInvalidShape,
                                    "dynamic-shape tensor cannot use a static literal initializer");
        }
        return 0;
    }
    if (shapeHasOverflow(d.shape_csv)) {
        diagnostics.errorAtNode(n, diag::SemanticStorageOverflow,
                                "tensor shape multiplication overflow for " + d.name);
        return 0;
    }
    if (!d.dynamic && d.total_elements > 0 && isSupportedTensorElementType(elem_type)) {
        const std::size_t elem_bytes = tensorElementByteSize(elem_type);
        if (elem_bytes > 0 && static_cast<std::uint64_t>(d.total_elements) >
                                  std::numeric_limits<std::size_t>::max() / elem_bytes) {
            diagnostics.errorAtNode(n, diag::SemanticStorageOverflow,
                                    "tensor storage byte size overflow for " + d.name);
            return 0;
        }
    }
    if (d.initialized) {
        if (!isSupportedTensorElementType(elem_type) || d.dynamic || d.total_elements <= 0 ||
            d.values.size() != static_cast<std::size_t>(d.total_elements)) {
            diagnostics.errorAtNode(
                n, diag::AITensorInvalidShape,
                "tensor initializer requires matching static shape and supported element type");
        } else {
            std::string init_error;
            if (!validateTensorInitializerValues(elem_type, d.values, init_error)) {
                diagnostics.errorAtNode(n, diag::SemanticTypeMismatch, init_error);
            }
        }
    }
    if (!validShape(n->data.shape_csv))
        diagnostics.errorAtNode(n, diag::AITensorInvalidShape, "invalid tensor shape for " + n->data.name);
    return 0;
}

int SemanticAnalyzer::visit(AST_GREENAI_CONTRACT *n) {
    auto &d = n->data;
    contracts[d.name] = d;
    if (!d.has_functional_unit)
        diagnostics.errorAtNode(n, diag::GreenAIMissingFunctionalUnit, "greenai_contract " + d.name + " missing functional_unit");
    if (!d.has_success_criteria)
        diagnostics.errorAtNode(n, diag::GreenAIMissingSuccessCriteria, "greenai_contract " + d.name + " missing success_criteria");
    if (!d.has_boundary)
        diagnostics.errorAtNode(n, diag::GreenAIMissingBoundary, "greenai_contract " + d.name + " missing boundary");
    if (!d.has_mq || !d.has_dq)
        diagnostics.errorAtNode(n, diag::GreenAIMissingMeasurementOrDataQuality, "greenai_contract " + d.name + " requires MQ/DQ");
    if (!d.has_carbon_factor || d.carbon_factor <= 0)
        diagnostics.errorAtNode(n, diag::GreenAIInvalidCarbonFactor, "greenai_contract " + d.name + " requires positive carbon_factor");
    if (!d.has_quality_guardrail)
        diagnostics.errorAtNode(n, diag::GreenAIMissingQualityGuardrail, "greenai_contract " + d.name + " requires quality_guardrail");
    if (d.claims_mode != "evidence_only")
        diagnostics.errorAtNode(n, diag::GreenAIInvalidClaimsMode, "claims_mode must be evidence_only");
    if (d.energy_budget_j < 0 || d.carbon_budget_gco2e < 0)
        diagnostics.errorAtNode(n, diag::GreenAIInvalidBudget, "budgets must be non-negative");
    return 0;
}

int SemanticAnalyzer::visit(AST_GREENAI_MEASUREMENT *n) {
    if (!contracts.empty() && !contracts.count(n->data.workload))
        diagnostics.errorAtNode(
            n, diag::GreenAIMeasureUnknownContract,
            "greenai_measure references unknown contract: " + n->data.workload);
    if (!models.empty() && !models.count(n->data.backend))
        diagnostics.warningAtNode(
            n, diag::GreenAIMeasureExternalBackend,
            "greenai_measure backend " + n->data.backend +
            " is not a declared model; treating as external measurement source");
    return 0;
}

int SemanticAnalyzer::visit(AST_C3ECO_DECLARATION *n) {
    const auto &data = n->data;
    c3eco_profile_nodes.push_back(n);
    const std::string kind = c3EcoDeclarationKindName(data.kind);
    const std::string key = kind + ":" + data.name;
    if (!c3eco_declarations.insert(key).second) {
        diagnostics.errorAtNode(n, diag::C3EcoDuplicateDeclaration,
                                "duplicate C3-ECO declaration: " + key);
    }

    const std::set<std::string> required = c3EcoRequiredFields(data.kind);
    const std::set<std::string> allowed = c3EcoAllowedFields(data.kind);
    static const std::set<std::string> unsafe = {
        "official_certification_granted", "certified_level", "certificate_id", "certified"};

    for (const auto &field : data.fields) {
        if (unsafe.count(field.name) != 0U) {
            diagnostics.errorAtNode(
                n, diag::C3EcoUnsafeCertificationClaim,
                "C3-ECO declaration must not self-assert certification field `" + field.name + "`");
            continue;
        }
        if (allowed.count(field.name) == 0U) {
            diagnostics.errorAtNode(
                n, diag::C3EcoInvalidField,
                "invalid field `" + field.name + "` for C3-ECO " + kind + " declaration");
        }
    }

    for (const auto &field : required) {
        if (!c3EcoHasField(data, field)) {
            diagnostics.errorAtNode(
                n, diag::C3EcoMissingRequiredField,
                "C3-ECO " + kind + " declaration `" + data.name + "` missing required field `" + field + "`");
        }
    }

    if (data.kind == C3EcoDeclarationKind::MeasurementPlan && c3EcoHasField(data, "carbon_factor")) {
        const std::string carbon = c3EcoFieldText(data, "carbon_factor");
        if (carbon.find("source") == std::string::npos || carbon.find("unit") == std::string::npos) {
            diagnostics.errorAtNode(
                n, diag::C3EcoInvalidField,
                "measurement_plan carbon_factor must name both source and unit");
        }
    }

    if (data.kind == C3EcoDeclarationKind::Boundary && c3EcoHasField(data, "exclude") &&
        !c3EcoHasField(data, "exclusion_reason")) {
        const std::string evidence = c3EcoFieldText(data, "evidence");
        if (evidence.find("component") == std::string::npos ||
            evidence.find("reason") == std::string::npos ||
            evidence.find("materiality") == std::string::npos) {
            diagnostics.errorAtNode(
                n, diag::C3EcoInvalidField,
                "boundary exclusions require evidence naming component, reason and materiality");
        }
    }
    return 0;
}

void SemanticAnalyzer::validateC3EcoTypedDeclaration(AST_C3ECO_DECLARATION *node) {
    if (node == nullptr) return;
    const auto &data = node->data;
    const std::string declaration = std::string(c3EcoDeclarationKindName(data.kind)) +
                                    " `" + data.name + "`";

    auto single = [&](const std::string &name, C3EcoValueKind kind) -> const C3EcoValueData * {
        const C3EcoFieldData *field = c3EcoField(data, name);
        if (field == nullptr) return nullptr;
        if (field->values.size() != 1U || field->values.front().kind != kind) {
            diagnostics.errorAtNode(
                node, diag::C3EcoInvalidTypedLiteral,
                declaration + " field `" + name + "` requires exactly one " +
                    c3EcoValueKindName(kind) + " literal");
            return nullptr;
        }
        return &field->values.front();
    };
    auto requireV2Field = [&](const std::string &name) {
        if (!c3EcoHasField(data, name)) {
            diagnostics.errorAtNode(
                node, diag::C3EcoProfileIncomplete,
                declaration + " is linked by profile v2 and requires field `" + name + "`");
        }
    };
    auto enumValue = [&](const std::string &name, const std::set<std::string> &allowed) {
        const C3EcoValueData *value = single(name, C3EcoValueKind::Identifier);
        if (value != nullptr && allowed.count(value->text) == 0U) {
            diagnostics.errorAtNode(
                node, diag::C3EcoInvalidDomainValue,
                declaration + " field `" + name + "` has unsupported domain value `" +
                    value->text + "`");
        }
    };
    auto integerRange = [&](const std::string &name, long long minimum, long long maximum) {
        const C3EcoValueData *value = single(name, C3EcoValueKind::Integer);
        if (value == nullptr) return;
        long long parsed = 0;
        if (!c3EcoParseInteger(value->text, parsed)) {
            diagnostics.errorAtNode(node, diag::C3EcoInvalidTypedLiteral,
                                    declaration + " field `" + name + "` is not a valid integer");
        } else if (parsed < minimum || parsed > maximum) {
            diagnostics.errorAtNode(
                node, diag::C3EcoValueOutOfRange,
                declaration + " field `" + name + "` is outside the allowed range");
        }
    };
    auto decimalRange = [&](const std::string &name, double minimum, double maximum) {
        const C3EcoValueData *value = single(name, C3EcoValueKind::Decimal);
        if (value == nullptr) return;
        double parsed = 0.0;
        if (!c3EcoParseDecimal(value->text, parsed)) {
            diagnostics.errorAtNode(node, diag::C3EcoInvalidTypedLiteral,
                                    declaration + " field `" + name + "` is not a valid decimal");
        } else if (parsed < minimum || parsed > maximum) {
            diagnostics.errorAtNode(
                node, diag::C3EcoValueOutOfRange,
                declaration + " field `" + name + "` is outside the allowed range");
        }
    };
    auto nonEmptyString = [&](const std::string &name) -> const C3EcoValueData * {
        const C3EcoValueData *value = single(name, C3EcoValueKind::String);
        if (value != nullptr && value->text.empty()) {
            diagnostics.errorAtNode(node, diag::C3EcoInvalidDomainValue,
                                    declaration + " field `" + name + "` must not be empty");
        }
        return value;
    };
    auto requiredBoolean = [&](const std::string &name) {
        const C3EcoValueData *value = single(name, C3EcoValueKind::Boolean);
        if (value != nullptr && value->text != "true") {
            diagnostics.errorAtNode(
                node, diag::C3EcoInvalidDomainValue,
                declaration + " safeguard field `" + name + "` must be true in profile v2");
        }
    };

    switch (data.kind) {
        case C3EcoDeclarationKind::CertificationProfile:
            integerRange("profile_version", 2, 2);
            nonEmptyString("valid_from");
            nonEmptyString("valid_until");
            break;
        case C3EcoDeclarationKind::Certification: {
            const C3EcoValueData *version = nonEmptyString("version");
            nonEmptyString("owner");
            const C3EcoValueData *geography = nonEmptyString("geography");
            requireV2Field("release_date");
            const C3EcoValueData *release = nonEmptyString("release_date");
            if (c3EcoHasField(data, "cloud_region")) nonEmptyString("cloud_region");
            if (version != nullptr && !c3EcoSemver(version->text)) {
                diagnostics.errorAtNode(node, diag::C3EcoInvalidDomainValue,
                                        declaration + " version must use numeric MAJOR.MINOR.PATCH form");
            }
            if (release != nullptr && !c3EcoIsoDate(release->text)) {
                diagnostics.errorAtNode(node, diag::C3EcoInvalidDomainValue,
                                        declaration + " release_date must be a valid YYYY-MM-DD date");
            }
            if (geography != nullptr) {
                const std::string &code = geography->text;
                const bool valid = (code.size() == 2U || code.size() == 3U) &&
                    std::all_of(code.begin(), code.end(), [](char c) {
                        return std::isupper(static_cast<unsigned char>(c));
                    });
                if (!valid) {
                    diagnostics.errorAtNode(node, diag::C3EcoInvalidDomainValue,
                                            declaration + " geography must be a two- or three-letter uppercase code");
                }
            }
            enumValue("software_class", {"S1", "S2", "S3", "S4", "S5", "S6", "S7",
                                             "S8", "S9", "S10", "S11", "S12", "S13", "S14",
                                             "S6_AI_GENAI", "S9_DEVELOPER_TOOLS_CI_CD",
                                             "S12_INFRASTRUCTURE_PLATFORM"});
            enumValue("deployment_mode", {"kubernetes", "container", "vm", "bare_metal",
                                             "edge", "serverless", "hybrid"});
            integerRange("validity_period", 1, 366);
            break;
        }
        case C3EcoDeclarationKind::FunctionalUnit:
            requireV2Field("unit");
            requireV2Field("quality_metric");
            integerRange("denominator", 1, 1000000000000LL);
            nonEmptyString("success_condition");
            decimalRange("quality_threshold", 0.0, 1.0);
            enumValue("unit", {"inference", "successful_inference", "request", "successful_request",
                                  "training_run", "token", "document", "gb_processed", "build"});
            enumValue("quality_metric", {"accuracy", "f1", "precision", "recall", "pass_rate",
                                            "quality_score"});
            if (c3EcoHasField(data, "latency_slo_ms")) integerRange("latency_slo_ms", 1, 86400000);
            if (c3EcoHasField(data, "error_rate_slo_percent"))
                decimalRange("error_rate_slo_percent", 0.0, 100.0);
            break;
        case C3EcoDeclarationKind::Workload:
            enumValue("traffic_profile", {"production_representative", "steady", "bursty", "trace_replay"});
            integerRange("batch_size", 1, 1000000);
            integerRange("concurrency", 1, 1000000);
            integerRange("warmup_runs", 0, 1000000000);
            integerRange("measured_runs", 1, 1000000000);
            enumValue("cache_state", {"cold", "warm", "mixed", "disabled", "declared"});
            break;
        case C3EcoDeclarationKind::Boundary: {
            requireV2Field("materiality_threshold_percent");
            const std::set<std::string> components = {
                "compute", "accelerator", "memory", "storage", "network", "ci_cd", "thirdparty",
                "thirdparty_ai_api", "client_device", "training", "fine_tuning"};
            const C3EcoFieldData *include = c3EcoField(data, "include");
            if (include != nullptr) {
                for (const auto &value : include->values) {
                    if (value.kind != C3EcoValueKind::Identifier) {
                        diagnostics.errorAtNode(node, diag::C3EcoInvalidTypedLiteral,
                                                declaration + " include entries must be identifiers");
                    } else if (components.count(value.text) == 0U) {
                        diagnostics.errorAtNode(node, diag::C3EcoInvalidDomainValue,
                                                declaration + " includes unknown component `" + value.text + "`");
                    }
                }
            }
            decimalRange("materiality_threshold_percent", 0.0, 100.0);
            const C3EcoFieldData *exclude = c3EcoField(data, "exclude");
            if (exclude != nullptr) {
                const C3EcoFieldData *reasons = c3EcoField(data, "exclusion_reason");
                const C3EcoFieldData *materiality = c3EcoField(data, "exclusion_materiality_percent");
                if (reasons == nullptr || materiality == nullptr ||
                    reasons->values.size() != exclude->values.size() ||
                    materiality->values.size() != exclude->values.size()) {
                    diagnostics.errorAtNode(
                        node, diag::C3EcoMaterialityViolation,
                        declaration + " requires one string reason and decimal materiality for every exclusion");
                } else {
                    double total = 0.0;
                    for (std::size_t i = 0; i < exclude->values.size(); ++i) {
                        if (exclude->values[i].kind != C3EcoValueKind::Identifier ||
                            components.count(exclude->values[i].text) == 0U ||
                            reasons->values[i].kind != C3EcoValueKind::String ||
                            materiality->values[i].kind != C3EcoValueKind::Decimal) {
                            diagnostics.errorAtNode(node, diag::C3EcoInvalidTypedLiteral,
                                                    declaration + " has an invalid typed exclusion entry");
                            continue;
                        }
                        double amount = 0.0;
                        if (!c3EcoParseDecimal(materiality->values[i].text, amount) ||
                            amount < 0.0 || amount > 100.0) {
                            diagnostics.errorAtNode(node, diag::C3EcoValueOutOfRange,
                                                    declaration + " exclusion materiality is outside 0..100 percent");
                        } else {
                            total += amount;
                        }
                    }
                    const C3EcoValueData *threshold = single("materiality_threshold_percent",
                                                              C3EcoValueKind::Decimal);
                    double maximum = 0.0;
                    if (threshold != nullptr && c3EcoParseDecimal(threshold->text, maximum) && total > maximum) {
                        diagnostics.errorAtNode(
                            node, diag::C3EcoMaterialityViolation,
                            declaration + " cumulative exclusions exceed materiality_threshold_percent");
                    }
                }
                bool excludes_opaque_provider = false;
                for (const auto &value : exclude->values) {
                    excludes_opaque_provider = excludes_opaque_provider || value.text == "thirdparty_ai_api";
                }
                if (excludes_opaque_provider) {
                    requireV2Field("opaque_provider_treatment");
                    enumValue("opaque_provider_treatment", {"conservative_estimate", "included", "provider_evidence"});
                }
            }
            break;
        }
        case C3EcoDeclarationKind::AILifecycle: {
            enumValue("role", {"application_provider", "model_provider", "hosted_model_consumer",
                                 "trainer", "fine_tuner", "inference_operator"});
            nonEmptyString("model_provider");
            enumValue("lifecycle_scope", {"inference", "training", "fine_tuning", "end_to_end"});
            const C3EcoValueData *training = single("training_included", C3EcoValueKind::Boolean);
            const C3EcoValueData *fine_tuning = single("fine_tuning_included", C3EcoValueKind::Boolean);
            requiredBoolean("evaluation_included");
            const C3EcoValueData *role = c3EcoField(data, "role") != nullptr
                ? single("role", C3EcoValueKind::Identifier) : nullptr;
            if (role != nullptr && role->text == "trainer" && training != nullptr && training->text != "true") {
                diagnostics.errorAtNode(node, diag::C3EcoInvalidDomainValue,
                                        declaration + " trainer role must include training lifecycle evidence");
            }
            if (role != nullptr && role->text == "fine_tuner" && fine_tuning != nullptr &&
                fine_tuning->text != "true") {
                diagnostics.errorAtNode(node, diag::C3EcoInvalidDomainValue,
                                        declaration + " fine_tuner role must include fine-tuning lifecycle evidence");
            }
            break;
        }
        case C3EcoDeclarationKind::Guardrails:
            requiredBoolean("functional_tests");
            decimalRange("accuracy", 0.0, 1.0);
            integerRange("p95_latency_ms", 1, 86400000);
            decimalRange("error_rate_percent", 0.0, 100.0);
            requiredBoolean("security_scan");
            requiredBoolean("accessibility");
            requiredBoolean("privacy_telemetry");
            break;
        case C3EcoDeclarationKind::MeasurementPlan:
        case C3EcoDeclarationKind::RAGPipeline:
        case C3EcoDeclarationKind::TokenBudget:
        case C3EcoDeclarationKind::ModelRouting:
            break;
    }
}

void SemanticAnalyzer::validateC3EcoProfiles() {
    std::map<C3EcoDeclarationKind, std::map<std::string, AST_C3ECO_DECLARATION *>> declarations;
    std::map<std::string, std::set<C3EcoDeclarationKind>> kinds_by_name;
    std::vector<AST_C3ECO_DECLARATION *> profiles;
    for (AST_C3ECO_DECLARATION *node : c3eco_profile_nodes) {
        if (node == nullptr) continue;
        declarations[node->data.kind].emplace(node->data.name, node);
        kinds_by_name[node->data.name].insert(node->data.kind);
        if (node->data.kind == C3EcoDeclarationKind::CertificationProfile) profiles.push_back(node);
    }
    std::set<AST_C3ECO_DECLARATION *> validated;
    const std::vector<std::pair<std::string, C3EcoDeclarationKind>> references = {
        {"certification", C3EcoDeclarationKind::Certification},
        {"functional_unit", C3EcoDeclarationKind::FunctionalUnit},
        {"workload", C3EcoDeclarationKind::Workload},
        {"boundary", C3EcoDeclarationKind::Boundary},
        {"ai_lifecycle", C3EcoDeclarationKind::AILifecycle},
        {"guardrails", C3EcoDeclarationKind::Guardrails}};

    for (AST_C3ECO_DECLARATION *profile : profiles) {
        validateC3EcoTypedDeclaration(profile);
        const C3EcoValueData *from = nullptr;
        const C3EcoValueData *until = nullptr;
        if (const C3EcoFieldData *field = c3EcoField(profile->data, "valid_from")) {
            if (field->values.size() == 1U && field->values.front().kind == C3EcoValueKind::String)
                from = &field->values.front();
        }
        if (const C3EcoFieldData *field = c3EcoField(profile->data, "valid_until")) {
            if (field->values.size() == 1U && field->values.front().kind == C3EcoValueKind::String)
                until = &field->values.front();
        }
        if (from != nullptr && until != nullptr) {
            if (!c3EcoIsoDate(from->text) || !c3EcoIsoDate(until->text) || from->text >= until->text) {
                diagnostics.errorAtNode(
                    profile, diag::C3EcoInvalidValidityWindow,
                    "certification_profile `" + profile->data.name +
                        "` requires valid YYYY-MM-DD dates with valid_from before valid_until");
            }
        }

        for (const auto &reference : references) {
            const C3EcoFieldData *field = c3EcoField(profile->data, reference.first);
            if (field == nullptr || field->values.size() != 1U ||
                field->values.front().kind != C3EcoValueKind::Identifier) {
                if (field != nullptr) {
                    diagnostics.errorAtNode(
                        profile, diag::C3EcoInvalidTypedLiteral,
                        "certification_profile `" + profile->data.name + "` field `" +
                            reference.first + "` requires exactly one identifier reference");
                }
                continue;
            }
            const std::string &name = field->values.front().text;
            const auto by_kind = declarations.find(reference.second);
            AST_C3ECO_DECLARATION *target = nullptr;
            if (by_kind != declarations.end()) {
                const auto found = by_kind->second.find(name);
                if (found != by_kind->second.end()) target = found->second;
            }
            if (target == nullptr) {
                if (kinds_by_name.count(name) != 0U) {
                    diagnostics.errorAtNode(
                        profile, diag::C3EcoReferenceKindMismatch,
                        "certification_profile `" + profile->data.name + "` field `" +
                            reference.first + "` references `" + name + "` with the wrong declaration kind");
                } else {
                    diagnostics.errorAtNode(
                        profile, diag::C3EcoUnknownReference,
                        "certification_profile `" + profile->data.name + "` field `" +
                            reference.first + "` references unknown declaration `" + name + "`");
                }
                continue;
            }
            if (validated.insert(target).second) validateC3EcoTypedDeclaration(target);
        }
    }
}

int SemanticAnalyzer::visit(AST_INFER_STATEMENT *n) {
    tensor_inferences.push_back(n);
    if (n->input_names.empty() && !n->input_name.empty())
        n->input_names.push_back(n->input_name);
    if (n->output_names.empty() && !n->output_name.empty())
        n->output_names.push_back(n->output_name);
    n->input_declarations.clear();
    n->output_declarations.clear();
    for (const auto &in_name : n->input_names) {
        auto it = tensor_nodes.find(in_name);
        n->input_declarations.push_back(it != tensor_nodes.end() ? &it->second->data : nullptr);
    }
    for (const auto &out_name : n->output_names) {
        auto it = tensor_nodes.find(out_name);
        n->output_declarations.push_back(it != tensor_nodes.end() ? &it->second->data : nullptr);
    }
    n->input_declaration = n->input_declarations.empty() ? nullptr : n->input_declarations.front();
    n->output_declaration =
        n->output_declarations.empty() ? nullptr : n->output_declarations.front();

    if (!models.count(n->model_name))
        diagnostics.errorAtNode(n, diag::AIInferUnknownModel, "infer references unknown model: " + n->model_name);
    for (const auto &in_name : n->input_names) {
        if (!tensors.empty() && !tensors.count(in_name))
            diagnostics.errorAtNode(n, diag::AIInferUnknownInputTensor,
                                    "infer references unknown input tensor: " + in_name);
    }
    if (models.count(n->model_name)) {
        const auto &model = models[n->model_name];
        const std::vector<std::string> expected_in_shapes =
            !model.input_shapes.empty()
                ? model.input_shapes
                : (!model.input_shape.empty() ? std::vector<std::string>{model.input_shape}
                                              : std::vector<std::string>{});
        const std::vector<std::string> expected_out_shapes =
            !model.output_shapes.empty()
                ? model.output_shapes
                : (!model.output_shape.empty() ? std::vector<std::string>{model.output_shape}
                                               : std::vector<std::string>{});

        if (!expected_in_shapes.empty() && expected_in_shapes.size() != n->input_names.size()) {
            diagnostics.errorAtNode(n, diag::AIInferInputShapeMismatch,
                                    "infer provides " + std::to_string(n->input_names.size()) +
                                        " input tensor(s) but model " + model.name + " declares " +
                                        std::to_string(expected_in_shapes.size()) +
                                        " input_shape(s)");
        }
        for (std::size_t i = 0; i < n->input_names.size(); ++i) {
            const auto &in_name = n->input_names[i];
            if (!tensors.count(in_name))
                continue;
            const auto &tensor = tensors[in_name];
            if (i < expected_in_shapes.size() &&
                !shapeCompatible(expected_in_shapes[i], tensor.shape_csv)) {
                diagnostics.errorAtNode(n, diag::AIInferInputShapeMismatch,
                                        "infer input tensor " + in_name + " shape " +
                                            tensor.shape_csv + " does not match model " +
                                            model.name + " input_shape " + expected_in_shapes[i]);
            }
        }

        if (!expected_out_shapes.empty() && expected_out_shapes.size() != n->output_names.size()) {
            diagnostics.errorAtNode(n, diag::AIInferOutputShapeMismatch,
                                    "infer provides " + std::to_string(n->output_names.size()) +
                                        " output tensor(s) but model " + model.name + " declares " +
                                        std::to_string(expected_out_shapes.size()) +
                                        " output_shape(s)");
        }
        for (std::size_t i = 0; i < n->output_names.size(); ++i) {
            const auto &out_name = n->output_names[i];
            if (tensors.count(out_name)) {
                const auto &outTensor = tensors[out_name];
                if (i < expected_out_shapes.size() &&
                    !shapeCompatible(expected_out_shapes[i], outTensor.shape_csv)) {
                    diagnostics.errorAtNode(n, diag::AIInferOutputShapeMismatch,
                                            "infer output tensor " + out_name + " shape " +
                                                outTensor.shape_csv + " does not match model " +
                                                model.name + " output_shape " +
                                                expected_out_shapes[i]);
                }
            } else {
                diagnostics.warningAtNode(
                    n, diag::AIInferImplicitOutput,
                    "infer output " + out_name +
                        " is implicit; declare a tensor to enable output_shape validation");
            }
        }

        // Single-IO element-type compatibility check when model precision and tensor types are
        // CPU-supported
        const bool is_multi_io = n->input_names.size() > 1 || n->output_names.size() > 1;
        const auto model_prec = shorthand::ai::parseElementType(model.precision);
        if (!is_multi_io && shorthand::ai::isSupportedCpuElementType(model_prec)) {
            if (!n->input_names.empty() && tensors.count(n->input_names[0])) {
                const auto in_et =
                    shorthand::ai::parseElementType(tensors[n->input_names[0]].element_type);
                if (shorthand::ai::isSupportedCpuElementType(in_et) &&
                    !singleIoElementTypeCompatible(model_prec, in_et)) {
                    diagnostics.errorAtNode(n, diag::SemanticTypeMismatch,
                                            "infer input tensor " + n->input_names[0] +
                                                " element type " +
                                                tensors[n->input_names[0]].element_type +
                                                " is incompatible with model " + model.name +
                                                " precision " + model.precision);
                }
            }
            if (!n->output_names.empty() && tensors.count(n->output_names[0])) {
                const auto out_et =
                    shorthand::ai::parseElementType(tensors[n->output_names[0]].element_type);
                if (shorthand::ai::isSupportedCpuElementType(out_et) &&
                    !singleIoElementTypeCompatible(model_prec, out_et)) {
                    diagnostics.errorAtNode(n, diag::SemanticTypeMismatch,
                                            "infer output tensor " + n->output_names[0] +
                                                " element type " +
                                                tensors[n->output_names[0]].element_type +
                                                " is incompatible with model " + model.name +
                                                " precision " + model.precision);
                }
            }
        }
    }
    return 0;
}

int SemanticAnalyzer::visit(AST_LOAD_TENSOR_STATEMENT *n) {
    auto tensor = tensors.find(n->tensor_name);
    if (tensor == tensors.end()) {
        diagnostics.errorAtNode(n, diag::AIInferUnknownInputTensor,
                                "load_tensor references unknown tensor: " + n->tensor_name);
    } else {
        const auto &d = tensor->second;
        if (shorthand::ai::parseElementType(d.element_type) !=
                shorthand::ai::ElementType::Float32 ||
            d.dynamic || d.total_elements <= 0 || d.total_elements > 16777216) {
            diagnostics.errorAtNode(
                n, diag::SemanticUnsupportedExecutableType,
                "load_tensor requires static FP32 storage with at most 16777216 elements");
        } else {
            tensor_nodes.at(n->tensor_name)->data.accessed = true;
            n->tensor_declaration = &tensor_nodes.at(n->tensor_name)->data;
        }
    }
    if (!n->path_expr || expressionType(n->path_expr) != ShortType::String) {
        diagnostics.errorAtNode(
            n->path_expr ? static_cast<const void *>(n->path_expr) : static_cast<const void *>(n),
            diag::SemanticTypeMismatch, "load_tensor file path must have type string");
    }
    if (n->format_expr && expressionType(n->format_expr) != ShortType::String) {
        diagnostics.errorAtNode(n->format_expr, diag::SemanticTypeMismatch,
                                "load_tensor format must have type string");
    }
    return 0;
}

int SemanticAnalyzer::visit(AST_BREAK *n) {
    if (loopDepth == 0)
        diagnostics.errorAtNode(n, diag::SemanticBreakOutsideLoop, "break outside loop");
    return 0;
}

int SemanticAnalyzer::visit(AST_CONTINUE *n) {
    if (loopDepth == 0)
        diagnostics.errorAtNode(n, diag::SemanticContinueOutsideLoop, "continue outside loop");
    return 0;
}

int SemanticAnalyzer::visit(AST_FOR_LOOP_STATEMENT_RULE *n) {
    const ShortType variable = expressionType(n->variable);
    const ShortType from = expressionType(n->from);
    const ShortType step = expressionType(n->step);
    const ShortType to = expressionType(n->to);
    if (variable != ShortType::Int || from != ShortType::Int ||
        step != ShortType::Int || to != ShortType::Int) {
        diagnostics.errorAtNode(n, diag::SemanticTypeMismatch,
                                "counted loop variable, start, step and bound must all have type int");
    }
    loopDepth++;
    if (n->for_block) n->for_block->accept(*this);
    loopDepth--;
    return 0;
}

int SemanticAnalyzer::visit(AST_WHILE_LOOP_STATEMENT_RULE *n) {
    requireConditionType(n, n->condition);
    loopDepth++;
    if (n->while_block) n->while_block->accept(*this);
    loopDepth--;
    return 0;
}

int SemanticAnalyzer::visit(AST_GOTO_STATEMENT_RULE *n) {
    bool resolved = false;
    if (!block_label_scopes.empty()) {
        resolved = block_label_scopes.back().count(n->label) != 0U;
    }
    if (!resolved) {
        bool found_in_outer_scope = false;
        if (block_label_scopes.size() > 1) {
            for (auto it = block_label_scopes.rbegin() + 1; it != block_label_scopes.rend(); ++it) {
                if (it->count(n->label) != 0U) {
                    found_in_outer_scope = true;
                    break;
                }
            }
        }
        diagnostics.errorAtNode(
            n,
            found_in_outer_scope ? diag::SemanticInvalidGotoScope : diag::SemanticUndefinedLabel,
            found_in_outer_scope
                ? "goto cannot leave its lexical block: " + n->label
                : "goto target is not defined in the current lexical block: " + n->label);
    }
    if (n->condition) requireConditionType(n, n->condition);
    return 0;
}

int SemanticAnalyzer::visit(AST_READ_RULE *n) {
    for (auto *variable : n->variables) {
        const ShortType type = expressionType(variable);
        if (auto *array = dynamic_cast<AST_ARRAY_VARIABLE *>(variable);
            array && array->slice_element)
            diagnostics.errorAtNode(variable, diag::SemanticTypeMismatch,
                                    "read into slice element is not supported");
        if (auto *member = dynamic_cast<AST_MEMBER_VARIABLE *>(variable);
            member && member->resolved_kind != AST_MEMBER_VARIABLE::ResolvedKind::ModuleGlobal)
            diagnostics.errorAtNode(
                variable, diag::SemanticTypeMismatch,
                "read into a scalar variable and assign to the composite field");
        if (type == ShortType::Composite) {
            diagnostics.errorAtNode(
                variable, diag::SemanticUnsupportedExecutableType,
                "read into composite value is not supported; read scalar fields instead");
        }
        if (type == ShortType::String) {
            diagnostics.errorAtNode(variable, diag::SemanticUnsupportedExecutableType,
                                    "read into string is unavailable until a bounded input-capacity syntax is declared");
        }
    }
    return 0;
}

int SemanticAnalyzer::visit(AST_PRINT_RULE *n) {
    for (auto &item : n->printables) {
        if (item.expression) {
            const ShortType type = expressionType(item.expression);
            if (type == ShortType::Void) {
                diagnostics.errorAtNode(item.expression, diag::SemanticVoidValueUsed,
                                        "print requires a value and cannot consume void");
            } else if (type == ShortType::Composite) {
                diagnostics.errorAtNode(item.expression, diag::SemanticUnsupportedExecutableType,
                                        "print requires scalar expressions; project a scalar field "
                                        "from composite value");
            }
        }
        else if (item.string_literal) expressionType(item.string_literal);
    }
    return 0;
}

int SemanticAnalyzer::visit(AST_LABEL_RULE*) { return 0; }

int SemanticAnalyzer::visit(AST_GREENAI_REPORT_RULE *n) {
    const ShortType inferences = expressionType(n->inferences);
    const ShortType watts = expressionType(n->watts);
    const ShortType seconds = expressionType(n->seconds);
    if (inferences != ShortType::Int || watts != ShortType::Int || seconds != ShortType::Int) {
        diagnostics.errorAtNode(
            n, diag::SemanticTypeMismatch,
            "greenai report inferences, watts and seconds require exact int values; implicit measurement conversion is forbidden");
    }
    return 0;
}

int SemanticAnalyzer::visit(AST_AI_INFER_RULE*) { return 0; }

int SemanticAnalyzer::visit(AST_RETURN_STATEMENT *n) {
    if (return_types.empty()) {
        diagnostics.errorAtNode(n, diag::SemanticReturnOutsideFunction, "return outside function");
        if (n->expression) expressionType(n->expression);
        return 0;
    }
    const ResolvedType &expected = return_types.back();
    if (expected.kind == ShortType::Void && n->expression != nullptr) {
        diagnostics.errorAtNode(n, diag::SemanticReturnTypeMismatch,
                                "void function cannot return a value");
    }
    if (expected.kind != ShortType::Void && n->expression == nullptr) {
        diagnostics.errorAtNode(n, diag::SemanticReturnTypeMismatch,
                                "non-void function must return a value");
    } else if (n->expression && expected.kind != ShortType::Void) {
        const ResolvedType actual = expressionResolvedType(n->expression);
        if (actual.kind == ShortType::Void) {
            diagnostics.errorAtNode(n->expression, diag::SemanticVoidValueUsed,
                                    "return expression requires a value but received void");
        } else if (actual != expected) {
            diagnostics.errorAtNode(n, diag::SemanticReturnTypeMismatch,
                                    std::string("return expression has type ") +
                                        describeType(actual) + " but function returns " +
                                        describeType(expected));
        }
    }
    return 0;
}

int SemanticAnalyzer::visit(AST_BINARY_EXPRESSION_RULE *n) {
    expressionType(n);
    return 0;
}

int SemanticAnalyzer::visit(AST_UNARY_EXPRESSION_RULE *n) {
    expressionType(n);
    return 0;
}

int SemanticAnalyzer::visit(AST_SIMPLE_VARIABLE *n) {
    expressionType(n);
    return 0;
}

int SemanticAnalyzer::visit(AST_ARRAY_VARIABLE *n) {
    expressionType(n);
    return 0;
}

int SemanticAnalyzer::visit(AST_MEMBER_VARIABLE *n) {
    expressionType(n);
    return 0;
}

int SemanticAnalyzer::visit(AST_LITERAL*) { return 0; }
int SemanticAnalyzer::visit(AST_STRING_LITERAL*) { return 0; }
int SemanticAnalyzer::visit(AST_BOOL_LITERAL*) { return 0; }

int SemanticAnalyzer::visit(AST_FLOAT_LITERAL *) { return 0; }

int SemanticAnalyzer::visit(AST_FUNCTION_CALL_EXPRESSION *n) {
    expressionType(n);
    return 0;
}

int SemanticAnalyzer::visit(AST_MEMBER_CALL_EXPRESSION *n) {
    expressionType(n);
    return 0;
}
