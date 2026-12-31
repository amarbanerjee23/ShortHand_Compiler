%{
#include "./ast/AST.h"
#include "./parser/ParserLimits.h"
#include "./parser/ParseSession.h"
#include "./visitors/DiagnosticCodes.h"
#include "parser.tab.hh"
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>
#define YY_DECL extern "C" int yylex()
extern FILE * flex_output;
extern union _NODE_ yylval;
extern const char *shorthand_source_path;
static std::vector<char *> shorthand_scanner_strings;
static int shorthand_line = 1;
static int shorthand_column = 1;
static std::size_t shorthand_offset = 0;

static char *shorthand_strdup_token(const char *text) {
    char *copy = strdup(text);
    if (copy) shorthand_scanner_strings.push_back(copy);
    return copy;
}

static void shorthand_update_location(const char *text, int length) {
    yylloc.first_line = shorthand_line;
    yylloc.first_column = shorthand_column;
    yylloc.last_line = shorthand_line;
    yylloc.last_column = shorthand_column;
    for (int i = 0; i < length; ++i) {
        yylloc.last_line = shorthand_line;
        yylloc.last_column = shorthand_column;
        ++shorthand_offset;
        if (text[i] == '\n') {
            ++shorthand_line;
            shorthand_column = 1;
        } else {
            ++shorthand_column;
        }
    }
}

static void shorthand_emit_guard_failure() {
    shorthand::parser::emitParserGuardFailure(shorthand_source_path,
                                               yylloc.first_line,
                                               yylloc.first_column,
                                               yylloc.last_line,
                                               yylloc.last_column);
}

static bool shorthand_accept_token_size() {
    if (shorthand::parser::noteTokenBytes(static_cast<std::size_t>(yyleng))) {
        return true;
    }
    shorthand_emit_guard_failure();
    return false;
}

static int shorthand_scanner_failure(const char *code,
                                     const std::string &message) {
    shorthand::parser::recordParserGuardFailure(code, message);
    shorthand_emit_guard_failure();
    return ETOK;
}

#define YY_USER_ACTION                                                        \
    do {                                                                      \
        shorthand_update_location(yytext, yyleng);                            \
        if (!shorthand::parser::noteScannerMatch(                             \
                static_cast<std::size_t>(yyleng))) {                          \
            shorthand_emit_guard_failure();                                  \
            return ETOK;                                                      \
        }                                                                     \
    } while (0);

extern "C" void shorthand_reset_scanner_location() {
    shorthand_line = 1;
    shorthand_column = 1;
    shorthand_offset = 0;
    shorthand::parser::resetParserGuard();
}

std::size_t shorthand::parser::liveScannerStringCount() {
    return shorthand_scanner_strings.size();
}

extern "C" void shorthand_release_scanner_strings_from(std::size_t checkpoint) {
    while (shorthand_scanner_strings.size() > checkpoint) {
        free(shorthand_scanner_strings.back());
        shorthand_scanner_strings.pop_back();
    }
}

extern "C" void shorthand_release_scanner_strings() {
    shorthand_release_scanner_strings_from(0);
}

static int shorthand_lookup_keyword(const char *text) {
    struct KeywordEntry { const char *name; int token; };
    static const KeywordEntry kKeywords[] = {
        {"package", PACKAGE}, {"module", MODULE}, {"import", IMPORT}, {"as", AS},
        {"def", DEF}, {"double", DOUBLE}, {"return", RETURN}, {"continue", CONTINUE},
        {"true", TRUE}, {"false", FALSE}, {"model", MODEL}, {"format", FORMAT},
        {"path", PATH}, {"task", TASK}, {"precision", PRECISION},
        {"input_shape", INPUT_SHAPE}, {"output_shape", OUTPUT_SHAPE},
        {"backend_preference", BACKEND_PREFERENCE}, {"compact", COMPACT},
        {"quality_guardrail", QUALITY_GUARDRAIL}, {"greenai_contract", GREENAI_CONTRACT_T},
        {"functional_unit", FUNCTIONAL_UNIT}, {"success_criteria", SUCCESS_CRITERIA},
        {"boundary", BOUNDARY}, {"measurement_quality", MEASUREMENT_QUALITY},
        {"data_quality", DATA_QUALITY}, {"carbon_factor", CARBON_FACTOR},
        {"energy_budget_j", ENERGY_BUDGET_J}, {"carbon_budget_gco2e", CARBON_BUDGET_GCO2E},
        {"evidence_retention", EVIDENCE_RETENTION}, {"claims_mode", CLAIMS_MODE},
        {"evidence_only", EVIDENCE_ONLY}, {"greenai_measure", GREENAI_MEASURE},
        {"infer", INFER}, {"load_tensor", LOAD_TENSOR}, {"tensor", TENSOR},
        {"int8", INT8}, {"uint8", UINT8}, {"int32", INT32}, {"int64", INT64},
        {"fp16", FP16}, {"fp32", FP32}, {"bf16", BF16},
        {"int4", INT4}, {"fp64", FP64},
        {"onnx", ONNX}, {"engine", ENGINE}, {"torchscript", TORCHSCRIPT},
        {"openvino_ir", OPENVINO_IR}, {"gguf", GGUF},
        {"tensorrt", TENSORRT}, {"onnxruntime_tensorrt", ONNXRUNTIME_TENSORRT},
        {"onnxruntime_cuda", ONNXRUNTIME_CUDA}, {"onnxruntime_cpu", ONNXRUNTIME_CPU},
        {"openvino", OPENVINO}, {"libtorch", LIBTORCH}, {"llamacpp", LLAMACPP},
        {"fallback", FALLBACK},
        {"MQ1", MQ1}, {"MQ2", MQ2}, {"MQ3", MQ3}, {"MQ4", MQ4},
        {"DQ1", DQ1}, {"DQ2", DQ2}, {"DQ3", DQ3}, {"DQ4", DQ4},
        {"location", LOCATION}, {"ci_cd", CI_CD}, {"thirdparty", THIRDPARTY},
        {"accelerator", ACCELERATOR}, {"compute", COMPUTE}, {"storage", STORAGE},
        {"network", NETWORK},
        {"int", INT}, {"float", FLOAT}, {"float64", DOUBLE},
        {"string", STRING}, {"bool", BOOL}, {"void", VOID},
        {"loop", LOOP}, {"while", WHILE}, {"if", IF}, {"else", ELSE},
        {"goto", GOTO}, {"print", PRINT}, {"read", READ}, {"break", BREAK},
    };
    if (std::strcmp(text, "greenai") == 0) {
        yylval.string_val = shorthand_strdup_token(text);
        return GREENAI_REPORT_BUILTIN;
    }
    if (std::strcmp(text, "ai_infer") == 0 || std::strcmp(text, "aiinfer") == 0) {
        yylval.string_val = shorthand_strdup_token(text);
        return AI_INFER_BUILTIN;
    }
    for (const auto &entry : kKeywords) {
        if (std::strcmp(text, entry.name) == 0) return entry.token;
    }
    return 0;
}
%}

C3NAME [a-zA-Z_][a-zA-Z0-9_]*
C3GAP [ \t\r\n]+
C3OPTGAP [ \t\r\n]*

%%

"package" return PACKAGE;
"module" return MODULE;
"import" return IMPORT;
"as" return AS;
"def" return DEF;
"double" return DOUBLE;
"return" return RETURN;
"continue" return CONTINUE;
"true" return TRUE;
"false" return FALSE;
"model" return MODEL;
"format" return FORMAT;
"path" return PATH;
"task" return TASK;
"precision" return PRECISION;
"input_shape" return INPUT_SHAPE;
"output_shape" return OUTPUT_SHAPE;
"backend_preference" return BACKEND_PREFERENCE;
"compact" return COMPACT;
"quality_guardrail" return QUALITY_GUARDRAIL;
"certification_profile"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return CERTIFICATION_PROFILE;
"certification"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return CERTIFICATION;
"workload"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return WORKLOAD;
"measurement_plan"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return MEASUREMENT_PLAN;
"ai_lifecycle"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return AI_LIFECYCLE;
"rag_pipeline"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return RAG_PIPELINE;
"token_budget"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return TOKEN_BUDGET;
"model_routing"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return MODEL_ROUTING;
"guardrails"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return GUARDRAILS;
"greenai_contract" return GREENAI_CONTRACT_T;
"greenai" {
    if (!shorthand_accept_token_size()) return ETOK;
    yylval.string_val = shorthand_strdup_token(yytext);
    return GREENAI_REPORT_BUILTIN;
}
"ai_infer"|"aiinfer" {
    if (!shorthand_accept_token_size()) return ETOK;
    yylval.string_val = shorthand_strdup_token(yytext);
    return AI_INFER_BUILTIN;
}
"functional_unit" return FUNCTIONAL_UNIT;
"success_criteria" return SUCCESS_CRITERIA;
"boundary" return BOUNDARY;
"measurement_quality" return MEASUREMENT_QUALITY;
"data_quality" return DATA_QUALITY;
"carbon_factor" return CARBON_FACTOR;
"energy_budget_j" return ENERGY_BUDGET_J;
"carbon_budget_gco2e" return CARBON_BUDGET_GCO2E;
"evidence_retention" return EVIDENCE_RETENTION;
"claims_mode" return CLAIMS_MODE;
"evidence_only" return EVIDENCE_ONLY;
"greenai_measure" return GREENAI_MEASURE;
"infer" return INFER;
"load_tensor" return LOAD_TENSOR;
"tensor" return TENSOR;
"int8" return INT8;
"uint8" return UINT8;
"int32" return INT32;
"int64" return INT64;
"fp16" return FP16;
"fp32" return FP32;
"bf16" return BF16;
"int4" return INT4;
"fp64" return FP64;
"onnx" return ONNX;
"engine" return ENGINE;
"torchscript" return TORCHSCRIPT;
"openvino_ir" return OPENVINO_IR;
"gguf" return GGUF;
"tensorrt" return TENSORRT;
"onnxruntime_tensorrt" return ONNXRUNTIME_TENSORRT;
"onnxruntime_cuda" return ONNXRUNTIME_CUDA;
"onnxruntime_cpu" return ONNXRUNTIME_CPU;
"openvino" return OPENVINO;
"libtorch" return LIBTORCH;
"llamacpp" return LLAMACPP;
"fallback" return FALLBACK;
"MQ1" return MQ1;
"MQ2" return MQ2;
"MQ3" return MQ3;
"MQ4" return MQ4;
"DQ1" return DQ1;
"DQ2" return DQ2;
"DQ3" return DQ3;
"DQ4" return DQ4;
"location" return LOCATION;
"ci_cd" return CI_CD;
"thirdparty" return THIRDPARTY;
"accelerator" return ACCELERATOR;
"compute" return COMPUTE;
"storage" return STORAGE;
"network" return NETWORK;
"int"/{C3OPTGAP}\( return INT_CAST;
"float"/{C3OPTGAP}\( return FLOAT_CAST;
"int" return INT;
"float" return FLOAT;
"float64" return DOUBLE;
"string" return STRING;
"bool" return BOOL;
"void" return VOID;
"record"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return RECORD;
"enum"/{C3GAP}{C3NAME}{C3OPTGAP}\{ return ENUM;
"option"/{C3GAP}{C3NAME}{C3OPTGAP}< return OPTION;
"result"/{C3GAP}{C3NAME}{C3OPTGAP}< return RESULT;
"slice"/{C3GAP}{C3NAME}{C3OPTGAP}< return SLICE;
"loop" return LOOP;
"while" return WHILE;
"if" return IF;
"else" return ELSE;
"goto" return GOTO;
"print" return PRINT;
"read" return READ;
"break" return BREAK;
"+" return '+';
"-" return '-';
"*" return '*';
"//"[^\n]* ;
"#"[^\n]* ;
"/*"([^*]|\*+[^*/])*"*/" ;
"/*"([^*]|\*+[^*/])* {
    return shorthand_scanner_failure(
        shorthand::diagnostics::ScannerUnterminatedComment,
        "unterminated block comment");
}
"/" return '/';
"%" return '%';
";" return ';';
"," return ',';
":" return ':';
"." return '.';
"{" {
    if (!shorthand::parser::enterDelimiter()) {
        shorthand_emit_guard_failure();
        return ETOK;
    }
    return '{';
}
"}" { shorthand::parser::leaveDelimiter(); return '}'; }
"=" return '=';
"[" {
    if (!shorthand::parser::enterDelimiter()) {
        shorthand_emit_guard_failure();
        return ETOK;
    }
    return '[';
}
"]" { shorthand::parser::leaveDelimiter(); return ']'; }
"->" { return ARROW; }
"(" {
    if (!shorthand::parser::enterDelimiter()) {
        shorthand_emit_guard_failure();
        return ETOK;
    }
    return '(';
}
")" { shorthand::parser::leaveDelimiter(); return ')'; }
"<" return LESS;
">" return GREATER;
"<=" return LESS_OR_EQUAL;
">=" return GREATER_OR_EQUAL;
"==" return EQUAL;
"!=" return NOT_EQUAL;
"!" return '!';
"||" return OR;
"&&" return AND;

[0-9]+"."[0-9]+ {
    if (!shorthand_accept_token_size()) return ETOK;
    errno = 0;
    char *end = nullptr;
    const double value = std::strtod(yytext, &end);
    if (errno == ERANGE || end != yytext + yyleng || !std::isfinite(value)) {
        return shorthand_scanner_failure(
            shorthand::diagnostics::ScannerNumericLiteralOverflow,
            "floating-point literal out of range");
    }
    yylval.float_val = value;
    return FLOAT_LITERAL;
}
[0-9][0-9]* {
    if (!shorthand_accept_token_size()) return ETOK;
    errno = 0;
    char *int_end = nullptr;
    const long long parsed_int = std::strtoll(yytext, &int_end, 10);
    const bool int_range_error = (errno == ERANGE || int_end != yytext + yyleng);

    errno = 0;
    char *tensor_end = nullptr;
    const double tensor_val = std::strtod(yytext, &tensor_end);
    const bool tensor_range_error =
        (errno == ERANGE || tensor_end != yytext + yyleng || !std::isfinite(tensor_val));

    if (tensor_range_error) {
        return shorthand_scanner_failure(
            shorthand::diagnostics::ScannerNumericLiteralOverflow,
            "integer literal out of 32-bit signed range");
    }

    constexpr long long kInt32Max = std::numeric_limits<std::int32_t>::max();
    constexpr long long kInt32MinMagnitude = kInt32Max + 1LL;
    const bool overflows_int32 =
        (int_range_error || parsed_int < 0 || parsed_int > kInt32MinMagnitude);
    const bool exceeds_int32_max = (!overflows_int32 && parsed_int > kInt32Max);
    const int legacy_val = overflows_int32
        ? 0
        : (exceeds_int32_max
            ? std::numeric_limits<std::int32_t>::min()
            : static_cast<int>(parsed_int));
    yylval.integer_token = {legacy_val, tensor_val, exceeds_int32_max, overflows_int32};
    fprintf(flex_output, "integer literal: %s\n", yytext);
    return INT_LITERAL;
}
{C3NAME}/{C3GAP}{C3NAME} {
    if (!shorthand_accept_token_size()) return ETOK;
    if (int keyword_token = shorthand_lookup_keyword(yytext)) return keyword_token;
    yylval.string_val = shorthand_strdup_token(yytext);
    fprintf(flex_output, "type_identifier: %s\n", yytext);
    return TYPE_IDENTIFIER;
}
[a-zA-Z_][a-zA-Z0-9_]* {
    if (!shorthand_accept_token_size()) return ETOK;
    yylval.string_val = shorthand_strdup_token(yytext);
    fprintf(flex_output, "identifier: %s\n", yytext);
    return IDENTIFIER;
}
\"(\\.|[^\"\\\n])*\" {
    if (!shorthand_accept_token_size()) return ETOK;
    yylval.string_val = shorthand_strdup_token(yytext);
    fprintf(flex_output, "string literal: %s\n", yytext);
    return STRING_LITERAL;
}
\"(\\.|[^\"\\\n])* {
    if (!shorthand_accept_token_size()) return ETOK;
    return shorthand_scanner_failure(
        shorthand::diagnostics::ScannerUnterminatedString,
        "unterminated string literal");
}
[ \t\r\n]+ { }
. {
    const unsigned char ch = static_cast<unsigned char>(yytext[0]);
    const unsigned int value = ch;
    char message[64];
    if (ch >= 0x20 && ch <= 0x7E) {
        std::snprintf(message, sizeof(message), "unexpected character '%c' (0x%02X)", static_cast<char>(ch), value);
    } else {
        std::snprintf(message, sizeof(message), "unexpected byte 0x%02X", value);
    }
    fprintf(flex_output, "Unexpected token encountered: %s\n", yytext);
    return shorthand_scanner_failure(
        shorthand::diagnostics::ScannerUnexpectedCharacter,
        message);
}

%%
