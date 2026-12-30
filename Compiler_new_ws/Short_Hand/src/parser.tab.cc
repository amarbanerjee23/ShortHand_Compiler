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
#include "./visitors/DiagnosticCodes.h"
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

#line 104 "parser.tab.cc"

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
  YYSYMBOL_ETOK = 3,                       /* ETOK  */
  YYSYMBOL_4_ = 4,                         /* '='  */
  YYSYMBOL_OR = 5,                         /* OR  */
  YYSYMBOL_AND = 6,                        /* AND  */
  YYSYMBOL_EQUAL = 7,                      /* EQUAL  */
  YYSYMBOL_NOT_EQUAL = 8,                  /* NOT_EQUAL  */
  YYSYMBOL_LESS = 9,                       /* LESS  */
  YYSYMBOL_LESS_OR_EQUAL = 10,             /* LESS_OR_EQUAL  */
  YYSYMBOL_GREATER = 11,                   /* GREATER  */
  YYSYMBOL_GREATER_OR_EQUAL = 12,          /* GREATER_OR_EQUAL  */
  YYSYMBOL_ARROW = 13,                     /* ARROW  */
  YYSYMBOL_14_ = 14,                       /* '+'  */
  YYSYMBOL_15_ = 15,                       /* '-'  */
  YYSYMBOL_16_ = 16,                       /* '*'  */
  YYSYMBOL_17_ = 17,                       /* '/'  */
  YYSYMBOL_18_ = 18,                       /* '%'  */
  YYSYMBOL_UMINUS = 19,                    /* UMINUS  */
  YYSYMBOL_20_ = 20,                       /* '!'  */
  YYSYMBOL_STRING_LITERAL = 21,            /* STRING_LITERAL  */
  YYSYMBOL_IDENTIFIER = 22,                /* IDENTIFIER  */
  YYSYMBOL_AI_INFER_BUILTIN = 23,          /* AI_INFER_BUILTIN  */
  YYSYMBOL_GREENAI_REPORT_BUILTIN = 24,    /* GREENAI_REPORT_BUILTIN  */
  YYSYMBOL_INT_LITERAL = 25,               /* INT_LITERAL  */
  YYSYMBOL_FLOAT_LITERAL = 26,             /* FLOAT_LITERAL  */
  YYSYMBOL_READ = 27,                      /* READ  */
  YYSYMBOL_PRINT = 28,                     /* PRINT  */
  YYSYMBOL_GOTO = 29,                      /* GOTO  */
  YYSYMBOL_BREAK = 30,                     /* BREAK  */
  YYSYMBOL_WHILE = 31,                     /* WHILE  */
  YYSYMBOL_LOOP = 32,                      /* LOOP  */
  YYSYMBOL_ELSE = 33,                      /* ELSE  */
  YYSYMBOL_IF = 34,                        /* IF  */
  YYSYMBOL_DEF = 35,                       /* DEF  */
  YYSYMBOL_INT = 36,                       /* INT  */
  YYSYMBOL_FLOAT = 37,                     /* FLOAT  */
  YYSYMBOL_STRING = 38,                    /* STRING  */
  YYSYMBOL_VOID = 39,                      /* VOID  */
  YYSYMBOL_BOOL = 40,                      /* BOOL  */
  YYSYMBOL_DOUBLE = 41,                    /* DOUBLE  */
  YYSYMBOL_RETURN = 42,                    /* RETURN  */
  YYSYMBOL_CONTINUE = 43,                  /* CONTINUE  */
  YYSYMBOL_TRUE = 44,                      /* TRUE  */
  YYSYMBOL_FALSE = 45,                     /* FALSE  */
  YYSYMBOL_INT_CAST = 46,                  /* INT_CAST  */
  YYSYMBOL_FLOAT_CAST = 47,                /* FLOAT_CAST  */
  YYSYMBOL_PACKAGE = 48,                   /* PACKAGE  */
  YYSYMBOL_MODULE = 49,                    /* MODULE  */
  YYSYMBOL_IMPORT = 50,                    /* IMPORT  */
  YYSYMBOL_AS = 51,                        /* AS  */
  YYSYMBOL_MODEL = 52,                     /* MODEL  */
  YYSYMBOL_FORMAT = 53,                    /* FORMAT  */
  YYSYMBOL_PATH = 54,                      /* PATH  */
  YYSYMBOL_TASK = 55,                      /* TASK  */
  YYSYMBOL_PRECISION = 56,                 /* PRECISION  */
  YYSYMBOL_INPUT_SHAPE = 57,               /* INPUT_SHAPE  */
  YYSYMBOL_OUTPUT_SHAPE = 58,              /* OUTPUT_SHAPE  */
  YYSYMBOL_BACKEND_PREFERENCE = 59,        /* BACKEND_PREFERENCE  */
  YYSYMBOL_COMPACT = 60,                   /* COMPACT  */
  YYSYMBOL_QUALITY_GUARDRAIL = 61,         /* QUALITY_GUARDRAIL  */
  YYSYMBOL_GREENAI_CONTRACT_T = 62,        /* GREENAI_CONTRACT_T  */
  YYSYMBOL_FUNCTIONAL_UNIT = 63,           /* FUNCTIONAL_UNIT  */
  YYSYMBOL_SUCCESS_CRITERIA = 64,          /* SUCCESS_CRITERIA  */
  YYSYMBOL_BOUNDARY = 65,                  /* BOUNDARY  */
  YYSYMBOL_MEASUREMENT_QUALITY = 66,       /* MEASUREMENT_QUALITY  */
  YYSYMBOL_DATA_QUALITY = 67,              /* DATA_QUALITY  */
  YYSYMBOL_CARBON_FACTOR = 68,             /* CARBON_FACTOR  */
  YYSYMBOL_ENERGY_BUDGET_J = 69,           /* ENERGY_BUDGET_J  */
  YYSYMBOL_CARBON_BUDGET_GCO2E = 70,       /* CARBON_BUDGET_GCO2E  */
  YYSYMBOL_EVIDENCE_RETENTION = 71,        /* EVIDENCE_RETENTION  */
  YYSYMBOL_CLAIMS_MODE = 72,               /* CLAIMS_MODE  */
  YYSYMBOL_EVIDENCE_ONLY = 73,             /* EVIDENCE_ONLY  */
  YYSYMBOL_GREENAI_MEASURE = 74,           /* GREENAI_MEASURE  */
  YYSYMBOL_INFER = 75,                     /* INFER  */
  YYSYMBOL_TENSOR = 76,                    /* TENSOR  */
  YYSYMBOL_CERTIFICATION_PROFILE = 77,     /* CERTIFICATION_PROFILE  */
  YYSYMBOL_CERTIFICATION = 78,             /* CERTIFICATION  */
  YYSYMBOL_WORKLOAD = 79,                  /* WORKLOAD  */
  YYSYMBOL_MEASUREMENT_PLAN = 80,          /* MEASUREMENT_PLAN  */
  YYSYMBOL_AI_LIFECYCLE = 81,              /* AI_LIFECYCLE  */
  YYSYMBOL_RAG_PIPELINE = 82,              /* RAG_PIPELINE  */
  YYSYMBOL_TOKEN_BUDGET = 83,              /* TOKEN_BUDGET  */
  YYSYMBOL_MODEL_ROUTING = 84,             /* MODEL_ROUTING  */
  YYSYMBOL_GUARDRAILS = 85,                /* GUARDRAILS  */
  YYSYMBOL_INT8 = 86,                      /* INT8  */
  YYSYMBOL_INT32 = 87,                     /* INT32  */
  YYSYMBOL_FP16 = 88,                      /* FP16  */
  YYSYMBOL_FP32 = 89,                      /* FP32  */
  YYSYMBOL_BF16 = 90,                      /* BF16  */
  YYSYMBOL_INT4 = 91,                      /* INT4  */
  YYSYMBOL_FP64 = 92,                      /* FP64  */
  YYSYMBOL_ONNX = 93,                      /* ONNX  */
  YYSYMBOL_ENGINE = 94,                    /* ENGINE  */
  YYSYMBOL_TORCHSCRIPT = 95,               /* TORCHSCRIPT  */
  YYSYMBOL_OPENVINO_IR = 96,               /* OPENVINO_IR  */
  YYSYMBOL_GGUF = 97,                      /* GGUF  */
  YYSYMBOL_TENSORRT = 98,                  /* TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_TENSORRT = 99,      /* ONNXRUNTIME_TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_CUDA = 100,         /* ONNXRUNTIME_CUDA  */
  YYSYMBOL_ONNXRUNTIME_CPU = 101,          /* ONNXRUNTIME_CPU  */
  YYSYMBOL_OPENVINO = 102,                 /* OPENVINO  */
  YYSYMBOL_LIBTORCH = 103,                 /* LIBTORCH  */
  YYSYMBOL_LLAMACPP = 104,                 /* LLAMACPP  */
  YYSYMBOL_FALLBACK = 105,                 /* FALLBACK  */
  YYSYMBOL_MQ1 = 106,                      /* MQ1  */
  YYSYMBOL_MQ2 = 107,                      /* MQ2  */
  YYSYMBOL_MQ3 = 108,                      /* MQ3  */
  YYSYMBOL_MQ4 = 109,                      /* MQ4  */
  YYSYMBOL_DQ1 = 110,                      /* DQ1  */
  YYSYMBOL_DQ2 = 111,                      /* DQ2  */
  YYSYMBOL_DQ3 = 112,                      /* DQ3  */
  YYSYMBOL_DQ4 = 113,                      /* DQ4  */
  YYSYMBOL_LOCATION = 114,                 /* LOCATION  */
  YYSYMBOL_CI_CD = 115,                    /* CI_CD  */
  YYSYMBOL_THIRDPARTY = 116,               /* THIRDPARTY  */
  YYSYMBOL_ACCELERATOR = 117,              /* ACCELERATOR  */
  YYSYMBOL_COMPUTE = 118,                  /* COMPUTE  */
  YYSYMBOL_STORAGE = 119,                  /* STORAGE  */
  YYSYMBOL_NETWORK = 120,                  /* NETWORK  */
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
  YYSYMBOL_IDENTIFIER_LIST = 153,          /* IDENTIFIER_LIST  */
  YYSYMBOL_INFER_STATEMENT = 154,          /* INFER_STATEMENT  */
  YYSYMBOL_TENSOR_DECLARATION = 155,       /* TENSOR_DECLARATION  */
  YYSYMBOL_TENSOR_INITIALIZER = 156,       /* TENSOR_INITIALIZER  */
  YYSYMBOL_TENSOR_VALUES = 157,            /* TENSOR_VALUES  */
  YYSYMBOL_TENSOR_NUMBER = 158,            /* TENSOR_NUMBER  */
  YYSYMBOL_MODEL_DECLARATION = 159,        /* MODEL_DECLARATION  */
  YYSYMBOL_160_1 = 160,                    /* $@1  */
  YYSYMBOL_MODEL_FIELD_LIST = 161,         /* MODEL_FIELD_LIST  */
  YYSYMBOL_MODEL_FIELD = 162,              /* MODEL_FIELD  */
  YYSYMBOL_BACKEND_LIST = 163,             /* BACKEND_LIST  */
  YYSYMBOL_GREENAI_CONTRACT = 164,         /* GREENAI_CONTRACT  */
  YYSYMBOL_165_2 = 165,                    /* $@2  */
  YYSYMBOL_CONTRACT_FIELD_LIST = 166,      /* CONTRACT_FIELD_LIST  */
  YYSYMBOL_CONTRACT_FIELD = 167,           /* CONTRACT_FIELD  */
  YYSYMBOL_BOUNDARY_LIST = 168,            /* BOUNDARY_LIST  */
  YYSYMBOL_GREENAI_MEASUREMENT = 169,      /* GREENAI_MEASUREMENT  */
  YYSYMBOL_170_3 = 170,                    /* $@3  */
  YYSYMBOL_MEASURE_FIELD_LIST = 171,       /* MEASURE_FIELD_LIST  */
  YYSYMBOL_MEASURE_FIELD = 172,            /* MEASURE_FIELD  */
  YYSYMBOL_C3ECO_DECLARATION = 173,        /* C3ECO_DECLARATION  */
  YYSYMBOL_174_4 = 174,                    /* $@4  */
  YYSYMBOL_175_5 = 175,                    /* $@5  */
  YYSYMBOL_176_6 = 176,                    /* $@6  */
  YYSYMBOL_177_7 = 177,                    /* $@7  */
  YYSYMBOL_178_8 = 178,                    /* $@8  */
  YYSYMBOL_179_9 = 179,                    /* $@9  */
  YYSYMBOL_180_10 = 180,                   /* $@10  */
  YYSYMBOL_181_11 = 181,                   /* $@11  */
  YYSYMBOL_182_12 = 182,                   /* $@12  */
  YYSYMBOL_183_13 = 183,                   /* $@13  */
  YYSYMBOL_184_14 = 184,                   /* $@14  */
  YYSYMBOL_C3ECO_FIELD_LIST = 185,         /* C3ECO_FIELD_LIST  */
  YYSYMBOL_C3ECO_FIELD = 186,              /* C3ECO_FIELD  */
  YYSYMBOL_C3ECO_FIELD_NAME = 187,         /* C3ECO_FIELD_NAME  */
  YYSYMBOL_C3ECO_IDENTIFIER_VALUE = 188,   /* C3ECO_IDENTIFIER_VALUE  */
  YYSYMBOL_FORMAT_NAME = 189,              /* FORMAT_NAME  */
  YYSYMBOL_PRECISION_NAME = 190,           /* PRECISION_NAME  */
  YYSYMBOL_BACKEND_NAME = 191,             /* BACKEND_NAME  */
  YYSYMBOL_MQ_NAME = 192,                  /* MQ_NAME  */
  YYSYMBOL_DQ_NAME = 193,                  /* DQ_NAME  */
  YYSYMBOL_BOUNDARY_NAME = 194,            /* BOUNDARY_NAME  */
  YYSYMBOL_AI_INFER_RULE = 195,            /* AI_INFER_RULE  */
  YYSYMBOL_GREENAI_REPORT_RULE = 196,      /* GREENAI_REPORT_RULE  */
  YYSYMBOL_EXPRESSION_RULE = 197,          /* EXPRESSION_RULE  */
  YYSYMBOL_EXPRESSION_LIST_OPT = 198,      /* EXPRESSION_LIST_OPT  */
  YYSYMBOL_EXPRESSION_LIST_RULE = 199,     /* EXPRESSION_LIST_RULE  */
  YYSYMBOL_VARIABLE_RULE = 200,            /* VARIABLE_RULE  */
  YYSYMBOL_READ_VARIABLE_LIST_RULE = 201,  /* READ_VARIABLE_LIST_RULE  */
  YYSYMBOL_PRINT_VARIABLE_LIST_RULE = 202  /* PRINT_VARIABLE_LIST_RULE  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;



/* Unqualified %code blocks.  */
#line 36 "scanner_parser/parser.yy"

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
    const char *path = shorthand_source_path == nullptr ? "<input>" : shorthand_source_path;
    fprintf(stderr, "----------------ERROR----------------\n");
    fprintf(stderr,
            "%s:%d:%d: error: [%s] %s [range %d:%d-%d:%d]\n",
            path,
            loc.first_line,
            loc.first_column,
            code,
            message,
            loc.first_line,
            loc.first_column,
            loc.last_line,
            loc.last_column);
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

#line 493 "parser.tab.cc"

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

#if !defined yyoverflow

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
#endif /* !defined yyoverflow */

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
#define YYLAST   978

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  131
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  72
/* YYNRULES -- Number of rules.  */
#define YYNRULES  242
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  515

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   368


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
     123,   124,    16,    14,   125,    15,   122,    17,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   130,   121,
       2,     4,     2,     2,     2,     2,     2,     2,     2,     2,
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
       2,     2,     2,     2,     2,     2,     1,     2,     3,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    19,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,    88,    89,    90,    91,
      92,    93,    94,    95,    96,    97,    98,    99,   100,   101,
     102,   103,   104,   105,   106,   107,   108,   109,   110,   111,
     112,   113,   114,   115,   116,   117,   118,   119,   120
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   242,   242,   257,   258,   259,   260,   262,   278,   294,
     316,   317,   320,   321,   324,   325,   327,   331,   332,   335,
     336,   338,   338,   338,   338,   338,   338,   340,   343,   344,
     345,   346,   347,   356,   358,   359,   360,   362,   363,   366,
     367,   370,   371,   372,   373,   374,   375,   376,   377,   378,
     379,   380,   381,   382,   383,   384,   385,   386,   387,   388,
     389,   390,   391,   392,   393,   394,   397,   398,   401,   402,
     405,   406,   407,   408,   409,   411,   431,   437,   438,   439,
     440,   441,   445,   446,   447,   448,   450,   450,   451,   451,
     452,   452,   452,   452,   452,   452,   452,   452,   452,   452,
     453,   453,   455,   455,   456,   456,   457,   457,   457,   457,
     457,   457,   457,   457,   457,   457,   457,   458,   458,   460,
     460,   461,   461,   462,   462,   465,   465,   466,   466,   467,
     467,   468,   468,   469,   469,   470,   470,   471,   471,   472,
     472,   473,   473,   474,   474,   475,   475,   476,   476,   478,
     479,   480,   481,   482,   483,   485,   486,   487,   488,   489,
     490,   493,   494,   495,   496,   497,   498,   499,   501,   501,
     501,   501,   501,   502,   502,   502,   502,   502,   502,   502,
     502,   503,   503,   503,   503,   503,   503,   503,   503,   504,
     504,   504,   504,   505,   505,   505,   505,   506,   506,   506,
     506,   506,   506,   508,   517,   527,   528,   529,   530,   531,
     532,   533,   534,   535,   536,   537,   538,   539,   540,   541,
     542,   543,   544,   545,   546,   547,   548,   549,   550,   551,
     552,   553,   556,   557,   560,   561,   564,   565,   566,   569,
     570,   573,   574
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "ETOK", "'='", "OR",
  "AND", "EQUAL", "NOT_EQUAL", "LESS", "LESS_OR_EQUAL", "GREATER",
  "GREATER_OR_EQUAL", "ARROW", "'+'", "'-'", "'*'", "'/'", "'%'", "UMINUS",
  "'!'", "STRING_LITERAL", "IDENTIFIER", "AI_INFER_BUILTIN",
  "GREENAI_REPORT_BUILTIN", "INT_LITERAL", "FLOAT_LITERAL", "READ",
  "PRINT", "GOTO", "BREAK", "WHILE", "LOOP", "ELSE", "IF", "DEF", "INT",
  "FLOAT", "STRING", "VOID", "BOOL", "DOUBLE", "RETURN", "CONTINUE",
  "TRUE", "FALSE", "INT_CAST", "FLOAT_CAST", "PACKAGE", "MODULE", "IMPORT",
  "AS", "MODEL", "FORMAT", "PATH", "TASK", "PRECISION", "INPUT_SHAPE",
  "OUTPUT_SHAPE", "BACKEND_PREFERENCE", "COMPACT", "QUALITY_GUARDRAIL",
  "GREENAI_CONTRACT_T", "FUNCTIONAL_UNIT", "SUCCESS_CRITERIA", "BOUNDARY",
  "MEASUREMENT_QUALITY", "DATA_QUALITY", "CARBON_FACTOR",
  "ENERGY_BUDGET_J", "CARBON_BUDGET_GCO2E", "EVIDENCE_RETENTION",
  "CLAIMS_MODE", "EVIDENCE_ONLY", "GREENAI_MEASURE", "INFER", "TENSOR",
  "CERTIFICATION_PROFILE", "CERTIFICATION", "WORKLOAD", "MEASUREMENT_PLAN",
  "AI_LIFECYCLE", "RAG_PIPELINE", "TOKEN_BUDGET", "MODEL_ROUTING",
  "GUARDRAILS", "INT8", "INT32", "FP16", "FP32", "BF16", "INT4", "FP64",
  "ONNX", "ENGINE", "TORCHSCRIPT", "OPENVINO_IR", "GGUF", "TENSORRT",
  "ONNXRUNTIME_TENSORRT", "ONNXRUNTIME_CUDA", "ONNXRUNTIME_CPU",
  "OPENVINO", "LIBTORCH", "LLAMACPP", "FALLBACK", "MQ1", "MQ2", "MQ3",
  "MQ4", "DQ1", "DQ2", "DQ3", "DQ4", "LOCATION", "CI_CD", "THIRDPARTY",
  "ACCELERATOR", "COMPUTE", "STORAGE", "NETWORK", "';'", "'.'", "'('",
  "')'", "','", "'['", "']'", "'{'", "'}'", "':'", "$accept",
  "PROGRAMME_RULE", "MODULE_PREAMBLE_RULE", "PACKAGE_DECLARATION",
  "MODULE_DECLARATION", "IMPORT_DECLARATION", "MODULE_PATH",
  "IMPORT_ALIAS_OPT", "FUNCTION_LIST_RULE", "FUNCTION_RULE",
  "FUNCTION_PARAMETER_LIST_RULE", "DECLARATION_STATEMENT_LIST_RULE",
  "ShortType", "DECLARATION_STATEMENT_RULE",
  "DECLARATION_VARIABLE_LIST_RULE", "LOGIC_BLOCK",
  "TOP_LEVEL_STATEMENT_LIST_RULE", "STATEMENT_BLOCK_RULE",
  "STATEMENT_LIST_RULE", "STATEMENT_RULE", "EXECUTABLE_STATEMENT_RULE",
  "RETURN_STATEMENT", "IDENTIFIER_LIST", "INFER_STATEMENT",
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

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-334)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -334,     4,   291,  -334,  -334,  -334,  -334,  -334,  -334,  -334,
      -7,    -7,    -7,  -334,  -334,  -334,   351,    16,   -77,  -334,
     236,   272,   -48,   562,   -51,   -47,   -30,  -334,  -334,    95,
    -334,   125,    33,   680,   680,  -334,   -55,   -17,   -11,  -334,
    -334,   145,   680,   182,    53,   680,   680,   351,   426,    65,
    -334,  -334,    87,   118,   205,   234,   249,   252,   256,   266,
     285,   299,   311,   359,   374,   389,   391,   406,   408,   422,
    -334,   680,   490,   332,  -334,   634,  -334,  -334,  -334,  -334,
    -334,  -334,  -334,  -334,  -334,   353,   355,   294,   476,  -334,
     453,   465,  -334,  -334,  -334,  -102,  -334,  -334,  -334,    -4,
     680,   680,  -334,   479,   481,   378,  -334,   -74,   873,    -6,
     -32,  -334,    48,   519,    48,   503,  -334,   308,  -334,   680,
     680,   410,   411,   412,   413,   415,   421,   106,   418,   420,
     423,   435,   448,   450,   451,   452,   467,   214,   429,   380,
    -334,  -334,  -334,  -334,  -334,  -334,   680,   680,   680,   680,
     680,   680,   680,   680,   680,   680,   680,   680,   680,  -334,
     680,   454,   428,   471,   477,   873,   478,   473,    76,   475,
     485,  -334,   145,  -334,   680,   680,  -334,  -334,   680,   568,
     480,  -334,   228,   243,  -334,  -334,  -334,  -334,  -334,   590,
    -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,   -13,  -334,
    -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,
    -334,  -334,   906,   935,   945,   945,   199,   199,   199,   199,
     104,   104,  -334,  -334,  -334,   354,  -334,   591,   593,   595,
    -334,   680,   680,  -334,   598,   680,  -334,   873,   368,    93,
     492,   351,  -334,  -334,  -334,  -334,  -334,  -334,  -334,   273,
     617,   680,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,
    -334,  -334,   495,   500,   505,   873,   -98,   501,   154,  -334,
     680,  -334,   506,   351,   849,   427,   416,   667,   -15,   162,
     607,   507,   510,   209,   676,   682,   712,   727,   739,   745,
     757,   772,   790,  -334,   680,   680,  -334,   611,   680,    25,
     492,   340,   613,   614,   106,   627,   629,   164,   395,   630,
     530,  -334,   631,   644,   646,   442,   188,   356,   555,   645,
     647,   650,   600,   553,  -334,  -334,  -334,  -334,  -334,  -334,
    -334,   554,  -334,   821,   561,    51,   563,  -334,   607,   665,
    -334,   325,    -9,  -334,   617,   567,   570,   571,   572,   573,
     582,   586,   599,   601,   597,   605,   609,   173,   680,  -334,
    -334,  -334,  -334,  -334,  -334,  -334,   602,   610,   615,   619,
     621,   625,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,
      20,  -334,   632,   633,   726,  -334,   736,   635,   637,  -334,
    -334,  -334,  -334,  -334,  -334,    21,  -334,  -334,  -334,  -334,
    -334,   638,  -334,  -334,  -334,  -334,   639,   738,   643,   648,
     649,   653,  -334,  -334,   655,  -334,   657,   661,   662,   663,
    -334,  -334,  -334,   664,  -334,  -334,  -334,  -334,   668,   670,
    -334,    81,    84,   343,   729,   457,  -334,  -334,  -334,   226,
    -334,   672,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,
    -334,  -334,  -334,  -334,   680,    48,  -334,  -334,  -334,  -334,
    -334,  -334,  -334,   164,  -334,  -334,   740,   741,  -334,  -334,
    -334,   442,  -334,  -334,   677,  -334,  -334,  -334,  -334,  -334,
    -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,   607,
     607,   607,  -334,  -334,  -334,   123,  -334,  -334,   275,  -334,
    -334,   678,   688,  -334,  -334,    86,   151,   152,  -334,  -334,
    -334,  -334,  -334,  -334,  -334
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       3,     0,     0,     1,    21,    22,    24,    25,    26,    23,
       0,     0,     0,     4,     5,     6,    15,    32,     0,    10,
       0,     0,    12,     0,     0,    30,    27,    20,     7,     0,
       8,     0,     0,     0,     0,   229,   236,     0,     0,   227,
     228,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     230,   231,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      65,     0,     0,     0,     2,    33,    51,    35,    47,    46,
      42,    41,    43,    44,    45,     0,     0,     0,   226,    19,
       0,     0,    11,    13,     9,   236,   218,   226,   219,     0,
     233,     0,    64,     0,     0,   236,   240,     0,   242,     0,
       0,    60,     0,   226,     0,     0,    67,     0,    48,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      38,    39,    14,    34,    63,    62,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    49,
       0,     0,    28,     0,     0,   235,     0,   232,     0,     0,
       0,    59,     0,    61,     0,     0,    57,    56,     0,    52,
       0,    66,     0,     0,    86,   102,   129,   133,   119,     0,
     180,   173,   174,   176,   177,   178,   175,   179,     0,   125,
     127,   131,   135,   137,   139,   141,   143,   145,   222,    40,
      36,    37,   216,   217,   214,   215,   210,   211,   212,   213,
     205,   206,   207,   208,   209,     0,    31,     0,     0,     0,
     223,     0,     0,   237,     0,     0,   239,   241,     0,     0,
       0,    18,   220,   221,    89,   105,   148,   148,   122,     0,
      77,     0,   148,   148,   148,   148,   148,   148,   148,   148,
     148,    50,     0,     0,     0,   234,     0,     0,     0,    58,
       0,    53,     0,    17,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    29,   233,   233,   238,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    88,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   104,   155,   158,   159,   160,   156,
     157,     0,   147,     0,     0,     0,     0,   121,     0,     0,
      69,     0,     0,    75,    77,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    54,
      16,   168,   169,   170,   171,   172,     0,     0,     0,     0,
       0,     0,   181,   182,   183,   184,   185,   186,   187,   188,
       0,   101,     0,     0,     0,    87,     0,     0,     0,   201,
     202,   198,   197,   199,   200,     0,   118,   189,   190,   191,
     192,     0,   193,   194,   195,   196,     0,     0,     0,     0,
       0,     0,   103,   130,     0,   161,     0,     0,     0,     0,
     166,   167,   165,     0,   163,   164,   162,   134,     0,     0,
     120,     0,     0,     0,     0,     0,    82,    83,    79,     0,
      80,     0,   126,   128,   132,   136,   138,   140,   142,   144,
     146,   224,   225,   203,     0,     0,    90,    91,    92,    93,
      94,    95,    96,     0,    97,    98,     0,     0,   106,   107,
     108,     0,   109,   110,     0,   112,   113,   115,   116,   149,
     151,   152,   153,   154,   150,   124,   123,    73,    70,     0,
       0,     0,    68,    84,    85,     0,    78,    76,     0,    55,
     100,     0,     0,   117,   111,     0,     0,     0,    81,   204,
      99,   114,    71,    74,    72
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -334,  -334,  -334,  -334,  -334,  -334,   474,  -334,  -334,  -334,
    -334,   511,   721,    -3,  -334,  -334,  -334,  -100,  -334,   658,
     -14,  -334,  -333,  -334,  -334,   470,  -334,   276,  -334,  -334,
    -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,
    -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,  -334,
    -334,  -334,  -334,  -334,    90,  -334,  -334,  -334,  -334,   482,
     338,   483,   486,  -332,  -334,  -334,   -23,   212,  -206,     5,
    -334,  -334
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    13,    14,    15,    20,    32,    23,    73,
     272,    16,    17,    18,    26,    74,    75,    76,   139,   140,
     141,    78,   341,    79,    80,   282,   439,   440,    81,   244,
     274,   311,   380,    82,   245,   275,   324,   395,    83,   248,
     278,   337,    84,   252,   253,   246,   254,   247,   255,   256,
     257,   258,   259,   260,   276,   332,   333,   423,   366,   198,
     381,   401,   406,   396,    85,    86,   165,   166,   167,    97,
     107,   109
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      87,   426,   175,    31,     3,   431,   435,   335,   250,    77,
      96,    98,   177,    24,   179,    19,   436,   437,   163,   108,
      99,   100,   112,   114,   101,   117,   266,   231,    88,   296,
     146,   147,   148,   149,   150,   151,   152,   153,    25,   154,
     155,   156,   157,   158,    27,   283,   106,   171,   137,    87,
     113,   172,    87,   146,   147,   148,   149,   150,   151,   152,
     153,   143,   154,   155,   156,   157,   158,    99,   100,   138,
      89,   101,   164,   428,    29,   102,   429,    88,   168,    90,
      88,   146,   147,   148,   149,   150,   151,   152,   153,   176,
     154,   155,   156,   157,   158,    91,   182,   183,   146,   147,
     148,   149,   150,   151,   152,   153,   103,   154,   155,   156,
     157,   158,   104,   251,   336,   173,    87,    92,   438,   174,
     156,   157,   158,   212,   213,   214,   215,   216,   217,   218,
     219,   220,   221,   222,   223,   224,   138,   225,   435,   503,
     271,   462,   470,   190,    88,   463,   471,    93,   436,   437,
     358,   237,   238,    72,    94,   239,   505,   506,   507,   146,
     147,   148,   149,   150,   151,   152,   153,   105,   154,   155,
     156,   157,   158,   338,   111,   339,    72,   236,   146,   147,
     148,   149,   150,   151,   152,   153,   118,   154,   155,   156,
     157,   158,   191,   192,   193,   194,   195,   196,   197,   359,
     360,   232,   487,   233,   110,   488,   434,   512,   265,   489,
     119,   434,   268,   154,   155,   156,   157,   158,   270,   146,
     147,   148,   149,   150,   151,   152,   153,   121,   154,   155,
     156,   157,   158,   146,   147,   148,   149,   150,   151,   152,
     153,   120,   154,   155,   156,   157,   158,   299,   146,   147,
     148,   149,   150,   151,   152,   153,   122,   154,   155,   156,
     157,   158,   372,   373,   374,   375,   376,   377,   378,   379,
      24,   123,   513,   514,   124,   357,   434,   434,   125,   298,
     146,   147,   148,   149,   150,   151,   152,   153,   126,   154,
     155,   156,   157,   158,   397,   398,   399,   400,   454,   146,
     147,   148,   149,   150,   151,   152,   153,   127,   154,   155,
     156,   157,   158,   146,   147,   148,   149,   150,   151,   152,
     153,   128,   154,   155,   156,   157,   158,     4,     5,     6,
       7,     8,     9,   129,   231,   455,   344,   277,   208,    10,
      11,    12,   284,   285,   286,   287,   288,   289,   290,   291,
     292,   495,   242,   496,   490,   499,   491,    28,    29,   146,
     147,   148,   149,   150,   151,   152,   153,   243,   154,   155,
     156,   157,   158,   146,   147,   148,   149,   150,   151,   152,
     153,   130,   154,   155,   156,   157,   158,     4,     5,     6,
       7,     8,     9,    30,    29,    33,   131,   279,   280,   509,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,   132,    45,   133,    46,   159,     4,     5,     6,     7,
       8,     9,    48,    49,    50,    51,    52,    53,   134,   181,
     135,   498,    54,   361,   362,   363,   364,   365,   325,   382,
     383,    33,    55,    56,   136,    57,    34,    35,    95,   433,
     434,    39,    40,   142,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,   402,   403,   404,   405,
      50,    51,    52,    53,   144,   261,   145,   326,   161,   327,
     160,   328,   493,   494,   329,    21,    22,   162,   312,   269,
     313,   314,   315,   316,   317,   318,   319,   320,   321,   322,
     169,    70,   170,    71,   101,    33,   354,   355,    72,   210,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,   330,    45,   178,    46,   180,     4,     5,     6,     7,
       8,     9,    48,    49,    50,    51,    52,    53,   184,   185,
     186,   187,    54,   188,   189,   331,   199,   116,   200,    71,
     209,   201,    55,    56,   227,    57,   323,   389,   390,   391,
     392,   393,   394,   202,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,   203,    33,   204,   205,
     206,   226,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,   228,    45,   207,    46,    47,   231,   229,
     234,   240,   230,   241,    48,    49,    50,    51,    52,    53,
     235,    70,   249,    71,    54,   263,   262,   264,    72,   267,
      72,   281,   293,   294,    55,    56,   297,    57,   295,   340,
     300,   343,   356,   342,   367,   368,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,   370,    33,
     371,   385,   384,   386,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,   387,    45,   388,    46,   407,
     408,   410,   409,   411,   412,   413,    48,    49,    50,    51,
      52,    53,   427,    70,   430,    71,    54,   432,   442,   325,
      72,   443,   444,   445,   446,    33,    55,    56,   325,    57,
      34,    35,    95,   447,   325,    39,    40,   448,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
     449,   451,   450,   456,    50,    51,    52,    53,   326,   452,
     327,   457,   328,   453,   325,   329,   458,   326,   466,   327,
     459,   328,   460,   326,   329,   327,   461,   328,   467,   325,
     329,   492,   273,   464,   465,    70,   468,    71,   469,   472,
     473,   325,    72,   474,   475,   501,   502,   325,   115,   476,
     477,   508,   330,   326,   478,   327,   479,   328,   480,   325,
     329,   330,   481,   482,   483,   484,   369,   330,   326,   485,
     327,   486,   328,   497,   325,   329,   334,   211,   504,   510,
     326,   500,   327,    71,   328,   345,   326,   329,   327,   511,
     328,   346,   325,   329,   441,     0,   424,   330,   326,   425,
     327,     0,   328,     0,     0,   329,     0,     0,     0,     0,
       0,     0,   330,   326,     0,   327,     0,   328,     0,     0,
     329,   347,   414,   415,   330,     0,   416,   417,     0,     0,
     330,   326,     0,   327,     0,   328,   348,     0,   329,     0,
       0,     0,   330,     0,     0,   418,   419,     0,   349,     0,
       0,     0,     0,     0,   350,     0,     0,   330,   146,   147,
     148,   149,   150,   151,   152,   153,   351,   154,   155,   156,
     157,   158,     0,     0,   420,   330,     0,     0,     0,     0,
       0,   352,   301,   302,   303,   304,   305,   306,   307,   308,
     309,     0,   147,   148,   149,   150,   151,   152,   153,   353,
     154,   155,   156,   157,   158,     0,   421,   397,   398,   399,
     400,   402,   403,   404,   405,   422,   389,   390,   391,   392,
     393,   394,   148,   149,   150,   151,   152,   153,     0,   154,
     155,   156,   157,   158,   150,   151,   152,   153,     0,   154,
     155,   156,   157,   158,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   310
};

static const yytype_int16 yycheck[] =
{
      23,   333,    34,    51,     0,   338,    15,    22,    21,    23,
      33,    34,   112,    16,   114,    22,    25,    26,    22,    42,
     122,   123,    45,    46,   126,    48,   232,   125,    23,   127,
       5,     6,     7,     8,     9,    10,    11,    12,    22,    14,
      15,    16,    17,    18,   121,   251,    41,   121,    71,    72,
      45,   125,    75,     5,     6,     7,     8,     9,    10,    11,
      12,    75,    14,    15,    16,    17,    18,   122,   123,    72,
     121,   126,    76,    22,   122,   130,    25,    72,   101,   126,
      75,     5,     6,     7,     8,     9,    10,    11,    12,   121,
      14,    15,    16,    17,    18,   125,   119,   120,     5,     6,
       7,     8,     9,    10,    11,    12,   123,    14,    15,    16,
      17,    18,   123,   126,   129,   121,   139,    22,   127,   125,
      16,    17,    18,   146,   147,   148,   149,   150,   151,   152,
     153,   154,   155,   156,   157,   158,   139,   160,    15,   471,
     240,   121,   121,    37,   139,   125,   125,    22,    25,    26,
     125,   174,   175,   128,   121,   178,   489,   490,   491,     5,
       6,     7,     8,     9,    10,    11,    12,    22,    14,    15,
      16,    17,    18,    11,   121,    13,   128,   172,     5,     6,
       7,     8,     9,    10,    11,    12,   121,    14,    15,    16,
      17,    18,    86,    87,    88,    89,    90,    91,    92,   299,
     300,   125,   121,   127,    22,   121,   125,   121,   231,   125,
     123,   125,   235,    14,    15,    16,    17,    18,   125,     5,
       6,     7,     8,     9,    10,    11,    12,    22,    14,    15,
      16,    17,    18,     5,     6,     7,     8,     9,    10,    11,
      12,   123,    14,    15,    16,    17,    18,   270,     5,     6,
       7,     8,     9,    10,    11,    12,    22,    14,    15,    16,
      17,    18,    98,    99,   100,   101,   102,   103,   104,   105,
     273,    22,   121,   121,    22,   298,   125,   125,    22,   125,
       5,     6,     7,     8,     9,    10,    11,    12,    22,    14,
      15,    16,    17,    18,   106,   107,   108,   109,   125,     5,
       6,     7,     8,     9,    10,    11,    12,    22,    14,    15,
      16,    17,    18,     5,     6,     7,     8,     9,    10,    11,
      12,    22,    14,    15,    16,    17,    18,    36,    37,    38,
      39,    40,    41,    22,   125,   358,   127,   247,   124,    48,
      49,    50,   252,   253,   254,   255,   256,   257,   258,   259,
     260,   125,   124,   127,    11,   455,    13,   121,   122,     5,
       6,     7,     8,     9,    10,    11,    12,   124,    14,    15,
      16,    17,    18,     5,     6,     7,     8,     9,    10,    11,
      12,    22,    14,    15,    16,    17,    18,    36,    37,    38,
      39,    40,    41,   121,   122,    15,    22,   124,   125,   124,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    22,    32,    22,    34,   121,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    22,   121,
      22,   454,    52,    93,    94,    95,    96,    97,    22,    44,
      45,    15,    62,    63,    22,    65,    20,    21,    22,   124,
     125,    25,    26,   121,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,   110,   111,   112,   113,
      44,    45,    46,    47,   121,   121,   121,    61,    25,    63,
       4,    65,    25,    26,    68,    11,    12,    22,    61,   121,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      21,   121,    21,   123,   126,    15,   294,   295,   128,   129,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,   105,    32,     4,    34,    22,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,   128,   128,
     128,   128,    52,   128,   123,   129,   128,   121,   128,   123,
     121,   128,    62,    63,   126,    65,   129,   115,   116,   117,
     118,   119,   120,   128,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,   128,    15,   128,   128,
     128,   127,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,   122,    32,   128,    34,    35,   125,   122,
     125,    33,   124,   123,    42,    43,    44,    45,    46,    47,
     125,   121,    22,   123,    52,    22,    25,    22,   128,    21,
     128,     4,   127,   123,    62,    63,   125,    65,   123,    22,
     124,   121,    21,   126,    21,    21,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    21,    15,
      21,   121,    22,    22,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    21,    32,    21,    34,   114,
      25,    21,    25,    73,   121,   121,    42,    43,    44,    45,
      46,    47,   121,   121,   121,   123,    52,    22,   121,    22,
     128,   121,   121,   121,   121,    15,    62,    63,    22,    65,
      20,    21,    22,   121,    22,    25,    26,   121,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
     121,   124,   121,   121,    44,    45,    46,    47,    61,   124,
      63,   121,    65,   124,    22,    68,   121,    61,    12,    63,
     121,    65,   121,    61,    68,    63,   121,    65,    12,    22,
      68,    22,   241,   121,   121,   121,   121,   123,   121,   121,
     121,    22,   128,    25,   121,    25,    25,    22,    47,   121,
     121,   495,   105,    61,   121,    63,   121,    65,   121,    22,
      68,   105,   121,   121,   121,   121,   304,   105,    61,   121,
      63,   121,    65,   121,    22,    68,   129,   139,   121,   121,
      61,   463,    63,   123,    65,   129,    61,    68,    63,   121,
      65,   129,    22,    68,   344,    -1,   333,   105,    61,   333,
      63,    -1,    65,    -1,    -1,    68,    -1,    -1,    -1,    -1,
      -1,    -1,   105,    61,    -1,    63,    -1,    65,    -1,    -1,
      68,   129,    21,    22,   105,    -1,    25,    26,    -1,    -1,
     105,    61,    -1,    63,    -1,    65,   129,    -1,    68,    -1,
      -1,    -1,   105,    -1,    -1,    44,    45,    -1,   129,    -1,
      -1,    -1,    -1,    -1,   129,    -1,    -1,   105,     5,     6,
       7,     8,     9,    10,    11,    12,   129,    14,    15,    16,
      17,    18,    -1,    -1,    73,   105,    -1,    -1,    -1,    -1,
      -1,   129,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    -1,     6,     7,     8,     9,    10,    11,    12,   129,
      14,    15,    16,    17,    18,    -1,   105,   106,   107,   108,
     109,   110,   111,   112,   113,   114,   115,   116,   117,   118,
     119,   120,     7,     8,     9,    10,    11,    12,    -1,    14,
      15,    16,    17,    18,     9,    10,    11,    12,    -1,    14,
      15,    16,    17,    18,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   129
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   132,   133,     0,    36,    37,    38,    39,    40,    41,
      48,    49,    50,   134,   135,   136,   142,   143,   144,    22,
     137,   137,   137,   139,   144,    22,   145,   121,   121,   122,
     121,    51,   138,    15,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    32,    34,    35,    42,    43,
      44,    45,    46,    47,    52,    62,    63,    65,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
     121,   123,   128,   140,   146,   147,   148,   151,   152,   154,
     155,   159,   164,   169,   173,   195,   196,   197,   200,   121,
     126,   125,    22,    22,   121,    22,   197,   200,   197,   122,
     123,   126,   130,   123,   123,    22,   200,   201,   197,   202,
      22,   121,   197,   200,   197,   143,   121,   197,   121,   123,
     123,    22,    22,    22,    22,    22,    22,    22,    22,    22,
      22,    22,    22,    22,    22,    22,    22,   197,   144,   149,
     150,   151,   121,   151,   121,   121,     5,     6,     7,     8,
       9,    10,    11,    12,    14,    15,    16,    17,    18,   121,
       4,    25,    22,    22,    76,   197,   198,   199,   197,    21,
      21,   121,   125,   121,   125,    34,   121,   148,     4,   148,
      22,   121,   197,   197,   128,   128,   128,   128,   128,   123,
      37,    86,    87,    88,    89,    90,    91,    92,   190,   128,
     128,   128,   128,   128,   128,   128,   128,   128,   124,   121,
     129,   150,   197,   197,   197,   197,   197,   197,   197,   197,
     197,   197,   197,   197,   197,   197,   127,   126,   122,   122,
     124,   125,   125,   127,   125,   125,   200,   197,   197,   197,
      33,   123,   124,   124,   160,   165,   176,   178,   170,    22,
      21,   126,   174,   175,   177,   179,   180,   181,   182,   183,
     184,   121,    25,    22,    22,   197,   199,    21,   197,   121,
     125,   148,   141,   142,   161,   166,   185,   185,   171,   124,
     125,     4,   156,   199,   185,   185,   185,   185,   185,   185,
     185,   185,   185,   127,   123,   123,   127,   125,   125,   197,
     124,    53,    54,    55,    56,    57,    58,    59,    60,    61,
     129,   162,    61,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,   129,   167,    22,    61,    63,    65,    68,
     105,   129,   186,   187,   129,    22,   129,   172,    11,    13,
      22,   153,   126,   121,   127,   129,   129,   129,   129,   129,
     129,   129,   129,   129,   198,   198,    21,   197,   125,   148,
     148,    93,    94,    95,    96,    97,   189,    21,    21,   190,
      21,    21,    98,    99,   100,   101,   102,   103,   104,   105,
     163,   191,    44,    45,    22,   121,    22,    21,    21,   115,
     116,   117,   118,   119,   120,   168,   194,   106,   107,   108,
     109,   192,   110,   111,   112,   113,   193,   114,    25,    25,
      21,    73,   121,   121,    21,    22,    25,    26,    44,    45,
      73,   105,   114,   188,   192,   193,   194,   121,    22,    25,
     121,   153,    22,   124,   125,    15,    25,    26,   127,   157,
     158,   156,   121,   121,   121,   121,   121,   121,   121,   121,
     121,   124,   124,   124,   125,   197,   121,   121,   121,   121,
     121,   121,   121,   125,   121,   121,    12,    12,   121,   121,
     121,   125,   121,   121,    25,   121,   121,   121,   121,   121,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   125,
      11,    13,    22,    25,    26,   125,   127,   121,   197,   148,
     191,    25,    25,   194,   121,   153,   153,   153,   158,   124,
     121,   121,   121,   121,   121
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
     151,   151,   151,   151,   151,   151,   152,   152,   153,   153,
     154,   154,   154,   154,   154,   155,   155,   156,   156,   156,
     157,   157,   158,   158,   158,   158,   160,   159,   161,   161,
     162,   162,   162,   162,   162,   162,   162,   162,   162,   162,
     163,   163,   165,   164,   166,   166,   167,   167,   167,   167,
     167,   167,   167,   167,   167,   167,   167,   168,   168,   170,
     169,   171,   171,   172,   172,   174,   173,   175,   173,   176,
     173,   177,   173,   178,   173,   179,   173,   180,   173,   181,
     173,   182,   173,   183,   173,   184,   173,   185,   185,   186,
     186,   186,   186,   186,   186,   187,   187,   187,   187,   187,
     187,   188,   188,   188,   188,   188,   188,   188,   189,   189,
     189,   189,   189,   190,   190,   190,   190,   190,   190,   190,
     190,   191,   191,   191,   191,   191,   191,   191,   191,   192,
     192,   192,   192,   193,   193,   193,   193,   194,   194,   194,
     194,   194,   194,   195,   196,   197,   197,   197,   197,   197,
     197,   197,   197,   197,   197,   197,   197,   197,   197,   197,
     197,   197,   197,   197,   197,   197,   197,   197,   197,   197,
     197,   197,   198,   198,   199,   199,   200,   200,   200,   201,
     201,   202,   202
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     4,     0,     2,     2,     2,     3,     3,     4,
       1,     3,     0,     2,     3,     0,     7,     1,     0,     3,
       2,     1,     1,     1,     1,     1,     1,     2,     3,     6,
       1,     4,     0,     1,     2,     1,     3,     2,     1,     1,
       2,     1,     1,     1,     1,     1,     1,     1,     2,     2,
       4,     1,     3,     5,     7,     9,     3,     3,     5,     3,
       2,     3,     2,     2,     2,     1,     3,     2,     3,     1,
       8,    10,    10,     8,    10,     6,     8,     0,     4,     3,
       1,     3,     1,     1,     2,     2,     0,     7,     2,     0,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     5,
       3,     1,     0,     7,     2,     0,     3,     3,     3,     3,
       3,     4,     3,     3,     5,     3,     3,     3,     1,     0,
       7,     2,     0,     3,     3,     0,     7,     0,     7,     0,
       7,     0,     7,     0,     7,     0,     7,     0,     7,     0,
       7,     0,     7,     0,     7,     0,     7,     2,     0,     3,
       3,     3,     3,     3,     3,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     8,    10,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     2,     2,
       4,     4,     3,     4,     8,     8,     1,     1,     1,     1,
       1,     1,     1,     0,     3,     1,     1,     4,     6,     3,
       1,     3,     1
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
#line 243 "scanner_parser/parser.yy"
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
#line 2046 "parser.tab.cc"
    break;

  case 3: /* MODULE_PREAMBLE_RULE: %empty  */
#line 257 "scanner_parser/parser.yy"
             { shorthand_ensure_module_preamble((yyloc)); }
#line 2052 "parser.tab.cc"
    break;

  case 7: /* PACKAGE_DECLARATION: PACKAGE MODULE_PATH ';'  */
#line 263 "scanner_parser/parser.yy"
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
#line 2071 "parser.tab.cc"
    break;

  case 8: /* MODULE_DECLARATION: MODULE MODULE_PATH ';'  */
#line 279 "scanner_parser/parser.yy"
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
#line 2090 "parser.tab.cc"
    break;

  case 9: /* IMPORT_DECLARATION: IMPORT MODULE_PATH IMPORT_ALIAS_OPT ';'  */
#line 295 "scanner_parser/parser.yy"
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
#line 2114 "parser.tab.cc"
    break;

  case 10: /* MODULE_PATH: IDENTIFIER  */
#line 316 "scanner_parser/parser.yy"
                 { current_module_path = string((yyvsp[0].string_val)); }
#line 2120 "parser.tab.cc"
    break;

  case 11: /* MODULE_PATH: MODULE_PATH '.' IDENTIFIER  */
#line 317 "scanner_parser/parser.yy"
                                 { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2126 "parser.tab.cc"
    break;

  case 12: /* IMPORT_ALIAS_OPT: %empty  */
#line 320 "scanner_parser/parser.yy"
             { current_import_alias.clear(); }
#line 2132 "parser.tab.cc"
    break;

  case 13: /* IMPORT_ALIAS_OPT: AS IDENTIFIER  */
#line 321 "scanner_parser/parser.yy"
                    { current_import_alias = string((yyvsp[0].string_val)); }
#line 2138 "parser.tab.cc"
    break;

  case 14: /* FUNCTION_LIST_RULE: FUNCTION_LIST_RULE FUNCTION_RULE ';'  */
#line 324 "scanner_parser/parser.yy"
                                           { (yyval.functions)=(yyvsp[-2].functions); (yyval.functions)->push_back((yyvsp[-1].function)); located((yyval.functions), (yyloc)); }
#line 2144 "parser.tab.cc"
    break;

  case 15: /* FUNCTION_LIST_RULE: %empty  */
#line 325 "scanner_parser/parser.yy"
             { (yyval.functions)=located(new AST_FUNCTION_LIST_RULE(), (yyloc)); }
#line 2150 "parser.tab.cc"
    break;

  case 16: /* FUNCTION_RULE: DEF ShortType IDENTIFIER '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 328 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE((yyvsp[-5].type),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2156 "parser.tab.cc"
    break;

  case 17: /* FUNCTION_PARAMETER_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE  */
#line 331 "scanner_parser/parser.yy"
                                      { (yyval.decl_block)=(yyvsp[0].decl_block); }
#line 2162 "parser.tab.cc"
    break;

  case 18: /* FUNCTION_PARAMETER_LIST_RULE: %empty  */
#line 332 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2168 "parser.tab.cc"
    break;

  case 19: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE DECLARATION_STATEMENT_RULE ';'  */
#line 335 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back((yyvsp[-1].decl_block)); located((yyval.decl_block), (yyloc)); }
#line 2174 "parser.tab.cc"
    break;

  case 20: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 336 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=(yyvsp[-1].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2180 "parser.tab.cc"
    break;

  case 21: /* ShortType: INT  */
#line 338 "scanner_parser/parser.yy"
               {(yyval.type)=ShortType::Int;}
#line 2186 "parser.tab.cc"
    break;

  case 22: /* ShortType: FLOAT  */
#line 338 "scanner_parser/parser.yy"
                                            {(yyval.type)=ShortType::Float;}
#line 2192 "parser.tab.cc"
    break;

  case 23: /* ShortType: DOUBLE  */
#line 338 "scanner_parser/parser.yy"
                                                                            {(yyval.type)=ShortType::Float;}
#line 2198 "parser.tab.cc"
    break;

  case 24: /* ShortType: STRING  */
#line 338 "scanner_parser/parser.yy"
                                                                                                            {(yyval.type)=ShortType::String;}
#line 2204 "parser.tab.cc"
    break;

  case 25: /* ShortType: VOID  */
#line 338 "scanner_parser/parser.yy"
                                                                                                                                           {(yyval.type)=ShortType::Void;}
#line 2210 "parser.tab.cc"
    break;

  case 26: /* ShortType: BOOL  */
#line 338 "scanner_parser/parser.yy"
                                                                                                                                                                        {(yyval.type)=ShortType::Boolean;}
#line 2216 "parser.tab.cc"
    break;

  case 27: /* DECLARATION_STATEMENT_RULE: ShortType DECLARATION_VARIABLE_LIST_RULE  */
#line 340 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setType((yyvsp[-1].type)); located((yyval.decl_block), (yyloc)); }
#line 2222 "parser.tab.cc"
    break;

  case 28: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER  */
#line 343 "scanner_parser/parser.yy"
                                                    { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2228 "parser.tab.cc"
    break;

  case 29: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER '[' INT_LITERAL ']'  */
#line 344 "scanner_parser/parser.yy"
                                                                        { (yyval.decl_block)=(yyvsp[-5].decl_block); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); located((yyval.decl_block), (yyloc)); }
#line 2234 "parser.tab.cc"
    break;

  case 30: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER  */
#line 345 "scanner_parser/parser.yy"
                 { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); }
#line 2240 "parser.tab.cc"
    break;

  case 31: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER '[' INT_LITERAL ']'  */
#line 346 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); }
#line 2246 "parser.tab.cc"
    break;

  case 32: /* DECLARATION_VARIABLE_LIST_RULE: %empty  */
#line 347 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2252 "parser.tab.cc"
    break;

  case 33: /* LOGIC_BLOCK: TOP_LEVEL_STATEMENT_LIST_RULE  */
#line 356 "scanner_parser/parser.yy"
                                           { (yyval.code_block)=located(new AST_LOGIC_BLOCK((yyvsp[0].block_statement)), (yyloc)); }
#line 2258 "parser.tab.cc"
    break;

  case 34: /* TOP_LEVEL_STATEMENT_LIST_RULE: TOP_LEVEL_STATEMENT_LIST_RULE EXECUTABLE_STATEMENT_RULE  */
#line 358 "scanner_parser/parser.yy"
                                                              { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2264 "parser.tab.cc"
    break;

  case 35: /* TOP_LEVEL_STATEMENT_LIST_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 359 "scanner_parser/parser.yy"
                                { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2270 "parser.tab.cc"
    break;

  case 36: /* STATEMENT_BLOCK_RULE: '{' STATEMENT_LIST_RULE '}'  */
#line 360 "scanner_parser/parser.yy"
                                                  { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->setLexicalScope(true); located((yyval.block_statement), (yyloc)); }
#line 2276 "parser.tab.cc"
    break;

  case 37: /* STATEMENT_LIST_RULE: STATEMENT_LIST_RULE STATEMENT_RULE  */
#line 362 "scanner_parser/parser.yy"
                                         { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2282 "parser.tab.cc"
    break;

  case 38: /* STATEMENT_LIST_RULE: STATEMENT_RULE  */
#line 363 "scanner_parser/parser.yy"
                     { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2288 "parser.tab.cc"
    break;

  case 39: /* STATEMENT_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 366 "scanner_parser/parser.yy"
                                { (yyval.statement)=(yyvsp[0].statement); }
#line 2294 "parser.tab.cc"
    break;

  case 40: /* STATEMENT_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 367 "scanner_parser/parser.yy"
                                     { (yyval.statement)=(yyvsp[-1].decl_block); located((yyval.statement), (yyloc)); }
#line 2300 "parser.tab.cc"
    break;

  case 41: /* EXECUTABLE_STATEMENT_RULE: MODEL_DECLARATION  */
#line 370 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].model_decl); }
#line 2306 "parser.tab.cc"
    break;

  case 42: /* EXECUTABLE_STATEMENT_RULE: TENSOR_DECLARATION  */
#line 371 "scanner_parser/parser.yy"
                         { (yyval.statement)=(yyvsp[0].tensor_decl); }
#line 2312 "parser.tab.cc"
    break;

  case 43: /* EXECUTABLE_STATEMENT_RULE: GREENAI_CONTRACT  */
#line 372 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].greenai_contract); }
#line 2318 "parser.tab.cc"
    break;

  case 44: /* EXECUTABLE_STATEMENT_RULE: GREENAI_MEASUREMENT  */
#line 373 "scanner_parser/parser.yy"
                          { (yyval.statement)=(yyvsp[0].greenai_measure); }
#line 2324 "parser.tab.cc"
    break;

  case 45: /* EXECUTABLE_STATEMENT_RULE: C3ECO_DECLARATION  */
#line 374 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].c3eco_decl); }
#line 2330 "parser.tab.cc"
    break;

  case 46: /* EXECUTABLE_STATEMENT_RULE: INFER_STATEMENT  */
#line 375 "scanner_parser/parser.yy"
                      { (yyval.statement)=(yyvsp[0].infer_statement); }
#line 2336 "parser.tab.cc"
    break;

  case 47: /* EXECUTABLE_STATEMENT_RULE: RETURN_STATEMENT  */
#line 376 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].return_statement); }
#line 2342 "parser.tab.cc"
    break;

  case 48: /* EXECUTABLE_STATEMENT_RULE: CONTINUE ';'  */
#line 377 "scanner_parser/parser.yy"
                   { (yyval.statement)=located(new AST_CONTINUE(), (yyloc)); }
#line 2348 "parser.tab.cc"
    break;

  case 49: /* EXECUTABLE_STATEMENT_RULE: EXPRESSION_RULE ';'  */
#line 378 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE((yyvsp[-1].expression)), (yyloc)); }
#line 2354 "parser.tab.cc"
    break;

  case 50: /* EXECUTABLE_STATEMENT_RULE: VARIABLE_RULE '=' EXPRESSION_RULE ';'  */
#line 379 "scanner_parser/parser.yy"
                                            { (yyval.statement)=located(new AST_ASSIGNMENT_RULE((yyvsp[-3].variable),(yyvsp[-1].expression)), (yyloc)); }
#line 2360 "parser.tab.cc"
    break;

  case 51: /* EXECUTABLE_STATEMENT_RULE: STATEMENT_BLOCK_RULE  */
#line 380 "scanner_parser/parser.yy"
                           { (yyval.statement)=(yyvsp[0].block_statement); }
#line 2366 "parser.tab.cc"
    break;

  case 52: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 381 "scanner_parser/parser.yy"
                                              { (yyval.statement)=located(new AST_IF_STATEMENT((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2372 "parser.tab.cc"
    break;

  case 53: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE ELSE STATEMENT_BLOCK_RULE  */
#line 382 "scanner_parser/parser.yy"
                                                                        { (yyval.statement)=located(new AST_IF_ELSE_STATEMENT((yyvsp[-3].expression),(yyvsp[-2].block_statement),(yyvsp[0].block_statement)), (yyloc)); }
#line 2378 "parser.tab.cc"
    break;

  case 54: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 383 "scanner_parser/parser.yy"
                                                                                      { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-5].variable),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2384 "parser.tab.cc"
    break;

  case 55: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 384 "scanner_parser/parser.yy"
                                                                                                          { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-7].variable),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2390 "parser.tab.cc"
    break;

  case 56: /* EXECUTABLE_STATEMENT_RULE: LOOP EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 385 "scanner_parser/parser.yy"
                                                { (yyval.statement)=located(new AST_WHILE_LOOP_STATEMENT_RULE((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2396 "parser.tab.cc"
    break;

  case 57: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER ';'  */
#line 386 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2402 "parser.tab.cc"
    break;

  case 58: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER IF EXPRESSION_RULE ';'  */
#line 387 "scanner_parser/parser.yy"
                                             { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2408 "parser.tab.cc"
    break;

  case 59: /* EXECUTABLE_STATEMENT_RULE: READ READ_VARIABLE_LIST_RULE ';'  */
#line 388 "scanner_parser/parser.yy"
                                       { (yyval.statement)=(yyvsp[-1].read_statement); located((yyval.statement), (yyloc)); }
#line 2414 "parser.tab.cc"
    break;

  case 60: /* EXECUTABLE_STATEMENT_RULE: BREAK ';'  */
#line 389 "scanner_parser/parser.yy"
                { (yyval.statement)=located(new AST_BREAK(), (yyloc)); }
#line 2420 "parser.tab.cc"
    break;

  case 61: /* EXECUTABLE_STATEMENT_RULE: PRINT PRINT_VARIABLE_LIST_RULE ';'  */
#line 390 "scanner_parser/parser.yy"
                                         { (yyval.statement)=(yyvsp[-1].print_statement); located((yyval.statement), (yyloc)); }
#line 2426 "parser.tab.cc"
    break;

  case 62: /* EXECUTABLE_STATEMENT_RULE: GREENAI_REPORT_RULE ';'  */
#line 391 "scanner_parser/parser.yy"
                              { (yyval.statement)=(yyvsp[-1].greenai_report); located((yyval.statement), (yyloc)); }
#line 2432 "parser.tab.cc"
    break;

  case 63: /* EXECUTABLE_STATEMENT_RULE: AI_INFER_RULE ';'  */
#line 392 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[-1].ai_infer); located((yyval.statement), (yyloc)); }
#line 2438 "parser.tab.cc"
    break;

  case 64: /* EXECUTABLE_STATEMENT_RULE: IDENTIFIER ':'  */
#line 393 "scanner_parser/parser.yy"
                     { (yyval.statement)=located(new AST_LABEL_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2444 "parser.tab.cc"
    break;

  case 65: /* EXECUTABLE_STATEMENT_RULE: ';'  */
#line 394 "scanner_parser/parser.yy"
          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE(located(new AST_LITERAL(1), (yyloc))), (yyloc)); }
#line 2450 "parser.tab.cc"
    break;

  case 66: /* RETURN_STATEMENT: RETURN EXPRESSION_RULE ';'  */
#line 397 "scanner_parser/parser.yy"
                                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT((yyvsp[-1].expression)), (yyloc)); }
#line 2456 "parser.tab.cc"
    break;

  case 67: /* RETURN_STATEMENT: RETURN ';'  */
#line 398 "scanner_parser/parser.yy"
                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT(), (yyloc)); }
#line 2462 "parser.tab.cc"
    break;

  case 68: /* IDENTIFIER_LIST: IDENTIFIER_LIST ',' IDENTIFIER  */
#line 401 "scanner_parser/parser.yy"
                                     { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 2468 "parser.tab.cc"
    break;

  case 69: /* IDENTIFIER_LIST: IDENTIFIER  */
#line 402 "scanner_parser/parser.yy"
                 { (yyval.identifier_list)=shorthand_track_parser_node(new vector<string>()); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 2474 "parser.tab.cc"
    break;

  case 70: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' ARROW IDENTIFIER ';'  */
#line 405 "scanner_parser/parser.yy"
                                                               { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2480 "parser.tab.cc"
    break;

  case 71: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' ARROW IDENTIFIER ',' IDENTIFIER_LIST ';'  */
#line 406 "scanner_parser/parser.yy"
                                                                                   { std::vector<std::string> outs; outs.push_back(string((yyvsp[-3].string_val))); outs.insert(outs.end(), (yyvsp[-1].identifier_list)->begin(), (yyvsp[-1].identifier_list)->end()); (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)), std::vector<std::string>{string((yyvsp[-6].string_val))}, outs), (yyloc)); }
#line 2486 "parser.tab.cc"
    break;

  case 72: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ',' IDENTIFIER_LIST ')' ARROW IDENTIFIER_LIST ';'  */
#line 407 "scanner_parser/parser.yy"
                                                                                        { std::vector<std::string> ins; ins.push_back(string((yyvsp[-6].string_val))); ins.insert(ins.end(), (yyvsp[-4].identifier_list)->begin(), (yyvsp[-4].identifier_list)->end()); (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)), ins, *(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2492 "parser.tab.cc"
    break;

  case 73: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' GREATER IDENTIFIER_LIST ';'  */
#line 408 "scanner_parser/parser.yy"
                                                                      { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)), std::vector<std::string>{string((yyvsp[-4].string_val))}, *(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2498 "parser.tab.cc"
    break;

  case 74: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ',' IDENTIFIER_LIST ')' GREATER IDENTIFIER_LIST ';'  */
#line 409 "scanner_parser/parser.yy"
                                                                                          { std::vector<std::string> ins; ins.push_back(string((yyvsp[-6].string_val))); ins.insert(ins.end(), (yyvsp[-4].identifier_list)->begin(), (yyvsp[-4].identifier_list)->end()); (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)), ins, *(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2504 "parser.tab.cc"
    break;

  case 75: /* TENSOR_DECLARATION: TENSOR IDENTIFIER PRECISION_NAME STRING_LITERAL TENSOR_INITIALIZER ';'  */
#line 411 "scanner_parser/parser.yy"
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
#line 2529 "parser.tab.cc"
    break;

  case 76: /* TENSOR_DECLARATION: TENSOR IDENTIFIER PRECISION_NAME '[' EXPRESSION_LIST_RULE ']' TENSOR_INITIALIZER ';'  */
#line 431 "scanner_parser/parser.yy"
                                                                                       {
    TensorDeclarationData d; d.name=(yyvsp[-6].string_val); d.element_type=(yyvsp[-5].string_val); d.shape_csv="dynamic"; d.dynamic=true;
    d.dynamic_dims=*(yyvsp[-3].expression_list); d.rank=static_cast<int>(d.dynamic_dims.size()); d.total_elements=0;
    if((yyvsp[-1].tensor_values)) { d.initialized=true; d.values=*(yyvsp[-1].tensor_values); }
    (yyval.tensor_decl)=located(new AST_TENSOR_DECLARATION(d), (yyloc));
}
#line 2540 "parser.tab.cc"
    break;

  case 77: /* TENSOR_INITIALIZER: %empty  */
#line 437 "scanner_parser/parser.yy"
                           { (yyval.tensor_values)=nullptr; }
#line 2546 "parser.tab.cc"
    break;

  case 78: /* TENSOR_INITIALIZER: '=' '[' TENSOR_VALUES ']'  */
#line 438 "scanner_parser/parser.yy"
                                { (yyval.tensor_values)=(yyvsp[-1].tensor_values); }
#line 2552 "parser.tab.cc"
    break;

  case 79: /* TENSOR_INITIALIZER: '=' '[' ']'  */
#line 439 "scanner_parser/parser.yy"
                  { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>()); }
#line 2558 "parser.tab.cc"
    break;

  case 80: /* TENSOR_VALUES: TENSOR_NUMBER  */
#line 440 "scanner_parser/parser.yy"
                             { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>{(yyvsp[0].float_val)}); }
#line 2564 "parser.tab.cc"
    break;

  case 81: /* TENSOR_VALUES: TENSOR_VALUES ',' TENSOR_NUMBER  */
#line 441 "scanner_parser/parser.yy"
                                      {
        if((yyvsp[-2].tensor_values)->size()>=65536) { yyerror("tensor initializer exceeds 65536 elements"); YYERROR; }
        (yyval.tensor_values)=(yyvsp[-2].tensor_values); (yyval.tensor_values)->push_back((yyvsp[0].float_val));
    }
#line 2573 "parser.tab.cc"
    break;

  case 82: /* TENSOR_NUMBER: INT_LITERAL  */
#line 445 "scanner_parser/parser.yy"
                           { (yyval.float_val)=(yyvsp[0].integer_token).tensor; }
#line 2579 "parser.tab.cc"
    break;

  case 83: /* TENSOR_NUMBER: FLOAT_LITERAL  */
#line 446 "scanner_parser/parser.yy"
                    { (yyval.float_val)=(yyvsp[0].float_val); }
#line 2585 "parser.tab.cc"
    break;

  case 84: /* TENSOR_NUMBER: '-' INT_LITERAL  */
#line 447 "scanner_parser/parser.yy"
                                   { (yyval.float_val)=-(yyvsp[0].integer_token).tensor; }
#line 2591 "parser.tab.cc"
    break;

  case 85: /* TENSOR_NUMBER: '-' FLOAT_LITERAL  */
#line 448 "scanner_parser/parser.yy"
                                     { (yyval.float_val)=-(yyvsp[0].float_val); }
#line 2597 "parser.tab.cc"
    break;

  case 86: /* $@1: %empty  */
#line 450 "scanner_parser/parser.yy"
                                        { current_model=ModelDeclarationData(); current_model.name=(yyvsp[-1].string_val); }
#line 2603 "parser.tab.cc"
    break;

  case 87: /* MODEL_DECLARATION: MODEL IDENTIFIER '{' $@1 MODEL_FIELD_LIST '}' ';'  */
#line 450 "scanner_parser/parser.yy"
                                                                                                                                  { (yyval.model_decl)=located(new AST_MODEL_DECLARATION(current_model), (yyloc)); }
#line 2609 "parser.tab.cc"
    break;

  case 90: /* MODEL_FIELD: FORMAT FORMAT_NAME ';'  */
#line 452 "scanner_parser/parser.yy"
                                    { current_model.format=(yyvsp[-1].string_val); }
#line 2615 "parser.tab.cc"
    break;

  case 91: /* MODEL_FIELD: PATH STRING_LITERAL ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                           { current_model.path=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2621 "parser.tab.cc"
    break;

  case 92: /* MODEL_FIELD: TASK STRING_LITERAL ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                                                                                                                      { current_model.task=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2627 "parser.tab.cc"
    break;

  case 93: /* MODEL_FIELD: PRECISION PRECISION_NAME ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                      { current_model.precision=(yyvsp[-1].string_val); }
#line 2633 "parser.tab.cc"
    break;

  case 94: /* MODEL_FIELD: INPUT_SHAPE STRING_LITERAL ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                       { current_model.input_shape=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2639 "parser.tab.cc"
    break;

  case 95: /* MODEL_FIELD: OUTPUT_SHAPE STRING_LITERAL ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                 { current_model.output_shape=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2645 "parser.tab.cc"
    break;

  case 97: /* MODEL_FIELD: COMPACT TRUE ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   { current_model.compact=true; }
#line 2651 "parser.tab.cc"
    break;

  case 98: /* MODEL_FIELD: COMPACT FALSE ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       { current_model.compact=false; }
#line 2657 "parser.tab.cc"
    break;

  case 99: /* MODEL_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { current_model.has_quality_guardrail=true; current_model.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2663 "parser.tab.cc"
    break;

  case 100: /* BACKEND_LIST: BACKEND_LIST ',' BACKEND_NAME  */
#line 453 "scanner_parser/parser.yy"
                                            { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2669 "parser.tab.cc"
    break;

  case 101: /* BACKEND_LIST: BACKEND_NAME  */
#line 453 "scanner_parser/parser.yy"
                                                                                                               { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2675 "parser.tab.cc"
    break;

  case 102: /* $@2: %empty  */
#line 455 "scanner_parser/parser.yy"
                                                    { current_contract=GreenAIContractData(); current_contract.name=(yyvsp[-1].string_val); }
#line 2681 "parser.tab.cc"
    break;

  case 103: /* GREENAI_CONTRACT: GREENAI_CONTRACT_T IDENTIFIER '{' $@2 CONTRACT_FIELD_LIST '}' ';'  */
#line 455 "scanner_parser/parser.yy"
                                                                                                                                                      { (yyval.greenai_contract)=located(new AST_GREENAI_CONTRACT(current_contract), (yyloc)); }
#line 2687 "parser.tab.cc"
    break;

  case 106: /* CONTRACT_FIELD: FUNCTIONAL_UNIT STRING_LITERAL ';'  */
#line 457 "scanner_parser/parser.yy"
                                                   { current_contract.functional_unit=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_functional_unit=true; }
#line 2693 "parser.tab.cc"
    break;

  case 107: /* CONTRACT_FIELD: SUCCESS_CRITERIA STRING_LITERAL ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                   { current_contract.success_criteria=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_success_criteria=true; }
#line 2699 "parser.tab.cc"
    break;

  case 108: /* CONTRACT_FIELD: BOUNDARY BOUNDARY_LIST ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                            { current_contract.has_boundary=true; }
#line 2705 "parser.tab.cc"
    break;

  case 109: /* CONTRACT_FIELD: MEASUREMENT_QUALITY MQ_NAME ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                      { current_contract.measurement_quality=(yyvsp[-1].string_val); current_contract.has_mq=true; }
#line 2711 "parser.tab.cc"
    break;

  case 110: /* CONTRACT_FIELD: DATA_QUALITY DQ_NAME ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.data_quality=(yyvsp[-1].string_val); current_contract.has_dq=true; }
#line 2717 "parser.tab.cc"
    break;

  case 111: /* CONTRACT_FIELD: CARBON_FACTOR LOCATION INT_LITERAL ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         { current_contract.carbon_factor_scope="location"; current_contract.carbon_factor=(yyvsp[-1].integer_token); current_contract.has_carbon_factor=true; }
#line 2723 "parser.tab.cc"
    break;

  case 112: /* CONTRACT_FIELD: ENERGY_BUDGET_J INT_LITERAL ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.energy_budget_j=(yyvsp[-1].integer_token); }
#line 2729 "parser.tab.cc"
    break;

  case 113: /* CONTRACT_FIELD: CARBON_BUDGET_GCO2E INT_LITERAL ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_contract.carbon_budget_gco2e=(yyvsp[-1].integer_token); }
#line 2735 "parser.tab.cc"
    break;

  case 114: /* CONTRACT_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { current_contract.has_quality_guardrail=true; current_contract.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2741 "parser.tab.cc"
    break;

  case 115: /* CONTRACT_FIELD: EVIDENCE_RETENTION STRING_LITERAL ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  { current_contract.evidence_retention=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2747 "parser.tab.cc"
    break;

  case 116: /* CONTRACT_FIELD: CLAIMS_MODE EVIDENCE_ONLY ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { current_contract.claims_mode="evidence_only"; }
#line 2753 "parser.tab.cc"
    break;

  case 117: /* BOUNDARY_LIST: BOUNDARY_LIST ',' BOUNDARY_NAME  */
#line 458 "scanner_parser/parser.yy"
                                               { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2759 "parser.tab.cc"
    break;

  case 118: /* BOUNDARY_LIST: BOUNDARY_NAME  */
#line 458 "scanner_parser/parser.yy"
                                                                                                            { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2765 "parser.tab.cc"
    break;

  case 119: /* $@3: %empty  */
#line 460 "scanner_parser/parser.yy"
                                                    { current_measure=GreenAIMeasurementData(); current_measure.workload=(yyvsp[-1].string_val); }
#line 2771 "parser.tab.cc"
    break;

  case 120: /* GREENAI_MEASUREMENT: GREENAI_MEASURE IDENTIFIER '{' $@3 MEASURE_FIELD_LIST '}' ';'  */
#line 460 "scanner_parser/parser.yy"
                                                                                                                                                          { (yyval.greenai_measure)=located(new AST_GREENAI_MEASUREMENT(current_measure), (yyloc)); }
#line 2777 "parser.tab.cc"
    break;

  case 123: /* MEASURE_FIELD: IDENTIFIER INT_LITERAL ';'  */
#line 462 "scanner_parser/parser.yy"
                                          { string n=(yyvsp[-2].string_val); if(n=="inferences") current_measure.inferences=(yyvsp[-1].integer_token); else if(n=="watts") current_measure.watts=(yyvsp[-1].integer_token); else if(n=="seconds") current_measure.seconds=(yyvsp[-1].integer_token); }
#line 2783 "parser.tab.cc"
    break;

  case 124: /* MEASURE_FIELD: IDENTIFIER IDENTIFIER ';'  */
#line 462 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                          { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 2789 "parser.tab.cc"
    break;

  case 125: /* $@4: %empty  */
#line 465 "scanner_parser/parser.yy"
                                           { shorthand_begin_c3eco(C3EcoDeclarationKind::CertificationProfile, (yyvsp[-1].string_val)); }
#line 2795 "parser.tab.cc"
    break;

  case 126: /* C3ECO_DECLARATION: CERTIFICATION_PROFILE IDENTIFIER '{' $@4 C3ECO_FIELD_LIST '}' ';'  */
#line 465 "scanner_parser/parser.yy"
                                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2801 "parser.tab.cc"
    break;

  case 127: /* $@5: %empty  */
#line 466 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::Certification, (yyvsp[-1].string_val)); }
#line 2807 "parser.tab.cc"
    break;

  case 128: /* C3ECO_DECLARATION: CERTIFICATION IDENTIFIER '{' $@5 C3ECO_FIELD_LIST '}' ';'  */
#line 466 "scanner_parser/parser.yy"
                                                                                                                                { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2813 "parser.tab.cc"
    break;

  case 129: /* $@6: %empty  */
#line 467 "scanner_parser/parser.yy"
                                     { shorthand_begin_c3eco(C3EcoDeclarationKind::FunctionalUnit, (yyvsp[-1].string_val)); }
#line 2819 "parser.tab.cc"
    break;

  case 130: /* C3ECO_DECLARATION: FUNCTIONAL_UNIT IDENTIFIER '{' $@6 C3ECO_FIELD_LIST '}' ';'  */
#line 467 "scanner_parser/parser.yy"
                                                                                                                                   { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2825 "parser.tab.cc"
    break;

  case 131: /* $@7: %empty  */
#line 468 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Workload, (yyvsp[-1].string_val)); }
#line 2831 "parser.tab.cc"
    break;

  case 132: /* C3ECO_DECLARATION: WORKLOAD IDENTIFIER '{' $@7 C3ECO_FIELD_LIST '}' ';'  */
#line 468 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2837 "parser.tab.cc"
    break;

  case 133: /* $@8: %empty  */
#line 469 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Boundary, (yyvsp[-1].string_val)); }
#line 2843 "parser.tab.cc"
    break;

  case 134: /* C3ECO_DECLARATION: BOUNDARY IDENTIFIER '{' $@8 C3ECO_FIELD_LIST '}' ';'  */
#line 469 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2849 "parser.tab.cc"
    break;

  case 135: /* $@9: %empty  */
#line 470 "scanner_parser/parser.yy"
                                      { shorthand_begin_c3eco(C3EcoDeclarationKind::MeasurementPlan, (yyvsp[-1].string_val)); }
#line 2855 "parser.tab.cc"
    break;

  case 136: /* C3ECO_DECLARATION: MEASUREMENT_PLAN IDENTIFIER '{' $@9 C3ECO_FIELD_LIST '}' ';'  */
#line 470 "scanner_parser/parser.yy"
                                                                                                                                     { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2861 "parser.tab.cc"
    break;

  case 137: /* $@10: %empty  */
#line 471 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::AILifecycle, (yyvsp[-1].string_val)); }
#line 2867 "parser.tab.cc"
    break;

  case 138: /* C3ECO_DECLARATION: AI_LIFECYCLE IDENTIFIER '{' $@10 C3ECO_FIELD_LIST '}' ';'  */
#line 471 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2873 "parser.tab.cc"
    break;

  case 139: /* $@11: %empty  */
#line 472 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::RAGPipeline, (yyvsp[-1].string_val)); }
#line 2879 "parser.tab.cc"
    break;

  case 140: /* C3ECO_DECLARATION: RAG_PIPELINE IDENTIFIER '{' $@11 C3ECO_FIELD_LIST '}' ';'  */
#line 472 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2885 "parser.tab.cc"
    break;

  case 141: /* $@12: %empty  */
#line 473 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::TokenBudget, (yyvsp[-1].string_val)); }
#line 2891 "parser.tab.cc"
    break;

  case 142: /* C3ECO_DECLARATION: TOKEN_BUDGET IDENTIFIER '{' $@12 C3ECO_FIELD_LIST '}' ';'  */
#line 473 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2897 "parser.tab.cc"
    break;

  case 143: /* $@13: %empty  */
#line 474 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::ModelRouting, (yyvsp[-1].string_val)); }
#line 2903 "parser.tab.cc"
    break;

  case 144: /* C3ECO_DECLARATION: MODEL_ROUTING IDENTIFIER '{' $@13 C3ECO_FIELD_LIST '}' ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2909 "parser.tab.cc"
    break;

  case 145: /* $@14: %empty  */
#line 475 "scanner_parser/parser.yy"
                                { shorthand_begin_c3eco(C3EcoDeclarationKind::Guardrails, (yyvsp[-1].string_val)); }
#line 2915 "parser.tab.cc"
    break;

  case 146: /* C3ECO_DECLARATION: GUARDRAILS IDENTIFIER '{' $@14 C3ECO_FIELD_LIST '}' ';'  */
#line 475 "scanner_parser/parser.yy"
                                                                                                                          { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2921 "parser.tab.cc"
    break;

  case 149: /* C3ECO_FIELD: C3ECO_FIELD_NAME STRING_LITERAL ';'  */
#line 478 "scanner_parser/parser.yy"
                                          { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::String, shorthand_unquote((yyvsp[-1].string_val))); }
#line 2927 "parser.tab.cc"
    break;

  case 150: /* C3ECO_FIELD: C3ECO_FIELD_NAME C3ECO_IDENTIFIER_VALUE ';'  */
#line 479 "scanner_parser/parser.yy"
                                                  { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Identifier, (yyvsp[-1].string_val) == nullptr ? "" : std::string((yyvsp[-1].string_val))); }
#line 2933 "parser.tab.cc"
    break;

  case 151: /* C3ECO_FIELD: C3ECO_FIELD_NAME INT_LITERAL ';'  */
#line 480 "scanner_parser/parser.yy"
                                       { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Integer, std::to_string((yyvsp[-1].integer_token))); }
#line 2939 "parser.tab.cc"
    break;

  case 152: /* C3ECO_FIELD: C3ECO_FIELD_NAME FLOAT_LITERAL ';'  */
#line 481 "scanner_parser/parser.yy"
                                         { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Decimal, shorthand_decimal_text((yyvsp[-1].float_val))); }
#line 2945 "parser.tab.cc"
    break;

  case 153: /* C3ECO_FIELD: C3ECO_FIELD_NAME TRUE ';'  */
#line 482 "scanner_parser/parser.yy"
                                { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "true"); }
#line 2951 "parser.tab.cc"
    break;

  case 154: /* C3ECO_FIELD: C3ECO_FIELD_NAME FALSE ';'  */
#line 483 "scanner_parser/parser.yy"
                                 { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "false"); }
#line 2957 "parser.tab.cc"
    break;

  case 155: /* C3ECO_FIELD_NAME: IDENTIFIER  */
#line 485 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2963 "parser.tab.cc"
    break;

  case 156: /* C3ECO_FIELD_NAME: CARBON_FACTOR  */
#line 486 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"carbon_factor"; }
#line 2969 "parser.tab.cc"
    break;

  case 157: /* C3ECO_FIELD_NAME: FALLBACK  */
#line 487 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 2975 "parser.tab.cc"
    break;

  case 158: /* C3ECO_FIELD_NAME: QUALITY_GUARDRAIL  */
#line 488 "scanner_parser/parser.yy"
                        { (yyval.string_val)=(char*)"quality_guardrail"; }
#line 2981 "parser.tab.cc"
    break;

  case 159: /* C3ECO_FIELD_NAME: FUNCTIONAL_UNIT  */
#line 489 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(char*)"functional_unit"; }
#line 2987 "parser.tab.cc"
    break;

  case 160: /* C3ECO_FIELD_NAME: BOUNDARY  */
#line 490 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"boundary"; }
#line 2993 "parser.tab.cc"
    break;

  case 161: /* C3ECO_IDENTIFIER_VALUE: IDENTIFIER  */
#line 493 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2999 "parser.tab.cc"
    break;

  case 162: /* C3ECO_IDENTIFIER_VALUE: BOUNDARY_NAME  */
#line 494 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3005 "parser.tab.cc"
    break;

  case 163: /* C3ECO_IDENTIFIER_VALUE: MQ_NAME  */
#line 495 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3011 "parser.tab.cc"
    break;

  case 164: /* C3ECO_IDENTIFIER_VALUE: DQ_NAME  */
#line 496 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3017 "parser.tab.cc"
    break;

  case 165: /* C3ECO_IDENTIFIER_VALUE: LOCATION  */
#line 497 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"location"; }
#line 3023 "parser.tab.cc"
    break;

  case 166: /* C3ECO_IDENTIFIER_VALUE: EVIDENCE_ONLY  */
#line 498 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"evidence_only"; }
#line 3029 "parser.tab.cc"
    break;

  case 167: /* C3ECO_IDENTIFIER_VALUE: FALLBACK  */
#line 499 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3035 "parser.tab.cc"
    break;

  case 168: /* FORMAT_NAME: ONNX  */
#line 501 "scanner_parser/parser.yy"
                  {(yyval.string_val)=(char*)"onnx";}
#line 3041 "parser.tab.cc"
    break;

  case 169: /* FORMAT_NAME: ENGINE  */
#line 501 "scanner_parser/parser.yy"
                                               {(yyval.string_val)=(char*)"engine";}
#line 3047 "parser.tab.cc"
    break;

  case 170: /* FORMAT_NAME: TORCHSCRIPT  */
#line 501 "scanner_parser/parser.yy"
                                                                                   {(yyval.string_val)=(char*)"torchscript";}
#line 3053 "parser.tab.cc"
    break;

  case 171: /* FORMAT_NAME: OPENVINO_IR  */
#line 501 "scanner_parser/parser.yy"
                                                                                                                            {(yyval.string_val)=(char*)"openvino_ir";}
#line 3059 "parser.tab.cc"
    break;

  case 172: /* FORMAT_NAME: GGUF  */
#line 501 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"gguf";}
#line 3065 "parser.tab.cc"
    break;

  case 173: /* PRECISION_NAME: INT8  */
#line 502 "scanner_parser/parser.yy"
                     {(yyval.string_val)=(char*)"int8";}
#line 3071 "parser.tab.cc"
    break;

  case 174: /* PRECISION_NAME: INT32  */
#line 502 "scanner_parser/parser.yy"
                                                 {(yyval.string_val)=(char*)"int32";}
#line 3077 "parser.tab.cc"
    break;

  case 175: /* PRECISION_NAME: INT4  */
#line 502 "scanner_parser/parser.yy"
                                                                             {(yyval.string_val)=(char*)"int4";}
#line 3083 "parser.tab.cc"
    break;

  case 176: /* PRECISION_NAME: FP16  */
#line 502 "scanner_parser/parser.yy"
                                                                                                        {(yyval.string_val)=(char*)"fp16";}
#line 3089 "parser.tab.cc"
    break;

  case 177: /* PRECISION_NAME: FP32  */
#line 502 "scanner_parser/parser.yy"
                                                                                                                                   {(yyval.string_val)=(char*)"fp32";}
#line 3095 "parser.tab.cc"
    break;

  case 178: /* PRECISION_NAME: BF16  */
#line 502 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"bf16";}
#line 3101 "parser.tab.cc"
    break;

  case 179: /* PRECISION_NAME: FP64  */
#line 502 "scanner_parser/parser.yy"
                                                                                                                                                                                         {(yyval.string_val)=(char*)"fp64";}
#line 3107 "parser.tab.cc"
    break;

  case 180: /* PRECISION_NAME: FLOAT  */
#line 502 "scanner_parser/parser.yy"
                                                                                                                                                                                                                     {(yyval.string_val)=(char*)"float";}
#line 3113 "parser.tab.cc"
    break;

  case 181: /* BACKEND_NAME: TENSORRT  */
#line 503 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"tensorrt";}
#line 3119 "parser.tab.cc"
    break;

  case 182: /* BACKEND_NAME: ONNXRUNTIME_TENSORRT  */
#line 503 "scanner_parser/parser.yy"
                                                                      {(yyval.string_val)=(char*)"onnxruntime_tensorrt";}
#line 3125 "parser.tab.cc"
    break;

  case 183: /* BACKEND_NAME: ONNXRUNTIME_CUDA  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                             {(yyval.string_val)=(char*)"onnxruntime_cuda";}
#line 3131 "parser.tab.cc"
    break;

  case 184: /* BACKEND_NAME: ONNXRUNTIME_CPU  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                               {(yyval.string_val)=(char*)"onnxruntime_cpu";}
#line 3137 "parser.tab.cc"
    break;

  case 185: /* BACKEND_NAME: OPENVINO  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                         {(yyval.string_val)=(char*)"openvino";}
#line 3143 "parser.tab.cc"
    break;

  case 186: /* BACKEND_NAME: LIBTORCH  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                            {(yyval.string_val)=(char*)"libtorch";}
#line 3149 "parser.tab.cc"
    break;

  case 187: /* BACKEND_NAME: LLAMACPP  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                               {(yyval.string_val)=(char*)"llamacpp";}
#line 3155 "parser.tab.cc"
    break;

  case 188: /* BACKEND_NAME: FALLBACK  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                  {(yyval.string_val)=(char*)"fallback";}
#line 3161 "parser.tab.cc"
    break;

  case 189: /* MQ_NAME: MQ1  */
#line 504 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"MQ1";}
#line 3167 "parser.tab.cc"
    break;

  case 190: /* MQ_NAME: MQ2  */
#line 504 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"MQ2";}
#line 3173 "parser.tab.cc"
    break;

  case 191: /* MQ_NAME: MQ3  */
#line 504 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"MQ3";}
#line 3179 "parser.tab.cc"
    break;

  case 192: /* MQ_NAME: MQ4  */
#line 504 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"MQ4";}
#line 3185 "parser.tab.cc"
    break;

  case 193: /* DQ_NAME: DQ1  */
#line 505 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"DQ1";}
#line 3191 "parser.tab.cc"
    break;

  case 194: /* DQ_NAME: DQ2  */
#line 505 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"DQ2";}
#line 3197 "parser.tab.cc"
    break;

  case 195: /* DQ_NAME: DQ3  */
#line 505 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"DQ3";}
#line 3203 "parser.tab.cc"
    break;

  case 196: /* DQ_NAME: DQ4  */
#line 505 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"DQ4";}
#line 3209 "parser.tab.cc"
    break;

  case 197: /* BOUNDARY_NAME: COMPUTE  */
#line 506 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"compute";}
#line 3215 "parser.tab.cc"
    break;

  case 198: /* BOUNDARY_NAME: ACCELERATOR  */
#line 506 "scanner_parser/parser.yy"
                                                            {(yyval.string_val)=(char*)"accelerator";}
#line 3221 "parser.tab.cc"
    break;

  case 199: /* BOUNDARY_NAME: STORAGE  */
#line 506 "scanner_parser/parser.yy"
                                                                                                 {(yyval.string_val)=(char*)"storage";}
#line 3227 "parser.tab.cc"
    break;

  case 200: /* BOUNDARY_NAME: NETWORK  */
#line 506 "scanner_parser/parser.yy"
                                                                                                                                  {(yyval.string_val)=(char*)"network";}
#line 3233 "parser.tab.cc"
    break;

  case 201: /* BOUNDARY_NAME: CI_CD  */
#line 506 "scanner_parser/parser.yy"
                                                                                                                                                                 {(yyval.string_val)=(char*)"ci_cd";}
#line 3239 "parser.tab.cc"
    break;

  case 202: /* BOUNDARY_NAME: THIRDPARTY  */
#line 506 "scanner_parser/parser.yy"
                                                                                                                                                                                                   {(yyval.string_val)=(char*)"thirdparty";}
#line 3245 "parser.tab.cc"
    break;

  case 203: /* AI_INFER_RULE: AI_INFER_BUILTIN '(' STRING_LITERAL ',' STRING_LITERAL ',' STRING_LITERAL ')'  */
#line 508 "scanner_parser/parser.yy"
                                                                                             {
    if ((string((yyvsp[-7].string_val))!="ai_infer" && string((yyvsp[-7].string_val))!="aiinfer")) {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedAIInferBuiltin,
                                    "expected ai_infer builtin", (yyloc));
        YYERROR;
    }
    (yyval.ai_infer)=located(new AST_AI_INFER_RULE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),string((yyvsp[-1].string_val))), (yyloc));
}
#line 3258 "parser.tab.cc"
    break;

  case 204: /* GREENAI_REPORT_RULE: GREENAI_REPORT_BUILTIN '(' STRING_LITERAL ',' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')'  */
#line 517 "scanner_parser/parser.yy"
                                                                                                                               {
    if (string((yyvsp[-9].string_val))!="greenai") {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedGreenAIReportBuiltin,
                                    "expected greenai report builtin", (yyloc));
        YYERROR;
    }
    (yyval.greenai_report)=located(new AST_GREENAI_REPORT_RULE(string((yyvsp[-7].string_val)),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc));
}
#line 3271 "parser.tab.cc"
    break;

  case 205: /* EXPRESSION_RULE: EXPRESSION_RULE '+' EXPRESSION_RULE  */
#line 527 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"+"), (yyloc)); }
#line 3277 "parser.tab.cc"
    break;

  case 206: /* EXPRESSION_RULE: EXPRESSION_RULE '-' EXPRESSION_RULE  */
#line 528 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"-"), (yyloc)); }
#line 3283 "parser.tab.cc"
    break;

  case 207: /* EXPRESSION_RULE: EXPRESSION_RULE '*' EXPRESSION_RULE  */
#line 529 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"*"), (yyloc)); }
#line 3289 "parser.tab.cc"
    break;

  case 208: /* EXPRESSION_RULE: EXPRESSION_RULE '/' EXPRESSION_RULE  */
#line 530 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"/"), (yyloc)); }
#line 3295 "parser.tab.cc"
    break;

  case 209: /* EXPRESSION_RULE: EXPRESSION_RULE '%' EXPRESSION_RULE  */
#line 531 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"%"), (yyloc)); }
#line 3301 "parser.tab.cc"
    break;

  case 210: /* EXPRESSION_RULE: EXPRESSION_RULE LESS EXPRESSION_RULE  */
#line 532 "scanner_parser/parser.yy"
                                           { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<"), (yyloc)); }
#line 3307 "parser.tab.cc"
    break;

  case 211: /* EXPRESSION_RULE: EXPRESSION_RULE LESS_OR_EQUAL EXPRESSION_RULE  */
#line 533 "scanner_parser/parser.yy"
                                                    { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<="), (yyloc)); }
#line 3313 "parser.tab.cc"
    break;

  case 212: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER EXPRESSION_RULE  */
#line 534 "scanner_parser/parser.yy"
                                              { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">"), (yyloc)); }
#line 3319 "parser.tab.cc"
    break;

  case 213: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER_OR_EQUAL EXPRESSION_RULE  */
#line 535 "scanner_parser/parser.yy"
                                                       { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">="), (yyloc)); }
#line 3325 "parser.tab.cc"
    break;

  case 214: /* EXPRESSION_RULE: EXPRESSION_RULE EQUAL EXPRESSION_RULE  */
#line 536 "scanner_parser/parser.yy"
                                            { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"=="), (yyloc)); }
#line 3331 "parser.tab.cc"
    break;

  case 215: /* EXPRESSION_RULE: EXPRESSION_RULE NOT_EQUAL EXPRESSION_RULE  */
#line 537 "scanner_parser/parser.yy"
                                                { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"!="), (yyloc)); }
#line 3337 "parser.tab.cc"
    break;

  case 216: /* EXPRESSION_RULE: EXPRESSION_RULE OR EXPRESSION_RULE  */
#line 538 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"||"), (yyloc)); }
#line 3343 "parser.tab.cc"
    break;

  case 217: /* EXPRESSION_RULE: EXPRESSION_RULE AND EXPRESSION_RULE  */
#line 539 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"&&"), (yyloc)); }
#line 3349 "parser.tab.cc"
    break;

  case 218: /* EXPRESSION_RULE: '-' EXPRESSION_RULE  */
#line 540 "scanner_parser/parser.yy"
                                       { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[0].expression),"-"), (yyloc)); }
#line 3355 "parser.tab.cc"
    break;

  case 219: /* EXPRESSION_RULE: '!' EXPRESSION_RULE  */
#line 541 "scanner_parser/parser.yy"
                          { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[0].expression),"!"), (yyloc)); }
#line 3361 "parser.tab.cc"
    break;

  case 220: /* EXPRESSION_RULE: INT_CAST '(' EXPRESSION_RULE ')'  */
#line 542 "scanner_parser/parser.yy"
                                       { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[-1].expression),"int"), (yyloc)); }
#line 3367 "parser.tab.cc"
    break;

  case 221: /* EXPRESSION_RULE: FLOAT_CAST '(' EXPRESSION_RULE ')'  */
#line 543 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[-1].expression),"float"), (yyloc)); }
#line 3373 "parser.tab.cc"
    break;

  case 222: /* EXPRESSION_RULE: '(' EXPRESSION_RULE ')'  */
#line 544 "scanner_parser/parser.yy"
                              { (yyval.expression)=(yyvsp[-1].expression); located((yyval.expression), (yyloc)); }
#line 3379 "parser.tab.cc"
    break;

  case 223: /* EXPRESSION_RULE: IDENTIFIER '(' EXPRESSION_LIST_OPT ')'  */
#line 545 "scanner_parser/parser.yy"
                                             { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3385 "parser.tab.cc"
    break;

  case 224: /* EXPRESSION_RULE: IDENTIFIER '.' IDENTIFIER '.' IDENTIFIER '(' EXPRESSION_LIST_OPT ')'  */
#line 546 "scanner_parser/parser.yy"
                                                                           { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-7].string_val))+"."+string((yyvsp[-5].string_val))+"."+string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3391 "parser.tab.cc"
    break;

  case 225: /* EXPRESSION_RULE: IDENTIFIER '.' TENSOR '.' IDENTIFIER '(' EXPRESSION_LIST_OPT ')'  */
#line 547 "scanner_parser/parser.yy"
                                                                       { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-7].string_val))+".tensor."+string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3397 "parser.tab.cc"
    break;

  case 226: /* EXPRESSION_RULE: VARIABLE_RULE  */
#line 548 "scanner_parser/parser.yy"
                    { (yyval.expression)=(yyvsp[0].variable); }
#line 3403 "parser.tab.cc"
    break;

  case 227: /* EXPRESSION_RULE: INT_LITERAL  */
#line 549 "scanner_parser/parser.yy"
                  { (yyval.expression)=located(new AST_LITERAL((yyvsp[0].integer_token)), (yyloc)); }
#line 3409 "parser.tab.cc"
    break;

  case 228: /* EXPRESSION_RULE: FLOAT_LITERAL  */
#line 550 "scanner_parser/parser.yy"
                    { (yyval.expression)=located(new AST_FLOAT_LITERAL((yyvsp[0].float_val)), (yyloc)); }
#line 3415 "parser.tab.cc"
    break;

  case 229: /* EXPRESSION_RULE: STRING_LITERAL  */
#line 551 "scanner_parser/parser.yy"
                     { (yyval.expression)=located(new AST_STRING_LITERAL(string((yyvsp[0].string_val))), (yyloc)); }
#line 3421 "parser.tab.cc"
    break;

  case 230: /* EXPRESSION_RULE: TRUE  */
#line 552 "scanner_parser/parser.yy"
           { (yyval.expression)=located(new AST_BOOL_LITERAL(true), (yyloc)); }
#line 3427 "parser.tab.cc"
    break;

  case 231: /* EXPRESSION_RULE: FALSE  */
#line 553 "scanner_parser/parser.yy"
            { (yyval.expression)=located(new AST_BOOL_LITERAL(false), (yyloc)); }
#line 3433 "parser.tab.cc"
    break;

  case 232: /* EXPRESSION_LIST_OPT: EXPRESSION_LIST_RULE  */
#line 556 "scanner_parser/parser.yy"
                           { (yyval.expression_list)=(yyvsp[0].expression_list); }
#line 3439 "parser.tab.cc"
    break;

  case 233: /* EXPRESSION_LIST_OPT: %empty  */
#line 557 "scanner_parser/parser.yy"
             { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); }
#line 3445 "parser.tab.cc"
    break;

  case 234: /* EXPRESSION_LIST_RULE: EXPRESSION_LIST_RULE ',' EXPRESSION_RULE  */
#line 560 "scanner_parser/parser.yy"
                                               { (yyval.expression_list)=(yyvsp[-2].expression_list); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3451 "parser.tab.cc"
    break;

  case 235: /* EXPRESSION_LIST_RULE: EXPRESSION_RULE  */
#line 561 "scanner_parser/parser.yy"
                      { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3457 "parser.tab.cc"
    break;

  case 236: /* VARIABLE_RULE: IDENTIFIER  */
#line 564 "scanner_parser/parser.yy"
                 { (yyval.variable)=located(new AST_SIMPLE_VARIABLE(string((yyvsp[0].string_val))), (yyloc)); }
#line 3463 "parser.tab.cc"
    break;

  case 237: /* VARIABLE_RULE: IDENTIFIER '[' EXPRESSION_RULE ']'  */
#line 565 "scanner_parser/parser.yy"
                                         { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 3469 "parser.tab.cc"
    break;

  case 238: /* VARIABLE_RULE: IDENTIFIER '[' EXPRESSION_RULE ',' EXPRESSION_LIST_RULE ']'  */
#line 566 "scanner_parser/parser.yy"
                                                                  { std::vector<AST_EXPRESSION_RULE *> idxs; idxs.push_back((yyvsp[-3].expression)); idxs.insert(idxs.end(), (yyvsp[-1].expression_list)->begin(), (yyvsp[-1].expression_list)->end()); (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-5].string_val)), idxs), (yyloc)); }
#line 3475 "parser.tab.cc"
    break;

  case 239: /* READ_VARIABLE_LIST_RULE: READ_VARIABLE_LIST_RULE ',' VARIABLE_RULE  */
#line 569 "scanner_parser/parser.yy"
                                                { (yyval.read_statement)=(yyvsp[-2].read_statement); (yyval.read_statement)->push_back((yyvsp[0].variable)); located((yyval.read_statement), (yyloc)); }
#line 3481 "parser.tab.cc"
    break;

  case 240: /* READ_VARIABLE_LIST_RULE: VARIABLE_RULE  */
#line 570 "scanner_parser/parser.yy"
                    { (yyval.read_statement)=located(new AST_READ_RULE(), (yyloc)); (yyval.read_statement)->push_back((yyvsp[0].variable)); }
#line 3487 "parser.tab.cc"
    break;

  case 241: /* PRINT_VARIABLE_LIST_RULE: PRINT_VARIABLE_LIST_RULE ',' EXPRESSION_RULE  */
#line 573 "scanner_parser/parser.yy"
                                                   { (yyval.print_statement)=(yyvsp[-2].print_statement); (yyval.print_statement)->push_back((yyvsp[0].expression)); located((yyval.print_statement), (yyloc)); }
#line 3493 "parser.tab.cc"
    break;

  case 242: /* PRINT_VARIABLE_LIST_RULE: EXPRESSION_RULE  */
#line 574 "scanner_parser/parser.yy"
                      { (yyval.print_statement)=located(new AST_PRINT_RULE(), (yyloc)); (yyval.print_statement)->push_back((yyvsp[0].expression)); }
#line 3499 "parser.tab.cc"
    break;


#line 3503 "parser.tab.cc"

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
      yyerror (YY_("syntax error"));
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

  return yyresult;
}

#line 576 "scanner_parser/parser.yy"


void yyerror(char const *s) {
    shorthand_parser_diagnostic(shorthand::diagnostics::ParserSyntaxError, s, yylloc);
}
