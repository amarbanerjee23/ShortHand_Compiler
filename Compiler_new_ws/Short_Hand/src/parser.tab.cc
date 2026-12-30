/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "scanner_parser/parser.yy"

#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include "./ast/AST.h"
#include "./ast/ModuleAST.h"
#include "./ast/SourceRange.h"
#include "./parser/ParseSession.h"
#include "./parser/ParserLimits.h"
#include "./visitors/DiagnosticCodes.h"
#include "./visitors/Diagnostics.h"
#include <vector>
#include <charconv>
#include <limits>
#include <string>
#include <unordered_set>
static ModelDeclarationData current_model;
static GreenAIContractData current_contract;
static GreenAIMeasurementData current_measure;
static C3EcoDeclarationData current_c3eco;
static std::string current_module_path;
static std::string current_import_alias;
using namespace std;
extern "C" int yylex();
extern "C" int yyparse();
extern "C" void yyerror(char const *s);
extern "C" int yywrap(void){return 1;}
extern "C" int yydebug;
extern "C" void shorthand_release_scanner_strings_from(std::size_t checkpoint);
extern union _NODE_ yylval;
extern class AST_PROGRAM * main_program;
extern class AST_MODULE_PREAMBLE * main_module_preamble;
extern const char *shorthand_source_path;

#line 106 "parser.tab.cc"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "parser.tab.hh"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_ETOK = 3,                       /* "invalid token"  */
  YYSYMBOL_OR = 4,                         /* "'||'"  */
  YYSYMBOL_AND = 5,                        /* "'&&'"  */
  YYSYMBOL_EQUAL = 6,                      /* "'=='"  */
  YYSYMBOL_NOT_EQUAL = 7,                  /* "'!='"  */
  YYSYMBOL_LESS = 8,                       /* "'<'"  */
  YYSYMBOL_LESS_OR_EQUAL = 9,              /* "'<='"  */
  YYSYMBOL_GREATER = 10,                   /* "'>'"  */
  YYSYMBOL_GREATER_OR_EQUAL = 11,          /* "'>='"  */
  YYSYMBOL_ARROW = 12,                     /* "'->'"  */
  YYSYMBOL_13_ = 13,                       /* '='  */
  YYSYMBOL_14_ = 14,                       /* '+'  */
  YYSYMBOL_15_ = 15,                       /* '-'  */
  YYSYMBOL_16_ = 16,                       /* '*'  */
  YYSYMBOL_17_ = 17,                       /* '/'  */
  YYSYMBOL_18_ = 18,                       /* '%'  */
  YYSYMBOL_UMINUS = 19,                    /* UMINUS  */
  YYSYMBOL_STRING_LITERAL = 20,            /* "string literal"  */
  YYSYMBOL_IDENTIFIER = 21,                /* "identifier"  */
  YYSYMBOL_AI_INFER_BUILTIN = 22,          /* "'ai_infer'"  */
  YYSYMBOL_GREENAI_REPORT_BUILTIN = 23,    /* "'greenai'"  */
  YYSYMBOL_INT_LITERAL = 24,               /* "integer literal"  */
  YYSYMBOL_FLOAT_LITERAL = 25,             /* "float literal"  */
  YYSYMBOL_READ = 26,                      /* "'read'"  */
  YYSYMBOL_PRINT = 27,                     /* "'print'"  */
  YYSYMBOL_GOTO = 28,                      /* "'goto'"  */
  YYSYMBOL_BREAK = 29,                     /* "'break'"  */
  YYSYMBOL_WHILE = 30,                     /* "'while'"  */
  YYSYMBOL_LOOP = 31,                      /* "'loop'"  */
  YYSYMBOL_ELSE = 32,                      /* "'else'"  */
  YYSYMBOL_IF = 33,                        /* "'if'"  */
  YYSYMBOL_DEF = 34,                       /* "'def'"  */
  YYSYMBOL_LOAD_TENSOR = 35,               /* "'load_tensor'"  */
  YYSYMBOL_INT = 36,                       /* "'int'"  */
  YYSYMBOL_FLOAT = 37,                     /* "'float'"  */
  YYSYMBOL_STRING = 38,                    /* "'string'"  */
  YYSYMBOL_VOID = 39,                      /* "'void'"  */
  YYSYMBOL_BOOL = 40,                      /* "'bool'"  */
  YYSYMBOL_DOUBLE = 41,                    /* "'double'"  */
  YYSYMBOL_RETURN = 42,                    /* "'return'"  */
  YYSYMBOL_CONTINUE = 43,                  /* "'continue'"  */
  YYSYMBOL_TRUE = 44,                      /* "'true'"  */
  YYSYMBOL_FALSE = 45,                     /* "'false'"  */
  YYSYMBOL_PACKAGE = 46,                   /* "'package'"  */
  YYSYMBOL_MODULE = 47,                    /* "'module'"  */
  YYSYMBOL_IMPORT = 48,                    /* "'import'"  */
  YYSYMBOL_AS = 49,                        /* "'as'"  */
  YYSYMBOL_MODEL = 50,                     /* "'model'"  */
  YYSYMBOL_FORMAT = 51,                    /* "'format'"  */
  YYSYMBOL_PATH = 52,                      /* "'path'"  */
  YYSYMBOL_TASK = 53,                      /* "'task'"  */
  YYSYMBOL_PRECISION = 54,                 /* "'precision'"  */
  YYSYMBOL_INPUT_SHAPE = 55,               /* "'input_shape'"  */
  YYSYMBOL_OUTPUT_SHAPE = 56,              /* "'output_shape'"  */
  YYSYMBOL_BACKEND_PREFERENCE = 57,        /* "'backend_preference'"  */
  YYSYMBOL_COMPACT = 58,                   /* "'compact'"  */
  YYSYMBOL_QUALITY_GUARDRAIL = 59,         /* "'quality_guardrail'"  */
  YYSYMBOL_GREENAI_CONTRACT_T = 60,        /* "'greenai_contract'"  */
  YYSYMBOL_FUNCTIONAL_UNIT = 61,           /* "'functional_unit'"  */
  YYSYMBOL_SUCCESS_CRITERIA = 62,          /* "'success_criteria'"  */
  YYSYMBOL_BOUNDARY = 63,                  /* "'boundary'"  */
  YYSYMBOL_MEASUREMENT_QUALITY = 64,       /* "'measurement_quality'"  */
  YYSYMBOL_DATA_QUALITY = 65,              /* "'data_quality'"  */
  YYSYMBOL_CARBON_FACTOR = 66,             /* "'carbon_factor'"  */
  YYSYMBOL_ENERGY_BUDGET_J = 67,           /* "'energy_budget_j'"  */
  YYSYMBOL_CARBON_BUDGET_GCO2E = 68,       /* "'carbon_budget_gco2e'"  */
  YYSYMBOL_EVIDENCE_RETENTION = 69,        /* "'evidence_retention'"  */
  YYSYMBOL_CLAIMS_MODE = 70,               /* "'claims_mode'"  */
  YYSYMBOL_EVIDENCE_ONLY = 71,             /* "'evidence_only'"  */
  YYSYMBOL_GREENAI_MEASURE = 72,           /* "'greenai_measure'"  */
  YYSYMBOL_INFER = 73,                     /* "'infer'"  */
  YYSYMBOL_TENSOR = 74,                    /* "'tensor'"  */
  YYSYMBOL_CERTIFICATION_PROFILE = 75,     /* "'certification_profile'"  */
  YYSYMBOL_CERTIFICATION = 76,             /* "'certification'"  */
  YYSYMBOL_WORKLOAD = 77,                  /* "'workload'"  */
  YYSYMBOL_MEASUREMENT_PLAN = 78,          /* "'measurement_plan'"  */
  YYSYMBOL_AI_LIFECYCLE = 79,              /* "'ai_lifecycle'"  */
  YYSYMBOL_RAG_PIPELINE = 80,              /* "'rag_pipeline'"  */
  YYSYMBOL_TOKEN_BUDGET = 81,              /* "'token_budget'"  */
  YYSYMBOL_MODEL_ROUTING = 82,             /* "'model_routing'"  */
  YYSYMBOL_GUARDRAILS = 83,                /* "'guardrails'"  */
  YYSYMBOL_INT8 = 84,                      /* "'int8'"  */
  YYSYMBOL_UINT8 = 85,                     /* "'uint8'"  */
  YYSYMBOL_INT32 = 86,                     /* "'int32'"  */
  YYSYMBOL_INT64 = 87,                     /* "'int64'"  */
  YYSYMBOL_FP16 = 88,                      /* "'fp16'"  */
  YYSYMBOL_FP32 = 89,                      /* "'fp32'"  */
  YYSYMBOL_BF16 = 90,                      /* "'bf16'"  */
  YYSYMBOL_INT4 = 91,                      /* "'int4'"  */
  YYSYMBOL_FP64 = 92,                      /* "'fp64'"  */
  YYSYMBOL_ONNX = 93,                      /* "'onnx'"  */
  YYSYMBOL_ENGINE = 94,                    /* "'engine'"  */
  YYSYMBOL_TORCHSCRIPT = 95,               /* "'torchscript'"  */
  YYSYMBOL_OPENVINO_IR = 96,               /* "'openvino_ir'"  */
  YYSYMBOL_GGUF = 97,                      /* "'gguf'"  */
  YYSYMBOL_TENSORRT = 98,                  /* "'tensorrt'"  */
  YYSYMBOL_ONNXRUNTIME_TENSORRT = 99,      /* "'onnxruntime_tensorrt'"  */
  YYSYMBOL_ONNXRUNTIME_CUDA = 100,         /* "'onnxruntime_cuda'"  */
  YYSYMBOL_ONNXRUNTIME_CPU = 101,          /* "'onnxruntime_cpu'"  */
  YYSYMBOL_OPENVINO = 102,                 /* "'openvino'"  */
  YYSYMBOL_LIBTORCH = 103,                 /* "'libtorch'"  */
  YYSYMBOL_LLAMACPP = 104,                 /* "'llamacpp'"  */
  YYSYMBOL_FALLBACK = 105,                 /* "'fallback'"  */
  YYSYMBOL_MQ1 = 106,                      /* "'MQ1'"  */
  YYSYMBOL_MQ2 = 107,                      /* "'MQ2'"  */
  YYSYMBOL_MQ3 = 108,                      /* "'MQ3'"  */
  YYSYMBOL_MQ4 = 109,                      /* "'MQ4'"  */
  YYSYMBOL_DQ1 = 110,                      /* "'DQ1'"  */
  YYSYMBOL_DQ2 = 111,                      /* "'DQ2'"  */
  YYSYMBOL_DQ3 = 112,                      /* "'DQ3'"  */
  YYSYMBOL_DQ4 = 113,                      /* "'DQ4'"  */
  YYSYMBOL_LOCATION = 114,                 /* "'location'"  */
  YYSYMBOL_CI_CD = 115,                    /* "'ci_cd'"  */
  YYSYMBOL_THIRDPARTY = 116,               /* "'thirdparty'"  */
  YYSYMBOL_ACCELERATOR = 117,              /* "'accelerator'"  */
  YYSYMBOL_COMPUTE = 118,                  /* "'compute'"  */
  YYSYMBOL_STORAGE = 119,                  /* "'storage'"  */
  YYSYMBOL_NETWORK = 120,                  /* "'network'"  */
  YYSYMBOL_121_ = 121,                     /* ';'  */
  YYSYMBOL_122_ = 122,                     /* '.'  */
  YYSYMBOL_123_ = 123,                     /* '('  */
  YYSYMBOL_124_ = 124,                     /* ')'  */
  YYSYMBOL_125_ = 125,                     /* ','  */
  YYSYMBOL_126_ = 126,                     /* '['  */
  YYSYMBOL_127_ = 127,                     /* ']'  */
  YYSYMBOL_128_ = 128,                     /* '{'  */
  YYSYMBOL_129_ = 129,                     /* '}'  */
  YYSYMBOL_130_ = 130,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 131,                 /* $accept  */
  YYSYMBOL_PROGRAMME_RULE = 132,           /* PROGRAMME_RULE  */
  YYSYMBOL_MODULE_PREAMBLE_RULE = 133,     /* MODULE_PREAMBLE_RULE  */
  YYSYMBOL_PACKAGE_DECLARATION = 134,      /* PACKAGE_DECLARATION  */
  YYSYMBOL_MODULE_DECLARATION = 135,       /* MODULE_DECLARATION  */
  YYSYMBOL_IMPORT_DECLARATION = 136,       /* IMPORT_DECLARATION  */
  YYSYMBOL_MODULE_PATH = 137,              /* MODULE_PATH  */
  YYSYMBOL_IMPORT_ALIAS_OPT = 138,         /* IMPORT_ALIAS_OPT  */
  YYSYMBOL_FUNCTION_LIST_RULE = 139,       /* FUNCTION_LIST_RULE  */
  YYSYMBOL_FUNCTION_RULE = 140,            /* FUNCTION_RULE  */
  YYSYMBOL_FUNCTION_PARAMETER_LIST_RULE = 141, /* FUNCTION_PARAMETER_LIST_RULE  */
  YYSYMBOL_DECLARATION_STATEMENT_LIST_RULE = 142, /* DECLARATION_STATEMENT_LIST_RULE  */
  YYSYMBOL_ShortType = 143,                /* ShortType  */
  YYSYMBOL_DECLARATION_STATEMENT_RULE = 144, /* DECLARATION_STATEMENT_RULE  */
  YYSYMBOL_DECLARATION_VARIABLE_LIST_RULE = 145, /* DECLARATION_VARIABLE_LIST_RULE  */
  YYSYMBOL_LOGIC_BLOCK = 146,              /* LOGIC_BLOCK  */
  YYSYMBOL_TOP_LEVEL_STATEMENT_LIST_RULE = 147, /* TOP_LEVEL_STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_BLOCK_RULE = 148,     /* STATEMENT_BLOCK_RULE  */
  YYSYMBOL_STATEMENT_LIST_RULE = 149,      /* STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_RULE = 150,           /* STATEMENT_RULE  */
  YYSYMBOL_EXECUTABLE_STATEMENT_RULE = 151, /* EXECUTABLE_STATEMENT_RULE  */
  YYSYMBOL_RETURN_STATEMENT = 152,         /* RETURN_STATEMENT  */
  YYSYMBOL_INFER_STATEMENT = 153,          /* INFER_STATEMENT  */
  YYSYMBOL_INFER_TENSOR_LIST = 154,        /* INFER_TENSOR_LIST  */
  YYSYMBOL_INFER_MULTI_TENSOR_LIST = 155,  /* INFER_MULTI_TENSOR_LIST  */
  YYSYMBOL_INFER_OUTPUT_LIST = 156,        /* INFER_OUTPUT_LIST  */
  YYSYMBOL_LOAD_TENSOR_STATEMENT = 157,    /* LOAD_TENSOR_STATEMENT  */
  YYSYMBOL_TENSOR_DECLARATION = 158,       /* TENSOR_DECLARATION  */
  YYSYMBOL_TENSOR_INITIALIZER = 159,       /* TENSOR_INITIALIZER  */
  YYSYMBOL_TENSOR_VALUES = 160,            /* TENSOR_VALUES  */
  YYSYMBOL_TENSOR_NUMBER = 161,            /* TENSOR_NUMBER  */
  YYSYMBOL_MODEL_DECLARATION = 162,        /* MODEL_DECLARATION  */
  YYSYMBOL_163_1 = 163,                    /* $@1  */
  YYSYMBOL_MODEL_FIELD_LIST = 164,         /* MODEL_FIELD_LIST  */
  YYSYMBOL_MODEL_FIELD = 165,              /* MODEL_FIELD  */
  YYSYMBOL_BACKEND_LIST = 166,             /* BACKEND_LIST  */
  YYSYMBOL_GREENAI_CONTRACT = 167,         /* GREENAI_CONTRACT  */
  YYSYMBOL_168_2 = 168,                    /* $@2  */
  YYSYMBOL_CONTRACT_FIELD_LIST = 169,      /* CONTRACT_FIELD_LIST  */
  YYSYMBOL_CONTRACT_FIELD = 170,           /* CONTRACT_FIELD  */
  YYSYMBOL_BOUNDARY_LIST = 171,            /* BOUNDARY_LIST  */
  YYSYMBOL_GREENAI_MEASUREMENT = 172,      /* GREENAI_MEASUREMENT  */
  YYSYMBOL_173_3 = 173,                    /* $@3  */
  YYSYMBOL_MEASURE_FIELD_LIST = 174,       /* MEASURE_FIELD_LIST  */
  YYSYMBOL_MEASURE_FIELD = 175,            /* MEASURE_FIELD  */
  YYSYMBOL_C3ECO_DECLARATION = 176,        /* C3ECO_DECLARATION  */
  YYSYMBOL_177_4 = 177,                    /* $@4  */
  YYSYMBOL_178_5 = 178,                    /* $@5  */
  YYSYMBOL_179_6 = 179,                    /* $@6  */
  YYSYMBOL_180_7 = 180,                    /* $@7  */
  YYSYMBOL_181_8 = 181,                    /* $@8  */
  YYSYMBOL_182_9 = 182,                    /* $@9  */
  YYSYMBOL_183_10 = 183,                   /* $@10  */
  YYSYMBOL_184_11 = 184,                   /* $@11  */
  YYSYMBOL_185_12 = 185,                   /* $@12  */
  YYSYMBOL_186_13 = 186,                   /* $@13  */
  YYSYMBOL_187_14 = 187,                   /* $@14  */
  YYSYMBOL_C3ECO_FIELD_LIST = 188,         /* C3ECO_FIELD_LIST  */
  YYSYMBOL_C3ECO_FIELD = 189,              /* C3ECO_FIELD  */
  YYSYMBOL_C3ECO_FIELD_NAME = 190,         /* C3ECO_FIELD_NAME  */
  YYSYMBOL_C3ECO_IDENTIFIER_VALUE = 191,   /* C3ECO_IDENTIFIER_VALUE  */
  YYSYMBOL_FORMAT_NAME = 192,              /* FORMAT_NAME  */
  YYSYMBOL_PRECISION_NAME = 193,           /* PRECISION_NAME  */
  YYSYMBOL_BACKEND_NAME = 194,             /* BACKEND_NAME  */
  YYSYMBOL_MQ_NAME = 195,                  /* MQ_NAME  */
  YYSYMBOL_DQ_NAME = 196,                  /* DQ_NAME  */
  YYSYMBOL_BOUNDARY_NAME = 197,            /* BOUNDARY_NAME  */
  YYSYMBOL_AI_INFER_RULE = 198,            /* AI_INFER_RULE  */
  YYSYMBOL_GREENAI_REPORT_RULE = 199,      /* GREENAI_REPORT_RULE  */
  YYSYMBOL_EXPRESSION_RULE = 200,          /* EXPRESSION_RULE  */
  YYSYMBOL_EXPRESSION_LIST_OPT = 201,      /* EXPRESSION_LIST_OPT  */
  YYSYMBOL_EXPRESSION_LIST_RULE = 202,     /* EXPRESSION_LIST_RULE  */
  YYSYMBOL_VARIABLE_RULE = 203,            /* VARIABLE_RULE  */
  YYSYMBOL_READ_VARIABLE_LIST_RULE = 204,  /* READ_VARIABLE_LIST_RULE  */
  YYSYMBOL_PRINT_VARIABLE_LIST_RULE = 205  /* PRINT_VARIABLE_LIST_RULE  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;



/* Unqualified %code blocks.  */
#line 39 "scanner_parser/parser.yy"

struct ShorthandParserAllocation {
    void *pointer;
    void (*destroy)(void *);
};

class ShorthandParserAllocationRegistry {
private:
    vector<ShorthandParserAllocation> allocations;
    unordered_set<void *> tracked;

public:
    template <typename T>
    T *track(T *node) {
        if (node == nullptr) return node;
        if (tracked.insert(static_cast<void *>(node)).second) {
            allocations.push_back(
                ShorthandParserAllocation{
                    static_cast<void *>(node),
                    [](void *pointer) { delete static_cast<T *>(pointer); }});
        }
        return node;
    }

    std::size_t size() const { return allocations.size(); }

    void releaseFrom(std::size_t checkpoint) {
        while (allocations.size() > checkpoint) {
            const ShorthandParserAllocation allocation = allocations.back();
            allocations.pop_back();
            shorthand_erase_ast_source_range(allocation.pointer);
            tracked.erase(allocation.pointer);
            allocation.destroy(allocation.pointer);
        }
    }

    ~ShorthandParserAllocationRegistry() {
        releaseFrom(0);
        main_program = nullptr;
        main_module_preamble = nullptr;
    }
};

static ShorthandParserAllocationRegistry &shorthand_parser_allocation_registry() {
    static ShorthandParserAllocationRegistry registry;
    return registry;
}

shorthand::parser::ParseSession::ParseSession()
    : checkpoint_(shorthand_parser_allocation_registry().size()),
      scanner_checkpoint_(shorthand::parser::liveScannerStringCount()),
      previous_program_(main_program), previous_preamble_(main_module_preamble) {
    main_program = nullptr;
    main_module_preamble = nullptr;
}

shorthand::parser::ParseSession::~ParseSession() {
    shorthand_parser_allocation_registry().releaseFrom(checkpoint_);
    shorthand_release_scanner_strings_from(scanner_checkpoint_);
    main_program = previous_program_;
    main_module_preamble = previous_preamble_;
}

std::size_t shorthand::parser::liveParserAllocationCount() {
    return shorthand_parser_allocation_registry().size();
}

template <typename T>
static T *shorthand_track_parser_node(T *node) {
    return shorthand_parser_allocation_registry().track(node);
}

static SourceRange shorthand_range(const YYLTYPE &loc) {
    SourceRange range;
    range.begin.line = loc.first_line;
    range.begin.column = loc.first_column;
    range.end.line = loc.last_line;
    range.end.column = loc.last_column;
    return range;
}

static void shorthand_parser_diagnostic(const char *code,
                                        const char *message,
                                        const YYLTYPE &loc) {
    const char *path = (shorthand_source_path == nullptr || *shorthand_source_path == '\0')
                           ? "<input>"
                           : shorthand_source_path;
    SourceRange range = shorthand_range(loc);
    if (!range.valid()) {
        range.begin.line = range.end.line = 1;
        range.begin.column = range.end.column = 1;
    }
    Diagnostics diagnostics;
    diagnostics.setSourceFile(path);
    diagnostics.errorAtRange(range,
                             code == nullptr ? "" : code,
                             message == nullptr ? "syntax error" : message);
    diagnostics.print();
}

template <typename T>
static T *located(T *node, const YYLTYPE &loc) {
    shorthand_track_parser_node(node);
    shorthand_set_ast_source_range(node, shorthand_range(loc));
    return node;
}

static AST_MODULE_PREAMBLE *shorthand_ensure_module_preamble(const YYLTYPE &loc) {
    if (main_module_preamble == nullptr) {
        const char *path = shorthand_source_path == nullptr ? "<input>" : shorthand_source_path;
        main_module_preamble = shorthand_track_parser_node(new AST_MODULE_PREAMBLE(path));
        shorthand_set_ast_source_range(main_module_preamble, shorthand_range(loc));
    }
    return main_module_preamble;
}

static void shorthand_begin_c3eco(C3EcoDeclarationKind kind, const char *name) {
    current_c3eco = C3EcoDeclarationData();
    current_c3eco.kind = kind;
    current_c3eco.name = name == nullptr ? "" : std::string(name);
}

static std::string shorthand_unquote(const char *value) {
    if (value == nullptr) return "";
    std::string text(value);
    if (text.size() >= 2 && text.front() == '"' && text.back() == '"')
        return text.substr(1, text.size() - 2);
    return text;
}

static void shorthand_add_c3eco_field(const char *name,
                                      C3EcoValueKind kind,
                                      const std::string &value) {
    const std::string field_name = name == nullptr ? "" : std::string(name);
    for (auto &field : current_c3eco.fields) {
        if (field.name == field_name) {
            field.values.push_back({kind, value});
            return;
        }
    }
    C3EcoFieldData field;
    field.name = field_name;
    field.values.push_back({kind, value});
    current_c3eco.fields.push_back(field);
}

static std::string shorthand_decimal_text(double value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.15g", value);
    return std::string(buffer);
}

#line 499 "parser.tab.cc"

#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int16 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL \
             && defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  3
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   1006

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  131
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  75
/* YYNRULES -- Number of rules.  */
#define YYNRULES  250
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  520

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   369


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,    18,     2,     2,
     123,   124,    16,    14,   125,    15,   122,    17,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   130,   121,
       2,    13,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   126,     2,   127,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   128,     2,   129,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,    88,    89,    90,
      91,    92,    93,    94,    95,    96,    97,    98,    99,   100,
     101,   102,   103,   104,   105,   106,   107,   108,   109,   110,
     111,   112,   113,   114,   115,   116,   117,   118,   119,   120
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   255,   255,   270,   271,   272,   273,   275,   291,   307,
     329,   330,   333,   334,   337,   338,   340,   344,   345,   348,
     349,   351,   351,   351,   351,   351,   351,   353,   356,   357,
     358,   359,   360,   369,   371,   372,   373,   375,   376,   379,
     380,   383,   384,   385,   386,   387,   388,   389,   390,   391,
     392,   393,   394,   395,   396,   397,   398,   399,   400,   401,
     402,   403,   404,   405,   406,   407,   408,   411,   412,   415,
     416,   417,   418,   419,   420,   422,   423,   425,   426,   428,
     429,   432,   433,   434,   435,   437,   457,   458,   459,   460,
     461,   465,   466,   467,   468,   469,   470,   472,   472,   473,
     473,   474,   474,   474,   474,   474,   474,   474,   474,   474,
     474,   475,   475,   477,   477,   478,   478,   479,   479,   479,
     479,   479,   479,   479,   479,   479,   479,   479,   480,   480,
     482,   482,   483,   483,   484,   484,   487,   487,   488,   488,
     489,   489,   490,   490,   491,   491,   492,   492,   493,   493,
     494,   494,   495,   495,   496,   496,   497,   497,   498,   498,
     500,   501,   502,   503,   504,   505,   507,   508,   509,   510,
     511,   512,   515,   516,   517,   518,   519,   520,   521,   523,
     523,   523,   523,   523,   524,   524,   524,   524,   524,   524,
     524,   524,   524,   524,   524,   525,   525,   525,   525,   525,
     525,   525,   525,   526,   526,   526,   526,   527,   527,   527,
     527,   528,   528,   528,   528,   528,   528,   530,   539,   549,
     550,   551,   552,   553,   554,   555,   556,   557,   558,   559,
     560,   561,   562,   563,   564,   565,   566,   567,   568,   569,
     570,   573,   574,   577,   578,   581,   582,   585,   586,   589,
     590
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  static const char *const yy_sname[] =
  {
  "end of file", "error", "invalid token", "invalid token", "'||'",
  "'&&'", "'=='", "'!='", "'<'", "'<='", "'>'", "'>='", "'->'", "'='",
  "'+'", "'-'", "'*'", "'/'", "'%'", "UMINUS", "string literal",
  "identifier", "'ai_infer'", "'greenai'", "integer literal",
  "float literal", "'read'", "'print'", "'goto'", "'break'", "'while'",
  "'loop'", "'else'", "'if'", "'def'", "'load_tensor'", "'int'", "'float'",
  "'string'", "'void'", "'bool'", "'double'", "'return'", "'continue'",
  "'true'", "'false'", "'package'", "'module'", "'import'", "'as'",
  "'model'", "'format'", "'path'", "'task'", "'precision'",
  "'input_shape'", "'output_shape'", "'backend_preference'", "'compact'",
  "'quality_guardrail'", "'greenai_contract'", "'functional_unit'",
  "'success_criteria'", "'boundary'", "'measurement_quality'",
  "'data_quality'", "'carbon_factor'", "'energy_budget_j'",
  "'carbon_budget_gco2e'", "'evidence_retention'", "'claims_mode'",
  "'evidence_only'", "'greenai_measure'", "'infer'", "'tensor'",
  "'certification_profile'", "'certification'", "'workload'",
  "'measurement_plan'", "'ai_lifecycle'", "'rag_pipeline'",
  "'token_budget'", "'model_routing'", "'guardrails'", "'int8'", "'uint8'",
  "'int32'", "'int64'", "'fp16'", "'fp32'", "'bf16'", "'int4'", "'fp64'",
  "'onnx'", "'engine'", "'torchscript'", "'openvino_ir'", "'gguf'",
  "'tensorrt'", "'onnxruntime_tensorrt'", "'onnxruntime_cuda'",
  "'onnxruntime_cpu'", "'openvino'", "'libtorch'", "'llamacpp'",
  "'fallback'", "'MQ1'", "'MQ2'", "'MQ3'", "'MQ4'", "'DQ1'", "'DQ2'",
  "'DQ3'", "'DQ4'", "'location'", "'ci_cd'", "'thirdparty'",
  "'accelerator'", "'compute'", "'storage'", "'network'", "';'", "'.'",
  "'('", "')'", "','", "'['", "']'", "'{'", "'}'", "':'", "$accept",
  "PROGRAMME_RULE", "MODULE_PREAMBLE_RULE", "PACKAGE_DECLARATION",
  "MODULE_DECLARATION", "IMPORT_DECLARATION", "MODULE_PATH",
  "IMPORT_ALIAS_OPT", "FUNCTION_LIST_RULE", "FUNCTION_RULE",
  "FUNCTION_PARAMETER_LIST_RULE", "DECLARATION_STATEMENT_LIST_RULE",
  "ShortType", "DECLARATION_STATEMENT_RULE",
  "DECLARATION_VARIABLE_LIST_RULE", "LOGIC_BLOCK",
  "TOP_LEVEL_STATEMENT_LIST_RULE", "STATEMENT_BLOCK_RULE",
  "STATEMENT_LIST_RULE", "STATEMENT_RULE", "EXECUTABLE_STATEMENT_RULE",
  "RETURN_STATEMENT", "INFER_STATEMENT", "INFER_TENSOR_LIST",
  "INFER_MULTI_TENSOR_LIST", "INFER_OUTPUT_LIST", "LOAD_TENSOR_STATEMENT",
  "TENSOR_DECLARATION", "TENSOR_INITIALIZER", "TENSOR_VALUES",
  "TENSOR_NUMBER", "MODEL_DECLARATION", "$@1", "MODEL_FIELD_LIST",
  "MODEL_FIELD", "BACKEND_LIST", "GREENAI_CONTRACT", "$@2",
  "CONTRACT_FIELD_LIST", "CONTRACT_FIELD", "BOUNDARY_LIST",
  "GREENAI_MEASUREMENT", "$@3", "MEASURE_FIELD_LIST", "MEASURE_FIELD",
  "C3ECO_DECLARATION", "$@4", "$@5", "$@6", "$@7", "$@8", "$@9", "$@10",
  "$@11", "$@12", "$@13", "$@14", "C3ECO_FIELD_LIST", "C3ECO_FIELD",
  "C3ECO_FIELD_NAME", "C3ECO_IDENTIFIER_VALUE", "FORMAT_NAME",
  "PRECISION_NAME", "BACKEND_NAME", "MQ_NAME", "DQ_NAME", "BOUNDARY_NAME",
  "AI_INFER_RULE", "GREENAI_REPORT_RULE", "EXPRESSION_RULE",
  "EXPRESSION_LIST_OPT", "EXPRESSION_LIST_RULE", "VARIABLE_RULE",
  "READ_VARIABLE_LIST_RULE", "PRINT_VARIABLE_LIST_RULE", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-328)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -328,     6,   185,  -328,  -328,  -328,  -328,  -328,  -328,  -328,
       0,     0,     0,  -328,  -328,  -328,   162,    35,   -60,  -328,
     -87,   -47,   -32,   661,   -22,   -37,   -18,  -328,  -328,   113,
    -328,   127,    49,   454,  -328,    12,    29,    69,  -328,  -328,
     209,   454,   236,   138,   454,   454,   162,   -17,     8,   141,
    -328,  -328,   239,   240,   251,   252,   259,   261,   271,   272,
     287,   293,   298,   315,   316,   322,   323,   325,  -328,   454,
     592,   160,  -328,   730,  -328,  -328,  -328,  -328,  -328,  -328,
    -328,  -328,  -328,  -328,   229,   230,   372,   143,  -328,   329,
     333,  -328,  -328,  -328,  -104,  -328,  -328,   454,   454,  -328,
     335,   345,   246,  -328,  -101,   947,   -63,   -24,  -328,    62,
     360,    62,   354,   241,   363,  -328,   392,  -328,   264,   265,
     266,   267,   276,   288,   858,   284,   285,   289,   290,   292,
     303,   304,   310,   319,   295,   253,   522,  -328,  -328,  -328,
    -328,  -328,  -328,   454,   454,   454,   454,   454,   454,   454,
     454,   454,   454,   454,   454,   454,  -328,   454,   294,   336,
     947,   339,   291,    77,   346,   347,  -328,   209,  -328,   454,
     454,  -328,  -328,   454,   382,   350,   454,   351,  -328,  -328,
    -328,  -328,  -328,  -328,   459,  -328,  -328,  -328,  -328,  -328,
    -328,  -328,  -328,  -328,  -328,  -328,   461,  -328,  -328,  -328,
    -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,
     961,   988,   307,   307,   502,   502,   502,   502,   165,   165,
    -328,  -328,  -328,   419,  -328,   458,  -328,   454,  -328,   472,
     454,  -328,   947,   435,   231,   355,   162,   158,   454,  -328,
    -328,  -328,  -328,  -328,  -111,    20,   481,  -328,  -328,  -328,
    -328,  -328,  -328,  -328,  -328,  -328,  -328,   368,   947,   384,
     260,  -328,   454,  -328,   373,   162,  -328,   454,   202,   853,
     854,    42,   286,    -3,   129,   475,   139,   490,   388,   400,
     449,   463,   464,   755,   756,   764,   765,   773,   774,  -328,
     508,   454,    33,   355,   450,   415,   454,   438,   518,   519,
     858,   521,   532,   402,   133,   549,   452,  -328,   553,   555,
     556,   371,    80,   140,   465,   557,   560,   566,   509,   466,
    -328,  -328,  -328,  -328,  -328,  -328,  -328,   467,  -328,   821,
     468,   109,   469,  -328,   -14,     9,  -328,    34,    34,  -328,
       1,  -328,   470,   485,   487,   488,   489,   501,   503,   505,
     517,   515,   280,   454,  -328,  -328,  -328,  -328,   324,  -328,
    -328,  -328,  -328,  -328,   520,   523,   525,   526,   527,   528,
    -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,   -25,  -328,
     533,   535,   600,  -328,   629,   536,   537,  -328,  -328,  -328,
    -328,  -328,  -328,   -23,  -328,  -328,  -328,  -328,  -328,   538,
    -328,  -328,  -328,  -328,   539,   637,   541,   542,   558,   559,
    -328,  -328,   570,  -328,   572,   576,   577,   578,  -328,  -328,
    -328,   579,  -328,  -328,  -328,  -328,   580,   581,  -328,   586,
     656,   587,   656,  -328,   656,   588,   589,   171,  -328,  -328,
    -328,  -328,  -328,    28,  -328,  -328,  -328,  -328,  -328,  -328,
    -328,  -328,  -328,  -328,  -328,   454,    62,   591,  -328,  -328,
    -328,  -328,  -328,  -328,  -328,   402,  -328,  -328,   654,   690,
    -328,  -328,  -328,   371,  -328,  -328,   595,  -328,  -328,  -328,
    -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,
    -328,    90,  -328,   103,   119,  -328,  -328,  -328,  -328,   135,
    -328,   353,  -328,  -328,  -328,   596,   597,  -328,  -328,   598,
     702,   604,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       3,     0,     0,     1,    21,    22,    24,    25,    26,    23,
       0,     0,     0,     4,     5,     6,    15,    32,     0,    10,
       0,     0,    12,     0,     0,    30,    27,    20,     7,     0,
       8,     0,     0,     0,   238,   245,     0,     0,   236,   237,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     239,   240,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    66,     0,
       0,     0,     2,    33,    52,    35,    48,    46,    47,    42,
      41,    43,    44,    45,     0,     0,     0,   235,    19,     0,
       0,    11,    13,     9,   245,   232,   235,   242,     0,    65,
       0,     0,   245,   248,     0,   250,     0,     0,    61,     0,
     235,     0,     0,     0,     0,    68,     0,    49,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    38,    39,    14,
      34,    64,    63,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    50,     0,     0,    28,
     244,     0,   241,     0,     0,     0,    60,     0,    62,     0,
       0,    58,    57,     0,    53,     0,     0,     0,    67,    97,
     113,   140,   144,   130,     0,   194,   189,   184,   185,   187,
     188,   190,   191,   192,   186,   193,     0,   136,   138,   142,
     146,   148,   150,   152,   154,   156,   233,    40,    36,    37,
     230,   231,   228,   229,   224,   225,   226,   227,   219,   220,
     221,   222,   223,     0,    31,     0,   234,     0,   246,     0,
       0,   247,   249,     0,     0,     0,    18,     0,     0,   100,
     116,   159,   159,   133,     0,     0,    86,   159,   159,   159,
     159,   159,   159,   159,   159,   159,    51,     0,   243,     0,
       0,    59,     0,    54,     0,    17,    83,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    29,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    99,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     115,   166,   169,   170,   171,   167,   168,     0,   158,     0,
       0,     0,     0,   132,     0,     0,    77,     0,     0,    78,
       0,    85,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    55,    16,    84,    81,     0,   179,
     180,   181,   182,   183,     0,     0,     0,     0,     0,     0,
     195,   196,   197,   198,   199,   200,   201,   202,     0,   112,
       0,     0,     0,    98,     0,     0,     0,   215,   216,   212,
     211,   213,   214,     0,   129,   203,   204,   205,   206,     0,
     207,   208,   209,   210,     0,     0,     0,     0,     0,     0,
     114,   141,     0,   172,     0,     0,     0,     0,   177,   178,
     176,     0,   174,   175,   173,   145,     0,     0,   131,     0,
       0,     0,     0,    79,     0,     0,     0,     0,    91,    92,
      95,    96,    88,     0,    89,   137,   139,   143,   147,   149,
     151,   153,   155,   157,   217,     0,     0,     0,   101,   102,
     103,   104,   105,   106,   107,     0,   108,   109,     0,     0,
     117,   118,   119,     0,   120,   121,     0,   123,   124,   126,
     127,   160,   162,   163,   164,   165,   161,   135,   134,    72,
      75,     0,    69,     0,     0,    74,    71,    93,    94,     0,
      87,     0,    56,    82,   111,     0,     0,   128,   122,     0,
       0,     0,    80,    90,   218,   110,   125,    73,    76,    70
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -328,  -328,  -328,  -328,  -328,  -328,   244,  -328,  -328,  -328,
    -328,   491,   680,   -11,  -328,  -328,  -328,  -108,  -328,   593,
      31,  -328,  -328,  -241,  -328,   390,  -328,  -328,  -328,  -328,
     232,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,
    -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,  -328,
    -328,  -328,  -328,  -328,  -328,  -328,  -328,   738,  -328,  -328,
    -328,  -328,   430,   281,   403,   418,  -327,  -328,  -328,   -33,
    -328,  -328,   -13,  -328,  -328
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    13,    14,    15,    20,    32,    23,    71,
     264,    16,    17,    18,    26,    72,    73,    74,   136,   137,
     138,    76,    77,   491,   245,   435,    78,    79,   279,   443,
     444,    80,   239,   269,   307,   378,    81,   240,   270,   320,
     393,    82,   243,   273,   333,    83,   247,   248,   241,   249,
     242,   250,   251,   252,   253,   254,   255,   271,   328,   329,
     421,   364,   196,   379,   399,   404,   394,    84,    85,    86,
     161,   162,    96,   104,   106
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      95,   172,   424,   174,   113,    24,     3,   429,   105,   170,
      87,   109,   111,   274,   275,   116,   437,    31,   331,    97,
     166,    19,    98,    33,   167,   438,   439,   103,    34,    94,
     431,   110,    38,    39,    28,    29,   134,   143,   144,   145,
     146,   147,   148,   149,   150,   440,   441,   151,   152,   153,
     154,   155,    50,    51,    75,   433,    25,    87,   168,   135,
      87,    27,   169,   321,   160,   163,   143,   144,   145,   146,
     147,   148,   149,   150,    30,    29,   151,   152,   153,   154,
     155,   143,   144,   145,   146,   147,   148,   149,   150,    89,
      29,   151,   152,   153,   154,   155,   464,   171,   472,    88,
     465,   322,   473,   323,   140,   324,   114,    90,   325,   430,
     210,   211,   212,   213,   214,   215,   216,   217,   218,   219,
     220,   221,   222,    87,   223,   135,   332,   263,   442,   115,
     426,    69,   432,   427,    91,    97,   232,   233,    98,   334,
     234,   335,    99,   237,   276,   277,   507,   326,    92,   337,
     437,   338,   100,   499,   231,   500,   157,   434,   353,   438,
     439,    70,   143,   144,   145,   146,   147,   148,   149,   150,
      93,   327,   151,   152,   153,   154,   155,   380,   381,   440,
     441,   153,   154,   155,   354,   355,   395,   396,   397,   398,
      70,   493,   101,   494,   258,   497,   498,   260,     4,     5,
       6,     7,     8,     9,   228,   268,   143,   144,   145,   146,
     147,   148,   149,   150,   509,   510,   151,   152,   153,   154,
     155,     4,     5,     6,     7,     8,     9,   511,   510,   292,
     102,    10,    11,    12,   294,   143,   144,   145,   146,   147,
     148,   149,   150,   512,   510,   151,   152,   153,   154,   155,
     400,   401,   402,   403,    24,    21,    22,   107,   352,   108,
     118,   119,   117,   358,   143,   144,   145,   146,   147,   148,
     149,   150,   120,   121,   151,   152,   153,   154,   155,   266,
     122,   139,   123,   267,   143,   144,   145,   146,   147,   148,
     149,   150,   124,   125,   151,   152,   153,   154,   155,   143,
     144,   145,   146,   147,   148,   149,   150,   321,   126,   151,
     152,   153,   154,   155,   127,   147,   148,   149,   150,   128,
     456,   151,   152,   153,   154,   155,   295,   296,   143,   144,
     145,   146,   147,   148,   149,   150,   129,   130,   151,   152,
     153,   154,   155,   131,   132,   322,   133,   323,   502,   324,
     141,   142,   325,   158,   159,   164,   262,   143,   144,   145,
     146,   147,   148,   149,   150,   165,   176,   151,   152,   153,
     154,   155,    98,   173,   207,   175,   143,   144,   145,   146,
     147,   148,   149,   150,   177,   291,   151,   152,   153,   154,
     155,   326,   179,   180,   181,   182,   143,   144,   145,   146,
     147,   148,   149,   150,   183,   455,   151,   152,   153,   154,
     155,   184,   197,   198,   235,   330,   227,   199,   200,   206,
     201,   224,   501,   143,   144,   145,   146,   147,   148,   149,
     150,   202,   203,   151,   152,   153,   154,   155,   204,   143,
     144,   145,   146,   147,   148,   149,   150,   205,   457,   151,
     152,   153,   154,   155,   143,   144,   145,   146,   147,   148,
     149,   150,   225,   226,   151,   152,   153,   154,   155,    33,
     321,   229,   230,   236,    34,    94,   238,   514,    38,    39,
     244,   246,   257,    70,   321,   321,   387,   388,   389,   390,
     391,   392,   259,   156,   278,   289,   336,   293,    50,    51,
     370,   371,   372,   373,   374,   375,   376,   377,   322,   290,
     323,   339,   324,   178,   340,   325,   151,   152,   153,   154,
     155,   341,   322,   322,   323,   323,   324,   324,   351,   325,
     325,   359,   360,   361,   362,   363,   357,    33,   365,   366,
     256,   368,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,   369,    44,   326,    45,   261,    47,     4,     5,
       6,     7,     8,     9,    48,    49,    50,    51,   326,   326,
     382,   356,    52,   383,   384,   385,   386,    69,   342,   405,
     409,   406,    53,    54,   407,    55,   408,   410,   411,   425,
     428,   445,   343,   344,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,   446,    33,   447,   448,
     449,   468,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,   450,    44,   451,    45,   452,    47,     4,     5,
       6,     7,     8,     9,    48,    49,    50,    51,   453,   454,
     469,   458,    52,    68,   459,    69,   460,   461,   462,   463,
      70,   208,    53,    54,   466,    55,   467,   470,   471,   474,
     475,   476,   477,   478,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    33,   490,   505,   479,
     480,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,   481,    44,   482,    45,    46,    47,   483,   484,   485,
     486,   487,   488,    48,    49,    50,    51,   489,   492,   495,
     496,    52,   503,    68,   506,    69,   508,   515,   516,   517,
      70,    53,    54,   518,    55,   519,   112,   265,   436,   209,
     367,   513,   422,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    33,   504,   423,     0,     0,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
       0,    44,     0,    45,     0,    47,     0,     0,     0,     0,
       0,     0,    48,    49,    50,    51,   321,   321,     0,     0,
      52,     0,    68,     0,    69,   321,   321,     0,     0,    70,
      53,    54,     0,    55,   321,   321,     0,     0,     0,     0,
       0,     0,    56,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,   322,   322,   323,   323,   324,   324,
       0,   325,   325,   322,   322,   323,   323,   324,   324,     0,
     325,   325,   322,   322,   323,   323,   324,   324,     0,   325,
     325,   412,   413,     0,     0,   414,   415,     0,     0,     0,
       0,    68,     0,    69,     0,     0,     0,     0,    70,     0,
     326,   326,     0,     0,     0,   416,   417,     0,     0,   326,
     326,     0,     0,     0,     0,     0,     0,     0,   326,   326,
       0,     0,     0,     0,   345,   346,     0,     0,     0,     0,
       0,     0,   418,   347,   348,   185,     0,     0,   186,     0,
       0,     0,   349,   350,   297,   298,   299,   300,   301,   302,
     303,   304,   305,   308,     0,   309,   310,   311,   312,   313,
     314,   315,   316,   317,   318,     0,   419,   395,   396,   397,
     398,   400,   401,   402,   403,   420,   387,   388,   389,   390,
     391,   392,   187,   188,   189,   190,   191,   192,   193,   194,
     195,   143,   144,   145,   146,   147,   148,   149,   150,     0,
       0,   151,   152,   153,   154,   155,   144,   145,   146,   147,
     148,   149,   150,     0,     0,   151,   152,   153,   154,   155,
     272,     0,   306,   319,     0,   280,   281,   282,   283,   284,
     285,   286,   287,   288,   145,   146,   147,   148,   149,   150,
       0,     0,   151,   152,   153,   154,   155
};

static const yytype_int16 yycheck[] =
{
      33,   109,   329,   111,    21,    16,     0,    21,    41,    33,
      23,    44,    45,   124,   125,    48,    15,    49,    21,   123,
     121,    21,   126,    15,   125,    24,    25,    40,    20,    21,
      21,    44,    24,    25,   121,   122,    69,     4,     5,     6,
       7,     8,     9,    10,    11,    44,    45,    14,    15,    16,
      17,    18,    44,    45,    23,    21,    21,    70,   121,    70,
      73,   121,   125,    21,    97,    98,     4,     5,     6,     7,
       8,     9,    10,    11,   121,   122,    14,    15,    16,    17,
      18,     4,     5,     6,     7,     8,     9,    10,    11,   126,
     122,    14,    15,    16,    17,    18,   121,   121,   121,   121,
     125,    59,   125,    61,    73,    63,   123,   125,    66,   123,
     143,   144,   145,   146,   147,   148,   149,   150,   151,   152,
     153,   154,   155,   136,   157,   136,   129,   235,   127,   121,
      21,   123,   123,    24,    21,   123,   169,   170,   126,    10,
     173,    12,   130,   176,   124,   125,   473,   105,    21,    10,
      15,    12,   123,   125,   167,   127,    13,   123,   125,    24,
      25,   128,     4,     5,     6,     7,     8,     9,    10,    11,
     121,   129,    14,    15,    16,    17,    18,    44,    45,    44,
      45,    16,    17,    18,   292,   293,   106,   107,   108,   109,
     128,   432,   123,   434,   227,    24,    25,   230,    36,    37,
      38,    39,    40,    41,   127,   238,     4,     5,     6,     7,
       8,     9,    10,    11,   124,   125,    14,    15,    16,    17,
      18,    36,    37,    38,    39,    40,    41,   124,   125,   262,
      21,    46,    47,    48,   267,     4,     5,     6,     7,     8,
       9,    10,    11,   124,   125,    14,    15,    16,    17,    18,
     110,   111,   112,   113,   265,    11,    12,    21,   291,   121,
      21,    21,   121,   296,     4,     5,     6,     7,     8,     9,
      10,    11,    21,    21,    14,    15,    16,    17,    18,   121,
      21,   121,    21,   125,     4,     5,     6,     7,     8,     9,
      10,    11,    21,    21,    14,    15,    16,    17,    18,     4,
       5,     6,     7,     8,     9,    10,    11,    21,    21,    14,
      15,    16,    17,    18,    21,     8,     9,    10,    11,    21,
     353,    14,    15,    16,    17,    18,   124,   125,     4,     5,
       6,     7,     8,     9,    10,    11,    21,    21,    14,    15,
      16,    17,    18,    21,    21,    59,    21,    61,   456,    63,
     121,   121,    66,    24,    21,    20,   125,     4,     5,     6,
       7,     8,     9,    10,    11,    20,   125,    14,    15,    16,
      17,    18,   126,    13,   121,    21,     4,     5,     6,     7,
       8,     9,    10,    11,    21,   125,    14,    15,    16,    17,
      18,   105,   128,   128,   128,   128,     4,     5,     6,     7,
       8,     9,    10,    11,   128,   125,    14,    15,    16,    17,
      18,   123,   128,   128,    32,   129,   125,   128,   128,   124,
     128,   127,   455,     4,     5,     6,     7,     8,     9,    10,
      11,   128,   128,    14,    15,    16,    17,    18,   128,     4,
       5,     6,     7,     8,     9,    10,    11,   128,   124,    14,
      15,    16,    17,    18,     4,     5,     6,     7,     8,     9,
      10,    11,   126,   124,    14,    15,    16,    17,    18,    15,
      21,   125,   125,   123,    20,    21,   125,   124,    24,    25,
      21,    20,    24,   128,    21,    21,   115,   116,   117,   118,
     119,   120,    20,   121,    13,   127,    21,   124,    44,    45,
      98,    99,   100,   101,   102,   103,   104,   105,    59,   125,
      61,    21,    63,   121,   126,    66,    14,    15,    16,    17,
      18,   121,    59,    59,    61,    61,    63,    63,    20,    66,
      66,    93,    94,    95,    96,    97,   121,    15,    20,    20,
     121,    20,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    20,    31,   105,    33,   121,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,   105,   105,
      21,   121,    50,   121,    21,    20,    20,   123,   129,   114,
      71,    24,    60,    61,    24,    63,    20,   121,   121,   121,
     121,   121,   129,   129,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,   121,    15,   121,   121,
     121,    11,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,   121,    31,   121,    33,   121,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,   121,   124,
      11,   121,    50,   121,   121,   123,   121,   121,   121,   121,
     128,   129,    60,    61,   121,    63,   121,   121,   121,   121,
     121,    24,   121,   121,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    15,    21,    24,   121,
     121,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,   121,    31,   121,    33,    34,    35,   121,   121,   121,
     121,   121,   121,    42,    43,    44,    45,   121,   121,   121,
     121,    50,   121,   121,    24,   123,   121,   121,   121,   121,
     128,    60,    61,    21,    63,   121,    46,   236,   338,   136,
     300,   499,   329,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    15,   465,   329,    -1,    -1,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      -1,    31,    -1,    33,    -1,    35,    -1,    -1,    -1,    -1,
      -1,    -1,    42,    43,    44,    45,    21,    21,    -1,    -1,
      50,    -1,   121,    -1,   123,    21,    21,    -1,    -1,   128,
      60,    61,    -1,    63,    21,    21,    -1,    -1,    -1,    -1,
      -1,    -1,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    59,    59,    61,    61,    63,    63,
      -1,    66,    66,    59,    59,    61,    61,    63,    63,    -1,
      66,    66,    59,    59,    61,    61,    63,    63,    -1,    66,
      66,    20,    21,    -1,    -1,    24,    25,    -1,    -1,    -1,
      -1,   121,    -1,   123,    -1,    -1,    -1,    -1,   128,    -1,
     105,   105,    -1,    -1,    -1,    44,    45,    -1,    -1,   105,
     105,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   105,   105,
      -1,    -1,    -1,    -1,   129,   129,    -1,    -1,    -1,    -1,
      -1,    -1,    71,   129,   129,    37,    -1,    -1,    40,    -1,
      -1,    -1,   129,   129,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    59,    -1,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    -1,   105,   106,   107,   108,
     109,   110,   111,   112,   113,   114,   115,   116,   117,   118,
     119,   120,    84,    85,    86,    87,    88,    89,    90,    91,
      92,     4,     5,     6,     7,     8,     9,    10,    11,    -1,
      -1,    14,    15,    16,    17,    18,     5,     6,     7,     8,
       9,    10,    11,    -1,    -1,    14,    15,    16,    17,    18,
     242,    -1,   129,   129,    -1,   247,   248,   249,   250,   251,
     252,   253,   254,   255,     6,     7,     8,     9,    10,    11,
      -1,    -1,    14,    15,    16,    17,    18
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   132,   133,     0,    36,    37,    38,    39,    40,    41,
      46,    47,    48,   134,   135,   136,   142,   143,   144,    21,
     137,   137,   137,   139,   144,    21,   145,   121,   121,   122,
     121,    49,   138,    15,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    31,    33,    34,    35,    42,    43,
      44,    45,    50,    60,    61,    63,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,   121,   123,
     128,   140,   146,   147,   148,   151,   152,   153,   157,   158,
     162,   167,   172,   176,   198,   199,   200,   203,   121,   126,
     125,    21,    21,   121,    21,   200,   203,   123,   126,   130,
     123,   123,    21,   203,   204,   200,   205,    21,   121,   200,
     203,   200,   143,    21,   123,   121,   200,   121,    21,    21,
      21,    21,    21,    21,    21,    21,    21,    21,    21,    21,
      21,    21,    21,    21,   200,   144,   149,   150,   151,   121,
     151,   121,   121,     4,     5,     6,     7,     8,     9,    10,
      11,    14,    15,    16,    17,    18,   121,    13,    24,    21,
     200,   201,   202,   200,    20,    20,   121,   125,   121,   125,
      33,   121,   148,    13,   148,    21,   125,    21,   121,   128,
     128,   128,   128,   128,   123,    37,    40,    84,    85,    86,
      87,    88,    89,    90,    91,    92,   193,   128,   128,   128,
     128,   128,   128,   128,   128,   128,   124,   121,   129,   150,
     200,   200,   200,   200,   200,   200,   200,   200,   200,   200,
     200,   200,   200,   200,   127,   126,   124,   125,   127,   125,
     125,   203,   200,   200,   200,    32,   123,   200,   125,   163,
     168,   179,   181,   173,    21,   155,    20,   177,   178,   180,
     182,   183,   184,   185,   186,   187,   121,    24,   200,    20,
     200,   121,   125,   148,   141,   142,   121,   125,   200,   164,
     169,   188,   188,   174,   124,   125,   124,   125,    13,   159,
     188,   188,   188,   188,   188,   188,   188,   188,   188,   127,
     125,   125,   200,   124,   200,   124,   125,    51,    52,    53,
      54,    55,    56,    57,    58,    59,   129,   165,    59,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,   129,
     170,    21,    59,    61,    63,    66,   105,   129,   189,   190,
     129,    21,   129,   175,    10,    12,    21,    10,    12,    21,
     126,   121,   129,   129,   129,   129,   129,   129,   129,   129,
     129,    20,   200,   125,   148,   148,   121,   121,   200,    93,
      94,    95,    96,    97,   192,    20,    20,   193,    20,    20,
      98,    99,   100,   101,   102,   103,   104,   105,   166,   194,
      44,    45,    21,   121,    21,    20,    20,   115,   116,   117,
     118,   119,   120,   171,   197,   106,   107,   108,   109,   195,
     110,   111,   112,   113,   196,   114,    24,    24,    20,    71,
     121,   121,    20,    21,    24,    25,    44,    45,    71,   105,
     114,   191,   195,   196,   197,   121,    21,    24,   121,    21,
     123,    21,   123,    21,   123,   156,   156,    15,    24,    25,
      44,    45,   127,   160,   161,   121,   121,   121,   121,   121,
     121,   121,   121,   121,   124,   125,   200,   124,   121,   121,
     121,   121,   121,   121,   121,   125,   121,   121,    11,    11,
     121,   121,   121,   125,   121,   121,    24,   121,   121,   121,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   121,
      21,   154,   121,   154,   154,   121,   121,    24,    25,   125,
     127,   200,   148,   121,   194,    24,    24,   197,   121,   124,
     125,   124,   124,   161,   124,   121,   121,   121,    21,   121
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   131,   132,   133,   133,   133,   133,   134,   135,   136,
     137,   137,   138,   138,   139,   139,   140,   141,   141,   142,
     142,   143,   143,   143,   143,   143,   143,   144,   145,   145,
     145,   145,   145,   146,   147,   147,   148,   149,   149,   150,
     150,   151,   151,   151,   151,   151,   151,   151,   151,   151,
     151,   151,   151,   151,   151,   151,   151,   151,   151,   151,
     151,   151,   151,   151,   151,   151,   151,   152,   152,   153,
     153,   153,   153,   153,   153,   154,   154,   155,   155,   156,
     156,   157,   157,   157,   157,   158,   159,   159,   159,   160,
     160,   161,   161,   161,   161,   161,   161,   163,   162,   164,
     164,   165,   165,   165,   165,   165,   165,   165,   165,   165,
     165,   166,   166,   168,   167,   169,   169,   170,   170,   170,
     170,   170,   170,   170,   170,   170,   170,   170,   171,   171,
     173,   172,   174,   174,   175,   175,   177,   176,   178,   176,
     179,   176,   180,   176,   181,   176,   182,   176,   183,   176,
     184,   176,   185,   176,   186,   176,   187,   176,   188,   188,
     189,   189,   189,   189,   189,   189,   190,   190,   190,   190,
     190,   190,   191,   191,   191,   191,   191,   191,   191,   192,
     192,   192,   192,   192,   193,   193,   193,   193,   193,   193,
     193,   193,   193,   193,   193,   194,   194,   194,   194,   194,
     194,   194,   194,   195,   195,   195,   195,   196,   196,   196,
     196,   197,   197,   197,   197,   197,   197,   198,   199,   200,
     200,   200,   200,   200,   200,   200,   200,   200,   200,   200,
     200,   200,   200,   200,   200,   200,   200,   200,   200,   200,
     200,   201,   201,   202,   202,   203,   203,   204,   204,   205,
     205
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     4,     0,     2,     2,     2,     3,     3,     4,
       1,     3,     0,     2,     3,     0,     7,     1,     0,     3,
       2,     1,     1,     1,     1,     1,     1,     2,     3,     6,
       1,     4,     0,     1,     2,     1,     3,     2,     1,     1,
       2,     1,     1,     1,     1,     1,     1,     1,     1,     2,
       2,     4,     1,     3,     5,     7,     9,     3,     3,     5,
       3,     2,     3,     2,     2,     2,     1,     3,     2,     8,
      10,     8,     8,    10,     8,     1,     3,     3,     3,     1,
       3,     7,     9,     5,     7,     6,     0,     4,     3,     1,
       3,     1,     1,     2,     2,     1,     1,     0,     7,     2,
       0,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       5,     3,     1,     0,     7,     2,     0,     3,     3,     3,
       3,     3,     4,     3,     3,     5,     3,     3,     3,     1,
       0,     7,     2,     0,     3,     3,     0,     7,     0,     7,
       0,     7,     0,     7,     0,     7,     0,     7,     0,     7,
       0,     7,     0,     7,     0,     7,     0,     7,     2,     0,
       3,     3,     3,     3,     3,     3,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     8,    10,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     2,     3,     4,     1,     1,     1,     1,     1,
       1,     1,     0,     3,     1,     1,     4,     3,     1,     3,
       1
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF

/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)


/* YYLOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

# ifndef YYLOCATION_PRINT

#  if defined YY_LOCATION_PRINT

   /* Temporary convenience wrapper in case some people defined the
      undocumented and private YY_LOCATION_PRINT macros.  */
#   define YYLOCATION_PRINT(File, Loc)  YY_LOCATION_PRINT(File, *(Loc))

#  elif defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
}

#   define YYLOCATION_PRINT  yy_location_print_

    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT(File, Loc)  YYLOCATION_PRINT(File, &(Loc))

#  else

#   define YYLOCATION_PRINT(File, Loc) ((void) 0)
    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT  YYLOCATION_PRINT

#  endif
# endif /* !defined YYLOCATION_PRINT */


# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, Location); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (yylocationp);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  YYLOCATION_PRINT (yyo, yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yykind, yyvaluep, yylocationp);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)],
                       &(yylsp[(yyi + 1) - (yynrhs)]));
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
  YYLTYPE *yylloc;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif



static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yystrlen (yysymbol_name (yyarg[yyi]));
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp = yystpcpy (yyp, yysymbol_name (yyarg[yyi++]));
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, YYLTYPE *yylocationp)
{
  YY_USE (yyvaluep);
  YY_USE (yylocationp);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Location data for the lookahead symbol.  */
YYLTYPE yylloc
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

    /* The location stack: array, bottom, top.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls = yylsa;
    YYLTYPE *yylsp = yyls;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

  /* The locations where the error started and ended.  */
  YYLTYPE yyerror_range[3];

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  yylsp[0] = yylloc;
  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
        YYSTACK_RELOCATE (yyls_alloc, yyls);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      yyerror_range[1] = yylloc;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END
  *++yylsp = yylloc;

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* PROGRAMME_RULE: MODULE_PREAMBLE_RULE DECLARATION_STATEMENT_LIST_RULE FUNCTION_LIST_RULE LOGIC_BLOCK  */
#line 256 "scanner_parser/parser.yy"
    {
        AST_MODULE_PREAMBLE *preamble = shorthand_ensure_module_preamble((yylsp[-3]));
        if (preamble->hasAnyDeclaration() && !preamble->hasModule()) {
            shorthand_parser_diagnostic(
                shorthand::diagnostics::ParserModuleRequired,
                "a module declaration is required when package or import declarations are present",
                (yylsp[-3]));
            YYERROR;
        }
        (yyval.program) = located(new AST_PROGRAM((yyvsp[-2].decl_block),(yyvsp[-1].functions),(yyvsp[0].code_block)), (yyloc));
        main_program = (yyval.program);
    }
#line 2284 "parser.tab.cc"
    break;

  case 3: /* MODULE_PREAMBLE_RULE: %empty  */
#line 270 "scanner_parser/parser.yy"
             { shorthand_ensure_module_preamble((yyloc)); }
#line 2290 "parser.tab.cc"
    break;

  case 7: /* PACKAGE_DECLARATION: "'package'" MODULE_PATH ';'  */
#line 276 "scanner_parser/parser.yy"
    {
        AST_MODULE_PREAMBLE *preamble = shorthand_ensure_module_preamble((yyloc));
        if (preamble->hasPackage()) {
            shorthand_parser_diagnostic(shorthand::diagnostics::ParserDuplicatePackageDeclaration,
                                        "duplicate package declaration", (yyloc));
            YYERROR;
        }
        if (preamble->hasModule() || preamble->hasImports()) {
            shorthand_parser_diagnostic(shorthand::diagnostics::ParserModuleDeclarationOrder,
                                        "package declaration must precede module and import declarations", (yyloc));
            YYERROR;
        }
        preamble->setPackage(current_module_path, shorthand_range((yyloc)));
    }
#line 2309 "parser.tab.cc"
    break;

  case 8: /* MODULE_DECLARATION: "'module'" MODULE_PATH ';'  */
#line 292 "scanner_parser/parser.yy"
    {
        AST_MODULE_PREAMBLE *preamble = shorthand_ensure_module_preamble((yyloc));
        if (preamble->hasModule()) {
            shorthand_parser_diagnostic(shorthand::diagnostics::ParserDuplicateModuleDeclaration,
                                        "duplicate module declaration", (yyloc));
            YYERROR;
        }
        if (preamble->hasImports()) {
            shorthand_parser_diagnostic(shorthand::diagnostics::ParserModuleDeclarationOrder,
                                        "module declaration must precede import declarations", (yyloc));
            YYERROR;
        }
        preamble->setModule(current_module_path, shorthand_range((yyloc)));
    }
#line 2328 "parser.tab.cc"
    break;

  case 9: /* IMPORT_DECLARATION: "'import'" MODULE_PATH IMPORT_ALIAS_OPT ';'  */
#line 308 "scanner_parser/parser.yy"
    {
        AST_MODULE_PREAMBLE *preamble = shorthand_ensure_module_preamble((yyloc));
        if (!preamble->hasModule()) {
            shorthand_parser_diagnostic(shorthand::diagnostics::ParserModuleDeclarationOrder,
                                        "import declaration requires a preceding module declaration", (yyloc));
            YYERROR;
        }
        if (preamble->hasImportPath(current_module_path)) {
            shorthand_parser_diagnostic(shorthand::diagnostics::ParserDuplicateImportPath,
                                        "duplicate import path", (yyloc));
            YYERROR;
        }
        if (preamble->hasImportAlias(current_import_alias)) {
            shorthand_parser_diagnostic(shorthand::diagnostics::ParserDuplicateImportAlias,
                                        "duplicate import alias", (yyloc));
            YYERROR;
        }
        preamble->addImport(current_module_path, current_import_alias, shorthand_range((yyloc)));
    }
#line 2352 "parser.tab.cc"
    break;

  case 10: /* MODULE_PATH: "identifier"  */
#line 329 "scanner_parser/parser.yy"
                 { current_module_path = string((yyvsp[0].string_val)); }
#line 2358 "parser.tab.cc"
    break;

  case 11: /* MODULE_PATH: MODULE_PATH '.' "identifier"  */
#line 330 "scanner_parser/parser.yy"
                                 { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2364 "parser.tab.cc"
    break;

  case 12: /* IMPORT_ALIAS_OPT: %empty  */
#line 333 "scanner_parser/parser.yy"
             { current_import_alias.clear(); }
#line 2370 "parser.tab.cc"
    break;

  case 13: /* IMPORT_ALIAS_OPT: "'as'" "identifier"  */
#line 334 "scanner_parser/parser.yy"
                    { current_import_alias = string((yyvsp[0].string_val)); }
#line 2376 "parser.tab.cc"
    break;

  case 14: /* FUNCTION_LIST_RULE: FUNCTION_LIST_RULE FUNCTION_RULE ';'  */
#line 337 "scanner_parser/parser.yy"
                                           { (yyval.functions)=(yyvsp[-2].functions); (yyval.functions)->push_back((yyvsp[-1].function)); located((yyval.functions), (yyloc)); }
#line 2382 "parser.tab.cc"
    break;

  case 15: /* FUNCTION_LIST_RULE: %empty  */
#line 338 "scanner_parser/parser.yy"
             { (yyval.functions)=located(new AST_FUNCTION_LIST_RULE(), (yyloc)); }
#line 2388 "parser.tab.cc"
    break;

  case 16: /* FUNCTION_RULE: "'def'" ShortType "identifier" '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 341 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE((yyvsp[-5].type),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2394 "parser.tab.cc"
    break;

  case 17: /* FUNCTION_PARAMETER_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE  */
#line 344 "scanner_parser/parser.yy"
                                      { (yyval.decl_block)=(yyvsp[0].decl_block); }
#line 2400 "parser.tab.cc"
    break;

  case 18: /* FUNCTION_PARAMETER_LIST_RULE: %empty  */
#line 345 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2406 "parser.tab.cc"
    break;

  case 19: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE DECLARATION_STATEMENT_RULE ';'  */
#line 348 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back((yyvsp[-1].decl_block)); located((yyval.decl_block), (yyloc)); }
#line 2412 "parser.tab.cc"
    break;

  case 20: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 349 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=(yyvsp[-1].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2418 "parser.tab.cc"
    break;

  case 21: /* ShortType: "'int'"  */
#line 351 "scanner_parser/parser.yy"
               {(yyval.type)=ShortType::Int;}
#line 2424 "parser.tab.cc"
    break;

  case 22: /* ShortType: "'float'"  */
#line 351 "scanner_parser/parser.yy"
                                            {(yyval.type)=ShortType::Float;}
#line 2430 "parser.tab.cc"
    break;

  case 23: /* ShortType: "'double'"  */
#line 351 "scanner_parser/parser.yy"
                                                                            {(yyval.type)=ShortType::Float;}
#line 2436 "parser.tab.cc"
    break;

  case 24: /* ShortType: "'string'"  */
#line 351 "scanner_parser/parser.yy"
                                                                                                            {(yyval.type)=ShortType::String;}
#line 2442 "parser.tab.cc"
    break;

  case 25: /* ShortType: "'void'"  */
#line 351 "scanner_parser/parser.yy"
                                                                                                                                           {(yyval.type)=ShortType::Void;}
#line 2448 "parser.tab.cc"
    break;

  case 26: /* ShortType: "'bool'"  */
#line 351 "scanner_parser/parser.yy"
                                                                                                                                                                        {(yyval.type)=ShortType::Boolean;}
#line 2454 "parser.tab.cc"
    break;

  case 27: /* DECLARATION_STATEMENT_RULE: ShortType DECLARATION_VARIABLE_LIST_RULE  */
#line 353 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setType((yyvsp[-1].type)); located((yyval.decl_block), (yyloc)); }
#line 2460 "parser.tab.cc"
    break;

  case 28: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' "identifier"  */
#line 356 "scanner_parser/parser.yy"
                                                    { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2466 "parser.tab.cc"
    break;

  case 29: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' "identifier" '[' "integer literal" ']'  */
#line 357 "scanner_parser/parser.yy"
                                                                        { (yyval.decl_block)=(yyvsp[-5].decl_block); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); located((yyval.decl_block), (yyloc)); }
#line 2472 "parser.tab.cc"
    break;

  case 30: /* DECLARATION_VARIABLE_LIST_RULE: "identifier"  */
#line 358 "scanner_parser/parser.yy"
                 { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); }
#line 2478 "parser.tab.cc"
    break;

  case 31: /* DECLARATION_VARIABLE_LIST_RULE: "identifier" '[' "integer literal" ']'  */
#line 359 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); }
#line 2484 "parser.tab.cc"
    break;

  case 32: /* DECLARATION_VARIABLE_LIST_RULE: %empty  */
#line 360 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2490 "parser.tab.cc"
    break;

  case 33: /* LOGIC_BLOCK: TOP_LEVEL_STATEMENT_LIST_RULE  */
#line 369 "scanner_parser/parser.yy"
                                           { (yyval.code_block)=located(new AST_LOGIC_BLOCK((yyvsp[0].block_statement)), (yyloc)); }
#line 2496 "parser.tab.cc"
    break;

  case 34: /* TOP_LEVEL_STATEMENT_LIST_RULE: TOP_LEVEL_STATEMENT_LIST_RULE EXECUTABLE_STATEMENT_RULE  */
#line 371 "scanner_parser/parser.yy"
                                                              { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2502 "parser.tab.cc"
    break;

  case 35: /* TOP_LEVEL_STATEMENT_LIST_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 372 "scanner_parser/parser.yy"
                                { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2508 "parser.tab.cc"
    break;

  case 36: /* STATEMENT_BLOCK_RULE: '{' STATEMENT_LIST_RULE '}'  */
#line 373 "scanner_parser/parser.yy"
                                                  { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->setLexicalScope(true); located((yyval.block_statement), (yyloc)); }
#line 2514 "parser.tab.cc"
    break;

  case 37: /* STATEMENT_LIST_RULE: STATEMENT_LIST_RULE STATEMENT_RULE  */
#line 375 "scanner_parser/parser.yy"
                                         { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2520 "parser.tab.cc"
    break;

  case 38: /* STATEMENT_LIST_RULE: STATEMENT_RULE  */
#line 376 "scanner_parser/parser.yy"
                     { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2526 "parser.tab.cc"
    break;

  case 39: /* STATEMENT_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 379 "scanner_parser/parser.yy"
                                { (yyval.statement)=(yyvsp[0].statement); }
#line 2532 "parser.tab.cc"
    break;

  case 40: /* STATEMENT_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 380 "scanner_parser/parser.yy"
                                     { (yyval.statement)=(yyvsp[-1].decl_block); located((yyval.statement), (yyloc)); }
#line 2538 "parser.tab.cc"
    break;

  case 41: /* EXECUTABLE_STATEMENT_RULE: MODEL_DECLARATION  */
#line 383 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].model_decl); }
#line 2544 "parser.tab.cc"
    break;

  case 42: /* EXECUTABLE_STATEMENT_RULE: TENSOR_DECLARATION  */
#line 384 "scanner_parser/parser.yy"
                         { (yyval.statement)=(yyvsp[0].tensor_decl); }
#line 2550 "parser.tab.cc"
    break;

  case 43: /* EXECUTABLE_STATEMENT_RULE: GREENAI_CONTRACT  */
#line 385 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].greenai_contract); }
#line 2556 "parser.tab.cc"
    break;

  case 44: /* EXECUTABLE_STATEMENT_RULE: GREENAI_MEASUREMENT  */
#line 386 "scanner_parser/parser.yy"
                          { (yyval.statement)=(yyvsp[0].greenai_measure); }
#line 2562 "parser.tab.cc"
    break;

  case 45: /* EXECUTABLE_STATEMENT_RULE: C3ECO_DECLARATION  */
#line 387 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].c3eco_decl); }
#line 2568 "parser.tab.cc"
    break;

  case 46: /* EXECUTABLE_STATEMENT_RULE: INFER_STATEMENT  */
#line 388 "scanner_parser/parser.yy"
                      { (yyval.statement)=(yyvsp[0].infer_statement); }
#line 2574 "parser.tab.cc"
    break;

  case 47: /* EXECUTABLE_STATEMENT_RULE: LOAD_TENSOR_STATEMENT  */
#line 389 "scanner_parser/parser.yy"
                            { (yyval.statement)=(yyvsp[0].load_tensor_statement); }
#line 2580 "parser.tab.cc"
    break;

  case 48: /* EXECUTABLE_STATEMENT_RULE: RETURN_STATEMENT  */
#line 390 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].return_statement); }
#line 2586 "parser.tab.cc"
    break;

  case 49: /* EXECUTABLE_STATEMENT_RULE: "'continue'" ';'  */
#line 391 "scanner_parser/parser.yy"
                   { (yyval.statement)=located(new AST_CONTINUE(), (yyloc)); }
#line 2592 "parser.tab.cc"
    break;

  case 50: /* EXECUTABLE_STATEMENT_RULE: EXPRESSION_RULE ';'  */
#line 392 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE((yyvsp[-1].expression)), (yyloc)); }
#line 2598 "parser.tab.cc"
    break;

  case 51: /* EXECUTABLE_STATEMENT_RULE: VARIABLE_RULE '=' EXPRESSION_RULE ';'  */
#line 393 "scanner_parser/parser.yy"
                                            { (yyval.statement)=located(new AST_ASSIGNMENT_RULE((yyvsp[-3].variable),(yyvsp[-1].expression)), (yyloc)); }
#line 2604 "parser.tab.cc"
    break;

  case 52: /* EXECUTABLE_STATEMENT_RULE: STATEMENT_BLOCK_RULE  */
#line 394 "scanner_parser/parser.yy"
                           { (yyval.statement)=(yyvsp[0].block_statement); }
#line 2610 "parser.tab.cc"
    break;

  case 53: /* EXECUTABLE_STATEMENT_RULE: "'if'" EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 395 "scanner_parser/parser.yy"
                                              { (yyval.statement)=located(new AST_IF_STATEMENT((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2616 "parser.tab.cc"
    break;

  case 54: /* EXECUTABLE_STATEMENT_RULE: "'if'" EXPRESSION_RULE STATEMENT_BLOCK_RULE "'else'" STATEMENT_BLOCK_RULE  */
#line 396 "scanner_parser/parser.yy"
                                                                        { (yyval.statement)=located(new AST_IF_ELSE_STATEMENT((yyvsp[-3].expression),(yyvsp[-2].block_statement),(yyvsp[0].block_statement)), (yyloc)); }
#line 2622 "parser.tab.cc"
    break;

  case 55: /* EXECUTABLE_STATEMENT_RULE: "'loop'" VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 397 "scanner_parser/parser.yy"
                                                                                      { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-5].variable),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2628 "parser.tab.cc"
    break;

  case 56: /* EXECUTABLE_STATEMENT_RULE: "'loop'" VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 398 "scanner_parser/parser.yy"
                                                                                                          { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-7].variable),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2634 "parser.tab.cc"
    break;

  case 57: /* EXECUTABLE_STATEMENT_RULE: "'loop'" EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 399 "scanner_parser/parser.yy"
                                                { (yyval.statement)=located(new AST_WHILE_LOOP_STATEMENT_RULE((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2640 "parser.tab.cc"
    break;

  case 58: /* EXECUTABLE_STATEMENT_RULE: "'goto'" "identifier" ';'  */
#line 400 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2646 "parser.tab.cc"
    break;

  case 59: /* EXECUTABLE_STATEMENT_RULE: "'goto'" "identifier" "'if'" EXPRESSION_RULE ';'  */
#line 401 "scanner_parser/parser.yy"
                                             { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2652 "parser.tab.cc"
    break;

  case 60: /* EXECUTABLE_STATEMENT_RULE: "'read'" READ_VARIABLE_LIST_RULE ';'  */
#line 402 "scanner_parser/parser.yy"
                                       { (yyval.statement)=(yyvsp[-1].read_statement); located((yyval.statement), (yyloc)); }
#line 2658 "parser.tab.cc"
    break;

  case 61: /* EXECUTABLE_STATEMENT_RULE: "'break'" ';'  */
#line 403 "scanner_parser/parser.yy"
                { (yyval.statement)=located(new AST_BREAK(), (yyloc)); }
#line 2664 "parser.tab.cc"
    break;

  case 62: /* EXECUTABLE_STATEMENT_RULE: "'print'" PRINT_VARIABLE_LIST_RULE ';'  */
#line 404 "scanner_parser/parser.yy"
                                         { (yyval.statement)=(yyvsp[-1].print_statement); located((yyval.statement), (yyloc)); }
#line 2670 "parser.tab.cc"
    break;

  case 63: /* EXECUTABLE_STATEMENT_RULE: GREENAI_REPORT_RULE ';'  */
#line 405 "scanner_parser/parser.yy"
                              { (yyval.statement)=(yyvsp[-1].greenai_report); located((yyval.statement), (yyloc)); }
#line 2676 "parser.tab.cc"
    break;

  case 64: /* EXECUTABLE_STATEMENT_RULE: AI_INFER_RULE ';'  */
#line 406 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[-1].ai_infer); located((yyval.statement), (yyloc)); }
#line 2682 "parser.tab.cc"
    break;

  case 65: /* EXECUTABLE_STATEMENT_RULE: "identifier" ':'  */
#line 407 "scanner_parser/parser.yy"
                     { (yyval.statement)=located(new AST_LABEL_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2688 "parser.tab.cc"
    break;

  case 66: /* EXECUTABLE_STATEMENT_RULE: ';'  */
#line 408 "scanner_parser/parser.yy"
          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE(located(new AST_LITERAL(1), (yyloc))), (yyloc)); }
#line 2694 "parser.tab.cc"
    break;

  case 67: /* RETURN_STATEMENT: "'return'" EXPRESSION_RULE ';'  */
#line 411 "scanner_parser/parser.yy"
                                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT((yyvsp[-1].expression)), (yyloc)); }
#line 2700 "parser.tab.cc"
    break;

  case 68: /* RETURN_STATEMENT: "'return'" ';'  */
#line 412 "scanner_parser/parser.yy"
                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT(), (yyloc)); }
#line 2706 "parser.tab.cc"
    break;

  case 69: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'->'" "identifier" ';'  */
#line 415 "scanner_parser/parser.yy"
                                                               { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2712 "parser.tab.cc"
    break;

  case 70: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'->'" '(' INFER_TENSOR_LIST ')' ';'  */
#line 416 "scanner_parser/parser.yy"
                                                                              { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},*(yyvsp[-2].identifier_list)), (yyloc)); }
#line 2718 "parser.tab.cc"
    break;

  case 71: /* INFER_STATEMENT: "'infer'" "identifier" '(' INFER_MULTI_TENSOR_LIST ')' "'->'" INFER_OUTPUT_LIST ';'  */
#line 417 "scanner_parser/parser.yy"
                                                                                   { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),*(yyvsp[-4].identifier_list),*(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2724 "parser.tab.cc"
    break;

  case 72: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'>'" "identifier" ';'  */
#line 418 "scanner_parser/parser.yy"
                                                                 { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2730 "parser.tab.cc"
    break;

  case 73: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'>'" '(' INFER_TENSOR_LIST ')' ';'  */
#line 419 "scanner_parser/parser.yy"
                                                                                { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},*(yyvsp[-2].identifier_list)), (yyloc)); }
#line 2736 "parser.tab.cc"
    break;

  case 74: /* INFER_STATEMENT: "'infer'" "identifier" '(' INFER_MULTI_TENSOR_LIST ')' "'>'" INFER_OUTPUT_LIST ';'  */
#line 420 "scanner_parser/parser.yy"
                                                                                     { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),*(yyvsp[-4].identifier_list),*(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2742 "parser.tab.cc"
    break;

  case 75: /* INFER_TENSOR_LIST: "identifier"  */
#line 422 "scanner_parser/parser.yy"
                 { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[0].string_val))}); }
#line 2748 "parser.tab.cc"
    break;

  case 76: /* INFER_TENSOR_LIST: INFER_TENSOR_LIST ',' "identifier"  */
#line 423 "scanner_parser/parser.yy"
                                       { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 2754 "parser.tab.cc"
    break;

  case 77: /* INFER_MULTI_TENSOR_LIST: "identifier" ',' "identifier"  */
#line 425 "scanner_parser/parser.yy"
                                { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[-2].string_val)),string((yyvsp[0].string_val))}); }
#line 2760 "parser.tab.cc"
    break;

  case 78: /* INFER_MULTI_TENSOR_LIST: INFER_MULTI_TENSOR_LIST ',' "identifier"  */
#line 426 "scanner_parser/parser.yy"
                                             { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 2766 "parser.tab.cc"
    break;

  case 79: /* INFER_OUTPUT_LIST: "identifier"  */
#line 428 "scanner_parser/parser.yy"
                 { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[0].string_val))}); }
#line 2772 "parser.tab.cc"
    break;

  case 80: /* INFER_OUTPUT_LIST: '(' INFER_TENSOR_LIST ')'  */
#line 429 "scanner_parser/parser.yy"
                                { (yyval.identifier_list)=(yyvsp[-1].identifier_list); }
#line 2778 "parser.tab.cc"
    break;

  case 81: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" '(' "identifier" ',' EXPRESSION_RULE ')' ';'  */
#line 432 "scanner_parser/parser.yy"
                                                             { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-4].string_val)),(yyvsp[-2].expression),nullptr), (yyloc)); }
#line 2784 "parser.tab.cc"
    break;

  case 82: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" '(' "identifier" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')' ';'  */
#line 433 "scanner_parser/parser.yy"
                                                                                 { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-6].string_val)),(yyvsp[-4].expression),(yyvsp[-2].expression)), (yyloc)); }
#line 2790 "parser.tab.cc"
    break;

  case 83: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" "identifier" ',' EXPRESSION_RULE ';'  */
#line 434 "scanner_parser/parser.yy"
                                                     { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-3].string_val)),(yyvsp[-1].expression),nullptr), (yyloc)); }
#line 2796 "parser.tab.cc"
    break;

  case 84: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" "identifier" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ';'  */
#line 435 "scanner_parser/parser.yy"
                                                                         { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-5].string_val)),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc)); }
#line 2802 "parser.tab.cc"
    break;

  case 85: /* TENSOR_DECLARATION: "'tensor'" "identifier" PRECISION_NAME "string literal" TENSOR_INITIALIZER ';'  */
#line 437 "scanner_parser/parser.yy"
                                                                                           {
    TensorDeclarationData d; d.name=(yyvsp[-4].string_val); d.element_type=(yyvsp[-3].string_val); d.shape_csv=string((yyvsp[-2].string_val)).substr(1,string((yyvsp[-2].string_val)).size()-2); d.dynamic=(d.shape_csv=="dynamic"); d.rank=d.dynamic?0:1;
    long long total=1;
    if(!d.dynamic) {
        d.rank=0; size_t start=0;
        while(start<d.shape_csv.size()) {
            size_t pos=d.shape_csv.find(',',start); string part=d.shape_csv.substr(start,pos==string::npos?string::npos:pos-start);
            const auto first=part.find_first_not_of(" \t\r\n"),last=part.find_last_not_of(" \t\r\n");
            part=first==string::npos?string():part.substr(first,last-first+1);
            if(!part.empty() && part[0]=='+') part.erase(0,1);
            long long dimension=0; auto parsed=std::from_chars(part.data(),part.data()+part.size(),dimension);
            if(parsed.ec!=std::errc() || parsed.ptr!=part.data()+part.size() || dimension<=0 || total>std::numeric_limits<long long>::max()/dimension) total=0;
            else total*=dimension;
            ++d.rank; if(pos==string::npos) break; start=pos+1;
        }
    }
    d.total_elements=total;
    if((yyvsp[-1].tensor_values)) { d.initialized=true; d.values=*(yyvsp[-1].tensor_values); }
    (yyval.tensor_decl)=located(new AST_TENSOR_DECLARATION(d), (yyloc));
}
#line 2827 "parser.tab.cc"
    break;

  case 86: /* TENSOR_INITIALIZER: %empty  */
#line 457 "scanner_parser/parser.yy"
                           { (yyval.tensor_values)=nullptr; }
#line 2833 "parser.tab.cc"
    break;

  case 87: /* TENSOR_INITIALIZER: '=' '[' TENSOR_VALUES ']'  */
#line 458 "scanner_parser/parser.yy"
                                { (yyval.tensor_values)=(yyvsp[-1].tensor_values); }
#line 2839 "parser.tab.cc"
    break;

  case 88: /* TENSOR_INITIALIZER: '=' '[' ']'  */
#line 459 "scanner_parser/parser.yy"
                  { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>()); }
#line 2845 "parser.tab.cc"
    break;

  case 89: /* TENSOR_VALUES: TENSOR_NUMBER  */
#line 460 "scanner_parser/parser.yy"
                             { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>{(yyvsp[0].float_val)}); }
#line 2851 "parser.tab.cc"
    break;

  case 90: /* TENSOR_VALUES: TENSOR_VALUES ',' TENSOR_NUMBER  */
#line 461 "scanner_parser/parser.yy"
                                      {
        if((yyvsp[-2].tensor_values)->size()>=65536) { yyerror("tensor initializer exceeds 65536 elements"); YYERROR; }
        (yyval.tensor_values)=(yyvsp[-2].tensor_values); (yyval.tensor_values)->push_back((yyvsp[0].float_val));
    }
#line 2860 "parser.tab.cc"
    break;

  case 91: /* TENSOR_NUMBER: "integer literal"  */
#line 465 "scanner_parser/parser.yy"
                           { (yyval.float_val)=(yyvsp[0].integer_token).tensor; }
#line 2866 "parser.tab.cc"
    break;

  case 92: /* TENSOR_NUMBER: "float literal"  */
#line 466 "scanner_parser/parser.yy"
                    { (yyval.float_val)=(yyvsp[0].float_val); }
#line 2872 "parser.tab.cc"
    break;

  case 93: /* TENSOR_NUMBER: '-' "integer literal"  */
#line 467 "scanner_parser/parser.yy"
                                   { (yyval.float_val)=-(yyvsp[0].integer_token).tensor; }
#line 2878 "parser.tab.cc"
    break;

  case 94: /* TENSOR_NUMBER: '-' "float literal"  */
#line 468 "scanner_parser/parser.yy"
                                     { (yyval.float_val)=-(yyvsp[0].float_val); }
#line 2884 "parser.tab.cc"
    break;

  case 95: /* TENSOR_NUMBER: "'true'"  */
#line 469 "scanner_parser/parser.yy"
           { (yyval.float_val)=1.0; }
#line 2890 "parser.tab.cc"
    break;

  case 96: /* TENSOR_NUMBER: "'false'"  */
#line 470 "scanner_parser/parser.yy"
            { (yyval.float_val)=0.0; }
#line 2896 "parser.tab.cc"
    break;

  case 97: /* $@1: %empty  */
#line 472 "scanner_parser/parser.yy"
                                        { current_model=ModelDeclarationData(); current_model.name=(yyvsp[-1].string_val); }
#line 2902 "parser.tab.cc"
    break;

  case 98: /* MODEL_DECLARATION: "'model'" "identifier" '{' $@1 MODEL_FIELD_LIST '}' ';'  */
#line 472 "scanner_parser/parser.yy"
                                                                                                                                  { (yyval.model_decl)=located(new AST_MODEL_DECLARATION(current_model), (yyloc)); }
#line 2908 "parser.tab.cc"
    break;

  case 101: /* MODEL_FIELD: "'format'" FORMAT_NAME ';'  */
#line 474 "scanner_parser/parser.yy"
                                    { current_model.format=(yyvsp[-1].string_val); }
#line 2914 "parser.tab.cc"
    break;

  case 102: /* MODEL_FIELD: "'path'" "string literal" ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                           { current_model.path=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2920 "parser.tab.cc"
    break;

  case 103: /* MODEL_FIELD: "'task'" "string literal" ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                                                                                      { current_model.task=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2926 "parser.tab.cc"
    break;

  case 104: /* MODEL_FIELD: "'precision'" PRECISION_NAME ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                      { current_model.precision=(yyvsp[-1].string_val); }
#line 2932 "parser.tab.cc"
    break;

  case 105: /* MODEL_FIELD: "'input_shape'" "string literal" ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                       { string shape_val=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); if(current_model.input_shape.empty()) current_model.input_shape=shape_val; current_model.input_shapes.push_back(shape_val); }
#line 2938 "parser.tab.cc"
    break;

  case 106: /* MODEL_FIELD: "'output_shape'" "string literal" ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { string shape_val=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); if(current_model.output_shape.empty()) current_model.output_shape=shape_val; current_model.output_shapes.push_back(shape_val); }
#line 2944 "parser.tab.cc"
    break;

  case 108: /* MODEL_FIELD: "'compact'" "'true'" ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_model.compact=true; }
#line 2950 "parser.tab.cc"
    break;

  case 109: /* MODEL_FIELD: "'compact'" "'false'" ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               { current_model.compact=false; }
#line 2956 "parser.tab.cc"
    break;

  case 110: /* MODEL_FIELD: "'quality_guardrail'" "identifier" "'>='" "integer literal" ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                { current_model.has_quality_guardrail=true; current_model.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2962 "parser.tab.cc"
    break;

  case 111: /* BACKEND_LIST: BACKEND_LIST ',' BACKEND_NAME  */
#line 475 "scanner_parser/parser.yy"
                                            { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2968 "parser.tab.cc"
    break;

  case 112: /* BACKEND_LIST: BACKEND_NAME  */
#line 475 "scanner_parser/parser.yy"
                                                                                                               { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2974 "parser.tab.cc"
    break;

  case 113: /* $@2: %empty  */
#line 477 "scanner_parser/parser.yy"
                                                    { current_contract=GreenAIContractData(); current_contract.name=(yyvsp[-1].string_val); }
#line 2980 "parser.tab.cc"
    break;

  case 114: /* GREENAI_CONTRACT: "'greenai_contract'" "identifier" '{' $@2 CONTRACT_FIELD_LIST '}' ';'  */
#line 477 "scanner_parser/parser.yy"
                                                                                                                                                      { (yyval.greenai_contract)=located(new AST_GREENAI_CONTRACT(current_contract), (yyloc)); }
#line 2986 "parser.tab.cc"
    break;

  case 117: /* CONTRACT_FIELD: "'functional_unit'" "string literal" ';'  */
#line 479 "scanner_parser/parser.yy"
                                                   { current_contract.functional_unit=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_functional_unit=true; }
#line 2992 "parser.tab.cc"
    break;

  case 118: /* CONTRACT_FIELD: "'success_criteria'" "string literal" ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                   { current_contract.success_criteria=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_success_criteria=true; }
#line 2998 "parser.tab.cc"
    break;

  case 119: /* CONTRACT_FIELD: "'boundary'" BOUNDARY_LIST ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                            { current_contract.has_boundary=true; }
#line 3004 "parser.tab.cc"
    break;

  case 120: /* CONTRACT_FIELD: "'measurement_quality'" MQ_NAME ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                      { current_contract.measurement_quality=(yyvsp[-1].string_val); current_contract.has_mq=true; }
#line 3010 "parser.tab.cc"
    break;

  case 121: /* CONTRACT_FIELD: "'data_quality'" DQ_NAME ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.data_quality=(yyvsp[-1].string_val); current_contract.has_dq=true; }
#line 3016 "parser.tab.cc"
    break;

  case 122: /* CONTRACT_FIELD: "'carbon_factor'" "'location'" "integer literal" ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         { current_contract.carbon_factor_scope="location"; current_contract.carbon_factor=(yyvsp[-1].integer_token); current_contract.has_carbon_factor=true; }
#line 3022 "parser.tab.cc"
    break;

  case 123: /* CONTRACT_FIELD: "'energy_budget_j'" "integer literal" ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.energy_budget_j=(yyvsp[-1].integer_token); }
#line 3028 "parser.tab.cc"
    break;

  case 124: /* CONTRACT_FIELD: "'carbon_budget_gco2e'" "integer literal" ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_contract.carbon_budget_gco2e=(yyvsp[-1].integer_token); }
#line 3034 "parser.tab.cc"
    break;

  case 125: /* CONTRACT_FIELD: "'quality_guardrail'" "identifier" "'>='" "integer literal" ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { current_contract.has_quality_guardrail=true; current_contract.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 3040 "parser.tab.cc"
    break;

  case 126: /* CONTRACT_FIELD: "'evidence_retention'" "string literal" ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  { current_contract.evidence_retention=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 3046 "parser.tab.cc"
    break;

  case 127: /* CONTRACT_FIELD: "'claims_mode'" "'evidence_only'" ';'  */
#line 479 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { current_contract.claims_mode="evidence_only"; }
#line 3052 "parser.tab.cc"
    break;

  case 128: /* BOUNDARY_LIST: BOUNDARY_LIST ',' BOUNDARY_NAME  */
#line 480 "scanner_parser/parser.yy"
                                               { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 3058 "parser.tab.cc"
    break;

  case 129: /* BOUNDARY_LIST: BOUNDARY_NAME  */
#line 480 "scanner_parser/parser.yy"
                                                                                                            { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 3064 "parser.tab.cc"
    break;

  case 130: /* $@3: %empty  */
#line 482 "scanner_parser/parser.yy"
                                                    { current_measure=GreenAIMeasurementData(); current_measure.workload=(yyvsp[-1].string_val); }
#line 3070 "parser.tab.cc"
    break;

  case 131: /* GREENAI_MEASUREMENT: "'greenai_measure'" "identifier" '{' $@3 MEASURE_FIELD_LIST '}' ';'  */
#line 482 "scanner_parser/parser.yy"
                                                                                                                                                          { (yyval.greenai_measure)=located(new AST_GREENAI_MEASUREMENT(current_measure), (yyloc)); }
#line 3076 "parser.tab.cc"
    break;

  case 134: /* MEASURE_FIELD: "identifier" "integer literal" ';'  */
#line 484 "scanner_parser/parser.yy"
                                          { string n=(yyvsp[-2].string_val); if(n=="inferences") current_measure.inferences=(yyvsp[-1].integer_token); else if(n=="watts") current_measure.watts=(yyvsp[-1].integer_token); else if(n=="seconds") current_measure.seconds=(yyvsp[-1].integer_token); }
#line 3082 "parser.tab.cc"
    break;

  case 135: /* MEASURE_FIELD: "identifier" "identifier" ';'  */
#line 484 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                          { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 3088 "parser.tab.cc"
    break;

  case 136: /* $@4: %empty  */
#line 487 "scanner_parser/parser.yy"
                                           { shorthand_begin_c3eco(C3EcoDeclarationKind::CertificationProfile, (yyvsp[-1].string_val)); }
#line 3094 "parser.tab.cc"
    break;

  case 137: /* C3ECO_DECLARATION: "'certification_profile'" "identifier" '{' $@4 C3ECO_FIELD_LIST '}' ';'  */
#line 487 "scanner_parser/parser.yy"
                                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3100 "parser.tab.cc"
    break;

  case 138: /* $@5: %empty  */
#line 488 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::Certification, (yyvsp[-1].string_val)); }
#line 3106 "parser.tab.cc"
    break;

  case 139: /* C3ECO_DECLARATION: "'certification'" "identifier" '{' $@5 C3ECO_FIELD_LIST '}' ';'  */
#line 488 "scanner_parser/parser.yy"
                                                                                                                                { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3112 "parser.tab.cc"
    break;

  case 140: /* $@6: %empty  */
#line 489 "scanner_parser/parser.yy"
                                     { shorthand_begin_c3eco(C3EcoDeclarationKind::FunctionalUnit, (yyvsp[-1].string_val)); }
#line 3118 "parser.tab.cc"
    break;

  case 141: /* C3ECO_DECLARATION: "'functional_unit'" "identifier" '{' $@6 C3ECO_FIELD_LIST '}' ';'  */
#line 489 "scanner_parser/parser.yy"
                                                                                                                                   { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3124 "parser.tab.cc"
    break;

  case 142: /* $@7: %empty  */
#line 490 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Workload, (yyvsp[-1].string_val)); }
#line 3130 "parser.tab.cc"
    break;

  case 143: /* C3ECO_DECLARATION: "'workload'" "identifier" '{' $@7 C3ECO_FIELD_LIST '}' ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3136 "parser.tab.cc"
    break;

  case 144: /* $@8: %empty  */
#line 491 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Boundary, (yyvsp[-1].string_val)); }
#line 3142 "parser.tab.cc"
    break;

  case 145: /* C3ECO_DECLARATION: "'boundary'" "identifier" '{' $@8 C3ECO_FIELD_LIST '}' ';'  */
#line 491 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3148 "parser.tab.cc"
    break;

  case 146: /* $@9: %empty  */
#line 492 "scanner_parser/parser.yy"
                                      { shorthand_begin_c3eco(C3EcoDeclarationKind::MeasurementPlan, (yyvsp[-1].string_val)); }
#line 3154 "parser.tab.cc"
    break;

  case 147: /* C3ECO_DECLARATION: "'measurement_plan'" "identifier" '{' $@9 C3ECO_FIELD_LIST '}' ';'  */
#line 492 "scanner_parser/parser.yy"
                                                                                                                                     { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3160 "parser.tab.cc"
    break;

  case 148: /* $@10: %empty  */
#line 493 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::AILifecycle, (yyvsp[-1].string_val)); }
#line 3166 "parser.tab.cc"
    break;

  case 149: /* C3ECO_DECLARATION: "'ai_lifecycle'" "identifier" '{' $@10 C3ECO_FIELD_LIST '}' ';'  */
#line 493 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3172 "parser.tab.cc"
    break;

  case 150: /* $@11: %empty  */
#line 494 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::RAGPipeline, (yyvsp[-1].string_val)); }
#line 3178 "parser.tab.cc"
    break;

  case 151: /* C3ECO_DECLARATION: "'rag_pipeline'" "identifier" '{' $@11 C3ECO_FIELD_LIST '}' ';'  */
#line 494 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3184 "parser.tab.cc"
    break;

  case 152: /* $@12: %empty  */
#line 495 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::TokenBudget, (yyvsp[-1].string_val)); }
#line 3190 "parser.tab.cc"
    break;

  case 153: /* C3ECO_DECLARATION: "'token_budget'" "identifier" '{' $@12 C3ECO_FIELD_LIST '}' ';'  */
#line 495 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3196 "parser.tab.cc"
    break;

  case 154: /* $@13: %empty  */
#line 496 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::ModelRouting, (yyvsp[-1].string_val)); }
#line 3202 "parser.tab.cc"
    break;

  case 155: /* C3ECO_DECLARATION: "'model_routing'" "identifier" '{' $@13 C3ECO_FIELD_LIST '}' ';'  */
#line 496 "scanner_parser/parser.yy"
                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3208 "parser.tab.cc"
    break;

  case 156: /* $@14: %empty  */
#line 497 "scanner_parser/parser.yy"
                                { shorthand_begin_c3eco(C3EcoDeclarationKind::Guardrails, (yyvsp[-1].string_val)); }
#line 3214 "parser.tab.cc"
    break;

  case 157: /* C3ECO_DECLARATION: "'guardrails'" "identifier" '{' $@14 C3ECO_FIELD_LIST '}' ';'  */
#line 497 "scanner_parser/parser.yy"
                                                                                                                          { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3220 "parser.tab.cc"
    break;

  case 160: /* C3ECO_FIELD: C3ECO_FIELD_NAME "string literal" ';'  */
#line 500 "scanner_parser/parser.yy"
                                          { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::String, shorthand_unquote((yyvsp[-1].string_val))); }
#line 3226 "parser.tab.cc"
    break;

  case 161: /* C3ECO_FIELD: C3ECO_FIELD_NAME C3ECO_IDENTIFIER_VALUE ';'  */
#line 501 "scanner_parser/parser.yy"
                                                  { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Identifier, (yyvsp[-1].string_val) == nullptr ? "" : std::string((yyvsp[-1].string_val))); }
#line 3232 "parser.tab.cc"
    break;

  case 162: /* C3ECO_FIELD: C3ECO_FIELD_NAME "integer literal" ';'  */
#line 502 "scanner_parser/parser.yy"
                                       { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Integer, std::to_string((yyvsp[-1].integer_token))); }
#line 3238 "parser.tab.cc"
    break;

  case 163: /* C3ECO_FIELD: C3ECO_FIELD_NAME "float literal" ';'  */
#line 503 "scanner_parser/parser.yy"
                                         { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Decimal, shorthand_decimal_text((yyvsp[-1].float_val))); }
#line 3244 "parser.tab.cc"
    break;

  case 164: /* C3ECO_FIELD: C3ECO_FIELD_NAME "'true'" ';'  */
#line 504 "scanner_parser/parser.yy"
                                { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "true"); }
#line 3250 "parser.tab.cc"
    break;

  case 165: /* C3ECO_FIELD: C3ECO_FIELD_NAME "'false'" ';'  */
#line 505 "scanner_parser/parser.yy"
                                 { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "false"); }
#line 3256 "parser.tab.cc"
    break;

  case 166: /* C3ECO_FIELD_NAME: "identifier"  */
#line 507 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3262 "parser.tab.cc"
    break;

  case 167: /* C3ECO_FIELD_NAME: "'carbon_factor'"  */
#line 508 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"carbon_factor"; }
#line 3268 "parser.tab.cc"
    break;

  case 168: /* C3ECO_FIELD_NAME: "'fallback'"  */
#line 509 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3274 "parser.tab.cc"
    break;

  case 169: /* C3ECO_FIELD_NAME: "'quality_guardrail'"  */
#line 510 "scanner_parser/parser.yy"
                        { (yyval.string_val)=(char*)"quality_guardrail"; }
#line 3280 "parser.tab.cc"
    break;

  case 170: /* C3ECO_FIELD_NAME: "'functional_unit'"  */
#line 511 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(char*)"functional_unit"; }
#line 3286 "parser.tab.cc"
    break;

  case 171: /* C3ECO_FIELD_NAME: "'boundary'"  */
#line 512 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"boundary"; }
#line 3292 "parser.tab.cc"
    break;

  case 172: /* C3ECO_IDENTIFIER_VALUE: "identifier"  */
#line 515 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3298 "parser.tab.cc"
    break;

  case 173: /* C3ECO_IDENTIFIER_VALUE: BOUNDARY_NAME  */
#line 516 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3304 "parser.tab.cc"
    break;

  case 174: /* C3ECO_IDENTIFIER_VALUE: MQ_NAME  */
#line 517 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3310 "parser.tab.cc"
    break;

  case 175: /* C3ECO_IDENTIFIER_VALUE: DQ_NAME  */
#line 518 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3316 "parser.tab.cc"
    break;

  case 176: /* C3ECO_IDENTIFIER_VALUE: "'location'"  */
#line 519 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"location"; }
#line 3322 "parser.tab.cc"
    break;

  case 177: /* C3ECO_IDENTIFIER_VALUE: "'evidence_only'"  */
#line 520 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"evidence_only"; }
#line 3328 "parser.tab.cc"
    break;

  case 178: /* C3ECO_IDENTIFIER_VALUE: "'fallback'"  */
#line 521 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3334 "parser.tab.cc"
    break;

  case 179: /* FORMAT_NAME: "'onnx'"  */
#line 523 "scanner_parser/parser.yy"
                  {(yyval.string_val)=(char*)"onnx";}
#line 3340 "parser.tab.cc"
    break;

  case 180: /* FORMAT_NAME: "'engine'"  */
#line 523 "scanner_parser/parser.yy"
                                               {(yyval.string_val)=(char*)"engine";}
#line 3346 "parser.tab.cc"
    break;

  case 181: /* FORMAT_NAME: "'torchscript'"  */
#line 523 "scanner_parser/parser.yy"
                                                                                   {(yyval.string_val)=(char*)"torchscript";}
#line 3352 "parser.tab.cc"
    break;

  case 182: /* FORMAT_NAME: "'openvino_ir'"  */
#line 523 "scanner_parser/parser.yy"
                                                                                                                            {(yyval.string_val)=(char*)"openvino_ir";}
#line 3358 "parser.tab.cc"
    break;

  case 183: /* FORMAT_NAME: "'gguf'"  */
#line 523 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"gguf";}
#line 3364 "parser.tab.cc"
    break;

  case 184: /* PRECISION_NAME: "'int8'"  */
#line 524 "scanner_parser/parser.yy"
                     {(yyval.string_val)=(char*)"int8";}
#line 3370 "parser.tab.cc"
    break;

  case 185: /* PRECISION_NAME: "'uint8'"  */
#line 524 "scanner_parser/parser.yy"
                                                 {(yyval.string_val)=(char*)"uint8";}
#line 3376 "parser.tab.cc"
    break;

  case 186: /* PRECISION_NAME: "'int4'"  */
#line 524 "scanner_parser/parser.yy"
                                                                             {(yyval.string_val)=(char*)"int4";}
#line 3382 "parser.tab.cc"
    break;

  case 187: /* PRECISION_NAME: "'int32'"  */
#line 524 "scanner_parser/parser.yy"
                                                                                                         {(yyval.string_val)=(char*)"int32";}
#line 3388 "parser.tab.cc"
    break;

  case 188: /* PRECISION_NAME: "'int64'"  */
#line 524 "scanner_parser/parser.yy"
                                                                                                                                      {(yyval.string_val)=(char*)"int64";}
#line 3394 "parser.tab.cc"
    break;

  case 189: /* PRECISION_NAME: "'bool'"  */
#line 524 "scanner_parser/parser.yy"
                                                                                                                                                                  {(yyval.string_val)=(char*)"bool";}
#line 3400 "parser.tab.cc"
    break;

  case 190: /* PRECISION_NAME: "'fp16'"  */
#line 524 "scanner_parser/parser.yy"
                                                                                                                                                                                             {(yyval.string_val)=(char*)"fp16";}
#line 3406 "parser.tab.cc"
    break;

  case 191: /* PRECISION_NAME: "'fp32'"  */
#line 524 "scanner_parser/parser.yy"
                                                                                                                                                                                                                        {(yyval.string_val)=(char*)"fp32";}
#line 3412 "parser.tab.cc"
    break;

  case 192: /* PRECISION_NAME: "'bf16'"  */
#line 524 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                   {(yyval.string_val)=(char*)"bf16";}
#line 3418 "parser.tab.cc"
    break;

  case 193: /* PRECISION_NAME: "'fp64'"  */
#line 524 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                              {(yyval.string_val)=(char*)"fp64";}
#line 3424 "parser.tab.cc"
    break;

  case 194: /* PRECISION_NAME: "'float'"  */
#line 524 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                          {(yyval.string_val)=(char*)"float";}
#line 3430 "parser.tab.cc"
    break;

  case 195: /* BACKEND_NAME: "'tensorrt'"  */
#line 525 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"tensorrt";}
#line 3436 "parser.tab.cc"
    break;

  case 196: /* BACKEND_NAME: "'onnxruntime_tensorrt'"  */
#line 525 "scanner_parser/parser.yy"
                                                                      {(yyval.string_val)=(char*)"onnxruntime_tensorrt";}
#line 3442 "parser.tab.cc"
    break;

  case 197: /* BACKEND_NAME: "'onnxruntime_cuda'"  */
#line 525 "scanner_parser/parser.yy"
                                                                                                                             {(yyval.string_val)=(char*)"onnxruntime_cuda";}
#line 3448 "parser.tab.cc"
    break;

  case 198: /* BACKEND_NAME: "'onnxruntime_cpu'"  */
#line 525 "scanner_parser/parser.yy"
                                                                                                                                                                               {(yyval.string_val)=(char*)"onnxruntime_cpu";}
#line 3454 "parser.tab.cc"
    break;

  case 199: /* BACKEND_NAME: "'openvino'"  */
#line 525 "scanner_parser/parser.yy"
                                                                                                                                                                                                                         {(yyval.string_val)=(char*)"openvino";}
#line 3460 "parser.tab.cc"
    break;

  case 200: /* BACKEND_NAME: "'libtorch'"  */
#line 525 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                            {(yyval.string_val)=(char*)"libtorch";}
#line 3466 "parser.tab.cc"
    break;

  case 201: /* BACKEND_NAME: "'llamacpp'"  */
#line 525 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                               {(yyval.string_val)=(char*)"llamacpp";}
#line 3472 "parser.tab.cc"
    break;

  case 202: /* BACKEND_NAME: "'fallback'"  */
#line 525 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                  {(yyval.string_val)=(char*)"fallback";}
#line 3478 "parser.tab.cc"
    break;

  case 203: /* MQ_NAME: "'MQ1'"  */
#line 526 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"MQ1";}
#line 3484 "parser.tab.cc"
    break;

  case 204: /* MQ_NAME: "'MQ2'"  */
#line 526 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"MQ2";}
#line 3490 "parser.tab.cc"
    break;

  case 205: /* MQ_NAME: "'MQ3'"  */
#line 526 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"MQ3";}
#line 3496 "parser.tab.cc"
    break;

  case 206: /* MQ_NAME: "'MQ4'"  */
#line 526 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"MQ4";}
#line 3502 "parser.tab.cc"
    break;

  case 207: /* DQ_NAME: "'DQ1'"  */
#line 527 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"DQ1";}
#line 3508 "parser.tab.cc"
    break;

  case 208: /* DQ_NAME: "'DQ2'"  */
#line 527 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"DQ2";}
#line 3514 "parser.tab.cc"
    break;

  case 209: /* DQ_NAME: "'DQ3'"  */
#line 527 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"DQ3";}
#line 3520 "parser.tab.cc"
    break;

  case 210: /* DQ_NAME: "'DQ4'"  */
#line 527 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"DQ4";}
#line 3526 "parser.tab.cc"
    break;

  case 211: /* BOUNDARY_NAME: "'compute'"  */
#line 528 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"compute";}
#line 3532 "parser.tab.cc"
    break;

  case 212: /* BOUNDARY_NAME: "'accelerator'"  */
#line 528 "scanner_parser/parser.yy"
                                                            {(yyval.string_val)=(char*)"accelerator";}
#line 3538 "parser.tab.cc"
    break;

  case 213: /* BOUNDARY_NAME: "'storage'"  */
#line 528 "scanner_parser/parser.yy"
                                                                                                 {(yyval.string_val)=(char*)"storage";}
#line 3544 "parser.tab.cc"
    break;

  case 214: /* BOUNDARY_NAME: "'network'"  */
#line 528 "scanner_parser/parser.yy"
                                                                                                                                  {(yyval.string_val)=(char*)"network";}
#line 3550 "parser.tab.cc"
    break;

  case 215: /* BOUNDARY_NAME: "'ci_cd'"  */
#line 528 "scanner_parser/parser.yy"
                                                                                                                                                                 {(yyval.string_val)=(char*)"ci_cd";}
#line 3556 "parser.tab.cc"
    break;

  case 216: /* BOUNDARY_NAME: "'thirdparty'"  */
#line 528 "scanner_parser/parser.yy"
                                                                                                                                                                                                   {(yyval.string_val)=(char*)"thirdparty";}
#line 3562 "parser.tab.cc"
    break;

  case 217: /* AI_INFER_RULE: "'ai_infer'" '(' "string literal" ',' "string literal" ',' "string literal" ')'  */
#line 530 "scanner_parser/parser.yy"
                                                                                             {
    if ((string((yyvsp[-7].string_val))!="ai_infer" && string((yyvsp[-7].string_val))!="aiinfer")) {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedAIInferBuiltin,
                                    "expected ai_infer builtin", (yyloc));
        YYERROR;
    }
    (yyval.ai_infer)=located(new AST_AI_INFER_RULE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),string((yyvsp[-1].string_val))), (yyloc));
}
#line 3575 "parser.tab.cc"
    break;

  case 218: /* GREENAI_REPORT_RULE: "'greenai'" '(' "string literal" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')'  */
#line 539 "scanner_parser/parser.yy"
                                                                                                                               {
    if (string((yyvsp[-9].string_val))!="greenai") {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedGreenAIReportBuiltin,
                                    "expected greenai report builtin", (yyloc));
        YYERROR;
    }
    (yyval.greenai_report)=located(new AST_GREENAI_REPORT_RULE(string((yyvsp[-7].string_val)),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc));
}
#line 3588 "parser.tab.cc"
    break;

  case 219: /* EXPRESSION_RULE: EXPRESSION_RULE '+' EXPRESSION_RULE  */
#line 549 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"+"), (yyloc)); }
#line 3594 "parser.tab.cc"
    break;

  case 220: /* EXPRESSION_RULE: EXPRESSION_RULE '-' EXPRESSION_RULE  */
#line 550 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"-"), (yyloc)); }
#line 3600 "parser.tab.cc"
    break;

  case 221: /* EXPRESSION_RULE: EXPRESSION_RULE '*' EXPRESSION_RULE  */
#line 551 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"*"), (yyloc)); }
#line 3606 "parser.tab.cc"
    break;

  case 222: /* EXPRESSION_RULE: EXPRESSION_RULE '/' EXPRESSION_RULE  */
#line 552 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"/"), (yyloc)); }
#line 3612 "parser.tab.cc"
    break;

  case 223: /* EXPRESSION_RULE: EXPRESSION_RULE '%' EXPRESSION_RULE  */
#line 553 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"%"), (yyloc)); }
#line 3618 "parser.tab.cc"
    break;

  case 224: /* EXPRESSION_RULE: EXPRESSION_RULE "'<'" EXPRESSION_RULE  */
#line 554 "scanner_parser/parser.yy"
                                           { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<"), (yyloc)); }
#line 3624 "parser.tab.cc"
    break;

  case 225: /* EXPRESSION_RULE: EXPRESSION_RULE "'<='" EXPRESSION_RULE  */
#line 555 "scanner_parser/parser.yy"
                                                    { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<="), (yyloc)); }
#line 3630 "parser.tab.cc"
    break;

  case 226: /* EXPRESSION_RULE: EXPRESSION_RULE "'>'" EXPRESSION_RULE  */
#line 556 "scanner_parser/parser.yy"
                                              { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">"), (yyloc)); }
#line 3636 "parser.tab.cc"
    break;

  case 227: /* EXPRESSION_RULE: EXPRESSION_RULE "'>='" EXPRESSION_RULE  */
#line 557 "scanner_parser/parser.yy"
                                                       { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">="), (yyloc)); }
#line 3642 "parser.tab.cc"
    break;

  case 228: /* EXPRESSION_RULE: EXPRESSION_RULE "'=='" EXPRESSION_RULE  */
#line 558 "scanner_parser/parser.yy"
                                            { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"=="), (yyloc)); }
#line 3648 "parser.tab.cc"
    break;

  case 229: /* EXPRESSION_RULE: EXPRESSION_RULE "'!='" EXPRESSION_RULE  */
#line 559 "scanner_parser/parser.yy"
                                                { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"!="), (yyloc)); }
#line 3654 "parser.tab.cc"
    break;

  case 230: /* EXPRESSION_RULE: EXPRESSION_RULE "'||'" EXPRESSION_RULE  */
#line 560 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"||"), (yyloc)); }
#line 3660 "parser.tab.cc"
    break;

  case 231: /* EXPRESSION_RULE: EXPRESSION_RULE "'&&'" EXPRESSION_RULE  */
#line 561 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"&&"), (yyloc)); }
#line 3666 "parser.tab.cc"
    break;

  case 232: /* EXPRESSION_RULE: '-' EXPRESSION_RULE  */
#line 562 "scanner_parser/parser.yy"
                                       { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[0].expression),"-"), (yyloc)); }
#line 3672 "parser.tab.cc"
    break;

  case 233: /* EXPRESSION_RULE: '(' EXPRESSION_RULE ')'  */
#line 563 "scanner_parser/parser.yy"
                              { (yyval.expression)=(yyvsp[-1].expression); located((yyval.expression), (yyloc)); }
#line 3678 "parser.tab.cc"
    break;

  case 234: /* EXPRESSION_RULE: "identifier" '(' EXPRESSION_LIST_OPT ')'  */
#line 564 "scanner_parser/parser.yy"
                                             { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3684 "parser.tab.cc"
    break;

  case 235: /* EXPRESSION_RULE: VARIABLE_RULE  */
#line 565 "scanner_parser/parser.yy"
                    { (yyval.expression)=(yyvsp[0].variable); }
#line 3690 "parser.tab.cc"
    break;

  case 236: /* EXPRESSION_RULE: "integer literal"  */
#line 566 "scanner_parser/parser.yy"
                  { (yyval.expression)=located(new AST_LITERAL((yyvsp[0].integer_token)), (yyloc)); }
#line 3696 "parser.tab.cc"
    break;

  case 237: /* EXPRESSION_RULE: "float literal"  */
#line 567 "scanner_parser/parser.yy"
                    { (yyval.expression)=located(new AST_FLOAT_LITERAL((yyvsp[0].float_val)), (yyloc)); }
#line 3702 "parser.tab.cc"
    break;

  case 238: /* EXPRESSION_RULE: "string literal"  */
#line 568 "scanner_parser/parser.yy"
                     { (yyval.expression)=located(new AST_STRING_LITERAL(string((yyvsp[0].string_val))), (yyloc)); }
#line 3708 "parser.tab.cc"
    break;

  case 239: /* EXPRESSION_RULE: "'true'"  */
#line 569 "scanner_parser/parser.yy"
           { (yyval.expression)=located(new AST_BOOL_LITERAL(true), (yyloc)); }
#line 3714 "parser.tab.cc"
    break;

  case 240: /* EXPRESSION_RULE: "'false'"  */
#line 570 "scanner_parser/parser.yy"
            { (yyval.expression)=located(new AST_BOOL_LITERAL(false), (yyloc)); }
#line 3720 "parser.tab.cc"
    break;

  case 241: /* EXPRESSION_LIST_OPT: EXPRESSION_LIST_RULE  */
#line 573 "scanner_parser/parser.yy"
                           { (yyval.expression_list)=(yyvsp[0].expression_list); }
#line 3726 "parser.tab.cc"
    break;

  case 242: /* EXPRESSION_LIST_OPT: %empty  */
#line 574 "scanner_parser/parser.yy"
             { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); }
#line 3732 "parser.tab.cc"
    break;

  case 243: /* EXPRESSION_LIST_RULE: EXPRESSION_LIST_RULE ',' EXPRESSION_RULE  */
#line 577 "scanner_parser/parser.yy"
                                               { (yyval.expression_list)=(yyvsp[-2].expression_list); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3738 "parser.tab.cc"
    break;

  case 244: /* EXPRESSION_LIST_RULE: EXPRESSION_RULE  */
#line 578 "scanner_parser/parser.yy"
                      { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3744 "parser.tab.cc"
    break;

  case 245: /* VARIABLE_RULE: "identifier"  */
#line 581 "scanner_parser/parser.yy"
                 { (yyval.variable)=located(new AST_SIMPLE_VARIABLE(string((yyvsp[0].string_val))), (yyloc)); }
#line 3750 "parser.tab.cc"
    break;

  case 246: /* VARIABLE_RULE: "identifier" '[' EXPRESSION_RULE ']'  */
#line 582 "scanner_parser/parser.yy"
                                         { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 3756 "parser.tab.cc"
    break;

  case 247: /* READ_VARIABLE_LIST_RULE: READ_VARIABLE_LIST_RULE ',' VARIABLE_RULE  */
#line 585 "scanner_parser/parser.yy"
                                                { (yyval.read_statement)=(yyvsp[-2].read_statement); (yyval.read_statement)->push_back((yyvsp[0].variable)); located((yyval.read_statement), (yyloc)); }
#line 3762 "parser.tab.cc"
    break;

  case 248: /* READ_VARIABLE_LIST_RULE: VARIABLE_RULE  */
#line 586 "scanner_parser/parser.yy"
                    { (yyval.read_statement)=located(new AST_READ_RULE(), (yyloc)); (yyval.read_statement)->push_back((yyvsp[0].variable)); }
#line 3768 "parser.tab.cc"
    break;

  case 249: /* PRINT_VARIABLE_LIST_RULE: PRINT_VARIABLE_LIST_RULE ',' EXPRESSION_RULE  */
#line 589 "scanner_parser/parser.yy"
                                                   { (yyval.print_statement)=(yyvsp[-2].print_statement); (yyval.print_statement)->push_back((yyvsp[0].expression)); located((yyval.print_statement), (yyloc)); }
#line 3774 "parser.tab.cc"
    break;

  case 250: /* PRINT_VARIABLE_LIST_RULE: EXPRESSION_RULE  */
#line 590 "scanner_parser/parser.yy"
                      { (yyval.print_statement)=located(new AST_PRINT_RULE(), (yyloc)); (yyval.print_statement)->push_back((yyvsp[0].expression)); }
#line 3780 "parser.tab.cc"
    break;


#line 3784 "parser.tab.cc"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;
  *++yylsp = yyloc;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken, &yylloc};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  yyerror_range[1] = yylloc;
  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, &yylloc);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, yylsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  ++yylsp;
  YYLLOC_DEFAULT (*yylsp, yyerror_range, 2);

  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, &yylloc);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, yylsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

#line 592 "scanner_parser/parser.yy"


void yyerror(char const *s) {
    if (shorthand::parser::hasParserGuardFailure()) {
        return;
    }
    shorthand_parser_diagnostic(shorthand::diagnostics::ParserSyntaxError, s, yylloc);
}
