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
  YYSYMBOL_STRING_LITERAL = 20,            /* STRING_LITERAL  */
  YYSYMBOL_IDENTIFIER = 21,                /* IDENTIFIER  */
  YYSYMBOL_AI_INFER_BUILTIN = 22,          /* AI_INFER_BUILTIN  */
  YYSYMBOL_GREENAI_REPORT_BUILTIN = 23,    /* GREENAI_REPORT_BUILTIN  */
  YYSYMBOL_INT_LITERAL = 24,               /* INT_LITERAL  */
  YYSYMBOL_FLOAT_LITERAL = 25,             /* FLOAT_LITERAL  */
  YYSYMBOL_READ = 26,                      /* READ  */
  YYSYMBOL_PRINT = 27,                     /* PRINT  */
  YYSYMBOL_GOTO = 28,                      /* GOTO  */
  YYSYMBOL_BREAK = 29,                     /* BREAK  */
  YYSYMBOL_WHILE = 30,                     /* WHILE  */
  YYSYMBOL_LOOP = 31,                      /* LOOP  */
  YYSYMBOL_ELSE = 32,                      /* ELSE  */
  YYSYMBOL_IF = 33,                        /* IF  */
  YYSYMBOL_DEF = 34,                       /* DEF  */
  YYSYMBOL_LOAD_TENSOR = 35,               /* LOAD_TENSOR  */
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
  YYSYMBOL_PACKAGE = 46,                   /* PACKAGE  */
  YYSYMBOL_MODULE = 47,                    /* MODULE  */
  YYSYMBOL_IMPORT = 48,                    /* IMPORT  */
  YYSYMBOL_AS = 49,                        /* AS  */
  YYSYMBOL_MODEL = 50,                     /* MODEL  */
  YYSYMBOL_FORMAT = 51,                    /* FORMAT  */
  YYSYMBOL_PATH = 52,                      /* PATH  */
  YYSYMBOL_TASK = 53,                      /* TASK  */
  YYSYMBOL_PRECISION = 54,                 /* PRECISION  */
  YYSYMBOL_INPUT_SHAPE = 55,               /* INPUT_SHAPE  */
  YYSYMBOL_OUTPUT_SHAPE = 56,              /* OUTPUT_SHAPE  */
  YYSYMBOL_BACKEND_PREFERENCE = 57,        /* BACKEND_PREFERENCE  */
  YYSYMBOL_COMPACT = 58,                   /* COMPACT  */
  YYSYMBOL_QUALITY_GUARDRAIL = 59,         /* QUALITY_GUARDRAIL  */
  YYSYMBOL_GREENAI_CONTRACT_T = 60,        /* GREENAI_CONTRACT_T  */
  YYSYMBOL_FUNCTIONAL_UNIT = 61,           /* FUNCTIONAL_UNIT  */
  YYSYMBOL_SUCCESS_CRITERIA = 62,          /* SUCCESS_CRITERIA  */
  YYSYMBOL_BOUNDARY = 63,                  /* BOUNDARY  */
  YYSYMBOL_MEASUREMENT_QUALITY = 64,       /* MEASUREMENT_QUALITY  */
  YYSYMBOL_DATA_QUALITY = 65,              /* DATA_QUALITY  */
  YYSYMBOL_CARBON_FACTOR = 66,             /* CARBON_FACTOR  */
  YYSYMBOL_ENERGY_BUDGET_J = 67,           /* ENERGY_BUDGET_J  */
  YYSYMBOL_CARBON_BUDGET_GCO2E = 68,       /* CARBON_BUDGET_GCO2E  */
  YYSYMBOL_EVIDENCE_RETENTION = 69,        /* EVIDENCE_RETENTION  */
  YYSYMBOL_CLAIMS_MODE = 70,               /* CLAIMS_MODE  */
  YYSYMBOL_EVIDENCE_ONLY = 71,             /* EVIDENCE_ONLY  */
  YYSYMBOL_GREENAI_MEASURE = 72,           /* GREENAI_MEASURE  */
  YYSYMBOL_INFER = 73,                     /* INFER  */
  YYSYMBOL_TENSOR = 74,                    /* TENSOR  */
  YYSYMBOL_CERTIFICATION_PROFILE = 75,     /* CERTIFICATION_PROFILE  */
  YYSYMBOL_CERTIFICATION = 76,             /* CERTIFICATION  */
  YYSYMBOL_WORKLOAD = 77,                  /* WORKLOAD  */
  YYSYMBOL_MEASUREMENT_PLAN = 78,          /* MEASUREMENT_PLAN  */
  YYSYMBOL_AI_LIFECYCLE = 79,              /* AI_LIFECYCLE  */
  YYSYMBOL_RAG_PIPELINE = 80,              /* RAG_PIPELINE  */
  YYSYMBOL_TOKEN_BUDGET = 81,              /* TOKEN_BUDGET  */
  YYSYMBOL_MODEL_ROUTING = 82,             /* MODEL_ROUTING  */
  YYSYMBOL_GUARDRAILS = 83,                /* GUARDRAILS  */
  YYSYMBOL_INT8 = 84,                      /* INT8  */
  YYSYMBOL_FP16 = 85,                      /* FP16  */
  YYSYMBOL_FP32 = 86,                      /* FP32  */
  YYSYMBOL_BF16 = 87,                      /* BF16  */
  YYSYMBOL_INT4 = 88,                      /* INT4  */
  YYSYMBOL_FP64 = 89,                      /* FP64  */
  YYSYMBOL_ONNX = 90,                      /* ONNX  */
  YYSYMBOL_ENGINE = 91,                    /* ENGINE  */
  YYSYMBOL_TORCHSCRIPT = 92,               /* TORCHSCRIPT  */
  YYSYMBOL_OPENVINO_IR = 93,               /* OPENVINO_IR  */
  YYSYMBOL_GGUF = 94,                      /* GGUF  */
  YYSYMBOL_TENSORRT = 95,                  /* TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_TENSORRT = 96,      /* ONNXRUNTIME_TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_CUDA = 97,          /* ONNXRUNTIME_CUDA  */
  YYSYMBOL_ONNXRUNTIME_CPU = 98,           /* ONNXRUNTIME_CPU  */
  YYSYMBOL_OPENVINO = 99,                  /* OPENVINO  */
  YYSYMBOL_LIBTORCH = 100,                 /* LIBTORCH  */
  YYSYMBOL_LLAMACPP = 101,                 /* LLAMACPP  */
  YYSYMBOL_FALLBACK = 102,                 /* FALLBACK  */
  YYSYMBOL_MQ1 = 103,                      /* MQ1  */
  YYSYMBOL_MQ2 = 104,                      /* MQ2  */
  YYSYMBOL_MQ3 = 105,                      /* MQ3  */
  YYSYMBOL_MQ4 = 106,                      /* MQ4  */
  YYSYMBOL_DQ1 = 107,                      /* DQ1  */
  YYSYMBOL_DQ2 = 108,                      /* DQ2  */
  YYSYMBOL_DQ3 = 109,                      /* DQ3  */
  YYSYMBOL_DQ4 = 110,                      /* DQ4  */
  YYSYMBOL_LOCATION = 111,                 /* LOCATION  */
  YYSYMBOL_CI_CD = 112,                    /* CI_CD  */
  YYSYMBOL_THIRDPARTY = 113,               /* THIRDPARTY  */
  YYSYMBOL_ACCELERATOR = 114,              /* ACCELERATOR  */
  YYSYMBOL_COMPUTE = 115,                  /* COMPUTE  */
  YYSYMBOL_STORAGE = 116,                  /* STORAGE  */
  YYSYMBOL_NETWORK = 117,                  /* NETWORK  */
  YYSYMBOL_118_ = 118,                     /* ';'  */
  YYSYMBOL_119_ = 119,                     /* '.'  */
  YYSYMBOL_120_ = 120,                     /* '('  */
  YYSYMBOL_121_ = 121,                     /* ')'  */
  YYSYMBOL_122_ = 122,                     /* ','  */
  YYSYMBOL_123_ = 123,                     /* '['  */
  YYSYMBOL_124_ = 124,                     /* ']'  */
  YYSYMBOL_125_ = 125,                     /* '{'  */
  YYSYMBOL_126_ = 126,                     /* '}'  */
  YYSYMBOL_127_ = 127,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 128,                 /* $accept  */
  YYSYMBOL_PROGRAMME_RULE = 129,           /* PROGRAMME_RULE  */
  YYSYMBOL_MODULE_PREAMBLE_RULE = 130,     /* MODULE_PREAMBLE_RULE  */
  YYSYMBOL_PACKAGE_DECLARATION = 131,      /* PACKAGE_DECLARATION  */
  YYSYMBOL_MODULE_DECLARATION = 132,       /* MODULE_DECLARATION  */
  YYSYMBOL_IMPORT_DECLARATION = 133,       /* IMPORT_DECLARATION  */
  YYSYMBOL_MODULE_PATH = 134,              /* MODULE_PATH  */
  YYSYMBOL_IMPORT_ALIAS_OPT = 135,         /* IMPORT_ALIAS_OPT  */
  YYSYMBOL_FUNCTION_LIST_RULE = 136,       /* FUNCTION_LIST_RULE  */
  YYSYMBOL_FUNCTION_RULE = 137,            /* FUNCTION_RULE  */
  YYSYMBOL_FUNCTION_PARAMETER_LIST_RULE = 138, /* FUNCTION_PARAMETER_LIST_RULE  */
  YYSYMBOL_DECLARATION_STATEMENT_LIST_RULE = 139, /* DECLARATION_STATEMENT_LIST_RULE  */
  YYSYMBOL_ShortType = 140,                /* ShortType  */
  YYSYMBOL_DECLARATION_STATEMENT_RULE = 141, /* DECLARATION_STATEMENT_RULE  */
  YYSYMBOL_DECLARATION_VARIABLE_LIST_RULE = 142, /* DECLARATION_VARIABLE_LIST_RULE  */
  YYSYMBOL_LOGIC_BLOCK = 143,              /* LOGIC_BLOCK  */
  YYSYMBOL_TOP_LEVEL_STATEMENT_LIST_RULE = 144, /* TOP_LEVEL_STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_BLOCK_RULE = 145,     /* STATEMENT_BLOCK_RULE  */
  YYSYMBOL_STATEMENT_LIST_RULE = 146,      /* STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_RULE = 147,           /* STATEMENT_RULE  */
  YYSYMBOL_EXECUTABLE_STATEMENT_RULE = 148, /* EXECUTABLE_STATEMENT_RULE  */
  YYSYMBOL_RETURN_STATEMENT = 149,         /* RETURN_STATEMENT  */
  YYSYMBOL_INFER_STATEMENT = 150,          /* INFER_STATEMENT  */
  YYSYMBOL_LOAD_TENSOR_STATEMENT = 151,    /* LOAD_TENSOR_STATEMENT  */
  YYSYMBOL_TENSOR_DECLARATION = 152,       /* TENSOR_DECLARATION  */
  YYSYMBOL_TENSOR_INITIALIZER = 153,       /* TENSOR_INITIALIZER  */
  YYSYMBOL_TENSOR_VALUES = 154,            /* TENSOR_VALUES  */
  YYSYMBOL_TENSOR_NUMBER = 155,            /* TENSOR_NUMBER  */
  YYSYMBOL_MODEL_DECLARATION = 156,        /* MODEL_DECLARATION  */
  YYSYMBOL_157_1 = 157,                    /* $@1  */
  YYSYMBOL_MODEL_FIELD_LIST = 158,         /* MODEL_FIELD_LIST  */
  YYSYMBOL_MODEL_FIELD = 159,              /* MODEL_FIELD  */
  YYSYMBOL_BACKEND_LIST = 160,             /* BACKEND_LIST  */
  YYSYMBOL_GREENAI_CONTRACT = 161,         /* GREENAI_CONTRACT  */
  YYSYMBOL_162_2 = 162,                    /* $@2  */
  YYSYMBOL_CONTRACT_FIELD_LIST = 163,      /* CONTRACT_FIELD_LIST  */
  YYSYMBOL_CONTRACT_FIELD = 164,           /* CONTRACT_FIELD  */
  YYSYMBOL_BOUNDARY_LIST = 165,            /* BOUNDARY_LIST  */
  YYSYMBOL_GREENAI_MEASUREMENT = 166,      /* GREENAI_MEASUREMENT  */
  YYSYMBOL_167_3 = 167,                    /* $@3  */
  YYSYMBOL_MEASURE_FIELD_LIST = 168,       /* MEASURE_FIELD_LIST  */
  YYSYMBOL_MEASURE_FIELD = 169,            /* MEASURE_FIELD  */
  YYSYMBOL_C3ECO_DECLARATION = 170,        /* C3ECO_DECLARATION  */
  YYSYMBOL_171_4 = 171,                    /* $@4  */
  YYSYMBOL_172_5 = 172,                    /* $@5  */
  YYSYMBOL_173_6 = 173,                    /* $@6  */
  YYSYMBOL_174_7 = 174,                    /* $@7  */
  YYSYMBOL_175_8 = 175,                    /* $@8  */
  YYSYMBOL_176_9 = 176,                    /* $@9  */
  YYSYMBOL_177_10 = 177,                   /* $@10  */
  YYSYMBOL_178_11 = 178,                   /* $@11  */
  YYSYMBOL_179_12 = 179,                   /* $@12  */
  YYSYMBOL_180_13 = 180,                   /* $@13  */
  YYSYMBOL_181_14 = 181,                   /* $@14  */
  YYSYMBOL_C3ECO_FIELD_LIST = 182,         /* C3ECO_FIELD_LIST  */
  YYSYMBOL_C3ECO_FIELD = 183,              /* C3ECO_FIELD  */
  YYSYMBOL_C3ECO_FIELD_NAME = 184,         /* C3ECO_FIELD_NAME  */
  YYSYMBOL_C3ECO_IDENTIFIER_VALUE = 185,   /* C3ECO_IDENTIFIER_VALUE  */
  YYSYMBOL_FORMAT_NAME = 186,              /* FORMAT_NAME  */
  YYSYMBOL_PRECISION_NAME = 187,           /* PRECISION_NAME  */
  YYSYMBOL_BACKEND_NAME = 188,             /* BACKEND_NAME  */
  YYSYMBOL_MQ_NAME = 189,                  /* MQ_NAME  */
  YYSYMBOL_DQ_NAME = 190,                  /* DQ_NAME  */
  YYSYMBOL_BOUNDARY_NAME = 191,            /* BOUNDARY_NAME  */
  YYSYMBOL_AI_INFER_RULE = 192,            /* AI_INFER_RULE  */
  YYSYMBOL_GREENAI_REPORT_RULE = 193,      /* GREENAI_REPORT_RULE  */
  YYSYMBOL_EXPRESSION_RULE = 194,          /* EXPRESSION_RULE  */
  YYSYMBOL_EXPRESSION_LIST_OPT = 195,      /* EXPRESSION_LIST_OPT  */
  YYSYMBOL_EXPRESSION_LIST_RULE = 196,     /* EXPRESSION_LIST_RULE  */
  YYSYMBOL_VARIABLE_RULE = 197,            /* VARIABLE_RULE  */
  YYSYMBOL_READ_VARIABLE_LIST_RULE = 198,  /* READ_VARIABLE_LIST_RULE  */
  YYSYMBOL_PRINT_VARIABLE_LIST_RULE = 199  /* PRINT_VARIABLE_LIST_RULE  */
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

#line 490 "parser.tab.cc"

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
#define YYLAST   936

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  128
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  72
/* YYNRULES -- Number of rules.  */
#define YYNRULES  234
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  487

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   366


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,    18,     2,     2,
     120,   121,    16,    14,   122,    15,   119,    17,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   127,   118,
       2,     4,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   123,     2,   124,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   125,     2,   126,     2,     2,     2,     2,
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
       6,     7,     8,     9,    10,    11,    12,    13,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,    88,    89,    90,
      91,    92,    93,    94,    95,    96,    97,    98,    99,   100,
     101,   102,   103,   104,   105,   106,   107,   108,   109,   110,
     111,   112,   113,   114,   115,   116,   117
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
     389,   390,   391,   392,   393,   394,   395,   398,   399,   402,
     403,   406,   407,   408,   409,   411,   431,   432,   433,   434,
     435,   439,   440,   441,   442,   444,   444,   445,   445,   446,
     446,   446,   446,   446,   446,   446,   446,   446,   446,   447,
     447,   449,   449,   450,   450,   451,   451,   451,   451,   451,
     451,   451,   451,   451,   451,   451,   452,   452,   454,   454,
     455,   455,   456,   456,   459,   459,   460,   460,   461,   461,
     462,   462,   463,   463,   464,   464,   465,   465,   466,   466,
     467,   467,   468,   468,   469,   469,   470,   470,   472,   473,
     474,   475,   476,   477,   479,   480,   481,   482,   483,   484,
     487,   488,   489,   490,   491,   492,   493,   495,   495,   495,
     495,   495,   496,   496,   496,   496,   496,   496,   496,   497,
     497,   497,   497,   497,   497,   497,   497,   498,   498,   498,
     498,   499,   499,   499,   499,   500,   500,   500,   500,   500,
     500,   502,   511,   521,   522,   523,   524,   525,   526,   527,
     528,   529,   530,   531,   532,   533,   534,   535,   536,   537,
     538,   539,   540,   541,   542,   545,   546,   549,   550,   553,
     554,   557,   558,   561,   562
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
  "STRING_LITERAL", "IDENTIFIER", "AI_INFER_BUILTIN",
  "GREENAI_REPORT_BUILTIN", "INT_LITERAL", "FLOAT_LITERAL", "READ",
  "PRINT", "GOTO", "BREAK", "WHILE", "LOOP", "ELSE", "IF", "DEF",
  "LOAD_TENSOR", "INT", "FLOAT", "STRING", "VOID", "BOOL", "DOUBLE",
  "RETURN", "CONTINUE", "TRUE", "FALSE", "PACKAGE", "MODULE", "IMPORT",
  "AS", "MODEL", "FORMAT", "PATH", "TASK", "PRECISION", "INPUT_SHAPE",
  "OUTPUT_SHAPE", "BACKEND_PREFERENCE", "COMPACT", "QUALITY_GUARDRAIL",
  "GREENAI_CONTRACT_T", "FUNCTIONAL_UNIT", "SUCCESS_CRITERIA", "BOUNDARY",
  "MEASUREMENT_QUALITY", "DATA_QUALITY", "CARBON_FACTOR",
  "ENERGY_BUDGET_J", "CARBON_BUDGET_GCO2E", "EVIDENCE_RETENTION",
  "CLAIMS_MODE", "EVIDENCE_ONLY", "GREENAI_MEASURE", "INFER", "TENSOR",
  "CERTIFICATION_PROFILE", "CERTIFICATION", "WORKLOAD", "MEASUREMENT_PLAN",
  "AI_LIFECYCLE", "RAG_PIPELINE", "TOKEN_BUDGET", "MODEL_ROUTING",
  "GUARDRAILS", "INT8", "FP16", "FP32", "BF16", "INT4", "FP64", "ONNX",
  "ENGINE", "TORCHSCRIPT", "OPENVINO_IR", "GGUF", "TENSORRT",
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
  "RETURN_STATEMENT", "INFER_STATEMENT", "LOAD_TENSOR_STATEMENT",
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

#define YYPACT_NINF (-320)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -320,    89,   167,  -320,  -320,  -320,  -320,  -320,  -320,  -320,
      -7,    -7,    -7,  -320,  -320,  -320,   234,    82,    23,  -320,
       9,    14,   -39,   584,    36,    44,    67,  -320,  -320,   162,
    -320,   175,    84,   480,  -320,    58,    80,   102,  -320,  -320,
     223,   480,   224,   128,   480,   480,   234,    10,   452,   130,
    -320,  -320,   243,   264,   278,   284,   285,   296,   316,   322,
     323,   325,   335,   341,   342,   366,   382,   383,  -320,   480,
     515,   189,  -320,   653,  -320,  -320,  -320,  -320,  -320,  -320,
    -320,  -320,  -320,  -320,   227,   246,   324,   401,  -320,   392,
     385,  -320,  -320,  -320,   -88,  -320,  -320,   480,   480,  -320,
     402,   404,   303,  -320,   -85,   830,    57,    13,  -320,    61,
     423,    61,   417,   318,   433,  -320,   343,  -320,   330,   331,
     332,   334,   345,   340,   -31,   349,   350,   354,   368,   369,
     373,   377,   378,   393,   272,   381,   408,  -320,  -320,  -320,
    -320,  -320,  -320,   480,   480,   480,   480,   480,   480,   480,
     480,   480,   480,   480,   480,   480,  -320,   480,   395,   384,
     830,   399,   400,    11,   405,   407,  -320,   223,  -320,   480,
     480,  -320,  -320,   480,   491,   411,   480,   410,  -320,  -320,
    -320,  -320,  -320,  -320,   524,  -320,  -320,  -320,  -320,  -320,
    -320,  -320,   527,  -320,  -320,  -320,  -320,  -320,  -320,  -320,
    -320,  -320,  -320,  -320,  -320,  -320,   879,   891,   918,   918,
     309,   309,   309,   309,   200,   200,  -320,  -320,  -320,   360,
    -320,   525,  -320,   480,  -320,   541,   480,  -320,   830,   374,
     154,   437,   234,    76,   480,  -320,  -320,  -320,  -320,  -320,
     442,   560,  -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,
    -320,  -320,   443,   830,   444,   225,  -320,   480,  -320,   448,
     234,  -320,   480,    90,    93,   447,   121,   649,   -17,    -4,
     445,   453,   678,   679,   696,   697,   725,   726,   747,   748,
     758,  -320,   554,   480,    33,   437,   403,   459,   480,   372,
     565,   566,   -31,   581,   582,   299,   129,   593,   485,  -320,
     595,   600,   601,   467,   122,   144,   511,   599,   606,   604,
     561,   507,  -320,  -320,  -320,  -320,  -320,  -320,  -320,   513,
    -320,   809,   518,   132,   519,  -320,   617,   618,   114,  -320,
     523,   528,   530,   531,   532,   533,   534,   535,   536,   521,
     251,   480,  -320,  -320,  -320,  -320,   286,  -320,  -320,  -320,
    -320,  -320,   537,   551,   553,   567,   569,   571,  -320,  -320,
    -320,  -320,  -320,  -320,  -320,  -320,    70,  -320,   572,   573,
     631,  -320,   660,   574,   575,  -320,  -320,  -320,  -320,  -320,
    -320,    73,  -320,  -320,  -320,  -320,  -320,   576,  -320,  -320,
    -320,  -320,   583,   659,   587,   588,   589,   602,  -320,  -320,
     603,  -320,   605,   625,   630,   632,  -320,  -320,  -320,   634,
    -320,  -320,  -320,  -320,   635,   636,  -320,   643,   646,   185,
    -320,  -320,  -320,    75,  -320,  -320,  -320,  -320,  -320,  -320,
    -320,  -320,  -320,  -320,  -320,   480,    61,   647,  -320,  -320,
    -320,  -320,  -320,  -320,  -320,   299,  -320,  -320,   687,   695,
    -320,  -320,  -320,   467,  -320,  -320,   648,  -320,  -320,  -320,
    -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,
    -320,  -320,  -320,    37,  -320,   304,  -320,  -320,  -320,   652,
     654,  -320,  -320,  -320,  -320,  -320,  -320
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       3,     0,     0,     1,    21,    22,    24,    25,    26,    23,
       0,     0,     0,     4,     5,     6,    15,    32,     0,    10,
       0,     0,    12,     0,     0,    30,    27,    20,     7,     0,
       8,     0,     0,     0,   222,   229,     0,     0,   220,   221,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     223,   224,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    66,     0,
       0,     0,     2,    33,    52,    35,    48,    46,    47,    42,
      41,    43,    44,    45,     0,     0,     0,   219,    19,     0,
       0,    11,    13,     9,   229,   216,   219,   226,     0,    65,
       0,     0,   229,   232,     0,   234,     0,     0,    61,     0,
     219,     0,     0,     0,     0,    68,     0,    49,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    38,    39,    14,
      34,    64,    63,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    50,     0,     0,    28,
     228,     0,   225,     0,     0,     0,    60,     0,    62,     0,
       0,    58,    57,     0,    53,     0,     0,     0,    67,    85,
     101,   128,   132,   118,     0,   178,   172,   174,   175,   176,
     173,   177,     0,   124,   126,   130,   134,   136,   138,   140,
     142,   144,   217,    40,    36,    37,   214,   215,   212,   213,
     208,   209,   210,   211,   203,   204,   205,   206,   207,     0,
      31,     0,   218,     0,   230,     0,     0,   231,   233,     0,
       0,     0,    18,     0,     0,    88,   104,   147,   147,   121,
       0,    76,   147,   147,   147,   147,   147,   147,   147,   147,
     147,    51,     0,   227,     0,     0,    59,     0,    54,     0,
      17,    73,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    29,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    87,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   103,   154,   157,   158,   159,   155,   156,     0,
     146,     0,     0,     0,     0,   120,     0,     0,     0,    75,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    55,    16,    74,    71,     0,   167,   168,   169,
     170,   171,     0,     0,     0,     0,     0,     0,   179,   180,
     181,   182,   183,   184,   185,   186,     0,   100,     0,     0,
       0,    86,     0,     0,     0,   199,   200,   196,   195,   197,
     198,     0,   117,   187,   188,   189,   190,     0,   191,   192,
     193,   194,     0,     0,     0,     0,     0,     0,   102,   129,
       0,   160,     0,     0,     0,     0,   165,   166,   164,     0,
     162,   163,   161,   133,     0,     0,   119,     0,     0,     0,
      81,    82,    78,     0,    79,   125,   127,   131,   135,   137,
     139,   141,   143,   145,   201,     0,     0,     0,    89,    90,
      91,    92,    93,    94,    95,     0,    96,    97,     0,     0,
     105,   106,   107,     0,   108,   109,     0,   111,   112,   114,
     115,   148,   150,   151,   152,   153,   149,   123,   122,    70,
      69,    83,    84,     0,    77,     0,    56,    72,    99,     0,
       0,   116,   110,    80,   202,    98,   113
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -320,  -320,  -320,  -320,  -320,  -320,   209,  -320,  -320,  -320,
    -320,   490,   703,   -11,  -320,  -320,  -320,  -108,  -320,   638,
       1,  -320,  -320,  -320,  -320,  -320,  -320,   294,  -320,  -320,
    -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,
    -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,  -320,
    -320,  -320,  -320,  -320,   619,  -320,  -320,  -320,  -320,   432,
     337,   455,   456,  -319,  -320,  -320,   -33,  -320,  -320,   -10,
    -320,  -320
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    13,    14,    15,    20,    32,    23,    71,
     259,    16,    17,    18,    26,    72,    73,    74,   136,   137,
     138,    76,    77,    78,    79,   271,   423,   424,    80,   235,
     264,   299,   366,    81,   236,   265,   312,   381,    82,   239,
     268,   325,    83,   242,   243,   237,   244,   238,   245,   246,
     247,   248,   249,   250,   266,   320,   321,   409,   352,   192,
     367,   387,   392,   382,    84,    85,    86,   161,   162,    96,
     104,   106
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      95,   172,   412,   174,   323,    24,   185,   326,   105,   327,
      31,   109,   111,    87,    19,   116,   143,   144,   145,   146,
     147,   148,   149,   150,    75,   151,   152,   153,   154,   155,
     103,   113,    97,   166,   110,    98,   134,   167,   143,   144,
     145,   146,   147,   148,   149,   150,   170,   151,   152,   153,
     154,   155,   419,   186,   187,   188,   189,   190,   191,   135,
      87,   420,   421,    87,   160,   163,   143,   144,   145,   146,
     147,   148,   149,   150,   140,   151,   152,   153,   154,   155,
      29,   143,   144,   145,   146,   147,   148,   149,   150,     3,
     151,   152,   153,   154,   155,   143,   144,   145,   146,   147,
     148,   149,   150,    25,   151,   152,   153,   154,   155,   324,
     206,   207,   208,   209,   210,   211,   212,   213,   214,   215,
     216,   217,   218,   258,   219,   135,    87,    28,    29,   419,
     114,   171,    30,    29,   481,   224,   228,   229,   420,   421,
     230,    27,   313,   233,   289,   290,   291,   292,   293,   294,
     295,   296,   297,   414,    88,   341,   415,   227,    70,   143,
     144,   145,   146,   147,   148,   149,   150,    89,   151,   152,
     153,   154,   155,   368,   369,   168,   342,   343,    97,   169,
     314,    98,   315,    91,   316,    99,    70,   317,   444,    90,
     253,   452,   445,   255,   261,   453,    92,   473,   262,   474,
     100,   263,    93,     4,     5,     6,     7,     8,     9,   471,
     472,   287,   288,    10,    11,    12,   153,   154,   155,   298,
      21,    22,   101,   318,   284,   383,   384,   385,   386,   286,
     143,   144,   145,   146,   147,   148,   149,   150,   422,   151,
     152,   153,   154,   155,   102,   107,   108,   319,   117,    24,
     340,   388,   389,   390,   391,   346,   143,   144,   145,   146,
     147,   148,   149,   150,   118,   151,   152,   153,   154,   155,
       4,     5,     6,     7,     8,     9,   257,   143,   144,   145,
     146,   147,   148,   149,   150,   119,   151,   152,   153,   154,
     155,   143,   144,   145,   146,   147,   148,   149,   150,   120,
     151,   152,   153,   154,   155,   121,   122,   139,   436,   143,
     144,   145,   146,   147,   148,   149,   150,   123,   151,   152,
     153,   154,   155,   151,   152,   153,   154,   155,   476,   143,
     144,   145,   146,   147,   148,   149,   150,   124,   151,   152,
     153,   154,   155,   125,   126,   141,   127,   283,   143,   144,
     145,   146,   147,   148,   149,   150,   128,   151,   152,   153,
     154,   155,   129,   130,   142,   143,   144,   145,   146,   147,
     148,   149,   150,   435,   151,   152,   153,   154,   155,   143,
     144,   145,   146,   147,   148,   149,   150,   131,   151,   152,
     153,   154,   155,   202,   358,   359,   360,   361,   362,   363,
     364,   365,   475,   132,   133,   157,   159,   437,   143,   144,
     145,   146,   147,   148,   149,   150,   158,   151,   152,   153,
     154,   155,   164,    33,   165,   484,    98,   173,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,   175,    44,
     176,    45,   156,    47,     4,     5,     6,     7,     8,     9,
      48,    49,    50,    51,   177,   179,   180,   181,    52,   182,
     184,   178,   347,   348,   349,   350,   351,    33,    53,    54,
     183,    55,    34,    94,   193,   194,    38,    39,   251,   195,
      56,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,   256,   196,   197,    33,    50,    51,   198,   203,
      34,    94,   199,   200,    38,    39,   300,   221,   301,   302,
     303,   304,   305,   306,   307,   308,   309,   310,   201,   220,
     222,   344,   223,   231,    50,    51,    68,   225,    69,   226,
      33,   232,   234,    70,   204,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,   240,    44,   241,    45,   252,
      47,     4,     5,     6,     7,     8,     9,    48,    49,    50,
      51,   254,    70,   269,   270,    52,   282,   281,   328,   285,
     115,   329,    69,   311,   339,    53,    54,   345,    55,   375,
     376,   377,   378,   379,   380,   353,   354,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    33,
      69,   356,   357,   371,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,   370,    44,   372,    45,    46,    47,
     373,   374,   393,   394,   396,   398,    48,    49,    50,    51,
     395,   399,   397,    68,    52,    69,   413,   416,   417,   418,
      70,   425,   434,   448,    53,    54,   426,    55,   427,   428,
     429,   430,   431,   432,   433,   438,    56,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    33,   439,
     313,   440,   449,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,   456,    44,   441,    45,   442,    47,   443,
     446,   447,   450,   451,   454,    48,    49,    50,    51,   313,
     313,   455,    68,    52,    69,   457,   458,   459,   314,    70,
     315,   479,   316,    53,    54,   317,    55,   313,   313,   480,
     460,   461,   260,   462,   355,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,   314,   314,   315,
     315,   316,   316,   463,   317,   317,   313,   313,   464,   112,
     465,   318,   466,   467,   468,   314,   314,   315,   315,   316,
     316,   469,   317,   317,   470,   477,   482,   483,   313,   313,
     485,    68,   486,    69,   205,   322,   410,   411,    70,   313,
     318,   318,   478,     0,   314,   314,   315,   315,   316,   316,
       0,   317,   317,     0,     0,     0,     0,     0,   318,   318,
       0,     0,     0,     0,   330,   331,   314,   314,   315,   315,
     316,   316,     0,   317,   317,     0,     0,   314,     0,   315,
       0,   316,   332,   333,   317,     0,     0,   318,   318,   400,
     401,     0,     0,   402,   403,   143,   144,   145,   146,   147,
     148,   149,   150,     0,   151,   152,   153,   154,   155,   318,
     318,   334,   335,   404,   405,     0,     0,   267,     0,     0,
     318,   272,   273,   274,   275,   276,   277,   278,   279,   280,
       0,     0,     0,   336,   337,     0,     0,     0,     0,     0,
     406,     0,     0,     0,   338,   144,   145,   146,   147,   148,
     149,   150,     0,   151,   152,   153,   154,   155,   145,   146,
     147,   148,   149,   150,     0,   151,   152,   153,   154,   155,
       0,   407,   383,   384,   385,   386,   388,   389,   390,   391,
     408,   375,   376,   377,   378,   379,   380,   147,   148,   149,
     150,     0,   151,   152,   153,   154,   155
};

static const yytype_int16 yycheck[] =
{
      33,   109,   321,   111,    21,    16,    37,    11,    41,    13,
      49,    44,    45,    23,    21,    48,     5,     6,     7,     8,
       9,    10,    11,    12,    23,    14,    15,    16,    17,    18,
      40,    21,   120,   118,    44,   123,    69,   122,     5,     6,
       7,     8,     9,    10,    11,    12,    33,    14,    15,    16,
      17,    18,    15,    84,    85,    86,    87,    88,    89,    70,
      70,    24,    25,    73,    97,    98,     5,     6,     7,     8,
       9,    10,    11,    12,    73,    14,    15,    16,    17,    18,
     119,     5,     6,     7,     8,     9,    10,    11,    12,     0,
      14,    15,    16,    17,    18,     5,     6,     7,     8,     9,
      10,    11,    12,    21,    14,    15,    16,    17,    18,   126,
     143,   144,   145,   146,   147,   148,   149,   150,   151,   152,
     153,   154,   155,   231,   157,   136,   136,   118,   119,    15,
     120,   118,   118,   119,   453,   124,   169,   170,    24,    25,
     173,   118,    21,   176,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    21,   118,   122,    24,   167,   125,     5,
       6,     7,     8,     9,    10,    11,    12,   123,    14,    15,
      16,    17,    18,    44,    45,   118,   284,   285,   120,   122,
      59,   123,    61,    21,    63,   127,   125,    66,   118,   122,
     223,   118,   122,   226,   118,   122,    21,   122,   122,   124,
     120,   234,   118,    36,    37,    38,    39,    40,    41,    24,
      25,   121,   122,    46,    47,    48,    16,    17,    18,   126,
      11,    12,   120,   102,   257,   103,   104,   105,   106,   262,
       5,     6,     7,     8,     9,    10,    11,    12,   124,    14,
      15,    16,    17,    18,    21,    21,   118,   126,   118,   260,
     283,   107,   108,   109,   110,   288,     5,     6,     7,     8,
       9,    10,    11,    12,    21,    14,    15,    16,    17,    18,
      36,    37,    38,    39,    40,    41,   122,     5,     6,     7,
       8,     9,    10,    11,    12,    21,    14,    15,    16,    17,
      18,     5,     6,     7,     8,     9,    10,    11,    12,    21,
      14,    15,    16,    17,    18,    21,    21,   118,   341,     5,
       6,     7,     8,     9,    10,    11,    12,    21,    14,    15,
      16,    17,    18,    14,    15,    16,    17,    18,   436,     5,
       6,     7,     8,     9,    10,    11,    12,    21,    14,    15,
      16,    17,    18,    21,    21,   118,    21,   122,     5,     6,
       7,     8,     9,    10,    11,    12,    21,    14,    15,    16,
      17,    18,    21,    21,   118,     5,     6,     7,     8,     9,
      10,    11,    12,   122,    14,    15,    16,    17,    18,     5,
       6,     7,     8,     9,    10,    11,    12,    21,    14,    15,
      16,    17,    18,   121,    95,    96,    97,    98,    99,   100,
     101,   102,   435,    21,    21,     4,    21,   121,     5,     6,
       7,     8,     9,    10,    11,    12,    24,    14,    15,    16,
      17,    18,    20,    15,    20,   121,   123,     4,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    21,    31,
     122,    33,   118,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    21,   125,   125,   125,    50,   125,
     120,   118,    90,    91,    92,    93,    94,    15,    60,    61,
     125,    63,    20,    21,   125,   125,    24,    25,   118,   125,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,   118,   125,   125,    15,    44,    45,   125,   118,
      20,    21,   125,   125,    24,    25,    59,   123,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,   125,   124,
     121,   118,   122,    32,    44,    45,   118,   122,   120,   122,
      15,   120,   122,   125,   126,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    21,    31,    20,    33,    24,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    20,   125,   121,     4,    50,   122,   124,   123,   121,
     118,   118,   120,   126,    20,    60,    61,   118,    63,   112,
     113,   114,   115,   116,   117,    20,    20,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    15,
     120,    20,    20,   118,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    21,    31,    21,    33,    34,    35,
      20,    20,   111,    24,    20,   118,    42,    43,    44,    45,
      24,   118,    71,   118,    50,   120,   118,   118,    21,    21,
     125,   118,   121,    12,    60,    61,   118,    63,   118,   118,
     118,   118,   118,   118,   118,   118,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    15,   118,
      21,   118,    12,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    24,    31,   118,    33,   118,    35,   118,
     118,   118,   118,   118,   118,    42,    43,    44,    45,    21,
      21,   118,   118,    50,   120,   118,   118,   118,    59,   125,
      61,    24,    63,    60,    61,    66,    63,    21,    21,    24,
     118,   118,   232,   118,   292,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    59,    59,    61,
      61,    63,    63,   118,    66,    66,    21,    21,   118,    46,
     118,   102,   118,   118,   118,    59,    59,    61,    61,    63,
      63,   118,    66,    66,   118,   118,   118,   473,    21,    21,
     118,   118,   118,   120,   136,   126,   321,   321,   125,    21,
     102,   102,   445,    -1,    59,    59,    61,    61,    63,    63,
      -1,    66,    66,    -1,    -1,    -1,    -1,    -1,   102,   102,
      -1,    -1,    -1,    -1,   126,   126,    59,    59,    61,    61,
      63,    63,    -1,    66,    66,    -1,    -1,    59,    -1,    61,
      -1,    63,   126,   126,    66,    -1,    -1,   102,   102,    20,
      21,    -1,    -1,    24,    25,     5,     6,     7,     8,     9,
      10,    11,    12,    -1,    14,    15,    16,    17,    18,   102,
     102,   126,   126,    44,    45,    -1,    -1,   238,    -1,    -1,
     102,   242,   243,   244,   245,   246,   247,   248,   249,   250,
      -1,    -1,    -1,   126,   126,    -1,    -1,    -1,    -1,    -1,
      71,    -1,    -1,    -1,   126,     6,     7,     8,     9,    10,
      11,    12,    -1,    14,    15,    16,    17,    18,     7,     8,
       9,    10,    11,    12,    -1,    14,    15,    16,    17,    18,
      -1,   102,   103,   104,   105,   106,   107,   108,   109,   110,
     111,   112,   113,   114,   115,   116,   117,     9,    10,    11,
      12,    -1,    14,    15,    16,    17,    18
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   129,   130,     0,    36,    37,    38,    39,    40,    41,
      46,    47,    48,   131,   132,   133,   139,   140,   141,    21,
     134,   134,   134,   136,   141,    21,   142,   118,   118,   119,
     118,    49,   135,    15,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    31,    33,    34,    35,    42,    43,
      44,    45,    50,    60,    61,    63,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,   118,   120,
     125,   137,   143,   144,   145,   148,   149,   150,   151,   152,
     156,   161,   166,   170,   192,   193,   194,   197,   118,   123,
     122,    21,    21,   118,    21,   194,   197,   120,   123,   127,
     120,   120,    21,   197,   198,   194,   199,    21,   118,   194,
     197,   194,   140,    21,   120,   118,   194,   118,    21,    21,
      21,    21,    21,    21,    21,    21,    21,    21,    21,    21,
      21,    21,    21,    21,   194,   141,   146,   147,   148,   118,
     148,   118,   118,     5,     6,     7,     8,     9,    10,    11,
      12,    14,    15,    16,    17,    18,   118,     4,    24,    21,
     194,   195,   196,   194,    20,    20,   118,   122,   118,   122,
      33,   118,   145,     4,   145,    21,   122,    21,   118,   125,
     125,   125,   125,   125,   120,    37,    84,    85,    86,    87,
      88,    89,   187,   125,   125,   125,   125,   125,   125,   125,
     125,   125,   121,   118,   126,   147,   194,   194,   194,   194,
     194,   194,   194,   194,   194,   194,   194,   194,   194,   194,
     124,   123,   121,   122,   124,   122,   122,   197,   194,   194,
     194,    32,   120,   194,   122,   157,   162,   173,   175,   167,
      21,    20,   171,   172,   174,   176,   177,   178,   179,   180,
     181,   118,    24,   194,    20,   194,   118,   122,   145,   138,
     139,   118,   122,   194,   158,   163,   182,   182,   168,   121,
       4,   153,   182,   182,   182,   182,   182,   182,   182,   182,
     182,   124,   122,   122,   194,   121,   194,   121,   122,    51,
      52,    53,    54,    55,    56,    57,    58,    59,   126,   159,
      59,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,   126,   164,    21,    59,    61,    63,    66,   102,   126,
     183,   184,   126,    21,   126,   169,    11,    13,   123,   118,
     126,   126,   126,   126,   126,   126,   126,   126,   126,    20,
     194,   122,   145,   145,   118,   118,   194,    90,    91,    92,
      93,    94,   186,    20,    20,   187,    20,    20,    95,    96,
      97,    98,    99,   100,   101,   102,   160,   188,    44,    45,
      21,   118,    21,    20,    20,   112,   113,   114,   115,   116,
     117,   165,   191,   103,   104,   105,   106,   189,   107,   108,
     109,   110,   190,   111,    24,    24,    20,    71,   118,   118,
      20,    21,    24,    25,    44,    45,    71,   102,   111,   185,
     189,   190,   191,   118,    21,    24,   118,    21,    21,    15,
      24,    25,   124,   154,   155,   118,   118,   118,   118,   118,
     118,   118,   118,   118,   121,   122,   194,   121,   118,   118,
     118,   118,   118,   118,   118,   122,   118,   118,    12,    12,
     118,   118,   118,   122,   118,   118,    24,   118,   118,   118,
     118,   118,   118,   118,   118,   118,   118,   118,   118,   118,
     118,    24,    25,   122,   124,   194,   145,   118,   188,    24,
      24,   191,   118,   155,   121,   118,   118
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   128,   129,   130,   130,   130,   130,   131,   132,   133,
     134,   134,   135,   135,   136,   136,   137,   138,   138,   139,
     139,   140,   140,   140,   140,   140,   140,   141,   142,   142,
     142,   142,   142,   143,   144,   144,   145,   146,   146,   147,
     147,   148,   148,   148,   148,   148,   148,   148,   148,   148,
     148,   148,   148,   148,   148,   148,   148,   148,   148,   148,
     148,   148,   148,   148,   148,   148,   148,   149,   149,   150,
     150,   151,   151,   151,   151,   152,   153,   153,   153,   154,
     154,   155,   155,   155,   155,   157,   156,   158,   158,   159,
     159,   159,   159,   159,   159,   159,   159,   159,   159,   160,
     160,   162,   161,   163,   163,   164,   164,   164,   164,   164,
     164,   164,   164,   164,   164,   164,   165,   165,   167,   166,
     168,   168,   169,   169,   171,   170,   172,   170,   173,   170,
     174,   170,   175,   170,   176,   170,   177,   170,   178,   170,
     179,   170,   180,   170,   181,   170,   182,   182,   183,   183,
     183,   183,   183,   183,   184,   184,   184,   184,   184,   184,
     185,   185,   185,   185,   185,   185,   185,   186,   186,   186,
     186,   186,   187,   187,   187,   187,   187,   187,   187,   188,
     188,   188,   188,   188,   188,   188,   188,   189,   189,   189,
     189,   190,   190,   190,   190,   191,   191,   191,   191,   191,
     191,   192,   193,   194,   194,   194,   194,   194,   194,   194,
     194,   194,   194,   194,   194,   194,   194,   194,   194,   194,
     194,   194,   194,   194,   194,   195,   195,   196,   196,   197,
     197,   198,   198,   199,   199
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
       8,     7,     9,     5,     7,     6,     0,     4,     3,     1,
       3,     1,     1,     2,     2,     0,     7,     2,     0,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     5,     3,
       1,     0,     7,     2,     0,     3,     3,     3,     3,     3,
       4,     3,     3,     5,     3,     3,     3,     1,     0,     7,
       2,     0,     3,     3,     0,     7,     0,     7,     0,     7,
       0,     7,     0,     7,     0,     7,     0,     7,     0,     7,
       0,     7,     0,     7,     0,     7,     2,     0,     3,     3,
       3,     3,     3,     3,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     8,    10,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     2,     3,     4,     1,
       1,     1,     1,     1,     1,     1,     0,     3,     1,     1,
       4,     3,     1,     3,     1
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
#line 2023 "parser.tab.cc"
    break;

  case 3: /* MODULE_PREAMBLE_RULE: %empty  */
#line 257 "scanner_parser/parser.yy"
             { shorthand_ensure_module_preamble((yyloc)); }
#line 2029 "parser.tab.cc"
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
#line 2048 "parser.tab.cc"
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
#line 2067 "parser.tab.cc"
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
#line 2091 "parser.tab.cc"
    break;

  case 10: /* MODULE_PATH: IDENTIFIER  */
#line 316 "scanner_parser/parser.yy"
                 { current_module_path = string((yyvsp[0].string_val)); }
#line 2097 "parser.tab.cc"
    break;

  case 11: /* MODULE_PATH: MODULE_PATH '.' IDENTIFIER  */
#line 317 "scanner_parser/parser.yy"
                                 { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2103 "parser.tab.cc"
    break;

  case 12: /* IMPORT_ALIAS_OPT: %empty  */
#line 320 "scanner_parser/parser.yy"
             { current_import_alias.clear(); }
#line 2109 "parser.tab.cc"
    break;

  case 13: /* IMPORT_ALIAS_OPT: AS IDENTIFIER  */
#line 321 "scanner_parser/parser.yy"
                    { current_import_alias = string((yyvsp[0].string_val)); }
#line 2115 "parser.tab.cc"
    break;

  case 14: /* FUNCTION_LIST_RULE: FUNCTION_LIST_RULE FUNCTION_RULE ';'  */
#line 324 "scanner_parser/parser.yy"
                                           { (yyval.functions)=(yyvsp[-2].functions); (yyval.functions)->push_back((yyvsp[-1].function)); located((yyval.functions), (yyloc)); }
#line 2121 "parser.tab.cc"
    break;

  case 15: /* FUNCTION_LIST_RULE: %empty  */
#line 325 "scanner_parser/parser.yy"
             { (yyval.functions)=located(new AST_FUNCTION_LIST_RULE(), (yyloc)); }
#line 2127 "parser.tab.cc"
    break;

  case 16: /* FUNCTION_RULE: DEF ShortType IDENTIFIER '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 328 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE((yyvsp[-5].type),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2133 "parser.tab.cc"
    break;

  case 17: /* FUNCTION_PARAMETER_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE  */
#line 331 "scanner_parser/parser.yy"
                                      { (yyval.decl_block)=(yyvsp[0].decl_block); }
#line 2139 "parser.tab.cc"
    break;

  case 18: /* FUNCTION_PARAMETER_LIST_RULE: %empty  */
#line 332 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2145 "parser.tab.cc"
    break;

  case 19: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE DECLARATION_STATEMENT_RULE ';'  */
#line 335 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back((yyvsp[-1].decl_block)); located((yyval.decl_block), (yyloc)); }
#line 2151 "parser.tab.cc"
    break;

  case 20: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 336 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=(yyvsp[-1].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2157 "parser.tab.cc"
    break;

  case 21: /* ShortType: INT  */
#line 338 "scanner_parser/parser.yy"
               {(yyval.type)=ShortType::Int;}
#line 2163 "parser.tab.cc"
    break;

  case 22: /* ShortType: FLOAT  */
#line 338 "scanner_parser/parser.yy"
                                            {(yyval.type)=ShortType::Float;}
#line 2169 "parser.tab.cc"
    break;

  case 23: /* ShortType: DOUBLE  */
#line 338 "scanner_parser/parser.yy"
                                                                            {(yyval.type)=ShortType::Float;}
#line 2175 "parser.tab.cc"
    break;

  case 24: /* ShortType: STRING  */
#line 338 "scanner_parser/parser.yy"
                                                                                                            {(yyval.type)=ShortType::String;}
#line 2181 "parser.tab.cc"
    break;

  case 25: /* ShortType: VOID  */
#line 338 "scanner_parser/parser.yy"
                                                                                                                                           {(yyval.type)=ShortType::Void;}
#line 2187 "parser.tab.cc"
    break;

  case 26: /* ShortType: BOOL  */
#line 338 "scanner_parser/parser.yy"
                                                                                                                                                                        {(yyval.type)=ShortType::Boolean;}
#line 2193 "parser.tab.cc"
    break;

  case 27: /* DECLARATION_STATEMENT_RULE: ShortType DECLARATION_VARIABLE_LIST_RULE  */
#line 340 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setType((yyvsp[-1].type)); located((yyval.decl_block), (yyloc)); }
#line 2199 "parser.tab.cc"
    break;

  case 28: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER  */
#line 343 "scanner_parser/parser.yy"
                                                    { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2205 "parser.tab.cc"
    break;

  case 29: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER '[' INT_LITERAL ']'  */
#line 344 "scanner_parser/parser.yy"
                                                                        { (yyval.decl_block)=(yyvsp[-5].decl_block); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); located((yyval.decl_block), (yyloc)); }
#line 2211 "parser.tab.cc"
    break;

  case 30: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER  */
#line 345 "scanner_parser/parser.yy"
                 { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); }
#line 2217 "parser.tab.cc"
    break;

  case 31: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER '[' INT_LITERAL ']'  */
#line 346 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); }
#line 2223 "parser.tab.cc"
    break;

  case 32: /* DECLARATION_VARIABLE_LIST_RULE: %empty  */
#line 347 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2229 "parser.tab.cc"
    break;

  case 33: /* LOGIC_BLOCK: TOP_LEVEL_STATEMENT_LIST_RULE  */
#line 356 "scanner_parser/parser.yy"
                                           { (yyval.code_block)=located(new AST_LOGIC_BLOCK((yyvsp[0].block_statement)), (yyloc)); }
#line 2235 "parser.tab.cc"
    break;

  case 34: /* TOP_LEVEL_STATEMENT_LIST_RULE: TOP_LEVEL_STATEMENT_LIST_RULE EXECUTABLE_STATEMENT_RULE  */
#line 358 "scanner_parser/parser.yy"
                                                              { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2241 "parser.tab.cc"
    break;

  case 35: /* TOP_LEVEL_STATEMENT_LIST_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 359 "scanner_parser/parser.yy"
                                { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2247 "parser.tab.cc"
    break;

  case 36: /* STATEMENT_BLOCK_RULE: '{' STATEMENT_LIST_RULE '}'  */
#line 360 "scanner_parser/parser.yy"
                                                  { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->setLexicalScope(true); located((yyval.block_statement), (yyloc)); }
#line 2253 "parser.tab.cc"
    break;

  case 37: /* STATEMENT_LIST_RULE: STATEMENT_LIST_RULE STATEMENT_RULE  */
#line 362 "scanner_parser/parser.yy"
                                         { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2259 "parser.tab.cc"
    break;

  case 38: /* STATEMENT_LIST_RULE: STATEMENT_RULE  */
#line 363 "scanner_parser/parser.yy"
                     { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2265 "parser.tab.cc"
    break;

  case 39: /* STATEMENT_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 366 "scanner_parser/parser.yy"
                                { (yyval.statement)=(yyvsp[0].statement); }
#line 2271 "parser.tab.cc"
    break;

  case 40: /* STATEMENT_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 367 "scanner_parser/parser.yy"
                                     { (yyval.statement)=(yyvsp[-1].decl_block); located((yyval.statement), (yyloc)); }
#line 2277 "parser.tab.cc"
    break;

  case 41: /* EXECUTABLE_STATEMENT_RULE: MODEL_DECLARATION  */
#line 370 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].model_decl); }
#line 2283 "parser.tab.cc"
    break;

  case 42: /* EXECUTABLE_STATEMENT_RULE: TENSOR_DECLARATION  */
#line 371 "scanner_parser/parser.yy"
                         { (yyval.statement)=(yyvsp[0].tensor_decl); }
#line 2289 "parser.tab.cc"
    break;

  case 43: /* EXECUTABLE_STATEMENT_RULE: GREENAI_CONTRACT  */
#line 372 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].greenai_contract); }
#line 2295 "parser.tab.cc"
    break;

  case 44: /* EXECUTABLE_STATEMENT_RULE: GREENAI_MEASUREMENT  */
#line 373 "scanner_parser/parser.yy"
                          { (yyval.statement)=(yyvsp[0].greenai_measure); }
#line 2301 "parser.tab.cc"
    break;

  case 45: /* EXECUTABLE_STATEMENT_RULE: C3ECO_DECLARATION  */
#line 374 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].c3eco_decl); }
#line 2307 "parser.tab.cc"
    break;

  case 46: /* EXECUTABLE_STATEMENT_RULE: INFER_STATEMENT  */
#line 375 "scanner_parser/parser.yy"
                      { (yyval.statement)=(yyvsp[0].infer_statement); }
#line 2313 "parser.tab.cc"
    break;

  case 47: /* EXECUTABLE_STATEMENT_RULE: LOAD_TENSOR_STATEMENT  */
#line 376 "scanner_parser/parser.yy"
                            { (yyval.statement)=(yyvsp[0].load_tensor_statement); }
#line 2319 "parser.tab.cc"
    break;

  case 48: /* EXECUTABLE_STATEMENT_RULE: RETURN_STATEMENT  */
#line 377 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].return_statement); }
#line 2325 "parser.tab.cc"
    break;

  case 49: /* EXECUTABLE_STATEMENT_RULE: CONTINUE ';'  */
#line 378 "scanner_parser/parser.yy"
                   { (yyval.statement)=located(new AST_CONTINUE(), (yyloc)); }
#line 2331 "parser.tab.cc"
    break;

  case 50: /* EXECUTABLE_STATEMENT_RULE: EXPRESSION_RULE ';'  */
#line 379 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE((yyvsp[-1].expression)), (yyloc)); }
#line 2337 "parser.tab.cc"
    break;

  case 51: /* EXECUTABLE_STATEMENT_RULE: VARIABLE_RULE '=' EXPRESSION_RULE ';'  */
#line 380 "scanner_parser/parser.yy"
                                            { (yyval.statement)=located(new AST_ASSIGNMENT_RULE((yyvsp[-3].variable),(yyvsp[-1].expression)), (yyloc)); }
#line 2343 "parser.tab.cc"
    break;

  case 52: /* EXECUTABLE_STATEMENT_RULE: STATEMENT_BLOCK_RULE  */
#line 381 "scanner_parser/parser.yy"
                           { (yyval.statement)=(yyvsp[0].block_statement); }
#line 2349 "parser.tab.cc"
    break;

  case 53: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 382 "scanner_parser/parser.yy"
                                              { (yyval.statement)=located(new AST_IF_STATEMENT((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2355 "parser.tab.cc"
    break;

  case 54: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE ELSE STATEMENT_BLOCK_RULE  */
#line 383 "scanner_parser/parser.yy"
                                                                        { (yyval.statement)=located(new AST_IF_ELSE_STATEMENT((yyvsp[-3].expression),(yyvsp[-2].block_statement),(yyvsp[0].block_statement)), (yyloc)); }
#line 2361 "parser.tab.cc"
    break;

  case 55: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 384 "scanner_parser/parser.yy"
                                                                                      { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-5].variable),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2367 "parser.tab.cc"
    break;

  case 56: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 385 "scanner_parser/parser.yy"
                                                                                                          { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-7].variable),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2373 "parser.tab.cc"
    break;

  case 57: /* EXECUTABLE_STATEMENT_RULE: LOOP EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 386 "scanner_parser/parser.yy"
                                                { (yyval.statement)=located(new AST_WHILE_LOOP_STATEMENT_RULE((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2379 "parser.tab.cc"
    break;

  case 58: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER ';'  */
#line 387 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2385 "parser.tab.cc"
    break;

  case 59: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER IF EXPRESSION_RULE ';'  */
#line 388 "scanner_parser/parser.yy"
                                             { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2391 "parser.tab.cc"
    break;

  case 60: /* EXECUTABLE_STATEMENT_RULE: READ READ_VARIABLE_LIST_RULE ';'  */
#line 389 "scanner_parser/parser.yy"
                                       { (yyval.statement)=(yyvsp[-1].read_statement); located((yyval.statement), (yyloc)); }
#line 2397 "parser.tab.cc"
    break;

  case 61: /* EXECUTABLE_STATEMENT_RULE: BREAK ';'  */
#line 390 "scanner_parser/parser.yy"
                { (yyval.statement)=located(new AST_BREAK(), (yyloc)); }
#line 2403 "parser.tab.cc"
    break;

  case 62: /* EXECUTABLE_STATEMENT_RULE: PRINT PRINT_VARIABLE_LIST_RULE ';'  */
#line 391 "scanner_parser/parser.yy"
                                         { (yyval.statement)=(yyvsp[-1].print_statement); located((yyval.statement), (yyloc)); }
#line 2409 "parser.tab.cc"
    break;

  case 63: /* EXECUTABLE_STATEMENT_RULE: GREENAI_REPORT_RULE ';'  */
#line 392 "scanner_parser/parser.yy"
                              { (yyval.statement)=(yyvsp[-1].greenai_report); located((yyval.statement), (yyloc)); }
#line 2415 "parser.tab.cc"
    break;

  case 64: /* EXECUTABLE_STATEMENT_RULE: AI_INFER_RULE ';'  */
#line 393 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[-1].ai_infer); located((yyval.statement), (yyloc)); }
#line 2421 "parser.tab.cc"
    break;

  case 65: /* EXECUTABLE_STATEMENT_RULE: IDENTIFIER ':'  */
#line 394 "scanner_parser/parser.yy"
                     { (yyval.statement)=located(new AST_LABEL_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2427 "parser.tab.cc"
    break;

  case 66: /* EXECUTABLE_STATEMENT_RULE: ';'  */
#line 395 "scanner_parser/parser.yy"
          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE(located(new AST_LITERAL(1), (yyloc))), (yyloc)); }
#line 2433 "parser.tab.cc"
    break;

  case 67: /* RETURN_STATEMENT: RETURN EXPRESSION_RULE ';'  */
#line 398 "scanner_parser/parser.yy"
                                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT((yyvsp[-1].expression)), (yyloc)); }
#line 2439 "parser.tab.cc"
    break;

  case 68: /* RETURN_STATEMENT: RETURN ';'  */
#line 399 "scanner_parser/parser.yy"
                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT(), (yyloc)); }
#line 2445 "parser.tab.cc"
    break;

  case 69: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' ARROW IDENTIFIER ';'  */
#line 402 "scanner_parser/parser.yy"
                                                               { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2451 "parser.tab.cc"
    break;

  case 70: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' GREATER IDENTIFIER ';'  */
#line 403 "scanner_parser/parser.yy"
                                                                 { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2457 "parser.tab.cc"
    break;

  case 71: /* LOAD_TENSOR_STATEMENT: LOAD_TENSOR '(' IDENTIFIER ',' EXPRESSION_RULE ')' ';'  */
#line 406 "scanner_parser/parser.yy"
                                                             { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-4].string_val)),(yyvsp[-2].expression),nullptr), (yyloc)); }
#line 2463 "parser.tab.cc"
    break;

  case 72: /* LOAD_TENSOR_STATEMENT: LOAD_TENSOR '(' IDENTIFIER ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')' ';'  */
#line 407 "scanner_parser/parser.yy"
                                                                                 { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-6].string_val)),(yyvsp[-4].expression),(yyvsp[-2].expression)), (yyloc)); }
#line 2469 "parser.tab.cc"
    break;

  case 73: /* LOAD_TENSOR_STATEMENT: LOAD_TENSOR IDENTIFIER ',' EXPRESSION_RULE ';'  */
#line 408 "scanner_parser/parser.yy"
                                                     { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-3].string_val)),(yyvsp[-1].expression),nullptr), (yyloc)); }
#line 2475 "parser.tab.cc"
    break;

  case 74: /* LOAD_TENSOR_STATEMENT: LOAD_TENSOR IDENTIFIER ',' EXPRESSION_RULE ',' EXPRESSION_RULE ';'  */
#line 409 "scanner_parser/parser.yy"
                                                                         { (yyval.load_tensor_statement)=located(new AST_LOAD_TENSOR_STATEMENT(string((yyvsp[-5].string_val)),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc)); }
#line 2481 "parser.tab.cc"
    break;

  case 75: /* TENSOR_DECLARATION: TENSOR IDENTIFIER PRECISION_NAME STRING_LITERAL TENSOR_INITIALIZER ';'  */
#line 411 "scanner_parser/parser.yy"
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
#line 2506 "parser.tab.cc"
    break;

  case 76: /* TENSOR_INITIALIZER: %empty  */
#line 431 "scanner_parser/parser.yy"
                           { (yyval.tensor_values)=nullptr; }
#line 2512 "parser.tab.cc"
    break;

  case 77: /* TENSOR_INITIALIZER: '=' '[' TENSOR_VALUES ']'  */
#line 432 "scanner_parser/parser.yy"
                                { (yyval.tensor_values)=(yyvsp[-1].tensor_values); }
#line 2518 "parser.tab.cc"
    break;

  case 78: /* TENSOR_INITIALIZER: '=' '[' ']'  */
#line 433 "scanner_parser/parser.yy"
                  { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>()); }
#line 2524 "parser.tab.cc"
    break;

  case 79: /* TENSOR_VALUES: TENSOR_NUMBER  */
#line 434 "scanner_parser/parser.yy"
                             { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>{(yyvsp[0].float_val)}); }
#line 2530 "parser.tab.cc"
    break;

  case 80: /* TENSOR_VALUES: TENSOR_VALUES ',' TENSOR_NUMBER  */
#line 435 "scanner_parser/parser.yy"
                                      {
        if((yyvsp[-2].tensor_values)->size()>=65536) { yyerror("tensor initializer exceeds 65536 elements"); YYERROR; }
        (yyval.tensor_values)=(yyvsp[-2].tensor_values); (yyval.tensor_values)->push_back((yyvsp[0].float_val));
    }
#line 2539 "parser.tab.cc"
    break;

  case 81: /* TENSOR_NUMBER: INT_LITERAL  */
#line 439 "scanner_parser/parser.yy"
                           { (yyval.float_val)=(yyvsp[0].integer_token).tensor; }
#line 2545 "parser.tab.cc"
    break;

  case 82: /* TENSOR_NUMBER: FLOAT_LITERAL  */
#line 440 "scanner_parser/parser.yy"
                    { (yyval.float_val)=(yyvsp[0].float_val); }
#line 2551 "parser.tab.cc"
    break;

  case 83: /* TENSOR_NUMBER: '-' INT_LITERAL  */
#line 441 "scanner_parser/parser.yy"
                                   { (yyval.float_val)=-(yyvsp[0].integer_token).tensor; }
#line 2557 "parser.tab.cc"
    break;

  case 84: /* TENSOR_NUMBER: '-' FLOAT_LITERAL  */
#line 442 "scanner_parser/parser.yy"
                                     { (yyval.float_val)=-(yyvsp[0].float_val); }
#line 2563 "parser.tab.cc"
    break;

  case 85: /* $@1: %empty  */
#line 444 "scanner_parser/parser.yy"
                                        { current_model=ModelDeclarationData(); current_model.name=(yyvsp[-1].string_val); }
#line 2569 "parser.tab.cc"
    break;

  case 86: /* MODEL_DECLARATION: MODEL IDENTIFIER '{' $@1 MODEL_FIELD_LIST '}' ';'  */
#line 444 "scanner_parser/parser.yy"
                                                                                                                                  { (yyval.model_decl)=located(new AST_MODEL_DECLARATION(current_model), (yyloc)); }
#line 2575 "parser.tab.cc"
    break;

  case 89: /* MODEL_FIELD: FORMAT FORMAT_NAME ';'  */
#line 446 "scanner_parser/parser.yy"
                                    { current_model.format=(yyvsp[-1].string_val); }
#line 2581 "parser.tab.cc"
    break;

  case 90: /* MODEL_FIELD: PATH STRING_LITERAL ';'  */
#line 446 "scanner_parser/parser.yy"
                                                                                           { current_model.path=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2587 "parser.tab.cc"
    break;

  case 91: /* MODEL_FIELD: TASK STRING_LITERAL ';'  */
#line 446 "scanner_parser/parser.yy"
                                                                                                                                                                                      { current_model.task=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2593 "parser.tab.cc"
    break;

  case 92: /* MODEL_FIELD: PRECISION PRECISION_NAME ';'  */
#line 446 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                      { current_model.precision=(yyvsp[-1].string_val); }
#line 2599 "parser.tab.cc"
    break;

  case 93: /* MODEL_FIELD: INPUT_SHAPE STRING_LITERAL ';'  */
#line 446 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                       { current_model.input_shape=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2605 "parser.tab.cc"
    break;

  case 94: /* MODEL_FIELD: OUTPUT_SHAPE STRING_LITERAL ';'  */
#line 446 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                 { current_model.output_shape=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2611 "parser.tab.cc"
    break;

  case 96: /* MODEL_FIELD: COMPACT TRUE ';'  */
#line 446 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   { current_model.compact=true; }
#line 2617 "parser.tab.cc"
    break;

  case 97: /* MODEL_FIELD: COMPACT FALSE ';'  */
#line 446 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       { current_model.compact=false; }
#line 2623 "parser.tab.cc"
    break;

  case 98: /* MODEL_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 446 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { current_model.has_quality_guardrail=true; current_model.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2629 "parser.tab.cc"
    break;

  case 99: /* BACKEND_LIST: BACKEND_LIST ',' BACKEND_NAME  */
#line 447 "scanner_parser/parser.yy"
                                            { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2635 "parser.tab.cc"
    break;

  case 100: /* BACKEND_LIST: BACKEND_NAME  */
#line 447 "scanner_parser/parser.yy"
                                                                                                               { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2641 "parser.tab.cc"
    break;

  case 101: /* $@2: %empty  */
#line 449 "scanner_parser/parser.yy"
                                                    { current_contract=GreenAIContractData(); current_contract.name=(yyvsp[-1].string_val); }
#line 2647 "parser.tab.cc"
    break;

  case 102: /* GREENAI_CONTRACT: GREENAI_CONTRACT_T IDENTIFIER '{' $@2 CONTRACT_FIELD_LIST '}' ';'  */
#line 449 "scanner_parser/parser.yy"
                                                                                                                                                      { (yyval.greenai_contract)=located(new AST_GREENAI_CONTRACT(current_contract), (yyloc)); }
#line 2653 "parser.tab.cc"
    break;

  case 105: /* CONTRACT_FIELD: FUNCTIONAL_UNIT STRING_LITERAL ';'  */
#line 451 "scanner_parser/parser.yy"
                                                   { current_contract.functional_unit=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_functional_unit=true; }
#line 2659 "parser.tab.cc"
    break;

  case 106: /* CONTRACT_FIELD: SUCCESS_CRITERIA STRING_LITERAL ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                   { current_contract.success_criteria=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_success_criteria=true; }
#line 2665 "parser.tab.cc"
    break;

  case 107: /* CONTRACT_FIELD: BOUNDARY BOUNDARY_LIST ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                            { current_contract.has_boundary=true; }
#line 2671 "parser.tab.cc"
    break;

  case 108: /* CONTRACT_FIELD: MEASUREMENT_QUALITY MQ_NAME ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                      { current_contract.measurement_quality=(yyvsp[-1].string_val); current_contract.has_mq=true; }
#line 2677 "parser.tab.cc"
    break;

  case 109: /* CONTRACT_FIELD: DATA_QUALITY DQ_NAME ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.data_quality=(yyvsp[-1].string_val); current_contract.has_dq=true; }
#line 2683 "parser.tab.cc"
    break;

  case 110: /* CONTRACT_FIELD: CARBON_FACTOR LOCATION INT_LITERAL ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         { current_contract.carbon_factor_scope="location"; current_contract.carbon_factor=(yyvsp[-1].integer_token); current_contract.has_carbon_factor=true; }
#line 2689 "parser.tab.cc"
    break;

  case 111: /* CONTRACT_FIELD: ENERGY_BUDGET_J INT_LITERAL ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.energy_budget_j=(yyvsp[-1].integer_token); }
#line 2695 "parser.tab.cc"
    break;

  case 112: /* CONTRACT_FIELD: CARBON_BUDGET_GCO2E INT_LITERAL ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_contract.carbon_budget_gco2e=(yyvsp[-1].integer_token); }
#line 2701 "parser.tab.cc"
    break;

  case 113: /* CONTRACT_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { current_contract.has_quality_guardrail=true; current_contract.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2707 "parser.tab.cc"
    break;

  case 114: /* CONTRACT_FIELD: EVIDENCE_RETENTION STRING_LITERAL ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  { current_contract.evidence_retention=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2713 "parser.tab.cc"
    break;

  case 115: /* CONTRACT_FIELD: CLAIMS_MODE EVIDENCE_ONLY ';'  */
#line 451 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { current_contract.claims_mode="evidence_only"; }
#line 2719 "parser.tab.cc"
    break;

  case 116: /* BOUNDARY_LIST: BOUNDARY_LIST ',' BOUNDARY_NAME  */
#line 452 "scanner_parser/parser.yy"
                                               { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2725 "parser.tab.cc"
    break;

  case 117: /* BOUNDARY_LIST: BOUNDARY_NAME  */
#line 452 "scanner_parser/parser.yy"
                                                                                                            { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2731 "parser.tab.cc"
    break;

  case 118: /* $@3: %empty  */
#line 454 "scanner_parser/parser.yy"
                                                    { current_measure=GreenAIMeasurementData(); current_measure.workload=(yyvsp[-1].string_val); }
#line 2737 "parser.tab.cc"
    break;

  case 119: /* GREENAI_MEASUREMENT: GREENAI_MEASURE IDENTIFIER '{' $@3 MEASURE_FIELD_LIST '}' ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                                                                                          { (yyval.greenai_measure)=located(new AST_GREENAI_MEASUREMENT(current_measure), (yyloc)); }
#line 2743 "parser.tab.cc"
    break;

  case 122: /* MEASURE_FIELD: IDENTIFIER INT_LITERAL ';'  */
#line 456 "scanner_parser/parser.yy"
                                          { string n=(yyvsp[-2].string_val); if(n=="inferences") current_measure.inferences=(yyvsp[-1].integer_token); else if(n=="watts") current_measure.watts=(yyvsp[-1].integer_token); else if(n=="seconds") current_measure.seconds=(yyvsp[-1].integer_token); }
#line 2749 "parser.tab.cc"
    break;

  case 123: /* MEASURE_FIELD: IDENTIFIER IDENTIFIER ';'  */
#line 456 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                          { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 2755 "parser.tab.cc"
    break;

  case 124: /* $@4: %empty  */
#line 459 "scanner_parser/parser.yy"
                                           { shorthand_begin_c3eco(C3EcoDeclarationKind::CertificationProfile, (yyvsp[-1].string_val)); }
#line 2761 "parser.tab.cc"
    break;

  case 125: /* C3ECO_DECLARATION: CERTIFICATION_PROFILE IDENTIFIER '{' $@4 C3ECO_FIELD_LIST '}' ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2767 "parser.tab.cc"
    break;

  case 126: /* $@5: %empty  */
#line 460 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::Certification, (yyvsp[-1].string_val)); }
#line 2773 "parser.tab.cc"
    break;

  case 127: /* C3ECO_DECLARATION: CERTIFICATION IDENTIFIER '{' $@5 C3ECO_FIELD_LIST '}' ';'  */
#line 460 "scanner_parser/parser.yy"
                                                                                                                                { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2779 "parser.tab.cc"
    break;

  case 128: /* $@6: %empty  */
#line 461 "scanner_parser/parser.yy"
                                     { shorthand_begin_c3eco(C3EcoDeclarationKind::FunctionalUnit, (yyvsp[-1].string_val)); }
#line 2785 "parser.tab.cc"
    break;

  case 129: /* C3ECO_DECLARATION: FUNCTIONAL_UNIT IDENTIFIER '{' $@6 C3ECO_FIELD_LIST '}' ';'  */
#line 461 "scanner_parser/parser.yy"
                                                                                                                                   { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2791 "parser.tab.cc"
    break;

  case 130: /* $@7: %empty  */
#line 462 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Workload, (yyvsp[-1].string_val)); }
#line 2797 "parser.tab.cc"
    break;

  case 131: /* C3ECO_DECLARATION: WORKLOAD IDENTIFIER '{' $@7 C3ECO_FIELD_LIST '}' ';'  */
#line 462 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2803 "parser.tab.cc"
    break;

  case 132: /* $@8: %empty  */
#line 463 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Boundary, (yyvsp[-1].string_val)); }
#line 2809 "parser.tab.cc"
    break;

  case 133: /* C3ECO_DECLARATION: BOUNDARY IDENTIFIER '{' $@8 C3ECO_FIELD_LIST '}' ';'  */
#line 463 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2815 "parser.tab.cc"
    break;

  case 134: /* $@9: %empty  */
#line 464 "scanner_parser/parser.yy"
                                      { shorthand_begin_c3eco(C3EcoDeclarationKind::MeasurementPlan, (yyvsp[-1].string_val)); }
#line 2821 "parser.tab.cc"
    break;

  case 135: /* C3ECO_DECLARATION: MEASUREMENT_PLAN IDENTIFIER '{' $@9 C3ECO_FIELD_LIST '}' ';'  */
#line 464 "scanner_parser/parser.yy"
                                                                                                                                     { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2827 "parser.tab.cc"
    break;

  case 136: /* $@10: %empty  */
#line 465 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::AILifecycle, (yyvsp[-1].string_val)); }
#line 2833 "parser.tab.cc"
    break;

  case 137: /* C3ECO_DECLARATION: AI_LIFECYCLE IDENTIFIER '{' $@10 C3ECO_FIELD_LIST '}' ';'  */
#line 465 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2839 "parser.tab.cc"
    break;

  case 138: /* $@11: %empty  */
#line 466 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::RAGPipeline, (yyvsp[-1].string_val)); }
#line 2845 "parser.tab.cc"
    break;

  case 139: /* C3ECO_DECLARATION: RAG_PIPELINE IDENTIFIER '{' $@11 C3ECO_FIELD_LIST '}' ';'  */
#line 466 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2851 "parser.tab.cc"
    break;

  case 140: /* $@12: %empty  */
#line 467 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::TokenBudget, (yyvsp[-1].string_val)); }
#line 2857 "parser.tab.cc"
    break;

  case 141: /* C3ECO_DECLARATION: TOKEN_BUDGET IDENTIFIER '{' $@12 C3ECO_FIELD_LIST '}' ';'  */
#line 467 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2863 "parser.tab.cc"
    break;

  case 142: /* $@13: %empty  */
#line 468 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::ModelRouting, (yyvsp[-1].string_val)); }
#line 2869 "parser.tab.cc"
    break;

  case 143: /* C3ECO_DECLARATION: MODEL_ROUTING IDENTIFIER '{' $@13 C3ECO_FIELD_LIST '}' ';'  */
#line 468 "scanner_parser/parser.yy"
                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2875 "parser.tab.cc"
    break;

  case 144: /* $@14: %empty  */
#line 469 "scanner_parser/parser.yy"
                                { shorthand_begin_c3eco(C3EcoDeclarationKind::Guardrails, (yyvsp[-1].string_val)); }
#line 2881 "parser.tab.cc"
    break;

  case 145: /* C3ECO_DECLARATION: GUARDRAILS IDENTIFIER '{' $@14 C3ECO_FIELD_LIST '}' ';'  */
#line 469 "scanner_parser/parser.yy"
                                                                                                                          { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2887 "parser.tab.cc"
    break;

  case 148: /* C3ECO_FIELD: C3ECO_FIELD_NAME STRING_LITERAL ';'  */
#line 472 "scanner_parser/parser.yy"
                                          { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::String, shorthand_unquote((yyvsp[-1].string_val))); }
#line 2893 "parser.tab.cc"
    break;

  case 149: /* C3ECO_FIELD: C3ECO_FIELD_NAME C3ECO_IDENTIFIER_VALUE ';'  */
#line 473 "scanner_parser/parser.yy"
                                                  { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Identifier, (yyvsp[-1].string_val) == nullptr ? "" : std::string((yyvsp[-1].string_val))); }
#line 2899 "parser.tab.cc"
    break;

  case 150: /* C3ECO_FIELD: C3ECO_FIELD_NAME INT_LITERAL ';'  */
#line 474 "scanner_parser/parser.yy"
                                       { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Integer, std::to_string((yyvsp[-1].integer_token))); }
#line 2905 "parser.tab.cc"
    break;

  case 151: /* C3ECO_FIELD: C3ECO_FIELD_NAME FLOAT_LITERAL ';'  */
#line 475 "scanner_parser/parser.yy"
                                         { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Decimal, shorthand_decimal_text((yyvsp[-1].float_val))); }
#line 2911 "parser.tab.cc"
    break;

  case 152: /* C3ECO_FIELD: C3ECO_FIELD_NAME TRUE ';'  */
#line 476 "scanner_parser/parser.yy"
                                { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "true"); }
#line 2917 "parser.tab.cc"
    break;

  case 153: /* C3ECO_FIELD: C3ECO_FIELD_NAME FALSE ';'  */
#line 477 "scanner_parser/parser.yy"
                                 { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "false"); }
#line 2923 "parser.tab.cc"
    break;

  case 154: /* C3ECO_FIELD_NAME: IDENTIFIER  */
#line 479 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2929 "parser.tab.cc"
    break;

  case 155: /* C3ECO_FIELD_NAME: CARBON_FACTOR  */
#line 480 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"carbon_factor"; }
#line 2935 "parser.tab.cc"
    break;

  case 156: /* C3ECO_FIELD_NAME: FALLBACK  */
#line 481 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 2941 "parser.tab.cc"
    break;

  case 157: /* C3ECO_FIELD_NAME: QUALITY_GUARDRAIL  */
#line 482 "scanner_parser/parser.yy"
                        { (yyval.string_val)=(char*)"quality_guardrail"; }
#line 2947 "parser.tab.cc"
    break;

  case 158: /* C3ECO_FIELD_NAME: FUNCTIONAL_UNIT  */
#line 483 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(char*)"functional_unit"; }
#line 2953 "parser.tab.cc"
    break;

  case 159: /* C3ECO_FIELD_NAME: BOUNDARY  */
#line 484 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"boundary"; }
#line 2959 "parser.tab.cc"
    break;

  case 160: /* C3ECO_IDENTIFIER_VALUE: IDENTIFIER  */
#line 487 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2965 "parser.tab.cc"
    break;

  case 161: /* C3ECO_IDENTIFIER_VALUE: BOUNDARY_NAME  */
#line 488 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2971 "parser.tab.cc"
    break;

  case 162: /* C3ECO_IDENTIFIER_VALUE: MQ_NAME  */
#line 489 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2977 "parser.tab.cc"
    break;

  case 163: /* C3ECO_IDENTIFIER_VALUE: DQ_NAME  */
#line 490 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2983 "parser.tab.cc"
    break;

  case 164: /* C3ECO_IDENTIFIER_VALUE: LOCATION  */
#line 491 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"location"; }
#line 2989 "parser.tab.cc"
    break;

  case 165: /* C3ECO_IDENTIFIER_VALUE: EVIDENCE_ONLY  */
#line 492 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"evidence_only"; }
#line 2995 "parser.tab.cc"
    break;

  case 166: /* C3ECO_IDENTIFIER_VALUE: FALLBACK  */
#line 493 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3001 "parser.tab.cc"
    break;

  case 167: /* FORMAT_NAME: ONNX  */
#line 495 "scanner_parser/parser.yy"
                  {(yyval.string_val)=(char*)"onnx";}
#line 3007 "parser.tab.cc"
    break;

  case 168: /* FORMAT_NAME: ENGINE  */
#line 495 "scanner_parser/parser.yy"
                                               {(yyval.string_val)=(char*)"engine";}
#line 3013 "parser.tab.cc"
    break;

  case 169: /* FORMAT_NAME: TORCHSCRIPT  */
#line 495 "scanner_parser/parser.yy"
                                                                                   {(yyval.string_val)=(char*)"torchscript";}
#line 3019 "parser.tab.cc"
    break;

  case 170: /* FORMAT_NAME: OPENVINO_IR  */
#line 495 "scanner_parser/parser.yy"
                                                                                                                            {(yyval.string_val)=(char*)"openvino_ir";}
#line 3025 "parser.tab.cc"
    break;

  case 171: /* FORMAT_NAME: GGUF  */
#line 495 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"gguf";}
#line 3031 "parser.tab.cc"
    break;

  case 172: /* PRECISION_NAME: INT8  */
#line 496 "scanner_parser/parser.yy"
                     {(yyval.string_val)=(char*)"int8";}
#line 3037 "parser.tab.cc"
    break;

  case 173: /* PRECISION_NAME: INT4  */
#line 496 "scanner_parser/parser.yy"
                                                {(yyval.string_val)=(char*)"int4";}
#line 3043 "parser.tab.cc"
    break;

  case 174: /* PRECISION_NAME: FP16  */
#line 496 "scanner_parser/parser.yy"
                                                                           {(yyval.string_val)=(char*)"fp16";}
#line 3049 "parser.tab.cc"
    break;

  case 175: /* PRECISION_NAME: FP32  */
#line 496 "scanner_parser/parser.yy"
                                                                                                      {(yyval.string_val)=(char*)"fp32";}
#line 3055 "parser.tab.cc"
    break;

  case 176: /* PRECISION_NAME: BF16  */
#line 496 "scanner_parser/parser.yy"
                                                                                                                                 {(yyval.string_val)=(char*)"bf16";}
#line 3061 "parser.tab.cc"
    break;

  case 177: /* PRECISION_NAME: FP64  */
#line 496 "scanner_parser/parser.yy"
                                                                                                                                                            {(yyval.string_val)=(char*)"fp64";}
#line 3067 "parser.tab.cc"
    break;

  case 178: /* PRECISION_NAME: FLOAT  */
#line 496 "scanner_parser/parser.yy"
                                                                                                                                                                                        {(yyval.string_val)=(char*)"float";}
#line 3073 "parser.tab.cc"
    break;

  case 179: /* BACKEND_NAME: TENSORRT  */
#line 497 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"tensorrt";}
#line 3079 "parser.tab.cc"
    break;

  case 180: /* BACKEND_NAME: ONNXRUNTIME_TENSORRT  */
#line 497 "scanner_parser/parser.yy"
                                                                      {(yyval.string_val)=(char*)"onnxruntime_tensorrt";}
#line 3085 "parser.tab.cc"
    break;

  case 181: /* BACKEND_NAME: ONNXRUNTIME_CUDA  */
#line 497 "scanner_parser/parser.yy"
                                                                                                                             {(yyval.string_val)=(char*)"onnxruntime_cuda";}
#line 3091 "parser.tab.cc"
    break;

  case 182: /* BACKEND_NAME: ONNXRUNTIME_CPU  */
#line 497 "scanner_parser/parser.yy"
                                                                                                                                                                               {(yyval.string_val)=(char*)"onnxruntime_cpu";}
#line 3097 "parser.tab.cc"
    break;

  case 183: /* BACKEND_NAME: OPENVINO  */
#line 497 "scanner_parser/parser.yy"
                                                                                                                                                                                                                         {(yyval.string_val)=(char*)"openvino";}
#line 3103 "parser.tab.cc"
    break;

  case 184: /* BACKEND_NAME: LIBTORCH  */
#line 497 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                            {(yyval.string_val)=(char*)"libtorch";}
#line 3109 "parser.tab.cc"
    break;

  case 185: /* BACKEND_NAME: LLAMACPP  */
#line 497 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                               {(yyval.string_val)=(char*)"llamacpp";}
#line 3115 "parser.tab.cc"
    break;

  case 186: /* BACKEND_NAME: FALLBACK  */
#line 497 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                  {(yyval.string_val)=(char*)"fallback";}
#line 3121 "parser.tab.cc"
    break;

  case 187: /* MQ_NAME: MQ1  */
#line 498 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"MQ1";}
#line 3127 "parser.tab.cc"
    break;

  case 188: /* MQ_NAME: MQ2  */
#line 498 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"MQ2";}
#line 3133 "parser.tab.cc"
    break;

  case 189: /* MQ_NAME: MQ3  */
#line 498 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"MQ3";}
#line 3139 "parser.tab.cc"
    break;

  case 190: /* MQ_NAME: MQ4  */
#line 498 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"MQ4";}
#line 3145 "parser.tab.cc"
    break;

  case 191: /* DQ_NAME: DQ1  */
#line 499 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"DQ1";}
#line 3151 "parser.tab.cc"
    break;

  case 192: /* DQ_NAME: DQ2  */
#line 499 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"DQ2";}
#line 3157 "parser.tab.cc"
    break;

  case 193: /* DQ_NAME: DQ3  */
#line 499 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"DQ3";}
#line 3163 "parser.tab.cc"
    break;

  case 194: /* DQ_NAME: DQ4  */
#line 499 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"DQ4";}
#line 3169 "parser.tab.cc"
    break;

  case 195: /* BOUNDARY_NAME: COMPUTE  */
#line 500 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"compute";}
#line 3175 "parser.tab.cc"
    break;

  case 196: /* BOUNDARY_NAME: ACCELERATOR  */
#line 500 "scanner_parser/parser.yy"
                                                            {(yyval.string_val)=(char*)"accelerator";}
#line 3181 "parser.tab.cc"
    break;

  case 197: /* BOUNDARY_NAME: STORAGE  */
#line 500 "scanner_parser/parser.yy"
                                                                                                 {(yyval.string_val)=(char*)"storage";}
#line 3187 "parser.tab.cc"
    break;

  case 198: /* BOUNDARY_NAME: NETWORK  */
#line 500 "scanner_parser/parser.yy"
                                                                                                                                  {(yyval.string_val)=(char*)"network";}
#line 3193 "parser.tab.cc"
    break;

  case 199: /* BOUNDARY_NAME: CI_CD  */
#line 500 "scanner_parser/parser.yy"
                                                                                                                                                                 {(yyval.string_val)=(char*)"ci_cd";}
#line 3199 "parser.tab.cc"
    break;

  case 200: /* BOUNDARY_NAME: THIRDPARTY  */
#line 500 "scanner_parser/parser.yy"
                                                                                                                                                                                                   {(yyval.string_val)=(char*)"thirdparty";}
#line 3205 "parser.tab.cc"
    break;

  case 201: /* AI_INFER_RULE: AI_INFER_BUILTIN '(' STRING_LITERAL ',' STRING_LITERAL ',' STRING_LITERAL ')'  */
#line 502 "scanner_parser/parser.yy"
                                                                                             {
    if ((string((yyvsp[-7].string_val))!="ai_infer" && string((yyvsp[-7].string_val))!="aiinfer")) {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedAIInferBuiltin,
                                    "expected ai_infer builtin", (yyloc));
        YYERROR;
    }
    (yyval.ai_infer)=located(new AST_AI_INFER_RULE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),string((yyvsp[-1].string_val))), (yyloc));
}
#line 3218 "parser.tab.cc"
    break;

  case 202: /* GREENAI_REPORT_RULE: GREENAI_REPORT_BUILTIN '(' STRING_LITERAL ',' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')'  */
#line 511 "scanner_parser/parser.yy"
                                                                                                                               {
    if (string((yyvsp[-9].string_val))!="greenai") {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedGreenAIReportBuiltin,
                                    "expected greenai report builtin", (yyloc));
        YYERROR;
    }
    (yyval.greenai_report)=located(new AST_GREENAI_REPORT_RULE(string((yyvsp[-7].string_val)),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc));
}
#line 3231 "parser.tab.cc"
    break;

  case 203: /* EXPRESSION_RULE: EXPRESSION_RULE '+' EXPRESSION_RULE  */
#line 521 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"+"), (yyloc)); }
#line 3237 "parser.tab.cc"
    break;

  case 204: /* EXPRESSION_RULE: EXPRESSION_RULE '-' EXPRESSION_RULE  */
#line 522 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"-"), (yyloc)); }
#line 3243 "parser.tab.cc"
    break;

  case 205: /* EXPRESSION_RULE: EXPRESSION_RULE '*' EXPRESSION_RULE  */
#line 523 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"*"), (yyloc)); }
#line 3249 "parser.tab.cc"
    break;

  case 206: /* EXPRESSION_RULE: EXPRESSION_RULE '/' EXPRESSION_RULE  */
#line 524 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"/"), (yyloc)); }
#line 3255 "parser.tab.cc"
    break;

  case 207: /* EXPRESSION_RULE: EXPRESSION_RULE '%' EXPRESSION_RULE  */
#line 525 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"%"), (yyloc)); }
#line 3261 "parser.tab.cc"
    break;

  case 208: /* EXPRESSION_RULE: EXPRESSION_RULE LESS EXPRESSION_RULE  */
#line 526 "scanner_parser/parser.yy"
                                           { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<"), (yyloc)); }
#line 3267 "parser.tab.cc"
    break;

  case 209: /* EXPRESSION_RULE: EXPRESSION_RULE LESS_OR_EQUAL EXPRESSION_RULE  */
#line 527 "scanner_parser/parser.yy"
                                                    { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<="), (yyloc)); }
#line 3273 "parser.tab.cc"
    break;

  case 210: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER EXPRESSION_RULE  */
#line 528 "scanner_parser/parser.yy"
                                              { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">"), (yyloc)); }
#line 3279 "parser.tab.cc"
    break;

  case 211: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER_OR_EQUAL EXPRESSION_RULE  */
#line 529 "scanner_parser/parser.yy"
                                                       { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">="), (yyloc)); }
#line 3285 "parser.tab.cc"
    break;

  case 212: /* EXPRESSION_RULE: EXPRESSION_RULE EQUAL EXPRESSION_RULE  */
#line 530 "scanner_parser/parser.yy"
                                            { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"=="), (yyloc)); }
#line 3291 "parser.tab.cc"
    break;

  case 213: /* EXPRESSION_RULE: EXPRESSION_RULE NOT_EQUAL EXPRESSION_RULE  */
#line 531 "scanner_parser/parser.yy"
                                                { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"!="), (yyloc)); }
#line 3297 "parser.tab.cc"
    break;

  case 214: /* EXPRESSION_RULE: EXPRESSION_RULE OR EXPRESSION_RULE  */
#line 532 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"||"), (yyloc)); }
#line 3303 "parser.tab.cc"
    break;

  case 215: /* EXPRESSION_RULE: EXPRESSION_RULE AND EXPRESSION_RULE  */
#line 533 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"&&"), (yyloc)); }
#line 3309 "parser.tab.cc"
    break;

  case 216: /* EXPRESSION_RULE: '-' EXPRESSION_RULE  */
#line 534 "scanner_parser/parser.yy"
                                       { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[0].expression),"-"), (yyloc)); }
#line 3315 "parser.tab.cc"
    break;

  case 217: /* EXPRESSION_RULE: '(' EXPRESSION_RULE ')'  */
#line 535 "scanner_parser/parser.yy"
                              { (yyval.expression)=(yyvsp[-1].expression); located((yyval.expression), (yyloc)); }
#line 3321 "parser.tab.cc"
    break;

  case 218: /* EXPRESSION_RULE: IDENTIFIER '(' EXPRESSION_LIST_OPT ')'  */
#line 536 "scanner_parser/parser.yy"
                                             { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3327 "parser.tab.cc"
    break;

  case 219: /* EXPRESSION_RULE: VARIABLE_RULE  */
#line 537 "scanner_parser/parser.yy"
                    { (yyval.expression)=(yyvsp[0].variable); }
#line 3333 "parser.tab.cc"
    break;

  case 220: /* EXPRESSION_RULE: INT_LITERAL  */
#line 538 "scanner_parser/parser.yy"
                  { (yyval.expression)=located(new AST_LITERAL((yyvsp[0].integer_token)), (yyloc)); }
#line 3339 "parser.tab.cc"
    break;

  case 221: /* EXPRESSION_RULE: FLOAT_LITERAL  */
#line 539 "scanner_parser/parser.yy"
                    { (yyval.expression)=located(new AST_FLOAT_LITERAL((yyvsp[0].float_val)), (yyloc)); }
#line 3345 "parser.tab.cc"
    break;

  case 222: /* EXPRESSION_RULE: STRING_LITERAL  */
#line 540 "scanner_parser/parser.yy"
                     { (yyval.expression)=located(new AST_STRING_LITERAL(string((yyvsp[0].string_val))), (yyloc)); }
#line 3351 "parser.tab.cc"
    break;

  case 223: /* EXPRESSION_RULE: TRUE  */
#line 541 "scanner_parser/parser.yy"
           { (yyval.expression)=located(new AST_BOOL_LITERAL(true), (yyloc)); }
#line 3357 "parser.tab.cc"
    break;

  case 224: /* EXPRESSION_RULE: FALSE  */
#line 542 "scanner_parser/parser.yy"
            { (yyval.expression)=located(new AST_BOOL_LITERAL(false), (yyloc)); }
#line 3363 "parser.tab.cc"
    break;

  case 225: /* EXPRESSION_LIST_OPT: EXPRESSION_LIST_RULE  */
#line 545 "scanner_parser/parser.yy"
                           { (yyval.expression_list)=(yyvsp[0].expression_list); }
#line 3369 "parser.tab.cc"
    break;

  case 226: /* EXPRESSION_LIST_OPT: %empty  */
#line 546 "scanner_parser/parser.yy"
             { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); }
#line 3375 "parser.tab.cc"
    break;

  case 227: /* EXPRESSION_LIST_RULE: EXPRESSION_LIST_RULE ',' EXPRESSION_RULE  */
#line 549 "scanner_parser/parser.yy"
                                               { (yyval.expression_list)=(yyvsp[-2].expression_list); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3381 "parser.tab.cc"
    break;

  case 228: /* EXPRESSION_LIST_RULE: EXPRESSION_RULE  */
#line 550 "scanner_parser/parser.yy"
                      { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3387 "parser.tab.cc"
    break;

  case 229: /* VARIABLE_RULE: IDENTIFIER  */
#line 553 "scanner_parser/parser.yy"
                 { (yyval.variable)=located(new AST_SIMPLE_VARIABLE(string((yyvsp[0].string_val))), (yyloc)); }
#line 3393 "parser.tab.cc"
    break;

  case 230: /* VARIABLE_RULE: IDENTIFIER '[' EXPRESSION_RULE ']'  */
#line 554 "scanner_parser/parser.yy"
                                         { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 3399 "parser.tab.cc"
    break;

  case 231: /* READ_VARIABLE_LIST_RULE: READ_VARIABLE_LIST_RULE ',' VARIABLE_RULE  */
#line 557 "scanner_parser/parser.yy"
                                                { (yyval.read_statement)=(yyvsp[-2].read_statement); (yyval.read_statement)->push_back((yyvsp[0].variable)); located((yyval.read_statement), (yyloc)); }
#line 3405 "parser.tab.cc"
    break;

  case 232: /* READ_VARIABLE_LIST_RULE: VARIABLE_RULE  */
#line 558 "scanner_parser/parser.yy"
                    { (yyval.read_statement)=located(new AST_READ_RULE(), (yyloc)); (yyval.read_statement)->push_back((yyvsp[0].variable)); }
#line 3411 "parser.tab.cc"
    break;

  case 233: /* PRINT_VARIABLE_LIST_RULE: PRINT_VARIABLE_LIST_RULE ',' EXPRESSION_RULE  */
#line 561 "scanner_parser/parser.yy"
                                                   { (yyval.print_statement)=(yyvsp[-2].print_statement); (yyval.print_statement)->push_back((yyvsp[0].expression)); located((yyval.print_statement), (yyloc)); }
#line 3417 "parser.tab.cc"
    break;

  case 234: /* PRINT_VARIABLE_LIST_RULE: EXPRESSION_RULE  */
#line 562 "scanner_parser/parser.yy"
                      { (yyval.print_statement)=located(new AST_PRINT_RULE(), (yyloc)); (yyval.print_statement)->push_back((yyvsp[0].expression)); }
#line 3423 "parser.tab.cc"
    break;


#line 3427 "parser.tab.cc"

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

#line 564 "scanner_parser/parser.yy"


void yyerror(char const *s) {
    shorthand_parser_diagnostic(shorthand::diagnostics::ParserSyntaxError, s, yylloc);
}
