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
  YYSYMBOL_INT = 35,                       /* INT  */
  YYSYMBOL_FLOAT = 36,                     /* FLOAT  */
  YYSYMBOL_STRING = 37,                    /* STRING  */
  YYSYMBOL_VOID = 38,                      /* VOID  */
  YYSYMBOL_BOOL = 39,                      /* BOOL  */
  YYSYMBOL_DOUBLE = 40,                    /* DOUBLE  */
  YYSYMBOL_RETURN = 41,                    /* RETURN  */
  YYSYMBOL_CONTINUE = 42,                  /* CONTINUE  */
  YYSYMBOL_TRUE = 43,                      /* TRUE  */
  YYSYMBOL_FALSE = 44,                     /* FALSE  */
  YYSYMBOL_PACKAGE = 45,                   /* PACKAGE  */
  YYSYMBOL_MODULE = 46,                    /* MODULE  */
  YYSYMBOL_IMPORT = 47,                    /* IMPORT  */
  YYSYMBOL_AS = 48,                        /* AS  */
  YYSYMBOL_MODEL = 49,                     /* MODEL  */
  YYSYMBOL_FORMAT = 50,                    /* FORMAT  */
  YYSYMBOL_PATH = 51,                      /* PATH  */
  YYSYMBOL_TASK = 52,                      /* TASK  */
  YYSYMBOL_PRECISION = 53,                 /* PRECISION  */
  YYSYMBOL_INPUT_SHAPE = 54,               /* INPUT_SHAPE  */
  YYSYMBOL_OUTPUT_SHAPE = 55,              /* OUTPUT_SHAPE  */
  YYSYMBOL_BACKEND_PREFERENCE = 56,        /* BACKEND_PREFERENCE  */
  YYSYMBOL_COMPACT = 57,                   /* COMPACT  */
  YYSYMBOL_QUALITY_GUARDRAIL = 58,         /* QUALITY_GUARDRAIL  */
  YYSYMBOL_GREENAI_CONTRACT_T = 59,        /* GREENAI_CONTRACT_T  */
  YYSYMBOL_FUNCTIONAL_UNIT = 60,           /* FUNCTIONAL_UNIT  */
  YYSYMBOL_SUCCESS_CRITERIA = 61,          /* SUCCESS_CRITERIA  */
  YYSYMBOL_BOUNDARY = 62,                  /* BOUNDARY  */
  YYSYMBOL_MEASUREMENT_QUALITY = 63,       /* MEASUREMENT_QUALITY  */
  YYSYMBOL_DATA_QUALITY = 64,              /* DATA_QUALITY  */
  YYSYMBOL_CARBON_FACTOR = 65,             /* CARBON_FACTOR  */
  YYSYMBOL_ENERGY_BUDGET_J = 66,           /* ENERGY_BUDGET_J  */
  YYSYMBOL_CARBON_BUDGET_GCO2E = 67,       /* CARBON_BUDGET_GCO2E  */
  YYSYMBOL_EVIDENCE_RETENTION = 68,        /* EVIDENCE_RETENTION  */
  YYSYMBOL_CLAIMS_MODE = 69,               /* CLAIMS_MODE  */
  YYSYMBOL_EVIDENCE_ONLY = 70,             /* EVIDENCE_ONLY  */
  YYSYMBOL_GREENAI_MEASURE = 71,           /* GREENAI_MEASURE  */
  YYSYMBOL_INFER = 72,                     /* INFER  */
  YYSYMBOL_TENSOR = 73,                    /* TENSOR  */
  YYSYMBOL_CERTIFICATION_PROFILE = 74,     /* CERTIFICATION_PROFILE  */
  YYSYMBOL_CERTIFICATION = 75,             /* CERTIFICATION  */
  YYSYMBOL_WORKLOAD = 76,                  /* WORKLOAD  */
  YYSYMBOL_MEASUREMENT_PLAN = 77,          /* MEASUREMENT_PLAN  */
  YYSYMBOL_AI_LIFECYCLE = 78,              /* AI_LIFECYCLE  */
  YYSYMBOL_RAG_PIPELINE = 79,              /* RAG_PIPELINE  */
  YYSYMBOL_TOKEN_BUDGET = 80,              /* TOKEN_BUDGET  */
  YYSYMBOL_MODEL_ROUTING = 81,             /* MODEL_ROUTING  */
  YYSYMBOL_GUARDRAILS = 82,                /* GUARDRAILS  */
  YYSYMBOL_INT8 = 83,                      /* INT8  */
  YYSYMBOL_UINT8 = 84,                     /* UINT8  */
  YYSYMBOL_INT32 = 85,                     /* INT32  */
  YYSYMBOL_INT64 = 86,                     /* INT64  */
  YYSYMBOL_FP16 = 87,                      /* FP16  */
  YYSYMBOL_FP32 = 88,                      /* FP32  */
  YYSYMBOL_BF16 = 89,                      /* BF16  */
  YYSYMBOL_INT4 = 90,                      /* INT4  */
  YYSYMBOL_FP64 = 91,                      /* FP64  */
  YYSYMBOL_ONNX = 92,                      /* ONNX  */
  YYSYMBOL_ENGINE = 93,                    /* ENGINE  */
  YYSYMBOL_TORCHSCRIPT = 94,               /* TORCHSCRIPT  */
  YYSYMBOL_OPENVINO_IR = 95,               /* OPENVINO_IR  */
  YYSYMBOL_GGUF = 96,                      /* GGUF  */
  YYSYMBOL_TENSORRT = 97,                  /* TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_TENSORRT = 98,      /* ONNXRUNTIME_TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_CUDA = 99,          /* ONNXRUNTIME_CUDA  */
  YYSYMBOL_ONNXRUNTIME_CPU = 100,          /* ONNXRUNTIME_CPU  */
  YYSYMBOL_OPENVINO = 101,                 /* OPENVINO  */
  YYSYMBOL_LIBTORCH = 102,                 /* LIBTORCH  */
  YYSYMBOL_LLAMACPP = 103,                 /* LLAMACPP  */
  YYSYMBOL_FALLBACK = 104,                 /* FALLBACK  */
  YYSYMBOL_MQ1 = 105,                      /* MQ1  */
  YYSYMBOL_MQ2 = 106,                      /* MQ2  */
  YYSYMBOL_MQ3 = 107,                      /* MQ3  */
  YYSYMBOL_MQ4 = 108,                      /* MQ4  */
  YYSYMBOL_DQ1 = 109,                      /* DQ1  */
  YYSYMBOL_DQ2 = 110,                      /* DQ2  */
  YYSYMBOL_DQ3 = 111,                      /* DQ3  */
  YYSYMBOL_DQ4 = 112,                      /* DQ4  */
  YYSYMBOL_LOCATION = 113,                 /* LOCATION  */
  YYSYMBOL_CI_CD = 114,                    /* CI_CD  */
  YYSYMBOL_THIRDPARTY = 115,               /* THIRDPARTY  */
  YYSYMBOL_ACCELERATOR = 116,              /* ACCELERATOR  */
  YYSYMBOL_COMPUTE = 117,                  /* COMPUTE  */
  YYSYMBOL_STORAGE = 118,                  /* STORAGE  */
  YYSYMBOL_NETWORK = 119,                  /* NETWORK  */
  YYSYMBOL_120_ = 120,                     /* ';'  */
  YYSYMBOL_121_ = 121,                     /* '.'  */
  YYSYMBOL_122_ = 122,                     /* '('  */
  YYSYMBOL_123_ = 123,                     /* ')'  */
  YYSYMBOL_124_ = 124,                     /* ','  */
  YYSYMBOL_125_ = 125,                     /* '['  */
  YYSYMBOL_126_ = 126,                     /* ']'  */
  YYSYMBOL_127_ = 127,                     /* '{'  */
  YYSYMBOL_128_ = 128,                     /* '}'  */
  YYSYMBOL_129_ = 129,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 130,                 /* $accept  */
  YYSYMBOL_PROGRAMME_RULE = 131,           /* PROGRAMME_RULE  */
  YYSYMBOL_MODULE_PREAMBLE_RULE = 132,     /* MODULE_PREAMBLE_RULE  */
  YYSYMBOL_PACKAGE_DECLARATION = 133,      /* PACKAGE_DECLARATION  */
  YYSYMBOL_MODULE_DECLARATION = 134,       /* MODULE_DECLARATION  */
  YYSYMBOL_IMPORT_DECLARATION = 135,       /* IMPORT_DECLARATION  */
  YYSYMBOL_MODULE_PATH = 136,              /* MODULE_PATH  */
  YYSYMBOL_IMPORT_ALIAS_OPT = 137,         /* IMPORT_ALIAS_OPT  */
  YYSYMBOL_FUNCTION_LIST_RULE = 138,       /* FUNCTION_LIST_RULE  */
  YYSYMBOL_FUNCTION_RULE = 139,            /* FUNCTION_RULE  */
  YYSYMBOL_FUNCTION_PARAMETER_LIST_RULE = 140, /* FUNCTION_PARAMETER_LIST_RULE  */
  YYSYMBOL_DECLARATION_STATEMENT_LIST_RULE = 141, /* DECLARATION_STATEMENT_LIST_RULE  */
  YYSYMBOL_ShortType = 142,                /* ShortType  */
  YYSYMBOL_DECLARATION_STATEMENT_RULE = 143, /* DECLARATION_STATEMENT_RULE  */
  YYSYMBOL_DECLARATION_VARIABLE_LIST_RULE = 144, /* DECLARATION_VARIABLE_LIST_RULE  */
  YYSYMBOL_LOGIC_BLOCK = 145,              /* LOGIC_BLOCK  */
  YYSYMBOL_TOP_LEVEL_STATEMENT_LIST_RULE = 146, /* TOP_LEVEL_STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_BLOCK_RULE = 147,     /* STATEMENT_BLOCK_RULE  */
  YYSYMBOL_STATEMENT_LIST_RULE = 148,      /* STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_RULE = 149,           /* STATEMENT_RULE  */
  YYSYMBOL_EXECUTABLE_STATEMENT_RULE = 150, /* EXECUTABLE_STATEMENT_RULE  */
  YYSYMBOL_RETURN_STATEMENT = 151,         /* RETURN_STATEMENT  */
  YYSYMBOL_INFER_STATEMENT = 152,          /* INFER_STATEMENT  */
  YYSYMBOL_INFER_TENSOR_LIST = 153,        /* INFER_TENSOR_LIST  */
  YYSYMBOL_INFER_MULTI_TENSOR_LIST = 154,  /* INFER_MULTI_TENSOR_LIST  */
  YYSYMBOL_INFER_OUTPUT_LIST = 155,        /* INFER_OUTPUT_LIST  */
  YYSYMBOL_TENSOR_DECLARATION = 156,       /* TENSOR_DECLARATION  */
  YYSYMBOL_TENSOR_INITIALIZER = 157,       /* TENSOR_INITIALIZER  */
  YYSYMBOL_TENSOR_VALUES = 158,            /* TENSOR_VALUES  */
  YYSYMBOL_TENSOR_NUMBER = 159,            /* TENSOR_NUMBER  */
  YYSYMBOL_MODEL_DECLARATION = 160,        /* MODEL_DECLARATION  */
  YYSYMBOL_161_1 = 161,                    /* $@1  */
  YYSYMBOL_MODEL_FIELD_LIST = 162,         /* MODEL_FIELD_LIST  */
  YYSYMBOL_MODEL_FIELD = 163,              /* MODEL_FIELD  */
  YYSYMBOL_BACKEND_LIST = 164,             /* BACKEND_LIST  */
  YYSYMBOL_GREENAI_CONTRACT = 165,         /* GREENAI_CONTRACT  */
  YYSYMBOL_166_2 = 166,                    /* $@2  */
  YYSYMBOL_CONTRACT_FIELD_LIST = 167,      /* CONTRACT_FIELD_LIST  */
  YYSYMBOL_CONTRACT_FIELD = 168,           /* CONTRACT_FIELD  */
  YYSYMBOL_BOUNDARY_LIST = 169,            /* BOUNDARY_LIST  */
  YYSYMBOL_GREENAI_MEASUREMENT = 170,      /* GREENAI_MEASUREMENT  */
  YYSYMBOL_171_3 = 171,                    /* $@3  */
  YYSYMBOL_MEASURE_FIELD_LIST = 172,       /* MEASURE_FIELD_LIST  */
  YYSYMBOL_MEASURE_FIELD = 173,            /* MEASURE_FIELD  */
  YYSYMBOL_C3ECO_DECLARATION = 174,        /* C3ECO_DECLARATION  */
  YYSYMBOL_175_4 = 175,                    /* $@4  */
  YYSYMBOL_176_5 = 176,                    /* $@5  */
  YYSYMBOL_177_6 = 177,                    /* $@6  */
  YYSYMBOL_178_7 = 178,                    /* $@7  */
  YYSYMBOL_179_8 = 179,                    /* $@8  */
  YYSYMBOL_180_9 = 180,                    /* $@9  */
  YYSYMBOL_181_10 = 181,                   /* $@10  */
  YYSYMBOL_182_11 = 182,                   /* $@11  */
  YYSYMBOL_183_12 = 183,                   /* $@12  */
  YYSYMBOL_184_13 = 184,                   /* $@13  */
  YYSYMBOL_185_14 = 185,                   /* $@14  */
  YYSYMBOL_C3ECO_FIELD_LIST = 186,         /* C3ECO_FIELD_LIST  */
  YYSYMBOL_C3ECO_FIELD = 187,              /* C3ECO_FIELD  */
  YYSYMBOL_C3ECO_FIELD_NAME = 188,         /* C3ECO_FIELD_NAME  */
  YYSYMBOL_C3ECO_IDENTIFIER_VALUE = 189,   /* C3ECO_IDENTIFIER_VALUE  */
  YYSYMBOL_FORMAT_NAME = 190,              /* FORMAT_NAME  */
  YYSYMBOL_PRECISION_NAME = 191,           /* PRECISION_NAME  */
  YYSYMBOL_BACKEND_NAME = 192,             /* BACKEND_NAME  */
  YYSYMBOL_MQ_NAME = 193,                  /* MQ_NAME  */
  YYSYMBOL_DQ_NAME = 194,                  /* DQ_NAME  */
  YYSYMBOL_BOUNDARY_NAME = 195,            /* BOUNDARY_NAME  */
  YYSYMBOL_AI_INFER_RULE = 196,            /* AI_INFER_RULE  */
  YYSYMBOL_GREENAI_REPORT_RULE = 197,      /* GREENAI_REPORT_RULE  */
  YYSYMBOL_EXPRESSION_RULE = 198,          /* EXPRESSION_RULE  */
  YYSYMBOL_EXPRESSION_LIST_OPT = 199,      /* EXPRESSION_LIST_OPT  */
  YYSYMBOL_EXPRESSION_LIST_RULE = 200,     /* EXPRESSION_LIST_RULE  */
  YYSYMBOL_VARIABLE_RULE = 201,            /* VARIABLE_RULE  */
  YYSYMBOL_READ_VARIABLE_LIST_RULE = 202,  /* READ_VARIABLE_LIST_RULE  */
  YYSYMBOL_PRINT_VARIABLE_LIST_RULE = 203  /* PRINT_VARIABLE_LIST_RULE  */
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

#line 494 "parser.tab.cc"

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
#define YYLAST   893

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  130
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  74
/* YYNRULES -- Number of rules.  */
#define YYNRULES  245
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  501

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
       2,     2,     2,     2,     2,     2,     2,    18,     2,     2,
     122,   123,    16,    14,   124,    15,   121,    17,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   129,   120,
       2,     4,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   125,     2,   126,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   127,     2,   128,     2,     2,     2,     2,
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
     111,   112,   113,   114,   115,   116,   117,   118,   119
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
     403,   404,   405,   406,   408,   409,   411,   412,   414,   415,
     417,   437,   438,   439,   440,   441,   445,   446,   447,   448,
     449,   450,   452,   452,   453,   453,   454,   454,   454,   454,
     454,   454,   454,   454,   454,   454,   455,   455,   457,   457,
     458,   458,   459,   459,   459,   459,   459,   459,   459,   459,
     459,   459,   459,   460,   460,   462,   462,   463,   463,   464,
     464,   467,   467,   468,   468,   469,   469,   470,   470,   471,
     471,   472,   472,   473,   473,   474,   474,   475,   475,   476,
     476,   477,   477,   478,   478,   480,   481,   482,   483,   484,
     485,   487,   488,   489,   490,   491,   492,   495,   496,   497,
     498,   499,   500,   501,   503,   503,   503,   503,   503,   504,
     504,   504,   504,   504,   504,   504,   504,   504,   504,   504,
     505,   505,   505,   505,   505,   505,   505,   505,   506,   506,
     506,   506,   507,   507,   507,   507,   508,   508,   508,   508,
     508,   508,   510,   519,   529,   530,   531,   532,   533,   534,
     535,   536,   537,   538,   539,   540,   541,   542,   543,   544,
     545,   546,   547,   548,   549,   550,   553,   554,   557,   558,
     561,   562,   565,   566,   569,   570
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
  "PRINT", "GOTO", "BREAK", "WHILE", "LOOP", "ELSE", "IF", "DEF", "INT",
  "FLOAT", "STRING", "VOID", "BOOL", "DOUBLE", "RETURN", "CONTINUE",
  "TRUE", "FALSE", "PACKAGE", "MODULE", "IMPORT", "AS", "MODEL", "FORMAT",
  "PATH", "TASK", "PRECISION", "INPUT_SHAPE", "OUTPUT_SHAPE",
  "BACKEND_PREFERENCE", "COMPACT", "QUALITY_GUARDRAIL",
  "GREENAI_CONTRACT_T", "FUNCTIONAL_UNIT", "SUCCESS_CRITERIA", "BOUNDARY",
  "MEASUREMENT_QUALITY", "DATA_QUALITY", "CARBON_FACTOR",
  "ENERGY_BUDGET_J", "CARBON_BUDGET_GCO2E", "EVIDENCE_RETENTION",
  "CLAIMS_MODE", "EVIDENCE_ONLY", "GREENAI_MEASURE", "INFER", "TENSOR",
  "CERTIFICATION_PROFILE", "CERTIFICATION", "WORKLOAD", "MEASUREMENT_PLAN",
  "AI_LIFECYCLE", "RAG_PIPELINE", "TOKEN_BUDGET", "MODEL_ROUTING",
  "GUARDRAILS", "INT8", "UINT8", "INT32", "INT64", "FP16", "FP32", "BF16",
  "INT4", "FP64", "ONNX", "ENGINE", "TORCHSCRIPT", "OPENVINO_IR", "GGUF",
  "TENSORRT", "ONNXRUNTIME_TENSORRT", "ONNXRUNTIME_CUDA",
  "ONNXRUNTIME_CPU", "OPENVINO", "LIBTORCH", "LLAMACPP", "FALLBACK", "MQ1",
  "MQ2", "MQ3", "MQ4", "DQ1", "DQ2", "DQ3", "DQ4", "LOCATION", "CI_CD",
  "THIRDPARTY", "ACCELERATOR", "COMPUTE", "STORAGE", "NETWORK", "';'",
  "'.'", "'('", "')'", "','", "'['", "']'", "'{'", "'}'", "':'", "$accept",
  "PROGRAMME_RULE", "MODULE_PREAMBLE_RULE", "PACKAGE_DECLARATION",
  "MODULE_DECLARATION", "IMPORT_DECLARATION", "MODULE_PATH",
  "IMPORT_ALIAS_OPT", "FUNCTION_LIST_RULE", "FUNCTION_RULE",
  "FUNCTION_PARAMETER_LIST_RULE", "DECLARATION_STATEMENT_LIST_RULE",
  "ShortType", "DECLARATION_STATEMENT_RULE",
  "DECLARATION_VARIABLE_LIST_RULE", "LOGIC_BLOCK",
  "TOP_LEVEL_STATEMENT_LIST_RULE", "STATEMENT_BLOCK_RULE",
  "STATEMENT_LIST_RULE", "STATEMENT_RULE", "EXECUTABLE_STATEMENT_RULE",
  "RETURN_STATEMENT", "INFER_STATEMENT", "INFER_TENSOR_LIST",
  "INFER_MULTI_TENSOR_LIST", "INFER_OUTPUT_LIST", "TENSOR_DECLARATION",
  "TENSOR_INITIALIZER", "TENSOR_VALUES", "TENSOR_NUMBER",
  "MODEL_DECLARATION", "$@1", "MODEL_FIELD_LIST", "MODEL_FIELD",
  "BACKEND_LIST", "GREENAI_CONTRACT", "$@2", "CONTRACT_FIELD_LIST",
  "CONTRACT_FIELD", "BOUNDARY_LIST", "GREENAI_MEASUREMENT", "$@3",
  "MEASURE_FIELD_LIST", "MEASURE_FIELD", "C3ECO_DECLARATION", "$@4", "$@5",
  "$@6", "$@7", "$@8", "$@9", "$@10", "$@11", "$@12", "$@13", "$@14",
  "C3ECO_FIELD_LIST", "C3ECO_FIELD", "C3ECO_FIELD_NAME",
  "C3ECO_IDENTIFIER_VALUE", "FORMAT_NAME", "PRECISION_NAME",
  "BACKEND_NAME", "MQ_NAME", "DQ_NAME", "BOUNDARY_NAME", "AI_INFER_RULE",
  "GREENAI_REPORT_RULE", "EXPRESSION_RULE", "EXPRESSION_LIST_OPT",
  "EXPRESSION_LIST_RULE", "VARIABLE_RULE", "READ_VARIABLE_LIST_RULE",
  "PRINT_VARIABLE_LIST_RULE", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-314)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -314,    16,   646,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
     -14,   -14,   -14,  -314,  -314,  -314,   -18,    23,   -70,  -314,
     -92,     9,     7,   499,   -60,   -53,   -38,  -314,  -314,   103,
    -314,   116,    47,   326,  -314,   -68,    52,    62,  -314,  -314,
     169,   326,   179,   110,   326,   326,   -18,   324,   125,  -314,
    -314,   235,   249,   266,   311,   344,   351,   353,   355,   369,
     371,   387,   391,   393,   394,   395,   397,  -314,   326,   430,
     297,  -314,   568,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
    -314,  -314,   301,   303,   257,   420,  -314,   401,   405,  -314,
    -314,  -314,  -116,  -314,  -314,   326,   326,  -314,   407,   408,
     322,  -314,   -90,   817,    11,   -20,  -314,    59,   439,    59,
     428,  -314,   274,  -314,   333,   335,   337,   348,   349,   356,
     153,   354,   357,   358,   359,   364,   386,   388,   389,   390,
     217,   363,   360,  -314,  -314,  -314,  -314,  -314,  -314,   326,
     326,   326,   326,   326,   326,   326,   326,   326,   326,   326,
     326,   326,  -314,   326,   392,   352,   817,   406,   410,    73,
     411,   412,  -314,   169,  -314,   326,   326,  -314,  -314,   326,
     505,   409,  -314,  -314,  -314,  -314,  -314,  -314,   517,  -314,
    -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
     519,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
    -314,  -314,  -314,  -314,   831,   875,   129,   129,   163,   163,
     163,   163,   318,   318,  -314,  -314,  -314,   293,  -314,   520,
    -314,   326,  -314,   525,   326,  -314,   817,   309,    87,   419,
     -18,  -314,  -314,  -314,  -314,  -314,    33,   189,   543,  -314,
    -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,   423,
     817,   427,   154,  -314,   326,  -314,   431,   -18,   302,   716,
     593,   594,    -6,   174,   532,   350,   534,   435,   436,   602,
     603,   611,   612,   683,   684,   692,   693,   702,  -314,   542,
     326,    31,   419,   201,   544,   545,   153,   546,   547,   396,
     233,   548,   443,  -314,   561,   564,   565,    79,   112,   219,
     455,   562,   563,   578,   530,   482,  -314,  -314,  -314,  -314,
    -314,  -314,  -314,   483,  -314,   748,   484,   130,   485,  -314,
       3,     4,  -314,     5,     5,  -314,     8,  -314,   486,   487,
     488,   493,   496,   498,   500,   502,   509,   508,   198,   326,
    -314,  -314,  -314,  -314,  -314,  -314,  -314,   514,   515,   516,
     518,   537,   555,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
    -314,    28,  -314,   558,   559,   613,  -314,   625,   560,   567,
    -314,  -314,  -314,  -314,  -314,  -314,    29,  -314,  -314,  -314,
    -314,  -314,   569,  -314,  -314,  -314,  -314,   574,   642,   576,
     579,   580,   581,  -314,  -314,   582,  -314,   583,   588,   589,
     590,  -314,  -314,  -314,   591,  -314,  -314,  -314,  -314,   592,
     597,  -314,   598,   698,   600,   698,  -314,   698,   604,   605,
     313,  -314,  -314,  -314,  -314,  -314,   238,  -314,  -314,  -314,
    -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,   326,    59,
    -314,  -314,  -314,  -314,  -314,  -314,  -314,   396,  -314,  -314,
     703,   704,  -314,  -314,  -314,    79,  -314,  -314,   606,  -314,
    -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
    -314,  -314,  -314,   255,  -314,   283,   287,  -314,  -314,  -314,
    -314,   158,  -314,   243,  -314,  -314,   609,   614,  -314,  -314,
     615,   711,   616,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
    -314
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       3,     0,     0,     1,    21,    22,    24,    25,    26,    23,
       0,     0,     0,     4,     5,     6,    15,    32,     0,    10,
       0,     0,    12,     0,     0,    30,    27,    20,     7,     0,
       8,     0,     0,     0,   233,   240,     0,     0,   231,   232,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   234,
     235,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    65,     0,     0,
       0,     2,    33,    51,    35,    47,    46,    42,    41,    43,
      44,    45,     0,     0,     0,   230,    19,     0,     0,    11,
      13,     9,   240,   227,   230,   237,     0,    64,     0,     0,
     240,   243,     0,   245,     0,     0,    60,     0,   230,     0,
       0,    67,     0,    48,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    38,    39,    14,    34,    63,    62,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    49,     0,     0,    28,   239,     0,   236,     0,
       0,     0,    59,     0,    61,     0,     0,    57,    56,     0,
      52,     0,    66,    92,   108,   135,   139,   125,     0,   189,
     184,   179,   180,   182,   183,   185,   186,   187,   181,   188,
       0,   131,   133,   137,   141,   143,   145,   147,   149,   151,
     228,    40,    36,    37,   225,   226,   223,   224,   219,   220,
     221,   222,   214,   215,   216,   217,   218,     0,    31,     0,
     229,     0,   241,     0,     0,   242,   244,     0,     0,     0,
      18,    95,   111,   154,   154,   128,     0,     0,    81,   154,
     154,   154,   154,   154,   154,   154,   154,   154,    50,     0,
     238,     0,     0,    58,     0,    53,     0,    17,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    29,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    94,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   110,   161,   164,   165,
     166,   162,   163,     0,   153,     0,     0,     0,     0,   127,
       0,     0,    76,     0,     0,    77,     0,    80,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      54,    16,   174,   175,   176,   177,   178,     0,     0,     0,
       0,     0,     0,   190,   191,   192,   193,   194,   195,   196,
     197,     0,   107,     0,     0,     0,    93,     0,     0,     0,
     210,   211,   207,   206,   208,   209,     0,   124,   198,   199,
     200,   201,     0,   202,   203,   204,   205,     0,     0,     0,
       0,     0,     0,   109,   136,     0,   167,     0,     0,     0,
       0,   172,   173,   171,     0,   169,   170,   168,   140,     0,
       0,   126,     0,     0,     0,     0,    78,     0,     0,     0,
       0,    86,    87,    90,    91,    83,     0,    84,   132,   134,
     138,   142,   144,   146,   148,   150,   152,   212,     0,     0,
      96,    97,    98,    99,   100,   101,   102,     0,   103,   104,
       0,     0,   112,   113,   114,     0,   115,   116,     0,   118,
     119,   121,   122,   155,   157,   158,   159,   160,   156,   130,
     129,    71,    74,     0,    68,     0,     0,    73,    70,    88,
      89,     0,    82,     0,    55,   106,     0,     0,   123,   117,
       0,     0,     0,    79,    85,   213,   105,   120,    72,    75,
      69
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -314,  -314,  -314,  -314,  -314,  -314,   331,  -314,  -314,  -314,
    -314,   503,   691,   -11,  -314,  -314,  -314,  -106,  -314,   624,
     -19,  -314,  -314,   -44,  -314,   414,  -314,  -314,  -314,   278,
    -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
    -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,  -314,
    -314,  -314,  -314,  -314,  -314,  -314,   634,  -314,  -314,  -314,
    -314,   461,   314,   448,   450,  -313,  -314,  -314,   -33,  -314,
    -314,   -13,  -314,  -314
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    13,    14,    15,    20,    32,    23,    70,
     256,    16,    17,    18,    26,    71,    72,    73,   132,   133,
     134,    75,    76,   473,   237,   418,    77,   268,   426,   427,
      78,   231,   258,   293,   361,    79,   232,   259,   306,   376,
      80,   235,   262,   319,    81,   239,   240,   233,   241,   234,
     242,   243,   244,   245,   246,   247,   260,   314,   315,   404,
     347,   190,   362,   382,   387,   377,    82,    83,    84,   157,
     158,    94,   102,   104
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      93,   168,   407,   170,    74,    24,    95,    19,   103,    96,
      85,   107,   109,   166,   112,   317,     3,     4,     5,     6,
       7,     8,     9,   420,   412,   414,   416,   101,    28,    29,
     162,   108,   421,   422,   163,   130,   139,   140,   141,   142,
     143,   144,   145,   146,    25,   147,   148,   149,   150,   151,
      27,   423,   424,   136,    95,    31,    85,    96,   131,    85,
      86,    97,   156,   159,   139,   140,   141,   142,   143,   144,
     145,   146,    87,   147,   148,   149,   150,   151,   139,   140,
     141,   142,   143,   144,   145,   146,    88,   147,   148,   149,
     150,   151,   139,   140,   141,   142,   143,   144,   145,   146,
     167,   147,   148,   149,   150,   151,   204,   205,   206,   207,
     208,   209,   210,   211,   212,   213,   214,   215,   216,    85,
     217,   131,   318,   255,    89,   413,   415,   417,    29,    30,
      29,   164,   226,   227,   425,   165,   228,    90,   143,   144,
     145,   146,   488,   147,   148,   149,   150,   151,   446,   454,
     225,   409,   447,   455,   410,   339,   263,   264,    69,   139,
     140,   141,   142,   143,   144,   145,   146,    91,   147,   148,
     149,   150,   151,   420,    98,   340,   341,   147,   148,   149,
     150,   151,   421,   422,    99,   320,    69,   321,   250,   179,
     100,   252,   180,   370,   371,   372,   373,   374,   375,   222,
     105,   423,   424,   139,   140,   141,   142,   143,   144,   145,
     146,   254,   147,   148,   149,   150,   151,   378,   379,   380,
     381,   281,   139,   140,   141,   142,   143,   144,   145,   146,
     106,   147,   148,   149,   150,   151,   181,   182,   183,   184,
     185,   186,   187,   188,   189,   113,    24,   338,   139,   140,
     141,   142,   143,   144,   145,   146,   114,   147,   148,   149,
     150,   151,   139,   140,   141,   142,   143,   144,   145,   146,
     115,   147,   148,   149,   150,   151,   363,   364,   280,   139,
     140,   141,   142,   143,   144,   145,   146,   116,   147,   148,
     149,   150,   151,   342,   343,   344,   345,   346,   139,   140,
     141,   142,   143,   144,   145,   146,   439,   147,   148,   149,
     150,   151,   265,   266,   139,   140,   141,   142,   143,   144,
     145,   146,   438,   147,   148,   149,   150,   151,   383,   384,
     385,   386,   117,   484,   149,   150,   151,   479,   480,    33,
     200,    33,    21,    22,    34,    92,    34,    92,    38,    39,
      38,    39,   283,   284,   285,   286,   287,   288,   289,   290,
     291,   323,   481,   324,   482,   118,   495,    49,    50,    49,
      50,   475,   119,   476,   120,    33,   121,   152,   490,   491,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
     122,    44,   123,    45,   172,     4,     5,     6,     7,     8,
       9,    47,    48,    49,    50,   483,   492,   491,   124,    51,
     493,   491,   125,   248,   126,   127,   128,   135,   129,    52,
      53,   137,    54,   138,   153,   154,   155,   160,   161,   253,
     292,    55,    56,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,   169,   111,    33,    68,    96,    68,   171,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
     173,    44,   174,    45,   175,     4,     5,     6,     7,     8,
       9,    47,    48,    49,    50,   176,   177,   219,   178,    51,
      67,   191,    68,   201,   192,   193,   194,    69,   202,    52,
      53,   195,    54,   353,   354,   355,   356,   357,   358,   359,
     360,    55,    56,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,   196,    33,   197,   198,   199,   218,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,   220,
      44,   230,    45,    46,   221,   223,   224,   229,   236,   238,
      47,    48,    49,    50,   249,   251,    69,   267,    51,   278,
      67,   279,    68,   322,   282,   325,   327,    69,    52,    53,
     326,    54,   337,   366,   348,   349,   351,   352,   388,   365,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,   367,    33,   368,   369,   389,   390,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,   391,    44,
     392,    45,   393,   394,   408,   411,   428,   429,   430,    47,
      48,    49,    50,   431,   307,   307,   432,    51,   433,    67,
     434,    68,   435,   307,   307,   450,    69,    52,    53,   436,
      54,   437,   307,   307,   440,   441,   442,   451,   443,    55,
      56,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,   308,   308,   309,   309,   310,   310,   444,   311,   311,
     308,   308,   309,   309,   310,   310,   458,   311,   311,   308,
     308,   309,   309,   310,   310,   445,   311,   311,   448,   449,
     452,     4,     5,     6,     7,     8,     9,   453,    67,   456,
      68,    10,    11,    12,   457,    69,   459,   312,   312,   460,
     461,   462,   463,   464,   307,   307,   312,   312,   465,   466,
     467,   468,   469,   307,   307,   312,   312,   470,   471,   472,
     474,   313,   316,   307,   477,   478,   489,   486,   487,   496,
     328,   329,   499,   257,   497,   498,   500,   110,   419,   330,
     331,   308,   308,   309,   309,   310,   310,   350,   311,   311,
     308,   308,   309,   309,   310,   310,   203,   311,   311,   494,
     308,   485,   309,   405,   310,   406,     0,   311,   395,   396,
       0,     0,   397,   398,   294,     0,   295,   296,   297,   298,
     299,   300,   301,   302,   303,   304,     0,   312,   312,     0,
       0,   399,   400,     0,     0,     0,   312,   312,     0,     0,
       0,     0,     0,     0,     0,     0,   312,     0,     0,     0,
       0,   332,   333,     0,     0,     0,     0,     0,   401,     0,
     334,   335,   139,   140,   141,   142,   143,   144,   145,   146,
     336,   147,   148,   149,   150,   151,     0,   140,   141,   142,
     143,   144,   145,   146,   305,   147,   148,   149,   150,   151,
       0,     0,   402,   378,   379,   380,   381,   383,   384,   385,
     386,   403,   370,   371,   372,   373,   374,   375,   261,     0,
       0,     0,     0,   269,   270,   271,   272,   273,   274,   275,
     276,   277,   141,   142,   143,   144,   145,   146,     0,   147,
     148,   149,   150,   151
};

static const yytype_int16 yycheck[] =
{
      33,   107,   315,   109,    23,    16,   122,    21,    41,   125,
      23,    44,    45,    33,    47,    21,     0,    35,    36,    37,
      38,    39,    40,    15,    21,    21,    21,    40,   120,   121,
     120,    44,    24,    25,   124,    68,     5,     6,     7,     8,
       9,    10,    11,    12,    21,    14,    15,    16,    17,    18,
     120,    43,    44,    72,   122,    48,    69,   125,    69,    72,
     120,   129,    95,    96,     5,     6,     7,     8,     9,    10,
      11,    12,   125,    14,    15,    16,    17,    18,     5,     6,
       7,     8,     9,    10,    11,    12,   124,    14,    15,    16,
      17,    18,     5,     6,     7,     8,     9,    10,    11,    12,
     120,    14,    15,    16,    17,    18,   139,   140,   141,   142,
     143,   144,   145,   146,   147,   148,   149,   150,   151,   132,
     153,   132,   128,   229,    21,   122,   122,   122,   121,   120,
     121,   120,   165,   166,   126,   124,   169,    21,     9,    10,
      11,    12,   455,    14,    15,    16,    17,    18,   120,   120,
     163,    21,   124,   124,    24,   124,   123,   124,   127,     5,
       6,     7,     8,     9,    10,    11,    12,   120,    14,    15,
      16,    17,    18,    15,   122,   281,   282,    14,    15,    16,
      17,    18,    24,    25,   122,    11,   127,    13,   221,    36,
      21,   224,    39,   114,   115,   116,   117,   118,   119,   126,
      21,    43,    44,     5,     6,     7,     8,     9,    10,    11,
      12,   124,    14,    15,    16,    17,    18,   105,   106,   107,
     108,   254,     5,     6,     7,     8,     9,    10,    11,    12,
     120,    14,    15,    16,    17,    18,    83,    84,    85,    86,
      87,    88,    89,    90,    91,   120,   257,   280,     5,     6,
       7,     8,     9,    10,    11,    12,    21,    14,    15,    16,
      17,    18,     5,     6,     7,     8,     9,    10,    11,    12,
      21,    14,    15,    16,    17,    18,    43,    44,   124,     5,
       6,     7,     8,     9,    10,    11,    12,    21,    14,    15,
      16,    17,    18,    92,    93,    94,    95,    96,     5,     6,
       7,     8,     9,    10,    11,    12,   339,    14,    15,    16,
      17,    18,   123,   124,     5,     6,     7,     8,     9,    10,
      11,    12,   124,    14,    15,    16,    17,    18,   109,   110,
     111,   112,    21,   439,    16,    17,    18,    24,    25,    15,
     123,    15,    11,    12,    20,    21,    20,    21,    24,    25,
      24,    25,    50,    51,    52,    53,    54,    55,    56,    57,
      58,    11,   124,    13,   126,    21,   123,    43,    44,    43,
      44,   415,    21,   417,    21,    15,    21,   120,   123,   124,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      21,    31,    21,    33,   120,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,   438,   123,   124,    21,    49,
     123,   124,    21,   120,    21,    21,    21,   120,    21,    59,
      60,   120,    62,   120,     4,    24,    21,    20,    20,   120,
     128,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,     4,   120,    15,   122,   125,   122,    21,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
     127,    31,   127,    33,   127,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,   127,   127,   125,   122,    49,
     120,   127,   122,   120,   127,   127,   127,   127,   128,    59,
      60,   127,    62,    97,    98,    99,   100,   101,   102,   103,
     104,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,   127,    15,   127,   127,   127,   126,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,   123,
      31,   122,    33,    34,   124,   124,   124,    32,    21,    20,
      41,    42,    43,    44,    24,    20,   127,     4,    49,   126,
     120,   124,   122,    21,   123,    21,   120,   127,    59,    60,
     125,    62,    20,   120,    20,    20,    20,    20,   113,    21,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    21,    15,    20,    20,    24,    24,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    20,    31,
      70,    33,   120,   120,   120,   120,   120,   120,   120,    41,
      42,    43,    44,   120,    21,    21,   120,    49,   120,   120,
     120,   122,   120,    21,    21,    12,   127,    59,    60,   120,
      62,   123,    21,    21,   120,   120,   120,    12,   120,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    58,    58,    60,    60,    62,    62,   120,    65,    65,
      58,    58,    60,    60,    62,    62,    24,    65,    65,    58,
      58,    60,    60,    62,    62,   120,    65,    65,   120,   120,
     120,    35,    36,    37,    38,    39,    40,   120,   120,   120,
     122,    45,    46,    47,   120,   127,   120,   104,   104,   120,
     120,   120,   120,   120,    21,    21,   104,   104,   120,   120,
     120,   120,   120,    21,    21,   104,   104,   120,   120,    21,
     120,   128,   128,    21,   120,   120,   120,    24,    24,   120,
     128,   128,    21,   230,   120,   120,   120,    46,   324,   128,
     128,    58,    58,    60,    60,    62,    62,   286,    65,    65,
      58,    58,    60,    60,    62,    62,   132,    65,    65,   481,
      58,   447,    60,   315,    62,   315,    -1,    65,    20,    21,
      -1,    -1,    24,    25,    58,    -1,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    -1,   104,   104,    -1,
      -1,    43,    44,    -1,    -1,    -1,   104,   104,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   104,    -1,    -1,    -1,
      -1,   128,   128,    -1,    -1,    -1,    -1,    -1,    70,    -1,
     128,   128,     5,     6,     7,     8,     9,    10,    11,    12,
     128,    14,    15,    16,    17,    18,    -1,     6,     7,     8,
       9,    10,    11,    12,   128,    14,    15,    16,    17,    18,
      -1,    -1,   104,   105,   106,   107,   108,   109,   110,   111,
     112,   113,   114,   115,   116,   117,   118,   119,   234,    -1,
      -1,    -1,    -1,   239,   240,   241,   242,   243,   244,   245,
     246,   247,     7,     8,     9,    10,    11,    12,    -1,    14,
      15,    16,    17,    18
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   131,   132,     0,    35,    36,    37,    38,    39,    40,
      45,    46,    47,   133,   134,   135,   141,   142,   143,    21,
     136,   136,   136,   138,   143,    21,   144,   120,   120,   121,
     120,    48,   137,    15,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    31,    33,    34,    41,    42,    43,
      44,    49,    59,    60,    62,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,   120,   122,   127,
     139,   145,   146,   147,   150,   151,   152,   156,   160,   165,
     170,   174,   196,   197,   198,   201,   120,   125,   124,    21,
      21,   120,    21,   198,   201,   122,   125,   129,   122,   122,
      21,   201,   202,   198,   203,    21,   120,   198,   201,   198,
     142,   120,   198,   120,    21,    21,    21,    21,    21,    21,
      21,    21,    21,    21,    21,    21,    21,    21,    21,    21,
     198,   143,   148,   149,   150,   120,   150,   120,   120,     5,
       6,     7,     8,     9,    10,    11,    12,    14,    15,    16,
      17,    18,   120,     4,    24,    21,   198,   199,   200,   198,
      20,    20,   120,   124,   120,   124,    33,   120,   147,     4,
     147,    21,   120,   127,   127,   127,   127,   127,   122,    36,
      39,    83,    84,    85,    86,    87,    88,    89,    90,    91,
     191,   127,   127,   127,   127,   127,   127,   127,   127,   127,
     123,   120,   128,   149,   198,   198,   198,   198,   198,   198,
     198,   198,   198,   198,   198,   198,   198,   198,   126,   125,
     123,   124,   126,   124,   124,   201,   198,   198,   198,    32,
     122,   161,   166,   177,   179,   171,    21,   154,    20,   175,
     176,   178,   180,   181,   182,   183,   184,   185,   120,    24,
     198,    20,   198,   120,   124,   147,   140,   141,   162,   167,
     186,   186,   172,   123,   124,   123,   124,     4,   157,   186,
     186,   186,   186,   186,   186,   186,   186,   186,   126,   124,
     124,   198,   123,    50,    51,    52,    53,    54,    55,    56,
      57,    58,   128,   163,    58,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,   128,   168,    21,    58,    60,
      62,    65,   104,   128,   187,   188,   128,    21,   128,   173,
      11,    13,    21,    11,    13,    21,   125,   120,   128,   128,
     128,   128,   128,   128,   128,   128,   128,    20,   198,   124,
     147,   147,    92,    93,    94,    95,    96,   190,    20,    20,
     191,    20,    20,    97,    98,    99,   100,   101,   102,   103,
     104,   164,   192,    43,    44,    21,   120,    21,    20,    20,
     114,   115,   116,   117,   118,   119,   169,   195,   105,   106,
     107,   108,   193,   109,   110,   111,   112,   194,   113,    24,
      24,    20,    70,   120,   120,    20,    21,    24,    25,    43,
      44,    70,   104,   113,   189,   193,   194,   195,   120,    21,
      24,   120,    21,   122,    21,   122,    21,   122,   155,   155,
      15,    24,    25,    43,    44,   126,   158,   159,   120,   120,
     120,   120,   120,   120,   120,   120,   120,   123,   124,   198,
     120,   120,   120,   120,   120,   120,   120,   124,   120,   120,
      12,    12,   120,   120,   120,   124,   120,   120,    24,   120,
     120,   120,   120,   120,   120,   120,   120,   120,   120,   120,
     120,   120,    21,   153,   120,   153,   153,   120,   120,    24,
      25,   124,   126,   198,   147,   192,    24,    24,   195,   120,
     123,   124,   123,   123,   159,   123,   120,   120,   120,    21,
     120
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   130,   131,   132,   132,   132,   132,   133,   134,   135,
     136,   136,   137,   137,   138,   138,   139,   140,   140,   141,
     141,   142,   142,   142,   142,   142,   142,   143,   144,   144,
     144,   144,   144,   145,   146,   146,   147,   148,   148,   149,
     149,   150,   150,   150,   150,   150,   150,   150,   150,   150,
     150,   150,   150,   150,   150,   150,   150,   150,   150,   150,
     150,   150,   150,   150,   150,   150,   151,   151,   152,   152,
     152,   152,   152,   152,   153,   153,   154,   154,   155,   155,
     156,   157,   157,   157,   158,   158,   159,   159,   159,   159,
     159,   159,   161,   160,   162,   162,   163,   163,   163,   163,
     163,   163,   163,   163,   163,   163,   164,   164,   166,   165,
     167,   167,   168,   168,   168,   168,   168,   168,   168,   168,
     168,   168,   168,   169,   169,   171,   170,   172,   172,   173,
     173,   175,   174,   176,   174,   177,   174,   178,   174,   179,
     174,   180,   174,   181,   174,   182,   174,   183,   174,   184,
     174,   185,   174,   186,   186,   187,   187,   187,   187,   187,
     187,   188,   188,   188,   188,   188,   188,   189,   189,   189,
     189,   189,   189,   189,   190,   190,   190,   190,   190,   191,
     191,   191,   191,   191,   191,   191,   191,   191,   191,   191,
     192,   192,   192,   192,   192,   192,   192,   192,   193,   193,
     193,   193,   194,   194,   194,   194,   195,   195,   195,   195,
     195,   195,   196,   197,   198,   198,   198,   198,   198,   198,
     198,   198,   198,   198,   198,   198,   198,   198,   198,   198,
     198,   198,   198,   198,   198,   198,   199,   199,   200,   200,
     201,   201,   202,   202,   203,   203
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
       2,     3,     2,     2,     2,     1,     3,     2,     8,    10,
       8,     8,    10,     8,     1,     3,     3,     3,     1,     3,
       6,     0,     4,     3,     1,     3,     1,     1,     2,     2,
       1,     1,     0,     7,     2,     0,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     5,     3,     1,     0,     7,
       2,     0,     3,     3,     3,     3,     3,     4,     3,     3,
       5,     3,     3,     3,     1,     0,     7,     2,     0,     3,
       3,     0,     7,     0,     7,     0,     7,     0,     7,     0,
       7,     0,     7,     0,     7,     0,     7,     0,     7,     0,
       7,     0,     7,     2,     0,     3,     3,     3,     3,     3,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     8,    10,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     2,     3,     4,
       1,     1,     1,     1,     1,     1,     1,     0,     3,     1,
       1,     4,     3,     1,     3,     1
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
#line 2029 "parser.tab.cc"
    break;

  case 3: /* MODULE_PREAMBLE_RULE: %empty  */
#line 257 "scanner_parser/parser.yy"
             { shorthand_ensure_module_preamble((yyloc)); }
#line 2035 "parser.tab.cc"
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
#line 2054 "parser.tab.cc"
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
#line 2073 "parser.tab.cc"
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
#line 2097 "parser.tab.cc"
    break;

  case 10: /* MODULE_PATH: IDENTIFIER  */
#line 316 "scanner_parser/parser.yy"
                 { current_module_path = string((yyvsp[0].string_val)); }
#line 2103 "parser.tab.cc"
    break;

  case 11: /* MODULE_PATH: MODULE_PATH '.' IDENTIFIER  */
#line 317 "scanner_parser/parser.yy"
                                 { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2109 "parser.tab.cc"
    break;

  case 12: /* IMPORT_ALIAS_OPT: %empty  */
#line 320 "scanner_parser/parser.yy"
             { current_import_alias.clear(); }
#line 2115 "parser.tab.cc"
    break;

  case 13: /* IMPORT_ALIAS_OPT: AS IDENTIFIER  */
#line 321 "scanner_parser/parser.yy"
                    { current_import_alias = string((yyvsp[0].string_val)); }
#line 2121 "parser.tab.cc"
    break;

  case 14: /* FUNCTION_LIST_RULE: FUNCTION_LIST_RULE FUNCTION_RULE ';'  */
#line 324 "scanner_parser/parser.yy"
                                           { (yyval.functions)=(yyvsp[-2].functions); (yyval.functions)->push_back((yyvsp[-1].function)); located((yyval.functions), (yyloc)); }
#line 2127 "parser.tab.cc"
    break;

  case 15: /* FUNCTION_LIST_RULE: %empty  */
#line 325 "scanner_parser/parser.yy"
             { (yyval.functions)=located(new AST_FUNCTION_LIST_RULE(), (yyloc)); }
#line 2133 "parser.tab.cc"
    break;

  case 16: /* FUNCTION_RULE: DEF ShortType IDENTIFIER '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 328 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE((yyvsp[-5].type),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2139 "parser.tab.cc"
    break;

  case 17: /* FUNCTION_PARAMETER_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE  */
#line 331 "scanner_parser/parser.yy"
                                      { (yyval.decl_block)=(yyvsp[0].decl_block); }
#line 2145 "parser.tab.cc"
    break;

  case 18: /* FUNCTION_PARAMETER_LIST_RULE: %empty  */
#line 332 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2151 "parser.tab.cc"
    break;

  case 19: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE DECLARATION_STATEMENT_RULE ';'  */
#line 335 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back((yyvsp[-1].decl_block)); located((yyval.decl_block), (yyloc)); }
#line 2157 "parser.tab.cc"
    break;

  case 20: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 336 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=(yyvsp[-1].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2163 "parser.tab.cc"
    break;

  case 21: /* ShortType: INT  */
#line 338 "scanner_parser/parser.yy"
               {(yyval.type)=ShortType::Int;}
#line 2169 "parser.tab.cc"
    break;

  case 22: /* ShortType: FLOAT  */
#line 338 "scanner_parser/parser.yy"
                                            {(yyval.type)=ShortType::Float;}
#line 2175 "parser.tab.cc"
    break;

  case 23: /* ShortType: DOUBLE  */
#line 338 "scanner_parser/parser.yy"
                                                                            {(yyval.type)=ShortType::Float;}
#line 2181 "parser.tab.cc"
    break;

  case 24: /* ShortType: STRING  */
#line 338 "scanner_parser/parser.yy"
                                                                                                            {(yyval.type)=ShortType::String;}
#line 2187 "parser.tab.cc"
    break;

  case 25: /* ShortType: VOID  */
#line 338 "scanner_parser/parser.yy"
                                                                                                                                           {(yyval.type)=ShortType::Void;}
#line 2193 "parser.tab.cc"
    break;

  case 26: /* ShortType: BOOL  */
#line 338 "scanner_parser/parser.yy"
                                                                                                                                                                        {(yyval.type)=ShortType::Boolean;}
#line 2199 "parser.tab.cc"
    break;

  case 27: /* DECLARATION_STATEMENT_RULE: ShortType DECLARATION_VARIABLE_LIST_RULE  */
#line 340 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setType((yyvsp[-1].type)); located((yyval.decl_block), (yyloc)); }
#line 2205 "parser.tab.cc"
    break;

  case 28: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER  */
#line 343 "scanner_parser/parser.yy"
                                                    { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2211 "parser.tab.cc"
    break;

  case 29: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER '[' INT_LITERAL ']'  */
#line 344 "scanner_parser/parser.yy"
                                                                        { (yyval.decl_block)=(yyvsp[-5].decl_block); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); located((yyval.decl_block), (yyloc)); }
#line 2217 "parser.tab.cc"
    break;

  case 30: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER  */
#line 345 "scanner_parser/parser.yy"
                 { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); }
#line 2223 "parser.tab.cc"
    break;

  case 31: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER '[' INT_LITERAL ']'  */
#line 346 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); }
#line 2229 "parser.tab.cc"
    break;

  case 32: /* DECLARATION_VARIABLE_LIST_RULE: %empty  */
#line 347 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2235 "parser.tab.cc"
    break;

  case 33: /* LOGIC_BLOCK: TOP_LEVEL_STATEMENT_LIST_RULE  */
#line 356 "scanner_parser/parser.yy"
                                           { (yyval.code_block)=located(new AST_LOGIC_BLOCK((yyvsp[0].block_statement)), (yyloc)); }
#line 2241 "parser.tab.cc"
    break;

  case 34: /* TOP_LEVEL_STATEMENT_LIST_RULE: TOP_LEVEL_STATEMENT_LIST_RULE EXECUTABLE_STATEMENT_RULE  */
#line 358 "scanner_parser/parser.yy"
                                                              { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2247 "parser.tab.cc"
    break;

  case 35: /* TOP_LEVEL_STATEMENT_LIST_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 359 "scanner_parser/parser.yy"
                                { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2253 "parser.tab.cc"
    break;

  case 36: /* STATEMENT_BLOCK_RULE: '{' STATEMENT_LIST_RULE '}'  */
#line 360 "scanner_parser/parser.yy"
                                                  { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->setLexicalScope(true); located((yyval.block_statement), (yyloc)); }
#line 2259 "parser.tab.cc"
    break;

  case 37: /* STATEMENT_LIST_RULE: STATEMENT_LIST_RULE STATEMENT_RULE  */
#line 362 "scanner_parser/parser.yy"
                                         { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2265 "parser.tab.cc"
    break;

  case 38: /* STATEMENT_LIST_RULE: STATEMENT_RULE  */
#line 363 "scanner_parser/parser.yy"
                     { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2271 "parser.tab.cc"
    break;

  case 39: /* STATEMENT_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 366 "scanner_parser/parser.yy"
                                { (yyval.statement)=(yyvsp[0].statement); }
#line 2277 "parser.tab.cc"
    break;

  case 40: /* STATEMENT_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 367 "scanner_parser/parser.yy"
                                     { (yyval.statement)=(yyvsp[-1].decl_block); located((yyval.statement), (yyloc)); }
#line 2283 "parser.tab.cc"
    break;

  case 41: /* EXECUTABLE_STATEMENT_RULE: MODEL_DECLARATION  */
#line 370 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].model_decl); }
#line 2289 "parser.tab.cc"
    break;

  case 42: /* EXECUTABLE_STATEMENT_RULE: TENSOR_DECLARATION  */
#line 371 "scanner_parser/parser.yy"
                         { (yyval.statement)=(yyvsp[0].tensor_decl); }
#line 2295 "parser.tab.cc"
    break;

  case 43: /* EXECUTABLE_STATEMENT_RULE: GREENAI_CONTRACT  */
#line 372 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].greenai_contract); }
#line 2301 "parser.tab.cc"
    break;

  case 44: /* EXECUTABLE_STATEMENT_RULE: GREENAI_MEASUREMENT  */
#line 373 "scanner_parser/parser.yy"
                          { (yyval.statement)=(yyvsp[0].greenai_measure); }
#line 2307 "parser.tab.cc"
    break;

  case 45: /* EXECUTABLE_STATEMENT_RULE: C3ECO_DECLARATION  */
#line 374 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].c3eco_decl); }
#line 2313 "parser.tab.cc"
    break;

  case 46: /* EXECUTABLE_STATEMENT_RULE: INFER_STATEMENT  */
#line 375 "scanner_parser/parser.yy"
                      { (yyval.statement)=(yyvsp[0].infer_statement); }
#line 2319 "parser.tab.cc"
    break;

  case 47: /* EXECUTABLE_STATEMENT_RULE: RETURN_STATEMENT  */
#line 376 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].return_statement); }
#line 2325 "parser.tab.cc"
    break;

  case 48: /* EXECUTABLE_STATEMENT_RULE: CONTINUE ';'  */
#line 377 "scanner_parser/parser.yy"
                   { (yyval.statement)=located(new AST_CONTINUE(), (yyloc)); }
#line 2331 "parser.tab.cc"
    break;

  case 49: /* EXECUTABLE_STATEMENT_RULE: EXPRESSION_RULE ';'  */
#line 378 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE((yyvsp[-1].expression)), (yyloc)); }
#line 2337 "parser.tab.cc"
    break;

  case 50: /* EXECUTABLE_STATEMENT_RULE: VARIABLE_RULE '=' EXPRESSION_RULE ';'  */
#line 379 "scanner_parser/parser.yy"
                                            { (yyval.statement)=located(new AST_ASSIGNMENT_RULE((yyvsp[-3].variable),(yyvsp[-1].expression)), (yyloc)); }
#line 2343 "parser.tab.cc"
    break;

  case 51: /* EXECUTABLE_STATEMENT_RULE: STATEMENT_BLOCK_RULE  */
#line 380 "scanner_parser/parser.yy"
                           { (yyval.statement)=(yyvsp[0].block_statement); }
#line 2349 "parser.tab.cc"
    break;

  case 52: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 381 "scanner_parser/parser.yy"
                                              { (yyval.statement)=located(new AST_IF_STATEMENT((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2355 "parser.tab.cc"
    break;

  case 53: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE ELSE STATEMENT_BLOCK_RULE  */
#line 382 "scanner_parser/parser.yy"
                                                                        { (yyval.statement)=located(new AST_IF_ELSE_STATEMENT((yyvsp[-3].expression),(yyvsp[-2].block_statement),(yyvsp[0].block_statement)), (yyloc)); }
#line 2361 "parser.tab.cc"
    break;

  case 54: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 383 "scanner_parser/parser.yy"
                                                                                      { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-5].variable),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2367 "parser.tab.cc"
    break;

  case 55: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 384 "scanner_parser/parser.yy"
                                                                                                          { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-7].variable),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2373 "parser.tab.cc"
    break;

  case 56: /* EXECUTABLE_STATEMENT_RULE: LOOP EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 385 "scanner_parser/parser.yy"
                                                { (yyval.statement)=located(new AST_WHILE_LOOP_STATEMENT_RULE((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2379 "parser.tab.cc"
    break;

  case 57: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER ';'  */
#line 386 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2385 "parser.tab.cc"
    break;

  case 58: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER IF EXPRESSION_RULE ';'  */
#line 387 "scanner_parser/parser.yy"
                                             { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2391 "parser.tab.cc"
    break;

  case 59: /* EXECUTABLE_STATEMENT_RULE: READ READ_VARIABLE_LIST_RULE ';'  */
#line 388 "scanner_parser/parser.yy"
                                       { (yyval.statement)=(yyvsp[-1].read_statement); located((yyval.statement), (yyloc)); }
#line 2397 "parser.tab.cc"
    break;

  case 60: /* EXECUTABLE_STATEMENT_RULE: BREAK ';'  */
#line 389 "scanner_parser/parser.yy"
                { (yyval.statement)=located(new AST_BREAK(), (yyloc)); }
#line 2403 "parser.tab.cc"
    break;

  case 61: /* EXECUTABLE_STATEMENT_RULE: PRINT PRINT_VARIABLE_LIST_RULE ';'  */
#line 390 "scanner_parser/parser.yy"
                                         { (yyval.statement)=(yyvsp[-1].print_statement); located((yyval.statement), (yyloc)); }
#line 2409 "parser.tab.cc"
    break;

  case 62: /* EXECUTABLE_STATEMENT_RULE: GREENAI_REPORT_RULE ';'  */
#line 391 "scanner_parser/parser.yy"
                              { (yyval.statement)=(yyvsp[-1].greenai_report); located((yyval.statement), (yyloc)); }
#line 2415 "parser.tab.cc"
    break;

  case 63: /* EXECUTABLE_STATEMENT_RULE: AI_INFER_RULE ';'  */
#line 392 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[-1].ai_infer); located((yyval.statement), (yyloc)); }
#line 2421 "parser.tab.cc"
    break;

  case 64: /* EXECUTABLE_STATEMENT_RULE: IDENTIFIER ':'  */
#line 393 "scanner_parser/parser.yy"
                     { (yyval.statement)=located(new AST_LABEL_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2427 "parser.tab.cc"
    break;

  case 65: /* EXECUTABLE_STATEMENT_RULE: ';'  */
#line 394 "scanner_parser/parser.yy"
          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE(located(new AST_LITERAL(1), (yyloc))), (yyloc)); }
#line 2433 "parser.tab.cc"
    break;

  case 66: /* RETURN_STATEMENT: RETURN EXPRESSION_RULE ';'  */
#line 397 "scanner_parser/parser.yy"
                                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT((yyvsp[-1].expression)), (yyloc)); }
#line 2439 "parser.tab.cc"
    break;

  case 67: /* RETURN_STATEMENT: RETURN ';'  */
#line 398 "scanner_parser/parser.yy"
                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT(), (yyloc)); }
#line 2445 "parser.tab.cc"
    break;

  case 68: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' ARROW IDENTIFIER ';'  */
#line 401 "scanner_parser/parser.yy"
                                                               { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2451 "parser.tab.cc"
    break;

  case 69: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' ARROW '(' INFER_TENSOR_LIST ')' ';'  */
#line 402 "scanner_parser/parser.yy"
                                                                              { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},*(yyvsp[-2].identifier_list)), (yyloc)); }
#line 2457 "parser.tab.cc"
    break;

  case 70: /* INFER_STATEMENT: INFER IDENTIFIER '(' INFER_MULTI_TENSOR_LIST ')' ARROW INFER_OUTPUT_LIST ';'  */
#line 403 "scanner_parser/parser.yy"
                                                                                   { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),*(yyvsp[-4].identifier_list),*(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2463 "parser.tab.cc"
    break;

  case 71: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' GREATER IDENTIFIER ';'  */
#line 404 "scanner_parser/parser.yy"
                                                                 { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2469 "parser.tab.cc"
    break;

  case 72: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' GREATER '(' INFER_TENSOR_LIST ')' ';'  */
#line 405 "scanner_parser/parser.yy"
                                                                                { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-8].string_val)),std::vector<std::string>{string((yyvsp[-6].string_val))},*(yyvsp[-2].identifier_list)), (yyloc)); }
#line 2475 "parser.tab.cc"
    break;

  case 73: /* INFER_STATEMENT: INFER IDENTIFIER '(' INFER_MULTI_TENSOR_LIST ')' GREATER INFER_OUTPUT_LIST ';'  */
#line 406 "scanner_parser/parser.yy"
                                                                                     { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),*(yyvsp[-4].identifier_list),*(yyvsp[-1].identifier_list)), (yyloc)); }
#line 2481 "parser.tab.cc"
    break;

  case 74: /* INFER_TENSOR_LIST: IDENTIFIER  */
#line 408 "scanner_parser/parser.yy"
                 { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[0].string_val))}); }
#line 2487 "parser.tab.cc"
    break;

  case 75: /* INFER_TENSOR_LIST: INFER_TENSOR_LIST ',' IDENTIFIER  */
#line 409 "scanner_parser/parser.yy"
                                       { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 2493 "parser.tab.cc"
    break;

  case 76: /* INFER_MULTI_TENSOR_LIST: IDENTIFIER ',' IDENTIFIER  */
#line 411 "scanner_parser/parser.yy"
                                { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[-2].string_val)),string((yyvsp[0].string_val))}); }
#line 2499 "parser.tab.cc"
    break;

  case 77: /* INFER_MULTI_TENSOR_LIST: INFER_MULTI_TENSOR_LIST ',' IDENTIFIER  */
#line 412 "scanner_parser/parser.yy"
                                             { (yyval.identifier_list)=(yyvsp[-2].identifier_list); (yyval.identifier_list)->push_back(string((yyvsp[0].string_val))); }
#line 2505 "parser.tab.cc"
    break;

  case 78: /* INFER_OUTPUT_LIST: IDENTIFIER  */
#line 414 "scanner_parser/parser.yy"
                 { (yyval.identifier_list)=shorthand_parser_allocation_registry().track(new std::vector<std::string>{string((yyvsp[0].string_val))}); }
#line 2511 "parser.tab.cc"
    break;

  case 79: /* INFER_OUTPUT_LIST: '(' INFER_TENSOR_LIST ')'  */
#line 415 "scanner_parser/parser.yy"
                                { (yyval.identifier_list)=(yyvsp[-1].identifier_list); }
#line 2517 "parser.tab.cc"
    break;

  case 80: /* TENSOR_DECLARATION: TENSOR IDENTIFIER PRECISION_NAME STRING_LITERAL TENSOR_INITIALIZER ';'  */
#line 417 "scanner_parser/parser.yy"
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
#line 2542 "parser.tab.cc"
    break;

  case 81: /* TENSOR_INITIALIZER: %empty  */
#line 437 "scanner_parser/parser.yy"
                           { (yyval.tensor_values)=nullptr; }
#line 2548 "parser.tab.cc"
    break;

  case 82: /* TENSOR_INITIALIZER: '=' '[' TENSOR_VALUES ']'  */
#line 438 "scanner_parser/parser.yy"
                                { (yyval.tensor_values)=(yyvsp[-1].tensor_values); }
#line 2554 "parser.tab.cc"
    break;

  case 83: /* TENSOR_INITIALIZER: '=' '[' ']'  */
#line 439 "scanner_parser/parser.yy"
                  { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>()); }
#line 2560 "parser.tab.cc"
    break;

  case 84: /* TENSOR_VALUES: TENSOR_NUMBER  */
#line 440 "scanner_parser/parser.yy"
                             { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>{(yyvsp[0].float_val)}); }
#line 2566 "parser.tab.cc"
    break;

  case 85: /* TENSOR_VALUES: TENSOR_VALUES ',' TENSOR_NUMBER  */
#line 441 "scanner_parser/parser.yy"
                                      {
        if((yyvsp[-2].tensor_values)->size()>=65536) { yyerror("tensor initializer exceeds 65536 elements"); YYERROR; }
        (yyval.tensor_values)=(yyvsp[-2].tensor_values); (yyval.tensor_values)->push_back((yyvsp[0].float_val));
    }
#line 2575 "parser.tab.cc"
    break;

  case 86: /* TENSOR_NUMBER: INT_LITERAL  */
#line 445 "scanner_parser/parser.yy"
                           { (yyval.float_val)=(yyvsp[0].integer_token).tensor; }
#line 2581 "parser.tab.cc"
    break;

  case 87: /* TENSOR_NUMBER: FLOAT_LITERAL  */
#line 446 "scanner_parser/parser.yy"
                    { (yyval.float_val)=(yyvsp[0].float_val); }
#line 2587 "parser.tab.cc"
    break;

  case 88: /* TENSOR_NUMBER: '-' INT_LITERAL  */
#line 447 "scanner_parser/parser.yy"
                                   { (yyval.float_val)=-(yyvsp[0].integer_token).tensor; }
#line 2593 "parser.tab.cc"
    break;

  case 89: /* TENSOR_NUMBER: '-' FLOAT_LITERAL  */
#line 448 "scanner_parser/parser.yy"
                                     { (yyval.float_val)=-(yyvsp[0].float_val); }
#line 2599 "parser.tab.cc"
    break;

  case 90: /* TENSOR_NUMBER: TRUE  */
#line 449 "scanner_parser/parser.yy"
           { (yyval.float_val)=1.0; }
#line 2605 "parser.tab.cc"
    break;

  case 91: /* TENSOR_NUMBER: FALSE  */
#line 450 "scanner_parser/parser.yy"
            { (yyval.float_val)=0.0; }
#line 2611 "parser.tab.cc"
    break;

  case 92: /* $@1: %empty  */
#line 452 "scanner_parser/parser.yy"
                                        { current_model=ModelDeclarationData(); current_model.name=(yyvsp[-1].string_val); }
#line 2617 "parser.tab.cc"
    break;

  case 93: /* MODEL_DECLARATION: MODEL IDENTIFIER '{' $@1 MODEL_FIELD_LIST '}' ';'  */
#line 452 "scanner_parser/parser.yy"
                                                                                                                                  { (yyval.model_decl)=located(new AST_MODEL_DECLARATION(current_model), (yyloc)); }
#line 2623 "parser.tab.cc"
    break;

  case 96: /* MODEL_FIELD: FORMAT FORMAT_NAME ';'  */
#line 454 "scanner_parser/parser.yy"
                                    { current_model.format=(yyvsp[-1].string_val); }
#line 2629 "parser.tab.cc"
    break;

  case 97: /* MODEL_FIELD: PATH STRING_LITERAL ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                           { current_model.path=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2635 "parser.tab.cc"
    break;

  case 98: /* MODEL_FIELD: TASK STRING_LITERAL ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                                                                                                                      { current_model.task=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2641 "parser.tab.cc"
    break;

  case 99: /* MODEL_FIELD: PRECISION PRECISION_NAME ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                      { current_model.precision=(yyvsp[-1].string_val); }
#line 2647 "parser.tab.cc"
    break;

  case 100: /* MODEL_FIELD: INPUT_SHAPE STRING_LITERAL ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                       { string shape_val=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); if(current_model.input_shape.empty()) current_model.input_shape=shape_val; current_model.input_shapes.push_back(shape_val); }
#line 2653 "parser.tab.cc"
    break;

  case 101: /* MODEL_FIELD: OUTPUT_SHAPE STRING_LITERAL ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { string shape_val=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); if(current_model.output_shape.empty()) current_model.output_shape=shape_val; current_model.output_shapes.push_back(shape_val); }
#line 2659 "parser.tab.cc"
    break;

  case 103: /* MODEL_FIELD: COMPACT TRUE ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_model.compact=true; }
#line 2665 "parser.tab.cc"
    break;

  case 104: /* MODEL_FIELD: COMPACT FALSE ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               { current_model.compact=false; }
#line 2671 "parser.tab.cc"
    break;

  case 105: /* MODEL_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 454 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                { current_model.has_quality_guardrail=true; current_model.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2677 "parser.tab.cc"
    break;

  case 106: /* BACKEND_LIST: BACKEND_LIST ',' BACKEND_NAME  */
#line 455 "scanner_parser/parser.yy"
                                            { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2683 "parser.tab.cc"
    break;

  case 107: /* BACKEND_LIST: BACKEND_NAME  */
#line 455 "scanner_parser/parser.yy"
                                                                                                               { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2689 "parser.tab.cc"
    break;

  case 108: /* $@2: %empty  */
#line 457 "scanner_parser/parser.yy"
                                                    { current_contract=GreenAIContractData(); current_contract.name=(yyvsp[-1].string_val); }
#line 2695 "parser.tab.cc"
    break;

  case 109: /* GREENAI_CONTRACT: GREENAI_CONTRACT_T IDENTIFIER '{' $@2 CONTRACT_FIELD_LIST '}' ';'  */
#line 457 "scanner_parser/parser.yy"
                                                                                                                                                      { (yyval.greenai_contract)=located(new AST_GREENAI_CONTRACT(current_contract), (yyloc)); }
#line 2701 "parser.tab.cc"
    break;

  case 112: /* CONTRACT_FIELD: FUNCTIONAL_UNIT STRING_LITERAL ';'  */
#line 459 "scanner_parser/parser.yy"
                                                   { current_contract.functional_unit=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_functional_unit=true; }
#line 2707 "parser.tab.cc"
    break;

  case 113: /* CONTRACT_FIELD: SUCCESS_CRITERIA STRING_LITERAL ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                   { current_contract.success_criteria=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_success_criteria=true; }
#line 2713 "parser.tab.cc"
    break;

  case 114: /* CONTRACT_FIELD: BOUNDARY BOUNDARY_LIST ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                            { current_contract.has_boundary=true; }
#line 2719 "parser.tab.cc"
    break;

  case 115: /* CONTRACT_FIELD: MEASUREMENT_QUALITY MQ_NAME ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                      { current_contract.measurement_quality=(yyvsp[-1].string_val); current_contract.has_mq=true; }
#line 2725 "parser.tab.cc"
    break;

  case 116: /* CONTRACT_FIELD: DATA_QUALITY DQ_NAME ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.data_quality=(yyvsp[-1].string_val); current_contract.has_dq=true; }
#line 2731 "parser.tab.cc"
    break;

  case 117: /* CONTRACT_FIELD: CARBON_FACTOR LOCATION INT_LITERAL ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         { current_contract.carbon_factor_scope="location"; current_contract.carbon_factor=(yyvsp[-1].integer_token); current_contract.has_carbon_factor=true; }
#line 2737 "parser.tab.cc"
    break;

  case 118: /* CONTRACT_FIELD: ENERGY_BUDGET_J INT_LITERAL ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.energy_budget_j=(yyvsp[-1].integer_token); }
#line 2743 "parser.tab.cc"
    break;

  case 119: /* CONTRACT_FIELD: CARBON_BUDGET_GCO2E INT_LITERAL ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_contract.carbon_budget_gco2e=(yyvsp[-1].integer_token); }
#line 2749 "parser.tab.cc"
    break;

  case 120: /* CONTRACT_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { current_contract.has_quality_guardrail=true; current_contract.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2755 "parser.tab.cc"
    break;

  case 121: /* CONTRACT_FIELD: EVIDENCE_RETENTION STRING_LITERAL ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  { current_contract.evidence_retention=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2761 "parser.tab.cc"
    break;

  case 122: /* CONTRACT_FIELD: CLAIMS_MODE EVIDENCE_ONLY ';'  */
#line 459 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { current_contract.claims_mode="evidence_only"; }
#line 2767 "parser.tab.cc"
    break;

  case 123: /* BOUNDARY_LIST: BOUNDARY_LIST ',' BOUNDARY_NAME  */
#line 460 "scanner_parser/parser.yy"
                                               { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2773 "parser.tab.cc"
    break;

  case 124: /* BOUNDARY_LIST: BOUNDARY_NAME  */
#line 460 "scanner_parser/parser.yy"
                                                                                                            { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2779 "parser.tab.cc"
    break;

  case 125: /* $@3: %empty  */
#line 462 "scanner_parser/parser.yy"
                                                    { current_measure=GreenAIMeasurementData(); current_measure.workload=(yyvsp[-1].string_val); }
#line 2785 "parser.tab.cc"
    break;

  case 126: /* GREENAI_MEASUREMENT: GREENAI_MEASURE IDENTIFIER '{' $@3 MEASURE_FIELD_LIST '}' ';'  */
#line 462 "scanner_parser/parser.yy"
                                                                                                                                                          { (yyval.greenai_measure)=located(new AST_GREENAI_MEASUREMENT(current_measure), (yyloc)); }
#line 2791 "parser.tab.cc"
    break;

  case 129: /* MEASURE_FIELD: IDENTIFIER INT_LITERAL ';'  */
#line 464 "scanner_parser/parser.yy"
                                          { string n=(yyvsp[-2].string_val); if(n=="inferences") current_measure.inferences=(yyvsp[-1].integer_token); else if(n=="watts") current_measure.watts=(yyvsp[-1].integer_token); else if(n=="seconds") current_measure.seconds=(yyvsp[-1].integer_token); }
#line 2797 "parser.tab.cc"
    break;

  case 130: /* MEASURE_FIELD: IDENTIFIER IDENTIFIER ';'  */
#line 464 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                          { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 2803 "parser.tab.cc"
    break;

  case 131: /* $@4: %empty  */
#line 467 "scanner_parser/parser.yy"
                                           { shorthand_begin_c3eco(C3EcoDeclarationKind::CertificationProfile, (yyvsp[-1].string_val)); }
#line 2809 "parser.tab.cc"
    break;

  case 132: /* C3ECO_DECLARATION: CERTIFICATION_PROFILE IDENTIFIER '{' $@4 C3ECO_FIELD_LIST '}' ';'  */
#line 467 "scanner_parser/parser.yy"
                                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2815 "parser.tab.cc"
    break;

  case 133: /* $@5: %empty  */
#line 468 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::Certification, (yyvsp[-1].string_val)); }
#line 2821 "parser.tab.cc"
    break;

  case 134: /* C3ECO_DECLARATION: CERTIFICATION IDENTIFIER '{' $@5 C3ECO_FIELD_LIST '}' ';'  */
#line 468 "scanner_parser/parser.yy"
                                                                                                                                { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2827 "parser.tab.cc"
    break;

  case 135: /* $@6: %empty  */
#line 469 "scanner_parser/parser.yy"
                                     { shorthand_begin_c3eco(C3EcoDeclarationKind::FunctionalUnit, (yyvsp[-1].string_val)); }
#line 2833 "parser.tab.cc"
    break;

  case 136: /* C3ECO_DECLARATION: FUNCTIONAL_UNIT IDENTIFIER '{' $@6 C3ECO_FIELD_LIST '}' ';'  */
#line 469 "scanner_parser/parser.yy"
                                                                                                                                   { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2839 "parser.tab.cc"
    break;

  case 137: /* $@7: %empty  */
#line 470 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Workload, (yyvsp[-1].string_val)); }
#line 2845 "parser.tab.cc"
    break;

  case 138: /* C3ECO_DECLARATION: WORKLOAD IDENTIFIER '{' $@7 C3ECO_FIELD_LIST '}' ';'  */
#line 470 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2851 "parser.tab.cc"
    break;

  case 139: /* $@8: %empty  */
#line 471 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Boundary, (yyvsp[-1].string_val)); }
#line 2857 "parser.tab.cc"
    break;

  case 140: /* C3ECO_DECLARATION: BOUNDARY IDENTIFIER '{' $@8 C3ECO_FIELD_LIST '}' ';'  */
#line 471 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2863 "parser.tab.cc"
    break;

  case 141: /* $@9: %empty  */
#line 472 "scanner_parser/parser.yy"
                                      { shorthand_begin_c3eco(C3EcoDeclarationKind::MeasurementPlan, (yyvsp[-1].string_val)); }
#line 2869 "parser.tab.cc"
    break;

  case 142: /* C3ECO_DECLARATION: MEASUREMENT_PLAN IDENTIFIER '{' $@9 C3ECO_FIELD_LIST '}' ';'  */
#line 472 "scanner_parser/parser.yy"
                                                                                                                                     { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2875 "parser.tab.cc"
    break;

  case 143: /* $@10: %empty  */
#line 473 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::AILifecycle, (yyvsp[-1].string_val)); }
#line 2881 "parser.tab.cc"
    break;

  case 144: /* C3ECO_DECLARATION: AI_LIFECYCLE IDENTIFIER '{' $@10 C3ECO_FIELD_LIST '}' ';'  */
#line 473 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2887 "parser.tab.cc"
    break;

  case 145: /* $@11: %empty  */
#line 474 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::RAGPipeline, (yyvsp[-1].string_val)); }
#line 2893 "parser.tab.cc"
    break;

  case 146: /* C3ECO_DECLARATION: RAG_PIPELINE IDENTIFIER '{' $@11 C3ECO_FIELD_LIST '}' ';'  */
#line 474 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2899 "parser.tab.cc"
    break;

  case 147: /* $@12: %empty  */
#line 475 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::TokenBudget, (yyvsp[-1].string_val)); }
#line 2905 "parser.tab.cc"
    break;

  case 148: /* C3ECO_DECLARATION: TOKEN_BUDGET IDENTIFIER '{' $@12 C3ECO_FIELD_LIST '}' ';'  */
#line 475 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2911 "parser.tab.cc"
    break;

  case 149: /* $@13: %empty  */
#line 476 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::ModelRouting, (yyvsp[-1].string_val)); }
#line 2917 "parser.tab.cc"
    break;

  case 150: /* C3ECO_DECLARATION: MODEL_ROUTING IDENTIFIER '{' $@13 C3ECO_FIELD_LIST '}' ';'  */
#line 476 "scanner_parser/parser.yy"
                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2923 "parser.tab.cc"
    break;

  case 151: /* $@14: %empty  */
#line 477 "scanner_parser/parser.yy"
                                { shorthand_begin_c3eco(C3EcoDeclarationKind::Guardrails, (yyvsp[-1].string_val)); }
#line 2929 "parser.tab.cc"
    break;

  case 152: /* C3ECO_DECLARATION: GUARDRAILS IDENTIFIER '{' $@14 C3ECO_FIELD_LIST '}' ';'  */
#line 477 "scanner_parser/parser.yy"
                                                                                                                          { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2935 "parser.tab.cc"
    break;

  case 155: /* C3ECO_FIELD: C3ECO_FIELD_NAME STRING_LITERAL ';'  */
#line 480 "scanner_parser/parser.yy"
                                          { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::String, shorthand_unquote((yyvsp[-1].string_val))); }
#line 2941 "parser.tab.cc"
    break;

  case 156: /* C3ECO_FIELD: C3ECO_FIELD_NAME C3ECO_IDENTIFIER_VALUE ';'  */
#line 481 "scanner_parser/parser.yy"
                                                  { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Identifier, (yyvsp[-1].string_val) == nullptr ? "" : std::string((yyvsp[-1].string_val))); }
#line 2947 "parser.tab.cc"
    break;

  case 157: /* C3ECO_FIELD: C3ECO_FIELD_NAME INT_LITERAL ';'  */
#line 482 "scanner_parser/parser.yy"
                                       { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Integer, std::to_string((yyvsp[-1].integer_token))); }
#line 2953 "parser.tab.cc"
    break;

  case 158: /* C3ECO_FIELD: C3ECO_FIELD_NAME FLOAT_LITERAL ';'  */
#line 483 "scanner_parser/parser.yy"
                                         { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Decimal, shorthand_decimal_text((yyvsp[-1].float_val))); }
#line 2959 "parser.tab.cc"
    break;

  case 159: /* C3ECO_FIELD: C3ECO_FIELD_NAME TRUE ';'  */
#line 484 "scanner_parser/parser.yy"
                                { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "true"); }
#line 2965 "parser.tab.cc"
    break;

  case 160: /* C3ECO_FIELD: C3ECO_FIELD_NAME FALSE ';'  */
#line 485 "scanner_parser/parser.yy"
                                 { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "false"); }
#line 2971 "parser.tab.cc"
    break;

  case 161: /* C3ECO_FIELD_NAME: IDENTIFIER  */
#line 487 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2977 "parser.tab.cc"
    break;

  case 162: /* C3ECO_FIELD_NAME: CARBON_FACTOR  */
#line 488 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"carbon_factor"; }
#line 2983 "parser.tab.cc"
    break;

  case 163: /* C3ECO_FIELD_NAME: FALLBACK  */
#line 489 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 2989 "parser.tab.cc"
    break;

  case 164: /* C3ECO_FIELD_NAME: QUALITY_GUARDRAIL  */
#line 490 "scanner_parser/parser.yy"
                        { (yyval.string_val)=(char*)"quality_guardrail"; }
#line 2995 "parser.tab.cc"
    break;

  case 165: /* C3ECO_FIELD_NAME: FUNCTIONAL_UNIT  */
#line 491 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(char*)"functional_unit"; }
#line 3001 "parser.tab.cc"
    break;

  case 166: /* C3ECO_FIELD_NAME: BOUNDARY  */
#line 492 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"boundary"; }
#line 3007 "parser.tab.cc"
    break;

  case 167: /* C3ECO_IDENTIFIER_VALUE: IDENTIFIER  */
#line 495 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3013 "parser.tab.cc"
    break;

  case 168: /* C3ECO_IDENTIFIER_VALUE: BOUNDARY_NAME  */
#line 496 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3019 "parser.tab.cc"
    break;

  case 169: /* C3ECO_IDENTIFIER_VALUE: MQ_NAME  */
#line 497 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3025 "parser.tab.cc"
    break;

  case 170: /* C3ECO_IDENTIFIER_VALUE: DQ_NAME  */
#line 498 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3031 "parser.tab.cc"
    break;

  case 171: /* C3ECO_IDENTIFIER_VALUE: LOCATION  */
#line 499 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"location"; }
#line 3037 "parser.tab.cc"
    break;

  case 172: /* C3ECO_IDENTIFIER_VALUE: EVIDENCE_ONLY  */
#line 500 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"evidence_only"; }
#line 3043 "parser.tab.cc"
    break;

  case 173: /* C3ECO_IDENTIFIER_VALUE: FALLBACK  */
#line 501 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3049 "parser.tab.cc"
    break;

  case 174: /* FORMAT_NAME: ONNX  */
#line 503 "scanner_parser/parser.yy"
                  {(yyval.string_val)=(char*)"onnx";}
#line 3055 "parser.tab.cc"
    break;

  case 175: /* FORMAT_NAME: ENGINE  */
#line 503 "scanner_parser/parser.yy"
                                               {(yyval.string_val)=(char*)"engine";}
#line 3061 "parser.tab.cc"
    break;

  case 176: /* FORMAT_NAME: TORCHSCRIPT  */
#line 503 "scanner_parser/parser.yy"
                                                                                   {(yyval.string_val)=(char*)"torchscript";}
#line 3067 "parser.tab.cc"
    break;

  case 177: /* FORMAT_NAME: OPENVINO_IR  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                            {(yyval.string_val)=(char*)"openvino_ir";}
#line 3073 "parser.tab.cc"
    break;

  case 178: /* FORMAT_NAME: GGUF  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"gguf";}
#line 3079 "parser.tab.cc"
    break;

  case 179: /* PRECISION_NAME: INT8  */
#line 504 "scanner_parser/parser.yy"
                     {(yyval.string_val)=(char*)"int8";}
#line 3085 "parser.tab.cc"
    break;

  case 180: /* PRECISION_NAME: UINT8  */
#line 504 "scanner_parser/parser.yy"
                                                 {(yyval.string_val)=(char*)"uint8";}
#line 3091 "parser.tab.cc"
    break;

  case 181: /* PRECISION_NAME: INT4  */
#line 504 "scanner_parser/parser.yy"
                                                                             {(yyval.string_val)=(char*)"int4";}
#line 3097 "parser.tab.cc"
    break;

  case 182: /* PRECISION_NAME: INT32  */
#line 504 "scanner_parser/parser.yy"
                                                                                                         {(yyval.string_val)=(char*)"int32";}
#line 3103 "parser.tab.cc"
    break;

  case 183: /* PRECISION_NAME: INT64  */
#line 504 "scanner_parser/parser.yy"
                                                                                                                                      {(yyval.string_val)=(char*)"int64";}
#line 3109 "parser.tab.cc"
    break;

  case 184: /* PRECISION_NAME: BOOL  */
#line 504 "scanner_parser/parser.yy"
                                                                                                                                                                  {(yyval.string_val)=(char*)"bool";}
#line 3115 "parser.tab.cc"
    break;

  case 185: /* PRECISION_NAME: FP16  */
#line 504 "scanner_parser/parser.yy"
                                                                                                                                                                                             {(yyval.string_val)=(char*)"fp16";}
#line 3121 "parser.tab.cc"
    break;

  case 186: /* PRECISION_NAME: FP32  */
#line 504 "scanner_parser/parser.yy"
                                                                                                                                                                                                                        {(yyval.string_val)=(char*)"fp32";}
#line 3127 "parser.tab.cc"
    break;

  case 187: /* PRECISION_NAME: BF16  */
#line 504 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                   {(yyval.string_val)=(char*)"bf16";}
#line 3133 "parser.tab.cc"
    break;

  case 188: /* PRECISION_NAME: FP64  */
#line 504 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                              {(yyval.string_val)=(char*)"fp64";}
#line 3139 "parser.tab.cc"
    break;

  case 189: /* PRECISION_NAME: FLOAT  */
#line 504 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                          {(yyval.string_val)=(char*)"float";}
#line 3145 "parser.tab.cc"
    break;

  case 190: /* BACKEND_NAME: TENSORRT  */
#line 505 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"tensorrt";}
#line 3151 "parser.tab.cc"
    break;

  case 191: /* BACKEND_NAME: ONNXRUNTIME_TENSORRT  */
#line 505 "scanner_parser/parser.yy"
                                                                      {(yyval.string_val)=(char*)"onnxruntime_tensorrt";}
#line 3157 "parser.tab.cc"
    break;

  case 192: /* BACKEND_NAME: ONNXRUNTIME_CUDA  */
#line 505 "scanner_parser/parser.yy"
                                                                                                                             {(yyval.string_val)=(char*)"onnxruntime_cuda";}
#line 3163 "parser.tab.cc"
    break;

  case 193: /* BACKEND_NAME: ONNXRUNTIME_CPU  */
#line 505 "scanner_parser/parser.yy"
                                                                                                                                                                               {(yyval.string_val)=(char*)"onnxruntime_cpu";}
#line 3169 "parser.tab.cc"
    break;

  case 194: /* BACKEND_NAME: OPENVINO  */
#line 505 "scanner_parser/parser.yy"
                                                                                                                                                                                                                         {(yyval.string_val)=(char*)"openvino";}
#line 3175 "parser.tab.cc"
    break;

  case 195: /* BACKEND_NAME: LIBTORCH  */
#line 505 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                            {(yyval.string_val)=(char*)"libtorch";}
#line 3181 "parser.tab.cc"
    break;

  case 196: /* BACKEND_NAME: LLAMACPP  */
#line 505 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                               {(yyval.string_val)=(char*)"llamacpp";}
#line 3187 "parser.tab.cc"
    break;

  case 197: /* BACKEND_NAME: FALLBACK  */
#line 505 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                  {(yyval.string_val)=(char*)"fallback";}
#line 3193 "parser.tab.cc"
    break;

  case 198: /* MQ_NAME: MQ1  */
#line 506 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"MQ1";}
#line 3199 "parser.tab.cc"
    break;

  case 199: /* MQ_NAME: MQ2  */
#line 506 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"MQ2";}
#line 3205 "parser.tab.cc"
    break;

  case 200: /* MQ_NAME: MQ3  */
#line 506 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"MQ3";}
#line 3211 "parser.tab.cc"
    break;

  case 201: /* MQ_NAME: MQ4  */
#line 506 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"MQ4";}
#line 3217 "parser.tab.cc"
    break;

  case 202: /* DQ_NAME: DQ1  */
#line 507 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"DQ1";}
#line 3223 "parser.tab.cc"
    break;

  case 203: /* DQ_NAME: DQ2  */
#line 507 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"DQ2";}
#line 3229 "parser.tab.cc"
    break;

  case 204: /* DQ_NAME: DQ3  */
#line 507 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"DQ3";}
#line 3235 "parser.tab.cc"
    break;

  case 205: /* DQ_NAME: DQ4  */
#line 507 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"DQ4";}
#line 3241 "parser.tab.cc"
    break;

  case 206: /* BOUNDARY_NAME: COMPUTE  */
#line 508 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"compute";}
#line 3247 "parser.tab.cc"
    break;

  case 207: /* BOUNDARY_NAME: ACCELERATOR  */
#line 508 "scanner_parser/parser.yy"
                                                            {(yyval.string_val)=(char*)"accelerator";}
#line 3253 "parser.tab.cc"
    break;

  case 208: /* BOUNDARY_NAME: STORAGE  */
#line 508 "scanner_parser/parser.yy"
                                                                                                 {(yyval.string_val)=(char*)"storage";}
#line 3259 "parser.tab.cc"
    break;

  case 209: /* BOUNDARY_NAME: NETWORK  */
#line 508 "scanner_parser/parser.yy"
                                                                                                                                  {(yyval.string_val)=(char*)"network";}
#line 3265 "parser.tab.cc"
    break;

  case 210: /* BOUNDARY_NAME: CI_CD  */
#line 508 "scanner_parser/parser.yy"
                                                                                                                                                                 {(yyval.string_val)=(char*)"ci_cd";}
#line 3271 "parser.tab.cc"
    break;

  case 211: /* BOUNDARY_NAME: THIRDPARTY  */
#line 508 "scanner_parser/parser.yy"
                                                                                                                                                                                                   {(yyval.string_val)=(char*)"thirdparty";}
#line 3277 "parser.tab.cc"
    break;

  case 212: /* AI_INFER_RULE: AI_INFER_BUILTIN '(' STRING_LITERAL ',' STRING_LITERAL ',' STRING_LITERAL ')'  */
#line 510 "scanner_parser/parser.yy"
                                                                                             {
    if ((string((yyvsp[-7].string_val))!="ai_infer" && string((yyvsp[-7].string_val))!="aiinfer")) {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedAIInferBuiltin,
                                    "expected ai_infer builtin", (yyloc));
        YYERROR;
    }
    (yyval.ai_infer)=located(new AST_AI_INFER_RULE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),string((yyvsp[-1].string_val))), (yyloc));
}
#line 3290 "parser.tab.cc"
    break;

  case 213: /* GREENAI_REPORT_RULE: GREENAI_REPORT_BUILTIN '(' STRING_LITERAL ',' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')'  */
#line 519 "scanner_parser/parser.yy"
                                                                                                                               {
    if (string((yyvsp[-9].string_val))!="greenai") {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedGreenAIReportBuiltin,
                                    "expected greenai report builtin", (yyloc));
        YYERROR;
    }
    (yyval.greenai_report)=located(new AST_GREENAI_REPORT_RULE(string((yyvsp[-7].string_val)),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc));
}
#line 3303 "parser.tab.cc"
    break;

  case 214: /* EXPRESSION_RULE: EXPRESSION_RULE '+' EXPRESSION_RULE  */
#line 529 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"+"), (yyloc)); }
#line 3309 "parser.tab.cc"
    break;

  case 215: /* EXPRESSION_RULE: EXPRESSION_RULE '-' EXPRESSION_RULE  */
#line 530 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"-"), (yyloc)); }
#line 3315 "parser.tab.cc"
    break;

  case 216: /* EXPRESSION_RULE: EXPRESSION_RULE '*' EXPRESSION_RULE  */
#line 531 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"*"), (yyloc)); }
#line 3321 "parser.tab.cc"
    break;

  case 217: /* EXPRESSION_RULE: EXPRESSION_RULE '/' EXPRESSION_RULE  */
#line 532 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"/"), (yyloc)); }
#line 3327 "parser.tab.cc"
    break;

  case 218: /* EXPRESSION_RULE: EXPRESSION_RULE '%' EXPRESSION_RULE  */
#line 533 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"%"), (yyloc)); }
#line 3333 "parser.tab.cc"
    break;

  case 219: /* EXPRESSION_RULE: EXPRESSION_RULE LESS EXPRESSION_RULE  */
#line 534 "scanner_parser/parser.yy"
                                           { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<"), (yyloc)); }
#line 3339 "parser.tab.cc"
    break;

  case 220: /* EXPRESSION_RULE: EXPRESSION_RULE LESS_OR_EQUAL EXPRESSION_RULE  */
#line 535 "scanner_parser/parser.yy"
                                                    { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<="), (yyloc)); }
#line 3345 "parser.tab.cc"
    break;

  case 221: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER EXPRESSION_RULE  */
#line 536 "scanner_parser/parser.yy"
                                              { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">"), (yyloc)); }
#line 3351 "parser.tab.cc"
    break;

  case 222: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER_OR_EQUAL EXPRESSION_RULE  */
#line 537 "scanner_parser/parser.yy"
                                                       { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">="), (yyloc)); }
#line 3357 "parser.tab.cc"
    break;

  case 223: /* EXPRESSION_RULE: EXPRESSION_RULE EQUAL EXPRESSION_RULE  */
#line 538 "scanner_parser/parser.yy"
                                            { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"=="), (yyloc)); }
#line 3363 "parser.tab.cc"
    break;

  case 224: /* EXPRESSION_RULE: EXPRESSION_RULE NOT_EQUAL EXPRESSION_RULE  */
#line 539 "scanner_parser/parser.yy"
                                                { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"!="), (yyloc)); }
#line 3369 "parser.tab.cc"
    break;

  case 225: /* EXPRESSION_RULE: EXPRESSION_RULE OR EXPRESSION_RULE  */
#line 540 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"||"), (yyloc)); }
#line 3375 "parser.tab.cc"
    break;

  case 226: /* EXPRESSION_RULE: EXPRESSION_RULE AND EXPRESSION_RULE  */
#line 541 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"&&"), (yyloc)); }
#line 3381 "parser.tab.cc"
    break;

  case 227: /* EXPRESSION_RULE: '-' EXPRESSION_RULE  */
#line 542 "scanner_parser/parser.yy"
                                       { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[0].expression),"-"), (yyloc)); }
#line 3387 "parser.tab.cc"
    break;

  case 228: /* EXPRESSION_RULE: '(' EXPRESSION_RULE ')'  */
#line 543 "scanner_parser/parser.yy"
                              { (yyval.expression)=(yyvsp[-1].expression); located((yyval.expression), (yyloc)); }
#line 3393 "parser.tab.cc"
    break;

  case 229: /* EXPRESSION_RULE: IDENTIFIER '(' EXPRESSION_LIST_OPT ')'  */
#line 544 "scanner_parser/parser.yy"
                                             { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3399 "parser.tab.cc"
    break;

  case 230: /* EXPRESSION_RULE: VARIABLE_RULE  */
#line 545 "scanner_parser/parser.yy"
                    { (yyval.expression)=(yyvsp[0].variable); }
#line 3405 "parser.tab.cc"
    break;

  case 231: /* EXPRESSION_RULE: INT_LITERAL  */
#line 546 "scanner_parser/parser.yy"
                  { (yyval.expression)=located(new AST_LITERAL((yyvsp[0].integer_token)), (yyloc)); }
#line 3411 "parser.tab.cc"
    break;

  case 232: /* EXPRESSION_RULE: FLOAT_LITERAL  */
#line 547 "scanner_parser/parser.yy"
                    { (yyval.expression)=located(new AST_FLOAT_LITERAL((yyvsp[0].float_val)), (yyloc)); }
#line 3417 "parser.tab.cc"
    break;

  case 233: /* EXPRESSION_RULE: STRING_LITERAL  */
#line 548 "scanner_parser/parser.yy"
                     { (yyval.expression)=located(new AST_STRING_LITERAL(string((yyvsp[0].string_val))), (yyloc)); }
#line 3423 "parser.tab.cc"
    break;

  case 234: /* EXPRESSION_RULE: TRUE  */
#line 549 "scanner_parser/parser.yy"
           { (yyval.expression)=located(new AST_BOOL_LITERAL(true), (yyloc)); }
#line 3429 "parser.tab.cc"
    break;

  case 235: /* EXPRESSION_RULE: FALSE  */
#line 550 "scanner_parser/parser.yy"
            { (yyval.expression)=located(new AST_BOOL_LITERAL(false), (yyloc)); }
#line 3435 "parser.tab.cc"
    break;

  case 236: /* EXPRESSION_LIST_OPT: EXPRESSION_LIST_RULE  */
#line 553 "scanner_parser/parser.yy"
                           { (yyval.expression_list)=(yyvsp[0].expression_list); }
#line 3441 "parser.tab.cc"
    break;

  case 237: /* EXPRESSION_LIST_OPT: %empty  */
#line 554 "scanner_parser/parser.yy"
             { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); }
#line 3447 "parser.tab.cc"
    break;

  case 238: /* EXPRESSION_LIST_RULE: EXPRESSION_LIST_RULE ',' EXPRESSION_RULE  */
#line 557 "scanner_parser/parser.yy"
                                               { (yyval.expression_list)=(yyvsp[-2].expression_list); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3453 "parser.tab.cc"
    break;

  case 239: /* EXPRESSION_LIST_RULE: EXPRESSION_RULE  */
#line 558 "scanner_parser/parser.yy"
                      { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3459 "parser.tab.cc"
    break;

  case 240: /* VARIABLE_RULE: IDENTIFIER  */
#line 561 "scanner_parser/parser.yy"
                 { (yyval.variable)=located(new AST_SIMPLE_VARIABLE(string((yyvsp[0].string_val))), (yyloc)); }
#line 3465 "parser.tab.cc"
    break;

  case 241: /* VARIABLE_RULE: IDENTIFIER '[' EXPRESSION_RULE ']'  */
#line 562 "scanner_parser/parser.yy"
                                         { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 3471 "parser.tab.cc"
    break;

  case 242: /* READ_VARIABLE_LIST_RULE: READ_VARIABLE_LIST_RULE ',' VARIABLE_RULE  */
#line 565 "scanner_parser/parser.yy"
                                                { (yyval.read_statement)=(yyvsp[-2].read_statement); (yyval.read_statement)->push_back((yyvsp[0].variable)); located((yyval.read_statement), (yyloc)); }
#line 3477 "parser.tab.cc"
    break;

  case 243: /* READ_VARIABLE_LIST_RULE: VARIABLE_RULE  */
#line 566 "scanner_parser/parser.yy"
                    { (yyval.read_statement)=located(new AST_READ_RULE(), (yyloc)); (yyval.read_statement)->push_back((yyvsp[0].variable)); }
#line 3483 "parser.tab.cc"
    break;

  case 244: /* PRINT_VARIABLE_LIST_RULE: PRINT_VARIABLE_LIST_RULE ',' EXPRESSION_RULE  */
#line 569 "scanner_parser/parser.yy"
                                                   { (yyval.print_statement)=(yyvsp[-2].print_statement); (yyval.print_statement)->push_back((yyvsp[0].expression)); located((yyval.print_statement), (yyloc)); }
#line 3489 "parser.tab.cc"
    break;

  case 245: /* PRINT_VARIABLE_LIST_RULE: EXPRESSION_RULE  */
#line 570 "scanner_parser/parser.yy"
                      { (yyval.print_statement)=located(new AST_PRINT_RULE(), (yyloc)); (yyval.print_statement)->push_back((yyvsp[0].expression)); }
#line 3495 "parser.tab.cc"
    break;


#line 3499 "parser.tab.cc"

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

#line 572 "scanner_parser/parser.yy"


void yyerror(char const *s) {
    shorthand_parser_diagnostic(shorthand::diagnostics::ParserSyntaxError, s, yylloc);
}
