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
static AST_COMPOSITE_TYPE_DECLARATION current_composite;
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

#line 107 "parser.tab.cc"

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
  YYSYMBOL_TYPE_IDENTIFIER = 22,           /* "type identifier"  */
  YYSYMBOL_AI_INFER_BUILTIN = 23,          /* "'ai_infer'"  */
  YYSYMBOL_GREENAI_REPORT_BUILTIN = 24,    /* "'greenai'"  */
  YYSYMBOL_INT_LITERAL = 25,               /* "integer literal"  */
  YYSYMBOL_FLOAT_LITERAL = 26,             /* "float literal"  */
  YYSYMBOL_READ = 27,                      /* "'read'"  */
  YYSYMBOL_PRINT = 28,                     /* "'print'"  */
  YYSYMBOL_GOTO = 29,                      /* "'goto'"  */
  YYSYMBOL_BREAK = 30,                     /* "'break'"  */
  YYSYMBOL_WHILE = 31,                     /* "'while'"  */
  YYSYMBOL_LOOP = 32,                      /* "'loop'"  */
  YYSYMBOL_ELSE = 33,                      /* "'else'"  */
  YYSYMBOL_IF = 34,                        /* "'if'"  */
  YYSYMBOL_DEF = 35,                       /* "'def'"  */
  YYSYMBOL_LOAD_TENSOR = 36,               /* "'load_tensor'"  */
  YYSYMBOL_INT = 37,                       /* "'int'"  */
  YYSYMBOL_FLOAT = 38,                     /* "'float'"  */
  YYSYMBOL_STRING = 39,                    /* "'string'"  */
  YYSYMBOL_VOID = 40,                      /* "'void'"  */
  YYSYMBOL_BOOL = 41,                      /* "'bool'"  */
  YYSYMBOL_DOUBLE = 42,                    /* "'double'"  */
  YYSYMBOL_RETURN = 43,                    /* "'return'"  */
  YYSYMBOL_CONTINUE = 44,                  /* "'continue'"  */
  YYSYMBOL_TRUE = 45,                      /* "'true'"  */
  YYSYMBOL_FALSE = 46,                     /* "'false'"  */
  YYSYMBOL_RECORD = 47,                    /* "'record'"  */
  YYSYMBOL_ENUM = 48,                      /* "'enum'"  */
  YYSYMBOL_OPTION = 49,                    /* "'option'"  */
  YYSYMBOL_RESULT = 50,                    /* "'result'"  */
  YYSYMBOL_SLICE = 51,                     /* "'slice'"  */
  YYSYMBOL_PACKAGE = 52,                   /* "'package'"  */
  YYSYMBOL_MODULE = 53,                    /* "'module'"  */
  YYSYMBOL_IMPORT = 54,                    /* "'import'"  */
  YYSYMBOL_AS = 55,                        /* "'as'"  */
  YYSYMBOL_MODEL = 56,                     /* "'model'"  */
  YYSYMBOL_FORMAT = 57,                    /* "'format'"  */
  YYSYMBOL_PATH = 58,                      /* "'path'"  */
  YYSYMBOL_TASK = 59,                      /* "'task'"  */
  YYSYMBOL_PRECISION = 60,                 /* "'precision'"  */
  YYSYMBOL_INPUT_SHAPE = 61,               /* "'input_shape'"  */
  YYSYMBOL_OUTPUT_SHAPE = 62,              /* "'output_shape'"  */
  YYSYMBOL_BACKEND_PREFERENCE = 63,        /* "'backend_preference'"  */
  YYSYMBOL_COMPACT = 64,                   /* "'compact'"  */
  YYSYMBOL_QUALITY_GUARDRAIL = 65,         /* "'quality_guardrail'"  */
  YYSYMBOL_GREENAI_CONTRACT_T = 66,        /* "'greenai_contract'"  */
  YYSYMBOL_FUNCTIONAL_UNIT = 67,           /* "'functional_unit'"  */
  YYSYMBOL_SUCCESS_CRITERIA = 68,          /* "'success_criteria'"  */
  YYSYMBOL_BOUNDARY = 69,                  /* "'boundary'"  */
  YYSYMBOL_MEASUREMENT_QUALITY = 70,       /* "'measurement_quality'"  */
  YYSYMBOL_DATA_QUALITY = 71,              /* "'data_quality'"  */
  YYSYMBOL_CARBON_FACTOR = 72,             /* "'carbon_factor'"  */
  YYSYMBOL_ENERGY_BUDGET_J = 73,           /* "'energy_budget_j'"  */
  YYSYMBOL_CARBON_BUDGET_GCO2E = 74,       /* "'carbon_budget_gco2e'"  */
  YYSYMBOL_EVIDENCE_RETENTION = 75,        /* "'evidence_retention'"  */
  YYSYMBOL_CLAIMS_MODE = 76,               /* "'claims_mode'"  */
  YYSYMBOL_EVIDENCE_ONLY = 77,             /* "'evidence_only'"  */
  YYSYMBOL_GREENAI_MEASURE = 78,           /* "'greenai_measure'"  */
  YYSYMBOL_INFER = 79,                     /* "'infer'"  */
  YYSYMBOL_TENSOR = 80,                    /* "'tensor'"  */
  YYSYMBOL_CERTIFICATION_PROFILE = 81,     /* "'certification_profile'"  */
  YYSYMBOL_CERTIFICATION = 82,             /* "'certification'"  */
  YYSYMBOL_WORKLOAD = 83,                  /* "'workload'"  */
  YYSYMBOL_MEASUREMENT_PLAN = 84,          /* "'measurement_plan'"  */
  YYSYMBOL_AI_LIFECYCLE = 85,              /* "'ai_lifecycle'"  */
  YYSYMBOL_RAG_PIPELINE = 86,              /* "'rag_pipeline'"  */
  YYSYMBOL_TOKEN_BUDGET = 87,              /* "'token_budget'"  */
  YYSYMBOL_MODEL_ROUTING = 88,             /* "'model_routing'"  */
  YYSYMBOL_GUARDRAILS = 89,                /* "'guardrails'"  */
  YYSYMBOL_INT8 = 90,                      /* "'int8'"  */
  YYSYMBOL_UINT8 = 91,                     /* "'uint8'"  */
  YYSYMBOL_INT32 = 92,                     /* "'int32'"  */
  YYSYMBOL_INT64 = 93,                     /* "'int64'"  */
  YYSYMBOL_FP16 = 94,                      /* "'fp16'"  */
  YYSYMBOL_FP32 = 95,                      /* "'fp32'"  */
  YYSYMBOL_BF16 = 96,                      /* "'bf16'"  */
  YYSYMBOL_INT4 = 97,                      /* "'int4'"  */
  YYSYMBOL_FP64 = 98,                      /* "'fp64'"  */
  YYSYMBOL_ONNX = 99,                      /* "'onnx'"  */
  YYSYMBOL_ENGINE = 100,                   /* "'engine'"  */
  YYSYMBOL_TORCHSCRIPT = 101,              /* "'torchscript'"  */
  YYSYMBOL_OPENVINO_IR = 102,              /* "'openvino_ir'"  */
  YYSYMBOL_GGUF = 103,                     /* "'gguf'"  */
  YYSYMBOL_TENSORRT = 104,                 /* "'tensorrt'"  */
  YYSYMBOL_ONNXRUNTIME_TENSORRT = 105,     /* "'onnxruntime_tensorrt'"  */
  YYSYMBOL_ONNXRUNTIME_CUDA = 106,         /* "'onnxruntime_cuda'"  */
  YYSYMBOL_ONNXRUNTIME_CPU = 107,          /* "'onnxruntime_cpu'"  */
  YYSYMBOL_OPENVINO = 108,                 /* "'openvino'"  */
  YYSYMBOL_LIBTORCH = 109,                 /* "'libtorch'"  */
  YYSYMBOL_LLAMACPP = 110,                 /* "'llamacpp'"  */
  YYSYMBOL_FALLBACK = 111,                 /* "'fallback'"  */
  YYSYMBOL_MQ1 = 112,                      /* "'MQ1'"  */
  YYSYMBOL_MQ2 = 113,                      /* "'MQ2'"  */
  YYSYMBOL_MQ3 = 114,                      /* "'MQ3'"  */
  YYSYMBOL_MQ4 = 115,                      /* "'MQ4'"  */
  YYSYMBOL_DQ1 = 116,                      /* "'DQ1'"  */
  YYSYMBOL_DQ2 = 117,                      /* "'DQ2'"  */
  YYSYMBOL_DQ3 = 118,                      /* "'DQ3'"  */
  YYSYMBOL_DQ4 = 119,                      /* "'DQ4'"  */
  YYSYMBOL_LOCATION = 120,                 /* "'location'"  */
  YYSYMBOL_CI_CD = 121,                    /* "'ci_cd'"  */
  YYSYMBOL_THIRDPARTY = 122,               /* "'thirdparty'"  */
  YYSYMBOL_ACCELERATOR = 123,              /* "'accelerator'"  */
  YYSYMBOL_COMPUTE = 124,                  /* "'compute'"  */
  YYSYMBOL_STORAGE = 125,                  /* "'storage'"  */
  YYSYMBOL_NETWORK = 126,                  /* "'network'"  */
  YYSYMBOL_127_ = 127,                     /* ';'  */
  YYSYMBOL_128_ = 128,                     /* '.'  */
  YYSYMBOL_129_ = 129,                     /* '('  */
  YYSYMBOL_130_ = 130,                     /* ')'  */
  YYSYMBOL_131_ = 131,                     /* '{'  */
  YYSYMBOL_132_ = 132,                     /* '}'  */
  YYSYMBOL_133_ = 133,                     /* ','  */
  YYSYMBOL_134_ = 134,                     /* '['  */
  YYSYMBOL_135_ = 135,                     /* ']'  */
  YYSYMBOL_136_ = 136,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 137,                 /* $accept  */
  YYSYMBOL_PROGRAMME_RULE = 138,           /* PROGRAMME_RULE  */
  YYSYMBOL_MODULE_PREAMBLE_RULE = 139,     /* MODULE_PREAMBLE_RULE  */
  YYSYMBOL_PACKAGE_DECLARATION = 140,      /* PACKAGE_DECLARATION  */
  YYSYMBOL_MODULE_DECLARATION = 141,       /* MODULE_DECLARATION  */
  YYSYMBOL_IMPORT_DECLARATION = 142,       /* IMPORT_DECLARATION  */
  YYSYMBOL_IDENT_TOKEN = 143,              /* IDENT_TOKEN  */
  YYSYMBOL_MODULE_PATH = 144,              /* MODULE_PATH  */
  YYSYMBOL_IMPORT_ALIAS_OPT = 145,         /* IMPORT_ALIAS_OPT  */
  YYSYMBOL_FUNCTION_LIST_RULE = 146,       /* FUNCTION_LIST_RULE  */
  YYSYMBOL_FUNCTION_RULE = 147,            /* FUNCTION_RULE  */
  YYSYMBOL_FUNCTION_PARAMETER_LIST_RULE = 148, /* FUNCTION_PARAMETER_LIST_RULE  */
  YYSYMBOL_DECLARATION_STATEMENT_LIST_RULE = 149, /* DECLARATION_STATEMENT_LIST_RULE  */
  YYSYMBOL_ShortType = 150,                /* ShortType  */
  YYSYMBOL_COMPOSITE_TYPE_DECLARATION = 151, /* COMPOSITE_TYPE_DECLARATION  */
  YYSYMBOL_152_1 = 152,                    /* $@1  */
  YYSYMBOL_153_2 = 153,                    /* $@2  */
  YYSYMBOL_RECORD_FIELD_LIST = 154,        /* RECORD_FIELD_LIST  */
  YYSYMBOL_RECORD_FIELD = 155,             /* RECORD_FIELD  */
  YYSYMBOL_ENUM_VARIANT_LIST = 156,        /* ENUM_VARIANT_LIST  */
  YYSYMBOL_ENUM_VARIANT = 157,             /* ENUM_VARIANT  */
  YYSYMBOL_DECLARATION_STATEMENT_RULE = 158, /* DECLARATION_STATEMENT_RULE  */
  YYSYMBOL_DECLARATION_VARIABLE_LIST_RULE = 159, /* DECLARATION_VARIABLE_LIST_RULE  */
  YYSYMBOL_LOGIC_BLOCK = 160,              /* LOGIC_BLOCK  */
  YYSYMBOL_TOP_LEVEL_STATEMENT_LIST_RULE = 161, /* TOP_LEVEL_STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_BLOCK_RULE = 162,     /* STATEMENT_BLOCK_RULE  */
  YYSYMBOL_STATEMENT_LIST_RULE = 163,      /* STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_RULE = 164,           /* STATEMENT_RULE  */
  YYSYMBOL_EXECUTABLE_STATEMENT_RULE = 165, /* EXECUTABLE_STATEMENT_RULE  */
  YYSYMBOL_RETURN_STATEMENT = 166,         /* RETURN_STATEMENT  */
  YYSYMBOL_INFER_STATEMENT = 167,          /* INFER_STATEMENT  */
  YYSYMBOL_INFER_TENSOR_LIST = 168,        /* INFER_TENSOR_LIST  */
  YYSYMBOL_INFER_MULTI_TENSOR_LIST = 169,  /* INFER_MULTI_TENSOR_LIST  */
  YYSYMBOL_INFER_OUTPUT_LIST = 170,        /* INFER_OUTPUT_LIST  */
  YYSYMBOL_LOAD_TENSOR_STATEMENT = 171,    /* LOAD_TENSOR_STATEMENT  */
  YYSYMBOL_TENSOR_DECLARATION = 172,       /* TENSOR_DECLARATION  */
  YYSYMBOL_TENSOR_INITIALIZER = 173,       /* TENSOR_INITIALIZER  */
  YYSYMBOL_TENSOR_VALUES = 174,            /* TENSOR_VALUES  */
  YYSYMBOL_TENSOR_NUMBER = 175,            /* TENSOR_NUMBER  */
  YYSYMBOL_MODEL_DECLARATION = 176,        /* MODEL_DECLARATION  */
  YYSYMBOL_177_3 = 177,                    /* $@3  */
  YYSYMBOL_MODEL_FIELD_LIST = 178,         /* MODEL_FIELD_LIST  */
  YYSYMBOL_MODEL_FIELD = 179,              /* MODEL_FIELD  */
  YYSYMBOL_BACKEND_LIST = 180,             /* BACKEND_LIST  */
  YYSYMBOL_GREENAI_CONTRACT = 181,         /* GREENAI_CONTRACT  */
  YYSYMBOL_182_4 = 182,                    /* $@4  */
  YYSYMBOL_CONTRACT_FIELD_LIST = 183,      /* CONTRACT_FIELD_LIST  */
  YYSYMBOL_CONTRACT_FIELD = 184,           /* CONTRACT_FIELD  */
  YYSYMBOL_BOUNDARY_LIST = 185,            /* BOUNDARY_LIST  */
  YYSYMBOL_GREENAI_MEASUREMENT = 186,      /* GREENAI_MEASUREMENT  */
  YYSYMBOL_187_5 = 187,                    /* $@5  */
  YYSYMBOL_MEASURE_FIELD_LIST = 188,       /* MEASURE_FIELD_LIST  */
  YYSYMBOL_MEASURE_FIELD = 189,            /* MEASURE_FIELD  */
  YYSYMBOL_C3ECO_DECLARATION = 190,        /* C3ECO_DECLARATION  */
  YYSYMBOL_191_6 = 191,                    /* $@6  */
  YYSYMBOL_192_7 = 192,                    /* $@7  */
  YYSYMBOL_193_8 = 193,                    /* $@8  */
  YYSYMBOL_194_9 = 194,                    /* $@9  */
  YYSYMBOL_195_10 = 195,                   /* $@10  */
  YYSYMBOL_196_11 = 196,                   /* $@11  */
  YYSYMBOL_197_12 = 197,                   /* $@12  */
  YYSYMBOL_198_13 = 198,                   /* $@13  */
  YYSYMBOL_199_14 = 199,                   /* $@14  */
  YYSYMBOL_200_15 = 200,                   /* $@15  */
  YYSYMBOL_201_16 = 201,                   /* $@16  */
  YYSYMBOL_C3ECO_FIELD_LIST = 202,         /* C3ECO_FIELD_LIST  */
  YYSYMBOL_C3ECO_FIELD = 203,              /* C3ECO_FIELD  */
  YYSYMBOL_C3ECO_FIELD_NAME = 204,         /* C3ECO_FIELD_NAME  */
  YYSYMBOL_C3ECO_IDENTIFIER_VALUE = 205,   /* C3ECO_IDENTIFIER_VALUE  */
  YYSYMBOL_FORMAT_NAME = 206,              /* FORMAT_NAME  */
  YYSYMBOL_PRECISION_NAME = 207,           /* PRECISION_NAME  */
  YYSYMBOL_BACKEND_NAME = 208,             /* BACKEND_NAME  */
  YYSYMBOL_MQ_NAME = 209,                  /* MQ_NAME  */
  YYSYMBOL_DQ_NAME = 210,                  /* DQ_NAME  */
  YYSYMBOL_BOUNDARY_NAME = 211,            /* BOUNDARY_NAME  */
  YYSYMBOL_AI_INFER_RULE = 212,            /* AI_INFER_RULE  */
  YYSYMBOL_GREENAI_REPORT_RULE = 213,      /* GREENAI_REPORT_RULE  */
  YYSYMBOL_EXPRESSION_RULE = 214,          /* EXPRESSION_RULE  */
  YYSYMBOL_EXPRESSION_LIST_OPT = 215,      /* EXPRESSION_LIST_OPT  */
  YYSYMBOL_EXPRESSION_LIST_RULE = 216,     /* EXPRESSION_LIST_RULE  */
  YYSYMBOL_VARIABLE_RULE = 217,            /* VARIABLE_RULE  */
  YYSYMBOL_READ_VARIABLE_LIST_RULE = 218,  /* READ_VARIABLE_LIST_RULE  */
  YYSYMBOL_PRINT_VARIABLE_LIST_RULE = 219  /* PRINT_VARIABLE_LIST_RULE  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;



/* Unqualified %code blocks.  */
#line 40 "scanner_parser/parser.yy"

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

static std::vector<std::vector<std::pair<AST_EXPRESSION_RULE *, YYLTYPE>>> &
shorthand_pending_int32_min_stack() {
    static std::vector<std::vector<std::pair<AST_EXPRESSION_RULE *, YYLTYPE>>> stack(1);
    return stack;
}

static std::vector<std::pair<AST_EXPRESSION_RULE *, YYLTYPE>> &
shorthand_pending_int32_min_literals() {
    auto &stack = shorthand_pending_int32_min_stack();
    if (stack.empty()) stack.emplace_back();
    return stack.back();
}

static bool shorthand_reject_int32_overflow(const AST_INTEGER_TOKEN &token, const YYLTYPE &loc) {
    if (!token.exceeds_int32_max && !token.overflows_int32) return false;
    const char *path = shorthand_source_path == nullptr ? "<input>" : shorthand_source_path;
    fprintf(stderr, "----------------ERROR----------------\n");
    fprintf(stderr,
            "%s:%d:%d: error: [%s] %s [range %d:%d-%d:%d]\n",
            path,
            loc.first_line,
            loc.first_column,
            shorthand::diagnostics::ScannerNumericLiteralOverflow,
            "integer literal out of 32-bit signed range",
            loc.first_line,
            loc.first_column,
            loc.last_line,
            loc.last_column);
    return true;
}

shorthand::parser::ParseSession::ParseSession()
    : checkpoint_(shorthand_parser_allocation_registry().size()),
      scanner_checkpoint_(shorthand::parser::liveScannerStringCount()),
      previous_program_(main_program), previous_preamble_(main_module_preamble) {
    shorthand_pending_int32_min_stack().emplace_back();
    main_program = nullptr;
    main_module_preamble = nullptr;
}

shorthand::parser::ParseSession::~ParseSession() {
    if (shorthand_pending_int32_min_stack().size() > 1) {
        shorthand_pending_int32_min_stack().pop_back();
    } else if (!shorthand_pending_int32_min_stack().empty()) {
        shorthand_pending_int32_min_stack().back().clear();
    }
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

#line 551 "parser.tab.cc"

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
#define YYLAST   1092

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  137
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  83
/* YYNRULES -- Number of rules.  */
#define YYNRULES  276
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  591

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   375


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
     129,   130,    16,    14,   133,    15,   128,    17,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   136,   127,
       2,    13,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   134,     2,   135,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   131,     2,   132,     2,     2,     2,     2,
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
     111,   112,   113,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   294,   294,   319,   320,   321,   322,   324,   340,   356,
     378,   379,   382,   383,   384,   385,   388,   389,   392,   393,
     395,   397,   401,   402,   405,   406,   408,   408,   408,   408,
     408,   408,   411,   411,   413,   413,   415,   417,   419,   423,
     424,   427,   430,   431,   434,   437,   438,   439,   442,   443,
     444,   445,   446,   455,   457,   458,   459,   461,   462,   465,
     466,   469,   470,   471,   472,   473,   474,   475,   476,   477,
     478,   479,   480,   481,   482,   483,   484,   485,   486,   487,
     488,   489,   490,   491,   492,   493,   494,   495,   498,   499,
     502,   503,   504,   505,   506,   507,   509,   510,   512,   513,
     515,   516,   519,   520,   521,   522,   524,   544,   564,   565,
     566,   567,   568,   572,   573,   574,   575,   576,   577,   579,
     579,   580,   580,   581,   581,   581,   581,   581,   581,   581,
     581,   581,   581,   582,   582,   584,   584,   585,   585,   586,
     586,   586,   586,   586,   586,   586,   586,   586,   586,   586,
     587,   587,   589,   589,   590,   590,   591,   591,   591,   594,
     594,   595,   595,   596,   596,   597,   597,   598,   598,   599,
     599,   600,   600,   601,   601,   602,   602,   603,   603,   604,
     604,   605,   605,   607,   608,   609,   610,   611,   612,   614,
     615,   616,   617,   618,   619,   622,   623,   624,   625,   626,
     627,   628,   630,   630,   630,   630,   630,   631,   631,   631,
     631,   631,   631,   631,   631,   631,   631,   631,   632,   632,
     632,   632,   632,   632,   632,   632,   633,   633,   633,   633,
     634,   634,   634,   634,   635,   635,   635,   635,   635,   635,
     637,   646,   656,   657,   658,   659,   660,   661,   662,   663,
     664,   665,   666,   667,   668,   669,   685,   686,   687,   688,
     689,   700,   701,   702,   703,   706,   707,   710,   711,   714,
     715,   716,   717,   720,   721,   724,   725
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
  "identifier", "type identifier", "'ai_infer'", "'greenai'",
  "integer literal", "float literal", "'read'", "'print'", "'goto'",
  "'break'", "'while'", "'loop'", "'else'", "'if'", "'def'",
  "'load_tensor'", "'int'", "'float'", "'string'", "'void'", "'bool'",
  "'double'", "'return'", "'continue'", "'true'", "'false'", "'record'",
  "'enum'", "'option'", "'result'", "'slice'", "'package'", "'module'",
  "'import'", "'as'", "'model'", "'format'", "'path'", "'task'",
  "'precision'", "'input_shape'", "'output_shape'", "'backend_preference'",
  "'compact'", "'quality_guardrail'", "'greenai_contract'",
  "'functional_unit'", "'success_criteria'", "'boundary'",
  "'measurement_quality'", "'data_quality'", "'carbon_factor'",
  "'energy_budget_j'", "'carbon_budget_gco2e'", "'evidence_retention'",
  "'claims_mode'", "'evidence_only'", "'greenai_measure'", "'infer'",
  "'tensor'", "'certification_profile'", "'certification'", "'workload'",
  "'measurement_plan'", "'ai_lifecycle'", "'rag_pipeline'",
  "'token_budget'", "'model_routing'", "'guardrails'", "'int8'", "'uint8'",
  "'int32'", "'int64'", "'fp16'", "'fp32'", "'bf16'", "'int4'", "'fp64'",
  "'onnx'", "'engine'", "'torchscript'", "'openvino_ir'", "'gguf'",
  "'tensorrt'", "'onnxruntime_tensorrt'", "'onnxruntime_cuda'",
  "'onnxruntime_cpu'", "'openvino'", "'libtorch'", "'llamacpp'",
  "'fallback'", "'MQ1'", "'MQ2'", "'MQ3'", "'MQ4'", "'DQ1'", "'DQ2'",
  "'DQ3'", "'DQ4'", "'location'", "'ci_cd'", "'thirdparty'",
  "'accelerator'", "'compute'", "'storage'", "'network'", "';'", "'.'",
  "'('", "')'", "'{'", "'}'", "','", "'['", "']'", "':'", "$accept",
  "PROGRAMME_RULE", "MODULE_PREAMBLE_RULE", "PACKAGE_DECLARATION",
  "MODULE_DECLARATION", "IMPORT_DECLARATION", "IDENT_TOKEN", "MODULE_PATH",
  "IMPORT_ALIAS_OPT", "FUNCTION_LIST_RULE", "FUNCTION_RULE",
  "FUNCTION_PARAMETER_LIST_RULE", "DECLARATION_STATEMENT_LIST_RULE",
  "ShortType", "COMPOSITE_TYPE_DECLARATION", "$@1", "$@2",
  "RECORD_FIELD_LIST", "RECORD_FIELD", "ENUM_VARIANT_LIST", "ENUM_VARIANT",
  "DECLARATION_STATEMENT_RULE", "DECLARATION_VARIABLE_LIST_RULE",
  "LOGIC_BLOCK", "TOP_LEVEL_STATEMENT_LIST_RULE", "STATEMENT_BLOCK_RULE",
  "STATEMENT_LIST_RULE", "STATEMENT_RULE", "EXECUTABLE_STATEMENT_RULE",
  "RETURN_STATEMENT", "INFER_STATEMENT", "INFER_TENSOR_LIST",
  "INFER_MULTI_TENSOR_LIST", "INFER_OUTPUT_LIST", "LOAD_TENSOR_STATEMENT",
  "TENSOR_DECLARATION", "TENSOR_INITIALIZER", "TENSOR_VALUES",
  "TENSOR_NUMBER", "MODEL_DECLARATION", "$@3", "MODEL_FIELD_LIST",
  "MODEL_FIELD", "BACKEND_LIST", "GREENAI_CONTRACT", "$@4",
  "CONTRACT_FIELD_LIST", "CONTRACT_FIELD", "BOUNDARY_LIST",
  "GREENAI_MEASUREMENT", "$@5", "MEASURE_FIELD_LIST", "MEASURE_FIELD",
  "C3ECO_DECLARATION", "$@6", "$@7", "$@8", "$@9", "$@10", "$@11", "$@12",
  "$@13", "$@14", "$@15", "$@16", "C3ECO_FIELD_LIST", "C3ECO_FIELD",
  "C3ECO_FIELD_NAME", "C3ECO_IDENTIFIER_VALUE", "FORMAT_NAME",
  "PRECISION_NAME", "BACKEND_NAME", "MQ_NAME", "DQ_NAME", "BOUNDARY_NAME",
  "AI_INFER_RULE", "GREENAI_REPORT_RULE", "EXPRESSION_RULE",
  "EXPRESSION_LIST_OPT", "EXPRESSION_LIST_RULE", "VARIABLE_RULE",
  "READ_VARIABLE_LIST_RULE", "PRINT_VARIABLE_LIST_RULE", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-393)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -393,     6,   976,  -393,    -7,  -393,  -393,  -393,  -393,  -393,
    -393,     8,    16,    40,    47,    60,    29,    29,    29,  -393,
    -393,  -393,   859,    -7,  -393,   -39,     2,   -14,    36,    52,
     195,   224,   274,  -393,  -393,   -30,   118,   -46,   682,   178,
     -14,  -393,   273,   302,  -393,  -393,   626,   626,   626,  -393,
     206,  -393,   361,   286,   454,  -393,    87,   285,   311,  -393,
    -393,   411,   454,   239,   323,   454,   454,   568,   -16,   457,
     338,  -393,  -393,   446,   447,   449,   452,   455,   463,   294,
     464,   474,   476,   477,   480,   485,   486,   488,   489,  -393,
     454,   606,   385,  -393,   758,  -393,  -393,  -393,  -393,  -393,
    -393,  -393,  -393,  -393,  -393,   397,   399,   354,   532,  -393,
     416,   412,  -393,  -393,   543,   421,   546,  -393,  -393,  -393,
    -393,   -94,  -393,  -393,   536,   454,   454,  -393,   538,   544,
    -111,  -393,    28,  1047,    33,   -15,   529,  -393,   100,   553,
     100,   549,   564,   434,   566,  -393,   369,  -393,   458,   460,
     461,   482,   487,   459,   914,   914,   492,   506,   508,   510,
     530,   539,   540,   545,   550,   303,   484,   493,  -393,  -393,
    -393,  -393,  -393,  -393,   454,   454,   454,   454,   454,   454,
     454,   454,   454,   454,   454,   454,   454,  -393,   454,  -393,
     592,    25,     5,  -393,   626,  -393,    18,  1047,   548,   526,
      38,   541,   563,   648,  -393,   411,  -393,   454,   454,  -393,
     454,  -393,   454,   644,   551,   554,   454,   565,  -393,  -393,
    -393,  -393,  -393,  -393,   661,  -393,  -393,  -393,  -393,  -393,
    -393,  -393,  -393,  -393,  -393,  -393,   681,   684,  -393,  -393,
    -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,
    -393,  1061,  1074,   975,   975,   254,   254,   254,   254,   339,
     339,  -393,  -393,  -393,   384,   578,  -393,   694,  -393,   602,
    -393,  -393,   720,   454,   454,  -393,   454,  -393,   711,   454,
     600,  -393,  1047,   401,   420,   233,   601,   859,   859,    85,
     454,  -393,  -393,  -393,  -393,  -393,  -123,    80,   723,   723,
    -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,
    -393,   612,  -393,  -393,   610,    69,  1047,   608,   248,  -393,
    -393,   454,  -393,   614,   859,   616,  -393,   454,   171,   429,
     528,   483,   547,     3,   162,   721,   410,   736,   624,   632,
     645,   678,   754,   784,   794,   807,   848,   856,   862,   871,
    -393,  -393,  -393,   757,   454,   191,   601,   601,   438,   647,
     454,   653,   760,   771,   914,   773,   775,   353,   351,   776,
     669,  -393,   777,   779,   780,   598,    30,    75,   687,   783,
     787,   797,   741,   693,  -393,  -393,  -393,  -393,  -393,  -393,
    -393,  -393,   695,  -393,  -393,   924,   703,   138,   810,   705,
    -393,     9,    11,  -393,    12,    12,  -393,    13,  -393,  -393,
     706,   707,   708,   725,   727,   728,   730,   731,   733,   718,
     270,   454,  -393,  -393,  -393,  -393,  -393,   321,  -393,  -393,
    -393,  -393,  -393,   735,   737,   740,   744,   746,   748,  -393,
    -393,  -393,  -393,  -393,  -393,  -393,  -393,    57,  -393,   753,
     755,   839,  -393,   857,   761,   763,  -393,  -393,  -393,  -393,
    -393,  -393,    97,  -393,  -393,  -393,  -393,  -393,   764,  -393,
    -393,  -393,  -393,   767,   877,   785,   792,   795,   803,  -393,
    -393,   805,  -393,   806,   808,   814,   815,  -393,  -393,  -393,
     819,  -393,  -393,  -393,  -393,   820,   821,   824,  -393,   826,
     882,   827,   882,  -393,   882,   829,   830,   308,  -393,  -393,
    -393,  -393,  -393,   288,  -393,  -393,  -393,  -393,  -393,  -393,
    -393,  -393,  -393,  -393,  -393,   454,   100,   831,  -393,  -393,
    -393,  -393,  -393,  -393,  -393,   353,  -393,  -393,   879,   886,
    -393,  -393,  -393,   598,  -393,  -393,   833,  -393,  -393,  -393,
    -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,
    -393,  -393,    84,  -393,    96,   169,  -393,  -393,  -393,  -393,
     124,  -393,   336,  -393,  -393,  -393,   834,   835,  -393,  -393,
     836,   893,   837,  -393,  -393,  -393,  -393,  -393,  -393,  -393,
    -393
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       3,     0,     0,     1,    52,    26,    27,    29,    30,    31,
      28,     0,     0,     0,     0,     0,     0,     0,     0,     4,
       5,     6,    19,    52,    47,     0,    50,    46,     0,     0,
       0,     0,     0,    12,    13,     0,     0,    16,     0,     0,
      45,    25,     0,     0,    32,    34,     0,     0,     0,     7,
       0,     8,     0,     0,     0,   262,   269,     0,     0,   260,
     261,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   263,   264,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    87,
       0,     0,     0,     2,    53,    72,    55,    68,    66,    67,
      62,    61,    63,    64,    65,     0,     0,     0,   259,    24,
       0,    48,    40,    43,     0,     0,     0,    14,    15,    17,
       9,   269,   255,   259,     0,   266,     0,    86,     0,     0,
     269,   274,     0,   276,     0,     0,     0,    82,     0,   259,
       0,     0,     0,     0,     0,    89,     0,    69,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    58,    59,
      18,    54,    85,    84,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    70,     0,    51,
       0,     0,     0,    36,     0,    38,   271,   268,     0,   265,
       0,     0,     0,     0,    81,     0,    83,     0,     0,    78,
       0,    77,     0,    73,     0,     0,     0,     0,    88,   119,
     135,   163,   167,   152,     0,   217,   212,   207,   208,   210,
     211,   213,   214,   215,   209,   216,     0,     0,   159,   161,
     165,   169,   171,   173,   175,   177,   179,   256,    60,    56,
      57,   253,   254,   251,   252,   247,   248,   249,   250,   242,
     243,   244,   245,   246,     0,     0,    33,     0,    39,     0,
      35,    42,     0,   266,     0,   257,     0,   270,     0,     0,
     271,   273,   275,     0,     0,     0,     0,    23,    23,     0,
       0,   122,   138,   182,   182,   155,     0,     0,   108,   108,
     182,   182,   182,   182,   182,   182,   182,   182,   182,    71,
      49,     0,    44,    37,     0,     0,   267,     0,     0,    79,
      80,     0,    74,     0,    22,     0,   104,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      41,   258,   272,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   121,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   137,    10,    11,   192,   193,   194,
     190,   191,     0,   189,   181,     0,     0,     0,     0,     0,
     154,     0,     0,    98,     0,     0,    99,     0,   106,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    75,    21,    20,   105,   102,     0,   202,   203,
     204,   205,   206,     0,     0,     0,     0,     0,     0,   218,
     219,   220,   221,   222,   223,   224,   225,     0,   134,     0,
       0,     0,   120,     0,     0,     0,   238,   239,   235,   234,
     236,   237,     0,   151,   226,   227,   228,   229,     0,   230,
     231,   232,   233,     0,     0,     0,     0,     0,     0,   136,
     164,     0,   195,     0,     0,     0,     0,   200,   201,   199,
       0,   197,   198,   196,   168,     0,     0,     0,   153,     0,
       0,     0,     0,   100,     0,     0,     0,     0,   113,   114,
     117,   118,   110,     0,   111,   160,   162,   166,   170,   172,
     174,   176,   178,   180,   240,     0,     0,     0,   123,   124,
     125,   126,   127,   128,   129,     0,   130,   131,     0,     0,
     139,   140,   141,     0,   142,   143,     0,   145,   146,   148,
     149,   183,   185,   186,   187,   188,   184,   157,   156,   158,
      93,    96,     0,    90,     0,     0,    95,    92,   115,   116,
       0,   109,     0,    76,   103,   133,     0,     0,   150,   144,
       0,     0,     0,   101,   112,   241,   132,   147,    94,    97,
      91
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -393,  -393,  -393,  -393,  -393,  -393,  -393,   331,  -393,  -393,
    -393,   636,   935,   -26,  -393,  -393,  -393,  -393,  -393,  -393,
    -393,   -21,   942,  -393,  -393,  -122,  -393,   799,   -25,  -393,
    -393,   -63,  -393,   567,  -393,  -393,   672,  -393,   398,  -393,
    -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,
    -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,  -393,
    -393,  -393,  -393,  -393,  -393,   -11,  -393,  -393,  -393,  -393,
    -153,   439,   580,   581,  -392,  -393,  -393,   -54,   704,  -393,
     -34,  -393,  -393
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    19,    20,    21,   393,    35,    53,    38,
      92,   323,   324,    23,    24,   112,   113,   191,   268,   192,
     271,    25,    27,    93,    94,    95,   167,   168,   169,    97,
      98,   562,   297,   505,    99,   100,   339,   513,   514,   101,
     291,   329,   371,   447,   102,   292,   330,   384,   462,   103,
     295,   333,   400,   104,   300,   301,   293,   302,   294,   303,
     304,   305,   306,   307,   308,   331,   394,   395,   490,   433,
     236,   448,   468,   473,   463,   105,   106,   107,   198,   199,
     123,   132,   134
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
     122,    39,   237,   493,   108,   143,     3,   334,   133,    52,
     335,   138,   140,    96,    26,   146,   211,   203,   213,   208,
     114,   115,   116,   126,   397,   398,   269,   131,   507,    28,
     499,   139,   501,   503,   124,   125,   165,    29,   508,   509,
     126,   142,   174,   175,   176,   177,   178,   179,   180,   181,
      33,    34,   182,   183,   184,   185,   186,   108,   510,   511,
     108,    30,     5,     6,     7,     8,     9,    10,    31,   171,
     166,   197,   200,   174,   175,   176,   177,   178,   179,   180,
     181,    32,    50,   182,   183,   184,   185,   186,    41,   174,
     175,   176,   177,   178,   179,   180,   181,    49,    50,   182,
     183,   184,   185,   186,   174,   175,   176,   177,   178,   179,
     180,   181,   209,   144,   182,   183,   184,   185,   186,    43,
     251,   252,   253,   254,   255,   256,   257,   258,   259,   260,
     261,   262,   263,   108,   264,   399,    42,   270,   500,   507,
     502,   504,   464,   465,   466,   467,   166,   273,   512,   508,
     509,   578,   274,   282,   283,   204,   284,   266,   285,   495,
     206,   205,   289,   496,   322,   267,   207,    44,   272,   510,
     511,   281,   401,   277,   402,   174,   175,   176,   177,   178,
     179,   180,   181,    45,   534,   182,   183,   184,   185,   186,
     535,   469,   470,   471,   472,   174,   175,   176,   177,   178,
     179,   180,   181,    46,   352,   182,   183,   184,   185,   186,
     336,   436,   326,   337,   580,   124,   125,   581,   327,   197,
     315,   126,   316,   127,   542,   318,   582,   117,   118,   581,
     543,    91,    47,   422,   423,   424,   328,   174,   175,   176,
     177,   178,   179,   180,   181,    51,    50,   182,   183,   184,
     185,   186,   174,   175,   176,   177,   178,   179,   180,   181,
     135,   136,   182,   183,   184,   185,   186,   355,   182,   183,
     184,   185,   186,   358,   174,   175,   176,   177,   178,   179,
     180,   181,    48,   332,   182,   183,   184,   185,   186,   341,
     342,   343,   344,   345,   346,   347,   348,   349,   110,   583,
     420,   359,   581,    39,   360,   109,   427,   174,   175,   176,
     177,   178,   179,   180,   181,   154,   155,   182,   183,   184,
     185,   186,    91,   111,   421,   174,   175,   176,   177,   178,
     179,   180,   181,   568,   569,   182,   183,   184,   185,   186,
     174,   175,   176,   177,   178,   179,   180,   181,    36,    37,
     182,   183,   184,   185,   186,   184,   185,   186,   174,   175,
     176,   177,   178,   179,   180,   181,   321,   526,   182,   183,
     184,   185,   186,   174,   175,   176,   177,   178,   179,   180,
     181,   354,   119,   182,   183,   184,   185,   186,   174,   175,
     176,   177,   178,   179,   180,   181,   449,   450,   182,   183,
     184,   185,   186,   525,   573,   174,   175,   176,   177,   178,
     179,   180,   181,   120,   128,   182,   183,   184,   185,   186,
     404,   570,   405,   571,   174,   175,   176,   177,   178,   179,
     180,   181,   130,   247,   182,   183,   184,   185,   186,   564,
     129,   565,   174,   175,   176,   177,   178,   179,   180,   181,
     137,   527,   182,   183,   184,   185,   186,   439,   440,   441,
     442,   443,   444,   445,   446,   147,   585,   148,   149,    54,
     150,   572,    54,   151,    55,   121,   152,    55,   121,    59,
      60,   187,    59,    60,   153,   156,   361,   362,   363,   364,
     365,   366,   367,   368,   369,   157,   218,   158,   159,    71,
      72,   160,    71,    72,   385,   386,   161,   162,    54,   163,
     164,   309,   170,    55,    56,     4,    57,    58,    59,    60,
      61,    62,    63,    64,   172,    65,   173,    66,   319,    68,
       5,     6,     7,     8,     9,    10,    69,    70,    71,    72,
      11,    12,    13,    14,    15,   188,   190,   320,   387,    73,
     388,   189,   389,   193,   194,   390,   195,   196,   201,    74,
      75,   370,    76,   210,   202,   425,   212,   216,   385,   386,
     214,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,    88,    90,   145,   215,    90,   217,   224,   219,
     141,   220,   221,   372,   391,   373,   374,   375,   376,   377,
     378,   379,   380,   381,   382,     5,     6,     7,     8,     9,
      10,   248,   387,   222,   388,   392,   389,   265,   223,   390,
      89,    54,    90,   238,    91,   249,    55,    56,     4,    57,
      58,    59,    60,    61,    62,    63,    64,   239,    65,   240,
      66,   241,    68,     5,     6,     7,     8,     9,    10,    69,
      70,    71,    72,    11,    12,    13,    14,    15,   391,   276,
     383,   242,    73,     5,     6,     7,     8,     9,    10,   280,
     243,   244,    74,    75,   278,    76,   245,   286,   275,   396,
     287,   246,   296,   288,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,    88,   279,    54,   290,   385,
     386,   298,    55,    56,   299,    57,    58,    59,    60,    61,
      62,    63,    64,   310,    65,   311,    66,    67,    68,   456,
     457,   458,   459,   460,   461,    69,    70,    71,    72,   312,
     313,   317,    91,    89,   274,    90,   338,    91,    73,   350,
     351,   353,   403,   387,   356,   388,   357,   389,    74,    75,
     390,    76,   428,   429,   430,   431,   432,   406,   407,   408,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,    88,   409,    54,   426,   385,   386,   419,    55,    56,
     434,    57,    58,    59,    60,    61,    62,    63,    64,   391,
      65,   435,    66,   437,    68,   438,   452,   451,   453,   454,
     455,    69,    70,    71,    72,   385,   386,   474,   475,    89,
     410,    90,   476,    91,    73,   385,   386,   477,   478,   387,
     479,   388,   480,   389,    74,    75,   390,    76,   385,   386,
     494,   497,   498,   515,   516,   517,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,    88,   524,   387,
     538,   388,   518,   389,   519,   520,   390,   521,   522,   387,
     523,   388,   528,   389,   529,   391,   390,   530,   539,   385,
     386,   531,   387,   532,   388,   533,   389,   385,   386,   390,
     536,     4,   537,   385,   386,    89,   411,    90,   540,    91,
     541,   544,   385,   386,   545,   391,     5,     6,     7,     8,
       9,    10,   546,   561,   576,   391,    11,    12,    13,    14,
      15,   577,   547,   387,   589,   388,   412,   389,   391,   548,
     390,   387,   549,   388,   325,   389,   413,   387,   390,   388,
     550,   389,   551,   552,   390,   553,   387,    22,   388,   414,
     389,   554,   555,   390,   481,   482,   556,   557,   558,   483,
     484,   559,   225,   560,   563,   226,   566,   567,   574,   391,
     579,   586,   587,   588,   590,    40,   250,   391,   584,   485,
     486,   340,   506,   391,   575,   491,   492,   314,     0,     0,
     415,     0,   391,   178,   179,   180,   181,     0,   416,   182,
     183,   184,   185,   186,   417,     0,     0,     0,     4,     0,
       0,   487,     0,   418,   227,   228,   229,   230,   231,   232,
     233,   234,   235,     5,     6,     7,     8,     9,    10,     0,
       0,     0,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,     0,     0,     0,   488,   464,   465,   466,   467,
     469,   470,   471,   472,   489,   456,   457,   458,   459,   460,
     461,   174,   175,   176,   177,   178,   179,   180,   181,     0,
       0,   182,   183,   184,   185,   186,   175,   176,   177,   178,
     179,   180,   181,     0,     0,   182,   183,   184,   185,   186,
     176,   177,   178,   179,   180,   181,     0,     0,   182,   183,
     184,   185,   186
};

static const yytype_int16 yycheck[] =
{
      54,    22,   155,   395,    38,    21,     0,   130,    62,    55,
     133,    65,    66,    38,    21,    69,   138,   128,   140,    34,
      46,    47,    48,   134,    21,    22,    21,    61,    15,    21,
      21,    65,    21,    21,   128,   129,    90,    21,    25,    26,
     134,    67,     4,     5,     6,     7,     8,     9,    10,    11,
      21,    22,    14,    15,    16,    17,    18,    91,    45,    46,
      94,    21,    37,    38,    39,    40,    41,    42,    21,    94,
      91,   125,   126,     4,     5,     6,     7,     8,     9,    10,
      11,    21,   128,    14,    15,    16,    17,    18,   127,     4,
       5,     6,     7,     8,     9,    10,    11,   127,   128,    14,
      15,    16,    17,    18,     4,     5,     6,     7,     8,     9,
      10,    11,   127,   129,    14,    15,    16,    17,    18,   133,
     174,   175,   176,   177,   178,   179,   180,   181,   182,   183,
     184,   185,   186,   167,   188,   132,   134,   132,   129,    15,
     129,   129,   112,   113,   114,   115,   167,   129,   135,    25,
      26,   543,   134,   207,   208,   127,   210,   132,   212,    21,
     127,   133,   216,    25,   286,   191,   133,   131,   194,    45,
      46,   205,    10,   135,    12,     4,     5,     6,     7,     8,
       9,    10,    11,   131,   127,    14,    15,    16,    17,    18,
     133,   116,   117,   118,   119,     4,     5,     6,     7,     8,
       9,    10,    11,     8,   135,    14,    15,    16,    17,    18,
     130,   364,   127,   133,   130,   128,   129,   133,   133,   273,
     274,   134,   276,   136,   127,   279,   130,    21,    22,   133,
     133,   131,     8,   355,   356,   357,   290,     4,     5,     6,
       7,     8,     9,    10,    11,   127,   128,    14,    15,    16,
      17,    18,     4,     5,     6,     7,     8,     9,    10,    11,
      21,    22,    14,    15,    16,    17,    18,   321,    14,    15,
      16,    17,    18,   327,     4,     5,     6,     7,     8,     9,
      10,    11,     8,   294,    14,    15,    16,    17,    18,   300,
     301,   302,   303,   304,   305,   306,   307,   308,    25,   130,
     354,   130,   133,   324,   133,   127,   360,     4,     5,     6,
       7,     8,     9,    10,    11,    21,    22,    14,    15,    16,
      17,    18,   131,    21,   133,     4,     5,     6,     7,     8,
       9,    10,    11,    25,    26,    14,    15,    16,    17,    18,
       4,     5,     6,     7,     8,     9,    10,    11,    17,    18,
      14,    15,    16,    17,    18,    16,    17,    18,     4,     5,
       6,     7,     8,     9,    10,    11,   133,   421,    14,    15,
      16,    17,    18,     4,     5,     6,     7,     8,     9,    10,
      11,   133,    21,    14,    15,    16,    17,    18,     4,     5,
       6,     7,     8,     9,    10,    11,    45,    46,    14,    15,
      16,    17,    18,   133,   526,     4,     5,     6,     7,     8,
       9,    10,    11,   127,   129,    14,    15,    16,    17,    18,
      10,   133,    12,   135,     4,     5,     6,     7,     8,     9,
      10,    11,    21,   130,    14,    15,    16,    17,    18,   502,
     129,   504,     4,     5,     6,     7,     8,     9,    10,    11,
     127,   130,    14,    15,    16,    17,    18,   104,   105,   106,
     107,   108,   109,   110,   111,   127,   130,    21,    21,    15,
      21,   525,    15,    21,    20,    21,    21,    20,    21,    25,
      26,   127,    25,    26,    21,    21,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    21,   127,    21,    21,    45,
      46,    21,    45,    46,    21,    22,    21,    21,    15,    21,
      21,   127,   127,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,   127,    32,   127,    34,   127,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    13,   134,   127,    65,    56,
      67,   135,    69,    10,   133,    72,    10,    21,    20,    66,
      67,   132,    69,    34,    20,   127,    13,   133,    21,    22,
      21,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,    88,    89,   129,   127,    21,   129,    21,   129,   131,
      22,   131,   131,    65,   111,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    37,    38,    39,    40,    41,
      42,   127,    65,   131,    67,   132,    69,    25,   131,    72,
     127,    15,   129,   131,   131,   132,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,   131,    32,   131,
      34,   131,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,   111,   133,
     132,   131,    56,    37,    38,    39,    40,    41,    42,    21,
     131,   131,    66,    67,   133,    69,   131,    33,   130,   132,
     129,   131,    21,   129,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,    88,    89,   133,    15,   133,    21,
      22,    20,    20,    21,    20,    23,    24,    25,    26,    27,
      28,    29,    30,   135,    32,    21,    34,    35,    36,   121,
     122,   123,   124,   125,   126,    43,    44,    45,    46,   127,
      10,    20,   131,   127,   134,   129,    13,   131,    56,   127,
     130,   133,    21,    65,   130,    67,   130,    69,    66,    67,
      72,    69,    99,   100,   101,   102,   103,    21,   134,   127,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
      88,    89,   127,    15,   127,    21,    22,    20,    20,    21,
      20,    23,    24,    25,    26,    27,    28,    29,    30,   111,
      32,    20,    34,    20,    36,    20,   127,    21,    21,    20,
      20,    43,    44,    45,    46,    21,    22,   120,    25,   127,
     132,   129,    25,   131,    56,    21,    22,    20,    77,    65,
     127,    67,   127,    69,    66,    67,    72,    69,    21,    22,
     127,    21,   127,   127,   127,   127,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,    88,    89,   130,    65,
      11,    67,   127,    69,   127,   127,    72,   127,   127,    65,
     127,    67,   127,    69,   127,   111,    72,   127,    11,    21,
      22,   127,    65,   127,    67,   127,    69,    21,    22,    72,
     127,    22,   127,    21,    22,   127,   132,   129,   127,   131,
     127,   127,    21,    22,   127,   111,    37,    38,    39,    40,
      41,    42,    25,    21,    25,   111,    47,    48,    49,    50,
      51,    25,   127,    65,    21,    67,   132,    69,   111,   127,
      72,    65,   127,    67,   288,    69,   132,    65,    72,    67,
     127,    69,   127,   127,    72,   127,    65,     2,    67,   132,
      69,   127,   127,    72,    20,    21,   127,   127,   127,    25,
      26,   127,    38,   127,   127,    41,   127,   127,   127,   111,
     127,   127,   127,   127,   127,    23,   167,   111,   570,    45,
      46,   299,   405,   111,   535,   395,   395,   273,    -1,    -1,
     132,    -1,   111,     8,     9,    10,    11,    -1,   132,    14,
      15,    16,    17,    18,   132,    -1,    -1,    -1,    22,    -1,
      -1,    77,    -1,   132,    90,    91,    92,    93,    94,    95,
      96,    97,    98,    37,    38,    39,    40,    41,    42,    -1,
      -1,    -1,    -1,    47,    48,    49,    50,    51,    52,    53,
      54,    -1,    -1,    -1,    -1,   111,   112,   113,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,     4,     5,     6,     7,     8,     9,    10,    11,    -1,
      -1,    14,    15,    16,    17,    18,     5,     6,     7,     8,
       9,    10,    11,    -1,    -1,    14,    15,    16,    17,    18,
       6,     7,     8,     9,    10,    11,    -1,    -1,    14,    15,
      16,    17,    18
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   138,   139,     0,    22,    37,    38,    39,    40,    41,
      42,    47,    48,    49,    50,    51,    52,    53,    54,   140,
     141,   142,   149,   150,   151,   158,    21,   159,    21,    21,
      21,    21,    21,    21,    22,   144,   144,   144,   146,   158,
     159,   127,   134,   133,   131,   131,     8,     8,     8,   127,
     128,   127,    55,   145,    15,    20,    21,    23,    24,    25,
      26,    27,    28,    29,    30,    32,    34,    35,    36,    43,
      44,    45,    46,    56,    66,    67,    69,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,    88,    89,   127,
     129,   131,   147,   160,   161,   162,   165,   166,   167,   171,
     172,   176,   181,   186,   190,   212,   213,   214,   217,   127,
      25,    21,   152,   153,   150,   150,   150,    21,    22,    21,
     127,    21,   214,   217,   128,   129,   134,   136,   129,   129,
      21,   217,   218,   214,   219,    21,    22,   127,   214,   217,
     214,    22,   150,    21,   129,   127,   214,   127,    21,    21,
      21,    21,    21,    21,    21,    22,    21,    21,    21,    21,
      21,    21,    21,    21,    21,   214,   158,   163,   164,   165,
     127,   165,   127,   127,     4,     5,     6,     7,     8,     9,
      10,    11,    14,    15,    16,    17,    18,   127,    13,   135,
     134,   154,   156,    10,   133,    10,    21,   214,   215,   216,
     214,    20,    20,   128,   127,   133,   127,   133,    34,   127,
      34,   162,    13,   162,    21,    21,   133,    21,   127,   131,
     131,   131,   131,   131,   129,    38,    41,    90,    91,    92,
      93,    94,    95,    96,    97,    98,   207,   207,   131,   131,
     131,   131,   131,   131,   131,   131,   131,   130,   127,   132,
     164,   214,   214,   214,   214,   214,   214,   214,   214,   214,
     214,   214,   214,   214,   214,    25,   132,   150,   155,    21,
     132,   157,   150,   129,   134,   130,   133,   135,   133,   133,
      21,   217,   214,   214,   214,   214,    33,   129,   129,   214,
     133,   177,   182,   193,   195,   187,    21,   169,    20,    20,
     191,   192,   194,   196,   197,   198,   199,   200,   201,   127,
     135,    21,   127,    10,   215,   214,   214,    20,   214,   127,
     127,   133,   162,   148,   149,   148,   127,   133,   214,   178,
     183,   202,   202,   188,   130,   133,   130,   133,    13,   173,
     173,   202,   202,   202,   202,   202,   202,   202,   202,   202,
     127,   130,   135,   133,   133,   214,   130,   130,   214,   130,
     133,    57,    58,    59,    60,    61,    62,    63,    64,    65,
     132,   179,    65,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,   132,   184,    21,    22,    65,    67,    69,
      72,   111,   132,   143,   203,   204,   132,    21,    22,   132,
     189,    10,    12,    21,    10,    12,    21,   134,   127,   127,
     132,   132,   132,   132,   132,   132,   132,   132,   132,    20,
     214,   133,   162,   162,   162,   127,   127,   214,    99,   100,
     101,   102,   103,   206,    20,    20,   207,    20,    20,   104,
     105,   106,   107,   108,   109,   110,   111,   180,   208,    45,
      46,    21,   127,    21,    20,    20,   121,   122,   123,   124,
     125,   126,   185,   211,   112,   113,   114,   115,   209,   116,
     117,   118,   119,   210,   120,    25,    25,    20,    77,   127,
     127,    20,    21,    25,    26,    45,    46,    77,   111,   120,
     205,   209,   210,   211,   127,    21,    25,    21,   127,    21,
     129,    21,   129,    21,   129,   170,   170,    15,    25,    26,
      45,    46,   135,   174,   175,   127,   127,   127,   127,   127,
     127,   127,   127,   127,   130,   133,   214,   130,   127,   127,
     127,   127,   127,   127,   127,   133,   127,   127,    11,    11,
     127,   127,   127,   133,   127,   127,    25,   127,   127,   127,
     127,   127,   127,   127,   127,   127,   127,   127,   127,   127,
     127,    21,   168,   127,   168,   168,   127,   127,    25,    26,
     133,   135,   214,   162,   127,   208,    25,    25,   211,   127,
     130,   133,   130,   130,   175,   130,   127,   127,   127,    21,
     127
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   137,   138,   139,   139,   139,   139,   140,   141,   142,
     143,   143,   144,   144,   144,   144,   145,   145,   146,   146,
     147,   147,   148,   148,   149,   149,   150,   150,   150,   150,
     150,   150,   152,   151,   153,   151,   151,   151,   151,   154,
     154,   155,   156,   156,   157,   158,   158,   158,   159,   159,
     159,   159,   159,   160,   161,   161,   162,   163,   163,   164,
     164,   165,   165,   165,   165,   165,   165,   165,   165,   165,
     165,   165,   165,   165,   165,   165,   165,   165,   165,   165,
     165,   165,   165,   165,   165,   165,   165,   165,   166,   166,
     167,   167,   167,   167,   167,   167,   168,   168,   169,   169,
     170,   170,   171,   171,   171,   171,   172,   172,   173,   173,
     173,   174,   174,   175,   175,   175,   175,   175,   175,   177,
     176,   178,   178,   179,   179,   179,   179,   179,   179,   179,
     179,   179,   179,   180,   180,   182,   181,   183,   183,   184,
     184,   184,   184,   184,   184,   184,   184,   184,   184,   184,
     185,   185,   187,   186,   188,   188,   189,   189,   189,   191,
     190,   192,   190,   193,   190,   194,   190,   195,   190,   196,
     190,   197,   190,   198,   190,   199,   190,   200,   190,   201,
     190,   202,   202,   203,   203,   203,   203,   203,   203,   204,
     204,   204,   204,   204,   204,   205,   205,   205,   205,   205,
     205,   205,   206,   206,   206,   206,   206,   207,   207,   207,
     207,   207,   207,   207,   207,   207,   207,   207,   208,   208,
     208,   208,   208,   208,   208,   208,   209,   209,   209,   209,
     210,   210,   210,   210,   211,   211,   211,   211,   211,   211,
     212,   213,   214,   214,   214,   214,   214,   214,   214,   214,
     214,   214,   214,   214,   214,   214,   214,   214,   214,   214,
     214,   214,   214,   214,   214,   215,   215,   216,   216,   217,
     217,   217,   217,   218,   218,   219,   219
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     4,     0,     2,     2,     2,     3,     3,     4,
       1,     1,     1,     1,     3,     3,     0,     2,     3,     0,
       7,     7,     1,     0,     3,     2,     1,     1,     1,     1,
       1,     1,     0,     6,     0,     6,     5,     7,     5,     2,
       0,     3,     2,     0,     2,     2,     2,     1,     3,     6,
       1,     4,     0,     1,     2,     1,     3,     2,     1,     1,
       2,     1,     1,     1,     1,     1,     1,     1,     1,     2,
       2,     4,     1,     3,     5,     7,     9,     3,     3,     5,
       5,     3,     2,     3,     2,     2,     2,     1,     3,     2,
       8,    10,     8,     8,    10,     8,     1,     3,     3,     3,
       1,     3,     7,     9,     5,     7,     6,     6,     0,     4,
       3,     1,     3,     1,     1,     2,     2,     1,     1,     0,
       7,     2,     0,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     5,     3,     1,     0,     7,     2,     0,     3,
       3,     3,     3,     3,     4,     3,     3,     5,     3,     3,
       3,     1,     0,     7,     2,     0,     3,     3,     3,     0,
       7,     0,     7,     0,     7,     0,     7,     0,     7,     0,
       7,     0,     7,     0,     7,     0,     7,     0,     7,     0,
       7,     2,     0,     3,     3,     3,     3,     3,     3,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       8,    10,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     2,     3,     4,     6,     1,
       1,     1,     1,     1,     1,     1,     0,     3,     1,     1,
       4,     3,     6,     3,     1,     3,     1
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
#line 295 "scanner_parser/parser.yy"
    {
        auto &pending = shorthand_pending_int32_min_literals();
        if (!pending.empty()) {
            const YYLTYPE loc = pending.front().second;
            pending.clear();
            shorthand_parser_diagnostic(
                shorthand::diagnostics::ScannerNumericLiteralOverflow,
                "integer literal out of 32-bit signed range",
                loc);
            YYERROR;
        }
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
#line 2399 "parser.tab.cc"
    break;

  case 3: /* MODULE_PREAMBLE_RULE: %empty  */
#line 319 "scanner_parser/parser.yy"
             { shorthand_ensure_module_preamble((yyloc)); }
#line 2405 "parser.tab.cc"
    break;

  case 7: /* PACKAGE_DECLARATION: "'package'" MODULE_PATH ';'  */
#line 325 "scanner_parser/parser.yy"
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
#line 2424 "parser.tab.cc"
    break;

  case 8: /* MODULE_DECLARATION: "'module'" MODULE_PATH ';'  */
#line 341 "scanner_parser/parser.yy"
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
#line 2443 "parser.tab.cc"
    break;

  case 9: /* IMPORT_DECLARATION: "'import'" MODULE_PATH IMPORT_ALIAS_OPT ';'  */
#line 357 "scanner_parser/parser.yy"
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
#line 2467 "parser.tab.cc"
    break;

  case 10: /* IDENT_TOKEN: "identifier"  */
#line 378 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2473 "parser.tab.cc"
    break;

  case 11: /* IDENT_TOKEN: "type identifier"  */
#line 379 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2479 "parser.tab.cc"
    break;

  case 12: /* MODULE_PATH: "identifier"  */
#line 382 "scanner_parser/parser.yy"
                 { current_module_path = string((yyvsp[0].string_val)); }
#line 2485 "parser.tab.cc"
    break;

  case 13: /* MODULE_PATH: "type identifier"  */
#line 383 "scanner_parser/parser.yy"
                      { current_module_path = string((yyvsp[0].string_val)); }
#line 2491 "parser.tab.cc"
    break;

  case 14: /* MODULE_PATH: MODULE_PATH '.' "identifier"  */
#line 384 "scanner_parser/parser.yy"
                                 { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2497 "parser.tab.cc"
    break;

  case 15: /* MODULE_PATH: MODULE_PATH '.' "type identifier"  */
#line 385 "scanner_parser/parser.yy"
                                      { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2503 "parser.tab.cc"
    break;

  case 16: /* IMPORT_ALIAS_OPT: %empty  */
#line 388 "scanner_parser/parser.yy"
             { current_import_alias.clear(); }
#line 2509 "parser.tab.cc"
    break;

  case 17: /* IMPORT_ALIAS_OPT: "'as'" "identifier"  */
#line 389 "scanner_parser/parser.yy"
                    { current_import_alias = string((yyvsp[0].string_val)); }
#line 2515 "parser.tab.cc"
    break;

  case 18: /* FUNCTION_LIST_RULE: FUNCTION_LIST_RULE FUNCTION_RULE ';'  */
#line 392 "scanner_parser/parser.yy"
                                           { (yyval.functions)=(yyvsp[-2].functions); (yyval.functions)->push_back((yyvsp[-1].function)); located((yyval.functions), (yyloc)); }
#line 2521 "parser.tab.cc"
    break;

  case 19: /* FUNCTION_LIST_RULE: %empty  */
#line 393 "scanner_parser/parser.yy"
             { (yyval.functions)=located(new AST_FUNCTION_LIST_RULE(), (yyloc)); }
#line 2527 "parser.tab.cc"
    break;

  case 20: /* FUNCTION_RULE: "'def'" ShortType "identifier" '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 396 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE((yyvsp[-5].type),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2533 "parser.tab.cc"
    break;

  case 21: /* FUNCTION_RULE: "'def'" "type identifier" "identifier" '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 398 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE(string((yyvsp[-5].string_val)),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2539 "parser.tab.cc"
    break;

  case 22: /* FUNCTION_PARAMETER_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE  */
#line 401 "scanner_parser/parser.yy"
                                      { (yyval.decl_block)=(yyvsp[0].decl_block); }
#line 2545 "parser.tab.cc"
    break;

  case 23: /* FUNCTION_PARAMETER_LIST_RULE: %empty  */
#line 402 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2551 "parser.tab.cc"
    break;

  case 24: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE DECLARATION_STATEMENT_RULE ';'  */
#line 405 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back((yyvsp[-1].decl_block)); located((yyval.decl_block), (yyloc)); }
#line 2557 "parser.tab.cc"
    break;

  case 25: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 406 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=(yyvsp[-1].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2563 "parser.tab.cc"
    break;

  case 26: /* ShortType: "'int'"  */
#line 408 "scanner_parser/parser.yy"
               {(yyval.type)=ShortType::Int;}
#line 2569 "parser.tab.cc"
    break;

  case 27: /* ShortType: "'float'"  */
#line 408 "scanner_parser/parser.yy"
                                            {(yyval.type)=ShortType::Float;}
#line 2575 "parser.tab.cc"
    break;

  case 28: /* ShortType: "'double'"  */
#line 408 "scanner_parser/parser.yy"
                                                                            {(yyval.type)=ShortType::Float;}
#line 2581 "parser.tab.cc"
    break;

  case 29: /* ShortType: "'string'"  */
#line 408 "scanner_parser/parser.yy"
                                                                                                            {(yyval.type)=ShortType::String;}
#line 2587 "parser.tab.cc"
    break;

  case 30: /* ShortType: "'void'"  */
#line 408 "scanner_parser/parser.yy"
                                                                                                                                           {(yyval.type)=ShortType::Void;}
#line 2593 "parser.tab.cc"
    break;

  case 31: /* ShortType: "'bool'"  */
#line 408 "scanner_parser/parser.yy"
                                                                                                                                                                        {(yyval.type)=ShortType::Boolean;}
#line 2599 "parser.tab.cc"
    break;

  case 32: /* $@1: %empty  */
#line 411 "scanner_parser/parser.yy"
                            { current_composite = AST_COMPOSITE_TYPE_DECLARATION(); current_composite.kind = CompositeTypeKind::Record; current_composite.name = string((yyvsp[-1].string_val)); }
#line 2605 "parser.tab.cc"
    break;

  case 33: /* COMPOSITE_TYPE_DECLARATION: "'record'" "identifier" '{' $@1 RECORD_FIELD_LIST '}'  */
#line 412 "scanner_parser/parser.yy"
      { (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(current_composite); }
#line 2611 "parser.tab.cc"
    break;

  case 34: /* $@2: %empty  */
#line 413 "scanner_parser/parser.yy"
                          { current_composite = AST_COMPOSITE_TYPE_DECLARATION(); current_composite.kind = CompositeTypeKind::Enum; current_composite.name = string((yyvsp[-1].string_val)); }
#line 2617 "parser.tab.cc"
    break;

  case 35: /* COMPOSITE_TYPE_DECLARATION: "'enum'" "identifier" '{' $@2 ENUM_VARIANT_LIST '}'  */
#line 414 "scanner_parser/parser.yy"
      { (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(current_composite); }
#line 2623 "parser.tab.cc"
    break;

  case 36: /* COMPOSITE_TYPE_DECLARATION: "'option'" "identifier" "'<'" ShortType "'>'"  */
#line 416 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Option; d.name = string((yyvsp[-3].string_val)); d.payload_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2629 "parser.tab.cc"
    break;

  case 37: /* COMPOSITE_TYPE_DECLARATION: "'result'" "identifier" "'<'" ShortType ',' ShortType "'>'"  */
#line 418 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Result; d.name = string((yyvsp[-5].string_val)); d.payload_type = (yyvsp[-3].type); d.error_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2635 "parser.tab.cc"
    break;

  case 38: /* COMPOSITE_TYPE_DECLARATION: "'slice'" "identifier" "'<'" ShortType "'>'"  */
#line 420 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Slice; d.name = string((yyvsp[-3].string_val)); d.payload_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2641 "parser.tab.cc"
    break;

  case 41: /* RECORD_FIELD: ShortType "identifier" ';'  */
#line 427 "scanner_parser/parser.yy"
                               { current_composite.fields.push_back(AST_COMPOSITE_FIELD{string((yyvsp[-1].string_val)), (yyvsp[-2].type)}); }
#line 2647 "parser.tab.cc"
    break;

  case 44: /* ENUM_VARIANT: "identifier" ';'  */
#line 434 "scanner_parser/parser.yy"
                     { current_composite.variants.push_back(string((yyvsp[-1].string_val))); }
#line 2653 "parser.tab.cc"
    break;

  case 45: /* DECLARATION_STATEMENT_RULE: ShortType DECLARATION_VARIABLE_LIST_RULE  */
#line 437 "scanner_parser/parser.yy"
                                               { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setType((yyvsp[-1].type)); located((yyval.decl_block), (yyloc)); }
#line 2659 "parser.tab.cc"
    break;

  case 46: /* DECLARATION_STATEMENT_RULE: "type identifier" DECLARATION_VARIABLE_LIST_RULE  */
#line 438 "scanner_parser/parser.yy"
                                                     { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setCompositeType(string((yyvsp[-1].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2665 "parser.tab.cc"
    break;

  case 47: /* DECLARATION_STATEMENT_RULE: COMPOSITE_TYPE_DECLARATION  */
#line 439 "scanner_parser/parser.yy"
                                 { (yyval.decl_block)=(yyvsp[0].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2671 "parser.tab.cc"
    break;

  case 48: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' "identifier"  */
#line 442 "scanner_parser/parser.yy"
                                                    { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2677 "parser.tab.cc"
    break;

  case 49: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' "identifier" '[' "integer literal" ']'  */
#line 443 "scanner_parser/parser.yy"
                                                                        { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; (yyval.decl_block)=(yyvsp[-5].decl_block); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); located((yyval.decl_block), (yyloc)); }
#line 2683 "parser.tab.cc"
    break;

  case 50: /* DECLARATION_VARIABLE_LIST_RULE: "identifier"  */
#line 444 "scanner_parser/parser.yy"
                 { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); }
#line 2689 "parser.tab.cc"
    break;

  case 51: /* DECLARATION_VARIABLE_LIST_RULE: "identifier" '[' "integer literal" ']'  */
#line 445 "scanner_parser/parser.yy"
                                     { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); }
#line 2695 "parser.tab.cc"
    break;

  case 52: /* DECLARATION_VARIABLE_LIST_RULE: %empty  */
#line 446 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2701 "parser.tab.cc"
    break;

  case 53: /* LOGIC_BLOCK: TOP_LEVEL_STATEMENT_LIST_RULE  */
#line 455 "scanner_parser/parser.yy"
                                           { (yyval.code_block)=located(new AST_LOGIC_BLOCK((yyvsp[0].block_statement)), (yyloc)); }
#line 2707 "parser.tab.cc"
    break;

  case 54: /* TOP_LEVEL_STATEMENT_LIST_RULE: TOP_LEVEL_STATEMENT_LIST_RULE EXECUTABLE_STATEMENT_RULE  */
#line 457 "scanner_parser/parser.yy"
                                                              { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2713 "parser.tab.cc"
    break;

  case 55: /* TOP_LEVEL_STATEMENT_LIST_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 458 "scanner_parser/parser.yy"
                                { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2719 "parser.tab.cc"
    break;

  case 56: /* STATEMENT_BLOCK_RULE: '{' STATEMENT_LIST_RULE '}'  */
#line 459 "scanner_parser/parser.yy"
                                                  { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->setLexicalScope(true); located((yyval.block_statement), (yyloc)); }
#line 2725 "parser.tab.cc"
    break;

  case 57: /* STATEMENT_LIST_RULE: STATEMENT_LIST_RULE STATEMENT_RULE  */
#line 461 "scanner_parser/parser.yy"
                                         { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2731 "parser.tab.cc"
    break;

  case 58: /* STATEMENT_LIST_RULE: STATEMENT_RULE  */
#line 462 "scanner_parser/parser.yy"
                     { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2737 "parser.tab.cc"
    break;

  case 59: /* STATEMENT_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 465 "scanner_parser/parser.yy"
                                { (yyval.statement)=(yyvsp[0].statement); }
#line 2743 "parser.tab.cc"
    break;

  case 60: /* STATEMENT_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 466 "scanner_parser/parser.yy"
                                     { (yyval.statement)=(yyvsp[-1].decl_block); located((yyval.statement), (yyloc)); }
#line 2749 "parser.tab.cc"
    break;

  case 61: /* EXECUTABLE_STATEMENT_RULE: MODEL_DECLARATION  */
#line 469 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].model_decl); }
#line 2755 "parser.tab.cc"
    break;

  case 62: /* EXECUTABLE_STATEMENT_RULE: TENSOR_DECLARATION  */
#line 470 "scanner_parser/parser.yy"
                         { (yyval.statement)=(yyvsp[0].tensor_decl); }
#line 2761 "parser.tab.cc"
    break;

  case 63: /* EXECUTABLE_STATEMENT_RULE: GREENAI_CONTRACT  */
#line 471 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].greenai_contract); }
#line 2767 "parser.tab.cc"
    break;

  case 64: /* EXECUTABLE_STATEMENT_RULE: GREENAI_MEASUREMENT  */
#line 472 "scanner_parser/parser.yy"
                          { (yyval.statement)=(yyvsp[0].greenai_measure); }
#line 2773 "parser.tab.cc"
    break;

  case 65: /* EXECUTABLE_STATEMENT_RULE: C3ECO_DECLARATION  */
#line 473 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].c3eco_decl); }
#line 2779 "parser.tab.cc"
    break;

  case 66: /* EXECUTABLE_STATEMENT_RULE: INFER_STATEMENT  */
#line 474 "scanner_parser/parser.yy"
                      { (yyval.statement)=(yyvsp[0].infer_statement); }
#line 2785 "parser.tab.cc"
    break;

  case 67: /* EXECUTABLE_STATEMENT_RULE: LOAD_TENSOR_STATEMENT  */
#line 475 "scanner_parser/parser.yy"
                            { (yyval.statement)=(yyvsp[0].load_tensor_statement); }
#line 2791 "parser.tab.cc"
    break;

  case 68: /* EXECUTABLE_STATEMENT_RULE: RETURN_STATEMENT  */
#line 476 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].return_statement); }
#line 2797 "parser.tab.cc"
    break;

  case 69: /* EXECUTABLE_STATEMENT_RULE: "'continue'" ';'  */
#line 477 "scanner_parser/parser.yy"
                   { (yyval.statement)=located(new AST_CONTINUE(), (yyloc)); }
#line 2803 "parser.tab.cc"
    break;

  case 70: /* EXECUTABLE_STATEMENT_RULE: EXPRESSION_RULE ';'  */
#line 478 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE((yyvsp[-1].expression)), (yyloc)); }
#line 2809 "parser.tab.cc"
    break;

  case 71: /* EXECUTABLE_STATEMENT_RULE: VARIABLE_RULE '=' EXPRESSION_RULE ';'  */
#line 479 "scanner_parser/parser.yy"
                                            { (yyval.statement)=located(new AST_ASSIGNMENT_RULE((yyvsp[-3].variable),(yyvsp[-1].expression)), (yyloc)); }
#line 2815 "parser.tab.cc"
    break;

  case 72: /* EXECUTABLE_STATEMENT_RULE: STATEMENT_BLOCK_RULE  */
#line 480 "scanner_parser/parser.yy"
                           { (yyval.statement)=(yyvsp[0].block_statement); }
#line 2821 "parser.tab.cc"
    break;

  case 73: /* EXECUTABLE_STATEMENT_RULE: "'if'" EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 481 "scanner_parser/parser.yy"
                                              { (yyval.statement)=located(new AST_IF_STATEMENT((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2827 "parser.tab.cc"
    break;

  case 74: /* EXECUTABLE_STATEMENT_RULE: "'if'" EXPRESSION_RULE STATEMENT_BLOCK_RULE "'else'" STATEMENT_BLOCK_RULE  */
#line 482 "scanner_parser/parser.yy"
                                                                        { (yyval.statement)=located(new AST_IF_ELSE_STATEMENT((yyvsp[-3].expression),(yyvsp[-2].block_statement),(yyvsp[0].block_statement)), (yyloc)); }
#line 2833 "parser.tab.cc"
    break;

  case 75: /* EXECUTABLE_STATEMENT_RULE: "'loop'" VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 483 "scanner_parser/parser.yy"
                                                                                      { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-5].variable),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2839 "parser.tab.cc"
    break;

  case 76: /* EXECUTABLE_STATEMENT_RULE: "'loop'" VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 484 "scanner_parser/parser.yy"
                                                                                                          { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-7].variable),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2845 "parser.tab.cc"
    break;

  case 77: /* EXECUTABLE_STATEMENT_RULE: "'loop'" EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 485 "scanner_parser/parser.yy"
                                                { (yyval.statement)=located(new AST_WHILE_LOOP_STATEMENT_RULE((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2851 "parser.tab.cc"
    break;

  case 78: /* EXECUTABLE_STATEMENT_RULE: "'goto'" "identifier" ';'  */
#line 486 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2857 "parser.tab.cc"
    break;

  case 79: /* EXECUTABLE_STATEMENT_RULE: "'goto'" "identifier" "'if'" EXPRESSION_RULE ';'  */
#line 487 "scanner_parser/parser.yy"
                                             { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2863 "parser.tab.cc"
    break;

  case 80: /* EXECUTABLE_STATEMENT_RULE: "'goto'" "type identifier" "'if'" EXPRESSION_RULE ';'  */
#line 488 "scanner_parser/parser.yy"
                                                  { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2869 "parser.tab.cc"
    break;

  case 81: /* EXECUTABLE_STATEMENT_RULE: "'read'" READ_VARIABLE_LIST_RULE ';'  */
#line 489 "scanner_parser/parser.yy"
                                       { (yyval.statement)=(yyvsp[-1].read_statement); located((yyval.statement), (yyloc)); }
#line 2875 "parser.tab.cc"
    break;

  case 82: /* EXECUTABLE_STATEMENT_RULE: "'break'" ';'  */
#line 490 "scanner_parser/parser.yy"
                { (yyval.statement)=located(new AST_BREAK(), (yyloc)); }
#line 2881 "parser.tab.cc"
    break;

  case 83: /* EXECUTABLE_STATEMENT_RULE: "'print'" PRINT_VARIABLE_LIST_RULE ';'  */
#line 491 "scanner_parser/parser.yy"
                                         { (yyval.statement)=(yyvsp[-1].print_statement); located((yyval.statement), (yyloc)); }
#line 2887 "parser.tab.cc"
    break;

  case 84: /* EXECUTABLE_STATEMENT_RULE: GREENAI_REPORT_RULE ';'  */
#line 492 "scanner_parser/parser.yy"
                              { (yyval.statement)=(yyvsp[-1].greenai_report); located((yyval.statement), (yyloc)); }
#line 2893 "parser.tab.cc"
    break;

  case 85: /* EXECUTABLE_STATEMENT_RULE: AI_INFER_RULE ';'  */
#line 493 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[-1].ai_infer); located((yyval.statement), (yyloc)); }
#line 2899 "parser.tab.cc"
    break;

  case 86: /* EXECUTABLE_STATEMENT_RULE: "identifier" ':'  */
#line 494 "scanner_parser/parser.yy"
                     { (yyval.statement)=located(new AST_LABEL_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2905 "parser.tab.cc"
    break;

  case 87: /* EXECUTABLE_STATEMENT_RULE: ';'  */
#line 495 "scanner_parser/parser.yy"
          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE(located(new AST_LITERAL(1), (yyloc))), (yyloc)); }
#line 2911 "parser.tab.cc"
    break;

  case 88: /* RETURN_STATEMENT: "'return'" EXPRESSION_RULE ';'  */
#line 498 "scanner_parser/parser.yy"
                                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT((yyvsp[-1].expression)), (yyloc)); }
#line 2917 "parser.tab.cc"
    break;

  case 89: /* RETURN_STATEMENT: "'return'" ';'  */
#line 499 "scanner_parser/parser.yy"
                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT(), (yyloc)); }
#line 2923 "parser.tab.cc"
    break;

  case 90: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'->'" "identifier" ';'  */
#line 502 "scanner_parser/parser.yy"
                                                               { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2929 "parser.tab.cc"
    break;

  case 91: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'->'" '(' INFER_TENSOR_LIST ')' ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                              { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},*(yyvsp[-2].identifier_list)), (yyloc)); }
#line 2935 "parser.tab.cc"
    break;

  case 92: /* INFER_STATEMENT: "'infer'" "identifier" '(' INFER_MULTI_TENSOR_LIST ')' "'->'" INFER_OUTPUT_LIST ';'  */
#line 504 "scanner_parser/parser.yy"
                                                                                   { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),*(yyvsp[-4].identifier_list),*(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2941 "parser.tab.cc"
    break;

  case 93: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'>'" "identifier" ';'  */
#line 505 "scanner_parser/parser.yy"
                                                                 { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2947 "parser.tab.cc"
    break;

  case 94: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'>'" '(' INFER_TENSOR_LIST ')' ';'  */
#line 506 "scanner_parser/parser.yy"
                                                                                { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},*(yyvsp[-2].identifier_list)), (yyloc)); }
#line 2953 "parser.tab.cc"
    break;

  case 95: /* INFER_STATEMENT: "'infer'" "identifier" '(' INFER_MULTI_TENSOR_LIST ')' "'>'" INFER_OUTPUT_LIST ';'  */
#line 507 "scanner_parser/parser.yy"
                                                                                     { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),*(yyvsp[-4].identifier_list),*(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2959 "parser.tab.cc"
    break;

  case 96: /* INFER_TENSOR_LIST: "identifier"  */
#line 509 "scanner_parser/parser.yy"
                 { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[0].string_val))}); }
#line 2965 "parser.tab.cc"
    break;

  case 97: /* INFER_TENSOR_LIST: INFER_TENSOR_LIST ',' "identifier"  */
#line 510 "scanner_parser/parser.yy"
                                       { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 2971 "parser.tab.cc"
    break;

  case 98: /* INFER_MULTI_TENSOR_LIST: "identifier" ',' "identifier"  */
#line 512 "scanner_parser/parser.yy"
                                { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[-2].string_val)),string((yyvsp[0].string_val))}); }
#line 2977 "parser.tab.cc"
    break;

  case 99: /* INFER_MULTI_TENSOR_LIST: INFER_MULTI_TENSOR_LIST ',' "identifier"  */
#line 513 "scanner_parser/parser.yy"
                                             { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 2983 "parser.tab.cc"
    break;

  case 100: /* INFER_OUTPUT_LIST: "identifier"  */
#line 515 "scanner_parser/parser.yy"
                 { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[0].string_val))}); }
#line 2989 "parser.tab.cc"
    break;

  case 101: /* INFER_OUTPUT_LIST: '(' INFER_TENSOR_LIST ')'  */
#line 516 "scanner_parser/parser.yy"
                                { (yyval.identifier_list)=(yyvsp[-1].identifier_list); }
#line 2995 "parser.tab.cc"
    break;

  case 102: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" '(' "identifier" ',' EXPRESSION_RULE ')' ';'  */
#line 519 "scanner_parser/parser.yy"
                                                             { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-4].string_val)),(yyvsp[-2].expression),nullptr), (yyloc)); }
#line 3001 "parser.tab.cc"
    break;

  case 103: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" '(' "identifier" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')' ';'  */
#line 520 "scanner_parser/parser.yy"
                                                                                 { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-6].string_val)),(yyvsp[-4].expression),(yyvsp[-2].expression)), (yyloc)); }
#line 3007 "parser.tab.cc"
    break;

  case 104: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" "identifier" ',' EXPRESSION_RULE ';'  */
#line 521 "scanner_parser/parser.yy"
                                                     { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-3].string_val)),(yyvsp[-1].expression),nullptr), (yyloc)); }
#line 3013 "parser.tab.cc"
    break;

  case 105: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" "identifier" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ';'  */
#line 522 "scanner_parser/parser.yy"
                                                                         { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-5].string_val)),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc)); }
#line 3019 "parser.tab.cc"
    break;

  case 106: /* TENSOR_DECLARATION: "'tensor'" "identifier" PRECISION_NAME "string literal" TENSOR_INITIALIZER ';'  */
#line 524 "scanner_parser/parser.yy"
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
#line 3044 "parser.tab.cc"
    break;

  case 107: /* TENSOR_DECLARATION: "'tensor'" "type identifier" PRECISION_NAME "string literal" TENSOR_INITIALIZER ';'  */
#line 544 "scanner_parser/parser.yy"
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
#line 3069 "parser.tab.cc"
    break;

  case 108: /* TENSOR_INITIALIZER: %empty  */
#line 564 "scanner_parser/parser.yy"
                           { (yyval.tensor_values)=nullptr; }
#line 3075 "parser.tab.cc"
    break;

  case 109: /* TENSOR_INITIALIZER: '=' '[' TENSOR_VALUES ']'  */
#line 565 "scanner_parser/parser.yy"
                                { (yyval.tensor_values)=(yyvsp[-1].tensor_values); }
#line 3081 "parser.tab.cc"
    break;

  case 110: /* TENSOR_INITIALIZER: '=' '[' ']'  */
#line 566 "scanner_parser/parser.yy"
                  { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>()); }
#line 3087 "parser.tab.cc"
    break;

  case 111: /* TENSOR_VALUES: TENSOR_NUMBER  */
#line 567 "scanner_parser/parser.yy"
                             { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>{(yyvsp[0].float_val)}); }
#line 3093 "parser.tab.cc"
    break;

  case 112: /* TENSOR_VALUES: TENSOR_VALUES ',' TENSOR_NUMBER  */
#line 568 "scanner_parser/parser.yy"
                                      {
        if((yyvsp[-2].tensor_values)->size()>=65536) { yyerror("tensor initializer exceeds 65536 elements"); YYERROR; }
        (yyval.tensor_values)=(yyvsp[-2].tensor_values); (yyval.tensor_values)->push_back((yyvsp[0].float_val));
    }
#line 3102 "parser.tab.cc"
    break;

  case 113: /* TENSOR_NUMBER: "integer literal"  */
#line 572 "scanner_parser/parser.yy"
                           { (yyval.float_val)=(yyvsp[0].integer_token).tensor; }
#line 3108 "parser.tab.cc"
    break;

  case 114: /* TENSOR_NUMBER: "float literal"  */
#line 573 "scanner_parser/parser.yy"
                    { (yyval.float_val)=(yyvsp[0].float_val); }
#line 3114 "parser.tab.cc"
    break;

  case 115: /* TENSOR_NUMBER: '-' "integer literal"  */
#line 574 "scanner_parser/parser.yy"
                                   { (yyval.float_val)=-(yyvsp[0].integer_token).tensor; }
#line 3120 "parser.tab.cc"
    break;

  case 116: /* TENSOR_NUMBER: '-' "float literal"  */
#line 575 "scanner_parser/parser.yy"
                                     { (yyval.float_val)=-(yyvsp[0].float_val); }
#line 3126 "parser.tab.cc"
    break;

  case 117: /* TENSOR_NUMBER: "'true'"  */
#line 576 "scanner_parser/parser.yy"
           { (yyval.float_val)=1.0; }
#line 3132 "parser.tab.cc"
    break;

  case 118: /* TENSOR_NUMBER: "'false'"  */
#line 577 "scanner_parser/parser.yy"
            { (yyval.float_val)=0.0; }
#line 3138 "parser.tab.cc"
    break;

  case 119: /* $@3: %empty  */
#line 579 "scanner_parser/parser.yy"
                                        { current_model=ModelDeclarationData(); current_model.name=(yyvsp[-1].string_val); }
#line 3144 "parser.tab.cc"
    break;

  case 120: /* MODEL_DECLARATION: "'model'" "identifier" '{' $@3 MODEL_FIELD_LIST '}' ';'  */
#line 579 "scanner_parser/parser.yy"
                                                                                                                                  { (yyval.model_decl)=located(new AST_MODEL_DECLARATION(current_model), (yyloc)); }
#line 3150 "parser.tab.cc"
    break;

  case 123: /* MODEL_FIELD: "'format'" FORMAT_NAME ';'  */
#line 581 "scanner_parser/parser.yy"
                                    { current_model.format=(yyvsp[-1].string_val); }
#line 3156 "parser.tab.cc"
    break;

  case 124: /* MODEL_FIELD: "'path'" "string literal" ';'  */
#line 581 "scanner_parser/parser.yy"
                                                                                           { current_model.path=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 3162 "parser.tab.cc"
    break;

  case 125: /* MODEL_FIELD: "'task'" "string literal" ';'  */
#line 581 "scanner_parser/parser.yy"
                                                                                                                                                                                      { current_model.task=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 3168 "parser.tab.cc"
    break;

  case 126: /* MODEL_FIELD: "'precision'" PRECISION_NAME ';'  */
#line 581 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                      { current_model.precision=(yyvsp[-1].string_val); }
#line 3174 "parser.tab.cc"
    break;

  case 127: /* MODEL_FIELD: "'input_shape'" "string literal" ';'  */
#line 581 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                       { string shape_val=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); if(current_model.input_shape.empty()) current_model.input_shape=shape_val; current_model.input_shapes.push_back(shape_val); }
#line 3180 "parser.tab.cc"
    break;

  case 128: /* MODEL_FIELD: "'output_shape'" "string literal" ';'  */
#line 581 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { string shape_val=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); if(current_model.output_shape.empty()) current_model.output_shape=shape_val; current_model.output_shapes.push_back(shape_val); }
#line 3186 "parser.tab.cc"
    break;

  case 130: /* MODEL_FIELD: "'compact'" "'true'" ';'  */
#line 581 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_model.compact=true; }
#line 3192 "parser.tab.cc"
    break;

  case 131: /* MODEL_FIELD: "'compact'" "'false'" ';'  */
#line 581 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               { current_model.compact=false; }
#line 3198 "parser.tab.cc"
    break;

  case 132: /* MODEL_FIELD: "'quality_guardrail'" "identifier" "'>='" "integer literal" ';'  */
#line 581 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_model.has_quality_guardrail=true; current_model.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 3204 "parser.tab.cc"
    break;

  case 133: /* BACKEND_LIST: BACKEND_LIST ',' BACKEND_NAME  */
#line 582 "scanner_parser/parser.yy"
                                            { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 3210 "parser.tab.cc"
    break;

  case 134: /* BACKEND_LIST: BACKEND_NAME  */
#line 582 "scanner_parser/parser.yy"
                                                                                                               { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 3216 "parser.tab.cc"
    break;

  case 135: /* $@4: %empty  */
#line 584 "scanner_parser/parser.yy"
                                                    { current_contract=GreenAIContractData(); current_contract.name=(yyvsp[-1].string_val); }
#line 3222 "parser.tab.cc"
    break;

  case 136: /* GREENAI_CONTRACT: "'greenai_contract'" "identifier" '{' $@4 CONTRACT_FIELD_LIST '}' ';'  */
#line 584 "scanner_parser/parser.yy"
                                                                                                                                                      { (yyval.greenai_contract)=located(new AST_GREENAI_CONTRACT(current_contract), (yyloc)); }
#line 3228 "parser.tab.cc"
    break;

  case 139: /* CONTRACT_FIELD: "'functional_unit'" "string literal" ';'  */
#line 586 "scanner_parser/parser.yy"
                                                   { current_contract.functional_unit=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_functional_unit=true; }
#line 3234 "parser.tab.cc"
    break;

  case 140: /* CONTRACT_FIELD: "'success_criteria'" "string literal" ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                   { current_contract.success_criteria=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_success_criteria=true; }
#line 3240 "parser.tab.cc"
    break;

  case 141: /* CONTRACT_FIELD: "'boundary'" BOUNDARY_LIST ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                            { current_contract.has_boundary=true; }
#line 3246 "parser.tab.cc"
    break;

  case 142: /* CONTRACT_FIELD: "'measurement_quality'" MQ_NAME ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                      { current_contract.measurement_quality=(yyvsp[-1].string_val); current_contract.has_mq=true; }
#line 3252 "parser.tab.cc"
    break;

  case 143: /* CONTRACT_FIELD: "'data_quality'" DQ_NAME ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.data_quality=(yyvsp[-1].string_val); current_contract.has_dq=true; }
#line 3258 "parser.tab.cc"
    break;

  case 144: /* CONTRACT_FIELD: "'carbon_factor'" "'location'" "integer literal" ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.carbon_factor_scope="location"; current_contract.carbon_factor=(yyvsp[-1].integer_token); current_contract.has_carbon_factor=true; }
#line 3264 "parser.tab.cc"
    break;

  case 145: /* CONTRACT_FIELD: "'energy_budget_j'" "integer literal" ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.energy_budget_j=(yyvsp[-1].integer_token); }
#line 3270 "parser.tab.cc"
    break;

  case 146: /* CONTRACT_FIELD: "'carbon_budget_gco2e'" "integer literal" ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.carbon_budget_gco2e=(yyvsp[-1].integer_token); }
#line 3276 "parser.tab.cc"
    break;

  case 147: /* CONTRACT_FIELD: "'quality_guardrail'" "identifier" "'>='" "integer literal" ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.has_quality_guardrail=true; current_contract.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 3282 "parser.tab.cc"
    break;

  case 148: /* CONTRACT_FIELD: "'evidence_retention'" "string literal" ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          { current_contract.evidence_retention=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 3288 "parser.tab.cc"
    break;

  case 149: /* CONTRACT_FIELD: "'claims_mode'" "'evidence_only'" ';'  */
#line 586 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.claims_mode="evidence_only"; }
#line 3294 "parser.tab.cc"
    break;

  case 150: /* BOUNDARY_LIST: BOUNDARY_LIST ',' BOUNDARY_NAME  */
#line 587 "scanner_parser/parser.yy"
                                               { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 3300 "parser.tab.cc"
    break;

  case 151: /* BOUNDARY_LIST: BOUNDARY_NAME  */
#line 587 "scanner_parser/parser.yy"
                                                                                                            { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 3306 "parser.tab.cc"
    break;

  case 152: /* $@5: %empty  */
#line 589 "scanner_parser/parser.yy"
                                                    { current_measure=GreenAIMeasurementData(); current_measure.workload=(yyvsp[-1].string_val); }
#line 3312 "parser.tab.cc"
    break;

  case 153: /* GREENAI_MEASUREMENT: "'greenai_measure'" "identifier" '{' $@5 MEASURE_FIELD_LIST '}' ';'  */
#line 589 "scanner_parser/parser.yy"
                                                                                                                                                          { (yyval.greenai_measure)=located(new AST_GREENAI_MEASUREMENT(current_measure), (yyloc)); }
#line 3318 "parser.tab.cc"
    break;

  case 156: /* MEASURE_FIELD: "identifier" "integer literal" ';'  */
#line 591 "scanner_parser/parser.yy"
                                          { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; string n=(yyvsp[-2].string_val); if(n=="inferences") current_measure.inferences=(yyvsp[-1].integer_token); else if(n=="watts") current_measure.watts=(yyvsp[-1].integer_token); else if(n=="seconds") current_measure.seconds=(yyvsp[-1].integer_token); }
#line 3324 "parser.tab.cc"
    break;

  case 157: /* MEASURE_FIELD: "identifier" "identifier" ';'  */
#line 591 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 3330 "parser.tab.cc"
    break;

  case 158: /* MEASURE_FIELD: "type identifier" "identifier" ';'  */
#line 591 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                           { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 3336 "parser.tab.cc"
    break;

  case 159: /* $@6: %empty  */
#line 594 "scanner_parser/parser.yy"
                                           { shorthand_begin_c3eco(C3EcoDeclarationKind::CertificationProfile, (yyvsp[-1].string_val)); }
#line 3342 "parser.tab.cc"
    break;

  case 160: /* C3ECO_DECLARATION: "'certification_profile'" "identifier" '{' $@6 C3ECO_FIELD_LIST '}' ';'  */
#line 594 "scanner_parser/parser.yy"
                                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3348 "parser.tab.cc"
    break;

  case 161: /* $@7: %empty  */
#line 595 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::Certification, (yyvsp[-1].string_val)); }
#line 3354 "parser.tab.cc"
    break;

  case 162: /* C3ECO_DECLARATION: "'certification'" "identifier" '{' $@7 C3ECO_FIELD_LIST '}' ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                                                                { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3360 "parser.tab.cc"
    break;

  case 163: /* $@8: %empty  */
#line 596 "scanner_parser/parser.yy"
                                     { shorthand_begin_c3eco(C3EcoDeclarationKind::FunctionalUnit, (yyvsp[-1].string_val)); }
#line 3366 "parser.tab.cc"
    break;

  case 164: /* C3ECO_DECLARATION: "'functional_unit'" "identifier" '{' $@8 C3ECO_FIELD_LIST '}' ';'  */
#line 596 "scanner_parser/parser.yy"
                                                                                                                                   { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3372 "parser.tab.cc"
    break;

  case 165: /* $@9: %empty  */
#line 597 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Workload, (yyvsp[-1].string_val)); }
#line 3378 "parser.tab.cc"
    break;

  case 166: /* C3ECO_DECLARATION: "'workload'" "identifier" '{' $@9 C3ECO_FIELD_LIST '}' ';'  */
#line 597 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3384 "parser.tab.cc"
    break;

  case 167: /* $@10: %empty  */
#line 598 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Boundary, (yyvsp[-1].string_val)); }
#line 3390 "parser.tab.cc"
    break;

  case 168: /* C3ECO_DECLARATION: "'boundary'" "identifier" '{' $@10 C3ECO_FIELD_LIST '}' ';'  */
#line 598 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3396 "parser.tab.cc"
    break;

  case 169: /* $@11: %empty  */
#line 599 "scanner_parser/parser.yy"
                                      { shorthand_begin_c3eco(C3EcoDeclarationKind::MeasurementPlan, (yyvsp[-1].string_val)); }
#line 3402 "parser.tab.cc"
    break;

  case 170: /* C3ECO_DECLARATION: "'measurement_plan'" "identifier" '{' $@11 C3ECO_FIELD_LIST '}' ';'  */
#line 599 "scanner_parser/parser.yy"
                                                                                                                                     { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3408 "parser.tab.cc"
    break;

  case 171: /* $@12: %empty  */
#line 600 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::AILifecycle, (yyvsp[-1].string_val)); }
#line 3414 "parser.tab.cc"
    break;

  case 172: /* C3ECO_DECLARATION: "'ai_lifecycle'" "identifier" '{' $@12 C3ECO_FIELD_LIST '}' ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3420 "parser.tab.cc"
    break;

  case 173: /* $@13: %empty  */
#line 601 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::RAGPipeline, (yyvsp[-1].string_val)); }
#line 3426 "parser.tab.cc"
    break;

  case 174: /* C3ECO_DECLARATION: "'rag_pipeline'" "identifier" '{' $@13 C3ECO_FIELD_LIST '}' ';'  */
#line 601 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3432 "parser.tab.cc"
    break;

  case 175: /* $@14: %empty  */
#line 602 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::TokenBudget, (yyvsp[-1].string_val)); }
#line 3438 "parser.tab.cc"
    break;

  case 176: /* C3ECO_DECLARATION: "'token_budget'" "identifier" '{' $@14 C3ECO_FIELD_LIST '}' ';'  */
#line 602 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3444 "parser.tab.cc"
    break;

  case 177: /* $@15: %empty  */
#line 603 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::ModelRouting, (yyvsp[-1].string_val)); }
#line 3450 "parser.tab.cc"
    break;

  case 178: /* C3ECO_DECLARATION: "'model_routing'" "identifier" '{' $@15 C3ECO_FIELD_LIST '}' ';'  */
#line 603 "scanner_parser/parser.yy"
                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3456 "parser.tab.cc"
    break;

  case 179: /* $@16: %empty  */
#line 604 "scanner_parser/parser.yy"
                                { shorthand_begin_c3eco(C3EcoDeclarationKind::Guardrails, (yyvsp[-1].string_val)); }
#line 3462 "parser.tab.cc"
    break;

  case 180: /* C3ECO_DECLARATION: "'guardrails'" "identifier" '{' $@16 C3ECO_FIELD_LIST '}' ';'  */
#line 604 "scanner_parser/parser.yy"
                                                                                                                          { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3468 "parser.tab.cc"
    break;

  case 183: /* C3ECO_FIELD: C3ECO_FIELD_NAME "string literal" ';'  */
#line 607 "scanner_parser/parser.yy"
                                          { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::String, shorthand_unquote((yyvsp[-1].string_val))); }
#line 3474 "parser.tab.cc"
    break;

  case 184: /* C3ECO_FIELD: C3ECO_FIELD_NAME C3ECO_IDENTIFIER_VALUE ';'  */
#line 608 "scanner_parser/parser.yy"
                                                  { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Identifier, (yyvsp[-1].string_val) == nullptr ? "" : std::string((yyvsp[-1].string_val))); }
#line 3480 "parser.tab.cc"
    break;

  case 185: /* C3ECO_FIELD: C3ECO_FIELD_NAME "integer literal" ';'  */
#line 609 "scanner_parser/parser.yy"
                                       { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Integer, std::to_string((yyvsp[-1].integer_token))); }
#line 3486 "parser.tab.cc"
    break;

  case 186: /* C3ECO_FIELD: C3ECO_FIELD_NAME "float literal" ';'  */
#line 610 "scanner_parser/parser.yy"
                                         { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Decimal, shorthand_decimal_text((yyvsp[-1].float_val))); }
#line 3492 "parser.tab.cc"
    break;

  case 187: /* C3ECO_FIELD: C3ECO_FIELD_NAME "'true'" ';'  */
#line 611 "scanner_parser/parser.yy"
                                { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "true"); }
#line 3498 "parser.tab.cc"
    break;

  case 188: /* C3ECO_FIELD: C3ECO_FIELD_NAME "'false'" ';'  */
#line 612 "scanner_parser/parser.yy"
                                 { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "false"); }
#line 3504 "parser.tab.cc"
    break;

  case 189: /* C3ECO_FIELD_NAME: IDENT_TOKEN  */
#line 614 "scanner_parser/parser.yy"
                  { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3510 "parser.tab.cc"
    break;

  case 190: /* C3ECO_FIELD_NAME: "'carbon_factor'"  */
#line 615 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"carbon_factor"; }
#line 3516 "parser.tab.cc"
    break;

  case 191: /* C3ECO_FIELD_NAME: "'fallback'"  */
#line 616 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3522 "parser.tab.cc"
    break;

  case 192: /* C3ECO_FIELD_NAME: "'quality_guardrail'"  */
#line 617 "scanner_parser/parser.yy"
                        { (yyval.string_val)=(char*)"quality_guardrail"; }
#line 3528 "parser.tab.cc"
    break;

  case 193: /* C3ECO_FIELD_NAME: "'functional_unit'"  */
#line 618 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(char*)"functional_unit"; }
#line 3534 "parser.tab.cc"
    break;

  case 194: /* C3ECO_FIELD_NAME: "'boundary'"  */
#line 619 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"boundary"; }
#line 3540 "parser.tab.cc"
    break;

  case 195: /* C3ECO_IDENTIFIER_VALUE: "identifier"  */
#line 622 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3546 "parser.tab.cc"
    break;

  case 196: /* C3ECO_IDENTIFIER_VALUE: BOUNDARY_NAME  */
#line 623 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3552 "parser.tab.cc"
    break;

  case 197: /* C3ECO_IDENTIFIER_VALUE: MQ_NAME  */
#line 624 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3558 "parser.tab.cc"
    break;

  case 198: /* C3ECO_IDENTIFIER_VALUE: DQ_NAME  */
#line 625 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3564 "parser.tab.cc"
    break;

  case 199: /* C3ECO_IDENTIFIER_VALUE: "'location'"  */
#line 626 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"location"; }
#line 3570 "parser.tab.cc"
    break;

  case 200: /* C3ECO_IDENTIFIER_VALUE: "'evidence_only'"  */
#line 627 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"evidence_only"; }
#line 3576 "parser.tab.cc"
    break;

  case 201: /* C3ECO_IDENTIFIER_VALUE: "'fallback'"  */
#line 628 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3582 "parser.tab.cc"
    break;

  case 202: /* FORMAT_NAME: "'onnx'"  */
#line 630 "scanner_parser/parser.yy"
                  {(yyval.string_val)=(char*)"onnx";}
#line 3588 "parser.tab.cc"
    break;

  case 203: /* FORMAT_NAME: "'engine'"  */
#line 630 "scanner_parser/parser.yy"
                                               {(yyval.string_val)=(char*)"engine";}
#line 3594 "parser.tab.cc"
    break;

  case 204: /* FORMAT_NAME: "'torchscript'"  */
#line 630 "scanner_parser/parser.yy"
                                                                                   {(yyval.string_val)=(char*)"torchscript";}
#line 3600 "parser.tab.cc"
    break;

  case 205: /* FORMAT_NAME: "'openvino_ir'"  */
#line 630 "scanner_parser/parser.yy"
                                                                                                                            {(yyval.string_val)=(char*)"openvino_ir";}
#line 3606 "parser.tab.cc"
    break;

  case 206: /* FORMAT_NAME: "'gguf'"  */
#line 630 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"gguf";}
#line 3612 "parser.tab.cc"
    break;

  case 207: /* PRECISION_NAME: "'int8'"  */
#line 631 "scanner_parser/parser.yy"
                     {(yyval.string_val)=(char*)"int8";}
#line 3618 "parser.tab.cc"
    break;

  case 208: /* PRECISION_NAME: "'uint8'"  */
#line 631 "scanner_parser/parser.yy"
                                                 {(yyval.string_val)=(char*)"uint8";}
#line 3624 "parser.tab.cc"
    break;

  case 209: /* PRECISION_NAME: "'int4'"  */
#line 631 "scanner_parser/parser.yy"
                                                                             {(yyval.string_val)=(char*)"int4";}
#line 3630 "parser.tab.cc"
    break;

  case 210: /* PRECISION_NAME: "'int32'"  */
#line 631 "scanner_parser/parser.yy"
                                                                                                         {(yyval.string_val)=(char*)"int32";}
#line 3636 "parser.tab.cc"
    break;

  case 211: /* PRECISION_NAME: "'int64'"  */
#line 631 "scanner_parser/parser.yy"
                                                                                                                                      {(yyval.string_val)=(char*)"int64";}
#line 3642 "parser.tab.cc"
    break;

  case 212: /* PRECISION_NAME: "'bool'"  */
#line 631 "scanner_parser/parser.yy"
                                                                                                                                                                  {(yyval.string_val)=(char*)"bool";}
#line 3648 "parser.tab.cc"
    break;

  case 213: /* PRECISION_NAME: "'fp16'"  */
#line 631 "scanner_parser/parser.yy"
                                                                                                                                                                                             {(yyval.string_val)=(char*)"fp16";}
#line 3654 "parser.tab.cc"
    break;

  case 214: /* PRECISION_NAME: "'fp32'"  */
#line 631 "scanner_parser/parser.yy"
                                                                                                                                                                                                                        {(yyval.string_val)=(char*)"fp32";}
#line 3660 "parser.tab.cc"
    break;

  case 215: /* PRECISION_NAME: "'bf16'"  */
#line 631 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                   {(yyval.string_val)=(char*)"bf16";}
#line 3666 "parser.tab.cc"
    break;

  case 216: /* PRECISION_NAME: "'fp64'"  */
#line 631 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                              {(yyval.string_val)=(char*)"fp64";}
#line 3672 "parser.tab.cc"
    break;

  case 217: /* PRECISION_NAME: "'float'"  */
#line 631 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                          {(yyval.string_val)=(char*)"float";}
#line 3678 "parser.tab.cc"
    break;

  case 218: /* BACKEND_NAME: "'tensorrt'"  */
#line 632 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"tensorrt";}
#line 3684 "parser.tab.cc"
    break;

  case 219: /* BACKEND_NAME: "'onnxruntime_tensorrt'"  */
#line 632 "scanner_parser/parser.yy"
                                                                      {(yyval.string_val)=(char*)"onnxruntime_tensorrt";}
#line 3690 "parser.tab.cc"
    break;

  case 220: /* BACKEND_NAME: "'onnxruntime_cuda'"  */
#line 632 "scanner_parser/parser.yy"
                                                                                                                             {(yyval.string_val)=(char*)"onnxruntime_cuda";}
#line 3696 "parser.tab.cc"
    break;

  case 221: /* BACKEND_NAME: "'onnxruntime_cpu'"  */
#line 632 "scanner_parser/parser.yy"
                                                                                                                                                                               {(yyval.string_val)=(char*)"onnxruntime_cpu";}
#line 3702 "parser.tab.cc"
    break;

  case 222: /* BACKEND_NAME: "'openvino'"  */
#line 632 "scanner_parser/parser.yy"
                                                                                                                                                                                                                         {(yyval.string_val)=(char*)"openvino";}
#line 3708 "parser.tab.cc"
    break;

  case 223: /* BACKEND_NAME: "'libtorch'"  */
#line 632 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                            {(yyval.string_val)=(char*)"libtorch";}
#line 3714 "parser.tab.cc"
    break;

  case 224: /* BACKEND_NAME: "'llamacpp'"  */
#line 632 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                               {(yyval.string_val)=(char*)"llamacpp";}
#line 3720 "parser.tab.cc"
    break;

  case 225: /* BACKEND_NAME: "'fallback'"  */
#line 632 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                  {(yyval.string_val)=(char*)"fallback";}
#line 3726 "parser.tab.cc"
    break;

  case 226: /* MQ_NAME: "'MQ1'"  */
#line 633 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"MQ1";}
#line 3732 "parser.tab.cc"
    break;

  case 227: /* MQ_NAME: "'MQ2'"  */
#line 633 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"MQ2";}
#line 3738 "parser.tab.cc"
    break;

  case 228: /* MQ_NAME: "'MQ3'"  */
#line 633 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"MQ3";}
#line 3744 "parser.tab.cc"
    break;

  case 229: /* MQ_NAME: "'MQ4'"  */
#line 633 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"MQ4";}
#line 3750 "parser.tab.cc"
    break;

  case 230: /* DQ_NAME: "'DQ1'"  */
#line 634 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"DQ1";}
#line 3756 "parser.tab.cc"
    break;

  case 231: /* DQ_NAME: "'DQ2'"  */
#line 634 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"DQ2";}
#line 3762 "parser.tab.cc"
    break;

  case 232: /* DQ_NAME: "'DQ3'"  */
#line 634 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"DQ3";}
#line 3768 "parser.tab.cc"
    break;

  case 233: /* DQ_NAME: "'DQ4'"  */
#line 634 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"DQ4";}
#line 3774 "parser.tab.cc"
    break;

  case 234: /* BOUNDARY_NAME: "'compute'"  */
#line 635 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"compute";}
#line 3780 "parser.tab.cc"
    break;

  case 235: /* BOUNDARY_NAME: "'accelerator'"  */
#line 635 "scanner_parser/parser.yy"
                                                            {(yyval.string_val)=(char*)"accelerator";}
#line 3786 "parser.tab.cc"
    break;

  case 236: /* BOUNDARY_NAME: "'storage'"  */
#line 635 "scanner_parser/parser.yy"
                                                                                                 {(yyval.string_val)=(char*)"storage";}
#line 3792 "parser.tab.cc"
    break;

  case 237: /* BOUNDARY_NAME: "'network'"  */
#line 635 "scanner_parser/parser.yy"
                                                                                                                                  {(yyval.string_val)=(char*)"network";}
#line 3798 "parser.tab.cc"
    break;

  case 238: /* BOUNDARY_NAME: "'ci_cd'"  */
#line 635 "scanner_parser/parser.yy"
                                                                                                                                                                 {(yyval.string_val)=(char*)"ci_cd";}
#line 3804 "parser.tab.cc"
    break;

  case 239: /* BOUNDARY_NAME: "'thirdparty'"  */
#line 635 "scanner_parser/parser.yy"
                                                                                                                                                                                                   {(yyval.string_val)=(char*)"thirdparty";}
#line 3810 "parser.tab.cc"
    break;

  case 240: /* AI_INFER_RULE: "'ai_infer'" '(' "string literal" ',' "string literal" ',' "string literal" ')'  */
#line 637 "scanner_parser/parser.yy"
                                                                                             {
    if ((string((yyvsp[-7].string_val))!="ai_infer" && string((yyvsp[-7].string_val))!="aiinfer")) {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedAIInferBuiltin,
                                    "expected ai_infer builtin", (yyloc));
        YYERROR;
    }
    (yyval.ai_infer)=located(new AST_AI_INFER_RULE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),string((yyvsp[-1].string_val))), (yyloc));
}
#line 3823 "parser.tab.cc"
    break;

  case 241: /* GREENAI_REPORT_RULE: "'greenai'" '(' "string literal" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')'  */
#line 646 "scanner_parser/parser.yy"
                                                                                                                               {
    if (string((yyvsp[-9].string_val))!="greenai") {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedGreenAIReportBuiltin,
                                    "expected greenai report builtin", (yyloc));
        YYERROR;
    }
    (yyval.greenai_report)=located(new AST_GREENAI_REPORT_RULE(string((yyvsp[-7].string_val)),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc));
}
#line 3836 "parser.tab.cc"
    break;

  case 242: /* EXPRESSION_RULE: EXPRESSION_RULE '+' EXPRESSION_RULE  */
#line 656 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"+"), (yyloc)); }
#line 3842 "parser.tab.cc"
    break;

  case 243: /* EXPRESSION_RULE: EXPRESSION_RULE '-' EXPRESSION_RULE  */
#line 657 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"-"), (yyloc)); }
#line 3848 "parser.tab.cc"
    break;

  case 244: /* EXPRESSION_RULE: EXPRESSION_RULE '*' EXPRESSION_RULE  */
#line 658 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"*"), (yyloc)); }
#line 3854 "parser.tab.cc"
    break;

  case 245: /* EXPRESSION_RULE: EXPRESSION_RULE '/' EXPRESSION_RULE  */
#line 659 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"/"), (yyloc)); }
#line 3860 "parser.tab.cc"
    break;

  case 246: /* EXPRESSION_RULE: EXPRESSION_RULE '%' EXPRESSION_RULE  */
#line 660 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"%"), (yyloc)); }
#line 3866 "parser.tab.cc"
    break;

  case 247: /* EXPRESSION_RULE: EXPRESSION_RULE "'<'" EXPRESSION_RULE  */
#line 661 "scanner_parser/parser.yy"
                                           { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<"), (yyloc)); }
#line 3872 "parser.tab.cc"
    break;

  case 248: /* EXPRESSION_RULE: EXPRESSION_RULE "'<='" EXPRESSION_RULE  */
#line 662 "scanner_parser/parser.yy"
                                                    { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<="), (yyloc)); }
#line 3878 "parser.tab.cc"
    break;

  case 249: /* EXPRESSION_RULE: EXPRESSION_RULE "'>'" EXPRESSION_RULE  */
#line 663 "scanner_parser/parser.yy"
                                              { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">"), (yyloc)); }
#line 3884 "parser.tab.cc"
    break;

  case 250: /* EXPRESSION_RULE: EXPRESSION_RULE "'>='" EXPRESSION_RULE  */
#line 664 "scanner_parser/parser.yy"
                                                       { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">="), (yyloc)); }
#line 3890 "parser.tab.cc"
    break;

  case 251: /* EXPRESSION_RULE: EXPRESSION_RULE "'=='" EXPRESSION_RULE  */
#line 665 "scanner_parser/parser.yy"
                                            { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"=="), (yyloc)); }
#line 3896 "parser.tab.cc"
    break;

  case 252: /* EXPRESSION_RULE: EXPRESSION_RULE "'!='" EXPRESSION_RULE  */
#line 666 "scanner_parser/parser.yy"
                                                { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"!="), (yyloc)); }
#line 3902 "parser.tab.cc"
    break;

  case 253: /* EXPRESSION_RULE: EXPRESSION_RULE "'||'" EXPRESSION_RULE  */
#line 667 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"||"), (yyloc)); }
#line 3908 "parser.tab.cc"
    break;

  case 254: /* EXPRESSION_RULE: EXPRESSION_RULE "'&&'" EXPRESSION_RULE  */
#line 668 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"&&"), (yyloc)); }
#line 3914 "parser.tab.cc"
    break;

  case 255: /* EXPRESSION_RULE: '-' EXPRESSION_RULE  */
#line 669 "scanner_parser/parser.yy"
                                       {
        auto &pending = shorthand_pending_int32_min_literals();
        bool consumed_int32_min = false;
        for (auto it = pending.begin(); it != pending.end(); ++it) {
            if (it->first == (yyvsp[0].expression)) {
                pending.erase(it);
                consumed_int32_min = true;
                break;
            }
        }
        if (consumed_int32_min) {
            (yyval.expression) = located((yyvsp[0].expression), (yyloc));
        } else {
            (yyval.expression) = located(new AST_UNARY_EXPRESSION_RULE((yyvsp[0].expression),"-"), (yyloc));
        }
    }
#line 3935 "parser.tab.cc"
    break;

  case 256: /* EXPRESSION_RULE: '(' EXPRESSION_RULE ')'  */
#line 685 "scanner_parser/parser.yy"
                              { (yyval.expression)=(yyvsp[-1].expression); located((yyval.expression), (yyloc)); }
#line 3941 "parser.tab.cc"
    break;

  case 257: /* EXPRESSION_RULE: "identifier" '(' EXPRESSION_LIST_OPT ')'  */
#line 686 "scanner_parser/parser.yy"
                                             { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3947 "parser.tab.cc"
    break;

  case 258: /* EXPRESSION_RULE: "identifier" '.' "identifier" '(' EXPRESSION_LIST_OPT ')'  */
#line 687 "scanner_parser/parser.yy"
                                                            { (yyval.expression)=located(new AST_MEMBER_CALL_EXPRESSION(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3953 "parser.tab.cc"
    break;

  case 259: /* EXPRESSION_RULE: VARIABLE_RULE  */
#line 688 "scanner_parser/parser.yy"
                    { (yyval.expression)=(yyvsp[0].variable); }
#line 3959 "parser.tab.cc"
    break;

  case 260: /* EXPRESSION_RULE: "integer literal"  */
#line 689 "scanner_parser/parser.yy"
                  {
        if ((yyvsp[0].integer_token).overflows_int32) {
            shorthand_reject_int32_overflow((yyvsp[0].integer_token), (yylsp[0]));
            YYERROR;
        }
        AST_LITERAL *lit = located(new AST_LITERAL((yyvsp[0].integer_token)), (yyloc));
        if ((yyvsp[0].integer_token).exceeds_int32_max) {
            shorthand_pending_int32_min_literals().push_back({lit, (yyloc)});
        }
        (yyval.expression) = lit;
    }
#line 3975 "parser.tab.cc"
    break;

  case 261: /* EXPRESSION_RULE: "float literal"  */
#line 700 "scanner_parser/parser.yy"
                    { (yyval.expression)=located(new AST_FLOAT_LITERAL((yyvsp[0].float_val)), (yyloc)); }
#line 3981 "parser.tab.cc"
    break;

  case 262: /* EXPRESSION_RULE: "string literal"  */
#line 701 "scanner_parser/parser.yy"
                     { (yyval.expression)=located(new AST_STRING_LITERAL(string((yyvsp[0].string_val))), (yyloc)); }
#line 3987 "parser.tab.cc"
    break;

  case 263: /* EXPRESSION_RULE: "'true'"  */
#line 702 "scanner_parser/parser.yy"
           { (yyval.expression)=located(new AST_BOOL_LITERAL(true), (yyloc)); }
#line 3993 "parser.tab.cc"
    break;

  case 264: /* EXPRESSION_RULE: "'false'"  */
#line 703 "scanner_parser/parser.yy"
            { (yyval.expression)=located(new AST_BOOL_LITERAL(false), (yyloc)); }
#line 3999 "parser.tab.cc"
    break;

  case 265: /* EXPRESSION_LIST_OPT: EXPRESSION_LIST_RULE  */
#line 706 "scanner_parser/parser.yy"
                           { (yyval.expression_list)=(yyvsp[0].expression_list); }
#line 4005 "parser.tab.cc"
    break;

  case 266: /* EXPRESSION_LIST_OPT: %empty  */
#line 707 "scanner_parser/parser.yy"
             { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); }
#line 4011 "parser.tab.cc"
    break;

  case 267: /* EXPRESSION_LIST_RULE: EXPRESSION_LIST_RULE ',' EXPRESSION_RULE  */
#line 710 "scanner_parser/parser.yy"
                                               { (yyval.expression_list)=(yyvsp[-2].expression_list); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 4017 "parser.tab.cc"
    break;

  case 268: /* EXPRESSION_LIST_RULE: EXPRESSION_RULE  */
#line 711 "scanner_parser/parser.yy"
                      { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 4023 "parser.tab.cc"
    break;

  case 269: /* VARIABLE_RULE: "identifier"  */
#line 714 "scanner_parser/parser.yy"
                 { (yyval.variable)=located(new AST_SIMPLE_VARIABLE(string((yyvsp[0].string_val))), (yyloc)); }
#line 4029 "parser.tab.cc"
    break;

  case 270: /* VARIABLE_RULE: "identifier" '[' EXPRESSION_RULE ']'  */
#line 715 "scanner_parser/parser.yy"
                                         { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 4035 "parser.tab.cc"
    break;

  case 271: /* VARIABLE_RULE: "identifier" '.' "identifier"  */
#line 716 "scanner_parser/parser.yy"
                                { (yyval.variable)=located(new AST_MEMBER_VARIABLE(string((yyvsp[-2].string_val)),string((yyvsp[0].string_val))), (yyloc)); }
#line 4041 "parser.tab.cc"
    break;

  case 272: /* VARIABLE_RULE: "identifier" '.' "identifier" '[' EXPRESSION_RULE ']'  */
#line 717 "scanner_parser/parser.yy"
                                                        { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 4047 "parser.tab.cc"
    break;

  case 273: /* READ_VARIABLE_LIST_RULE: READ_VARIABLE_LIST_RULE ',' VARIABLE_RULE  */
#line 720 "scanner_parser/parser.yy"
                                                { (yyval.read_statement)=(yyvsp[-2].read_statement); (yyval.read_statement)->push_back((yyvsp[0].variable)); located((yyval.read_statement), (yyloc)); }
#line 4053 "parser.tab.cc"
    break;

  case 274: /* READ_VARIABLE_LIST_RULE: VARIABLE_RULE  */
#line 721 "scanner_parser/parser.yy"
                    { (yyval.read_statement)=located(new AST_READ_RULE(), (yyloc)); (yyval.read_statement)->push_back((yyvsp[0].variable)); }
#line 4059 "parser.tab.cc"
    break;

  case 275: /* PRINT_VARIABLE_LIST_RULE: PRINT_VARIABLE_LIST_RULE ',' EXPRESSION_RULE  */
#line 724 "scanner_parser/parser.yy"
                                                   { (yyval.print_statement)=(yyvsp[-2].print_statement); (yyval.print_statement)->push_back((yyvsp[0].expression)); located((yyval.print_statement), (yyloc)); }
#line 4065 "parser.tab.cc"
    break;

  case 276: /* PRINT_VARIABLE_LIST_RULE: EXPRESSION_RULE  */
#line 725 "scanner_parser/parser.yy"
                      { (yyval.print_statement)=located(new AST_PRINT_RULE(), (yyloc)); (yyval.print_statement)->push_back((yyvsp[0].expression)); }
#line 4071 "parser.tab.cc"
    break;


#line 4075 "parser.tab.cc"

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

#line 727 "scanner_parser/parser.yy"


void yyerror(char const *s) {
    if (shorthand::parser::hasParserGuardFailure()) {
        return;
    }
    shorthand_parser_diagnostic(shorthand::diagnostics::ParserSyntaxError, s, yylloc);
}
