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
  YYSYMBOL_FP16 = 84,                      /* FP16  */
  YYSYMBOL_FP32 = 85,                      /* FP32  */
  YYSYMBOL_BF16 = 86,                      /* BF16  */
  YYSYMBOL_INT4 = 87,                      /* INT4  */
  YYSYMBOL_FP64 = 88,                      /* FP64  */
  YYSYMBOL_ONNX = 89,                      /* ONNX  */
  YYSYMBOL_ENGINE = 90,                    /* ENGINE  */
  YYSYMBOL_TORCHSCRIPT = 91,               /* TORCHSCRIPT  */
  YYSYMBOL_OPENVINO_IR = 92,               /* OPENVINO_IR  */
  YYSYMBOL_GGUF = 93,                      /* GGUF  */
  YYSYMBOL_TENSORRT = 94,                  /* TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_TENSORRT = 95,      /* ONNXRUNTIME_TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_CUDA = 96,          /* ONNXRUNTIME_CUDA  */
  YYSYMBOL_ONNXRUNTIME_CPU = 97,           /* ONNXRUNTIME_CPU  */
  YYSYMBOL_OPENVINO = 98,                  /* OPENVINO  */
  YYSYMBOL_LIBTORCH = 99,                  /* LIBTORCH  */
  YYSYMBOL_LLAMACPP = 100,                 /* LLAMACPP  */
  YYSYMBOL_FALLBACK = 101,                 /* FALLBACK  */
  YYSYMBOL_MQ1 = 102,                      /* MQ1  */
  YYSYMBOL_MQ2 = 103,                      /* MQ2  */
  YYSYMBOL_MQ3 = 104,                      /* MQ3  */
  YYSYMBOL_MQ4 = 105,                      /* MQ4  */
  YYSYMBOL_DQ1 = 106,                      /* DQ1  */
  YYSYMBOL_DQ2 = 107,                      /* DQ2  */
  YYSYMBOL_DQ3 = 108,                      /* DQ3  */
  YYSYMBOL_DQ4 = 109,                      /* DQ4  */
  YYSYMBOL_LOCATION = 110,                 /* LOCATION  */
  YYSYMBOL_CI_CD = 111,                    /* CI_CD  */
  YYSYMBOL_THIRDPARTY = 112,               /* THIRDPARTY  */
  YYSYMBOL_ACCELERATOR = 113,              /* ACCELERATOR  */
  YYSYMBOL_COMPUTE = 114,                  /* COMPUTE  */
  YYSYMBOL_STORAGE = 115,                  /* STORAGE  */
  YYSYMBOL_NETWORK = 116,                  /* NETWORK  */
  YYSYMBOL_117_ = 117,                     /* ';'  */
  YYSYMBOL_118_ = 118,                     /* '.'  */
  YYSYMBOL_119_ = 119,                     /* '('  */
  YYSYMBOL_120_ = 120,                     /* ')'  */
  YYSYMBOL_121_ = 121,                     /* ','  */
  YYSYMBOL_122_ = 122,                     /* '['  */
  YYSYMBOL_123_ = 123,                     /* ']'  */
  YYSYMBOL_124_ = 124,                     /* '{'  */
  YYSYMBOL_125_ = 125,                     /* '}'  */
  YYSYMBOL_126_ = 126,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 127,                 /* $accept  */
  YYSYMBOL_PROGRAMME_RULE = 128,           /* PROGRAMME_RULE  */
  YYSYMBOL_MODULE_PREAMBLE_RULE = 129,     /* MODULE_PREAMBLE_RULE  */
  YYSYMBOL_PACKAGE_DECLARATION = 130,      /* PACKAGE_DECLARATION  */
  YYSYMBOL_MODULE_DECLARATION = 131,       /* MODULE_DECLARATION  */
  YYSYMBOL_IMPORT_DECLARATION = 132,       /* IMPORT_DECLARATION  */
  YYSYMBOL_MODULE_PATH = 133,              /* MODULE_PATH  */
  YYSYMBOL_IMPORT_ALIAS_OPT = 134,         /* IMPORT_ALIAS_OPT  */
  YYSYMBOL_FUNCTION_LIST_RULE = 135,       /* FUNCTION_LIST_RULE  */
  YYSYMBOL_FUNCTION_RULE = 136,            /* FUNCTION_RULE  */
  YYSYMBOL_FUNCTION_PARAMETER_LIST_RULE = 137, /* FUNCTION_PARAMETER_LIST_RULE  */
  YYSYMBOL_DECLARATION_STATEMENT_LIST_RULE = 138, /* DECLARATION_STATEMENT_LIST_RULE  */
  YYSYMBOL_ShortType = 139,                /* ShortType  */
  YYSYMBOL_DECLARATION_STATEMENT_RULE = 140, /* DECLARATION_STATEMENT_RULE  */
  YYSYMBOL_DECLARATION_VARIABLE_LIST_RULE = 141, /* DECLARATION_VARIABLE_LIST_RULE  */
  YYSYMBOL_LOGIC_BLOCK = 142,              /* LOGIC_BLOCK  */
  YYSYMBOL_TOP_LEVEL_STATEMENT_LIST_RULE = 143, /* TOP_LEVEL_STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_BLOCK_RULE = 144,     /* STATEMENT_BLOCK_RULE  */
  YYSYMBOL_STATEMENT_LIST_RULE = 145,      /* STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_RULE = 146,           /* STATEMENT_RULE  */
  YYSYMBOL_EXECUTABLE_STATEMENT_RULE = 147, /* EXECUTABLE_STATEMENT_RULE  */
  YYSYMBOL_RETURN_STATEMENT = 148,         /* RETURN_STATEMENT  */
  YYSYMBOL_INFER_STATEMENT = 149,          /* INFER_STATEMENT  */
  YYSYMBOL_TENSOR_DECLARATION = 150,       /* TENSOR_DECLARATION  */
  YYSYMBOL_TENSOR_INITIALIZER = 151,       /* TENSOR_INITIALIZER  */
  YYSYMBOL_TENSOR_VALUES = 152,            /* TENSOR_VALUES  */
  YYSYMBOL_TENSOR_NUMBER = 153,            /* TENSOR_NUMBER  */
  YYSYMBOL_MODEL_DECLARATION = 154,        /* MODEL_DECLARATION  */
  YYSYMBOL_155_1 = 155,                    /* $@1  */
  YYSYMBOL_MODEL_FIELD_LIST = 156,         /* MODEL_FIELD_LIST  */
  YYSYMBOL_MODEL_FIELD = 157,              /* MODEL_FIELD  */
  YYSYMBOL_BACKEND_LIST = 158,             /* BACKEND_LIST  */
  YYSYMBOL_GREENAI_CONTRACT = 159,         /* GREENAI_CONTRACT  */
  YYSYMBOL_160_2 = 160,                    /* $@2  */
  YYSYMBOL_CONTRACT_FIELD_LIST = 161,      /* CONTRACT_FIELD_LIST  */
  YYSYMBOL_CONTRACT_FIELD = 162,           /* CONTRACT_FIELD  */
  YYSYMBOL_BOUNDARY_LIST = 163,            /* BOUNDARY_LIST  */
  YYSYMBOL_GREENAI_MEASUREMENT = 164,      /* GREENAI_MEASUREMENT  */
  YYSYMBOL_165_3 = 165,                    /* $@3  */
  YYSYMBOL_MEASURE_FIELD_LIST = 166,       /* MEASURE_FIELD_LIST  */
  YYSYMBOL_MEASURE_FIELD = 167,            /* MEASURE_FIELD  */
  YYSYMBOL_C3ECO_DECLARATION = 168,        /* C3ECO_DECLARATION  */
  YYSYMBOL_169_4 = 169,                    /* $@4  */
  YYSYMBOL_170_5 = 170,                    /* $@5  */
  YYSYMBOL_171_6 = 171,                    /* $@6  */
  YYSYMBOL_172_7 = 172,                    /* $@7  */
  YYSYMBOL_173_8 = 173,                    /* $@8  */
  YYSYMBOL_174_9 = 174,                    /* $@9  */
  YYSYMBOL_175_10 = 175,                   /* $@10  */
  YYSYMBOL_176_11 = 176,                   /* $@11  */
  YYSYMBOL_177_12 = 177,                   /* $@12  */
  YYSYMBOL_178_13 = 178,                   /* $@13  */
  YYSYMBOL_179_14 = 179,                   /* $@14  */
  YYSYMBOL_C3ECO_FIELD_LIST = 180,         /* C3ECO_FIELD_LIST  */
  YYSYMBOL_C3ECO_FIELD = 181,              /* C3ECO_FIELD  */
  YYSYMBOL_C3ECO_FIELD_NAME = 182,         /* C3ECO_FIELD_NAME  */
  YYSYMBOL_C3ECO_IDENTIFIER_VALUE = 183,   /* C3ECO_IDENTIFIER_VALUE  */
  YYSYMBOL_FORMAT_NAME = 184,              /* FORMAT_NAME  */
  YYSYMBOL_PRECISION_NAME = 185,           /* PRECISION_NAME  */
  YYSYMBOL_BACKEND_NAME = 186,             /* BACKEND_NAME  */
  YYSYMBOL_MQ_NAME = 187,                  /* MQ_NAME  */
  YYSYMBOL_DQ_NAME = 188,                  /* DQ_NAME  */
  YYSYMBOL_BOUNDARY_NAME = 189,            /* BOUNDARY_NAME  */
  YYSYMBOL_AI_INFER_RULE = 190,            /* AI_INFER_RULE  */
  YYSYMBOL_GREENAI_REPORT_RULE = 191,      /* GREENAI_REPORT_RULE  */
  YYSYMBOL_EXPRESSION_RULE = 192,          /* EXPRESSION_RULE  */
  YYSYMBOL_EXPRESSION_LIST_OPT = 193,      /* EXPRESSION_LIST_OPT  */
  YYSYMBOL_EXPRESSION_LIST_RULE = 194,     /* EXPRESSION_LIST_RULE  */
  YYSYMBOL_VARIABLE_RULE = 195,            /* VARIABLE_RULE  */
  YYSYMBOL_READ_VARIABLE_LIST_RULE = 196,  /* READ_VARIABLE_LIST_RULE  */
  YYSYMBOL_PRINT_VARIABLE_LIST_RULE = 197  /* PRINT_VARIABLE_LIST_RULE  */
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

#line 525 "parser.tab.cc"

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
#define YYLAST   831

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  127
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  71
/* YYNRULES -- Number of rules.  */
#define YYNRULES  229
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  468

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   365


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
     119,   120,    16,    14,   121,    15,   118,    17,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   126,   117,
       2,     4,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   122,     2,   123,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   124,     2,   125,     2,     2,     2,     2,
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
     111,   112,   113,   114,   115,   116
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   278,   278,   303,   304,   305,   306,   308,   324,   340,
     362,   363,   366,   367,   370,   371,   373,   377,   378,   381,
     382,   384,   384,   384,   384,   384,   384,   386,   389,   390,
     391,   392,   393,   402,   404,   405,   406,   408,   409,   412,
     413,   416,   417,   418,   419,   420,   421,   422,   423,   424,
     425,   426,   427,   428,   429,   430,   431,   432,   433,   434,
     435,   436,   437,   438,   439,   440,   443,   444,   447,   448,
     450,   470,   471,   472,   473,   474,   478,   479,   480,   481,
     483,   483,   484,   484,   485,   485,   485,   485,   485,   485,
     485,   485,   485,   485,   486,   486,   488,   488,   489,   489,
     490,   490,   490,   490,   490,   490,   490,   490,   490,   490,
     490,   491,   491,   493,   493,   494,   494,   495,   495,   498,
     498,   499,   499,   500,   500,   501,   501,   502,   502,   503,
     503,   504,   504,   505,   505,   506,   506,   507,   507,   508,
     508,   509,   509,   511,   512,   513,   514,   515,   516,   518,
     519,   520,   521,   522,   523,   526,   527,   528,   529,   530,
     531,   532,   534,   534,   534,   534,   534,   535,   535,   535,
     535,   535,   535,   535,   536,   536,   536,   536,   536,   536,
     536,   536,   537,   537,   537,   537,   538,   538,   538,   538,
     539,   539,   539,   539,   539,   539,   541,   550,   560,   561,
     562,   563,   564,   565,   566,   567,   568,   569,   570,   571,
     572,   573,   589,   590,   591,   592,   603,   604,   605,   606,
     609,   610,   613,   614,   617,   618,   621,   622,   625,   626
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
  "RETURN_STATEMENT", "INFER_STATEMENT", "TENSOR_DECLARATION",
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

#define YYPACT_NINF (-306)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -306,     7,   197,  -306,  -306,  -306,  -306,  -306,  -306,  -306,
      -5,    -5,    -5,  -306,  -306,  -306,   153,     5,  -104,  -306,
     -84,   -66,   -31,   442,   -58,   -49,   -26,  -306,  -306,   125,
    -306,   131,    40,   554,  -306,     3,    58,    75,  -306,  -306,
     183,   554,   204,   114,   554,   554,   153,   485,   128,  -306,
    -306,   247,   282,   289,   291,   293,   295,   299,   300,   313,
     315,   336,   339,   350,   365,   366,   369,  -306,   554,   373,
     159,  -306,   511,  -306,  -306,  -306,  -306,  -306,  -306,  -306,
    -306,  -306,   176,   198,   241,   355,  -306,   367,   371,  -306,
    -306,  -306,   -62,  -306,  -306,   554,   554,  -306,   343,   383,
     283,  -306,  -111,   754,     6,   -24,  -306,    32,   414,    32,
     399,  -306,   255,  -306,   301,   310,   332,   348,   358,   304,
     127,   363,   364,   370,   372,   374,   375,   379,   384,   387,
     191,   307,   302,  -306,  -306,  -306,  -306,  -306,  -306,   554,
     554,   554,   554,   554,   554,   554,   554,   554,   554,   554,
     554,   554,  -306,   554,   351,   385,   754,   392,   368,    60,
     404,   406,  -306,   183,  -306,   554,   554,  -306,  -306,   554,
     461,   376,  -306,  -306,  -306,  -306,  -306,  -306,   509,  -306,
    -306,  -306,  -306,  -306,  -306,  -306,   521,  -306,  -306,  -306,
    -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,
     787,   813,   338,   338,   463,   463,   463,   463,   148,   148,
    -306,  -306,  -306,   272,  -306,   519,  -306,   554,  -306,   530,
     554,  -306,   754,   290,    74,   427,   153,  -306,  -306,  -306,
    -306,  -306,   436,   553,  -306,  -306,  -306,  -306,  -306,  -306,
    -306,  -306,  -306,  -306,   435,   754,   443,   133,  -306,   554,
    -306,   445,   153,   685,    36,   541,   547,    35,   115,   441,
     450,   555,   556,   574,   587,   602,   603,   625,   633,   648,
    -306,   552,   554,    13,   427,   456,   560,   561,   127,   576,
     580,   342,   142,   573,   493,  -306,   590,   599,   605,   254,
     326,   352,   512,   607,   609,   606,   557,   520,  -306,  -306,
    -306,  -306,  -306,  -306,  -306,   523,  -306,   676,   524,   138,
     526,  -306,   608,   617,    30,  -306,   527,   533,   534,   536,
     538,   542,   559,   562,   565,   550,   164,   554,  -306,  -306,
    -306,  -306,  -306,  -306,  -306,   567,   569,   572,   575,   585,
     588,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,    14,
    -306,   592,   594,   646,  -306,   659,   597,   598,  -306,  -306,
    -306,  -306,  -306,  -306,    37,  -306,  -306,  -306,  -306,  -306,
     600,  -306,  -306,  -306,  -306,   601,   650,   604,   612,   613,
     614,  -306,  -306,   615,  -306,   616,   627,   628,   630,  -306,
    -306,  -306,   631,  -306,  -306,  -306,  -306,   634,   635,  -306,
     636,   637,   250,  -306,  -306,  -306,   117,  -306,  -306,  -306,
    -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,   554,    32,
    -306,  -306,  -306,  -306,  -306,  -306,  -306,   342,  -306,  -306,
     653,   654,  -306,  -306,  -306,   254,  -306,  -306,   638,  -306,
    -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,
    -306,  -306,  -306,  -306,  -306,   294,  -306,   212,  -306,  -306,
     639,   640,  -306,  -306,  -306,  -306,  -306,  -306
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       3,     0,     0,     1,    21,    22,    24,    25,    26,    23,
       0,     0,     0,     4,     5,     6,    15,    32,     0,    10,
       0,     0,    12,     0,     0,    30,    27,    20,     7,     0,
       8,     0,     0,     0,   217,   224,     0,     0,   215,   216,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   218,
     219,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    65,     0,     0,
       0,     2,    33,    51,    35,    47,    46,    42,    41,    43,
      44,    45,     0,     0,     0,   214,    19,     0,     0,    11,
      13,     9,   224,   211,   214,   221,     0,    64,     0,     0,
     224,   227,     0,   229,     0,     0,    60,     0,   214,     0,
       0,    67,     0,    48,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    38,    39,    14,    34,    63,    62,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    49,     0,     0,    28,   223,     0,   220,     0,
       0,     0,    59,     0,    61,     0,     0,    57,    56,     0,
      52,     0,    66,    80,    96,   123,   127,   113,     0,   173,
     167,   169,   170,   171,   168,   172,     0,   119,   121,   125,
     129,   131,   133,   135,   137,   139,   212,    40,    36,    37,
     209,   210,   207,   208,   203,   204,   205,   206,   198,   199,
     200,   201,   202,     0,    31,     0,   213,     0,   225,     0,
       0,   226,   228,     0,     0,     0,    18,    83,    99,   142,
     142,   116,     0,    71,   142,   142,   142,   142,   142,   142,
     142,   142,   142,    50,     0,   222,     0,     0,    58,     0,
      53,     0,    17,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      29,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    82,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    98,   149,
     152,   153,   154,   150,   151,     0,   141,     0,     0,     0,
       0,   115,     0,     0,     0,    70,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    54,    16,
     162,   163,   164,   165,   166,     0,     0,     0,     0,     0,
       0,   174,   175,   176,   177,   178,   179,   180,   181,     0,
      95,     0,     0,     0,    81,     0,     0,     0,   194,   195,
     191,   190,   192,   193,     0,   112,   182,   183,   184,   185,
       0,   186,   187,   188,   189,     0,     0,     0,     0,     0,
       0,    97,   124,     0,   155,     0,     0,     0,     0,   160,
     161,   159,     0,   157,   158,   156,   128,     0,     0,   114,
       0,     0,     0,    76,    77,    73,     0,    74,   120,   122,
     126,   130,   132,   134,   136,   138,   140,   196,     0,     0,
      84,    85,    86,    87,    88,    89,    90,     0,    91,    92,
       0,     0,   100,   101,   102,     0,   103,   104,     0,   106,
     107,   109,   110,   143,   145,   146,   147,   148,   144,   118,
     117,    69,    68,    78,    79,     0,    72,     0,    55,    94,
       0,     0,   111,   105,    75,   197,    93,   108
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -306,  -306,  -306,  -306,  -306,  -306,   280,  -306,  -306,  -306,
    -306,   468,   661,   -11,  -306,  -306,  -306,  -106,  -306,   584,
     -19,  -306,  -306,  -306,  -306,  -306,   267,  -306,  -306,  -306,
    -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,
    -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,  -306,
    -306,  -306,  -306,   577,  -306,  -306,  -306,  -306,   446,   296,
     418,   460,  -305,  -306,  -306,   -33,  -306,  -306,    -8,  -306,
    -306
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    13,    14,    15,    20,    32,    23,    70,
     251,    16,    17,    18,    26,    71,    72,    73,   132,   133,
     134,    75,    76,    77,   260,   406,   407,    78,   227,   253,
     285,   349,    79,   228,   254,   298,   364,    80,   231,   257,
     311,    81,   234,   235,   229,   236,   230,   237,   238,   239,
     240,   241,   242,   255,   306,   307,   392,   335,   186,   350,
     370,   375,   365,    82,    83,    84,   157,   158,    94,   102,
     104
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      93,   168,   395,   170,    74,    24,   162,     3,   103,   166,
     163,   107,   109,    27,   112,    85,    19,    31,   139,   140,
     141,   142,   143,   144,   145,   146,    25,   147,   148,   149,
     150,   151,   101,    28,    29,   130,   108,   139,   140,   141,
     142,   143,   144,   145,   146,   402,   147,   148,   149,   150,
     151,    30,    29,   136,   403,   404,   309,    95,   131,    86,
      96,    85,   156,   159,    85,   139,   140,   141,   142,   143,
     144,   145,   146,    87,   147,   148,   149,   150,   151,   139,
     140,   141,   142,   143,   144,   145,   146,    29,   147,   148,
     149,   150,   151,   167,   286,    88,   287,   288,   289,   290,
     291,   292,   293,   294,   295,   296,   200,   201,   202,   203,
     204,   205,   206,   207,   208,   209,   210,   211,   212,   250,
     213,   131,    95,   164,    85,    96,   312,   165,   313,    97,
     462,   426,   222,   223,   327,   427,   224,    69,   139,   140,
     141,   142,   143,   144,   145,   146,    89,   147,   148,   149,
     150,   151,    90,   405,   434,   221,    69,    91,   435,   397,
     310,   297,   398,   179,   149,   150,   151,   328,   329,   139,
     140,   141,   142,   143,   144,   145,   146,    98,   147,   148,
     149,   150,   151,   218,   245,   351,   352,   247,     4,     5,
       6,     7,     8,     9,    99,   249,   139,   140,   141,   142,
     143,   144,   145,   146,   100,   147,   148,   149,   150,   151,
     180,   181,   182,   183,   184,   185,   273,   139,   140,   141,
     142,   143,   144,   145,   146,   105,   147,   148,   149,   150,
     151,   106,     4,     5,     6,     7,     8,     9,   455,   326,
     456,    24,    10,    11,    12,   113,   139,   140,   141,   142,
     143,   144,   145,   146,   272,   147,   148,   149,   150,   151,
     139,   140,   141,   142,   143,   144,   145,   146,   114,   147,
     148,   149,   150,   151,   453,   454,   135,   139,   140,   141,
     142,   143,   144,   145,   146,   418,   147,   148,   149,   150,
     151,    21,    22,   137,   419,   139,   140,   141,   142,   143,
     144,   145,   146,   115,   147,   148,   149,   150,   151,   402,
     116,   196,   117,   458,   118,   138,   119,    33,   403,   404,
     120,   121,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,   465,    44,   122,    45,   123,     4,     5,     6,
       7,     8,     9,    47,    48,    49,    50,   143,   144,   145,
     146,    51,   147,   148,   149,   150,   151,   124,   152,   153,
     125,    52,    53,   160,    54,   358,   359,   360,   361,   362,
     363,   126,   172,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,   457,   127,   128,    33,   243,
     129,   154,   155,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,   161,    44,    96,    45,   248,     4,     5,
       6,     7,     8,     9,    47,    48,    49,    50,   169,    67,
     171,    68,    51,   178,   197,   173,    69,   198,   366,   367,
     368,   369,    52,    53,   174,    54,   341,   342,   343,   344,
     345,   346,   347,   348,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,   175,    33,   371,   372,
     373,   374,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,   176,    44,   214,    45,    46,   147,   148,   149,
     150,   151,   177,    47,    48,    49,    50,   187,   188,   217,
      67,    51,    68,   225,   189,   226,   190,    69,   191,   192,
      33,    52,    53,   193,    54,    34,    92,   215,   194,    38,
      39,   195,   216,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,   219,    33,   220,    49,    50,
     232,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,   233,    44,   244,    45,   330,   331,   332,   333,   334,
     246,    69,    47,    48,    49,    50,   258,   259,   270,    67,
      51,    68,   299,   314,   271,   274,    69,   315,   299,    33,
      52,    53,   325,    54,    34,    92,   299,   299,    38,    39,
     336,   337,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,   353,   299,   339,    49,    50,   300,
     340,   301,   111,   302,    68,   300,   303,   301,   299,   302,
     354,   355,   303,   300,   300,   301,   301,   302,   302,   356,
     303,   303,   376,   299,   299,   357,   379,   380,    67,   400,
      68,   377,   300,   378,   301,    69,   302,   381,   401,   303,
     382,   396,   304,   399,   408,   300,   299,   301,   304,   302,
     409,   410,   303,   411,   299,   412,   304,   304,   430,   413,
     300,   300,   301,   301,   302,   302,   305,   303,   303,   299,
     417,   431,   308,    68,   438,   304,   414,   460,   461,   415,
     316,   317,   416,   300,   420,   301,   421,   302,   304,   422,
     303,   300,   423,   301,   252,   302,   383,   384,   303,   318,
     385,   386,   424,   304,   304,   425,   300,   110,   301,   428,
     302,   429,   319,   303,   432,   433,   199,   436,   437,   387,
     388,   439,   464,   459,   338,   393,   304,   320,   321,   440,
     441,   442,   443,   444,   304,   275,   276,   277,   278,   279,
     280,   281,   282,   283,   445,   446,   389,   447,   448,   304,
     322,   449,   450,   451,   452,   463,   466,   467,   323,   139,
     140,   141,   142,   143,   144,   145,   146,   394,   147,   148,
     149,   150,   151,   324,     0,     0,     0,   390,   366,   367,
     368,   369,   371,   372,   373,   374,   391,   358,   359,   360,
     361,   362,   363,   140,   141,   142,   143,   144,   145,   146,
       0,   147,   148,   149,   150,   151,     0,   256,     0,     0,
     284,   261,   262,   263,   264,   265,   266,   267,   268,   269,
     141,   142,   143,   144,   145,   146,     0,   147,   148,   149,
     150,   151
};

static const yytype_int16 yycheck[] =
{
      33,   107,   307,   109,    23,    16,   117,     0,    41,    33,
     121,    44,    45,   117,    47,    23,    21,    48,     5,     6,
       7,     8,     9,    10,    11,    12,    21,    14,    15,    16,
      17,    18,    40,   117,   118,    68,    44,     5,     6,     7,
       8,     9,    10,    11,    12,    15,    14,    15,    16,    17,
      18,   117,   118,    72,    24,    25,    21,   119,    69,   117,
     122,    69,    95,    96,    72,     5,     6,     7,     8,     9,
      10,    11,    12,   122,    14,    15,    16,    17,    18,     5,
       6,     7,     8,     9,    10,    11,    12,   118,    14,    15,
      16,    17,    18,   117,    58,   121,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,   139,   140,   141,   142,
     143,   144,   145,   146,   147,   148,   149,   150,   151,   225,
     153,   132,   119,   117,   132,   122,    11,   121,    13,   126,
     435,   117,   165,   166,   121,   121,   169,   124,     5,     6,
       7,     8,     9,    10,    11,    12,    21,    14,    15,    16,
      17,    18,    21,   123,   117,   163,   124,   117,   121,    21,
     125,   125,    24,    36,    16,    17,    18,   273,   274,     5,
       6,     7,     8,     9,    10,    11,    12,   119,    14,    15,
      16,    17,    18,   123,   217,    43,    44,   220,    35,    36,
      37,    38,    39,    40,   119,   121,     5,     6,     7,     8,
       9,    10,    11,    12,    21,    14,    15,    16,    17,    18,
      83,    84,    85,    86,    87,    88,   249,     5,     6,     7,
       8,     9,    10,    11,    12,    21,    14,    15,    16,    17,
      18,   117,    35,    36,    37,    38,    39,    40,   121,   272,
     123,   252,    45,    46,    47,   117,     5,     6,     7,     8,
       9,    10,    11,    12,   121,    14,    15,    16,    17,    18,
       5,     6,     7,     8,     9,    10,    11,    12,    21,    14,
      15,    16,    17,    18,    24,    25,   117,     5,     6,     7,
       8,     9,    10,    11,    12,   121,    14,    15,    16,    17,
      18,    11,    12,   117,   327,     5,     6,     7,     8,     9,
      10,    11,    12,    21,    14,    15,    16,    17,    18,    15,
      21,   120,    21,   419,    21,   117,    21,    15,    24,    25,
      21,    21,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,   120,    31,    21,    33,    21,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,     9,    10,    11,
      12,    49,    14,    15,    16,    17,    18,    21,   117,     4,
      21,    59,    60,    20,    62,   111,   112,   113,   114,   115,
     116,    21,   117,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,   418,    21,    21,    15,   117,
      21,    24,    21,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    20,    31,   122,    33,   117,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,     4,   117,
      21,   119,    49,   119,   117,   124,   124,   125,   102,   103,
     104,   105,    59,    60,   124,    62,    94,    95,    96,    97,
      98,    99,   100,   101,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,   124,    15,   106,   107,
     108,   109,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,   124,    31,   123,    33,    34,    14,    15,    16,
      17,    18,   124,    41,    42,    43,    44,   124,   124,   121,
     117,    49,   119,    32,   124,   119,   124,   124,   124,   124,
      15,    59,    60,   124,    62,    20,    21,   122,   124,    24,
      25,   124,   120,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,   121,    15,   121,    43,    44,
      21,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    20,    31,    24,    33,    89,    90,    91,    92,    93,
      20,   124,    41,    42,    43,    44,   120,     4,   123,   117,
      49,   119,    21,   122,   121,   120,   124,   117,    21,    15,
      59,    60,    20,    62,    20,    21,    21,    21,    24,    25,
      20,    20,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    21,    21,    20,    43,    44,    58,
      20,    60,   117,    62,   119,    58,    65,    60,    21,    62,
     117,    21,    65,    58,    58,    60,    60,    62,    62,    20,
      65,    65,   110,    21,    21,    20,    20,    70,   117,    21,
     119,    24,    58,    24,    60,   124,    62,   117,    21,    65,
     117,   117,   101,   117,   117,    58,    21,    60,   101,    62,
     117,   117,    65,   117,    21,   117,   101,   101,    12,   117,
      58,    58,    60,    60,    62,    62,   125,    65,    65,    21,
     120,    12,   125,   119,    24,   101,   117,    24,    24,   117,
     125,   125,   117,    58,   117,    60,   117,    62,   101,   117,
      65,    58,   117,    60,   226,    62,    20,    21,    65,   125,
      24,    25,   117,   101,   101,   117,    58,    46,    60,   117,
      62,   117,   125,    65,   117,   117,   132,   117,   117,    43,
      44,   117,   455,   427,   278,   307,   101,   125,   125,   117,
     117,   117,   117,   117,   101,    50,    51,    52,    53,    54,
      55,    56,    57,    58,   117,   117,    70,   117,   117,   101,
     125,   117,   117,   117,   117,   117,   117,   117,   125,     5,
       6,     7,     8,     9,    10,    11,    12,   307,    14,    15,
      16,    17,    18,   125,    -1,    -1,    -1,   101,   102,   103,
     104,   105,   106,   107,   108,   109,   110,   111,   112,   113,
     114,   115,   116,     6,     7,     8,     9,    10,    11,    12,
      -1,    14,    15,    16,    17,    18,    -1,   230,    -1,    -1,
     125,   234,   235,   236,   237,   238,   239,   240,   241,   242,
       7,     8,     9,    10,    11,    12,    -1,    14,    15,    16,
      17,    18
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   128,   129,     0,    35,    36,    37,    38,    39,    40,
      45,    46,    47,   130,   131,   132,   138,   139,   140,    21,
     133,   133,   133,   135,   140,    21,   141,   117,   117,   118,
     117,    48,   134,    15,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    31,    33,    34,    41,    42,    43,
      44,    49,    59,    60,    62,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,   117,   119,   124,
     136,   142,   143,   144,   147,   148,   149,   150,   154,   159,
     164,   168,   190,   191,   192,   195,   117,   122,   121,    21,
      21,   117,    21,   192,   195,   119,   122,   126,   119,   119,
      21,   195,   196,   192,   197,    21,   117,   192,   195,   192,
     139,   117,   192,   117,    21,    21,    21,    21,    21,    21,
      21,    21,    21,    21,    21,    21,    21,    21,    21,    21,
     192,   140,   145,   146,   147,   117,   147,   117,   117,     5,
       6,     7,     8,     9,    10,    11,    12,    14,    15,    16,
      17,    18,   117,     4,    24,    21,   192,   193,   194,   192,
      20,    20,   117,   121,   117,   121,    33,   117,   144,     4,
     144,    21,   117,   124,   124,   124,   124,   124,   119,    36,
      83,    84,    85,    86,    87,    88,   185,   124,   124,   124,
     124,   124,   124,   124,   124,   124,   120,   117,   125,   146,
     192,   192,   192,   192,   192,   192,   192,   192,   192,   192,
     192,   192,   192,   192,   123,   122,   120,   121,   123,   121,
     121,   195,   192,   192,   192,    32,   119,   155,   160,   171,
     173,   165,    21,    20,   169,   170,   172,   174,   175,   176,
     177,   178,   179,   117,    24,   192,    20,   192,   117,   121,
     144,   137,   138,   156,   161,   180,   180,   166,   120,     4,
     151,   180,   180,   180,   180,   180,   180,   180,   180,   180,
     123,   121,   121,   192,   120,    50,    51,    52,    53,    54,
      55,    56,    57,    58,   125,   157,    58,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,   125,   162,    21,
      58,    60,    62,    65,   101,   125,   181,   182,   125,    21,
     125,   167,    11,    13,   122,   117,   125,   125,   125,   125,
     125,   125,   125,   125,   125,    20,   192,   121,   144,   144,
      89,    90,    91,    92,    93,   184,    20,    20,   185,    20,
      20,    94,    95,    96,    97,    98,    99,   100,   101,   158,
     186,    43,    44,    21,   117,    21,    20,    20,   111,   112,
     113,   114,   115,   116,   163,   189,   102,   103,   104,   105,
     187,   106,   107,   108,   109,   188,   110,    24,    24,    20,
      70,   117,   117,    20,    21,    24,    25,    43,    44,    70,
     101,   110,   183,   187,   188,   189,   117,    21,    24,   117,
      21,    21,    15,    24,    25,   123,   152,   153,   117,   117,
     117,   117,   117,   117,   117,   117,   117,   120,   121,   192,
     117,   117,   117,   117,   117,   117,   117,   121,   117,   117,
      12,    12,   117,   117,   117,   121,   117,   117,    24,   117,
     117,   117,   117,   117,   117,   117,   117,   117,   117,   117,
     117,   117,   117,    24,    25,   121,   123,   192,   144,   186,
      24,    24,   189,   117,   153,   120,   117,   117
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   127,   128,   129,   129,   129,   129,   130,   131,   132,
     133,   133,   134,   134,   135,   135,   136,   137,   137,   138,
     138,   139,   139,   139,   139,   139,   139,   140,   141,   141,
     141,   141,   141,   142,   143,   143,   144,   145,   145,   146,
     146,   147,   147,   147,   147,   147,   147,   147,   147,   147,
     147,   147,   147,   147,   147,   147,   147,   147,   147,   147,
     147,   147,   147,   147,   147,   147,   148,   148,   149,   149,
     150,   151,   151,   151,   152,   152,   153,   153,   153,   153,
     155,   154,   156,   156,   157,   157,   157,   157,   157,   157,
     157,   157,   157,   157,   158,   158,   160,   159,   161,   161,
     162,   162,   162,   162,   162,   162,   162,   162,   162,   162,
     162,   163,   163,   165,   164,   166,   166,   167,   167,   169,
     168,   170,   168,   171,   168,   172,   168,   173,   168,   174,
     168,   175,   168,   176,   168,   177,   168,   178,   168,   179,
     168,   180,   180,   181,   181,   181,   181,   181,   181,   182,
     182,   182,   182,   182,   182,   183,   183,   183,   183,   183,
     183,   183,   184,   184,   184,   184,   184,   185,   185,   185,
     185,   185,   185,   185,   186,   186,   186,   186,   186,   186,
     186,   186,   187,   187,   187,   187,   188,   188,   188,   188,
     189,   189,   189,   189,   189,   189,   190,   191,   192,   192,
     192,   192,   192,   192,   192,   192,   192,   192,   192,   192,
     192,   192,   192,   192,   192,   192,   192,   192,   192,   192,
     193,   193,   194,   194,   195,   195,   196,   196,   197,   197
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
       2,     3,     2,     2,     2,     1,     3,     2,     8,     8,
       6,     0,     4,     3,     1,     3,     1,     1,     2,     2,
       0,     7,     2,     0,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     5,     3,     1,     0,     7,     2,     0,
       3,     3,     3,     3,     3,     4,     3,     3,     5,     3,
       3,     3,     1,     0,     7,     2,     0,     3,     3,     0,
       7,     0,     7,     0,     7,     0,     7,     0,     7,     0,
       7,     0,     7,     0,     7,     0,     7,     0,     7,     0,
       7,     2,     0,     3,     3,     3,     3,     3,     3,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     8,    10,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     2,     3,     4,     1,     1,     1,     1,     1,     1,
       1,     0,     3,     1,     1,     4,     3,     1,     3,     1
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
#line 279 "scanner_parser/parser.yy"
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
#line 2039 "parser.tab.cc"
    break;

  case 3: /* MODULE_PREAMBLE_RULE: %empty  */
#line 303 "scanner_parser/parser.yy"
             { shorthand_ensure_module_preamble((yyloc)); }
#line 2045 "parser.tab.cc"
    break;

  case 7: /* PACKAGE_DECLARATION: PACKAGE MODULE_PATH ';'  */
#line 309 "scanner_parser/parser.yy"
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
#line 2064 "parser.tab.cc"
    break;

  case 8: /* MODULE_DECLARATION: MODULE MODULE_PATH ';'  */
#line 325 "scanner_parser/parser.yy"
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
#line 2083 "parser.tab.cc"
    break;

  case 9: /* IMPORT_DECLARATION: IMPORT MODULE_PATH IMPORT_ALIAS_OPT ';'  */
#line 341 "scanner_parser/parser.yy"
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
#line 2107 "parser.tab.cc"
    break;

  case 10: /* MODULE_PATH: IDENTIFIER  */
#line 362 "scanner_parser/parser.yy"
                 { current_module_path = string((yyvsp[0].string_val)); }
#line 2113 "parser.tab.cc"
    break;

  case 11: /* MODULE_PATH: MODULE_PATH '.' IDENTIFIER  */
#line 363 "scanner_parser/parser.yy"
                                 { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2119 "parser.tab.cc"
    break;

  case 12: /* IMPORT_ALIAS_OPT: %empty  */
#line 366 "scanner_parser/parser.yy"
             { current_import_alias.clear(); }
#line 2125 "parser.tab.cc"
    break;

  case 13: /* IMPORT_ALIAS_OPT: AS IDENTIFIER  */
#line 367 "scanner_parser/parser.yy"
                    { current_import_alias = string((yyvsp[0].string_val)); }
#line 2131 "parser.tab.cc"
    break;

  case 14: /* FUNCTION_LIST_RULE: FUNCTION_LIST_RULE FUNCTION_RULE ';'  */
#line 370 "scanner_parser/parser.yy"
                                           { (yyval.functions)=(yyvsp[-2].functions); (yyval.functions)->push_back((yyvsp[-1].function)); located((yyval.functions), (yyloc)); }
#line 2137 "parser.tab.cc"
    break;

  case 15: /* FUNCTION_LIST_RULE: %empty  */
#line 371 "scanner_parser/parser.yy"
             { (yyval.functions)=located(new AST_FUNCTION_LIST_RULE(), (yyloc)); }
#line 2143 "parser.tab.cc"
    break;

  case 16: /* FUNCTION_RULE: DEF ShortType IDENTIFIER '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 374 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE((yyvsp[-5].type),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2149 "parser.tab.cc"
    break;

  case 17: /* FUNCTION_PARAMETER_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE  */
#line 377 "scanner_parser/parser.yy"
                                      { (yyval.decl_block)=(yyvsp[0].decl_block); }
#line 2155 "parser.tab.cc"
    break;

  case 18: /* FUNCTION_PARAMETER_LIST_RULE: %empty  */
#line 378 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2161 "parser.tab.cc"
    break;

  case 19: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE DECLARATION_STATEMENT_RULE ';'  */
#line 381 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back((yyvsp[-1].decl_block)); located((yyval.decl_block), (yyloc)); }
#line 2167 "parser.tab.cc"
    break;

  case 20: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 382 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=(yyvsp[-1].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2173 "parser.tab.cc"
    break;

  case 21: /* ShortType: INT  */
#line 384 "scanner_parser/parser.yy"
               {(yyval.type)=ShortType::Int;}
#line 2179 "parser.tab.cc"
    break;

  case 22: /* ShortType: FLOAT  */
#line 384 "scanner_parser/parser.yy"
                                            {(yyval.type)=ShortType::Float;}
#line 2185 "parser.tab.cc"
    break;

  case 23: /* ShortType: DOUBLE  */
#line 384 "scanner_parser/parser.yy"
                                                                            {(yyval.type)=ShortType::Float;}
#line 2191 "parser.tab.cc"
    break;

  case 24: /* ShortType: STRING  */
#line 384 "scanner_parser/parser.yy"
                                                                                                            {(yyval.type)=ShortType::String;}
#line 2197 "parser.tab.cc"
    break;

  case 25: /* ShortType: VOID  */
#line 384 "scanner_parser/parser.yy"
                                                                                                                                           {(yyval.type)=ShortType::Void;}
#line 2203 "parser.tab.cc"
    break;

  case 26: /* ShortType: BOOL  */
#line 384 "scanner_parser/parser.yy"
                                                                                                                                                                        {(yyval.type)=ShortType::Boolean;}
#line 2209 "parser.tab.cc"
    break;

  case 27: /* DECLARATION_STATEMENT_RULE: ShortType DECLARATION_VARIABLE_LIST_RULE  */
#line 386 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setType((yyvsp[-1].type)); located((yyval.decl_block), (yyloc)); }
#line 2215 "parser.tab.cc"
    break;

  case 28: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER  */
#line 389 "scanner_parser/parser.yy"
                                                    { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2221 "parser.tab.cc"
    break;

  case 29: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER '[' INT_LITERAL ']'  */
#line 390 "scanner_parser/parser.yy"
                                                                        { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; (yyval.decl_block)=(yyvsp[-5].decl_block); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); located((yyval.decl_block), (yyloc)); }
#line 2227 "parser.tab.cc"
    break;

  case 30: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER  */
#line 391 "scanner_parser/parser.yy"
                 { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); }
#line 2233 "parser.tab.cc"
    break;

  case 31: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER '[' INT_LITERAL ']'  */
#line 392 "scanner_parser/parser.yy"
                                     { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); }
#line 2239 "parser.tab.cc"
    break;

  case 32: /* DECLARATION_VARIABLE_LIST_RULE: %empty  */
#line 393 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2245 "parser.tab.cc"
    break;

  case 33: /* LOGIC_BLOCK: TOP_LEVEL_STATEMENT_LIST_RULE  */
#line 402 "scanner_parser/parser.yy"
                                           { (yyval.code_block)=located(new AST_LOGIC_BLOCK((yyvsp[0].block_statement)), (yyloc)); }
#line 2251 "parser.tab.cc"
    break;

  case 34: /* TOP_LEVEL_STATEMENT_LIST_RULE: TOP_LEVEL_STATEMENT_LIST_RULE EXECUTABLE_STATEMENT_RULE  */
#line 404 "scanner_parser/parser.yy"
                                                              { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2257 "parser.tab.cc"
    break;

  case 35: /* TOP_LEVEL_STATEMENT_LIST_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 405 "scanner_parser/parser.yy"
                                { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2263 "parser.tab.cc"
    break;

  case 36: /* STATEMENT_BLOCK_RULE: '{' STATEMENT_LIST_RULE '}'  */
#line 406 "scanner_parser/parser.yy"
                                                  { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->setLexicalScope(true); located((yyval.block_statement), (yyloc)); }
#line 2269 "parser.tab.cc"
    break;

  case 37: /* STATEMENT_LIST_RULE: STATEMENT_LIST_RULE STATEMENT_RULE  */
#line 408 "scanner_parser/parser.yy"
                                         { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2275 "parser.tab.cc"
    break;

  case 38: /* STATEMENT_LIST_RULE: STATEMENT_RULE  */
#line 409 "scanner_parser/parser.yy"
                     { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2281 "parser.tab.cc"
    break;

  case 39: /* STATEMENT_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 412 "scanner_parser/parser.yy"
                                { (yyval.statement)=(yyvsp[0].statement); }
#line 2287 "parser.tab.cc"
    break;

  case 40: /* STATEMENT_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 413 "scanner_parser/parser.yy"
                                     { (yyval.statement)=(yyvsp[-1].decl_block); located((yyval.statement), (yyloc)); }
#line 2293 "parser.tab.cc"
    break;

  case 41: /* EXECUTABLE_STATEMENT_RULE: MODEL_DECLARATION  */
#line 416 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].model_decl); }
#line 2299 "parser.tab.cc"
    break;

  case 42: /* EXECUTABLE_STATEMENT_RULE: TENSOR_DECLARATION  */
#line 417 "scanner_parser/parser.yy"
                         { (yyval.statement)=(yyvsp[0].tensor_decl); }
#line 2305 "parser.tab.cc"
    break;

  case 43: /* EXECUTABLE_STATEMENT_RULE: GREENAI_CONTRACT  */
#line 418 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].greenai_contract); }
#line 2311 "parser.tab.cc"
    break;

  case 44: /* EXECUTABLE_STATEMENT_RULE: GREENAI_MEASUREMENT  */
#line 419 "scanner_parser/parser.yy"
                          { (yyval.statement)=(yyvsp[0].greenai_measure); }
#line 2317 "parser.tab.cc"
    break;

  case 45: /* EXECUTABLE_STATEMENT_RULE: C3ECO_DECLARATION  */
#line 420 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].c3eco_decl); }
#line 2323 "parser.tab.cc"
    break;

  case 46: /* EXECUTABLE_STATEMENT_RULE: INFER_STATEMENT  */
#line 421 "scanner_parser/parser.yy"
                      { (yyval.statement)=(yyvsp[0].infer_statement); }
#line 2329 "parser.tab.cc"
    break;

  case 47: /* EXECUTABLE_STATEMENT_RULE: RETURN_STATEMENT  */
#line 422 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].return_statement); }
#line 2335 "parser.tab.cc"
    break;

  case 48: /* EXECUTABLE_STATEMENT_RULE: CONTINUE ';'  */
#line 423 "scanner_parser/parser.yy"
                   { (yyval.statement)=located(new AST_CONTINUE(), (yyloc)); }
#line 2341 "parser.tab.cc"
    break;

  case 49: /* EXECUTABLE_STATEMENT_RULE: EXPRESSION_RULE ';'  */
#line 424 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE((yyvsp[-1].expression)), (yyloc)); }
#line 2347 "parser.tab.cc"
    break;

  case 50: /* EXECUTABLE_STATEMENT_RULE: VARIABLE_RULE '=' EXPRESSION_RULE ';'  */
#line 425 "scanner_parser/parser.yy"
                                            { (yyval.statement)=located(new AST_ASSIGNMENT_RULE((yyvsp[-3].variable),(yyvsp[-1].expression)), (yyloc)); }
#line 2353 "parser.tab.cc"
    break;

  case 51: /* EXECUTABLE_STATEMENT_RULE: STATEMENT_BLOCK_RULE  */
#line 426 "scanner_parser/parser.yy"
                           { (yyval.statement)=(yyvsp[0].block_statement); }
#line 2359 "parser.tab.cc"
    break;

  case 52: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 427 "scanner_parser/parser.yy"
                                              { (yyval.statement)=located(new AST_IF_STATEMENT((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2365 "parser.tab.cc"
    break;

  case 53: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE ELSE STATEMENT_BLOCK_RULE  */
#line 428 "scanner_parser/parser.yy"
                                                                        { (yyval.statement)=located(new AST_IF_ELSE_STATEMENT((yyvsp[-3].expression),(yyvsp[-2].block_statement),(yyvsp[0].block_statement)), (yyloc)); }
#line 2371 "parser.tab.cc"
    break;

  case 54: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 429 "scanner_parser/parser.yy"
                                                                                      { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-5].variable),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2377 "parser.tab.cc"
    break;

  case 55: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 430 "scanner_parser/parser.yy"
                                                                                                          { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-7].variable),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2383 "parser.tab.cc"
    break;

  case 56: /* EXECUTABLE_STATEMENT_RULE: LOOP EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 431 "scanner_parser/parser.yy"
                                                { (yyval.statement)=located(new AST_WHILE_LOOP_STATEMENT_RULE((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2389 "parser.tab.cc"
    break;

  case 57: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER ';'  */
#line 432 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2395 "parser.tab.cc"
    break;

  case 58: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER IF EXPRESSION_RULE ';'  */
#line 433 "scanner_parser/parser.yy"
                                             { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2401 "parser.tab.cc"
    break;

  case 59: /* EXECUTABLE_STATEMENT_RULE: READ READ_VARIABLE_LIST_RULE ';'  */
#line 434 "scanner_parser/parser.yy"
                                       { (yyval.statement)=(yyvsp[-1].read_statement); located((yyval.statement), (yyloc)); }
#line 2407 "parser.tab.cc"
    break;

  case 60: /* EXECUTABLE_STATEMENT_RULE: BREAK ';'  */
#line 435 "scanner_parser/parser.yy"
                { (yyval.statement)=located(new AST_BREAK(), (yyloc)); }
#line 2413 "parser.tab.cc"
    break;

  case 61: /* EXECUTABLE_STATEMENT_RULE: PRINT PRINT_VARIABLE_LIST_RULE ';'  */
#line 436 "scanner_parser/parser.yy"
                                         { (yyval.statement)=(yyvsp[-1].print_statement); located((yyval.statement), (yyloc)); }
#line 2419 "parser.tab.cc"
    break;

  case 62: /* EXECUTABLE_STATEMENT_RULE: GREENAI_REPORT_RULE ';'  */
#line 437 "scanner_parser/parser.yy"
                              { (yyval.statement)=(yyvsp[-1].greenai_report); located((yyval.statement), (yyloc)); }
#line 2425 "parser.tab.cc"
    break;

  case 63: /* EXECUTABLE_STATEMENT_RULE: AI_INFER_RULE ';'  */
#line 438 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[-1].ai_infer); located((yyval.statement), (yyloc)); }
#line 2431 "parser.tab.cc"
    break;

  case 64: /* EXECUTABLE_STATEMENT_RULE: IDENTIFIER ':'  */
#line 439 "scanner_parser/parser.yy"
                     { (yyval.statement)=located(new AST_LABEL_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2437 "parser.tab.cc"
    break;

  case 65: /* EXECUTABLE_STATEMENT_RULE: ';'  */
#line 440 "scanner_parser/parser.yy"
          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE(located(new AST_LITERAL(1), (yyloc))), (yyloc)); }
#line 2443 "parser.tab.cc"
    break;

  case 66: /* RETURN_STATEMENT: RETURN EXPRESSION_RULE ';'  */
#line 443 "scanner_parser/parser.yy"
                                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT((yyvsp[-1].expression)), (yyloc)); }
#line 2449 "parser.tab.cc"
    break;

  case 67: /* RETURN_STATEMENT: RETURN ';'  */
#line 444 "scanner_parser/parser.yy"
                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT(), (yyloc)); }
#line 2455 "parser.tab.cc"
    break;

  case 68: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' ARROW IDENTIFIER ';'  */
#line 447 "scanner_parser/parser.yy"
                                                               { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2461 "parser.tab.cc"
    break;

  case 69: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' GREATER IDENTIFIER ';'  */
#line 448 "scanner_parser/parser.yy"
                                                                 { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2467 "parser.tab.cc"
    break;

  case 70: /* TENSOR_DECLARATION: TENSOR IDENTIFIER PRECISION_NAME STRING_LITERAL TENSOR_INITIALIZER ';'  */
#line 450 "scanner_parser/parser.yy"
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
#line 2492 "parser.tab.cc"
    break;

  case 71: /* TENSOR_INITIALIZER: %empty  */
#line 470 "scanner_parser/parser.yy"
                           { (yyval.tensor_values)=nullptr; }
#line 2498 "parser.tab.cc"
    break;

  case 72: /* TENSOR_INITIALIZER: '=' '[' TENSOR_VALUES ']'  */
#line 471 "scanner_parser/parser.yy"
                                { (yyval.tensor_values)=(yyvsp[-1].tensor_values); }
#line 2504 "parser.tab.cc"
    break;

  case 73: /* TENSOR_INITIALIZER: '=' '[' ']'  */
#line 472 "scanner_parser/parser.yy"
                  { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>()); }
#line 2510 "parser.tab.cc"
    break;

  case 74: /* TENSOR_VALUES: TENSOR_NUMBER  */
#line 473 "scanner_parser/parser.yy"
                             { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>{(yyvsp[0].float_val)}); }
#line 2516 "parser.tab.cc"
    break;

  case 75: /* TENSOR_VALUES: TENSOR_VALUES ',' TENSOR_NUMBER  */
#line 474 "scanner_parser/parser.yy"
                                      {
        if((yyvsp[-2].tensor_values)->size()>=65536) { yyerror("tensor initializer exceeds 65536 elements"); YYERROR; }
        (yyval.tensor_values)=(yyvsp[-2].tensor_values); (yyval.tensor_values)->push_back((yyvsp[0].float_val));
    }
#line 2525 "parser.tab.cc"
    break;

  case 76: /* TENSOR_NUMBER: INT_LITERAL  */
#line 478 "scanner_parser/parser.yy"
                           { (yyval.float_val)=(yyvsp[0].integer_token).tensor; }
#line 2531 "parser.tab.cc"
    break;

  case 77: /* TENSOR_NUMBER: FLOAT_LITERAL  */
#line 479 "scanner_parser/parser.yy"
                    { (yyval.float_val)=(yyvsp[0].float_val); }
#line 2537 "parser.tab.cc"
    break;

  case 78: /* TENSOR_NUMBER: '-' INT_LITERAL  */
#line 480 "scanner_parser/parser.yy"
                                   { (yyval.float_val)=-(yyvsp[0].integer_token).tensor; }
#line 2543 "parser.tab.cc"
    break;

  case 79: /* TENSOR_NUMBER: '-' FLOAT_LITERAL  */
#line 481 "scanner_parser/parser.yy"
                                     { (yyval.float_val)=-(yyvsp[0].float_val); }
#line 2549 "parser.tab.cc"
    break;

  case 80: /* $@1: %empty  */
#line 483 "scanner_parser/parser.yy"
                                        { current_model=ModelDeclarationData(); current_model.name=(yyvsp[-1].string_val); }
#line 2555 "parser.tab.cc"
    break;

  case 81: /* MODEL_DECLARATION: MODEL IDENTIFIER '{' $@1 MODEL_FIELD_LIST '}' ';'  */
#line 483 "scanner_parser/parser.yy"
                                                                                                                                  { (yyval.model_decl)=located(new AST_MODEL_DECLARATION(current_model), (yyloc)); }
#line 2561 "parser.tab.cc"
    break;

  case 84: /* MODEL_FIELD: FORMAT FORMAT_NAME ';'  */
#line 485 "scanner_parser/parser.yy"
                                    { current_model.format=(yyvsp[-1].string_val); }
#line 2567 "parser.tab.cc"
    break;

  case 85: /* MODEL_FIELD: PATH STRING_LITERAL ';'  */
#line 485 "scanner_parser/parser.yy"
                                                                                           { current_model.path=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2573 "parser.tab.cc"
    break;

  case 86: /* MODEL_FIELD: TASK STRING_LITERAL ';'  */
#line 485 "scanner_parser/parser.yy"
                                                                                                                                                                                      { current_model.task=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2579 "parser.tab.cc"
    break;

  case 87: /* MODEL_FIELD: PRECISION PRECISION_NAME ';'  */
#line 485 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                      { current_model.precision=(yyvsp[-1].string_val); }
#line 2585 "parser.tab.cc"
    break;

  case 88: /* MODEL_FIELD: INPUT_SHAPE STRING_LITERAL ';'  */
#line 485 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                       { current_model.input_shape=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2591 "parser.tab.cc"
    break;

  case 89: /* MODEL_FIELD: OUTPUT_SHAPE STRING_LITERAL ';'  */
#line 485 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                 { current_model.output_shape=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2597 "parser.tab.cc"
    break;

  case 91: /* MODEL_FIELD: COMPACT TRUE ';'  */
#line 485 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   { current_model.compact=true; }
#line 2603 "parser.tab.cc"
    break;

  case 92: /* MODEL_FIELD: COMPACT FALSE ';'  */
#line 485 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       { current_model.compact=false; }
#line 2609 "parser.tab.cc"
    break;

  case 93: /* MODEL_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 485 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_model.has_quality_guardrail=true; current_model.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2615 "parser.tab.cc"
    break;

  case 94: /* BACKEND_LIST: BACKEND_LIST ',' BACKEND_NAME  */
#line 486 "scanner_parser/parser.yy"
                                            { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2621 "parser.tab.cc"
    break;

  case 95: /* BACKEND_LIST: BACKEND_NAME  */
#line 486 "scanner_parser/parser.yy"
                                                                                                               { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2627 "parser.tab.cc"
    break;

  case 96: /* $@2: %empty  */
#line 488 "scanner_parser/parser.yy"
                                                    { current_contract=GreenAIContractData(); current_contract.name=(yyvsp[-1].string_val); }
#line 2633 "parser.tab.cc"
    break;

  case 97: /* GREENAI_CONTRACT: GREENAI_CONTRACT_T IDENTIFIER '{' $@2 CONTRACT_FIELD_LIST '}' ';'  */
#line 488 "scanner_parser/parser.yy"
                                                                                                                                                      { (yyval.greenai_contract)=located(new AST_GREENAI_CONTRACT(current_contract), (yyloc)); }
#line 2639 "parser.tab.cc"
    break;

  case 100: /* CONTRACT_FIELD: FUNCTIONAL_UNIT STRING_LITERAL ';'  */
#line 490 "scanner_parser/parser.yy"
                                                   { current_contract.functional_unit=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_functional_unit=true; }
#line 2645 "parser.tab.cc"
    break;

  case 101: /* CONTRACT_FIELD: SUCCESS_CRITERIA STRING_LITERAL ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                   { current_contract.success_criteria=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_success_criteria=true; }
#line 2651 "parser.tab.cc"
    break;

  case 102: /* CONTRACT_FIELD: BOUNDARY BOUNDARY_LIST ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                            { current_contract.has_boundary=true; }
#line 2657 "parser.tab.cc"
    break;

  case 103: /* CONTRACT_FIELD: MEASUREMENT_QUALITY MQ_NAME ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                      { current_contract.measurement_quality=(yyvsp[-1].string_val); current_contract.has_mq=true; }
#line 2663 "parser.tab.cc"
    break;

  case 104: /* CONTRACT_FIELD: DATA_QUALITY DQ_NAME ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.data_quality=(yyvsp[-1].string_val); current_contract.has_dq=true; }
#line 2669 "parser.tab.cc"
    break;

  case 105: /* CONTRACT_FIELD: CARBON_FACTOR LOCATION INT_LITERAL ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.carbon_factor_scope="location"; current_contract.carbon_factor=(yyvsp[-1].integer_token); current_contract.has_carbon_factor=true; }
#line 2675 "parser.tab.cc"
    break;

  case 106: /* CONTRACT_FIELD: ENERGY_BUDGET_J INT_LITERAL ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.energy_budget_j=(yyvsp[-1].integer_token); }
#line 2681 "parser.tab.cc"
    break;

  case 107: /* CONTRACT_FIELD: CARBON_BUDGET_GCO2E INT_LITERAL ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.carbon_budget_gco2e=(yyvsp[-1].integer_token); }
#line 2687 "parser.tab.cc"
    break;

  case 108: /* CONTRACT_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; current_contract.has_quality_guardrail=true; current_contract.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2693 "parser.tab.cc"
    break;

  case 109: /* CONTRACT_FIELD: EVIDENCE_RETENTION STRING_LITERAL ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          { current_contract.evidence_retention=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2699 "parser.tab.cc"
    break;

  case 110: /* CONTRACT_FIELD: CLAIMS_MODE EVIDENCE_ONLY ';'  */
#line 490 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.claims_mode="evidence_only"; }
#line 2705 "parser.tab.cc"
    break;

  case 111: /* BOUNDARY_LIST: BOUNDARY_LIST ',' BOUNDARY_NAME  */
#line 491 "scanner_parser/parser.yy"
                                               { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2711 "parser.tab.cc"
    break;

  case 112: /* BOUNDARY_LIST: BOUNDARY_NAME  */
#line 491 "scanner_parser/parser.yy"
                                                                                                            { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2717 "parser.tab.cc"
    break;

  case 113: /* $@3: %empty  */
#line 493 "scanner_parser/parser.yy"
                                                    { current_measure=GreenAIMeasurementData(); current_measure.workload=(yyvsp[-1].string_val); }
#line 2723 "parser.tab.cc"
    break;

  case 114: /* GREENAI_MEASUREMENT: GREENAI_MEASURE IDENTIFIER '{' $@3 MEASURE_FIELD_LIST '}' ';'  */
#line 493 "scanner_parser/parser.yy"
                                                                                                                                                          { (yyval.greenai_measure)=located(new AST_GREENAI_MEASUREMENT(current_measure), (yyloc)); }
#line 2729 "parser.tab.cc"
    break;

  case 117: /* MEASURE_FIELD: IDENTIFIER INT_LITERAL ';'  */
#line 495 "scanner_parser/parser.yy"
                                          { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; string n=(yyvsp[-2].string_val); if(n=="inferences") current_measure.inferences=(yyvsp[-1].integer_token); else if(n=="watts") current_measure.watts=(yyvsp[-1].integer_token); else if(n=="seconds") current_measure.seconds=(yyvsp[-1].integer_token); }
#line 2735 "parser.tab.cc"
    break;

  case 118: /* MEASURE_FIELD: IDENTIFIER IDENTIFIER ';'  */
#line 495 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 2741 "parser.tab.cc"
    break;

  case 119: /* $@4: %empty  */
#line 498 "scanner_parser/parser.yy"
                                           { shorthand_begin_c3eco(C3EcoDeclarationKind::CertificationProfile, (yyvsp[-1].string_val)); }
#line 2747 "parser.tab.cc"
    break;

  case 120: /* C3ECO_DECLARATION: CERTIFICATION_PROFILE IDENTIFIER '{' $@4 C3ECO_FIELD_LIST '}' ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2753 "parser.tab.cc"
    break;

  case 121: /* $@5: %empty  */
#line 499 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::Certification, (yyvsp[-1].string_val)); }
#line 2759 "parser.tab.cc"
    break;

  case 122: /* C3ECO_DECLARATION: CERTIFICATION IDENTIFIER '{' $@5 C3ECO_FIELD_LIST '}' ';'  */
#line 499 "scanner_parser/parser.yy"
                                                                                                                                { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2765 "parser.tab.cc"
    break;

  case 123: /* $@6: %empty  */
#line 500 "scanner_parser/parser.yy"
                                     { shorthand_begin_c3eco(C3EcoDeclarationKind::FunctionalUnit, (yyvsp[-1].string_val)); }
#line 2771 "parser.tab.cc"
    break;

  case 124: /* C3ECO_DECLARATION: FUNCTIONAL_UNIT IDENTIFIER '{' $@6 C3ECO_FIELD_LIST '}' ';'  */
#line 500 "scanner_parser/parser.yy"
                                                                                                                                   { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2777 "parser.tab.cc"
    break;

  case 125: /* $@7: %empty  */
#line 501 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Workload, (yyvsp[-1].string_val)); }
#line 2783 "parser.tab.cc"
    break;

  case 126: /* C3ECO_DECLARATION: WORKLOAD IDENTIFIER '{' $@7 C3ECO_FIELD_LIST '}' ';'  */
#line 501 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2789 "parser.tab.cc"
    break;

  case 127: /* $@8: %empty  */
#line 502 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Boundary, (yyvsp[-1].string_val)); }
#line 2795 "parser.tab.cc"
    break;

  case 128: /* C3ECO_DECLARATION: BOUNDARY IDENTIFIER '{' $@8 C3ECO_FIELD_LIST '}' ';'  */
#line 502 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2801 "parser.tab.cc"
    break;

  case 129: /* $@9: %empty  */
#line 503 "scanner_parser/parser.yy"
                                      { shorthand_begin_c3eco(C3EcoDeclarationKind::MeasurementPlan, (yyvsp[-1].string_val)); }
#line 2807 "parser.tab.cc"
    break;

  case 130: /* C3ECO_DECLARATION: MEASUREMENT_PLAN IDENTIFIER '{' $@9 C3ECO_FIELD_LIST '}' ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                     { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2813 "parser.tab.cc"
    break;

  case 131: /* $@10: %empty  */
#line 504 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::AILifecycle, (yyvsp[-1].string_val)); }
#line 2819 "parser.tab.cc"
    break;

  case 132: /* C3ECO_DECLARATION: AI_LIFECYCLE IDENTIFIER '{' $@10 C3ECO_FIELD_LIST '}' ';'  */
#line 504 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2825 "parser.tab.cc"
    break;

  case 133: /* $@11: %empty  */
#line 505 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::RAGPipeline, (yyvsp[-1].string_val)); }
#line 2831 "parser.tab.cc"
    break;

  case 134: /* C3ECO_DECLARATION: RAG_PIPELINE IDENTIFIER '{' $@11 C3ECO_FIELD_LIST '}' ';'  */
#line 505 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2837 "parser.tab.cc"
    break;

  case 135: /* $@12: %empty  */
#line 506 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::TokenBudget, (yyvsp[-1].string_val)); }
#line 2843 "parser.tab.cc"
    break;

  case 136: /* C3ECO_DECLARATION: TOKEN_BUDGET IDENTIFIER '{' $@12 C3ECO_FIELD_LIST '}' ';'  */
#line 506 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2849 "parser.tab.cc"
    break;

  case 137: /* $@13: %empty  */
#line 507 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::ModelRouting, (yyvsp[-1].string_val)); }
#line 2855 "parser.tab.cc"
    break;

  case 138: /* C3ECO_DECLARATION: MODEL_ROUTING IDENTIFIER '{' $@13 C3ECO_FIELD_LIST '}' ';'  */
#line 507 "scanner_parser/parser.yy"
                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2861 "parser.tab.cc"
    break;

  case 139: /* $@14: %empty  */
#line 508 "scanner_parser/parser.yy"
                                { shorthand_begin_c3eco(C3EcoDeclarationKind::Guardrails, (yyvsp[-1].string_val)); }
#line 2867 "parser.tab.cc"
    break;

  case 140: /* C3ECO_DECLARATION: GUARDRAILS IDENTIFIER '{' $@14 C3ECO_FIELD_LIST '}' ';'  */
#line 508 "scanner_parser/parser.yy"
                                                                                                                          { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2873 "parser.tab.cc"
    break;

  case 143: /* C3ECO_FIELD: C3ECO_FIELD_NAME STRING_LITERAL ';'  */
#line 511 "scanner_parser/parser.yy"
                                          { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::String, shorthand_unquote((yyvsp[-1].string_val))); }
#line 2879 "parser.tab.cc"
    break;

  case 144: /* C3ECO_FIELD: C3ECO_FIELD_NAME C3ECO_IDENTIFIER_VALUE ';'  */
#line 512 "scanner_parser/parser.yy"
                                                  { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Identifier, (yyvsp[-1].string_val) == nullptr ? "" : std::string((yyvsp[-1].string_val))); }
#line 2885 "parser.tab.cc"
    break;

  case 145: /* C3ECO_FIELD: C3ECO_FIELD_NAME INT_LITERAL ';'  */
#line 513 "scanner_parser/parser.yy"
                                       { if (shorthand_reject_int32_overflow((yyvsp[-1].integer_token), (yylsp[-1]))) YYERROR; shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Integer, std::to_string((yyvsp[-1].integer_token))); }
#line 2891 "parser.tab.cc"
    break;

  case 146: /* C3ECO_FIELD: C3ECO_FIELD_NAME FLOAT_LITERAL ';'  */
#line 514 "scanner_parser/parser.yy"
                                         { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Decimal, shorthand_decimal_text((yyvsp[-1].float_val))); }
#line 2897 "parser.tab.cc"
    break;

  case 147: /* C3ECO_FIELD: C3ECO_FIELD_NAME TRUE ';'  */
#line 515 "scanner_parser/parser.yy"
                                { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "true"); }
#line 2903 "parser.tab.cc"
    break;

  case 148: /* C3ECO_FIELD: C3ECO_FIELD_NAME FALSE ';'  */
#line 516 "scanner_parser/parser.yy"
                                 { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "false"); }
#line 2909 "parser.tab.cc"
    break;

  case 149: /* C3ECO_FIELD_NAME: IDENTIFIER  */
#line 518 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2915 "parser.tab.cc"
    break;

  case 150: /* C3ECO_FIELD_NAME: CARBON_FACTOR  */
#line 519 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"carbon_factor"; }
#line 2921 "parser.tab.cc"
    break;

  case 151: /* C3ECO_FIELD_NAME: FALLBACK  */
#line 520 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 2927 "parser.tab.cc"
    break;

  case 152: /* C3ECO_FIELD_NAME: QUALITY_GUARDRAIL  */
#line 521 "scanner_parser/parser.yy"
                        { (yyval.string_val)=(char*)"quality_guardrail"; }
#line 2933 "parser.tab.cc"
    break;

  case 153: /* C3ECO_FIELD_NAME: FUNCTIONAL_UNIT  */
#line 522 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(char*)"functional_unit"; }
#line 2939 "parser.tab.cc"
    break;

  case 154: /* C3ECO_FIELD_NAME: BOUNDARY  */
#line 523 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"boundary"; }
#line 2945 "parser.tab.cc"
    break;

  case 155: /* C3ECO_IDENTIFIER_VALUE: IDENTIFIER  */
#line 526 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2951 "parser.tab.cc"
    break;

  case 156: /* C3ECO_IDENTIFIER_VALUE: BOUNDARY_NAME  */
#line 527 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2957 "parser.tab.cc"
    break;

  case 157: /* C3ECO_IDENTIFIER_VALUE: MQ_NAME  */
#line 528 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2963 "parser.tab.cc"
    break;

  case 158: /* C3ECO_IDENTIFIER_VALUE: DQ_NAME  */
#line 529 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2969 "parser.tab.cc"
    break;

  case 159: /* C3ECO_IDENTIFIER_VALUE: LOCATION  */
#line 530 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"location"; }
#line 2975 "parser.tab.cc"
    break;

  case 160: /* C3ECO_IDENTIFIER_VALUE: EVIDENCE_ONLY  */
#line 531 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"evidence_only"; }
#line 2981 "parser.tab.cc"
    break;

  case 161: /* C3ECO_IDENTIFIER_VALUE: FALLBACK  */
#line 532 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 2987 "parser.tab.cc"
    break;

  case 162: /* FORMAT_NAME: ONNX  */
#line 534 "scanner_parser/parser.yy"
                  {(yyval.string_val)=(char*)"onnx";}
#line 2993 "parser.tab.cc"
    break;

  case 163: /* FORMAT_NAME: ENGINE  */
#line 534 "scanner_parser/parser.yy"
                                               {(yyval.string_val)=(char*)"engine";}
#line 2999 "parser.tab.cc"
    break;

  case 164: /* FORMAT_NAME: TORCHSCRIPT  */
#line 534 "scanner_parser/parser.yy"
                                                                                   {(yyval.string_val)=(char*)"torchscript";}
#line 3005 "parser.tab.cc"
    break;

  case 165: /* FORMAT_NAME: OPENVINO_IR  */
#line 534 "scanner_parser/parser.yy"
                                                                                                                            {(yyval.string_val)=(char*)"openvino_ir";}
#line 3011 "parser.tab.cc"
    break;

  case 166: /* FORMAT_NAME: GGUF  */
#line 534 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"gguf";}
#line 3017 "parser.tab.cc"
    break;

  case 167: /* PRECISION_NAME: INT8  */
#line 535 "scanner_parser/parser.yy"
                     {(yyval.string_val)=(char*)"int8";}
#line 3023 "parser.tab.cc"
    break;

  case 168: /* PRECISION_NAME: INT4  */
#line 535 "scanner_parser/parser.yy"
                                                {(yyval.string_val)=(char*)"int4";}
#line 3029 "parser.tab.cc"
    break;

  case 169: /* PRECISION_NAME: FP16  */
#line 535 "scanner_parser/parser.yy"
                                                                           {(yyval.string_val)=(char*)"fp16";}
#line 3035 "parser.tab.cc"
    break;

  case 170: /* PRECISION_NAME: FP32  */
#line 535 "scanner_parser/parser.yy"
                                                                                                      {(yyval.string_val)=(char*)"fp32";}
#line 3041 "parser.tab.cc"
    break;

  case 171: /* PRECISION_NAME: BF16  */
#line 535 "scanner_parser/parser.yy"
                                                                                                                                 {(yyval.string_val)=(char*)"bf16";}
#line 3047 "parser.tab.cc"
    break;

  case 172: /* PRECISION_NAME: FP64  */
#line 535 "scanner_parser/parser.yy"
                                                                                                                                                            {(yyval.string_val)=(char*)"fp64";}
#line 3053 "parser.tab.cc"
    break;

  case 173: /* PRECISION_NAME: FLOAT  */
#line 535 "scanner_parser/parser.yy"
                                                                                                                                                                                        {(yyval.string_val)=(char*)"float";}
#line 3059 "parser.tab.cc"
    break;

  case 174: /* BACKEND_NAME: TENSORRT  */
#line 536 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"tensorrt";}
#line 3065 "parser.tab.cc"
    break;

  case 175: /* BACKEND_NAME: ONNXRUNTIME_TENSORRT  */
#line 536 "scanner_parser/parser.yy"
                                                                      {(yyval.string_val)=(char*)"onnxruntime_tensorrt";}
#line 3071 "parser.tab.cc"
    break;

  case 176: /* BACKEND_NAME: ONNXRUNTIME_CUDA  */
#line 536 "scanner_parser/parser.yy"
                                                                                                                             {(yyval.string_val)=(char*)"onnxruntime_cuda";}
#line 3077 "parser.tab.cc"
    break;

  case 177: /* BACKEND_NAME: ONNXRUNTIME_CPU  */
#line 536 "scanner_parser/parser.yy"
                                                                                                                                                                               {(yyval.string_val)=(char*)"onnxruntime_cpu";}
#line 3083 "parser.tab.cc"
    break;

  case 178: /* BACKEND_NAME: OPENVINO  */
#line 536 "scanner_parser/parser.yy"
                                                                                                                                                                                                                         {(yyval.string_val)=(char*)"openvino";}
#line 3089 "parser.tab.cc"
    break;

  case 179: /* BACKEND_NAME: LIBTORCH  */
#line 536 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                            {(yyval.string_val)=(char*)"libtorch";}
#line 3095 "parser.tab.cc"
    break;

  case 180: /* BACKEND_NAME: LLAMACPP  */
#line 536 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                               {(yyval.string_val)=(char*)"llamacpp";}
#line 3101 "parser.tab.cc"
    break;

  case 181: /* BACKEND_NAME: FALLBACK  */
#line 536 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                  {(yyval.string_val)=(char*)"fallback";}
#line 3107 "parser.tab.cc"
    break;

  case 182: /* MQ_NAME: MQ1  */
#line 537 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"MQ1";}
#line 3113 "parser.tab.cc"
    break;

  case 183: /* MQ_NAME: MQ2  */
#line 537 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"MQ2";}
#line 3119 "parser.tab.cc"
    break;

  case 184: /* MQ_NAME: MQ3  */
#line 537 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"MQ3";}
#line 3125 "parser.tab.cc"
    break;

  case 185: /* MQ_NAME: MQ4  */
#line 537 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"MQ4";}
#line 3131 "parser.tab.cc"
    break;

  case 186: /* DQ_NAME: DQ1  */
#line 538 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"DQ1";}
#line 3137 "parser.tab.cc"
    break;

  case 187: /* DQ_NAME: DQ2  */
#line 538 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"DQ2";}
#line 3143 "parser.tab.cc"
    break;

  case 188: /* DQ_NAME: DQ3  */
#line 538 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"DQ3";}
#line 3149 "parser.tab.cc"
    break;

  case 189: /* DQ_NAME: DQ4  */
#line 538 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"DQ4";}
#line 3155 "parser.tab.cc"
    break;

  case 190: /* BOUNDARY_NAME: COMPUTE  */
#line 539 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"compute";}
#line 3161 "parser.tab.cc"
    break;

  case 191: /* BOUNDARY_NAME: ACCELERATOR  */
#line 539 "scanner_parser/parser.yy"
                                                            {(yyval.string_val)=(char*)"accelerator";}
#line 3167 "parser.tab.cc"
    break;

  case 192: /* BOUNDARY_NAME: STORAGE  */
#line 539 "scanner_parser/parser.yy"
                                                                                                 {(yyval.string_val)=(char*)"storage";}
#line 3173 "parser.tab.cc"
    break;

  case 193: /* BOUNDARY_NAME: NETWORK  */
#line 539 "scanner_parser/parser.yy"
                                                                                                                                  {(yyval.string_val)=(char*)"network";}
#line 3179 "parser.tab.cc"
    break;

  case 194: /* BOUNDARY_NAME: CI_CD  */
#line 539 "scanner_parser/parser.yy"
                                                                                                                                                                 {(yyval.string_val)=(char*)"ci_cd";}
#line 3185 "parser.tab.cc"
    break;

  case 195: /* BOUNDARY_NAME: THIRDPARTY  */
#line 539 "scanner_parser/parser.yy"
                                                                                                                                                                                                   {(yyval.string_val)=(char*)"thirdparty";}
#line 3191 "parser.tab.cc"
    break;

  case 196: /* AI_INFER_RULE: AI_INFER_BUILTIN '(' STRING_LITERAL ',' STRING_LITERAL ',' STRING_LITERAL ')'  */
#line 541 "scanner_parser/parser.yy"
                                                                                             {
    if ((string((yyvsp[-7].string_val))!="ai_infer" && string((yyvsp[-7].string_val))!="aiinfer")) {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedAIInferBuiltin,
                                    "expected ai_infer builtin", (yyloc));
        YYERROR;
    }
    (yyval.ai_infer)=located(new AST_AI_INFER_RULE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),string((yyvsp[-1].string_val))), (yyloc));
}
#line 3204 "parser.tab.cc"
    break;

  case 197: /* GREENAI_REPORT_RULE: GREENAI_REPORT_BUILTIN '(' STRING_LITERAL ',' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')'  */
#line 550 "scanner_parser/parser.yy"
                                                                                                                               {
    if (string((yyvsp[-9].string_val))!="greenai") {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedGreenAIReportBuiltin,
                                    "expected greenai report builtin", (yyloc));
        YYERROR;
    }
    (yyval.greenai_report)=located(new AST_GREENAI_REPORT_RULE(string((yyvsp[-7].string_val)),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc));
}
#line 3217 "parser.tab.cc"
    break;

  case 198: /* EXPRESSION_RULE: EXPRESSION_RULE '+' EXPRESSION_RULE  */
#line 560 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"+"), (yyloc)); }
#line 3223 "parser.tab.cc"
    break;

  case 199: /* EXPRESSION_RULE: EXPRESSION_RULE '-' EXPRESSION_RULE  */
#line 561 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"-"), (yyloc)); }
#line 3229 "parser.tab.cc"
    break;

  case 200: /* EXPRESSION_RULE: EXPRESSION_RULE '*' EXPRESSION_RULE  */
#line 562 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"*"), (yyloc)); }
#line 3235 "parser.tab.cc"
    break;

  case 201: /* EXPRESSION_RULE: EXPRESSION_RULE '/' EXPRESSION_RULE  */
#line 563 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"/"), (yyloc)); }
#line 3241 "parser.tab.cc"
    break;

  case 202: /* EXPRESSION_RULE: EXPRESSION_RULE '%' EXPRESSION_RULE  */
#line 564 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"%"), (yyloc)); }
#line 3247 "parser.tab.cc"
    break;

  case 203: /* EXPRESSION_RULE: EXPRESSION_RULE LESS EXPRESSION_RULE  */
#line 565 "scanner_parser/parser.yy"
                                           { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<"), (yyloc)); }
#line 3253 "parser.tab.cc"
    break;

  case 204: /* EXPRESSION_RULE: EXPRESSION_RULE LESS_OR_EQUAL EXPRESSION_RULE  */
#line 566 "scanner_parser/parser.yy"
                                                    { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<="), (yyloc)); }
#line 3259 "parser.tab.cc"
    break;

  case 205: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER EXPRESSION_RULE  */
#line 567 "scanner_parser/parser.yy"
                                              { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">"), (yyloc)); }
#line 3265 "parser.tab.cc"
    break;

  case 206: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER_OR_EQUAL EXPRESSION_RULE  */
#line 568 "scanner_parser/parser.yy"
                                                       { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">="), (yyloc)); }
#line 3271 "parser.tab.cc"
    break;

  case 207: /* EXPRESSION_RULE: EXPRESSION_RULE EQUAL EXPRESSION_RULE  */
#line 569 "scanner_parser/parser.yy"
                                            { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"=="), (yyloc)); }
#line 3277 "parser.tab.cc"
    break;

  case 208: /* EXPRESSION_RULE: EXPRESSION_RULE NOT_EQUAL EXPRESSION_RULE  */
#line 570 "scanner_parser/parser.yy"
                                                { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"!="), (yyloc)); }
#line 3283 "parser.tab.cc"
    break;

  case 209: /* EXPRESSION_RULE: EXPRESSION_RULE OR EXPRESSION_RULE  */
#line 571 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"||"), (yyloc)); }
#line 3289 "parser.tab.cc"
    break;

  case 210: /* EXPRESSION_RULE: EXPRESSION_RULE AND EXPRESSION_RULE  */
#line 572 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"&&"), (yyloc)); }
#line 3295 "parser.tab.cc"
    break;

  case 211: /* EXPRESSION_RULE: '-' EXPRESSION_RULE  */
#line 573 "scanner_parser/parser.yy"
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
#line 3316 "parser.tab.cc"
    break;

  case 212: /* EXPRESSION_RULE: '(' EXPRESSION_RULE ')'  */
#line 589 "scanner_parser/parser.yy"
                              { (yyval.expression)=(yyvsp[-1].expression); located((yyval.expression), (yyloc)); }
#line 3322 "parser.tab.cc"
    break;

  case 213: /* EXPRESSION_RULE: IDENTIFIER '(' EXPRESSION_LIST_OPT ')'  */
#line 590 "scanner_parser/parser.yy"
                                             { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3328 "parser.tab.cc"
    break;

  case 214: /* EXPRESSION_RULE: VARIABLE_RULE  */
#line 591 "scanner_parser/parser.yy"
                    { (yyval.expression)=(yyvsp[0].variable); }
#line 3334 "parser.tab.cc"
    break;

  case 215: /* EXPRESSION_RULE: INT_LITERAL  */
#line 592 "scanner_parser/parser.yy"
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
#line 3350 "parser.tab.cc"
    break;

  case 216: /* EXPRESSION_RULE: FLOAT_LITERAL  */
#line 603 "scanner_parser/parser.yy"
                    { (yyval.expression)=located(new AST_FLOAT_LITERAL((yyvsp[0].float_val)), (yyloc)); }
#line 3356 "parser.tab.cc"
    break;

  case 217: /* EXPRESSION_RULE: STRING_LITERAL  */
#line 604 "scanner_parser/parser.yy"
                     { (yyval.expression)=located(new AST_STRING_LITERAL(string((yyvsp[0].string_val))), (yyloc)); }
#line 3362 "parser.tab.cc"
    break;

  case 218: /* EXPRESSION_RULE: TRUE  */
#line 605 "scanner_parser/parser.yy"
           { (yyval.expression)=located(new AST_BOOL_LITERAL(true), (yyloc)); }
#line 3368 "parser.tab.cc"
    break;

  case 219: /* EXPRESSION_RULE: FALSE  */
#line 606 "scanner_parser/parser.yy"
            { (yyval.expression)=located(new AST_BOOL_LITERAL(false), (yyloc)); }
#line 3374 "parser.tab.cc"
    break;

  case 220: /* EXPRESSION_LIST_OPT: EXPRESSION_LIST_RULE  */
#line 609 "scanner_parser/parser.yy"
                           { (yyval.expression_list)=(yyvsp[0].expression_list); }
#line 3380 "parser.tab.cc"
    break;

  case 221: /* EXPRESSION_LIST_OPT: %empty  */
#line 610 "scanner_parser/parser.yy"
             { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); }
#line 3386 "parser.tab.cc"
    break;

  case 222: /* EXPRESSION_LIST_RULE: EXPRESSION_LIST_RULE ',' EXPRESSION_RULE  */
#line 613 "scanner_parser/parser.yy"
                                               { (yyval.expression_list)=(yyvsp[-2].expression_list); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3392 "parser.tab.cc"
    break;

  case 223: /* EXPRESSION_LIST_RULE: EXPRESSION_RULE  */
#line 614 "scanner_parser/parser.yy"
                      { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3398 "parser.tab.cc"
    break;

  case 224: /* VARIABLE_RULE: IDENTIFIER  */
#line 617 "scanner_parser/parser.yy"
                 { (yyval.variable)=located(new AST_SIMPLE_VARIABLE(string((yyvsp[0].string_val))), (yyloc)); }
#line 3404 "parser.tab.cc"
    break;

  case 225: /* VARIABLE_RULE: IDENTIFIER '[' EXPRESSION_RULE ']'  */
#line 618 "scanner_parser/parser.yy"
                                         { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 3410 "parser.tab.cc"
    break;

  case 226: /* READ_VARIABLE_LIST_RULE: READ_VARIABLE_LIST_RULE ',' VARIABLE_RULE  */
#line 621 "scanner_parser/parser.yy"
                                                { (yyval.read_statement)=(yyvsp[-2].read_statement); (yyval.read_statement)->push_back((yyvsp[0].variable)); located((yyval.read_statement), (yyloc)); }
#line 3416 "parser.tab.cc"
    break;

  case 227: /* READ_VARIABLE_LIST_RULE: VARIABLE_RULE  */
#line 622 "scanner_parser/parser.yy"
                    { (yyval.read_statement)=located(new AST_READ_RULE(), (yyloc)); (yyval.read_statement)->push_back((yyvsp[0].variable)); }
#line 3422 "parser.tab.cc"
    break;

  case 228: /* PRINT_VARIABLE_LIST_RULE: PRINT_VARIABLE_LIST_RULE ',' EXPRESSION_RULE  */
#line 625 "scanner_parser/parser.yy"
                                                   { (yyval.print_statement)=(yyvsp[-2].print_statement); (yyval.print_statement)->push_back((yyvsp[0].expression)); located((yyval.print_statement), (yyloc)); }
#line 3428 "parser.tab.cc"
    break;

  case 229: /* PRINT_VARIABLE_LIST_RULE: EXPRESSION_RULE  */
#line 626 "scanner_parser/parser.yy"
                      { (yyval.print_statement)=located(new AST_PRINT_RULE(), (yyloc)); (yyval.print_statement)->push_back((yyvsp[0].expression)); }
#line 3434 "parser.tab.cc"
    break;


#line 3438 "parser.tab.cc"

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

#line 628 "scanner_parser/parser.yy"


void yyerror(char const *s) {
    shorthand_parser_diagnostic(shorthand::diagnostics::ParserSyntaxError, s, yylloc);
}
