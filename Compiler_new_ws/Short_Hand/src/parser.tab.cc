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

#line 105 "parser.tab.cc"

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
  YYSYMBOL_TYPE_IDENTIFIER = 22,           /* TYPE_IDENTIFIER  */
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
  YYSYMBOL_RECORD = 46,                    /* RECORD  */
  YYSYMBOL_ENUM = 47,                      /* ENUM  */
  YYSYMBOL_OPTION = 48,                    /* OPTION  */
  YYSYMBOL_RESULT = 49,                    /* RESULT  */
  YYSYMBOL_SLICE = 50,                     /* SLICE  */
  YYSYMBOL_PACKAGE = 51,                   /* PACKAGE  */
  YYSYMBOL_MODULE = 52,                    /* MODULE  */
  YYSYMBOL_IMPORT = 53,                    /* IMPORT  */
  YYSYMBOL_AS = 54,                        /* AS  */
  YYSYMBOL_MODEL = 55,                     /* MODEL  */
  YYSYMBOL_FORMAT = 56,                    /* FORMAT  */
  YYSYMBOL_PATH = 57,                      /* PATH  */
  YYSYMBOL_TASK = 58,                      /* TASK  */
  YYSYMBOL_PRECISION = 59,                 /* PRECISION  */
  YYSYMBOL_INPUT_SHAPE = 60,               /* INPUT_SHAPE  */
  YYSYMBOL_OUTPUT_SHAPE = 61,              /* OUTPUT_SHAPE  */
  YYSYMBOL_BACKEND_PREFERENCE = 62,        /* BACKEND_PREFERENCE  */
  YYSYMBOL_COMPACT = 63,                   /* COMPACT  */
  YYSYMBOL_QUALITY_GUARDRAIL = 64,         /* QUALITY_GUARDRAIL  */
  YYSYMBOL_GREENAI_CONTRACT_T = 65,        /* GREENAI_CONTRACT_T  */
  YYSYMBOL_FUNCTIONAL_UNIT = 66,           /* FUNCTIONAL_UNIT  */
  YYSYMBOL_SUCCESS_CRITERIA = 67,          /* SUCCESS_CRITERIA  */
  YYSYMBOL_BOUNDARY = 68,                  /* BOUNDARY  */
  YYSYMBOL_MEASUREMENT_QUALITY = 69,       /* MEASUREMENT_QUALITY  */
  YYSYMBOL_DATA_QUALITY = 70,              /* DATA_QUALITY  */
  YYSYMBOL_CARBON_FACTOR = 71,             /* CARBON_FACTOR  */
  YYSYMBOL_ENERGY_BUDGET_J = 72,           /* ENERGY_BUDGET_J  */
  YYSYMBOL_CARBON_BUDGET_GCO2E = 73,       /* CARBON_BUDGET_GCO2E  */
  YYSYMBOL_EVIDENCE_RETENTION = 74,        /* EVIDENCE_RETENTION  */
  YYSYMBOL_CLAIMS_MODE = 75,               /* CLAIMS_MODE  */
  YYSYMBOL_EVIDENCE_ONLY = 76,             /* EVIDENCE_ONLY  */
  YYSYMBOL_GREENAI_MEASURE = 77,           /* GREENAI_MEASURE  */
  YYSYMBOL_INFER = 78,                     /* INFER  */
  YYSYMBOL_TENSOR = 79,                    /* TENSOR  */
  YYSYMBOL_CERTIFICATION_PROFILE = 80,     /* CERTIFICATION_PROFILE  */
  YYSYMBOL_CERTIFICATION = 81,             /* CERTIFICATION  */
  YYSYMBOL_WORKLOAD = 82,                  /* WORKLOAD  */
  YYSYMBOL_MEASUREMENT_PLAN = 83,          /* MEASUREMENT_PLAN  */
  YYSYMBOL_AI_LIFECYCLE = 84,              /* AI_LIFECYCLE  */
  YYSYMBOL_RAG_PIPELINE = 85,              /* RAG_PIPELINE  */
  YYSYMBOL_TOKEN_BUDGET = 86,              /* TOKEN_BUDGET  */
  YYSYMBOL_MODEL_ROUTING = 87,             /* MODEL_ROUTING  */
  YYSYMBOL_GUARDRAILS = 88,                /* GUARDRAILS  */
  YYSYMBOL_INT8 = 89,                      /* INT8  */
  YYSYMBOL_FP16 = 90,                      /* FP16  */
  YYSYMBOL_FP32 = 91,                      /* FP32  */
  YYSYMBOL_BF16 = 92,                      /* BF16  */
  YYSYMBOL_INT4 = 93,                      /* INT4  */
  YYSYMBOL_FP64 = 94,                      /* FP64  */
  YYSYMBOL_ONNX = 95,                      /* ONNX  */
  YYSYMBOL_ENGINE = 96,                    /* ENGINE  */
  YYSYMBOL_TORCHSCRIPT = 97,               /* TORCHSCRIPT  */
  YYSYMBOL_OPENVINO_IR = 98,               /* OPENVINO_IR  */
  YYSYMBOL_GGUF = 99,                      /* GGUF  */
  YYSYMBOL_TENSORRT = 100,                 /* TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_TENSORRT = 101,     /* ONNXRUNTIME_TENSORRT  */
  YYSYMBOL_ONNXRUNTIME_CUDA = 102,         /* ONNXRUNTIME_CUDA  */
  YYSYMBOL_ONNXRUNTIME_CPU = 103,          /* ONNXRUNTIME_CPU  */
  YYSYMBOL_OPENVINO = 104,                 /* OPENVINO  */
  YYSYMBOL_LIBTORCH = 105,                 /* LIBTORCH  */
  YYSYMBOL_LLAMACPP = 106,                 /* LLAMACPP  */
  YYSYMBOL_FALLBACK = 107,                 /* FALLBACK  */
  YYSYMBOL_MQ1 = 108,                      /* MQ1  */
  YYSYMBOL_MQ2 = 109,                      /* MQ2  */
  YYSYMBOL_MQ3 = 110,                      /* MQ3  */
  YYSYMBOL_MQ4 = 111,                      /* MQ4  */
  YYSYMBOL_DQ1 = 112,                      /* DQ1  */
  YYSYMBOL_DQ2 = 113,                      /* DQ2  */
  YYSYMBOL_DQ3 = 114,                      /* DQ3  */
  YYSYMBOL_DQ4 = 115,                      /* DQ4  */
  YYSYMBOL_LOCATION = 116,                 /* LOCATION  */
  YYSYMBOL_CI_CD = 117,                    /* CI_CD  */
  YYSYMBOL_THIRDPARTY = 118,               /* THIRDPARTY  */
  YYSYMBOL_ACCELERATOR = 119,              /* ACCELERATOR  */
  YYSYMBOL_COMPUTE = 120,                  /* COMPUTE  */
  YYSYMBOL_STORAGE = 121,                  /* STORAGE  */
  YYSYMBOL_NETWORK = 122,                  /* NETWORK  */
  YYSYMBOL_123_ = 123,                     /* ';'  */
  YYSYMBOL_124_ = 124,                     /* '.'  */
  YYSYMBOL_125_ = 125,                     /* '('  */
  YYSYMBOL_126_ = 126,                     /* ')'  */
  YYSYMBOL_127_ = 127,                     /* '{'  */
  YYSYMBOL_128_ = 128,                     /* '}'  */
  YYSYMBOL_129_ = 129,                     /* ','  */
  YYSYMBOL_130_ = 130,                     /* '['  */
  YYSYMBOL_131_ = 131,                     /* ']'  */
  YYSYMBOL_132_ = 132,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 133,                 /* $accept  */
  YYSYMBOL_PROGRAMME_RULE = 134,           /* PROGRAMME_RULE  */
  YYSYMBOL_MODULE_PREAMBLE_RULE = 135,     /* MODULE_PREAMBLE_RULE  */
  YYSYMBOL_PACKAGE_DECLARATION = 136,      /* PACKAGE_DECLARATION  */
  YYSYMBOL_MODULE_DECLARATION = 137,       /* MODULE_DECLARATION  */
  YYSYMBOL_IMPORT_DECLARATION = 138,       /* IMPORT_DECLARATION  */
  YYSYMBOL_IDENT_TOKEN = 139,              /* IDENT_TOKEN  */
  YYSYMBOL_MODULE_PATH = 140,              /* MODULE_PATH  */
  YYSYMBOL_IMPORT_ALIAS_OPT = 141,         /* IMPORT_ALIAS_OPT  */
  YYSYMBOL_FUNCTION_LIST_RULE = 142,       /* FUNCTION_LIST_RULE  */
  YYSYMBOL_FUNCTION_RULE = 143,            /* FUNCTION_RULE  */
  YYSYMBOL_FUNCTION_PARAMETER_LIST_RULE = 144, /* FUNCTION_PARAMETER_LIST_RULE  */
  YYSYMBOL_DECLARATION_STATEMENT_LIST_RULE = 145, /* DECLARATION_STATEMENT_LIST_RULE  */
  YYSYMBOL_ShortType = 146,                /* ShortType  */
  YYSYMBOL_COMPOSITE_TYPE_DECLARATION = 147, /* COMPOSITE_TYPE_DECLARATION  */
  YYSYMBOL_148_1 = 148,                    /* $@1  */
  YYSYMBOL_149_2 = 149,                    /* $@2  */
  YYSYMBOL_RECORD_FIELD_LIST = 150,        /* RECORD_FIELD_LIST  */
  YYSYMBOL_RECORD_FIELD = 151,             /* RECORD_FIELD  */
  YYSYMBOL_ENUM_VARIANT_LIST = 152,        /* ENUM_VARIANT_LIST  */
  YYSYMBOL_ENUM_VARIANT = 153,             /* ENUM_VARIANT  */
  YYSYMBOL_DECLARATION_STATEMENT_RULE = 154, /* DECLARATION_STATEMENT_RULE  */
  YYSYMBOL_DECLARATION_VARIABLE_LIST_RULE = 155, /* DECLARATION_VARIABLE_LIST_RULE  */
  YYSYMBOL_LOGIC_BLOCK = 156,              /* LOGIC_BLOCK  */
  YYSYMBOL_TOP_LEVEL_STATEMENT_LIST_RULE = 157, /* TOP_LEVEL_STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_BLOCK_RULE = 158,     /* STATEMENT_BLOCK_RULE  */
  YYSYMBOL_STATEMENT_LIST_RULE = 159,      /* STATEMENT_LIST_RULE  */
  YYSYMBOL_STATEMENT_RULE = 160,           /* STATEMENT_RULE  */
  YYSYMBOL_EXECUTABLE_STATEMENT_RULE = 161, /* EXECUTABLE_STATEMENT_RULE  */
  YYSYMBOL_RETURN_STATEMENT = 162,         /* RETURN_STATEMENT  */
  YYSYMBOL_INFER_STATEMENT = 163,          /* INFER_STATEMENT  */
  YYSYMBOL_TENSOR_DECLARATION = 164,       /* TENSOR_DECLARATION  */
  YYSYMBOL_TENSOR_INITIALIZER = 165,       /* TENSOR_INITIALIZER  */
  YYSYMBOL_TENSOR_VALUES = 166,            /* TENSOR_VALUES  */
  YYSYMBOL_TENSOR_NUMBER = 167,            /* TENSOR_NUMBER  */
  YYSYMBOL_MODEL_DECLARATION = 168,        /* MODEL_DECLARATION  */
  YYSYMBOL_169_3 = 169,                    /* $@3  */
  YYSYMBOL_MODEL_FIELD_LIST = 170,         /* MODEL_FIELD_LIST  */
  YYSYMBOL_MODEL_FIELD = 171,              /* MODEL_FIELD  */
  YYSYMBOL_BACKEND_LIST = 172,             /* BACKEND_LIST  */
  YYSYMBOL_GREENAI_CONTRACT = 173,         /* GREENAI_CONTRACT  */
  YYSYMBOL_174_4 = 174,                    /* $@4  */
  YYSYMBOL_CONTRACT_FIELD_LIST = 175,      /* CONTRACT_FIELD_LIST  */
  YYSYMBOL_CONTRACT_FIELD = 176,           /* CONTRACT_FIELD  */
  YYSYMBOL_BOUNDARY_LIST = 177,            /* BOUNDARY_LIST  */
  YYSYMBOL_GREENAI_MEASUREMENT = 178,      /* GREENAI_MEASUREMENT  */
  YYSYMBOL_179_5 = 179,                    /* $@5  */
  YYSYMBOL_MEASURE_FIELD_LIST = 180,       /* MEASURE_FIELD_LIST  */
  YYSYMBOL_MEASURE_FIELD = 181,            /* MEASURE_FIELD  */
  YYSYMBOL_C3ECO_DECLARATION = 182,        /* C3ECO_DECLARATION  */
  YYSYMBOL_183_6 = 183,                    /* $@6  */
  YYSYMBOL_184_7 = 184,                    /* $@7  */
  YYSYMBOL_185_8 = 185,                    /* $@8  */
  YYSYMBOL_186_9 = 186,                    /* $@9  */
  YYSYMBOL_187_10 = 187,                   /* $@10  */
  YYSYMBOL_188_11 = 188,                   /* $@11  */
  YYSYMBOL_189_12 = 189,                   /* $@12  */
  YYSYMBOL_190_13 = 190,                   /* $@13  */
  YYSYMBOL_191_14 = 191,                   /* $@14  */
  YYSYMBOL_192_15 = 192,                   /* $@15  */
  YYSYMBOL_193_16 = 193,                   /* $@16  */
  YYSYMBOL_C3ECO_FIELD_LIST = 194,         /* C3ECO_FIELD_LIST  */
  YYSYMBOL_C3ECO_FIELD = 195,              /* C3ECO_FIELD  */
  YYSYMBOL_C3ECO_FIELD_NAME = 196,         /* C3ECO_FIELD_NAME  */
  YYSYMBOL_C3ECO_IDENTIFIER_VALUE = 197,   /* C3ECO_IDENTIFIER_VALUE  */
  YYSYMBOL_FORMAT_NAME = 198,              /* FORMAT_NAME  */
  YYSYMBOL_PRECISION_NAME = 199,           /* PRECISION_NAME  */
  YYSYMBOL_BACKEND_NAME = 200,             /* BACKEND_NAME  */
  YYSYMBOL_MQ_NAME = 201,                  /* MQ_NAME  */
  YYSYMBOL_DQ_NAME = 202,                  /* DQ_NAME  */
  YYSYMBOL_BOUNDARY_NAME = 203,            /* BOUNDARY_NAME  */
  YYSYMBOL_AI_INFER_RULE = 204,            /* AI_INFER_RULE  */
  YYSYMBOL_GREENAI_REPORT_RULE = 205,      /* GREENAI_REPORT_RULE  */
  YYSYMBOL_EXPRESSION_RULE = 206,          /* EXPRESSION_RULE  */
  YYSYMBOL_EXPRESSION_LIST_OPT = 207,      /* EXPRESSION_LIST_OPT  */
  YYSYMBOL_EXPRESSION_LIST_RULE = 208,     /* EXPRESSION_LIST_RULE  */
  YYSYMBOL_VARIABLE_RULE = 209,            /* VARIABLE_RULE  */
  YYSYMBOL_READ_VARIABLE_LIST_RULE = 210,  /* READ_VARIABLE_LIST_RULE  */
  YYSYMBOL_PRINT_VARIABLE_LIST_RULE = 211  /* PRINT_VARIABLE_LIST_RULE  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;



/* Unqualified %code blocks.  */
#line 37 "scanner_parser/parser.yy"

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

#line 503 "parser.tab.cc"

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
#define YYLAST   1010

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  133
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  79
/* YYNRULES -- Number of rules.  */
#define YYNRULES  255
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  539

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   371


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
     125,   126,    16,    14,   129,    15,   124,    17,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   132,   123,
       2,     4,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   130,     2,   131,     2,     2,     2,     2,     2,     2,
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
     111,   112,   113,   114,   115,   116,   117,   118,   119,   120,
     121,   122
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   243,   243,   258,   259,   260,   261,   263,   279,   295,
     317,   318,   321,   322,   323,   324,   327,   328,   331,   332,
     334,   336,   340,   341,   344,   345,   347,   347,   347,   347,
     347,   347,   350,   350,   352,   352,   354,   356,   358,   362,
     363,   366,   369,   370,   373,   376,   377,   378,   381,   382,
     383,   384,   385,   394,   396,   397,   398,   400,   401,   404,
     405,   408,   409,   410,   411,   412,   413,   414,   415,   416,
     417,   418,   419,   420,   421,   422,   423,   424,   425,   426,
     427,   428,   429,   430,   431,   432,   433,   436,   437,   440,
     441,   443,   463,   483,   484,   485,   486,   487,   491,   492,
     493,   494,   496,   496,   497,   497,   498,   498,   498,   498,
     498,   498,   498,   498,   498,   498,   499,   499,   501,   501,
     502,   502,   503,   503,   503,   503,   503,   503,   503,   503,
     503,   503,   503,   504,   504,   506,   506,   507,   507,   508,
     508,   508,   511,   511,   512,   512,   513,   513,   514,   514,
     515,   515,   516,   516,   517,   517,   518,   518,   519,   519,
     520,   520,   521,   521,   522,   522,   524,   525,   526,   527,
     528,   529,   531,   532,   533,   534,   535,   536,   539,   540,
     541,   542,   543,   544,   545,   547,   547,   547,   547,   547,
     548,   548,   548,   548,   548,   548,   548,   549,   549,   549,
     549,   549,   549,   549,   549,   550,   550,   550,   550,   551,
     551,   551,   551,   552,   552,   552,   552,   552,   552,   554,
     563,   573,   574,   575,   576,   577,   578,   579,   580,   581,
     582,   583,   584,   585,   586,   587,   588,   589,   590,   591,
     592,   593,   594,   595,   598,   599,   602,   603,   606,   607,
     608,   609,   612,   613,   616,   617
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
  "STRING_LITERAL", "IDENTIFIER", "TYPE_IDENTIFIER", "AI_INFER_BUILTIN",
  "GREENAI_REPORT_BUILTIN", "INT_LITERAL", "FLOAT_LITERAL", "READ",
  "PRINT", "GOTO", "BREAK", "WHILE", "LOOP", "ELSE", "IF", "DEF", "INT",
  "FLOAT", "STRING", "VOID", "BOOL", "DOUBLE", "RETURN", "CONTINUE",
  "TRUE", "FALSE", "RECORD", "ENUM", "OPTION", "RESULT", "SLICE",
  "PACKAGE", "MODULE", "IMPORT", "AS", "MODEL", "FORMAT", "PATH", "TASK",
  "PRECISION", "INPUT_SHAPE", "OUTPUT_SHAPE", "BACKEND_PREFERENCE",
  "COMPACT", "QUALITY_GUARDRAIL", "GREENAI_CONTRACT_T", "FUNCTIONAL_UNIT",
  "SUCCESS_CRITERIA", "BOUNDARY", "MEASUREMENT_QUALITY", "DATA_QUALITY",
  "CARBON_FACTOR", "ENERGY_BUDGET_J", "CARBON_BUDGET_GCO2E",
  "EVIDENCE_RETENTION", "CLAIMS_MODE", "EVIDENCE_ONLY", "GREENAI_MEASURE",
  "INFER", "TENSOR", "CERTIFICATION_PROFILE", "CERTIFICATION", "WORKLOAD",
  "MEASUREMENT_PLAN", "AI_LIFECYCLE", "RAG_PIPELINE", "TOKEN_BUDGET",
  "MODEL_ROUTING", "GUARDRAILS", "INT8", "FP16", "FP32", "BF16", "INT4",
  "FP64", "ONNX", "ENGINE", "TORCHSCRIPT", "OPENVINO_IR", "GGUF",
  "TENSORRT", "ONNXRUNTIME_TENSORRT", "ONNXRUNTIME_CUDA",
  "ONNXRUNTIME_CPU", "OPENVINO", "LIBTORCH", "LLAMACPP", "FALLBACK", "MQ1",
  "MQ2", "MQ3", "MQ4", "DQ1", "DQ2", "DQ3", "DQ4", "LOCATION", "CI_CD",
  "THIRDPARTY", "ACCELERATOR", "COMPUTE", "STORAGE", "NETWORK", "';'",
  "'.'", "'('", "')'", "'{'", "'}'", "','", "'['", "']'", "':'", "$accept",
  "PROGRAMME_RULE", "MODULE_PREAMBLE_RULE", "PACKAGE_DECLARATION",
  "MODULE_DECLARATION", "IMPORT_DECLARATION", "IDENT_TOKEN", "MODULE_PATH",
  "IMPORT_ALIAS_OPT", "FUNCTION_LIST_RULE", "FUNCTION_RULE",
  "FUNCTION_PARAMETER_LIST_RULE", "DECLARATION_STATEMENT_LIST_RULE",
  "ShortType", "COMPOSITE_TYPE_DECLARATION", "$@1", "$@2",
  "RECORD_FIELD_LIST", "RECORD_FIELD", "ENUM_VARIANT_LIST", "ENUM_VARIANT",
  "DECLARATION_STATEMENT_RULE", "DECLARATION_VARIABLE_LIST_RULE",
  "LOGIC_BLOCK", "TOP_LEVEL_STATEMENT_LIST_RULE", "STATEMENT_BLOCK_RULE",
  "STATEMENT_LIST_RULE", "STATEMENT_RULE", "EXECUTABLE_STATEMENT_RULE",
  "RETURN_STATEMENT", "INFER_STATEMENT", "TENSOR_DECLARATION",
  "TENSOR_INITIALIZER", "TENSOR_VALUES", "TENSOR_NUMBER",
  "MODEL_DECLARATION", "$@3", "MODEL_FIELD_LIST", "MODEL_FIELD",
  "BACKEND_LIST", "GREENAI_CONTRACT", "$@4", "CONTRACT_FIELD_LIST",
  "CONTRACT_FIELD", "BOUNDARY_LIST", "GREENAI_MEASUREMENT", "$@5",
  "MEASURE_FIELD_LIST", "MEASURE_FIELD", "C3ECO_DECLARATION", "$@6", "$@7",
  "$@8", "$@9", "$@10", "$@11", "$@12", "$@13", "$@14", "$@15", "$@16",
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

#define YYPACT_NINF (-369)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -369,    19,   888,  -369,   -14,  -369,  -369,  -369,  -369,  -369,
    -369,     1,    36,    67,    87,    90,    10,    10,    10,  -369,
    -369,  -369,   383,   -14,  -369,   -78,    14,    22,    21,    31,
     104,   169,   175,  -369,  -369,   121,   215,   -27,   607,    77,
      22,  -369,   199,   217,  -369,  -369,   238,   238,   238,  -369,
     117,  -369,   247,   157,    89,  -369,   -65,   167,   178,  -369,
    -369,   261,    89,   335,   195,    89,    89,   477,   372,   209,
    -369,  -369,   325,   332,   337,   375,   391,   404,   367,   405,
     406,   416,   417,   419,   420,   422,   434,   436,  -369,    89,
     533,   295,  -369,   681,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,  -369,  -369,   336,   352,   290,   472,  -369,   350,   353,
    -369,  -369,   473,   357,   476,  -369,  -369,  -369,  -369,   -62,
    -369,  -369,   467,    89,    89,  -369,   474,   478,   -43,  -369,
     -17,   965,    13,   -16,   459,  -369,   225,   492,   225,   479,
     498,  -369,   305,  -369,   409,   418,   423,   437,   439,   421,
     310,   310,   441,   458,   460,   470,   475,   480,   481,   482,
     496,   241,   463,   424,  -369,  -369,  -369,  -369,  -369,  -369,
      89,    89,    89,    89,    89,    89,    89,    89,    89,    89,
      89,    89,    89,  -369,    89,  -369,   518,    15,     7,  -369,
     238,  -369,   -59,   965,   499,   415,    32,   471,   495,   582,
    -369,   261,  -369,    89,    89,  -369,    89,  -369,    89,   571,
     501,   504,  -369,  -369,  -369,  -369,  -369,  -369,   584,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,   586,   618,  -369,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,   992,   935,   523,   523,   150,   150,   150,   150,   144,
     144,  -369,  -369,  -369,   319,   509,  -369,   622,  -369,   521,
    -369,  -369,   634,    89,    89,  -369,    89,  -369,   626,    89,
     517,  -369,   965,   354,   368,   165,   526,   383,   383,  -369,
    -369,  -369,  -369,  -369,   522,   650,   650,  -369,  -369,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,   532,  -369,
    -369,   531,    68,   965,   530,   180,  -369,  -369,    89,  -369,
     535,   383,   537,   227,   456,   414,   648,     4,    92,   534,
     542,   543,   677,   706,   717,   729,   757,   769,   780,   788,
     794,  -369,  -369,  -369,   647,    89,    84,   526,   526,   109,
     651,   654,   310,   656,   657,   489,   346,   658,   545,  -369,
     659,   661,   662,   289,   234,   236,   562,   672,   675,   663,
     627,   594,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
     595,  -369,  -369,   847,   597,     9,   700,   599,  -369,   708,
     710,    -2,  -369,  -369,   610,   612,   614,   617,   619,   621,
     629,   630,   631,   645,   211,    89,  -369,  -369,  -369,  -369,
    -369,  -369,  -369,  -369,   633,   652,   664,   666,   669,   671,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,    17,  -369,
     673,   676,   745,  -369,   761,   680,   684,  -369,  -369,  -369,
    -369,  -369,  -369,    24,  -369,  -369,  -369,  -369,  -369,   688,
    -369,  -369,  -369,  -369,   689,   755,   691,   694,   695,   696,
    -369,  -369,   697,  -369,   699,   703,   704,   707,  -369,  -369,
    -369,   709,  -369,  -369,  -369,  -369,   715,   716,   718,  -369,
     719,   720,   369,  -369,  -369,  -369,    26,  -369,  -369,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,    89,   225,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,   489,  -369,  -369,
     773,   804,  -369,  -369,  -369,   289,  -369,  -369,   724,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,    -5,  -369,   255,  -369,
    -369,   726,   727,  -369,  -369,  -369,  -369,  -369,  -369
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       3,     0,     0,     1,    52,    26,    27,    29,    30,    31,
      28,     0,     0,     0,     0,     0,     0,     0,     0,     4,
       5,     6,    19,    52,    47,     0,    50,    46,     0,     0,
       0,     0,     0,    12,    13,     0,     0,    16,     0,     0,
      45,    25,     0,     0,    32,    34,     0,     0,     0,     7,
       0,     8,     0,     0,     0,   241,   248,     0,     0,   239,
     240,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     242,   243,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    86,     0,
       0,     0,     2,    53,    71,    55,    67,    66,    62,    61,
      63,    64,    65,     0,     0,     0,   238,    24,     0,    48,
      40,    43,     0,     0,     0,    14,    15,    17,     9,   248,
     234,   238,     0,   245,     0,    85,     0,     0,   248,   253,
       0,   255,     0,     0,     0,    81,     0,   238,     0,     0,
       0,    88,     0,    68,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    58,    59,    18,    54,    84,    83,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    69,     0,    51,     0,     0,     0,    36,
       0,    38,   250,   247,     0,   244,     0,     0,     0,     0,
      80,     0,    82,     0,     0,    77,     0,    76,     0,    72,
       0,     0,    87,   102,   118,   146,   150,   135,     0,   196,
     190,   192,   193,   194,   191,   195,     0,     0,   142,   144,
     148,   152,   154,   156,   158,   160,   162,   235,    60,    56,
      57,   232,   233,   230,   231,   226,   227,   228,   229,   221,
     222,   223,   224,   225,     0,     0,    33,     0,    39,     0,
      35,    42,     0,   245,     0,   236,     0,   249,     0,     0,
     250,   252,   254,     0,     0,     0,     0,    23,    23,   105,
     121,   165,   165,   138,     0,    93,    93,   165,   165,   165,
     165,   165,   165,   165,   165,   165,    70,    49,     0,    44,
      37,     0,     0,   246,     0,     0,    78,    79,     0,    73,
       0,    22,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    41,   237,   251,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   104,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   120,    10,    11,   175,   176,   177,   173,   174,
       0,   172,   164,     0,     0,     0,     0,     0,   137,     0,
       0,     0,    91,    92,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    74,    21,    20,   185,
     186,   187,   188,   189,     0,     0,     0,     0,     0,     0,
     197,   198,   199,   200,   201,   202,   203,   204,     0,   117,
       0,     0,     0,   103,     0,     0,     0,   217,   218,   214,
     213,   215,   216,     0,   134,   205,   206,   207,   208,     0,
     209,   210,   211,   212,     0,     0,     0,     0,     0,     0,
     119,   147,     0,   178,     0,     0,     0,     0,   183,   184,
     182,     0,   180,   181,   179,   151,     0,     0,     0,   136,
       0,     0,     0,    98,    99,    95,     0,    96,   143,   145,
     149,   153,   155,   157,   159,   161,   163,   219,     0,     0,
     106,   107,   108,   109,   110,   111,   112,     0,   113,   114,
       0,     0,   122,   123,   124,     0,   125,   126,     0,   128,
     129,   131,   132,   166,   168,   169,   170,   171,   167,   140,
     139,   141,    90,    89,   100,   101,     0,    94,     0,    75,
     116,     0,     0,   133,   127,    97,   220,   115,   130
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -369,  -369,  -369,  -369,  -369,  -369,  -369,   397,  -369,  -369,
    -369,   508,   829,   -31,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,   -18,   759,  -369,  -369,  -135,  -369,   690,   -29,  -369,
    -369,  -369,   569,  -369,   340,  -369,  -369,  -369,  -369,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,   702,  -369,  -369,  -369,  -369,  -149,   364,   490,   497,
    -368,  -369,  -369,   -54,   606,  -369,   -32,  -369,  -369
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    19,    20,    21,   371,    35,    53,    38,
      91,   310,   311,    23,    24,   110,   111,   187,   258,   188,
     261,    25,    27,    92,    93,    94,   163,   164,   165,    96,
      97,    98,   320,   476,   477,    99,   279,   313,   349,   418,
     100,   280,   314,   362,   433,   101,   283,   317,   378,   102,
     287,   288,   281,   289,   282,   290,   291,   292,   293,   294,
     295,   315,   372,   373,   461,   404,   226,   419,   439,   444,
     434,   103,   104,   105,   194,   195,   121,   130,   132
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
     120,   207,   227,   209,    39,   464,   106,    26,   131,    95,
     472,   136,   138,   472,   142,   112,   113,   114,   204,     3,
     473,   474,    28,   473,   474,   375,   376,    52,   259,   129,
     466,    33,    34,   137,   467,   161,   140,   170,   171,   172,
     173,   174,   175,   176,   177,    41,   178,   179,   180,   181,
     182,     5,     6,     7,     8,     9,    10,    29,   106,   122,
     123,   106,   122,   123,   167,   124,   263,   125,   124,   193,
     196,   264,   162,   170,   171,   172,   173,   174,   175,   176,
     177,   199,   178,   179,   180,   181,   182,   124,    30,   170,
     171,   172,   173,   174,   175,   176,   177,    50,   178,   179,
     180,   181,   182,   379,    54,   380,   200,   205,    31,    55,
     119,    32,   201,    46,    59,    60,   241,   242,   243,   244,
     245,   246,   247,   248,   249,   250,   251,   252,   253,   475,
     254,   106,   377,    70,    71,   260,   202,   533,   115,   116,
     496,   309,   203,   256,    42,   162,   497,   504,    44,   272,
     273,    43,   274,   505,   275,   526,   257,   527,    45,   262,
     180,   181,   182,   267,   178,   179,   180,   181,   182,   271,
     170,   171,   172,   173,   174,   175,   176,   177,    47,   178,
     179,   180,   181,   182,    48,   170,   171,   172,   173,   174,
     175,   176,   177,   407,   178,   179,   180,   181,   182,   333,
     107,   396,   397,   398,   399,   400,   401,   402,   403,   193,
     302,    90,   303,   395,    89,   305,   170,   171,   172,   173,
     174,   175,   176,   177,   108,   178,   179,   180,   181,   182,
     170,   171,   172,   173,   174,   175,   176,   177,   109,   178,
     179,   180,   181,   182,    49,    50,   170,   171,   172,   173,
     174,   175,   176,   177,   336,   178,   179,   180,   181,   182,
     170,   171,   172,   173,   174,   175,   176,   177,   117,   178,
     179,   180,   181,   182,     5,     6,     7,     8,     9,    10,
     118,   394,   128,   339,   340,   341,   342,   343,   344,   345,
     346,   347,   126,    39,   308,   170,   171,   172,   173,   174,
     175,   176,   177,   127,   178,   179,   180,   181,   182,   335,
     170,   171,   172,   173,   174,   175,   176,   177,   135,   178,
     179,   180,   181,   182,   170,   171,   172,   173,   174,   175,
     176,   177,   143,   178,   179,   180,   181,   182,    51,    50,
     488,   489,   435,   436,   437,   438,   144,   219,   440,   441,
     442,   443,    90,   145,   529,   348,   133,   134,   146,   170,
     171,   172,   173,   174,   175,   176,   177,   237,   178,   179,
     180,   181,   182,   170,   171,   172,   173,   174,   175,   176,
     177,   536,   178,   179,   180,   181,   182,    54,   150,   151,
     420,   421,    55,   119,   524,   525,   147,    59,    60,   220,
     221,   222,   223,   224,   225,     4,   427,   428,   429,   430,
     431,   432,   148,   183,    36,    37,    70,    71,   166,     5,
       6,     7,     8,     9,    10,   149,   152,   153,   212,    11,
      12,    13,    14,    15,   528,   363,   364,   154,   155,    54,
     156,   157,   296,   158,    55,    56,     4,    57,    58,    59,
      60,    61,    62,    63,    64,   159,    65,   160,    66,   168,
       5,     6,     7,     8,     9,    10,    68,    69,    70,    71,
      11,    12,    13,    14,    15,   169,   184,   306,   365,    72,
     366,   185,   367,   186,   189,   368,   190,   191,   192,    73,
      74,   307,    75,   206,   197,   141,   208,    89,   198,   139,
     210,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,     5,     6,     7,     8,     9,    10,   211,
     350,   369,   351,   352,   353,   354,   355,   356,   357,   358,
     359,   360,   174,   175,   176,   177,   213,   178,   179,   180,
     181,   182,   370,   255,   266,   214,   218,    88,    54,    89,
     215,    90,   239,    55,    56,     4,    57,    58,    59,    60,
      61,    62,    63,    64,   216,    65,   217,    66,   228,     5,
       6,     7,     8,     9,    10,    68,    69,    70,    71,    11,
      12,    13,    14,    15,   361,   229,   238,   230,    72,   410,
     411,   412,   413,   414,   415,   416,   417,   231,    73,    74,
     268,    75,   232,   270,   276,   284,   285,   233,   234,   235,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,    54,   236,   269,   265,   277,    55,    56,   278,
      57,    58,    59,    60,    61,    62,    63,    64,   286,    65,
     297,    66,    67,   298,   299,   300,   304,   264,   318,    68,
      69,    70,    71,    90,   319,   331,    88,   332,    89,   334,
      90,   337,    72,   338,   381,   382,   383,   393,   423,   363,
     364,   405,    73,    74,   406,    75,   408,   409,   445,   422,
     424,   425,   426,   448,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,    54,   446,   363,   364,
     447,    55,    56,   449,    57,    58,    59,    60,    61,    62,
      63,    64,   365,    65,   366,    66,   367,   450,   451,   368,
     465,   468,   469,    68,    69,    70,    71,   363,   364,   470,
      88,   471,    89,   478,    90,   479,    72,   480,   363,   364,
     481,   365,   482,   366,   483,   367,    73,    74,   368,    75,
     363,   364,   484,   485,   486,   369,   490,   500,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
     365,   487,   366,   501,   367,   491,   374,   368,   363,   364,
     508,   365,    40,   366,   369,   367,   312,   492,   368,   493,
     363,   364,   494,   365,   495,   366,   498,   367,   531,   499,
     368,   363,   364,   502,    88,   384,    89,   503,    90,   363,
     364,   506,   507,   369,   509,   363,   364,   510,   511,   512,
     513,   365,   514,   366,   369,   367,   515,   516,   368,   532,
     517,    22,   518,   365,   385,   366,   369,   367,   519,   520,
     368,   521,   522,   523,   365,   386,   366,   534,   367,   537,
     538,   368,   365,   240,   366,   321,   367,   387,   365,   368,
     366,   530,   367,   462,   369,   368,   535,   452,   453,   301,
     463,     0,   454,   455,     0,     0,   369,     0,     0,     0,
       0,     0,     0,     0,     0,   388,     0,   369,     0,     0,
       0,   456,   457,     0,     0,   369,     0,   389,     0,     0,
       0,   369,     0,     0,     0,     0,     0,     0,   390,     0,
       4,     0,     0,     0,     0,     0,   391,     0,     0,     0,
       0,     0,   392,   458,     5,     6,     7,     8,     9,    10,
       0,     0,     0,     0,    11,    12,    13,    14,    15,    16,
      17,    18,   172,   173,   174,   175,   176,   177,     0,   178,
     179,   180,   181,   182,   459,   435,   436,   437,   438,   440,
     441,   442,   443,   460,   427,   428,   429,   430,   431,   432,
     170,   171,   172,   173,   174,   175,   176,   177,     0,   178,
     179,   180,   181,   182,   316,     0,     0,     0,     0,   322,
     323,   324,   325,   326,   327,   328,   329,   330,   171,   172,
     173,   174,   175,   176,   177,     0,   178,   179,   180,   181,
     182
};

static const yytype_int16 yycheck[] =
{
      54,   136,   151,   138,    22,   373,    38,    21,    62,    38,
      15,    65,    66,    15,    68,    46,    47,    48,    34,     0,
      25,    26,    21,    25,    26,    21,    22,    54,    21,    61,
      21,    21,    22,    65,    25,    89,    67,     5,     6,     7,
       8,     9,    10,    11,    12,   123,    14,    15,    16,    17,
      18,    36,    37,    38,    39,    40,    41,    21,    90,   124,
     125,    93,   124,   125,    93,   130,   125,   132,   130,   123,
     124,   130,    90,     5,     6,     7,     8,     9,    10,    11,
      12,   124,    14,    15,    16,    17,    18,   130,    21,     5,
       6,     7,     8,     9,    10,    11,    12,   124,    14,    15,
      16,    17,    18,    11,    15,    13,   123,   123,    21,    20,
      21,    21,   129,     9,    25,    26,   170,   171,   172,   173,
     174,   175,   176,   177,   178,   179,   180,   181,   182,   131,
     184,   163,   128,    44,    45,   128,   123,   505,    21,    22,
     123,   276,   129,   128,   130,   163,   129,   123,   127,   203,
     204,   129,   206,   129,   208,   129,   187,   131,   127,   190,
      16,    17,    18,   131,    14,    15,    16,    17,    18,   201,
       5,     6,     7,     8,     9,    10,    11,    12,     9,    14,
      15,    16,    17,    18,     9,     5,     6,     7,     8,     9,
      10,    11,    12,   342,    14,    15,    16,    17,    18,   131,
     123,   336,   337,   338,    95,    96,    97,    98,    99,   263,
     264,   127,   266,   129,   125,   269,     5,     6,     7,     8,
       9,    10,    11,    12,    25,    14,    15,    16,    17,    18,
       5,     6,     7,     8,     9,    10,    11,    12,    21,    14,
      15,    16,    17,    18,   123,   124,     5,     6,     7,     8,
       9,    10,    11,    12,   308,    14,    15,    16,    17,    18,
       5,     6,     7,     8,     9,    10,    11,    12,    21,    14,
      15,    16,    17,    18,    36,    37,    38,    39,    40,    41,
     123,   335,    21,    56,    57,    58,    59,    60,    61,    62,
      63,    64,   125,   311,   129,     5,     6,     7,     8,     9,
      10,    11,    12,   125,    14,    15,    16,    17,    18,   129,
       5,     6,     7,     8,     9,    10,    11,    12,   123,    14,
      15,    16,    17,    18,     5,     6,     7,     8,     9,    10,
      11,    12,   123,    14,    15,    16,    17,    18,   123,   124,
     129,   395,   108,   109,   110,   111,    21,    37,   112,   113,
     114,   115,   127,    21,   489,   128,    21,    22,    21,     5,
       6,     7,     8,     9,    10,    11,    12,   126,    14,    15,
      16,    17,    18,     5,     6,     7,     8,     9,    10,    11,
      12,   126,    14,    15,    16,    17,    18,    15,    21,    22,
      44,    45,    20,    21,    25,    26,    21,    25,    26,    89,
      90,    91,    92,    93,    94,    22,   117,   118,   119,   120,
     121,   122,    21,   123,    17,    18,    44,    45,   123,    36,
      37,    38,    39,    40,    41,    21,    21,    21,   123,    46,
      47,    48,    49,    50,   488,    21,    22,    21,    21,    15,
      21,    21,   123,    21,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    21,    32,    21,    34,   123,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,   123,     4,   123,    64,    55,
      66,   131,    68,   130,    11,    71,   129,    11,    21,    65,
      66,   123,    68,    34,    20,   123,     4,   125,    20,    22,
      21,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,    88,    36,    37,    38,    39,    40,    41,    21,
      64,   107,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,     9,    10,    11,    12,   127,    14,    15,    16,
      17,    18,   128,    25,   129,   127,   125,   123,    15,   125,
     127,   127,   128,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,   127,    32,   127,    34,   127,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,   128,   127,   123,   127,    55,   100,
     101,   102,   103,   104,   105,   106,   107,   127,    65,    66,
     129,    68,   127,    21,    33,    21,    20,   127,   127,   127,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,    88,    15,   127,   129,   126,   125,    20,    21,   125,
      23,    24,    25,    26,    27,    28,    29,    30,    20,    32,
     131,    34,    35,    21,   123,    11,    20,   130,   126,    42,
      43,    44,    45,   127,     4,   123,   123,   126,   125,   129,
     127,   126,    55,   126,   130,   123,   123,    20,   123,    21,
      22,    20,    65,    66,    20,    68,    20,    20,   116,    21,
      21,    20,    20,    20,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,    88,    15,    25,    21,    22,
      25,    20,    21,    76,    23,    24,    25,    26,    27,    28,
      29,    30,    64,    32,    66,    34,    68,   123,   123,    71,
     123,    21,   123,    42,    43,    44,    45,    21,    22,    21,
     123,    21,   125,   123,   127,   123,    55,   123,    21,    22,
     123,    64,   123,    66,   123,    68,    65,    66,    71,    68,
      21,    22,   123,   123,   123,   107,   123,    12,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,    88,
      64,   126,    66,    12,    68,   123,   128,    71,    21,    22,
      25,    64,    23,    66,   107,    68,   278,   123,    71,   123,
      21,    22,   123,    64,   123,    66,   123,    68,    25,   123,
      71,    21,    22,   123,   123,   128,   125,   123,   127,    21,
      22,   123,   123,   107,   123,    21,    22,   123,   123,   123,
     123,    64,   123,    66,   107,    68,   123,   123,    71,    25,
     123,     2,   123,    64,   128,    66,   107,    68,   123,   123,
      71,   123,   123,   123,    64,   128,    66,   123,    68,   123,
     123,    71,    64,   163,    66,   286,    68,   128,    64,    71,
      66,   497,    68,   373,   107,    71,   526,    20,    21,   263,
     373,    -1,    25,    26,    -1,    -1,   107,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   128,    -1,   107,    -1,    -1,
      -1,    44,    45,    -1,    -1,   107,    -1,   128,    -1,    -1,
      -1,   107,    -1,    -1,    -1,    -1,    -1,    -1,   128,    -1,
      22,    -1,    -1,    -1,    -1,    -1,   128,    -1,    -1,    -1,
      -1,    -1,   128,    76,    36,    37,    38,    39,    40,    41,
      -1,    -1,    -1,    -1,    46,    47,    48,    49,    50,    51,
      52,    53,     7,     8,     9,    10,    11,    12,    -1,    14,
      15,    16,    17,    18,   107,   108,   109,   110,   111,   112,
     113,   114,   115,   116,   117,   118,   119,   120,   121,   122,
       5,     6,     7,     8,     9,    10,    11,    12,    -1,    14,
      15,    16,    17,    18,   282,    -1,    -1,    -1,    -1,   287,
     288,   289,   290,   291,   292,   293,   294,   295,     6,     7,
       8,     9,    10,    11,    12,    -1,    14,    15,    16,    17,
      18
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   134,   135,     0,    22,    36,    37,    38,    39,    40,
      41,    46,    47,    48,    49,    50,    51,    52,    53,   136,
     137,   138,   145,   146,   147,   154,    21,   155,    21,    21,
      21,    21,    21,    21,    22,   140,   140,   140,   142,   154,
     155,   123,   130,   129,   127,   127,     9,     9,     9,   123,
     124,   123,    54,   141,    15,    20,    21,    23,    24,    25,
      26,    27,    28,    29,    30,    32,    34,    35,    42,    43,
      44,    45,    55,    65,    66,    68,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,    88,   123,   125,
     127,   143,   156,   157,   158,   161,   162,   163,   164,   168,
     173,   178,   182,   204,   205,   206,   209,   123,    25,    21,
     148,   149,   146,   146,   146,    21,    22,    21,   123,    21,
     206,   209,   124,   125,   130,   132,   125,   125,    21,   209,
     210,   206,   211,    21,    22,   123,   206,   209,   206,    22,
     146,   123,   206,   123,    21,    21,    21,    21,    21,    21,
      21,    22,    21,    21,    21,    21,    21,    21,    21,    21,
      21,   206,   154,   159,   160,   161,   123,   161,   123,   123,
       5,     6,     7,     8,     9,    10,    11,    12,    14,    15,
      16,    17,    18,   123,     4,   131,   130,   150,   152,    11,
     129,    11,    21,   206,   207,   208,   206,    20,    20,   124,
     123,   129,   123,   129,    34,   123,    34,   158,     4,   158,
      21,    21,   123,   127,   127,   127,   127,   127,   125,    37,
      89,    90,    91,    92,    93,    94,   199,   199,   127,   127,
     127,   127,   127,   127,   127,   127,   127,   126,   123,   128,
     160,   206,   206,   206,   206,   206,   206,   206,   206,   206,
     206,   206,   206,   206,   206,    25,   128,   146,   151,    21,
     128,   153,   146,   125,   130,   126,   129,   131,   129,   129,
      21,   209,   206,   206,   206,   206,    33,   125,   125,   169,
     174,   185,   187,   179,    21,    20,    20,   183,   184,   186,
     188,   189,   190,   191,   192,   193,   123,   131,    21,   123,
      11,   207,   206,   206,    20,   206,   123,   123,   129,   158,
     144,   145,   144,   170,   175,   194,   194,   180,   126,     4,
     165,   165,   194,   194,   194,   194,   194,   194,   194,   194,
     194,   123,   126,   131,   129,   129,   206,   126,   126,    56,
      57,    58,    59,    60,    61,    62,    63,    64,   128,   171,
      64,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,   128,   176,    21,    22,    64,    66,    68,    71,   107,
     128,   139,   195,   196,   128,    21,    22,   128,   181,    11,
      13,   130,   123,   123,   128,   128,   128,   128,   128,   128,
     128,   128,   128,    20,   206,   129,   158,   158,   158,    95,
      96,    97,    98,    99,   198,    20,    20,   199,    20,    20,
     100,   101,   102,   103,   104,   105,   106,   107,   172,   200,
      44,    45,    21,   123,    21,    20,    20,   117,   118,   119,
     120,   121,   122,   177,   203,   108,   109,   110,   111,   201,
     112,   113,   114,   115,   202,   116,    25,    25,    20,    76,
     123,   123,    20,    21,    25,    26,    44,    45,    76,   107,
     116,   197,   201,   202,   203,   123,    21,    25,    21,   123,
      21,    21,    15,    25,    26,   131,   166,   167,   123,   123,
     123,   123,   123,   123,   123,   123,   123,   126,   129,   206,
     123,   123,   123,   123,   123,   123,   123,   129,   123,   123,
      12,    12,   123,   123,   123,   129,   123,   123,    25,   123,
     123,   123,   123,   123,   123,   123,   123,   123,   123,   123,
     123,   123,   123,   123,    25,    26,   129,   131,   206,   158,
     200,    25,    25,   203,   123,   167,   126,   123,   123
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   133,   134,   135,   135,   135,   135,   136,   137,   138,
     139,   139,   140,   140,   140,   140,   141,   141,   142,   142,
     143,   143,   144,   144,   145,   145,   146,   146,   146,   146,
     146,   146,   148,   147,   149,   147,   147,   147,   147,   150,
     150,   151,   152,   152,   153,   154,   154,   154,   155,   155,
     155,   155,   155,   156,   157,   157,   158,   159,   159,   160,
     160,   161,   161,   161,   161,   161,   161,   161,   161,   161,
     161,   161,   161,   161,   161,   161,   161,   161,   161,   161,
     161,   161,   161,   161,   161,   161,   161,   162,   162,   163,
     163,   164,   164,   165,   165,   165,   166,   166,   167,   167,
     167,   167,   169,   168,   170,   170,   171,   171,   171,   171,
     171,   171,   171,   171,   171,   171,   172,   172,   174,   173,
     175,   175,   176,   176,   176,   176,   176,   176,   176,   176,
     176,   176,   176,   177,   177,   179,   178,   180,   180,   181,
     181,   181,   183,   182,   184,   182,   185,   182,   186,   182,
     187,   182,   188,   182,   189,   182,   190,   182,   191,   182,
     192,   182,   193,   182,   194,   194,   195,   195,   195,   195,
     195,   195,   196,   196,   196,   196,   196,   196,   197,   197,
     197,   197,   197,   197,   197,   198,   198,   198,   198,   198,
     199,   199,   199,   199,   199,   199,   199,   200,   200,   200,
     200,   200,   200,   200,   200,   201,   201,   201,   201,   202,
     202,   202,   202,   203,   203,   203,   203,   203,   203,   204,
     205,   206,   206,   206,   206,   206,   206,   206,   206,   206,
     206,   206,   206,   206,   206,   206,   206,   206,   206,   206,
     206,   206,   206,   206,   207,   207,   208,   208,   209,   209,
     209,   209,   210,   210,   211,   211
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
       2,     1,     1,     1,     1,     1,     1,     1,     2,     2,
       4,     1,     3,     5,     7,     9,     3,     3,     5,     5,
       3,     2,     3,     2,     2,     2,     1,     3,     2,     8,
       8,     6,     6,     0,     4,     3,     1,     3,     1,     1,
       2,     2,     0,     7,     2,     0,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     5,     3,     1,     0,     7,
       2,     0,     3,     3,     3,     3,     3,     4,     3,     3,
       5,     3,     3,     3,     1,     0,     7,     2,     0,     3,
       3,     3,     0,     7,     0,     7,     0,     7,     0,     7,
       0,     7,     0,     7,     0,     7,     0,     7,     0,     7,
       0,     7,     0,     7,     2,     0,     3,     3,     3,     3,
       3,     3,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     8,
      10,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     2,     3,     4,     6,     1,     1,
       1,     1,     1,     1,     1,     0,     3,     1,     1,     4,
       3,     6,     3,     1,     3,     1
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
#line 244 "scanner_parser/parser.yy"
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
#line 2075 "parser.tab.cc"
    break;

  case 3: /* MODULE_PREAMBLE_RULE: %empty  */
#line 258 "scanner_parser/parser.yy"
             { shorthand_ensure_module_preamble((yyloc)); }
#line 2081 "parser.tab.cc"
    break;

  case 7: /* PACKAGE_DECLARATION: PACKAGE MODULE_PATH ';'  */
#line 264 "scanner_parser/parser.yy"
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
#line 2100 "parser.tab.cc"
    break;

  case 8: /* MODULE_DECLARATION: MODULE MODULE_PATH ';'  */
#line 280 "scanner_parser/parser.yy"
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
#line 2119 "parser.tab.cc"
    break;

  case 9: /* IMPORT_DECLARATION: IMPORT MODULE_PATH IMPORT_ALIAS_OPT ';'  */
#line 296 "scanner_parser/parser.yy"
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
#line 2143 "parser.tab.cc"
    break;

  case 10: /* IDENT_TOKEN: IDENTIFIER  */
#line 317 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2149 "parser.tab.cc"
    break;

  case 11: /* IDENT_TOKEN: TYPE_IDENTIFIER  */
#line 318 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(yyvsp[0].string_val); }
#line 2155 "parser.tab.cc"
    break;

  case 12: /* MODULE_PATH: IDENTIFIER  */
#line 321 "scanner_parser/parser.yy"
                 { current_module_path = string((yyvsp[0].string_val)); }
#line 2161 "parser.tab.cc"
    break;

  case 13: /* MODULE_PATH: TYPE_IDENTIFIER  */
#line 322 "scanner_parser/parser.yy"
                      { current_module_path = string((yyvsp[0].string_val)); }
#line 2167 "parser.tab.cc"
    break;

  case 14: /* MODULE_PATH: MODULE_PATH '.' IDENTIFIER  */
#line 323 "scanner_parser/parser.yy"
                                 { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2173 "parser.tab.cc"
    break;

  case 15: /* MODULE_PATH: MODULE_PATH '.' TYPE_IDENTIFIER  */
#line 324 "scanner_parser/parser.yy"
                                      { current_module_path += "."; current_module_path += string((yyvsp[0].string_val)); }
#line 2179 "parser.tab.cc"
    break;

  case 16: /* IMPORT_ALIAS_OPT: %empty  */
#line 327 "scanner_parser/parser.yy"
             { current_import_alias.clear(); }
#line 2185 "parser.tab.cc"
    break;

  case 17: /* IMPORT_ALIAS_OPT: AS IDENTIFIER  */
#line 328 "scanner_parser/parser.yy"
                    { current_import_alias = string((yyvsp[0].string_val)); }
#line 2191 "parser.tab.cc"
    break;

  case 18: /* FUNCTION_LIST_RULE: FUNCTION_LIST_RULE FUNCTION_RULE ';'  */
#line 331 "scanner_parser/parser.yy"
                                           { (yyval.functions)=(yyvsp[-2].functions); (yyval.functions)->push_back((yyvsp[-1].function)); located((yyval.functions), (yyloc)); }
#line 2197 "parser.tab.cc"
    break;

  case 19: /* FUNCTION_LIST_RULE: %empty  */
#line 332 "scanner_parser/parser.yy"
             { (yyval.functions)=located(new AST_FUNCTION_LIST_RULE(), (yyloc)); }
#line 2203 "parser.tab.cc"
    break;

  case 20: /* FUNCTION_RULE: DEF ShortType IDENTIFIER '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 335 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE((yyvsp[-5].type),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2209 "parser.tab.cc"
    break;

  case 21: /* FUNCTION_RULE: DEF TYPE_IDENTIFIER IDENTIFIER '(' FUNCTION_PARAMETER_LIST_RULE ')' STATEMENT_BLOCK_RULE  */
#line 337 "scanner_parser/parser.yy"
    { (yyvsp[0].block_statement)->setLexicalScope(false); (yyval.function)=located(new AST_FUNCTION_RULE(string((yyvsp[-5].string_val)),(yyvsp[-4].string_val),(yyvsp[-2].decl_block),(yyvsp[0].block_statement)), (yyloc)); }
#line 2215 "parser.tab.cc"
    break;

  case 22: /* FUNCTION_PARAMETER_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE  */
#line 340 "scanner_parser/parser.yy"
                                      { (yyval.decl_block)=(yyvsp[0].decl_block); }
#line 2221 "parser.tab.cc"
    break;

  case 23: /* FUNCTION_PARAMETER_LIST_RULE: %empty  */
#line 341 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2227 "parser.tab.cc"
    break;

  case 24: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_LIST_RULE DECLARATION_STATEMENT_RULE ';'  */
#line 344 "scanner_parser/parser.yy"
                                                                     { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back((yyvsp[-1].decl_block)); located((yyval.decl_block), (yyloc)); }
#line 2233 "parser.tab.cc"
    break;

  case 25: /* DECLARATION_STATEMENT_LIST_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 345 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=(yyvsp[-1].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2239 "parser.tab.cc"
    break;

  case 26: /* ShortType: INT  */
#line 347 "scanner_parser/parser.yy"
               {(yyval.type)=ShortType::Int;}
#line 2245 "parser.tab.cc"
    break;

  case 27: /* ShortType: FLOAT  */
#line 347 "scanner_parser/parser.yy"
                                            {(yyval.type)=ShortType::Float;}
#line 2251 "parser.tab.cc"
    break;

  case 28: /* ShortType: DOUBLE  */
#line 347 "scanner_parser/parser.yy"
                                                                            {(yyval.type)=ShortType::Float;}
#line 2257 "parser.tab.cc"
    break;

  case 29: /* ShortType: STRING  */
#line 347 "scanner_parser/parser.yy"
                                                                                                            {(yyval.type)=ShortType::String;}
#line 2263 "parser.tab.cc"
    break;

  case 30: /* ShortType: VOID  */
#line 347 "scanner_parser/parser.yy"
                                                                                                                                           {(yyval.type)=ShortType::Void;}
#line 2269 "parser.tab.cc"
    break;

  case 31: /* ShortType: BOOL  */
#line 347 "scanner_parser/parser.yy"
                                                                                                                                                                        {(yyval.type)=ShortType::Boolean;}
#line 2275 "parser.tab.cc"
    break;

  case 32: /* $@1: %empty  */
#line 350 "scanner_parser/parser.yy"
                            { current_composite = AST_COMPOSITE_TYPE_DECLARATION(); current_composite.kind = CompositeTypeKind::Record; current_composite.name = string((yyvsp[-1].string_val)); }
#line 2281 "parser.tab.cc"
    break;

  case 33: /* COMPOSITE_TYPE_DECLARATION: RECORD IDENTIFIER '{' $@1 RECORD_FIELD_LIST '}'  */
#line 351 "scanner_parser/parser.yy"
      { (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(current_composite); }
#line 2287 "parser.tab.cc"
    break;

  case 34: /* $@2: %empty  */
#line 352 "scanner_parser/parser.yy"
                          { current_composite = AST_COMPOSITE_TYPE_DECLARATION(); current_composite.kind = CompositeTypeKind::Enum; current_composite.name = string((yyvsp[-1].string_val)); }
#line 2293 "parser.tab.cc"
    break;

  case 35: /* COMPOSITE_TYPE_DECLARATION: ENUM IDENTIFIER '{' $@2 ENUM_VARIANT_LIST '}'  */
#line 353 "scanner_parser/parser.yy"
      { (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(current_composite); }
#line 2299 "parser.tab.cc"
    break;

  case 36: /* COMPOSITE_TYPE_DECLARATION: OPTION IDENTIFIER LESS ShortType GREATER  */
#line 355 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Option; d.name = string((yyvsp[-3].string_val)); d.payload_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2305 "parser.tab.cc"
    break;

  case 37: /* COMPOSITE_TYPE_DECLARATION: RESULT IDENTIFIER LESS ShortType ',' ShortType GREATER  */
#line 357 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Result; d.name = string((yyvsp[-5].string_val)); d.payload_type = (yyvsp[-3].type); d.error_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2311 "parser.tab.cc"
    break;

  case 38: /* COMPOSITE_TYPE_DECLARATION: SLICE IDENTIFIER LESS ShortType GREATER  */
#line 359 "scanner_parser/parser.yy"
      { AST_COMPOSITE_TYPE_DECLARATION d; d.kind = CompositeTypeKind::Slice; d.name = string((yyvsp[-3].string_val)); d.payload_type = (yyvsp[-1].type); (yyval.decl_block) = located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(d); }
#line 2317 "parser.tab.cc"
    break;

  case 41: /* RECORD_FIELD: ShortType IDENTIFIER ';'  */
#line 366 "scanner_parser/parser.yy"
                               { current_composite.fields.push_back(AST_COMPOSITE_FIELD{string((yyvsp[-1].string_val)), (yyvsp[-2].type)}); }
#line 2323 "parser.tab.cc"
    break;

  case 44: /* ENUM_VARIANT: IDENTIFIER ';'  */
#line 373 "scanner_parser/parser.yy"
                     { current_composite.variants.push_back(string((yyvsp[-1].string_val))); }
#line 2329 "parser.tab.cc"
    break;

  case 45: /* DECLARATION_STATEMENT_RULE: ShortType DECLARATION_VARIABLE_LIST_RULE  */
#line 376 "scanner_parser/parser.yy"
                                               { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setType((yyvsp[-1].type)); located((yyval.decl_block), (yyloc)); }
#line 2335 "parser.tab.cc"
    break;

  case 46: /* DECLARATION_STATEMENT_RULE: TYPE_IDENTIFIER DECLARATION_VARIABLE_LIST_RULE  */
#line 377 "scanner_parser/parser.yy"
                                                     { (yyval.decl_block)=(yyvsp[0].decl_block); (yyval.decl_block)->setCompositeType(string((yyvsp[-1].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2341 "parser.tab.cc"
    break;

  case 47: /* DECLARATION_STATEMENT_RULE: COMPOSITE_TYPE_DECLARATION  */
#line 378 "scanner_parser/parser.yy"
                                 { (yyval.decl_block)=(yyvsp[0].decl_block); located((yyval.decl_block), (yyloc)); }
#line 2347 "parser.tab.cc"
    break;

  case 48: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER  */
#line 381 "scanner_parser/parser.yy"
                                                    { (yyval.decl_block)=(yyvsp[-2].decl_block); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); located((yyval.decl_block), (yyloc)); }
#line 2353 "parser.tab.cc"
    break;

  case 49: /* DECLARATION_VARIABLE_LIST_RULE: DECLARATION_VARIABLE_LIST_RULE ',' IDENTIFIER '[' INT_LITERAL ']'  */
#line 382 "scanner_parser/parser.yy"
                                                                        { (yyval.decl_block)=(yyvsp[-5].decl_block); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); located((yyval.decl_block), (yyloc)); }
#line 2359 "parser.tab.cc"
    break;

  case 50: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER  */
#line 383 "scanner_parser/parser.yy"
                 { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[0].string_val))); }
#line 2365 "parser.tab.cc"
    break;

  case 51: /* DECLARATION_VARIABLE_LIST_RULE: IDENTIFIER '[' INT_LITERAL ']'  */
#line 384 "scanner_parser/parser.yy"
                                     { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); (yyval.decl_block)->push_back(string((yyvsp[-3].string_val)),(yyvsp[-1].integer_token)); }
#line 2371 "parser.tab.cc"
    break;

  case 52: /* DECLARATION_VARIABLE_LIST_RULE: %empty  */
#line 385 "scanner_parser/parser.yy"
             { (yyval.decl_block)=located(new AST_DATA_DECLARATION_BLOCK(), (yyloc)); }
#line 2377 "parser.tab.cc"
    break;

  case 53: /* LOGIC_BLOCK: TOP_LEVEL_STATEMENT_LIST_RULE  */
#line 394 "scanner_parser/parser.yy"
                                           { (yyval.code_block)=located(new AST_LOGIC_BLOCK((yyvsp[0].block_statement)), (yyloc)); }
#line 2383 "parser.tab.cc"
    break;

  case 54: /* TOP_LEVEL_STATEMENT_LIST_RULE: TOP_LEVEL_STATEMENT_LIST_RULE EXECUTABLE_STATEMENT_RULE  */
#line 396 "scanner_parser/parser.yy"
                                                              { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2389 "parser.tab.cc"
    break;

  case 55: /* TOP_LEVEL_STATEMENT_LIST_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 397 "scanner_parser/parser.yy"
                                { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2395 "parser.tab.cc"
    break;

  case 56: /* STATEMENT_BLOCK_RULE: '{' STATEMENT_LIST_RULE '}'  */
#line 398 "scanner_parser/parser.yy"
                                                  { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->setLexicalScope(true); located((yyval.block_statement), (yyloc)); }
#line 2401 "parser.tab.cc"
    break;

  case 57: /* STATEMENT_LIST_RULE: STATEMENT_LIST_RULE STATEMENT_RULE  */
#line 400 "scanner_parser/parser.yy"
                                         { (yyval.block_statement)=(yyvsp[-1].block_statement); (yyval.block_statement)->push_back((yyvsp[0].statement)); located((yyval.block_statement), (yyloc)); }
#line 2407 "parser.tab.cc"
    break;

  case 58: /* STATEMENT_LIST_RULE: STATEMENT_RULE  */
#line 401 "scanner_parser/parser.yy"
                     { (yyval.block_statement)=located(new AST_STATEMENTS_BLOCK(), (yyloc)); (yyval.block_statement)->push_back((yyvsp[0].statement)); }
#line 2413 "parser.tab.cc"
    break;

  case 59: /* STATEMENT_RULE: EXECUTABLE_STATEMENT_RULE  */
#line 404 "scanner_parser/parser.yy"
                                { (yyval.statement)=(yyvsp[0].statement); }
#line 2419 "parser.tab.cc"
    break;

  case 60: /* STATEMENT_RULE: DECLARATION_STATEMENT_RULE ';'  */
#line 405 "scanner_parser/parser.yy"
                                     { (yyval.statement)=(yyvsp[-1].decl_block); located((yyval.statement), (yyloc)); }
#line 2425 "parser.tab.cc"
    break;

  case 61: /* EXECUTABLE_STATEMENT_RULE: MODEL_DECLARATION  */
#line 408 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].model_decl); }
#line 2431 "parser.tab.cc"
    break;

  case 62: /* EXECUTABLE_STATEMENT_RULE: TENSOR_DECLARATION  */
#line 409 "scanner_parser/parser.yy"
                         { (yyval.statement)=(yyvsp[0].tensor_decl); }
#line 2437 "parser.tab.cc"
    break;

  case 63: /* EXECUTABLE_STATEMENT_RULE: GREENAI_CONTRACT  */
#line 410 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].greenai_contract); }
#line 2443 "parser.tab.cc"
    break;

  case 64: /* EXECUTABLE_STATEMENT_RULE: GREENAI_MEASUREMENT  */
#line 411 "scanner_parser/parser.yy"
                          { (yyval.statement)=(yyvsp[0].greenai_measure); }
#line 2449 "parser.tab.cc"
    break;

  case 65: /* EXECUTABLE_STATEMENT_RULE: C3ECO_DECLARATION  */
#line 412 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[0].c3eco_decl); }
#line 2455 "parser.tab.cc"
    break;

  case 66: /* EXECUTABLE_STATEMENT_RULE: INFER_STATEMENT  */
#line 413 "scanner_parser/parser.yy"
                      { (yyval.statement)=(yyvsp[0].infer_statement); }
#line 2461 "parser.tab.cc"
    break;

  case 67: /* EXECUTABLE_STATEMENT_RULE: RETURN_STATEMENT  */
#line 414 "scanner_parser/parser.yy"
                       { (yyval.statement)=(yyvsp[0].return_statement); }
#line 2467 "parser.tab.cc"
    break;

  case 68: /* EXECUTABLE_STATEMENT_RULE: CONTINUE ';'  */
#line 415 "scanner_parser/parser.yy"
                   { (yyval.statement)=located(new AST_CONTINUE(), (yyloc)); }
#line 2473 "parser.tab.cc"
    break;

  case 69: /* EXECUTABLE_STATEMENT_RULE: EXPRESSION_RULE ';'  */
#line 416 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE((yyvsp[-1].expression)), (yyloc)); }
#line 2479 "parser.tab.cc"
    break;

  case 70: /* EXECUTABLE_STATEMENT_RULE: VARIABLE_RULE '=' EXPRESSION_RULE ';'  */
#line 417 "scanner_parser/parser.yy"
                                            { (yyval.statement)=located(new AST_ASSIGNMENT_RULE((yyvsp[-3].variable),(yyvsp[-1].expression)), (yyloc)); }
#line 2485 "parser.tab.cc"
    break;

  case 71: /* EXECUTABLE_STATEMENT_RULE: STATEMENT_BLOCK_RULE  */
#line 418 "scanner_parser/parser.yy"
                           { (yyval.statement)=(yyvsp[0].block_statement); }
#line 2491 "parser.tab.cc"
    break;

  case 72: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 419 "scanner_parser/parser.yy"
                                              { (yyval.statement)=located(new AST_IF_STATEMENT((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2497 "parser.tab.cc"
    break;

  case 73: /* EXECUTABLE_STATEMENT_RULE: IF EXPRESSION_RULE STATEMENT_BLOCK_RULE ELSE STATEMENT_BLOCK_RULE  */
#line 420 "scanner_parser/parser.yy"
                                                                        { (yyval.statement)=located(new AST_IF_ELSE_STATEMENT((yyvsp[-3].expression),(yyvsp[-2].block_statement),(yyvsp[0].block_statement)), (yyloc)); }
#line 2503 "parser.tab.cc"
    break;

  case 74: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 421 "scanner_parser/parser.yy"
                                                                                      { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-5].variable),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2509 "parser.tab.cc"
    break;

  case 75: /* EXECUTABLE_STATEMENT_RULE: LOOP VARIABLE_RULE '=' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 422 "scanner_parser/parser.yy"
                                                                                                          { (yyval.statement)=located(new AST_FOR_LOOP_STATEMENT_RULE((yyvsp[-7].variable),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2515 "parser.tab.cc"
    break;

  case 76: /* EXECUTABLE_STATEMENT_RULE: LOOP EXPRESSION_RULE STATEMENT_BLOCK_RULE  */
#line 423 "scanner_parser/parser.yy"
                                                { (yyval.statement)=located(new AST_WHILE_LOOP_STATEMENT_RULE((yyvsp[-1].expression),(yyvsp[0].block_statement)), (yyloc)); }
#line 2521 "parser.tab.cc"
    break;

  case 77: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER ';'  */
#line 424 "scanner_parser/parser.yy"
                          { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2527 "parser.tab.cc"
    break;

  case 78: /* EXECUTABLE_STATEMENT_RULE: GOTO IDENTIFIER IF EXPRESSION_RULE ';'  */
#line 425 "scanner_parser/parser.yy"
                                             { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2533 "parser.tab.cc"
    break;

  case 79: /* EXECUTABLE_STATEMENT_RULE: GOTO TYPE_IDENTIFIER IF EXPRESSION_RULE ';'  */
#line 426 "scanner_parser/parser.yy"
                                                  { (yyval.statement)=located(new AST_GOTO_STATEMENT_RULE((yyvsp[-1].expression),string((yyvsp[-3].string_val))), (yyloc)); }
#line 2539 "parser.tab.cc"
    break;

  case 80: /* EXECUTABLE_STATEMENT_RULE: READ READ_VARIABLE_LIST_RULE ';'  */
#line 427 "scanner_parser/parser.yy"
                                       { (yyval.statement)=(yyvsp[-1].read_statement); located((yyval.statement), (yyloc)); }
#line 2545 "parser.tab.cc"
    break;

  case 81: /* EXECUTABLE_STATEMENT_RULE: BREAK ';'  */
#line 428 "scanner_parser/parser.yy"
                { (yyval.statement)=located(new AST_BREAK(), (yyloc)); }
#line 2551 "parser.tab.cc"
    break;

  case 82: /* EXECUTABLE_STATEMENT_RULE: PRINT PRINT_VARIABLE_LIST_RULE ';'  */
#line 429 "scanner_parser/parser.yy"
                                         { (yyval.statement)=(yyvsp[-1].print_statement); located((yyval.statement), (yyloc)); }
#line 2557 "parser.tab.cc"
    break;

  case 83: /* EXECUTABLE_STATEMENT_RULE: GREENAI_REPORT_RULE ';'  */
#line 430 "scanner_parser/parser.yy"
                              { (yyval.statement)=(yyvsp[-1].greenai_report); located((yyval.statement), (yyloc)); }
#line 2563 "parser.tab.cc"
    break;

  case 84: /* EXECUTABLE_STATEMENT_RULE: AI_INFER_RULE ';'  */
#line 431 "scanner_parser/parser.yy"
                        { (yyval.statement)=(yyvsp[-1].ai_infer); located((yyval.statement), (yyloc)); }
#line 2569 "parser.tab.cc"
    break;

  case 85: /* EXECUTABLE_STATEMENT_RULE: IDENTIFIER ':'  */
#line 432 "scanner_parser/parser.yy"
                     { (yyval.statement)=located(new AST_LABEL_RULE(string((yyvsp[-1].string_val))), (yyloc)); }
#line 2575 "parser.tab.cc"
    break;

  case 86: /* EXECUTABLE_STATEMENT_RULE: ';'  */
#line 433 "scanner_parser/parser.yy"
          { (yyval.statement)=located(new AST_EXPRESSION_STATEMENT_RULE(located(new AST_LITERAL(1), (yyloc))), (yyloc)); }
#line 2581 "parser.tab.cc"
    break;

  case 87: /* RETURN_STATEMENT: RETURN EXPRESSION_RULE ';'  */
#line 436 "scanner_parser/parser.yy"
                                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT((yyvsp[-1].expression)), (yyloc)); }
#line 2587 "parser.tab.cc"
    break;

  case 88: /* RETURN_STATEMENT: RETURN ';'  */
#line 437 "scanner_parser/parser.yy"
                 { (yyval.return_statement)=located(new AST_RETURN_STATEMENT(), (yyloc)); }
#line 2593 "parser.tab.cc"
    break;

  case 89: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' ARROW IDENTIFIER ';'  */
#line 440 "scanner_parser/parser.yy"
                                                               { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2599 "parser.tab.cc"
    break;

  case 90: /* INFER_STATEMENT: INFER IDENTIFIER '(' IDENTIFIER ')' GREATER IDENTIFIER ';'  */
#line 441 "scanner_parser/parser.yy"
                                                                 { (yyval.infer_statement)=located(new AST_INFER_STATEMENT(string((yyvsp[-6].string_val)),string((yyvsp[-4].string_val)),string((yyvsp[-1].string_val))), (yyloc)); }
#line 2605 "parser.tab.cc"
    break;

  case 91: /* TENSOR_DECLARATION: TENSOR IDENTIFIER PRECISION_NAME STRING_LITERAL TENSOR_INITIALIZER ';'  */
#line 443 "scanner_parser/parser.yy"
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
#line 2630 "parser.tab.cc"
    break;

  case 92: /* TENSOR_DECLARATION: TENSOR TYPE_IDENTIFIER PRECISION_NAME STRING_LITERAL TENSOR_INITIALIZER ';'  */
#line 463 "scanner_parser/parser.yy"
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
#line 2655 "parser.tab.cc"
    break;

  case 93: /* TENSOR_INITIALIZER: %empty  */
#line 483 "scanner_parser/parser.yy"
                           { (yyval.tensor_values)=nullptr; }
#line 2661 "parser.tab.cc"
    break;

  case 94: /* TENSOR_INITIALIZER: '=' '[' TENSOR_VALUES ']'  */
#line 484 "scanner_parser/parser.yy"
                                { (yyval.tensor_values)=(yyvsp[-1].tensor_values); }
#line 2667 "parser.tab.cc"
    break;

  case 95: /* TENSOR_INITIALIZER: '=' '[' ']'  */
#line 485 "scanner_parser/parser.yy"
                  { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>()); }
#line 2673 "parser.tab.cc"
    break;

  case 96: /* TENSOR_VALUES: TENSOR_NUMBER  */
#line 486 "scanner_parser/parser.yy"
                             { (yyval.tensor_values)=shorthand_parser_allocation_registry().track(new vector<double>{(yyvsp[0].float_val)}); }
#line 2679 "parser.tab.cc"
    break;

  case 97: /* TENSOR_VALUES: TENSOR_VALUES ',' TENSOR_NUMBER  */
#line 487 "scanner_parser/parser.yy"
                                      {
        if((yyvsp[-2].tensor_values)->size()>=65536) { yyerror("tensor initializer exceeds 65536 elements"); YYERROR; }
        (yyval.tensor_values)=(yyvsp[-2].tensor_values); (yyval.tensor_values)->push_back((yyvsp[0].float_val));
    }
#line 2688 "parser.tab.cc"
    break;

  case 98: /* TENSOR_NUMBER: INT_LITERAL  */
#line 491 "scanner_parser/parser.yy"
                           { (yyval.float_val)=(yyvsp[0].integer_token).tensor; }
#line 2694 "parser.tab.cc"
    break;

  case 99: /* TENSOR_NUMBER: FLOAT_LITERAL  */
#line 492 "scanner_parser/parser.yy"
                    { (yyval.float_val)=(yyvsp[0].float_val); }
#line 2700 "parser.tab.cc"
    break;

  case 100: /* TENSOR_NUMBER: '-' INT_LITERAL  */
#line 493 "scanner_parser/parser.yy"
                                   { (yyval.float_val)=-(yyvsp[0].integer_token).tensor; }
#line 2706 "parser.tab.cc"
    break;

  case 101: /* TENSOR_NUMBER: '-' FLOAT_LITERAL  */
#line 494 "scanner_parser/parser.yy"
                                     { (yyval.float_val)=-(yyvsp[0].float_val); }
#line 2712 "parser.tab.cc"
    break;

  case 102: /* $@3: %empty  */
#line 496 "scanner_parser/parser.yy"
                                        { current_model=ModelDeclarationData(); current_model.name=(yyvsp[-1].string_val); }
#line 2718 "parser.tab.cc"
    break;

  case 103: /* MODEL_DECLARATION: MODEL IDENTIFIER '{' $@3 MODEL_FIELD_LIST '}' ';'  */
#line 496 "scanner_parser/parser.yy"
                                                                                                                                  { (yyval.model_decl)=located(new AST_MODEL_DECLARATION(current_model), (yyloc)); }
#line 2724 "parser.tab.cc"
    break;

  case 106: /* MODEL_FIELD: FORMAT FORMAT_NAME ';'  */
#line 498 "scanner_parser/parser.yy"
                                    { current_model.format=(yyvsp[-1].string_val); }
#line 2730 "parser.tab.cc"
    break;

  case 107: /* MODEL_FIELD: PATH STRING_LITERAL ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                           { current_model.path=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2736 "parser.tab.cc"
    break;

  case 108: /* MODEL_FIELD: TASK STRING_LITERAL ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                                                                                                                      { current_model.task=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2742 "parser.tab.cc"
    break;

  case 109: /* MODEL_FIELD: PRECISION PRECISION_NAME ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                      { current_model.precision=(yyvsp[-1].string_val); }
#line 2748 "parser.tab.cc"
    break;

  case 110: /* MODEL_FIELD: INPUT_SHAPE STRING_LITERAL ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                       { current_model.input_shape=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2754 "parser.tab.cc"
    break;

  case 111: /* MODEL_FIELD: OUTPUT_SHAPE STRING_LITERAL ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                 { current_model.output_shape=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2760 "parser.tab.cc"
    break;

  case 113: /* MODEL_FIELD: COMPACT TRUE ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   { current_model.compact=true; }
#line 2766 "parser.tab.cc"
    break;

  case 114: /* MODEL_FIELD: COMPACT FALSE ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       { current_model.compact=false; }
#line 2772 "parser.tab.cc"
    break;

  case 115: /* MODEL_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 498 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { current_model.has_quality_guardrail=true; current_model.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2778 "parser.tab.cc"
    break;

  case 116: /* BACKEND_LIST: BACKEND_LIST ',' BACKEND_NAME  */
#line 499 "scanner_parser/parser.yy"
                                            { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2784 "parser.tab.cc"
    break;

  case 117: /* BACKEND_LIST: BACKEND_NAME  */
#line 499 "scanner_parser/parser.yy"
                                                                                                               { current_model.backend_preference.push_back((yyvsp[0].string_val)); }
#line 2790 "parser.tab.cc"
    break;

  case 118: /* $@4: %empty  */
#line 501 "scanner_parser/parser.yy"
                                                    { current_contract=GreenAIContractData(); current_contract.name=(yyvsp[-1].string_val); }
#line 2796 "parser.tab.cc"
    break;

  case 119: /* GREENAI_CONTRACT: GREENAI_CONTRACT_T IDENTIFIER '{' $@4 CONTRACT_FIELD_LIST '}' ';'  */
#line 501 "scanner_parser/parser.yy"
                                                                                                                                                      { (yyval.greenai_contract)=located(new AST_GREENAI_CONTRACT(current_contract), (yyloc)); }
#line 2802 "parser.tab.cc"
    break;

  case 122: /* CONTRACT_FIELD: FUNCTIONAL_UNIT STRING_LITERAL ';'  */
#line 503 "scanner_parser/parser.yy"
                                                   { current_contract.functional_unit=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_functional_unit=true; }
#line 2808 "parser.tab.cc"
    break;

  case 123: /* CONTRACT_FIELD: SUCCESS_CRITERIA STRING_LITERAL ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                   { current_contract.success_criteria=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); current_contract.has_success_criteria=true; }
#line 2814 "parser.tab.cc"
    break;

  case 124: /* CONTRACT_FIELD: BOUNDARY BOUNDARY_LIST ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                            { current_contract.has_boundary=true; }
#line 2820 "parser.tab.cc"
    break;

  case 125: /* CONTRACT_FIELD: MEASUREMENT_QUALITY MQ_NAME ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                      { current_contract.measurement_quality=(yyvsp[-1].string_val); current_contract.has_mq=true; }
#line 2826 "parser.tab.cc"
    break;

  case 126: /* CONTRACT_FIELD: DATA_QUALITY DQ_NAME ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.data_quality=(yyvsp[-1].string_val); current_contract.has_dq=true; }
#line 2832 "parser.tab.cc"
    break;

  case 127: /* CONTRACT_FIELD: CARBON_FACTOR LOCATION INT_LITERAL ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         { current_contract.carbon_factor_scope="location"; current_contract.carbon_factor=(yyvsp[-1].integer_token); current_contract.has_carbon_factor=true; }
#line 2838 "parser.tab.cc"
    break;

  case 128: /* CONTRACT_FIELD: ENERGY_BUDGET_J INT_LITERAL ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            { current_contract.energy_budget_j=(yyvsp[-1].integer_token); }
#line 2844 "parser.tab.cc"
    break;

  case 129: /* CONTRACT_FIELD: CARBON_BUDGET_GCO2E INT_LITERAL ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           { current_contract.carbon_budget_gco2e=(yyvsp[-1].integer_token); }
#line 2850 "parser.tab.cc"
    break;

  case 130: /* CONTRACT_FIELD: QUALITY_GUARDRAIL IDENTIFIER GREATER_OR_EQUAL INT_LITERAL ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        { current_contract.has_quality_guardrail=true; current_contract.quality_guardrail={string((yyvsp[-3].string_val)),">=",(double)(yyvsp[-1].integer_token)}; }
#line 2856 "parser.tab.cc"
    break;

  case 131: /* CONTRACT_FIELD: EVIDENCE_RETENTION STRING_LITERAL ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  { current_contract.evidence_retention=string((yyvsp[-1].string_val)).substr(1,string((yyvsp[-1].string_val)).size()-2); }
#line 2862 "parser.tab.cc"
    break;

  case 132: /* CONTRACT_FIELD: CLAIMS_MODE EVIDENCE_ONLY ';'  */
#line 503 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    { current_contract.claims_mode="evidence_only"; }
#line 2868 "parser.tab.cc"
    break;

  case 133: /* BOUNDARY_LIST: BOUNDARY_LIST ',' BOUNDARY_NAME  */
#line 504 "scanner_parser/parser.yy"
                                               { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2874 "parser.tab.cc"
    break;

  case 134: /* BOUNDARY_LIST: BOUNDARY_NAME  */
#line 504 "scanner_parser/parser.yy"
                                                                                                            { current_contract.boundary.push_back((yyvsp[0].string_val)); }
#line 2880 "parser.tab.cc"
    break;

  case 135: /* $@5: %empty  */
#line 506 "scanner_parser/parser.yy"
                                                    { current_measure=GreenAIMeasurementData(); current_measure.workload=(yyvsp[-1].string_val); }
#line 2886 "parser.tab.cc"
    break;

  case 136: /* GREENAI_MEASUREMENT: GREENAI_MEASURE IDENTIFIER '{' $@5 MEASURE_FIELD_LIST '}' ';'  */
#line 506 "scanner_parser/parser.yy"
                                                                                                                                                          { (yyval.greenai_measure)=located(new AST_GREENAI_MEASUREMENT(current_measure), (yyloc)); }
#line 2892 "parser.tab.cc"
    break;

  case 139: /* MEASURE_FIELD: IDENTIFIER INT_LITERAL ';'  */
#line 508 "scanner_parser/parser.yy"
                                          { string n=(yyvsp[-2].string_val); if(n=="inferences") current_measure.inferences=(yyvsp[-1].integer_token); else if(n=="watts") current_measure.watts=(yyvsp[-1].integer_token); else if(n=="seconds") current_measure.seconds=(yyvsp[-1].integer_token); }
#line 2898 "parser.tab.cc"
    break;

  case 140: /* MEASURE_FIELD: IDENTIFIER IDENTIFIER ';'  */
#line 508 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                          { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 2904 "parser.tab.cc"
    break;

  case 141: /* MEASURE_FIELD: TYPE_IDENTIFIER IDENTIFIER ';'  */
#line 508 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                     { if(string((yyvsp[-2].string_val))=="backend") current_measure.backend=(yyvsp[-1].string_val); }
#line 2910 "parser.tab.cc"
    break;

  case 142: /* $@6: %empty  */
#line 511 "scanner_parser/parser.yy"
                                           { shorthand_begin_c3eco(C3EcoDeclarationKind::CertificationProfile, (yyvsp[-1].string_val)); }
#line 2916 "parser.tab.cc"
    break;

  case 143: /* C3ECO_DECLARATION: CERTIFICATION_PROFILE IDENTIFIER '{' $@6 C3ECO_FIELD_LIST '}' ';'  */
#line 511 "scanner_parser/parser.yy"
                                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2922 "parser.tab.cc"
    break;

  case 144: /* $@7: %empty  */
#line 512 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::Certification, (yyvsp[-1].string_val)); }
#line 2928 "parser.tab.cc"
    break;

  case 145: /* C3ECO_DECLARATION: CERTIFICATION IDENTIFIER '{' $@7 C3ECO_FIELD_LIST '}' ';'  */
#line 512 "scanner_parser/parser.yy"
                                                                                                                                { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2934 "parser.tab.cc"
    break;

  case 146: /* $@8: %empty  */
#line 513 "scanner_parser/parser.yy"
                                     { shorthand_begin_c3eco(C3EcoDeclarationKind::FunctionalUnit, (yyvsp[-1].string_val)); }
#line 2940 "parser.tab.cc"
    break;

  case 147: /* C3ECO_DECLARATION: FUNCTIONAL_UNIT IDENTIFIER '{' $@8 C3ECO_FIELD_LIST '}' ';'  */
#line 513 "scanner_parser/parser.yy"
                                                                                                                                   { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2946 "parser.tab.cc"
    break;

  case 148: /* $@9: %empty  */
#line 514 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Workload, (yyvsp[-1].string_val)); }
#line 2952 "parser.tab.cc"
    break;

  case 149: /* C3ECO_DECLARATION: WORKLOAD IDENTIFIER '{' $@9 C3ECO_FIELD_LIST '}' ';'  */
#line 514 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2958 "parser.tab.cc"
    break;

  case 150: /* $@10: %empty  */
#line 515 "scanner_parser/parser.yy"
                              { shorthand_begin_c3eco(C3EcoDeclarationKind::Boundary, (yyvsp[-1].string_val)); }
#line 2964 "parser.tab.cc"
    break;

  case 151: /* C3ECO_DECLARATION: BOUNDARY IDENTIFIER '{' $@10 C3ECO_FIELD_LIST '}' ';'  */
#line 515 "scanner_parser/parser.yy"
                                                                                                                      { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2970 "parser.tab.cc"
    break;

  case 152: /* $@11: %empty  */
#line 516 "scanner_parser/parser.yy"
                                      { shorthand_begin_c3eco(C3EcoDeclarationKind::MeasurementPlan, (yyvsp[-1].string_val)); }
#line 2976 "parser.tab.cc"
    break;

  case 153: /* C3ECO_DECLARATION: MEASUREMENT_PLAN IDENTIFIER '{' $@11 C3ECO_FIELD_LIST '}' ';'  */
#line 516 "scanner_parser/parser.yy"
                                                                                                                                     { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2982 "parser.tab.cc"
    break;

  case 154: /* $@12: %empty  */
#line 517 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::AILifecycle, (yyvsp[-1].string_val)); }
#line 2988 "parser.tab.cc"
    break;

  case 155: /* C3ECO_DECLARATION: AI_LIFECYCLE IDENTIFIER '{' $@12 C3ECO_FIELD_LIST '}' ';'  */
#line 517 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 2994 "parser.tab.cc"
    break;

  case 156: /* $@13: %empty  */
#line 518 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::RAGPipeline, (yyvsp[-1].string_val)); }
#line 3000 "parser.tab.cc"
    break;

  case 157: /* C3ECO_DECLARATION: RAG_PIPELINE IDENTIFIER '{' $@13 C3ECO_FIELD_LIST '}' ';'  */
#line 518 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3006 "parser.tab.cc"
    break;

  case 158: /* $@14: %empty  */
#line 519 "scanner_parser/parser.yy"
                                  { shorthand_begin_c3eco(C3EcoDeclarationKind::TokenBudget, (yyvsp[-1].string_val)); }
#line 3012 "parser.tab.cc"
    break;

  case 159: /* C3ECO_DECLARATION: TOKEN_BUDGET IDENTIFIER '{' $@14 C3ECO_FIELD_LIST '}' ';'  */
#line 519 "scanner_parser/parser.yy"
                                                                                                                             { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3018 "parser.tab.cc"
    break;

  case 160: /* $@15: %empty  */
#line 520 "scanner_parser/parser.yy"
                                   { shorthand_begin_c3eco(C3EcoDeclarationKind::ModelRouting, (yyvsp[-1].string_val)); }
#line 3024 "parser.tab.cc"
    break;

  case 161: /* C3ECO_DECLARATION: MODEL_ROUTING IDENTIFIER '{' $@15 C3ECO_FIELD_LIST '}' ';'  */
#line 520 "scanner_parser/parser.yy"
                                                                                                                               { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3030 "parser.tab.cc"
    break;

  case 162: /* $@16: %empty  */
#line 521 "scanner_parser/parser.yy"
                                { shorthand_begin_c3eco(C3EcoDeclarationKind::Guardrails, (yyvsp[-1].string_val)); }
#line 3036 "parser.tab.cc"
    break;

  case 163: /* C3ECO_DECLARATION: GUARDRAILS IDENTIFIER '{' $@16 C3ECO_FIELD_LIST '}' ';'  */
#line 521 "scanner_parser/parser.yy"
                                                                                                                          { (yyval.c3eco_decl)=located(new AST_C3ECO_DECLARATION(current_c3eco), (yyloc)); }
#line 3042 "parser.tab.cc"
    break;

  case 166: /* C3ECO_FIELD: C3ECO_FIELD_NAME STRING_LITERAL ';'  */
#line 524 "scanner_parser/parser.yy"
                                          { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::String, shorthand_unquote((yyvsp[-1].string_val))); }
#line 3048 "parser.tab.cc"
    break;

  case 167: /* C3ECO_FIELD: C3ECO_FIELD_NAME C3ECO_IDENTIFIER_VALUE ';'  */
#line 525 "scanner_parser/parser.yy"
                                                  { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Identifier, (yyvsp[-1].string_val) == nullptr ? "" : std::string((yyvsp[-1].string_val))); }
#line 3054 "parser.tab.cc"
    break;

  case 168: /* C3ECO_FIELD: C3ECO_FIELD_NAME INT_LITERAL ';'  */
#line 526 "scanner_parser/parser.yy"
                                       { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Integer, std::to_string((yyvsp[-1].integer_token))); }
#line 3060 "parser.tab.cc"
    break;

  case 169: /* C3ECO_FIELD: C3ECO_FIELD_NAME FLOAT_LITERAL ';'  */
#line 527 "scanner_parser/parser.yy"
                                         { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Decimal, shorthand_decimal_text((yyvsp[-1].float_val))); }
#line 3066 "parser.tab.cc"
    break;

  case 170: /* C3ECO_FIELD: C3ECO_FIELD_NAME TRUE ';'  */
#line 528 "scanner_parser/parser.yy"
                                { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "true"); }
#line 3072 "parser.tab.cc"
    break;

  case 171: /* C3ECO_FIELD: C3ECO_FIELD_NAME FALSE ';'  */
#line 529 "scanner_parser/parser.yy"
                                 { shorthand_add_c3eco_field((yyvsp[-2].string_val), C3EcoValueKind::Boolean, "false"); }
#line 3078 "parser.tab.cc"
    break;

  case 172: /* C3ECO_FIELD_NAME: IDENT_TOKEN  */
#line 531 "scanner_parser/parser.yy"
                  { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3084 "parser.tab.cc"
    break;

  case 173: /* C3ECO_FIELD_NAME: CARBON_FACTOR  */
#line 532 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"carbon_factor"; }
#line 3090 "parser.tab.cc"
    break;

  case 174: /* C3ECO_FIELD_NAME: FALLBACK  */
#line 533 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3096 "parser.tab.cc"
    break;

  case 175: /* C3ECO_FIELD_NAME: QUALITY_GUARDRAIL  */
#line 534 "scanner_parser/parser.yy"
                        { (yyval.string_val)=(char*)"quality_guardrail"; }
#line 3102 "parser.tab.cc"
    break;

  case 176: /* C3ECO_FIELD_NAME: FUNCTIONAL_UNIT  */
#line 535 "scanner_parser/parser.yy"
                      { (yyval.string_val)=(char*)"functional_unit"; }
#line 3108 "parser.tab.cc"
    break;

  case 177: /* C3ECO_FIELD_NAME: BOUNDARY  */
#line 536 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"boundary"; }
#line 3114 "parser.tab.cc"
    break;

  case 178: /* C3ECO_IDENTIFIER_VALUE: IDENTIFIER  */
#line 539 "scanner_parser/parser.yy"
                 { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3120 "parser.tab.cc"
    break;

  case 179: /* C3ECO_IDENTIFIER_VALUE: BOUNDARY_NAME  */
#line 540 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3126 "parser.tab.cc"
    break;

  case 180: /* C3ECO_IDENTIFIER_VALUE: MQ_NAME  */
#line 541 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3132 "parser.tab.cc"
    break;

  case 181: /* C3ECO_IDENTIFIER_VALUE: DQ_NAME  */
#line 542 "scanner_parser/parser.yy"
              { (yyval.string_val)=(yyvsp[0].string_val); }
#line 3138 "parser.tab.cc"
    break;

  case 182: /* C3ECO_IDENTIFIER_VALUE: LOCATION  */
#line 543 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"location"; }
#line 3144 "parser.tab.cc"
    break;

  case 183: /* C3ECO_IDENTIFIER_VALUE: EVIDENCE_ONLY  */
#line 544 "scanner_parser/parser.yy"
                    { (yyval.string_val)=(char*)"evidence_only"; }
#line 3150 "parser.tab.cc"
    break;

  case 184: /* C3ECO_IDENTIFIER_VALUE: FALLBACK  */
#line 545 "scanner_parser/parser.yy"
               { (yyval.string_val)=(char*)"fallback"; }
#line 3156 "parser.tab.cc"
    break;

  case 185: /* FORMAT_NAME: ONNX  */
#line 547 "scanner_parser/parser.yy"
                  {(yyval.string_val)=(char*)"onnx";}
#line 3162 "parser.tab.cc"
    break;

  case 186: /* FORMAT_NAME: ENGINE  */
#line 547 "scanner_parser/parser.yy"
                                               {(yyval.string_val)=(char*)"engine";}
#line 3168 "parser.tab.cc"
    break;

  case 187: /* FORMAT_NAME: TORCHSCRIPT  */
#line 547 "scanner_parser/parser.yy"
                                                                                   {(yyval.string_val)=(char*)"torchscript";}
#line 3174 "parser.tab.cc"
    break;

  case 188: /* FORMAT_NAME: OPENVINO_IR  */
#line 547 "scanner_parser/parser.yy"
                                                                                                                            {(yyval.string_val)=(char*)"openvino_ir";}
#line 3180 "parser.tab.cc"
    break;

  case 189: /* FORMAT_NAME: GGUF  */
#line 547 "scanner_parser/parser.yy"
                                                                                                                                                              {(yyval.string_val)=(char*)"gguf";}
#line 3186 "parser.tab.cc"
    break;

  case 190: /* PRECISION_NAME: INT8  */
#line 548 "scanner_parser/parser.yy"
                     {(yyval.string_val)=(char*)"int8";}
#line 3192 "parser.tab.cc"
    break;

  case 191: /* PRECISION_NAME: INT4  */
#line 548 "scanner_parser/parser.yy"
                                                {(yyval.string_val)=(char*)"int4";}
#line 3198 "parser.tab.cc"
    break;

  case 192: /* PRECISION_NAME: FP16  */
#line 548 "scanner_parser/parser.yy"
                                                                           {(yyval.string_val)=(char*)"fp16";}
#line 3204 "parser.tab.cc"
    break;

  case 193: /* PRECISION_NAME: FP32  */
#line 548 "scanner_parser/parser.yy"
                                                                                                      {(yyval.string_val)=(char*)"fp32";}
#line 3210 "parser.tab.cc"
    break;

  case 194: /* PRECISION_NAME: BF16  */
#line 548 "scanner_parser/parser.yy"
                                                                                                                                 {(yyval.string_val)=(char*)"bf16";}
#line 3216 "parser.tab.cc"
    break;

  case 195: /* PRECISION_NAME: FP64  */
#line 548 "scanner_parser/parser.yy"
                                                                                                                                                            {(yyval.string_val)=(char*)"fp64";}
#line 3222 "parser.tab.cc"
    break;

  case 196: /* PRECISION_NAME: FLOAT  */
#line 548 "scanner_parser/parser.yy"
                                                                                                                                                                                        {(yyval.string_val)=(char*)"float";}
#line 3228 "parser.tab.cc"
    break;

  case 197: /* BACKEND_NAME: TENSORRT  */
#line 549 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"tensorrt";}
#line 3234 "parser.tab.cc"
    break;

  case 198: /* BACKEND_NAME: ONNXRUNTIME_TENSORRT  */
#line 549 "scanner_parser/parser.yy"
                                                                      {(yyval.string_val)=(char*)"onnxruntime_tensorrt";}
#line 3240 "parser.tab.cc"
    break;

  case 199: /* BACKEND_NAME: ONNXRUNTIME_CUDA  */
#line 549 "scanner_parser/parser.yy"
                                                                                                                             {(yyval.string_val)=(char*)"onnxruntime_cuda";}
#line 3246 "parser.tab.cc"
    break;

  case 200: /* BACKEND_NAME: ONNXRUNTIME_CPU  */
#line 549 "scanner_parser/parser.yy"
                                                                                                                                                                               {(yyval.string_val)=(char*)"onnxruntime_cpu";}
#line 3252 "parser.tab.cc"
    break;

  case 201: /* BACKEND_NAME: OPENVINO  */
#line 549 "scanner_parser/parser.yy"
                                                                                                                                                                                                                         {(yyval.string_val)=(char*)"openvino";}
#line 3258 "parser.tab.cc"
    break;

  case 202: /* BACKEND_NAME: LIBTORCH  */
#line 549 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                            {(yyval.string_val)=(char*)"libtorch";}
#line 3264 "parser.tab.cc"
    break;

  case 203: /* BACKEND_NAME: LLAMACPP  */
#line 549 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                               {(yyval.string_val)=(char*)"llamacpp";}
#line 3270 "parser.tab.cc"
    break;

  case 204: /* BACKEND_NAME: FALLBACK  */
#line 549 "scanner_parser/parser.yy"
                                                                                                                                                                                                                                                                                                                                  {(yyval.string_val)=(char*)"fallback";}
#line 3276 "parser.tab.cc"
    break;

  case 205: /* MQ_NAME: MQ1  */
#line 550 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"MQ1";}
#line 3282 "parser.tab.cc"
    break;

  case 206: /* MQ_NAME: MQ2  */
#line 550 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"MQ2";}
#line 3288 "parser.tab.cc"
    break;

  case 207: /* MQ_NAME: MQ3  */
#line 550 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"MQ3";}
#line 3294 "parser.tab.cc"
    break;

  case 208: /* MQ_NAME: MQ4  */
#line 550 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"MQ4";}
#line 3300 "parser.tab.cc"
    break;

  case 209: /* DQ_NAME: DQ1  */
#line 551 "scanner_parser/parser.yy"
             {(yyval.string_val)=(char*)"DQ1";}
#line 3306 "parser.tab.cc"
    break;

  case 210: /* DQ_NAME: DQ2  */
#line 551 "scanner_parser/parser.yy"
                                      {(yyval.string_val)=(char*)"DQ2";}
#line 3312 "parser.tab.cc"
    break;

  case 211: /* DQ_NAME: DQ3  */
#line 551 "scanner_parser/parser.yy"
                                                               {(yyval.string_val)=(char*)"DQ3";}
#line 3318 "parser.tab.cc"
    break;

  case 212: /* DQ_NAME: DQ4  */
#line 551 "scanner_parser/parser.yy"
                                                                                        {(yyval.string_val)=(char*)"DQ4";}
#line 3324 "parser.tab.cc"
    break;

  case 213: /* BOUNDARY_NAME: COMPUTE  */
#line 552 "scanner_parser/parser.yy"
                       {(yyval.string_val)=(char*)"compute";}
#line 3330 "parser.tab.cc"
    break;

  case 214: /* BOUNDARY_NAME: ACCELERATOR  */
#line 552 "scanner_parser/parser.yy"
                                                            {(yyval.string_val)=(char*)"accelerator";}
#line 3336 "parser.tab.cc"
    break;

  case 215: /* BOUNDARY_NAME: STORAGE  */
#line 552 "scanner_parser/parser.yy"
                                                                                                 {(yyval.string_val)=(char*)"storage";}
#line 3342 "parser.tab.cc"
    break;

  case 216: /* BOUNDARY_NAME: NETWORK  */
#line 552 "scanner_parser/parser.yy"
                                                                                                                                  {(yyval.string_val)=(char*)"network";}
#line 3348 "parser.tab.cc"
    break;

  case 217: /* BOUNDARY_NAME: CI_CD  */
#line 552 "scanner_parser/parser.yy"
                                                                                                                                                                 {(yyval.string_val)=(char*)"ci_cd";}
#line 3354 "parser.tab.cc"
    break;

  case 218: /* BOUNDARY_NAME: THIRDPARTY  */
#line 552 "scanner_parser/parser.yy"
                                                                                                                                                                                                   {(yyval.string_val)=(char*)"thirdparty";}
#line 3360 "parser.tab.cc"
    break;

  case 219: /* AI_INFER_RULE: AI_INFER_BUILTIN '(' STRING_LITERAL ',' STRING_LITERAL ',' STRING_LITERAL ')'  */
#line 554 "scanner_parser/parser.yy"
                                                                                             {
    if ((string((yyvsp[-7].string_val))!="ai_infer" && string((yyvsp[-7].string_val))!="aiinfer")) {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedAIInferBuiltin,
                                    "expected ai_infer builtin", (yyloc));
        YYERROR;
    }
    (yyval.ai_infer)=located(new AST_AI_INFER_RULE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),string((yyvsp[-1].string_val))), (yyloc));
}
#line 3373 "parser.tab.cc"
    break;

  case 220: /* GREENAI_REPORT_RULE: GREENAI_REPORT_BUILTIN '(' STRING_LITERAL ',' EXPRESSION_RULE ',' EXPRESSION_RULE ',' EXPRESSION_RULE ')'  */
#line 563 "scanner_parser/parser.yy"
                                                                                                                               {
    if (string((yyvsp[-9].string_val))!="greenai") {
        shorthand_parser_diagnostic(shorthand::diagnostics::ParserExpectedGreenAIReportBuiltin,
                                    "expected greenai report builtin", (yyloc));
        YYERROR;
    }
    (yyval.greenai_report)=located(new AST_GREENAI_REPORT_RULE(string((yyvsp[-7].string_val)),(yyvsp[-5].expression),(yyvsp[-3].expression),(yyvsp[-1].expression)), (yyloc));
}
#line 3386 "parser.tab.cc"
    break;

  case 221: /* EXPRESSION_RULE: EXPRESSION_RULE '+' EXPRESSION_RULE  */
#line 573 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"+"), (yyloc)); }
#line 3392 "parser.tab.cc"
    break;

  case 222: /* EXPRESSION_RULE: EXPRESSION_RULE '-' EXPRESSION_RULE  */
#line 574 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"-"), (yyloc)); }
#line 3398 "parser.tab.cc"
    break;

  case 223: /* EXPRESSION_RULE: EXPRESSION_RULE '*' EXPRESSION_RULE  */
#line 575 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"*"), (yyloc)); }
#line 3404 "parser.tab.cc"
    break;

  case 224: /* EXPRESSION_RULE: EXPRESSION_RULE '/' EXPRESSION_RULE  */
#line 576 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"/"), (yyloc)); }
#line 3410 "parser.tab.cc"
    break;

  case 225: /* EXPRESSION_RULE: EXPRESSION_RULE '%' EXPRESSION_RULE  */
#line 577 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"%"), (yyloc)); }
#line 3416 "parser.tab.cc"
    break;

  case 226: /* EXPRESSION_RULE: EXPRESSION_RULE LESS EXPRESSION_RULE  */
#line 578 "scanner_parser/parser.yy"
                                           { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<"), (yyloc)); }
#line 3422 "parser.tab.cc"
    break;

  case 227: /* EXPRESSION_RULE: EXPRESSION_RULE LESS_OR_EQUAL EXPRESSION_RULE  */
#line 579 "scanner_parser/parser.yy"
                                                    { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"<="), (yyloc)); }
#line 3428 "parser.tab.cc"
    break;

  case 228: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER EXPRESSION_RULE  */
#line 580 "scanner_parser/parser.yy"
                                              { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">"), (yyloc)); }
#line 3434 "parser.tab.cc"
    break;

  case 229: /* EXPRESSION_RULE: EXPRESSION_RULE GREATER_OR_EQUAL EXPRESSION_RULE  */
#line 581 "scanner_parser/parser.yy"
                                                       { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),">="), (yyloc)); }
#line 3440 "parser.tab.cc"
    break;

  case 230: /* EXPRESSION_RULE: EXPRESSION_RULE EQUAL EXPRESSION_RULE  */
#line 582 "scanner_parser/parser.yy"
                                            { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"=="), (yyloc)); }
#line 3446 "parser.tab.cc"
    break;

  case 231: /* EXPRESSION_RULE: EXPRESSION_RULE NOT_EQUAL EXPRESSION_RULE  */
#line 583 "scanner_parser/parser.yy"
                                                { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"!="), (yyloc)); }
#line 3452 "parser.tab.cc"
    break;

  case 232: /* EXPRESSION_RULE: EXPRESSION_RULE OR EXPRESSION_RULE  */
#line 584 "scanner_parser/parser.yy"
                                         { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"||"), (yyloc)); }
#line 3458 "parser.tab.cc"
    break;

  case 233: /* EXPRESSION_RULE: EXPRESSION_RULE AND EXPRESSION_RULE  */
#line 585 "scanner_parser/parser.yy"
                                          { (yyval.expression)=located(new AST_BINARY_EXPRESSION_RULE((yyvsp[-2].expression),(yyvsp[0].expression),"&&"), (yyloc)); }
#line 3464 "parser.tab.cc"
    break;

  case 234: /* EXPRESSION_RULE: '-' EXPRESSION_RULE  */
#line 586 "scanner_parser/parser.yy"
                                       { (yyval.expression)=located(new AST_UNARY_EXPRESSION_RULE((yyvsp[0].expression),"-"), (yyloc)); }
#line 3470 "parser.tab.cc"
    break;

  case 235: /* EXPRESSION_RULE: '(' EXPRESSION_RULE ')'  */
#line 587 "scanner_parser/parser.yy"
                              { (yyval.expression)=(yyvsp[-1].expression); located((yyval.expression), (yyloc)); }
#line 3476 "parser.tab.cc"
    break;

  case 236: /* EXPRESSION_RULE: IDENTIFIER '(' EXPRESSION_LIST_OPT ')'  */
#line 588 "scanner_parser/parser.yy"
                                             { (yyval.expression)=located(new AST_FUNCTION_CALL_EXPRESSION(string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3482 "parser.tab.cc"
    break;

  case 237: /* EXPRESSION_RULE: IDENTIFIER '.' IDENTIFIER '(' EXPRESSION_LIST_OPT ')'  */
#line 589 "scanner_parser/parser.yy"
                                                            { (yyval.expression)=located(new AST_MEMBER_CALL_EXPRESSION(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),*(yyvsp[-1].expression_list)), (yyloc)); }
#line 3488 "parser.tab.cc"
    break;

  case 238: /* EXPRESSION_RULE: VARIABLE_RULE  */
#line 590 "scanner_parser/parser.yy"
                    { (yyval.expression)=(yyvsp[0].variable); }
#line 3494 "parser.tab.cc"
    break;

  case 239: /* EXPRESSION_RULE: INT_LITERAL  */
#line 591 "scanner_parser/parser.yy"
                  { (yyval.expression)=located(new AST_LITERAL((yyvsp[0].integer_token)), (yyloc)); }
#line 3500 "parser.tab.cc"
    break;

  case 240: /* EXPRESSION_RULE: FLOAT_LITERAL  */
#line 592 "scanner_parser/parser.yy"
                    { (yyval.expression)=located(new AST_FLOAT_LITERAL((yyvsp[0].float_val)), (yyloc)); }
#line 3506 "parser.tab.cc"
    break;

  case 241: /* EXPRESSION_RULE: STRING_LITERAL  */
#line 593 "scanner_parser/parser.yy"
                     { (yyval.expression)=located(new AST_STRING_LITERAL(string((yyvsp[0].string_val))), (yyloc)); }
#line 3512 "parser.tab.cc"
    break;

  case 242: /* EXPRESSION_RULE: TRUE  */
#line 594 "scanner_parser/parser.yy"
           { (yyval.expression)=located(new AST_BOOL_LITERAL(true), (yyloc)); }
#line 3518 "parser.tab.cc"
    break;

  case 243: /* EXPRESSION_RULE: FALSE  */
#line 595 "scanner_parser/parser.yy"
            { (yyval.expression)=located(new AST_BOOL_LITERAL(false), (yyloc)); }
#line 3524 "parser.tab.cc"
    break;

  case 244: /* EXPRESSION_LIST_OPT: EXPRESSION_LIST_RULE  */
#line 598 "scanner_parser/parser.yy"
                           { (yyval.expression_list)=(yyvsp[0].expression_list); }
#line 3530 "parser.tab.cc"
    break;

  case 245: /* EXPRESSION_LIST_OPT: %empty  */
#line 599 "scanner_parser/parser.yy"
             { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); }
#line 3536 "parser.tab.cc"
    break;

  case 246: /* EXPRESSION_LIST_RULE: EXPRESSION_LIST_RULE ',' EXPRESSION_RULE  */
#line 602 "scanner_parser/parser.yy"
                                               { (yyval.expression_list)=(yyvsp[-2].expression_list); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3542 "parser.tab.cc"
    break;

  case 247: /* EXPRESSION_LIST_RULE: EXPRESSION_RULE  */
#line 603 "scanner_parser/parser.yy"
                      { (yyval.expression_list)=shorthand_track_parser_node(new vector<AST_EXPRESSION_RULE*>()); (yyval.expression_list)->push_back((yyvsp[0].expression)); }
#line 3548 "parser.tab.cc"
    break;

  case 248: /* VARIABLE_RULE: IDENTIFIER  */
#line 606 "scanner_parser/parser.yy"
                 { (yyval.variable)=located(new AST_SIMPLE_VARIABLE(string((yyvsp[0].string_val))), (yyloc)); }
#line 3554 "parser.tab.cc"
    break;

  case 249: /* VARIABLE_RULE: IDENTIFIER '[' EXPRESSION_RULE ']'  */
#line 607 "scanner_parser/parser.yy"
                                         { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 3560 "parser.tab.cc"
    break;

  case 250: /* VARIABLE_RULE: IDENTIFIER '.' IDENTIFIER  */
#line 608 "scanner_parser/parser.yy"
                                { (yyval.variable)=located(new AST_MEMBER_VARIABLE(string((yyvsp[-2].string_val)),string((yyvsp[0].string_val))), (yyloc)); }
#line 3566 "parser.tab.cc"
    break;

  case 251: /* VARIABLE_RULE: IDENTIFIER '.' IDENTIFIER '[' EXPRESSION_RULE ']'  */
#line 609 "scanner_parser/parser.yy"
                                                        { (yyval.variable)=located(new AST_ARRAY_VARIABLE(string((yyvsp[-5].string_val)),string((yyvsp[-3].string_val)),(yyvsp[-1].expression)), (yyloc)); }
#line 3572 "parser.tab.cc"
    break;

  case 252: /* READ_VARIABLE_LIST_RULE: READ_VARIABLE_LIST_RULE ',' VARIABLE_RULE  */
#line 612 "scanner_parser/parser.yy"
                                                { (yyval.read_statement)=(yyvsp[-2].read_statement); (yyval.read_statement)->push_back((yyvsp[0].variable)); located((yyval.read_statement), (yyloc)); }
#line 3578 "parser.tab.cc"
    break;

  case 253: /* READ_VARIABLE_LIST_RULE: VARIABLE_RULE  */
#line 613 "scanner_parser/parser.yy"
                    { (yyval.read_statement)=located(new AST_READ_RULE(), (yyloc)); (yyval.read_statement)->push_back((yyvsp[0].variable)); }
#line 3584 "parser.tab.cc"
    break;

  case 254: /* PRINT_VARIABLE_LIST_RULE: PRINT_VARIABLE_LIST_RULE ',' EXPRESSION_RULE  */
#line 616 "scanner_parser/parser.yy"
                                                   { (yyval.print_statement)=(yyvsp[-2].print_statement); (yyval.print_statement)->push_back((yyvsp[0].expression)); located((yyval.print_statement), (yyloc)); }
#line 3590 "parser.tab.cc"
    break;

  case 255: /* PRINT_VARIABLE_LIST_RULE: EXPRESSION_RULE  */
#line 617 "scanner_parser/parser.yy"
                      { (yyval.print_statement)=located(new AST_PRINT_RULE(), (yyloc)); (yyval.print_statement)->push_back((yyvsp[0].expression)); }
#line 3596 "parser.tab.cc"
    break;


#line 3600 "parser.tab.cc"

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

#line 619 "scanner_parser/parser.yy"


void yyerror(char const *s) {
    shorthand_parser_diagnostic(shorthand::diagnostics::ParserSyntaxError, s, yylloc);
}
