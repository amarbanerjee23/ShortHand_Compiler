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
  YYSYMBOL_20_ = 20,                       /* '!'  */
  YYSYMBOL_STRING_LITERAL = 21,            /* "string literal"  */
  YYSYMBOL_IDENTIFIER = 22,                /* "identifier"  */
  YYSYMBOL_TYPE_IDENTIFIER = 23,           /* "type identifier"  */
  YYSYMBOL_AI_INFER_BUILTIN = 24,          /* "'ai_infer'"  */
  YYSYMBOL_GREENAI_REPORT_BUILTIN = 25,    /* "'greenai'"  */
  YYSYMBOL_INT_LITERAL = 26,               /* "integer literal"  */
  YYSYMBOL_FLOAT_LITERAL = 27,             /* "float literal"  */
  YYSYMBOL_READ = 28,                      /* "'read'"  */
  YYSYMBOL_PRINT = 29,                     /* "'print'"  */
  YYSYMBOL_GOTO = 30,                      /* "'goto'"  */
  YYSYMBOL_BREAK = 31,                     /* "'break'"  */
  YYSYMBOL_WHILE = 32,                     /* "'while'"  */
  YYSYMBOL_LOOP = 33,                      /* "'loop'"  */
  YYSYMBOL_ELSE = 34,                      /* "'else'"  */
  YYSYMBOL_IF = 35,                        /* "'if'"  */
  YYSYMBOL_DEF = 36,                       /* "'def'"  */
  YYSYMBOL_LOAD_TENSOR = 37,               /* "'load_tensor'"  */
  YYSYMBOL_INT = 38,                       /* "'int'"  */
  YYSYMBOL_FLOAT = 39,                     /* "'float'"  */
  YYSYMBOL_STRING = 40,                    /* "'string'"  */
  YYSYMBOL_VOID = 41,                      /* "'void'"  */
  YYSYMBOL_BOOL = 42,                      /* "'bool'"  */
  YYSYMBOL_DOUBLE = 43,                    /* "'double'"  */
  YYSYMBOL_RETURN = 44,                    /* "'return'"  */
  YYSYMBOL_CONTINUE = 45,                  /* "'continue'"  */
  YYSYMBOL_TRUE = 46,                      /* "'true'"  */
  YYSYMBOL_FALSE = 47,                     /* "'false'"  */
  YYSYMBOL_INT_CAST = 48,                  /* INT_CAST  */
  YYSYMBOL_FLOAT_CAST = 49,                /* FLOAT_CAST  */
  YYSYMBOL_RECORD = 50,                    /* "'record'"  */
  YYSYMBOL_ENUM = 51,                      /* "'enum'"  */
  YYSYMBOL_OPTION = 52,                    /* "'option'"  */
  YYSYMBOL_RESULT = 53,                    /* "'result'"  */
  YYSYMBOL_SLICE = 54,                     /* "'slice'"  */
  YYSYMBOL_PACKAGE = 55,                   /* "'package'"  */
  YYSYMBOL_MODULE = 56,                    /* "'module'"  */
  YYSYMBOL_IMPORT = 57,                    /* "'import'"  */
  YYSYMBOL_AS = 58,                        /* "'as'"  */
  YYSYMBOL_MODEL = 59,                     /* "'model'"  */
  YYSYMBOL_FORMAT = 60,                    /* "'format'"  */
  YYSYMBOL_PATH = 61,                      /* "'path'"  */
  YYSYMBOL_TASK = 62,                      /* "'task'"  */
  YYSYMBOL_PRECISION = 63,                 /* "'precision'"  */
  YYSYMBOL_INPUT_SHAPE = 64,               /* "'input_shape'"  */
  YYSYMBOL_OUTPUT_SHAPE = 65,              /* "'output_shape'"  */
  YYSYMBOL_BACKEND_PREFERENCE = 66,        /* "'backend_preference'"  */
  YYSYMBOL_COMPACT = 67,                   /* "'compact'"  */
  YYSYMBOL_QUALITY_GUARDRAIL = 68,         /* "'quality_guardrail'"  */
  YYSYMBOL_GREENAI_CONTRACT_T = 69,        /* "'greenai_contract'"  */
  YYSYMBOL_FUNCTIONAL_UNIT = 70,           /* "'functional_unit'"  */
  YYSYMBOL_SUCCESS_CRITERIA = 71,          /* "'success_criteria'"  */
  YYSYMBOL_BOUNDARY = 72,                  /* "'boundary'"  */
  YYSYMBOL_MEASUREMENT_QUALITY = 73,       /* "'measurement_quality'"  */
  YYSYMBOL_DATA_QUALITY = 74,              /* "'data_quality'"  */
  YYSYMBOL_CARBON_FACTOR = 75,             /* "'carbon_factor'"  */
  YYSYMBOL_ENERGY_BUDGET_J = 76,           /* "'energy_budget_j'"  */
  YYSYMBOL_CARBON_BUDGET_GCO2E = 77,       /* "'carbon_budget_gco2e'"  */
  YYSYMBOL_EVIDENCE_RETENTION = 78,        /* "'evidence_retention'"  */
  YYSYMBOL_CLAIMS_MODE = 79,               /* "'claims_mode'"  */
  YYSYMBOL_EVIDENCE_ONLY = 80,             /* "'evidence_only'"  */
  YYSYMBOL_GREENAI_MEASURE = 81,           /* "'greenai_measure'"  */
  YYSYMBOL_INFER = 82,                     /* "'infer'"  */
  YYSYMBOL_TENSOR = 83,                    /* "'tensor'"  */
  YYSYMBOL_CERTIFICATION_PROFILE = 84,     /* "'certification_profile'"  */
  YYSYMBOL_CERTIFICATION = 85,             /* "'certification'"  */
  YYSYMBOL_WORKLOAD = 86,                  /* "'workload'"  */
  YYSYMBOL_MEASUREMENT_PLAN = 87,          /* "'measurement_plan'"  */
  YYSYMBOL_AI_LIFECYCLE = 88,              /* "'ai_lifecycle'"  */
  YYSYMBOL_RAG_PIPELINE = 89,              /* "'rag_pipeline'"  */
  YYSYMBOL_TOKEN_BUDGET = 90,              /* "'token_budget'"  */
  YYSYMBOL_MODEL_ROUTING = 91,             /* "'model_routing'"  */
  YYSYMBOL_GUARDRAILS = 92,                /* "'guardrails'"  */
  YYSYMBOL_INT8 = 93,                      /* "'int8'"  */
  YYSYMBOL_UINT8 = 94,                     /* "'uint8'"  */
  YYSYMBOL_INT32 = 95,                     /* "'int32'"  */
  YYSYMBOL_INT64 = 96,                     /* "'int64'"  */
  YYSYMBOL_FP16 = 97,                      /* "'fp16'"  */
  YYSYMBOL_FP32 = 98,                      /* "'fp32'"  */
  YYSYMBOL_BF16 = 99,                      /* "'bf16'"  */
  YYSYMBOL_INT4 = 100,                     /* "'int4'"  */
  YYSYMBOL_FP64 = 101,                     /* "'fp64'"  */
  YYSYMBOL_ONNX = 102,                     /* "'onnx'"  */
  YYSYMBOL_ENGINE = 103,                   /* "'engine'"  */
  YYSYMBOL_TORCHSCRIPT = 104,              /* "'torchscript'"  */
  YYSYMBOL_OPENVINO_IR = 105,              /* "'openvino_ir'"  */
  YYSYMBOL_GGUF = 106,                     /* "'gguf'"  */
  YYSYMBOL_TENSORRT = 107,                 /* "'tensorrt'"  */
  YYSYMBOL_ONNXRUNTIME_TENSORRT = 108,     /* "'onnxruntime_tensorrt'"  */
  YYSYMBOL_ONNXRUNTIME_CUDA = 109,         /* "'onnxruntime_cuda'"  */
  YYSYMBOL_ONNXRUNTIME_CPU = 110,          /* "'onnxruntime_cpu'"  */
  YYSYMBOL_OPENVINO = 111,                 /* "'openvino'"  */
  YYSYMBOL_LIBTORCH = 112,                 /* "'libtorch'"  */
  YYSYMBOL_LLAMACPP = 113,                 /* "'llamacpp'"  */
  YYSYMBOL_FALLBACK = 114,                 /* "'fallback'"  */
  YYSYMBOL_MQ1 = 115,                      /* "'MQ1'"  */
  YYSYMBOL_MQ2 = 116,                      /* "'MQ2'"  */
  YYSYMBOL_MQ3 = 117,                      /* "'MQ3'"  */
  YYSYMBOL_MQ4 = 118,                      /* "'MQ4'"  */
  YYSYMBOL_DQ1 = 119,                      /* "'DQ1'"  */
  YYSYMBOL_DQ2 = 120,                      /* "'DQ2'"  */
  YYSYMBOL_DQ3 = 121,                      /* "'DQ3'"  */
  YYSYMBOL_DQ4 = 122,                      /* "'DQ4'"  */
  YYSYMBOL_LOCATION = 123,                 /* "'location'"  */
  YYSYMBOL_CI_CD = 124,                    /* "'ci_cd'"  */
  YYSYMBOL_THIRDPARTY = 125,               /* "'thirdparty'"  */
  YYSYMBOL_ACCELERATOR = 126,              /* "'accelerator'"  */
  YYSYMBOL_COMPUTE = 127,                  /* "'compute'"  */
  YYSYMBOL_STORAGE = 128,                  /* "'storage'"  */
  YYSYMBOL_NETWORK = 129,                  /* "'network'"  */
  YYSYMBOL_130_ = 130,                     /* ';'  */
  YYSYMBOL_131_ = 131,                     /* '.'  */
  YYSYMBOL_132_ = 132,                     /* '('  */
  YYSYMBOL_133_ = 133,                     /* ')'  */
  YYSYMBOL_134_ = 134,                     /* '{'  */
  YYSYMBOL_135_ = 135,                     /* '}'  */
  YYSYMBOL_136_ = 136,                     /* ','  */
  YYSYMBOL_137_ = 137,                     /* '['  */
  YYSYMBOL_138_ = 138,                     /* ']'  */
  YYSYMBOL_139_ = 139,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 140,                 /* $accept  */
  YYSYMBOL_PROGRAMME_RULE = 141,           /* PROGRAMME_RULE  */
  YYSYMBOL_MODULE_PREAMBLE_RULE = 142,     /* MODULE_PREAMBLE_RULE  */
  YYSYMBOL_PACKAGE_DECLARATION = 143,      /* PACKAGE_DECLARATION  */
  YYSYMBOL_MODULE_DECLARATION = 144,       /* MODULE_DECLARATION  */
  YYSYMBOL_IMPORT_DECLARATION = 145,       /* IMPORT_DECLARATION  */
  YYSYMBOL_IDENT_TOKEN = 146,              /* IDENT_TOKEN  */
  YYSYMBOL_MODULE_PATH = 147,              /* MODULE_PATH  */
  YYSYMBOL_IMPORT_ALIAS_OPT = 148,         /* IMPORT_ALIAS_OPT  */
  YYSYMBOL_FUNCTION_LIST_RULE = 149,       /* FUNCTION_LIST_RULE  */
  YYSYMBOL_FUNCTION_RULE = 150,            /* FUNCTION_RULE  */
  YYSYMBOL_FUNCTION_PARAMETER_LIST_RULE = 151, /* FUNCTION_PARAMETER_LIST_RULE  */
  YYSYMBOL_DECLARATION_STATEMENT_LIST_RULE = 152, /* DECLARATION_STATEMENT_LIST_RULE  */
  YYSYMBOL_ShortType = 153,                /* ShortType  */
  YYSYMBOL_COMPOSITE_TYPE_DECLARATION = 154, /* COMPOSITE_TYPE_DECLARATION  */
  YYSYMBOL_155_1 = 155,                    /* $@1  */
  YYSYMBOL_156_2 = 156,                    /* $@2  */
  YYSYMBOL_RECORD_FIELD_LIST = 157,        /* RECORD_FIELD_LIST  */
  YYSYMBOL_RECORD_FIELD = 158,             /* RECORD_FIELD  */
  YYSYMBOL_ENUM_VARIANT_LIST = 159,        /* ENUM_VARIANT_LIST  */
  YYSYMBOL_ENUM_VARIANT = 160,             /* ENUM_VARIANT  */
  YYSYMBOL_DECLARATION_STATEMENT_RULE = 161, /* DECLARATION_STATEMENT_RULE  */
  YYSYMBOL_DECLARATION_VARIABLE_LIST_RULE = 162, /* DECLARATION_VARIABLE_LIST_RULE  */
  YYSYMBOL_LOGIC_BLOCK = 163,              /* LOGIC_BLOCK  */
  YYSYMBOL_TOP_LEVEL_STATEMENT_LIST_RULE = 164, /* TOP_LEVEL_STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_BLOCK_RULE = 165,     /* STATEMENT_BLOCK_RULE  */
  YYSYMBOL_STATEMENT_LIST_RULE = 166,      /* STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_RULE = 167,           /* STATEMENT_RULE  */
  YYSYMBOL_EXECUTABLE_STATEMENT_RULE = 168, /* EXECUTABLE_STATEMENT_RULE  */
  YYSYMBOL_RETURN_STATEMENT = 169,         /* RETURN_STATEMENT  */
  YYSYMBOL_INFER_STATEMENT = 170,          /* INFER_STATEMENT  */
  YYSYMBOL_INFER_TENSOR_LIST = 171,        /* INFER_TENSOR_LIST  */
  YYSYMBOL_INFER_MULTI_TENSOR_LIST = 172,  /* INFER_MULTI_TENSOR_LIST  */
  YYSYMBOL_INFER_OUTPUT_LIST = 173,        /* INFER_OUTPUT_LIST  */
  YYSYMBOL_LOAD_TENSOR_STATEMENT = 174,    /* LOAD_TENSOR_STATEMENT  */
  YYSYMBOL_TENSOR_DECLARATION = 175,       /* TENSOR_DECLARATION  */
  YYSYMBOL_TENSOR_INITIALIZER = 176,       /* TENSOR_INITIALIZER  */
  YYSYMBOL_TENSOR_VALUES = 177,            /* TENSOR_VALUES  */
  YYSYMBOL_TENSOR_NUMBER = 178,            /* TENSOR_NUMBER  */
  YYSYMBOL_MODEL_DECLARATION = 179,        /* MODEL_DECLARATION  */
  YYSYMBOL_180_3 = 180,                    /* $@3  */
  YYSYMBOL_MODEL_FIELD_LIST = 181,         /* MODEL_FIELD_LIST  */
  YYSYMBOL_MODEL_FIELD = 182,              /* MODEL_FIELD  */
  YYSYMBOL_BACKEND_LIST = 183,             /* BACKEND_LIST  */
  YYSYMBOL_GREENAI_CONTRACT = 184,         /* GREENAI_CONTRACT  */
  YYSYMBOL_185_4 = 185,                    /* $@4  */
  YYSYMBOL_CONTRACT_FIELD_LIST = 186,      /* CONTRACT_FIELD_LIST  */
  YYSYMBOL_CONTRACT_FIELD = 187,           /* CONTRACT_FIELD  */
  YYSYMBOL_BOUNDARY_LIST = 188,            /* BOUNDARY_LIST  */
  YYSYMBOL_GREENAI_MEASUREMENT = 189,      /* GREENAI_MEASUREMENT  */
  YYSYMBOL_190_5 = 190,                    /* $@5  */
  YYSYMBOL_MEASURE_FIELD_LIST = 191,       /* MEASURE_FIELD_LIST  */
  YYSYMBOL_MEASURE_FIELD = 192,            /* MEASURE_FIELD  */
  YYSYMBOL_C3ECO_DECLARATION = 193,        /* C3ECO_DECLARATION  */
  YYSYMBOL_194_6 = 194,                    /* $@6  */
  YYSYMBOL_195_7 = 195,                    /* $@7  */
  YYSYMBOL_196_8 = 196,                    /* $@8  */
  YYSYMBOL_197_9 = 197,                    /* $@9  */
  YYSYMBOL_198_10 = 198,                   /* $@10  */
  YYSYMBOL_199_11 = 199,                   /* $@11  */
  YYSYMBOL_200_12 = 200,                   /* $@12  */
  YYSYMBOL_201_13 = 201,                   /* $@13  */
  YYSYMBOL_202_14 = 202,                   /* $@14  */
  YYSYMBOL_203_15 = 203,                   /* $@15  */
  YYSYMBOL_204_16 = 204,                   /* $@16  */
  YYSYMBOL_C3ECO_FIELD_LIST = 205,         /* C3ECO_FIELD_LIST  */
  YYSYMBOL_C3ECO_FIELD = 206,              /* C3ECO_FIELD  */
  YYSYMBOL_C3ECO_FIELD_NAME = 207,         /* C3ECO_FIELD_NAME  */
  YYSYMBOL_C3ECO_IDENTIFIER_VALUE = 208,   /* C3ECO_IDENTIFIER_VALUE  */
  YYSYMBOL_FORMAT_NAME = 209,              /* FORMAT_NAME  */
  YYSYMBOL_PRECISION_NAME = 210,           /* PRECISION_NAME  */
  YYSYMBOL_BACKEND_NAME = 211,             /* BACKEND_NAME  */
  YYSYMBOL_MQ_NAME = 212,                  /* MQ_NAME  */
  YYSYMBOL_DQ_NAME = 213,                  /* DQ_NAME  */
  YYSYMBOL_BOUNDARY_NAME = 214,            /* BOUNDARY_NAME  */
  YYSYMBOL_AI_INFER_RULE = 215,            /* AI_INFER_RULE  */
  YYSYMBOL_GREENAI_REPORT_RULE = 216,      /* GREENAI_REPORT_RULE  */
  YYSYMBOL_EXPRESSION_RULE = 217,          /* EXPRESSION_RULE  */
  YYSYMBOL_EXPRESSION_LIST_OPT = 218,      /* EXPRESSION_LIST_OPT  */
  YYSYMBOL_EXPRESSION_LIST_RULE = 219,     /* EXPRESSION_LIST_RULE  */
  YYSYMBOL_VARIABLE_RULE = 220,            /* VARIABLE_RULE  */
  YYSYMBOL_READ_VARIABLE_LIST_RULE = 221,  /* READ_VARIABLE_LIST_RULE  */
  YYSYMBOL_PRINT_VARIABLE_LIST_RULE = 222  /* PRINT_VARIABLE_LIST_RULE  */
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

#line 554 "parser.tab.cc"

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
#define YYLAST   1189

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  140
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  83
/* YYNRULES -- Number of rules.  */
#define YYNRULES  287
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  632

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   377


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
       2,     2,     2,    20,     2,     2,     2,    18,     2,     2,
     132,   133,    16,    14,   136,    15,   131,    17,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   139,   130,
       2,    13,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   137,     2,   138,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   134,     2,   135,     2,     2,     2,     2,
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
       5,     6,     7,     8,     9,    10,    11,    12,    19,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,    88,    89,    90,    91,
      92,    93,    94,    95,    96,    97,    98,    99,   100,   101,
     102,   103,   104,   105,   106,   107,   108,   109,   110,   111,
     112,   113,   114,   115,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,   128,   129
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   294,   294,   319,   320,   321,   322,   324,   340,   356,
     378,   379,   382,   383,   384,   385,   388,   389,   392,   393,
     395,   397,   401,   402,   405,   406,   408,   408,   408,   408,
     408,   408,   408,   411,   411,   413,   413,   415,   417,   419,
     423,   424,   427,   430,   431,   434,   437,   438,   439,   442,
     443,   444,   445,   446,   455,   457,   458,   459,   461,   462,
     465,   466,   469,   470,   471,   472,   473,   474,   475,   476,
     477,   478,   479,   480,   481,   482,   483,   484,   485,   486,
     487,   488,   489,   490,   491,   492,   493,   494,   495,   498,
     499,   502,   503,   504,   505,   506,   507,   508,   509,   511,
     512,   514,   515,   517,   518,   521,   522,   523,   524,   526,
     546,   552,   558,   578,   579,   580,   581,   582,   586,   587,
     588,   589,   590,   591,   593,   593,   594,   594,   595,   595,
     595,   595,   595,   595,   595,   595,   595,   595,   596,   596,
     598,   598,   599,   599,   600,   600,   600,   600,   600,   600,
     600,   600,   600,   600,   600,   601,   601,   603,   603,   604,
     604,   605,   605,   605,   608,   608,   609,   609,   610,   610,
     611,   611,   612,   612,   613,   613,   614,   614,   615,   615,
     616,   616,   617,   617,   618,   618,   619,   619,   621,   622,
     623,   624,   625,   626,   628,   629,   630,   631,   632,   633,
     636,   637,   638,   639,   640,   641,   642,   644,   644,   644,
     644,   644,   645,   645,   645,   645,   645,   645,   645,   645,
     645,   645,   645,   646,   646,   646,   646,   646,   646,   646,
     646,   647,   647,   647,   647,   648,   648,   648,   648,   649,
     649,   649,   649,   649,   649,   651,   660,   670,   671,   672,
     673,   674,   675,   676,   677,   678,   679,   680,   681,   682,
     683,   699,   700,   701,   702,   703,   704,   705,   706,   707,
     708,   719,   720,   721,   722,   725,   726,   729,   730,   733,
     734,   735,   736,   737,   740,   741,   744,   745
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
  "'+'", "'-'", "'*'", "'/'", "'%'", "UMINUS", "'!'", "string literal",
  "identifier", "type identifier", "'ai_infer'", "'greenai'",
  "integer literal", "float literal", "'read'", "'print'", "'goto'",
  "'break'", "'while'", "'loop'", "'else'", "'if'", "'def'",
  "'load_tensor'", "'int'", "'float'", "'string'", "'void'", "'bool'",
  "'double'", "'return'", "'continue'", "'true'", "'false'", "INT_CAST",
  "FLOAT_CAST", "'record'", "'enum'", "'option'", "'result'", "'slice'",
  "'package'", "'module'", "'import'", "'as'", "'model'", "'format'",
  "'path'", "'task'", "'precision'", "'input_shape'", "'output_shape'",
  "'backend_preference'", "'compact'", "'quality_guardrail'",
  "'greenai_contract'", "'functional_unit'", "'success_criteria'",
  "'boundary'", "'measurement_quality'", "'data_quality'",
  "'carbon_factor'", "'energy_budget_j'", "'carbon_budget_gco2e'",
  "'evidence_retention'", "'claims_mode'", "'evidence_only'",
  "'greenai_measure'", "'infer'", "'tensor'", "'certification_profile'",
  "'certification'", "'workload'", "'measurement_plan'", "'ai_lifecycle'",
  "'rag_pipeline'", "'token_budget'", "'model_routing'", "'guardrails'",
  "'int8'", "'uint8'", "'int32'", "'int64'", "'fp16'", "'fp32'", "'bf16'",
  "'int4'", "'fp64'", "'onnx'", "'engine'", "'torchscript'",
  "'openvino_ir'", "'gguf'", "'tensorrt'", "'onnxruntime_tensorrt'",
  "'onnxruntime_cuda'", "'onnxruntime_cpu'", "'openvino'", "'libtorch'",
  "'llamacpp'", "'fallback'", "'MQ1'", "'MQ2'", "'MQ3'", "'MQ4'", "'DQ1'",
  "'DQ2'", "'DQ3'", "'DQ4'", "'location'", "'ci_cd'", "'thirdparty'",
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

#define YYPACT_NINF (-416)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -416,     8,  1011,  -416,    -3,  -416,  -416,  -416,  -416,  -416,
    -416,     4,    21,    39,    53,    84,    30,    30,    30,  -416,
    -416,  -416,  -416,   990,    -3,  -416,    40,    47,    59,    78,
      86,   200,   216,   220,  -416,  -416,     9,    28,   -40,   703,
     103,    59,  -416,   221,   230,  -416,  -416,   661,   661,   661,
    -416,   143,  -416,   271,   133,   834,   834,  -416,    82,   185,
     207,  -416,  -416,   348,   834,   152,   317,   834,   834,   588,
     -15,   196,   318,  -416,  -416,   254,   269,   395,   447,   448,
     468,   484,   501,   256,   555,   558,   566,   567,   580,   584,
     590,   610,   611,  -416,   834,   625,   349,  -416,   781,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,   367,
     505,   389,   623,  -416,   500,   520,  -416,  -416,   627,   506,
     649,  -416,  -416,  -416,  -416,    41,  -416,  -416,  -416,    44,
     834,   834,  -416,   640,   659,  -104,  -416,   -86,  1133,   -73,
     -23,   646,  -416,   281,   672,   281,   660,   664,   551,   666,
    -416,   415,  -416,   834,   834,   556,   557,   559,   562,   564,
     560,  1016,  1016,   571,   585,   592,   601,   603,   612,   619,
     620,   624,   305,   630,   509,  -416,  -416,  -416,  -416,  -416,
    -416,   834,   834,   834,   834,   834,   834,   834,   834,   834,
     834,   834,   834,   834,  -416,   834,  -416,   735,   475,    -2,
    -416,   661,  -416,   104,   632,  1133,   631,   629,    31,   634,
     662,   744,  -416,   348,  -416,   834,   834,  -416,   834,  -416,
     834,   734,   665,   667,   834,   668,  -416,   327,   343,  -416,
    -416,  -416,  -416,  -416,   778,  -416,  -416,  -416,  -416,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,     0,     1,  -416,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,
    -416,  1147,  1160,  1171,  1171,   568,   568,   568,   568,   287,
     287,  -416,  -416,  -416,   435,   677,  -416,   795,  -416,   689,
    -416,  -416,   810,   799,   834,   834,   800,  -416,   834,   834,
    -416,   802,   834,   687,  -416,  1133,   457,   478,   182,   697,
     990,   990,    79,   834,  -416,  -416,  -416,  -416,  -416,  -416,
    -416,   118,   277,   819,   834,   819,   834,  -416,  -416,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,   706,  -416,
    -416,   709,   710,    63,   714,  1133,   191,   711,   251,  -416,
    -416,   834,  -416,   715,   990,   719,  -416,   834,    94,   554,
    1001,   499,   699,    -9,   531,   820,   593,   837,   737,   747,
     428,   748,   471,   816,   822,   835,   853,   873,   886,   904,
     910,   924,  -416,   834,  -416,  -416,   834,  -416,   858,   834,
     114,   697,   697,   494,   755,   834,   639,   866,   868,  1016,
     872,   877,   669,   309,   878,   769,  -416,   879,   881,   883,
     330,   319,   406,   783,   888,   890,   891,   838,   787,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,  -416,   789,  -416,  -416,
     976,   790,    38,   900,   794,  -416,    29,    32,  -416,    36,
      36,  -416,   156,  -416,   819,  -416,   819,   801,   804,   805,
     807,   808,   812,   814,   823,   825,   796,   806,   817,   266,
     834,  -416,  -416,  -416,  -416,  -416,   358,  -416,  -416,  -416,
    -416,  -416,   829,   830,   832,   833,   839,   841,  -416,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,    74,  -416,   843,   845,
     929,  -416,   941,   847,   851,  -416,  -416,  -416,  -416,  -416,
    -416,   101,  -416,  -416,  -416,  -416,  -416,   854,  -416,  -416,
    -416,  -416,   856,   938,   859,   860,   861,   863,  -416,  -416,
     865,  -416,   871,   874,   875,   876,  -416,  -416,  -416,   880,
    -416,  -416,  -416,  -416,   882,   884,   885,  -416,   170,   943,
     171,   943,  -416,   943,   889,   887,   896,   382,  -416,  -416,
    -416,  -416,  -416,   487,  -416,   897,   905,  -416,  -416,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,   834,
     281,   906,  -416,  -416,  -416,  -416,  -416,  -416,  -416,   669,
    -416,  -416,   942,   957,  -416,  -416,  -416,   330,  -416,  -416,
     907,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,
    -416,  -416,  -416,  -416,  -416,   943,   344,  -416,   943,   439,
     440,   985,  -416,  -416,  -416,  -416,   179,  -416,  -416,  -416,
     374,  -416,  -416,  -416,   916,   917,  -416,  -416,   194,   918,
     241,   927,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,
    -416,  -416
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       3,     0,     0,     1,    53,    26,    28,    30,    31,    32,
      29,     0,     0,     0,     0,     0,     0,     0,     0,    27,
       4,     5,     6,    19,    53,    48,     0,    51,    47,     0,
       0,     0,     0,     0,    12,    13,     0,     0,    16,     0,
       0,    46,    25,     0,     0,    33,    35,     0,     0,     0,
       7,     0,     8,     0,     0,     0,     0,   272,   279,     0,
       0,   270,   271,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   273,   274,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    88,     0,     0,     0,     2,    54,    73,
      56,    69,    67,    68,    63,    62,    64,    65,    66,     0,
       0,     0,   269,    24,     0,    49,    41,    44,     0,     0,
       0,    14,    15,    17,     9,   279,   260,   269,   261,     0,
     276,     0,    87,     0,     0,   279,   285,     0,   287,     0,
       0,     0,    83,     0,   269,     0,     0,     0,     0,     0,
      90,     0,    70,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    59,    60,    18,    55,    86,
      85,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    71,     0,    52,     0,     0,     0,
      37,     0,    39,   282,     0,   278,     0,   275,     0,     0,
       0,     0,    82,     0,    84,     0,     0,    79,     0,    78,
       0,    74,     0,     0,     0,     0,    89,     0,     0,   124,
     140,   168,   172,   157,     0,   222,   217,   212,   213,   215,
     216,   218,   219,   220,   214,   221,     0,     0,   164,   166,
     170,   174,   176,   178,   180,   182,   184,   264,    61,    57,
      58,   258,   259,   256,   257,   252,   253,   254,   255,   247,
     248,   249,   250,   251,     0,     0,    34,     0,    40,     0,
      36,    43,     0,     0,   276,     0,     0,   265,     0,     0,
     280,     0,     0,   282,   284,   286,     0,     0,     0,     0,
      23,    23,     0,     0,   262,   263,   127,   143,   187,   187,
     160,     0,     0,   113,     0,   113,     0,   187,   187,   187,
     187,   187,   187,   187,   187,   187,    72,    50,     0,    45,
      38,     0,     0,     0,     0,   277,     0,     0,     0,    80,
      81,     0,    75,     0,    22,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    42,   276,   266,   283,   276,   281,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   126,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   142,
      10,    11,   197,   198,   199,   195,   196,     0,   194,   186,
       0,     0,     0,     0,     0,   159,     0,     0,   101,     0,
       0,   102,     0,   109,   113,   112,   113,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    76,    21,    20,   108,   105,     0,   207,   208,   209,
     210,   211,     0,     0,     0,     0,     0,     0,   223,   224,
     225,   226,   227,   228,   229,   230,     0,   139,     0,     0,
       0,   125,     0,     0,     0,   243,   244,   240,   239,   241,
     242,     0,   156,   231,   232,   233,   234,     0,   235,   236,
     237,   238,     0,     0,     0,     0,     0,     0,   141,   169,
       0,   200,     0,     0,     0,     0,   205,   206,   204,     0,
     202,   203,   201,   173,     0,     0,     0,   158,     0,     0,
       0,     0,    99,     0,   103,     0,     0,     0,   118,   119,
     122,   123,   115,     0,   116,     0,     0,   165,   167,   171,
     175,   177,   179,   181,   183,   185,   267,   268,   245,     0,
       0,     0,   128,   129,   130,   131,   132,   133,   134,     0,
     135,   136,     0,     0,   144,   145,   146,     0,   147,   148,
       0,   150,   151,   153,   154,   188,   190,   191,   192,   193,
     189,   162,   161,   163,    95,     0,     0,    91,     0,     0,
       0,     0,    98,    94,   120,   121,     0,   114,   110,   111,
       0,    77,   106,   138,     0,     0,   155,   149,     0,     0,
       0,     0,   104,   100,   117,   246,   137,   152,    96,    97,
      92,    93
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -416,  -416,  -416,  -416,  -416,  -416,  -416,   410,  -416,  -416,
    -416,   708,  1009,   -38,  -416,  -416,  -416,  -416,  -416,  -416,
    -416,   -19,   992,  -416,  -416,  -142,  -416,   846,   -16,  -416,
    -416,  -117,  -416,   589,  -416,  -416,  -300,  -416,   454,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,
    -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,  -416,
    -416,  -416,  -416,  -416,  -416,   809,  -416,  -416,  -416,  -416,
    -160,   512,   650,   663,  -415,  -416,  -416,   -39,  -260,   -82,
     -33,  -416,  -416
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    20,    21,    22,   418,    36,    54,    39,
      96,   343,   344,    24,    25,   116,   117,   198,   278,   199,
     281,    26,    28,    97,    98,    99,   174,   175,   176,   101,
     102,   534,   312,   535,   103,   104,   359,   543,   544,   105,
     306,   349,   396,   476,   106,   307,   350,   409,   491,   107,
     310,   353,   425,   108,   317,   318,   308,   319,   309,   320,
     321,   322,   323,   324,   325,   351,   419,   420,   519,   462,
     246,   477,   497,   502,   492,   109,   110,   205,   206,   207,
     127,   137,   139
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
     111,   219,   247,   221,    40,   522,   112,   148,     3,   118,
     119,   120,   216,   422,   423,   361,   126,   128,    53,    27,
     279,   313,   315,   100,   332,   138,    29,   211,   143,   145,
     136,   147,   151,   131,   144,   181,   182,   183,   184,   185,
     186,   187,   188,    30,   212,   189,   190,   191,   192,   193,
     213,   528,    34,    35,   530,   172,   111,   214,   532,   111,
     524,    31,   112,   215,   525,   112,   203,   181,   182,   183,
     184,   185,   186,   187,   188,    32,   173,   189,   190,   191,
     192,   193,   178,   181,   182,   183,   184,   185,   186,   187,
     188,    51,   208,   189,   190,   191,   192,   193,   181,   182,
     183,   184,   185,   186,   187,   188,    33,   217,   189,   190,
     191,   192,   193,   446,   227,   228,   447,   149,   181,   182,
     183,   184,   185,   186,   187,   188,   424,   204,   189,   190,
     191,   192,   193,   280,   545,   111,   546,   314,   316,    50,
      51,   112,   261,   262,   263,   264,   265,   266,   267,   268,
     269,   270,   271,   272,   273,   173,   274,   342,    52,    51,
     277,   529,   616,   282,   531,   121,   122,   289,   533,   290,
      42,   537,   129,   130,   140,   141,   295,   296,   131,   297,
     294,   298,   538,   539,    43,   302,   181,   182,   183,   184,
     185,   186,   187,   188,   537,    44,   189,   190,   191,   192,
     193,   375,   540,   541,   568,   538,   539,   336,    47,   346,
     569,    55,    45,   129,   130,   347,    56,    57,   125,   131,
      46,   132,    61,    62,    48,   540,   541,   384,    49,   465,
     385,   576,   360,   113,   362,   283,   284,   577,   451,   452,
     453,   285,    73,    74,    75,    76,   333,   114,    95,   335,
     450,   354,   115,   338,   355,   181,   182,   183,   184,   185,
     186,   187,   188,   124,   348,   189,   190,   191,   192,   193,
     181,   182,   183,   184,   185,   186,   187,   188,   161,   162,
     189,   190,   191,   192,   193,   181,   182,   183,   184,   185,
     186,   187,   188,   123,   542,   189,   190,   191,   192,   193,
     594,   597,   380,   191,   192,   193,   595,   598,   383,   181,
     182,   183,   184,   185,   186,   187,   188,   133,   341,   189,
     190,   191,   192,   193,   628,    40,   150,   288,    94,   377,
     601,   181,   182,   183,   184,   185,   186,   187,   188,   134,
     449,   189,   190,   191,   192,   193,   456,   181,   182,   183,
     184,   185,   186,   187,   188,   478,   479,   189,   190,   191,
     192,   193,   181,   182,   183,   184,   185,   186,   187,   188,
     135,   630,   189,   190,   191,   192,   193,   601,   181,   182,
     183,   184,   185,   186,   187,   188,   153,   379,   189,   190,
     191,   192,   193,   181,   182,   183,   184,   185,   186,   187,
     188,   154,   559,   189,   190,   191,   192,   193,   604,   605,
     356,   560,   596,   357,   599,    95,   600,   155,   611,   181,
     182,   183,   184,   185,   186,   187,   188,    37,    38,   189,
     190,   191,   192,   193,   493,   494,   495,   496,   257,   181,
     182,   183,   184,   185,   186,   187,   188,   142,   152,   189,
     190,   191,   192,   193,   485,   486,   487,   488,   489,   490,
     304,   181,   182,   183,   184,   185,   186,   187,   188,   156,
     157,   189,   190,   191,   192,   193,   305,   619,   618,   177,
     601,   620,   181,   182,   183,   184,   185,   186,   187,   188,
     158,   561,   189,   190,   191,   192,   193,   179,   181,   182,
     183,   184,   185,   186,   187,   188,   159,   625,   189,   190,
     191,   192,   193,     5,     6,     7,     8,     9,    10,   194,
     610,   410,   411,   160,    55,   498,   499,   500,   501,    56,
      57,    58,     4,    59,    60,    61,    62,    63,    64,    65,
      66,   426,    67,   427,    68,   226,    70,     5,     6,     7,
       8,     9,    10,    71,    72,    73,    74,    75,    76,    11,
      12,    13,    14,    15,   288,   326,   434,   412,    77,   413,
      19,   414,   621,   622,   415,   601,   601,   163,    78,    79,
     164,    80,   189,   190,   191,   192,   193,   339,   165,   166,
      81,    82,    83,    84,    85,    86,    87,    88,    89,    90,
      91,    92,   167,   429,    19,   430,   168,   288,   340,   436,
     276,   146,   169,   416,   386,   387,   388,   389,   390,   391,
     392,   393,   394,   606,   454,   607,     5,     6,     7,     8,
       9,    10,   170,   171,   417,   180,   195,   200,   196,    93,
      55,    94,   201,    95,   259,    56,    57,    58,     4,    59,
      60,    61,    62,    63,    64,    65,    66,   197,    67,   202,
      68,   209,    70,     5,     6,     7,     8,     9,    10,    71,
      72,    73,    74,    75,    76,    11,    12,    13,    14,    15,
     210,   218,   222,    19,    77,   220,   223,   224,   225,   395,
     229,   230,   234,   231,    78,    79,   232,    80,   233,     5,
       6,     7,     8,     9,    10,   248,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    55,   249,
      19,   410,   411,    56,    57,    58,   250,    59,    60,    61,
      62,    63,    64,    65,    66,   251,    67,   252,    68,    69,
      70,   457,   458,   459,   460,   461,   253,    71,    72,    73,
      74,    75,    76,   254,   255,    93,    19,    94,   256,    95,
     258,   275,    77,   286,   287,   288,   293,   412,   299,   413,
     291,   414,    78,    79,   415,    80,   468,   469,   470,   471,
     472,   473,   474,   475,    81,    82,    83,    84,    85,    86,
      87,    88,    89,    90,    91,    92,    55,   300,   292,   301,
     311,    56,    57,    58,   303,    59,    60,    61,    62,    63,
      64,    65,    66,   416,    67,   327,    68,   328,    70,   329,
     330,   331,   334,   337,   285,    71,    72,    73,    74,    75,
      76,    95,   358,    93,   421,    94,   372,    95,   410,   411,
      77,   373,   428,   374,   410,   411,   376,   378,   381,    55,
      78,    79,   382,    80,    56,    57,   125,   410,   411,   431,
      61,    62,    81,    82,    83,    84,    85,    86,    87,    88,
      89,    90,    91,    92,   432,   410,   411,   433,   435,   448,
      73,    74,    75,    76,   412,   455,   413,   463,   414,   464,
     412,   415,   413,   466,   414,   410,   411,   415,   467,   481,
     480,   482,   483,   412,   484,   413,   503,   414,   410,   411,
     415,    93,   506,    94,   504,    95,   505,   508,   507,   509,
     523,   412,   526,   413,   527,   414,   410,   411,   415,   556,
     416,   547,   410,   411,   548,   549,   416,   550,   551,   557,
     572,   412,   552,   413,   553,   414,   410,   411,   415,   416,
     558,   437,   573,   554,   412,   555,   413,   438,   414,   562,
     563,   415,   564,   565,   580,   532,    94,   416,   614,   566,
     439,   567,   412,   570,   413,   571,   414,   574,   412,   415,
     413,   575,   414,   615,   578,   415,   579,   416,   440,   581,
     582,   583,   412,   584,   413,   585,   414,   510,   511,   415,
     416,   586,   512,   513,   587,   588,   589,   623,   441,   345,
     590,    23,   591,     4,   592,   593,    41,   602,   416,   536,
     260,   442,   514,   515,   416,   601,   603,   608,     5,     6,
       7,     8,     9,    10,     4,   609,   612,   617,   416,   443,
      11,    12,    13,    14,    15,   444,   626,   627,   629,     5,
       6,     7,     8,     9,    10,   235,   516,   631,   236,   445,
     624,    11,    12,    13,    14,    15,    16,    17,    18,   397,
     520,   398,   399,   400,   401,   402,   403,   404,   405,   406,
     407,   613,     0,   521,     0,    19,     0,     0,     0,     0,
     517,   493,   494,   495,   496,   498,   499,   500,   501,   518,
     485,   486,   487,   488,   489,   490,    19,     0,     0,   237,
     238,   239,   240,   241,   242,   243,   244,   245,   352,     0,
       0,     0,     0,     0,     0,     0,   363,   364,   365,   366,
     367,   368,   369,   370,   371,     0,   408,   181,   182,   183,
     184,   185,   186,   187,   188,     0,     0,   189,   190,   191,
     192,   193,   182,   183,   184,   185,   186,   187,   188,     0,
       0,   189,   190,   191,   192,   193,   183,   184,   185,   186,
     187,   188,     0,     0,   189,   190,   191,   192,   193,   185,
     186,   187,   188,     0,     0,   189,   190,   191,   192,   193
};

static const yytype_int16 yycheck[] =
{
      39,   143,   162,   145,    23,   420,    39,    22,     0,    47,
      48,    49,    35,    22,    23,   315,    55,    56,    58,    22,
      22,    21,    21,    39,   284,    64,    22,   131,    67,    68,
      63,    69,    71,   137,    67,     4,     5,     6,     7,     8,
       9,    10,    11,    22,   130,    14,    15,    16,    17,    18,
     136,    22,    22,    23,    22,    94,    95,   130,    22,    98,
      22,    22,    95,   136,    26,    98,    22,     4,     5,     6,
       7,     8,     9,    10,    11,    22,    95,    14,    15,    16,
      17,    18,    98,     4,     5,     6,     7,     8,     9,    10,
      11,   131,   131,    14,    15,    16,    17,    18,     4,     5,
       6,     7,     8,     9,    10,    11,    22,   130,    14,    15,
      16,    17,    18,   373,   153,   154,   376,   132,     4,     5,
       6,     7,     8,     9,    10,    11,   135,    83,    14,    15,
      16,    17,    18,   135,   434,   174,   436,   137,   137,   130,
     131,   174,   181,   182,   183,   184,   185,   186,   187,   188,
     189,   190,   191,   192,   193,   174,   195,   299,   130,   131,
     198,   132,   577,   201,   132,    22,    23,   136,   132,   138,
     130,    15,   131,   132,    22,    23,   215,   216,   137,   218,
     213,   220,    26,    27,   137,   224,     4,     5,     6,     7,
       8,     9,    10,    11,    15,   136,    14,    15,    16,    17,
      18,   138,    46,    47,   130,    26,    27,   289,     8,   130,
     136,    15,   134,   131,   132,   136,    20,    21,    22,   137,
     134,   139,    26,    27,     8,    46,    47,   133,     8,   389,
     136,   130,   314,   130,   316,   131,   132,   136,   380,   381,
     382,   137,    46,    47,    48,    49,   285,    26,   134,   288,
     136,   133,    22,   292,   136,     4,     5,     6,     7,     8,
       9,    10,    11,   130,   303,    14,    15,    16,    17,    18,
       4,     5,     6,     7,     8,     9,    10,    11,    22,    23,
      14,    15,    16,    17,    18,     4,     5,     6,     7,     8,
       9,    10,    11,    22,   138,    14,    15,    16,    17,    18,
     130,   130,   341,    16,    17,    18,   136,   136,   347,     4,
       5,     6,     7,     8,     9,    10,    11,   132,   136,    14,
      15,    16,    17,    18,   130,   344,   130,   136,   132,   138,
     136,     4,     5,     6,     7,     8,     9,    10,    11,   132,
     379,    14,    15,    16,    17,    18,   385,     4,     5,     6,
       7,     8,     9,    10,    11,    46,    47,    14,    15,    16,
      17,    18,     4,     5,     6,     7,     8,     9,    10,    11,
      22,   130,    14,    15,    16,    17,    18,   136,     4,     5,
       6,     7,     8,     9,    10,    11,   132,   136,    14,    15,
      16,    17,    18,     4,     5,     6,     7,     8,     9,    10,
      11,   132,   136,    14,    15,    16,    17,    18,    26,    27,
     133,   450,   529,   136,   531,   134,   533,    22,   560,     4,
       5,     6,     7,     8,     9,    10,    11,    17,    18,    14,
      15,    16,    17,    18,   115,   116,   117,   118,   133,     4,
       5,     6,     7,     8,     9,    10,    11,   130,   130,    14,
      15,    16,    17,    18,   124,   125,   126,   127,   128,   129,
     133,     4,     5,     6,     7,     8,     9,    10,    11,    22,
      22,    14,    15,    16,    17,    18,   133,   133,   595,   130,
     136,   598,     4,     5,     6,     7,     8,     9,    10,    11,
      22,   133,    14,    15,    16,    17,    18,   130,     4,     5,
       6,     7,     8,     9,    10,    11,    22,   133,    14,    15,
      16,    17,    18,    38,    39,    40,    41,    42,    43,   130,
     559,    22,    23,    22,    15,   119,   120,   121,   122,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    10,    33,    12,    35,   130,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,   136,   130,   138,    68,    59,    70,
      95,    72,   133,   133,    75,   136,   136,    22,    69,    70,
      22,    72,    14,    15,    16,    17,    18,   130,    22,    22,
      81,    82,    83,    84,    85,    86,    87,    88,    89,    90,
      91,    92,    22,    10,    95,    12,    22,   136,   130,   138,
     135,    23,    22,   114,    60,    61,    62,    63,    64,    65,
      66,    67,    68,   136,   130,   138,    38,    39,    40,    41,
      42,    43,    22,    22,   135,   130,    13,    10,   138,   130,
      15,   132,   136,   134,   135,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,   137,    33,    10,
      35,    21,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      21,    35,    22,    95,    59,    13,    22,   136,    22,   135,
     134,   134,   132,   134,    69,    70,   134,    72,   134,    38,
      39,    40,    41,    42,    43,   134,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    15,   134,
      95,    22,    23,    20,    21,    22,   134,    24,    25,    26,
      27,    28,    29,    30,    31,   134,    33,   134,    35,    36,
      37,   102,   103,   104,   105,   106,   134,    44,    45,    46,
      47,    48,    49,   134,   134,   130,    95,   132,   134,   134,
     130,    26,    59,   131,   133,   136,    22,    68,    34,    70,
     136,    72,    69,    70,    75,    72,   107,   108,   109,   110,
     111,   112,   113,   114,    81,    82,    83,    84,    85,    86,
      87,    88,    89,    90,    91,    92,    15,   132,   136,   132,
      22,    20,    21,    22,   136,    24,    25,    26,    27,    28,
      29,    30,    31,   114,    33,   138,    35,    22,    37,   130,
      10,    22,    22,    21,   137,    44,    45,    46,    47,    48,
      49,   134,    13,   130,   135,   132,   130,   134,    22,    23,
      59,   132,    22,   133,    22,    23,   132,   136,   133,    15,
      69,    70,   133,    72,    20,    21,    22,    22,    23,    22,
      26,    27,    81,    82,    83,    84,    85,    86,    87,    88,
      89,    90,    91,    92,   137,    22,    23,   130,   130,    21,
      46,    47,    48,    49,    68,   130,    70,    21,    72,    21,
      68,    75,    70,    21,    72,    22,    23,    75,    21,   130,
      22,    22,    21,    68,    21,    70,   123,    72,    22,    23,
      75,   130,    21,   132,    26,   134,    26,   130,    80,   130,
     130,    68,    22,    70,   130,    72,    22,    23,    75,   133,
     114,   130,    22,    23,   130,   130,   114,   130,   130,   133,
      11,    68,   130,    70,   130,    72,    22,    23,    75,   114,
     133,   135,    11,   130,    68,   130,    70,   135,    72,   130,
     130,    75,   130,   130,    26,    22,   132,   114,    26,   130,
     135,   130,    68,   130,    70,   130,    72,   130,    68,    75,
      70,   130,    72,    26,   130,    75,   130,   114,   135,   130,
     130,   130,    68,   130,    70,   130,    72,    21,    22,    75,
     114,   130,    26,    27,   130,   130,   130,    22,   135,   301,
     130,     2,   130,    23,   130,   130,    24,   130,   114,   430,
     174,   135,    46,    47,   114,   136,   130,   130,    38,    39,
      40,    41,    42,    43,    23,   130,   130,   130,   114,   135,
      50,    51,    52,    53,    54,   135,   130,   130,   130,    38,
      39,    40,    41,    42,    43,    39,    80,   130,    42,   135,
     606,    50,    51,    52,    53,    54,    55,    56,    57,    68,
     420,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,   569,    -1,   420,    -1,    95,    -1,    -1,    -1,    -1,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,   126,   127,   128,   129,    95,    -1,    -1,    93,
      94,    95,    96,    97,    98,    99,   100,   101,   309,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   317,   318,   319,   320,
     321,   322,   323,   324,   325,    -1,   135,     4,     5,     6,
       7,     8,     9,    10,    11,    -1,    -1,    14,    15,    16,
      17,    18,     5,     6,     7,     8,     9,    10,    11,    -1,
      -1,    14,    15,    16,    17,    18,     6,     7,     8,     9,
      10,    11,    -1,    -1,    14,    15,    16,    17,    18,     8,
       9,    10,    11,    -1,    -1,    14,    15,    16,    17,    18
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   141,   142,     0,    23,    38,    39,    40,    41,    42,
      43,    50,    51,    52,    53,    54,    55,    56,    57,    95,
     143,   144,   145,   152,   153,   154,   161,    22,   162,    22,
      22,    22,    22,    22,    22,    23,   147,   147,   147,   149,
     161,   162,   130,   137,   136,   134,   134,     8,     8,     8,
     130,   131,   130,    58,   148,    15,    20,    21,    22,    24,
      25,    26,    27,    28,    29,    30,    31,    33,    35,    36,
      37,    44,    45,    46,    47,    48,    49,    59,    69,    70,
      72,    81,    82,    83,    84,    85,    86,    87,    88,    89,
      90,    91,    92,   130,   132,   134,   150,   163,   164,   165,
     168,   169,   170,   174,   175,   179,   184,   189,   193,   215,
     216,   217,   220,   130,    26,    22,   155,   156,   153,   153,
     153,    22,    23,    22,   130,    22,   217,   220,   217,   131,
     132,   137,   139,   132,   132,    22,   220,   221,   217,   222,
      22,    23,   130,   217,   220,   217,    23,   153,    22,   132,
     130,   217,   130,   132,   132,    22,    22,    22,    22,    22,
      22,    22,    23,    22,    22,    22,    22,    22,    22,    22,
      22,    22,   217,   161,   166,   167,   168,   130,   168,   130,
     130,     4,     5,     6,     7,     8,     9,    10,    11,    14,
      15,    16,    17,    18,   130,    13,   138,   137,   157,   159,
      10,   136,    10,    22,    83,   217,   218,   219,   217,    21,
      21,   131,   130,   136,   130,   136,    35,   130,    35,   165,
      13,   165,    22,    22,   136,    22,   130,   217,   217,   134,
     134,   134,   134,   134,   132,    39,    42,    93,    94,    95,
      96,    97,    98,    99,   100,   101,   210,   210,   134,   134,
     134,   134,   134,   134,   134,   134,   134,   133,   130,   135,
     167,   217,   217,   217,   217,   217,   217,   217,   217,   217,
     217,   217,   217,   217,   217,    26,   135,   153,   158,    22,
     135,   160,   153,   131,   132,   137,   131,   133,   136,   136,
     138,   136,   136,    22,   220,   217,   217,   217,   217,    34,
     132,   132,   217,   136,   133,   133,   180,   185,   196,   198,
     190,    22,   172,    21,   137,    21,   137,   194,   195,   197,
     199,   200,   201,   202,   203,   204,   130,   138,    22,   130,
      10,    22,   218,   217,    22,   217,   219,    21,   217,   130,
     130,   136,   165,   151,   152,   151,   130,   136,   217,   181,
     186,   205,   205,   191,   133,   136,   133,   136,    13,   176,
     219,   176,   219,   205,   205,   205,   205,   205,   205,   205,
     205,   205,   130,   132,   133,   138,   132,   138,   136,   136,
     217,   133,   133,   217,   133,   136,    60,    61,    62,    63,
      64,    65,    66,    67,    68,   135,   182,    68,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,   135,   187,
      22,    23,    68,    70,    72,    75,   114,   135,   146,   206,
     207,   135,    22,    23,   135,   192,    10,    12,    22,    10,
      12,    22,   137,   130,   138,   130,   138,   135,   135,   135,
     135,   135,   135,   135,   135,   135,   218,   218,    21,   217,
     136,   165,   165,   165,   130,   130,   217,   102,   103,   104,
     105,   106,   209,    21,    21,   210,    21,    21,   107,   108,
     109,   110,   111,   112,   113,   114,   183,   211,    46,    47,
      22,   130,    22,    21,    21,   124,   125,   126,   127,   128,
     129,   188,   214,   115,   116,   117,   118,   212,   119,   120,
     121,   122,   213,   123,    26,    26,    21,    80,   130,   130,
      21,    22,    26,    27,    46,    47,    80,   114,   123,   208,
     212,   213,   214,   130,    22,    26,    22,   130,    22,   132,
      22,   132,    22,   132,   171,   173,   173,    15,    26,    27,
      46,    47,   138,   177,   178,   176,   176,   130,   130,   130,
     130,   130,   130,   130,   130,   130,   133,   133,   133,   136,
     217,   133,   130,   130,   130,   130,   130,   130,   130,   136,
     130,   130,    11,    11,   130,   130,   130,   136,   130,   130,
      26,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     130,   130,   130,   130,   130,   136,   171,   130,   136,   171,
     171,   136,   130,   130,    26,    27,   136,   138,   130,   130,
     217,   165,   130,   211,    26,    26,   214,   130,   171,   133,
     171,   133,   133,    22,   178,   133,   130,   130,   130,   130,
     130,   130
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   140,   141,   142,   142,   142,   142,   143,   144,   145,
     146,   146,   147,   147,   147,   147,   148,   148,   149,   149,
     150,   150,   151,   151,   152,   152,   153,   153,   153,   153,
     153,   153,   153,   155,   154,   156,   154,   154,   154,   154,
     157,   157,   158,   159,   159,   160,   161,   161,   161,   162,
     162,   162,   162,   162,   163,   164,   164,   165,   166,   166,
     167,   167,   168,   168,   168,   168,   168,   168,   168,   168,
     168,   168,   168,   168,   168,   168,   168,   168,   168,   168,
     168,   168,   168,   168,   168,   168,   168,   168,   168,   169,
     169,   170,   170,   170,   170,   170,   170,   170,   170,   171,
     171,   172,   172,   173,   173,   174,   174,   174,   174,   175,
     175,   175,   175,   176,   176,   176,   177,   177,   178,   178,
     178,   178,   178,   178,   180,   179,   181,   181,   182,   182,
     182,   182,   182,   182,   182,   182,   182,   182,   183,   183,
     185,   184,   186,   186,   187,   187,   187,   187,   187,   187,
     187,   187,   187,   187,   187,   188,   188,   190,   189,   191,
     191,   192,   192,   192,   194,   193,   195,   193,   196,   193,
     197,   193,   198,   193,   199,   193,   200,   193,   201,   193,
     202,   193,   203,   193,   204,   193,   205,   205,   206,   206,
     206,   206,   206,   206,   207,   207,   207,   207,   207,   207,
     208,   208,   208,   208,   208,   208,   208,   209,   209,   209,
     209,   209,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   211,   211,   211,   211,   211,   211,   211,
     211,   212,   212,   212,   212,   213,   213,   213,   213,   214,
     214,   214,   214,   214,   214,   215,   216,   217,   217,   217,
     217,   217,   217,   217,   217,   217,   217,   217,   217,   217,
     217,   217,   217,   217,   217,   217,   217,   217,   217,   217,
     217,   217,   217,   217,   217,   218,   218,   219,   219,   220,
     220,   220,   220,   220,   221,   221,   222,   222
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     4,     0,     2,     2,     2,     3,     3,     4,
       1,     1,     1,     1,     3,     3,     0,     2,     3,     0,
       7,     7,     1,     0,     3,     2,     1,     1,     1,     1,
       1,     1,     1,     0,     6,     0,     6,     5,     7,     5,
       2,     0,     3,     2,     0,     2,     2,     2,     1,     3,
       6,     1,     4,     0,     1,     2,     1,     3,     2,     1,
       1,     2,     1,     1,     1,     1,     1,     1,     1,     1,
       2,     2,     4,     1,     3,     5,     7,     9,     3,     3,
       5,     5,     3,     2,     3,     2,     2,     2,     1,     3,
       2,     8,    10,    10,     8,     8,    10,    10,     8,     1,
       3,     3,     3,     1,     3,     7,     9,     5,     7,     6,
       8,     8,     6,     0,     4,     3,     1,     3,     1,     1,
       2,     2,     1,     1,     0,     7,     2,     0,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     5,     3,     1,
       0,     7,     2,     0,     3,     3,     3,     3,     3,     4,
       3,     3,     5,     3,     3,     3,     1,     0,     7,     2,
       0,     3,     3,     3,     0,     7,     0,     7,     0,     7,
       0,     7,     0,     7,     0,     7,     0,     7,     0,     7,
       0,     7,     0,     7,     0,     7,     2,     0,     3,     3,
       3,     3,     3,     3,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     8,    10,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       2,     2,     4,     4,     3,     4,     6,     8,     8,     1,
       1,     1,     1,     1,     1,     1,     0,     3,     1,     1,
       4,     6,     3,     6,     3,     1,     3,     1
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
#line 2435 "parser.tab.cc"
    break;

  case 3: /* MODULE_PREAMBLE_RULE: %empty  */
#line 319 "scanner_parser/parser.yy"
             { shorthand_ensure_module_preamble((yyloc)); }
#line 2441 "parser.tab.cc"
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
#line 2460 "parser.tab.cc"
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
#line 2479 "parser.tab.cc"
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
#line 2503 "parser.tab.cc"
    break;

  case 10: /* IDENT_TOKEN: "identifier"  */
#line 378 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2509 "parser.tab.cc"
    break;

  case 11: /* IDENT_TOKEN: "type identifier"  */
#line 379 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2515 "parser.tab.cc"
    break;

  case 12: /* MODULE_PATH: "identifier"  */
#line 382 "scanner_parser/parser.yy"
                 { current_module_path = string((yyvsp[0].string_val)); }
#line 2521 "parser.tab.cc"
    break;

  case 13: /* MODULE_PATH: "type identifier"  */
#line 383 "scanner_parser/parser.yy"
                      { current_module_path = string((yyvsp[0].string_val)); }
#line 2527 "parser.tab.cc"
    break;

  case 14: /* MODULE_PATH: MODULE_PATH '.' "identifier"  */
#line 384 "scanner_parser/parser.yy"
                                 { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2533 "parser.tab.cc"
    break;

  case 15: /* MODULE_PATH: MODULE_PATH '.' "type identifier"  */
#line 385 "scanner_parser/parser.yy"
                                      { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2539 "parser.tab.cc"
    break;

  case 16: /* IMPORT_ALIAS_OPT: %empty  */
#line 388 "scanner_parser/parser.yy"
             { current_import_alias.clear(); }
#line 2545 "parser.tab.cc"
    break;

  case 17: /* IMPORT_ALIAS_OPT: "'as'" "identifier"  */
#line 389 "scanner_parser/parser.yy"
                    { current_import_alias = string((yyvsp[0].string_val)); }
#line 2551 "parser.tab.cc"
    break;

  case 18: /* FUNCTION_LIST_RULE: FUNCTION_LIST_RULE FUNCTION_RULE ';'  */
#line 392 "scanner_parser/parser.yy"
                                           { (yyval.functions)=(yyvsp[-2].functions); (yyval.functions)->push_back((yyvsp[-1].function)); located((yyval.functions), (yyloc)); }
#line 2557 "parser.tab.cc"
    break;

  case 19: /* FUNCTION_LIST_RULE: %empty  */
#line 393 "scanner_parser/parser.yy"
             { (yyval.functions)=located(new AST_FUNCTION_LIST_RULE(), (yyloc)); }
#line 2563 "parser.tab.cc"
    break;

  case 20: /* FUNCTION_RULE: "'def'" ShortType "identifier" '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 396 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE((yyvsp[-5].type),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2569 "parser.tab.cc"
    break;

  case 21: /* FUNCTION_RULE: "'def'" "type identifier" "identifier" '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 398 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE(string((yyvsp[-5].string_val)),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2575 "parser.tab.cc"
    break;

  case 22: /* FUNCTION_PARAMETER_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE  */
#line 401 "scanner_parser/parser.yy"
                                      { (yyval.decl_block)=(yyvsp[0].decl_block); }
#line 2581 "parser.tab.cc"
    break;

  case 23: /* FUNCTION_PARAMETER_LIST_RULE: %empty  */
#line 402 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2587 "parser.tab.cc"
    break;

  case 24: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE DECLARATION_STATEMENT_RULE ';'  */
#line 405 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back((yyvsp[-1].decl_block)); located((yyval.decl_block), (yyloc)); }
#line 2593 "parser.tab.cc"
    break;

  case 25: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 406 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=(yyvsp[-1].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2599 "parser.tab.cc"
    break;

  case 26: /* ShortType: "'int'"  */
#line 408 "scanner_parser/parser.yy"
               {(yyval.type)=ShortType::Int;}
#line 2605 "parser.tab.cc"
    break;

  case 27: /* ShortType: "'int32'"  */
#line 408 "scanner_parser/parser.yy"
                                            {(yyval.type)=ShortType::Int;}
#line 2611 "parser.tab.cc"
    break;

  case 28: /* ShortType: "'float'"  */
#line 408 "scanner_parser/parser.yy"
                                                                         {(yyval.type)=ShortType::Float;}
#line 2617 "parser.tab.cc"
    break;

  case 29: /* ShortType: "'double'"  */
#line 408 "scanner_parser/parser.yy"
                                                                                                         {(yyval.type)=ShortType::Float;}
#line 2623 "parser.tab.cc"
    break;

  case 30: /* ShortType: "'string'"  */
#line 408 "scanner_parser/parser.yy"
                                                                                                                                         {(yyval.type)=ShortType::String;}
#line 2629 "parser.tab.cc"
    break;

  case 31: /* ShortType: "'void'"  */
#line 408 "scanner_parser/parser.yy"
                                                                                                                                                                        {(yyval.type)=ShortType::Void;}
#line 2635 "parser.tab.cc"
    break;

  case 32: /* ShortType: "'bool'"  */
#line 408 "scanner_parser/parser.yy"
                                                                                                                                                                                                     {(yyval.type)=ShortType::Boolean;}
#line 2641 "parser.tab.cc"
    break;

  case 33: /* $@1: %empty  */
#line 411 "scanner_parser/parser.yy"
                            { current_composite = AST_COMPOSITE_TYPE_DECLARATION(); current_composite.kind = CompositeTypeKind::Record; current_composite.name = string((yyvsp[-1].string_val)); }
#line 2647 "parser.tab.cc"
    break;

  case 34: /* COMPOSITE_TYPE_DECLARATION: "'record'" "identifier" '{' $@1 RECORD_FIELD_LIST '}'  */
#line 412 "scanner_parser/parser.yy"
      { (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(current_composite); }
#line 2653 "parser.tab.cc"
    break;

  case 35: /* $@2: %empty  */
#line 413 "scanner_parser/parser.yy"
                          { current_composite = AST_COMPOSITE_TYPE_DECLARATION(); current_composite.kind = CompositeTypeKind::Enum; current_composite.name = string((yyvsp[-1].string_val)); }
#line 2659 "parser.tab.cc"
    break;

  case 36: /* COMPOSITE_TYPE_DECLARATION: "'enum'" "identifier" '{' $@2 ENUM_VARIANT_LIST '}'  */
#line 414 "scanner_parser/parser.yy"
      { (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(current_composite); }
#line 2665 "parser.tab.cc"
    break;

  case 37: /* COMPOSITE_TYPE_DECLARATION: "'option'" "identifier" "'<'" ShortType "'>'"  */
#line 416 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Option; d.name = string((yyvsp[-3].string_val)); d.payload_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2671 "parser.tab.cc"
    break;

  case 38: /* COMPOSITE_TYPE_DECLARATION: "'result'" "identifier" "'<'" ShortType ',' ShortType "'>'"  */
#line 418 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Result; d.name = string((yyvsp[-5].string_val)); d.payload_type = (yyvsp[-3].type); d.error_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2677 "parser.tab.cc"
    break;

  case 39: /* COMPOSITE_TYPE_DECLARATION: "'slice'" "identifier" "'<'" ShortType "'>'"  */
#line 420 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Slice; d.name = string((yyvsp[-3].string_val)); d.payload_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2683 "parser.tab.cc"
    break;

  case 42: /* RECORD_FIELD: ShortType "identifier" ';'  */
#line 427 "scanner_parser/parser.yy"
                               { current_composite.fields.push_back(AST_COMPOSITE_FIELD{string((yyvsp[-1].string_val)), (yyvsp[-2].type)}); }
#line 2689 "parser.tab.cc"
    break;

  case 45: /* ENUM_VARIANT: "identifier" ';'  */
#line 434 "scanner_parser/parser.yy"
                     { current_composite.variants.push_back(string((yyvsp[-1].string_val))); }
#line 2695 "parser.tab.cc"
    break;

  case 46: /* DECLARATION_STATEMENT_RULE: ShortType DECLARATION_VARIABLE_LIST_RULE  */
#line 437 "scanner_parser/parser.yy"
                                               { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setType((yyvsp[-1].type)); located((yyval.decl_block), (yyloc)); }
#line 2701 "parser.tab.cc"
    break;

  case 47: /* DECLARATION_STATEMENT_RULE: "type identifier" DECLARATION_VARIABLE_LIST_RULE  */
#line 438 "scanner_parser/parser.yy"
                                                     { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setCompositeType(string((yyvsp[-1].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2707 "parser.tab.cc"
    break;

  case 48: /* DECLARATION_STATEMENT_RULE: COMPOSITE_TYPE_DECLARATION  */
#line 439 "scanner_parser/parser.yy"
                                 { (yyval.decl_block)=(yyvsp[0].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2713 "parser.tab.cc"
    break;

  case 49: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' "identifier"  */
#line 442 "scanner_parser/parser.yy"
                                                    { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2719 "parser.tab.cc"
    break;

  case 50: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' "identifier" '[' "integer literal" ']'  */
#line 443 "scanner_parser/parser.yy"
                                                                        { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; (yyval.decl_block)=(yyvsp[-5].decl_block); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); located((yyval.decl_block), (yyloc)); }
#line 2725 "parser.tab.cc"
    break;

  case 51: /* DECLARATION_VARIABLE_LIST_RULE: "identifier"  */
#line 444 "scanner_parser/parser.yy"
                 { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); }
#line 2731 "parser.tab.cc"
    break;

  case 52: /* DECLARATION_VARIABLE_LIST_RULE: "identifier" '[' "integer literal" ']'  */
#line 445 "scanner_parser/parser.yy"
                                     { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); }
#line 2737 "parser.tab.cc"
    break;

  case 53: /* DECLARATION_VARIABLE_LIST_RULE: %empty  */
#line 446 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2743 "parser.tab.cc"
    break;

  case 54: /* LOGIC_BLOCK: TOP_LEVEL_STATEMENT_LIST_RULE  */
#line 455 "scanner_parser/parser.yy"
                                           { (yyval.code_block)=located(new AST_LOGIC_BLOCK((yyvsp[0].block_statement)), (yyloc)); }
#line 2749 "parser.tab.cc"
    break;

  case 55: /* TOP_LEVEL_STATEMENT_LIST_RULE: TOP_LEVEL_STATEMENT_LIST_RULE EXECUTABLE_STATEMENT_RULE  */
#line 457 "scanner_parser/parser.yy"
                                                              { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2755 "parser.tab.cc"
    break;

  case 56: /* TOP_LEVEL_STATEMENT_LIST_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 458 "scanner_parser/parser.yy"
                                { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2761 "parser.tab.cc"
    break;

  case 57: /* STATEMENT_BLOCK_RULE: '{' STATEMENT_LIST_RULE '}'  */
#line 459 "scanner_parser/parser.yy"
                                                  { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->setLexicalScope(true); located((yyval.block_statement), (yyloc)); }
#line 2767 "parser.tab.cc"
    break;

  case 58: /* STATEMENT_LIST_RULE: STATEMENT_LIST_RULE STATEMENT_RULE  */
#line 461 "scanner_parser/parser.yy"
                                         { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2773 "parser.tab.cc"
    break;

  case 59: /* STATEMENT_LIST_RULE: STATEMENT_RULE  */
#line 462 "scanner_parser/parser.yy"
                     { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2779 "parser.tab.cc"
    break;

  case 60: /* STATEMENT_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 465 "scanner_parser/parser.yy"
                                { (yyval.statement)=(yyvsp[0].statement); }
#line 2785 "parser.tab.cc"
    break;

  case 61: /* STATEMENT_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 466 "scanner_parser/parser.yy"
                                     { (yyval.statement)=(yyvsp[-1].decl_block); located((yyval.statement), (yyloc)); }
#line 2791 "parser.tab.cc"
    break;

  case 62: /* EXECUTABLE_STATEMENT_RULE: MODEL_DECLARATION  */
#line 469 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].model_decl); }
#line 2797 "parser.tab.cc"
    break;

  case 63: /* EXECUTABLE_STATEMENT_RULE: TENSOR_DECLARATION  */
#line 470 "scanner_parser/parser.yy"
                         { (yyval.statement)=(yyvsp[0].tensor_decl); }
#line 2803 "parser.tab.cc"
    break;

  case 64: /* EXECUTABLE_STATEMENT_RULE: GREENAI_CONTRACT  */
#line 471 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].greenai_contract); }
#line 2809 "parser.tab.cc"
    break;

  case 65: /* EXECUTABLE_STATEMENT_RULE: GREENAI_MEASUREMENT  */
#line 472 "scanner_parser/parser.yy"
                          { (yyval.statement)=(yyvsp[0].greenai_measure); }
#line 2815 "parser.tab.cc"
    break;

  case 66: /* EXECUTABLE_STATEMENT_RULE: C3ECO_DECLARATION  */
#line 473 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].c3eco_decl); }
#line 2821 "parser.tab.cc"
    break;

  case 67: /* EXECUTABLE_STATEMENT_RULE: INFER_STATEMENT  */
#line 474 "scanner_parser/parser.yy"
                      { (yyval.statement)=(yyvsp[0].infer_statement); }
#line 2827 "parser.tab.cc"
    break;

  case 68: /* EXECUTABLE_STATEMENT_RULE: LOAD_TENSOR_STATEMENT  */
#line 475 "scanner_parser/parser.yy"
                            { (yyval.statement)=(yyvsp[0].load_tensor_statement); }
#line 2833 "parser.tab.cc"
    break;

  case 69: /* EXECUTABLE_STATEMENT_RULE: RETURN_STATEMENT  */
#line 476 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].return_statement); }
#line 2839 "parser.tab.cc"
    break;

  case 70: /* EXECUTABLE_STATEMENT_RULE: "'continue'" ';'  */
#line 477 "scanner_parser/parser.yy"
                   { (yyval.statement)=located(new AST_CONTINUE(), (yyloc)); }
#line 2845 "parser.tab.cc"
    break;

  case 71: /* EXECUTABLE_STATEMENT_RULE: EXPRESSION_RULE ';'  */
#line 478 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE((yyvsp[-1].expression)), (yyloc)); }
#line 2851 "parser.tab.cc"
    break;

  case 72: /* EXECUTABLE_STATEMENT_RULE: VARIABLE_RULE '=' EXPRESSION_RULE ';'  */
#line 479 "scanner_parser/parser.yy"
                                            { (yyval.statement)=located(new AST_ASSIGNMENT_RULE((yyvsp[-3].variable),(yyvsp[-1].expression)), (yyloc)); }
#line 2857 "parser.tab.cc"
    break;

  case 73: /* EXECUTABLE_STATEMENT_RULE: STATEMENT_BLOCK_RULE  */
#line 480 "scanner_parser/parser.yy"
                           { (yyval.statement)=(yyvsp[0].block_statement); }
#line 2863 "parser.tab.cc"
    break;

  case 74: /* EXECUTABLE_STATEMENT_RULE: "'if'" EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 481 "scanner_parser/parser.yy"
                                              { (yyval.statement)=located(new AST_IF_STATEMENT((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2869 "parser.tab.cc"
    break;

  case 75: /* EXECUTABLE_STATEMENT_RULE: "'if'" EXPRESSION_RULE STATEMENT_BLOCK_RULE "'else'" STATEMENT_BLOCK_RULE  */
#line 482 "scanner_parser/parser.yy"
                                                                        { (yyval.statement)=located(new AST_IF_ELSE_STATEMENT((yyvsp[-3].expression),(yyvsp[-2].block_statement),(yyvsp[0].block_statement)), (yyloc)); }
#line 2875 "parser.tab.cc"
    break;

  case 76: /* EXECUTABLE_STATEMENT_RULE: "'loop'" VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 483 "scanner_parser/parser.yy"
                                                                                      { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-5].variable),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2881 "parser.tab.cc"
    break;

  case 77: /* EXECUTABLE_STATEMENT_RULE: "'loop'" VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 484 "scanner_parser/parser.yy"
                                                                                                          { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-7].variable),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2887 "parser.tab.cc"
    break;

  case 78: /* EXECUTABLE_STATEMENT_RULE: "'loop'" EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 485 "scanner_parser/parser.yy"
                                                { (yyval.statement)=located(new AST_WHILE_LOOP_STATEMENT_RULE((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2893 "parser.tab.cc"
    break;

  case 79: /* EXECUTABLE_STATEMENT_RULE: "'goto'" "identifier" ';'  */
#line 486 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2899 "parser.tab.cc"
    break;

  case 80: /* EXECUTABLE_STATEMENT_RULE: "'goto'" "identifier" "'if'" EXPRESSION_RULE ';'  */
#line 487 "scanner_parser/parser.yy"
                                             { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2905 "parser.tab.cc"
    break;

  case 81: /* EXECUTABLE_STATEMENT_RULE: "'goto'" "type identifier" "'if'" EXPRESSION_RULE ';'  */
#line 488 "scanner_parser/parser.yy"
                                                  { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2911 "parser.tab.cc"
    break;

  case 82: /* EXECUTABLE_STATEMENT_RULE: "'read'" READ_VARIABLE_LIST_RULE ';'  */
#line 489 "scanner_parser/parser.yy"
                                       { (yyval.statement)=(yyvsp[-1].read_statement); located((yyval.statement), (yyloc)); }
#line 2917 "parser.tab.cc"
    break;

  case 83: /* EXECUTABLE_STATEMENT_RULE: "'break'" ';'  */
#line 490 "scanner_parser/parser.yy"
                { (yyval.statement)=located(new AST_BREAK(), (yyloc)); }
#line 2923 "parser.tab.cc"
    break;

  case 84: /* EXECUTABLE_STATEMENT_RULE: "'print'" PRINT_VARIABLE_LIST_RULE ';'  */
#line 491 "scanner_parser/parser.yy"
                                         { (yyval.statement)=(yyvsp[-1].print_statement); located((yyval.statement), (yyloc)); }
#line 2929 "parser.tab.cc"
    break;

  case 85: /* EXECUTABLE_STATEMENT_RULE: GREENAI_REPORT_RULE ';'  */
#line 492 "scanner_parser/parser.yy"
                              { (yyval.statement)=(yyvsp[-1].greenai_report); located((yyval.statement), (yyloc)); }
#line 2935 "parser.tab.cc"
    break;

  case 86: /* EXECUTABLE_STATEMENT_RULE: AI_INFER_RULE ';'  */
#line 493 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[-1].ai_infer); located((yyval.statement), (yyloc)); }
#line 2941 "parser.tab.cc"
    break;

  case 87: /* EXECUTABLE_STATEMENT_RULE: "identifier" ':'  */
#line 494 "scanner_parser/parser.yy"
                     { (yyval.statement)=located(new AST_LABEL_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2947 "parser.tab.cc"
    break;

  case 88: /* EXECUTABLE_STATEMENT_RULE: ';'  */
#line 495 "scanner_parser/parser.yy"
          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE(located(new AST_LITERAL(1), (yyloc))), (yyloc)); }
#line 2953 "parser.tab.cc"
    break;

  case 89: /* RETURN_STATEMENT: "'return'" EXPRESSION_RULE ';'  */
#line 498 "scanner_parser/parser.yy"
                                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT((yyvsp[-1].expression)), (yyloc)); }
#line 2959 "parser.tab.cc"
    break;

  case 90: /* RETURN_STATEMENT: "'return'" ';'  */
#line 499 "scanner_parser/parser.yy"
                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT(), (yyloc)); }
#line 2965 "parser.tab.cc"
    break;

  case 91: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'->'" "identifier" ';'  */
#line 502 "scanner_parser/parser.yy"
                                                               { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2971 "parser.tab.cc"
    break;

  case 92: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'->'" "identifier" ',' INFER_TENSOR_LIST ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                     { std::vector<std::string> outs; outs.push_back(string((yyvsp[-3].string_val))); outs.insert(outs.end(), (yyvsp[-1].identifier_list)->begin(), (yyvsp[-1].identifier_list)->end()); (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},outs), (yyloc)); }
#line 2977 "parser.tab.cc"
    break;

  case 93: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'->'" '(' INFER_TENSOR_LIST ')' ';'  */
#line 504 "scanner_parser/parser.yy"
                                                                              { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},*(yyvsp[-2].identifier_list)), (yyloc)); }
#line 2983 "parser.tab.cc"
    break;

  case 94: /* INFER_STATEMENT: "'infer'" "identifier" '(' INFER_MULTI_TENSOR_LIST ')' "'->'" INFER_OUTPUT_LIST ';'  */
#line 505 "scanner_parser/parser.yy"
                                                                                   { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),*(yyvsp[-4].identifier_list),*(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2989 "parser.tab.cc"
    break;

  case 95: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'>'" "identifier" ';'  */
#line 506 "scanner_parser/parser.yy"
                                                                 { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2995 "parser.tab.cc"
    break;

  case 96: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'>'" "identifier" ',' INFER_TENSOR_LIST ';'  */
#line 507 "scanner_parser/parser.yy"
                                                                                       { std::vector<std::string> outs; outs.push_back(string((yyvsp[-3].string_val))); outs.insert(outs.end(), (yyvsp[-1].identifier_list)->begin(), (yyvsp[-1].identifier_list)->end()); (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},outs), (yyloc)); }
#line 3001 "parser.tab.cc"
    break;

  case 97: /* INFER_STATEMENT: "'infer'" "identifier" '(' "identifier" ')' "'>'" '(' INFER_TENSOR_LIST ')' ';'  */
#line 508 "scanner_parser/parser.yy"
                                                                                { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},*(yyvsp[-2].identifier_list)), (yyloc)); }
#line 3007 "parser.tab.cc"
    break;

  case 98: /* INFER_STATEMENT: "'infer'" "identifier" '(' INFER_MULTI_TENSOR_LIST ')' "'>'" INFER_OUTPUT_LIST ';'  */
#line 509 "scanner_parser/parser.yy"
                                                                                     { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),*(yyvsp[-4].identifier_list),*(yyvsp[-1].identifier_list)), (yyloc)); }
#line 3013 "parser.tab.cc"
    break;

  case 99: /* INFER_TENSOR_LIST: "identifier"  */
#line 511 "scanner_parser/parser.yy"
                 { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[0].string_val))}); }
#line 3019 "parser.tab.cc"
    break;

  case 100: /* INFER_TENSOR_LIST: INFER_TENSOR_LIST ',' "identifier"  */
#line 512 "scanner_parser/parser.yy"
                                       { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 3025 "parser.tab.cc"
    break;

  case 101: /* INFER_MULTI_TENSOR_LIST: "identifier" ',' "identifier"  */
#line 514 "scanner_parser/parser.yy"
                                { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[-2].string_val)),string((yyvsp[0].string_val))}); }
#line 3031 "parser.tab.cc"
    break;

  case 102: /* INFER_MULTI_TENSOR_LIST: INFER_MULTI_TENSOR_LIST ',' "identifier"  */
#line 515 "scanner_parser/parser.yy"
                                             { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 3037 "parser.tab.cc"
    break;

  case 103: /* INFER_OUTPUT_LIST: INFER_TENSOR_LIST  */
#line 517 "scanner_parser/parser.yy"
                        { (yyval.identifier_list)=(yyvsp[0].identifier_list); }
#line 3043 "parser.tab.cc"
    break;

  case 104: /* INFER_OUTPUT_LIST: '(' INFER_TENSOR_LIST ')'  */
#line 518 "scanner_parser/parser.yy"
                                { (yyval.identifier_list)=(yyvsp[-1].identifier_list); }
#line 3049 "parser.tab.cc"
    break;

  case 105: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" '(' "identifier" ',' EXPRESSION_RULE ')' ';'  */
#line 521 "scanner_parser/parser.yy"
                                                             { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-4].string_val)),(yyvsp[-2].expression),nullptr), (yyloc)); }
#line 3055 "parser.tab.cc"
    break;

  case 106: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" '(' "identifier" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')' ';'  */
#line 522 "scanner_parser/parser.yy"
                                                                                 { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-6].string_val)),(yyvsp[-4].expression),(yyvsp[-2].expression)), (yyloc)); }
#line 3061 "parser.tab.cc"
    break;

  case 107: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" "identifier" ',' EXPRESSION_RULE ';'  */
#line 523 "scanner_parser/parser.yy"
                                                     { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-3].string_val)),(yyvsp[-1].expression),nullptr), (yyloc)); }
#line 3067 "parser.tab.cc"
    break;

  case 108: /* LOAD_TENSOR_STATEMENT: "'load_tensor'" "identifier" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ';'  */
#line 524 "scanner_parser/parser.yy"
                                                                         { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-5].string_val)),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc)); }
#line 3073 "parser.tab.cc"
    break;

  case 109: /* TENSOR_DECLARATION: "'tensor'" "identifier" PRECISION_NAME "string literal" TENSOR_INITIALIZER ';'  */
#line 526 "scanner_parser/parser.yy"
                                                                                           {
    TensorDeclarationData d; d.name=(yyvsp[-4].string_val); d.element_type=(yyvsp[-3].string_val); d.shape_csv=string((yyvsp[-2].string_val)).substr(1,string((yyvsp[-2].string_val)).size()-2); d.dynamic=(d.shape_csv=="dynamic" || d.shape_csv.find('?')!=string::npos); d.rank=d.dynamic?0:1;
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
#line 3098 "parser.tab.cc"
    break;

  case 110: /* TENSOR_DECLARATION: "'tensor'" "identifier" PRECISION_NAME '[' EXPRESSION_LIST_RULE ']' TENSOR_INITIALIZER ';'  */
#line 546 "scanner_parser/parser.yy"
                                                                                       {
    TensorDeclarationData d; d.name=(yyvsp[-6].string_val); d.element_type=(yyvsp[-5].string_val); d.shape_csv="dynamic"; d.dynamic=true;
    d.dynamic_dims=*(yyvsp[-3].expression_list); d.rank=static_cast<int>(d.dynamic_dims.size()); d.total_elements=0;
    if((yyvsp[-1].tensor_values)) { d.initialized=true; d.values=*(yyvsp[-1].tensor_values); }
    (yyval.tensor_decl)=located(new AST_TENSOR_DECLARATION(d), (yyloc));
}
#line 3109 "parser.tab.cc"
    break;

  case 111: /* TENSOR_DECLARATION: "'tensor'" "type identifier" PRECISION_NAME '[' EXPRESSION_LIST_RULE ']' TENSOR_INITIALIZER ';'  */
#line 552 "scanner_parser/parser.yy"
                                                                                            {
    TensorDeclarationData d; d.name=(yyvsp[-6].string_val); d.element_type=(yyvsp[-5].string_val); d.shape_csv="dynamic"; d.dynamic=true;
    d.dynamic_dims=*(yyvsp[-3].expression_list); d.rank=static_cast<int>(d.dynamic_dims.size()); d.total_elements=0;
    if((yyvsp[-1].tensor_values)) { d.initialized=true; d.values=*(yyvsp[-1].tensor_values); }
    (yyval.tensor_decl)=located(new AST_TENSOR_DECLARATION(d), (yyloc));
}
#line 3120 "parser.tab.cc"
    break;

  case 112: /* TENSOR_DECLARATION: "'tensor'" "type identifier" PRECISION_NAME "string literal" TENSOR_INITIALIZER ';'  */
#line 558 "scanner_parser/parser.yy"
                                                                              {
    TensorDeclarationData d; d.name=(yyvsp[-4].string_val); d.element_type=(yyvsp[-3].string_val); d.shape_csv=string((yyvsp[-2].string_val)).substr(1,string((yyvsp[-2].string_val)).size()-2); d.dynamic=(d.shape_csv=="dynamic" || d.shape_csv.find('?')!=string::npos); d.rank=d.dynamic?0:1;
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
#line 3145 "parser.tab.cc"
    break;

  case 113: /* TENSOR_INITIALIZER: %empty  */
#line 578 "scanner_parser/parser.yy"
                           { (yyval.tensor_values)=nullptr; }
#line 3151 "parser.tab.cc"
    break;

  case 114: /* TENSOR_INITIALIZER: '=' '[' TENSOR_VALUES ']'  */
#line 579 "scanner_parser/parser.yy"
                                { (yyval.tensor_values)=(yyvsp[-1].tensor_values); }
#line 3157 "parser.tab.cc"
    break;

  case 115: /* TENSOR_INITIALIZER: '=' '[' ']'  */
#line 580 "scanner_parser/parser.yy"
                  { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>()); }
#line 3163 "parser.tab.cc"
    break;

  case 116: /* TENSOR_VALUES: TENSOR_NUMBER  */
#line 581 "scanner_parser/parser.yy"
                             { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>{(yyvsp[0].float_val)}); }
#line 3169 "parser.tab.cc"
    break;

  case 117: /* TENSOR_VALUES: TENSOR_VALUES ',' TENSOR_NUMBER  */
#line 582 "scanner_parser/parser.yy"
                                      {
        if((yyvsp[-2].tensor_values)->size()>=65536) { yyerror("tensor initializer exceeds 65536 elements"); YYERROR; }
        (yyval.tensor_values)=(yyvsp[-2].tensor_values); (yyval.tensor_values)->push_back((yyvsp[0].float_val));
    }
#line 3178 "parser.tab.cc"
    break;

  case 118: /* TENSOR_NUMBER: "integer literal"  */
#line 586 "scanner_parser/parser.yy"
                           { (yyval.float_val)=(yyvsp[0].integer_token).tensor; }
#line 3184 "parser.tab.cc"
    break;

  case 119: /* TENSOR_NUMBER: "float literal"  */
#line 587 "scanner_parser/parser.yy"
                    { (yyval.float_val)=(yyvsp[0].float_val); }
#line 3190 "parser.tab.cc"
    break;

  case 120: /* TENSOR_NUMBER: '-' "integer literal"  */
#line 588 "scanner_parser/parser.yy"
                                   { (yyval.float_val)=-(yyvsp[0].integer_token).tensor; }
#line 3196 "parser.tab.cc"
    break;

  case 121: /* TENSOR_NUMBER: '-' "float literal"  */
#line 589 "scanner_parser/parser.yy"
                                     { (yyval.float_val)=-(yyvsp[0].float_val); }
#line 3202 "parser.tab.cc"
    break;

  case 122: /* TENSOR_NUMBER: "'true'"  */
#line 590 "scanner_parser/parser.yy"
           { (yyval.float_val)=1.0; }
#line 3208 "parser.tab.cc"
    break;

  case 123: /* TENSOR_NUMBER: "'false'"  */
#line 591 "scanner_parser/parser.yy"
            { (yyval.float_val)=0.0; }
#line 3214 "parser.tab.cc"
    break;

  case 124: /* $@3: %empty  */
#line 593 "scanner_parser/parser.yy"
                                        { current_model=ModelDeclarationData(); current_model.name=(yyvsp[-1].string_val); }
#line 3220 "parser.tab.cc"
    break;

  case 125: /* MODEL_DECLARATION: "'model'" "identifier" '{' $@3 MODEL_FIELD_LIST '}' ';'  */
#line 593 "scanner_parser/parser.yy"
                                                                                                                                  { (yyval.model_decl)=located(new AST_MODEL_DECLARATION(current_model), (yyloc)); }
#line 3226 "parser.tab.cc"
    break;

  case 128: /* MODEL_FIELD: "'format'" FORMAT_NAME ';'  */
#line 595 "scanner_parser/parser.yy"
                                    { current_model.format=(yyvsp[-1].string_val); }
#line 3232 "parser.tab.cc"
    break;

  case 129: /* MODEL_FIELD: "'path'" "string literal" ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                           { current_model.path=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 3238 "parser.tab.cc"
    break;

  case 130: /* MODEL_FIELD: "'task'" "string literal" ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                                                                                                                      { current_model.task=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 3244 "parser.tab.cc"
    break;

  case 131: /* MODEL_FIELD: "'precision'" PRECISION_NAME ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                      { current_model.precision=(yyvsp[-1].string_val); }
#line 3250 "parser.tab.cc"
    break;

  case 132: /* MODEL_FIELD: "'input_shape'" "string literal" ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                       { string shape_val=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); if(current_model.input_shape.empty()) current_model.input_shape=shape_val; current_model.input_shapes.push_back(shape_val); }
#line 3256 "parser.tab.cc"
    break;

  case 133: /* MODEL_FIELD: "'output_shape'" "string literal" ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { string shape_val=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); if(current_model.output_shape.empty()) current_model.output_shape=shape_val; current_model.output_shapes.push_back(shape_val); }
#line 3262 "parser.tab.cc"
    break;

  case 135: /* MODEL_FIELD: "'compact'" "'true'" ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_model.compact=true; }
#line 3268 "parser.tab.cc"
    break;

  case 136: /* MODEL_FIELD: "'compact'" "'false'" ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               { current_model.compact=false; }
#line 3274 "parser.tab.cc"
    break;

  case 137: /* MODEL_FIELD: "'quality_guardrail'" "identifier" "'>='" "integer literal" ';'  */
#line 595 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_model.has_quality_guardrail=true; current_model.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 3280 "parser.tab.cc"
    break;

  case 138: /* BACKEND_LIST: BACKEND_LIST ',' BACKEND_NAME  */
#line 596 "scanner_parser/parser.yy"
                                            { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 3286 "parser.tab.cc"
    break;

  case 139: /* BACKEND_LIST: BACKEND_NAME  */
#line 596 "scanner_parser/parser.yy"
                                                                                                               { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 3292 "parser.tab.cc"
    break;

  case 140: /* $@4: %empty  */
#line 598 "scanner_parser/parser.yy"
                                                    { current_contract=GreenAIContractData(); current_contract.name=(yyvsp[-1].string_val); }
#line 3298 "parser.tab.cc"
    break;

  case 141: /* GREENAI_CONTRACT: "'greenai_contract'" "identifier" '{' $@4 CONTRACT_FIELD_LIST '}' ';'  */
#line 598 "scanner_parser/parser.yy"
                                                                                                                                                      { (yyval.greenai_contract)=located(new AST_GREENAI_CONTRACT(current_contract), (yyloc)); }
#line 3304 "parser.tab.cc"
    break;

  case 144: /* CONTRACT_FIELD: "'functional_unit'" "string literal" ';'  */
#line 600 "scanner_parser/parser.yy"
                                                   { current_contract.functional_unit=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_functional_unit=true; }
#line 3310 "parser.tab.cc"
    break;

  case 145: /* CONTRACT_FIELD: "'success_criteria'" "string literal" ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                   { current_contract.success_criteria=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_success_criteria=true; }
#line 3316 "parser.tab.cc"
    break;

  case 146: /* CONTRACT_FIELD: "'boundary'" BOUNDARY_LIST ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                            { current_contract.has_boundary=true; }
#line 3322 "parser.tab.cc"
    break;

  case 147: /* CONTRACT_FIELD: "'measurement_quality'" MQ_NAME ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                      { current_contract.measurement_quality=(yyvsp[-1].string_val); current_contract.has_mq=true; }
#line 3328 "parser.tab.cc"
    break;

  case 148: /* CONTRACT_FIELD: "'data_quality'" DQ_NAME ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.data_quality=(yyvsp[-1].string_val); current_contract.has_dq=true; }
#line 3334 "parser.tab.cc"
    break;

  case 149: /* CONTRACT_FIELD: "'carbon_factor'" "'location'" "integer literal" ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.carbon_factor_scope="location"; current_contract.carbon_factor=(yyvsp[-1].integer_token); current_contract.has_carbon_factor=true; }
#line 3340 "parser.tab.cc"
    break;

  case 150: /* CONTRACT_FIELD: "'energy_budget_j'" "integer literal" ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.energy_budget_j=(yyvsp[-1].integer_token); }
#line 3346 "parser.tab.cc"
    break;

  case 151: /* CONTRACT_FIELD: "'carbon_budget_gco2e'" "integer literal" ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.carbon_budget_gco2e=(yyvsp[-1].integer_token); }
#line 3352 "parser.tab.cc"
    break;

  case 152: /* CONTRACT_FIELD: "'quality_guardrail'" "identifier" "'>='" "integer literal" ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.has_quality_guardrail=true; current_contract.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 3358 "parser.tab.cc"
    break;

  case 153: /* CONTRACT_FIELD: "'evidence_retention'" "string literal" ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          { current_contract.evidence_retention=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 3364 "parser.tab.cc"
    break;

  case 154: /* CONTRACT_FIELD: "'claims_mode'" "'evidence_only'" ';'  */
#line 600 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.claims_mode="evidence_only"; }
#line 3370 "parser.tab.cc"
    break;

  case 155: /* BOUNDARY_LIST: BOUNDARY_LIST ',' BOUNDARY_NAME  */
#line 601 "scanner_parser/parser.yy"
                                               { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 3376 "parser.tab.cc"
    break;

  case 156: /* BOUNDARY_LIST: BOUNDARY_NAME  */
#line 601 "scanner_parser/parser.yy"
                                                                                                            { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 3382 "parser.tab.cc"
    break;

  case 157: /* $@5: %empty  */
#line 603 "scanner_parser/parser.yy"
                                                    { current_measure=GreenAIMeasurementData(); current_measure.workload=(yyvsp[-1].string_val); }
#line 3388 "parser.tab.cc"
    break;

  case 158: /* GREENAI_MEASUREMENT: "'greenai_measure'" "identifier" '{' $@5 MEASURE_FIELD_LIST '}' ';'  */
#line 603 "scanner_parser/parser.yy"
                                                                                                                                                          { (yyval.greenai_measure)=located(new AST_GREENAI_MEASUREMENT(current_measure), (yyloc)); }
#line 3394 "parser.tab.cc"
    break;

  case 161: /* MEASURE_FIELD: "identifier" "integer literal" ';'  */
#line 605 "scanner_parser/parser.yy"
                                          { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; string n=(yyvsp[-2].string_val); if(n=="inferences") current_measure.inferences=(yyvsp[-1].integer_token); else if(n=="watts") current_measure.watts=(yyvsp[-1].integer_token); else if(n=="seconds") current_measure.seconds=(yyvsp[-1].integer_token); }
#line 3400 "parser.tab.cc"
    break;

  case 162: /* MEASURE_FIELD: "identifier" "identifier" ';'  */
#line 605 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 3406 "parser.tab.cc"
    break;

  case 163: /* MEASURE_FIELD: "type identifier" "identifier" ';'  */
#line 605 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                           { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 3412 "parser.tab.cc"
    break;

  case 164: /* $@6: %empty  */
#line 608 "scanner_parser/parser.yy"
                                           { shorthand_begin_c3eco(C3EcoDeclarationKind::CertificationProfile, (yyvsp[-1].string_val)); }
#line 3418 "parser.tab.cc"
    break;

  case 165: /* C3ECO_DECLARATION: "'certification_profile'" "identifier" '{' $@6 C3ECO_FIELD_LIST '}' ';'  */
#line 608 "scanner_parser/parser.yy"
                                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3424 "parser.tab.cc"
    break;

  case 166: /* $@7: %empty  */
#line 609 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::Certification, (yyvsp[-1].string_val)); }
#line 3430 "parser.tab.cc"
    break;

  case 167: /* C3ECO_DECLARATION: "'certification'" "identifier" '{' $@7 C3ECO_FIELD_LIST '}' ';'  */
#line 609 "scanner_parser/parser.yy"
                                                                                                                                { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3436 "parser.tab.cc"
    break;

  case 168: /* $@8: %empty  */
#line 610 "scanner_parser/parser.yy"
                                     { shorthand_begin_c3eco(C3EcoDeclarationKind::FunctionalUnit, (yyvsp[-1].string_val)); }
#line 3442 "parser.tab.cc"
    break;

  case 169: /* C3ECO_DECLARATION: "'functional_unit'" "identifier" '{' $@8 C3ECO_FIELD_LIST '}' ';'  */
#line 610 "scanner_parser/parser.yy"
                                                                                                                                   { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3448 "parser.tab.cc"
    break;

  case 170: /* $@9: %empty  */
#line 611 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Workload, (yyvsp[-1].string_val)); }
#line 3454 "parser.tab.cc"
    break;

  case 171: /* C3ECO_DECLARATION: "'workload'" "identifier" '{' $@9 C3ECO_FIELD_LIST '}' ';'  */
#line 611 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3460 "parser.tab.cc"
    break;

  case 172: /* $@10: %empty  */
#line 612 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Boundary, (yyvsp[-1].string_val)); }
#line 3466 "parser.tab.cc"
    break;

  case 173: /* C3ECO_DECLARATION: "'boundary'" "identifier" '{' $@10 C3ECO_FIELD_LIST '}' ';'  */
#line 612 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3472 "parser.tab.cc"
    break;

  case 174: /* $@11: %empty  */
#line 613 "scanner_parser/parser.yy"
                                      { shorthand_begin_c3eco(C3EcoDeclarationKind::MeasurementPlan, (yyvsp[-1].string_val)); }
#line 3478 "parser.tab.cc"
    break;

  case 175: /* C3ECO_DECLARATION: "'measurement_plan'" "identifier" '{' $@11 C3ECO_FIELD_LIST '}' ';'  */
#line 613 "scanner_parser/parser.yy"
                                                                                                                                     { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3484 "parser.tab.cc"
    break;

  case 176: /* $@12: %empty  */
#line 614 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::AILifecycle, (yyvsp[-1].string_val)); }
#line 3490 "parser.tab.cc"
    break;

  case 177: /* C3ECO_DECLARATION: "'ai_lifecycle'" "identifier" '{' $@12 C3ECO_FIELD_LIST '}' ';'  */
#line 614 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3496 "parser.tab.cc"
    break;

  case 178: /* $@13: %empty  */
#line 615 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::RAGPipeline, (yyvsp[-1].string_val)); }
#line 3502 "parser.tab.cc"
    break;

  case 179: /* C3ECO_DECLARATION: "'rag_pipeline'" "identifier" '{' $@13 C3ECO_FIELD_LIST '}' ';'  */
#line 615 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3508 "parser.tab.cc"
    break;

  case 180: /* $@14: %empty  */
#line 616 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::TokenBudget, (yyvsp[-1].string_val)); }
#line 3514 "parser.tab.cc"
    break;

  case 181: /* C3ECO_DECLARATION: "'token_budget'" "identifier" '{' $@14 C3ECO_FIELD_LIST '}' ';'  */
#line 616 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3520 "parser.tab.cc"
    break;

  case 182: /* $@15: %empty  */
#line 617 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::ModelRouting, (yyvsp[-1].string_val)); }
#line 3526 "parser.tab.cc"
    break;

  case 183: /* C3ECO_DECLARATION: "'model_routing'" "identifier" '{' $@15 C3ECO_FIELD_LIST '}' ';'  */
#line 617 "scanner_parser/parser.yy"
                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3532 "parser.tab.cc"
    break;

  case 184: /* $@16: %empty  */
#line 618 "scanner_parser/parser.yy"
                                { shorthand_begin_c3eco(C3EcoDeclarationKind::Guardrails, (yyvsp[-1].string_val)); }
#line 3538 "parser.tab.cc"
    break;

  case 185: /* C3ECO_DECLARATION: "'guardrails'" "identifier" '{' $@16 C3ECO_FIELD_LIST '}' ';'  */
#line 618 "scanner_parser/parser.yy"
                                                                                                                          { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3544 "parser.tab.cc"
    break;

  case 188: /* C3ECO_FIELD: C3ECO_FIELD_NAME "string literal" ';'  */
#line 621 "scanner_parser/parser.yy"
                                          { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::String, shorthand_unquote((yyvsp[-1].string_val))); }
#line 3550 "parser.tab.cc"
    break;

  case 189: /* C3ECO_FIELD: C3ECO_FIELD_NAME C3ECO_IDENTIFIER_VALUE ';'  */
#line 622 "scanner_parser/parser.yy"
                                                  { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Identifier, (yyvsp[-1].string_val) == nullptr ? "" : std::string((yyvsp[-1].string_val))); }
#line 3556 "parser.tab.cc"
    break;

  case 190: /* C3ECO_FIELD: C3ECO_FIELD_NAME "integer literal" ';'  */
#line 623 "scanner_parser/parser.yy"
                                       { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Integer, std::to_string((yyvsp[-1].integer_token))); }
#line 3562 "parser.tab.cc"
    break;

  case 191: /* C3ECO_FIELD: C3ECO_FIELD_NAME "float literal" ';'  */
#line 624 "scanner_parser/parser.yy"
                                         { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Decimal, shorthand_decimal_text((yyvsp[-1].float_val))); }
#line 3568 "parser.tab.cc"
    break;

  case 192: /* C3ECO_FIELD: C3ECO_FIELD_NAME "'true'" ';'  */
#line 625 "scanner_parser/parser.yy"
                                { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "true"); }
#line 3574 "parser.tab.cc"
    break;

  case 193: /* C3ECO_FIELD: C3ECO_FIELD_NAME "'false'" ';'  */
#line 626 "scanner_parser/parser.yy"
                                 { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "false"); }
#line 3580 "parser.tab.cc"
    break;

  case 194: /* C3ECO_FIELD_NAME: IDENT_TOKEN  */
#line 628 "scanner_parser/parser.yy"
                  { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3586 "parser.tab.cc"
    break;

  case 195: /* C3ECO_FIELD_NAME: "'carbon_factor'"  */
#line 629 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"carbon_factor"; }
#line 3592 "parser.tab.cc"
    break;

  case 196: /* C3ECO_FIELD_NAME: "'fallback'"  */
#line 630 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3598 "parser.tab.cc"
    break;

  case 197: /* C3ECO_FIELD_NAME: "'quality_guardrail'"  */
#line 631 "scanner_parser/parser.yy"
                        { (yyval.string_val)=(char*)"quality_guardrail"; }
#line 3604 "parser.tab.cc"
    break;

  case 198: /* C3ECO_FIELD_NAME: "'functional_unit'"  */
#line 632 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(char*)"functional_unit"; }
#line 3610 "parser.tab.cc"
    break;

  case 199: /* C3ECO_FIELD_NAME: "'boundary'"  */
#line 633 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"boundary"; }
#line 3616 "parser.tab.cc"
    break;

  case 200: /* C3ECO_IDENTIFIER_VALUE: "identifier"  */
#line 636 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3622 "parser.tab.cc"
    break;

  case 201: /* C3ECO_IDENTIFIER_VALUE: BOUNDARY_NAME  */
#line 637 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3628 "parser.tab.cc"
    break;

  case 202: /* C3ECO_IDENTIFIER_VALUE: MQ_NAME  */
#line 638 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3634 "parser.tab.cc"
    break;

  case 203: /* C3ECO_IDENTIFIER_VALUE: DQ_NAME  */
#line 639 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3640 "parser.tab.cc"
    break;

  case 204: /* C3ECO_IDENTIFIER_VALUE: "'location'"  */
#line 640 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"location"; }
#line 3646 "parser.tab.cc"
    break;

  case 205: /* C3ECO_IDENTIFIER_VALUE: "'evidence_only'"  */
#line 641 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"evidence_only"; }
#line 3652 "parser.tab.cc"
    break;

  case 206: /* C3ECO_IDENTIFIER_VALUE: "'fallback'"  */
#line 642 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3658 "parser.tab.cc"
    break;

  case 207: /* FORMAT_NAME: "'onnx'"  */
#line 644 "scanner_parser/parser.yy"
                  {(yyval.string_val)=(char*)"onnx";}
#line 3664 "parser.tab.cc"
    break;

  case 208: /* FORMAT_NAME: "'engine'"  */
#line 644 "scanner_parser/parser.yy"
                                               {(yyval.string_val)=(char*)"engine";}
#line 3670 "parser.tab.cc"
    break;

  case 209: /* FORMAT_NAME: "'torchscript'"  */
#line 644 "scanner_parser/parser.yy"
                                                                                   {(yyval.string_val)=(char*)"torchscript";}
#line 3676 "parser.tab.cc"
    break;

  case 210: /* FORMAT_NAME: "'openvino_ir'"  */
#line 644 "scanner_parser/parser.yy"
                                                                                                                            {(yyval.string_val)=(char*)"openvino_ir";}
#line 3682 "parser.tab.cc"
    break;

  case 211: /* FORMAT_NAME: "'gguf'"  */
#line 644 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"gguf";}
#line 3688 "parser.tab.cc"
    break;

  case 212: /* PRECISION_NAME: "'int8'"  */
#line 645 "scanner_parser/parser.yy"
                     {(yyval.string_val)=(char*)"int8";}
#line 3694 "parser.tab.cc"
    break;

  case 213: /* PRECISION_NAME: "'uint8'"  */
#line 645 "scanner_parser/parser.yy"
                                                 {(yyval.string_val)=(char*)"uint8";}
#line 3700 "parser.tab.cc"
    break;

  case 214: /* PRECISION_NAME: "'int4'"  */
#line 645 "scanner_parser/parser.yy"
                                                                             {(yyval.string_val)=(char*)"int4";}
#line 3706 "parser.tab.cc"
    break;

  case 215: /* PRECISION_NAME: "'int32'"  */
#line 645 "scanner_parser/parser.yy"
                                                                                                         {(yyval.string_val)=(char*)"int32";}
#line 3712 "parser.tab.cc"
    break;

  case 216: /* PRECISION_NAME: "'int64'"  */
#line 645 "scanner_parser/parser.yy"
                                                                                                                                      {(yyval.string_val)=(char*)"int64";}
#line 3718 "parser.tab.cc"
    break;

  case 217: /* PRECISION_NAME: "'bool'"  */
#line 645 "scanner_parser/parser.yy"
                                                                                                                                                                  {(yyval.string_val)=(char*)"bool";}
#line 3724 "parser.tab.cc"
    break;

  case 218: /* PRECISION_NAME: "'fp16'"  */
#line 645 "scanner_parser/parser.yy"
                                                                                                                                                                                             {(yyval.string_val)=(char*)"fp16";}
#line 3730 "parser.tab.cc"
    break;

  case 219: /* PRECISION_NAME: "'fp32'"  */
#line 645 "scanner_parser/parser.yy"
                                                                                                                                                                                                                        {(yyval.string_val)=(char*)"fp32";}
#line 3736 "parser.tab.cc"
    break;

  case 220: /* PRECISION_NAME: "'bf16'"  */
#line 645 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                   {(yyval.string_val)=(char*)"bf16";}
#line 3742 "parser.tab.cc"
    break;

  case 221: /* PRECISION_NAME: "'fp64'"  */
#line 645 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                              {(yyval.string_val)=(char*)"fp64";}
#line 3748 "parser.tab.cc"
    break;

  case 222: /* PRECISION_NAME: "'float'"  */
#line 645 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                          {(yyval.string_val)=(char*)"float";}
#line 3754 "parser.tab.cc"
    break;

  case 223: /* BACKEND_NAME: "'tensorrt'"  */
#line 646 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"tensorrt";}
#line 3760 "parser.tab.cc"
    break;

  case 224: /* BACKEND_NAME: "'onnxruntime_tensorrt'"  */
#line 646 "scanner_parser/parser.yy"
                                                                      {(yyval.string_val)=(char*)"onnxruntime_tensorrt";}
#line 3766 "parser.tab.cc"
    break;

  case 225: /* BACKEND_NAME: "'onnxruntime_cuda'"  */
#line 646 "scanner_parser/parser.yy"
                                                                                                                             {(yyval.string_val)=(char*)"onnxruntime_cuda";}
#line 3772 "parser.tab.cc"
    break;

  case 226: /* BACKEND_NAME: "'onnxruntime_cpu'"  */
#line 646 "scanner_parser/parser.yy"
                                                                                                                                                                               {(yyval.string_val)=(char*)"onnxruntime_cpu";}
#line 3778 "parser.tab.cc"
    break;

  case 227: /* BACKEND_NAME: "'openvino'"  */
#line 646 "scanner_parser/parser.yy"
                                                                                                                                                                                                                         {(yyval.string_val)=(char*)"openvino";}
#line 3784 "parser.tab.cc"
    break;

  case 228: /* BACKEND_NAME: "'libtorch'"  */
#line 646 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                            {(yyval.string_val)=(char*)"libtorch";}
#line 3790 "parser.tab.cc"
    break;

  case 229: /* BACKEND_NAME: "'llamacpp'"  */
#line 646 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                               {(yyval.string_val)=(char*)"llamacpp";}
#line 3796 "parser.tab.cc"
    break;

  case 230: /* BACKEND_NAME: "'fallback'"  */
#line 646 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                  {(yyval.string_val)=(char*)"fallback";}
#line 3802 "parser.tab.cc"
    break;

  case 231: /* MQ_NAME: "'MQ1'"  */
#line 647 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"MQ1";}
#line 3808 "parser.tab.cc"
    break;

  case 232: /* MQ_NAME: "'MQ2'"  */
#line 647 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"MQ2";}
#line 3814 "parser.tab.cc"
    break;

  case 233: /* MQ_NAME: "'MQ3'"  */
#line 647 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"MQ3";}
#line 3820 "parser.tab.cc"
    break;

  case 234: /* MQ_NAME: "'MQ4'"  */
#line 647 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"MQ4";}
#line 3826 "parser.tab.cc"
    break;

  case 235: /* DQ_NAME: "'DQ1'"  */
#line 648 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"DQ1";}
#line 3832 "parser.tab.cc"
    break;

  case 236: /* DQ_NAME: "'DQ2'"  */
#line 648 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"DQ2";}
#line 3838 "parser.tab.cc"
    break;

  case 237: /* DQ_NAME: "'DQ3'"  */
#line 648 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"DQ3";}
#line 3844 "parser.tab.cc"
    break;

  case 238: /* DQ_NAME: "'DQ4'"  */
#line 648 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"DQ4";}
#line 3850 "parser.tab.cc"
    break;

  case 239: /* BOUNDARY_NAME: "'compute'"  */
#line 649 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"compute";}
#line 3856 "parser.tab.cc"
    break;

  case 240: /* BOUNDARY_NAME: "'accelerator'"  */
#line 649 "scanner_parser/parser.yy"
                                                            {(yyval.string_val)=(char*)"accelerator";}
#line 3862 "parser.tab.cc"
    break;

  case 241: /* BOUNDARY_NAME: "'storage'"  */
#line 649 "scanner_parser/parser.yy"
                                                                                                 {(yyval.string_val)=(char*)"storage";}
#line 3868 "parser.tab.cc"
    break;

  case 242: /* BOUNDARY_NAME: "'network'"  */
#line 649 "scanner_parser/parser.yy"
                                                                                                                                  {(yyval.string_val)=(char*)"network";}
#line 3874 "parser.tab.cc"
    break;

  case 243: /* BOUNDARY_NAME: "'ci_cd'"  */
#line 649 "scanner_parser/parser.yy"
                                                                                                                                                                 {(yyval.string_val)=(char*)"ci_cd";}
#line 3880 "parser.tab.cc"
    break;

  case 244: /* BOUNDARY_NAME: "'thirdparty'"  */
#line 649 "scanner_parser/parser.yy"
                                                                                                                                                                                                   {(yyval.string_val)=(char*)"thirdparty";}
#line 3886 "parser.tab.cc"
    break;

  case 245: /* AI_INFER_RULE: "'ai_infer'" '(' "string literal" ',' "string literal" ',' "string literal" ')'  */
#line 651 "scanner_parser/parser.yy"
                                                                                             {
    if ((string((yyvsp[-7].string_val))!="ai_infer" && string((yyvsp[-7].string_val))!="aiinfer")) {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedAIInferBuiltin,
                                    "expected ai_infer builtin", (yyloc));
        YYERROR;
    }
    (yyval.ai_infer)=located(new AST_AI_INFER_RULE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),string((yyvsp[-1].string_val))), (yyloc));
}
#line 3899 "parser.tab.cc"
    break;

  case 246: /* GREENAI_REPORT_RULE: "'greenai'" '(' "string literal" ',' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')'  */
#line 660 "scanner_parser/parser.yy"
                                                                                                                               {
    if (string((yyvsp[-9].string_val))!="greenai") {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedGreenAIReportBuiltin,
                                    "expected greenai report builtin", (yyloc));
        YYERROR;
    }
    (yyval.greenai_report)=located(new AST_GREENAI_REPORT_RULE(string((yyvsp[-7].string_val)),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc));
}
#line 3912 "parser.tab.cc"
    break;

  case 247: /* EXPRESSION_RULE: EXPRESSION_RULE '+' EXPRESSION_RULE  */
#line 670 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"+"), (yyloc)); }
#line 3918 "parser.tab.cc"
    break;

  case 248: /* EXPRESSION_RULE: EXPRESSION_RULE '-' EXPRESSION_RULE  */
#line 671 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"-"), (yyloc)); }
#line 3924 "parser.tab.cc"
    break;

  case 249: /* EXPRESSION_RULE: EXPRESSION_RULE '*' EXPRESSION_RULE  */
#line 672 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"*"), (yyloc)); }
#line 3930 "parser.tab.cc"
    break;

  case 250: /* EXPRESSION_RULE: EXPRESSION_RULE '/' EXPRESSION_RULE  */
#line 673 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"/"), (yyloc)); }
#line 3936 "parser.tab.cc"
    break;

  case 251: /* EXPRESSION_RULE: EXPRESSION_RULE '%' EXPRESSION_RULE  */
#line 674 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"%"), (yyloc)); }
#line 3942 "parser.tab.cc"
    break;

  case 252: /* EXPRESSION_RULE: EXPRESSION_RULE "'<'" EXPRESSION_RULE  */
#line 675 "scanner_parser/parser.yy"
                                           { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<"), (yyloc)); }
#line 3948 "parser.tab.cc"
    break;

  case 253: /* EXPRESSION_RULE: EXPRESSION_RULE "'<='" EXPRESSION_RULE  */
#line 676 "scanner_parser/parser.yy"
                                                    { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<="), (yyloc)); }
#line 3954 "parser.tab.cc"
    break;

  case 254: /* EXPRESSION_RULE: EXPRESSION_RULE "'>'" EXPRESSION_RULE  */
#line 677 "scanner_parser/parser.yy"
                                              { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">"), (yyloc)); }
#line 3960 "parser.tab.cc"
    break;

  case 255: /* EXPRESSION_RULE: EXPRESSION_RULE "'>='" EXPRESSION_RULE  */
#line 678 "scanner_parser/parser.yy"
                                                       { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">="), (yyloc)); }
#line 3966 "parser.tab.cc"
    break;

  case 256: /* EXPRESSION_RULE: EXPRESSION_RULE "'=='" EXPRESSION_RULE  */
#line 679 "scanner_parser/parser.yy"
                                            { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"=="), (yyloc)); }
#line 3972 "parser.tab.cc"
    break;

  case 257: /* EXPRESSION_RULE: EXPRESSION_RULE "'!='" EXPRESSION_RULE  */
#line 680 "scanner_parser/parser.yy"
                                                { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"!="), (yyloc)); }
#line 3978 "parser.tab.cc"
    break;

  case 258: /* EXPRESSION_RULE: EXPRESSION_RULE "'||'" EXPRESSION_RULE  */
#line 681 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"||"), (yyloc)); }
#line 3984 "parser.tab.cc"
    break;

  case 259: /* EXPRESSION_RULE: EXPRESSION_RULE "'&&'" EXPRESSION_RULE  */
#line 682 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"&&"), (yyloc)); }
#line 3990 "parser.tab.cc"
    break;

  case 260: /* EXPRESSION_RULE: '-' EXPRESSION_RULE  */
#line 683 "scanner_parser/parser.yy"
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
#line 4011 "parser.tab.cc"
    break;

  case 261: /* EXPRESSION_RULE: '!' EXPRESSION_RULE  */
#line 699 "scanner_parser/parser.yy"
                          { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[0].expression),"!"), (yyloc)); }
#line 4017 "parser.tab.cc"
    break;

  case 262: /* EXPRESSION_RULE: INT_CAST '(' EXPRESSION_RULE ')'  */
#line 700 "scanner_parser/parser.yy"
                                       { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[-1].expression),"int"), (yyloc)); }
#line 4023 "parser.tab.cc"
    break;

  case 263: /* EXPRESSION_RULE: FLOAT_CAST '(' EXPRESSION_RULE ')'  */
#line 701 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[-1].expression),"float"), (yyloc)); }
#line 4029 "parser.tab.cc"
    break;

  case 264: /* EXPRESSION_RULE: '(' EXPRESSION_RULE ')'  */
#line 702 "scanner_parser/parser.yy"
                              { (yyval.expression)=(yyvsp[-1].expression); located((yyval.expression), (yyloc)); }
#line 4035 "parser.tab.cc"
    break;

  case 265: /* EXPRESSION_RULE: "identifier" '(' EXPRESSION_LIST_OPT ')'  */
#line 703 "scanner_parser/parser.yy"
                                             { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 4041 "parser.tab.cc"
    break;

  case 266: /* EXPRESSION_RULE: "identifier" '.' "identifier" '(' EXPRESSION_LIST_OPT ')'  */
#line 704 "scanner_parser/parser.yy"
                                                            { (yyval.expression)=located(new AST_MEMBER_CALL_EXPRESSION(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 4047 "parser.tab.cc"
    break;

  case 267: /* EXPRESSION_RULE: "identifier" '.' "identifier" '.' "identifier" '(' EXPRESSION_LIST_OPT ')'  */
#line 705 "scanner_parser/parser.yy"
                                                                           { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-7].string_val))+"."+string((yyvsp[-5].string_val))+"."+string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 4053 "parser.tab.cc"
    break;

  case 268: /* EXPRESSION_RULE: "identifier" '.' "'tensor'" '.' "identifier" '(' EXPRESSION_LIST_OPT ')'  */
#line 706 "scanner_parser/parser.yy"
                                                                       { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-7].string_val))+".tensor."+string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 4059 "parser.tab.cc"
    break;

  case 269: /* EXPRESSION_RULE: VARIABLE_RULE  */
#line 707 "scanner_parser/parser.yy"
                    { (yyval.expression)=(yyvsp[0].variable); }
#line 4065 "parser.tab.cc"
    break;

  case 270: /* EXPRESSION_RULE: "integer literal"  */
#line 708 "scanner_parser/parser.yy"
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
#line 4081 "parser.tab.cc"
    break;

  case 271: /* EXPRESSION_RULE: "float literal"  */
#line 719 "scanner_parser/parser.yy"
                    { (yyval.expression)=located(new AST_FLOAT_LITERAL((yyvsp[0].float_val)), (yyloc)); }
#line 4087 "parser.tab.cc"
    break;

  case 272: /* EXPRESSION_RULE: "string literal"  */
#line 720 "scanner_parser/parser.yy"
                     { (yyval.expression)=located(new AST_STRING_LITERAL(string((yyvsp[0].string_val))), (yyloc)); }
#line 4093 "parser.tab.cc"
    break;

  case 273: /* EXPRESSION_RULE: "'true'"  */
#line 721 "scanner_parser/parser.yy"
           { (yyval.expression)=located(new AST_BOOL_LITERAL(true), (yyloc)); }
#line 4099 "parser.tab.cc"
    break;

  case 274: /* EXPRESSION_RULE: "'false'"  */
#line 722 "scanner_parser/parser.yy"
            { (yyval.expression)=located(new AST_BOOL_LITERAL(false), (yyloc)); }
#line 4105 "parser.tab.cc"
    break;

  case 275: /* EXPRESSION_LIST_OPT: EXPRESSION_LIST_RULE  */
#line 725 "scanner_parser/parser.yy"
                           { (yyval.expression_list)=(yyvsp[0].expression_list); }
#line 4111 "parser.tab.cc"
    break;

  case 276: /* EXPRESSION_LIST_OPT: %empty  */
#line 726 "scanner_parser/parser.yy"
             { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); }
#line 4117 "parser.tab.cc"
    break;

  case 277: /* EXPRESSION_LIST_RULE: EXPRESSION_LIST_RULE ',' EXPRESSION_RULE  */
#line 729 "scanner_parser/parser.yy"
                                               { (yyval.expression_list)=(yyvsp[-2].expression_list); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 4123 "parser.tab.cc"
    break;

  case 278: /* EXPRESSION_LIST_RULE: EXPRESSION_RULE  */
#line 730 "scanner_parser/parser.yy"
                      { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 4129 "parser.tab.cc"
    break;

  case 279: /* VARIABLE_RULE: "identifier"  */
#line 733 "scanner_parser/parser.yy"
                 { (yyval.variable)=located(new AST_SIMPLE_VARIABLE(string((yyvsp[0].string_val))), (yyloc)); }
#line 4135 "parser.tab.cc"
    break;

  case 280: /* VARIABLE_RULE: "identifier" '[' EXPRESSION_RULE ']'  */
#line 734 "scanner_parser/parser.yy"
                                         { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 4141 "parser.tab.cc"
    break;

  case 281: /* VARIABLE_RULE: "identifier" '[' EXPRESSION_RULE ',' EXPRESSION_LIST_RULE ']'  */
#line 735 "scanner_parser/parser.yy"
                                                                  { std::vector<AST_EXPRESSION_RULE *> idxs; idxs.push_back((yyvsp[-3].expression)); idxs.insert(idxs.end(), (yyvsp[-1].expression_list)->begin(), (yyvsp[-1].expression_list)->end()); (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-5].string_val)), idxs), (yyloc)); }
#line 4147 "parser.tab.cc"
    break;

  case 282: /* VARIABLE_RULE: "identifier" '.' "identifier"  */
#line 736 "scanner_parser/parser.yy"
                                { (yyval.variable)=located(new AST_MEMBER_VARIABLE(string((yyvsp[-2].string_val)),string((yyvsp[0].string_val))), (yyloc)); }
#line 4153 "parser.tab.cc"
    break;

  case 283: /* VARIABLE_RULE: "identifier" '.' "identifier" '[' EXPRESSION_RULE ']'  */
#line 737 "scanner_parser/parser.yy"
                                                        { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 4159 "parser.tab.cc"
    break;

  case 284: /* READ_VARIABLE_LIST_RULE: READ_VARIABLE_LIST_RULE ',' VARIABLE_RULE  */
#line 740 "scanner_parser/parser.yy"
                                                { (yyval.read_statement)=(yyvsp[-2].read_statement); (yyval.read_statement)->push_back((yyvsp[0].variable)); located((yyval.read_statement), (yyloc)); }
#line 4165 "parser.tab.cc"
    break;

  case 285: /* READ_VARIABLE_LIST_RULE: VARIABLE_RULE  */
#line 741 "scanner_parser/parser.yy"
                    { (yyval.read_statement)=located(new AST_READ_RULE(), (yyloc)); (yyval.read_statement)->push_back((yyvsp[0].variable)); }
#line 4171 "parser.tab.cc"
    break;

  case 286: /* PRINT_VARIABLE_LIST_RULE: PRINT_VARIABLE_LIST_RULE ',' EXPRESSION_RULE  */
#line 744 "scanner_parser/parser.yy"
                                                   { (yyval.print_statement)=(yyvsp[-2].print_statement); (yyval.print_statement)->push_back((yyvsp[0].expression)); located((yyval.print_statement), (yyloc)); }
#line 4177 "parser.tab.cc"
    break;

  case 287: /* PRINT_VARIABLE_LIST_RULE: EXPRESSION_RULE  */
#line 745 "scanner_parser/parser.yy"
                      { (yyval.print_statement)=located(new AST_PRINT_RULE(), (yyloc)); (yyval.print_statement)->push_back((yyvsp[0].expression)); }
#line 4183 "parser.tab.cc"
    break;


#line 4187 "parser.tab.cc"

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

#line 747 "scanner_parser/parser.yy"


void yyerror(char const *s) {
    if (shorthand::parser::hasParserGuardFailure()) {
        return;
    }
    shorthand_parser_diagnostic(shorthand::diagnostics::ParserSyntaxError, s, yylloc);
}
