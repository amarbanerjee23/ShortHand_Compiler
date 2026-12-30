/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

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

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_YY_PARSER_TAB_HH_INCLUDED
# define YY_YY_PARSER_TAB_HH_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 1
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    ETOK = 258,                    /* ETOK  */
    OR = 259,                      /* OR  */
    AND = 260,                     /* AND  */
    EQUAL = 261,                   /* EQUAL  */
    NOT_EQUAL = 262,               /* NOT_EQUAL  */
    LESS = 263,                    /* LESS  */
    LESS_OR_EQUAL = 264,           /* LESS_OR_EQUAL  */
    GREATER = 265,                 /* GREATER  */
    GREATER_OR_EQUAL = 266,        /* GREATER_OR_EQUAL  */
    ARROW = 267,                   /* ARROW  */
    UMINUS = 268,                  /* UMINUS  */
    STRING_LITERAL = 269,          /* STRING_LITERAL  */
    IDENTIFIER = 270,              /* IDENTIFIER  */
    AI_INFER_BUILTIN = 271,        /* AI_INFER_BUILTIN  */
    GREENAI_REPORT_BUILTIN = 272,  /* GREENAI_REPORT_BUILTIN  */
    INT_LITERAL = 273,             /* INT_LITERAL  */
    FLOAT_LITERAL = 274,           /* FLOAT_LITERAL  */
    READ = 275,                    /* READ  */
    PRINT = 276,                   /* PRINT  */
    GOTO = 277,                    /* GOTO  */
    BREAK = 278,                   /* BREAK  */
    WHILE = 279,                   /* WHILE  */
    LOOP = 280,                    /* LOOP  */
    ELSE = 281,                    /* ELSE  */
    IF = 282,                      /* IF  */
    DEF = 283,                     /* DEF  */
    LOAD_TENSOR = 284,             /* LOAD_TENSOR  */
    INT = 285,                     /* INT  */
    FLOAT = 286,                   /* FLOAT  */
    STRING = 287,                  /* STRING  */
    VOID = 288,                    /* VOID  */
    BOOL = 289,                    /* BOOL  */
    DOUBLE = 290,                  /* DOUBLE  */
    RETURN = 291,                  /* RETURN  */
    CONTINUE = 292,                /* CONTINUE  */
    TRUE = 293,                    /* TRUE  */
    FALSE = 294,                   /* FALSE  */
    PACKAGE = 295,                 /* PACKAGE  */
    MODULE = 296,                  /* MODULE  */
    IMPORT = 297,                  /* IMPORT  */
    AS = 298,                      /* AS  */
    MODEL = 299,                   /* MODEL  */
    FORMAT = 300,                  /* FORMAT  */
    PATH = 301,                    /* PATH  */
    TASK = 302,                    /* TASK  */
    PRECISION = 303,               /* PRECISION  */
    INPUT_SHAPE = 304,             /* INPUT_SHAPE  */
    OUTPUT_SHAPE = 305,            /* OUTPUT_SHAPE  */
    BACKEND_PREFERENCE = 306,      /* BACKEND_PREFERENCE  */
    COMPACT = 307,                 /* COMPACT  */
    QUALITY_GUARDRAIL = 308,       /* QUALITY_GUARDRAIL  */
    GREENAI_CONTRACT_T = 309,      /* GREENAI_CONTRACT_T  */
    FUNCTIONAL_UNIT = 310,         /* FUNCTIONAL_UNIT  */
    SUCCESS_CRITERIA = 311,        /* SUCCESS_CRITERIA  */
    BOUNDARY = 312,                /* BOUNDARY  */
    MEASUREMENT_QUALITY = 313,     /* MEASUREMENT_QUALITY  */
    DATA_QUALITY = 314,            /* DATA_QUALITY  */
    CARBON_FACTOR = 315,           /* CARBON_FACTOR  */
    ENERGY_BUDGET_J = 316,         /* ENERGY_BUDGET_J  */
    CARBON_BUDGET_GCO2E = 317,     /* CARBON_BUDGET_GCO2E  */
    EVIDENCE_RETENTION = 318,      /* EVIDENCE_RETENTION  */
    CLAIMS_MODE = 319,             /* CLAIMS_MODE  */
    EVIDENCE_ONLY = 320,           /* EVIDENCE_ONLY  */
    GREENAI_MEASURE = 321,         /* GREENAI_MEASURE  */
    INFER = 322,                   /* INFER  */
    TENSOR = 323,                  /* TENSOR  */
    CERTIFICATION_PROFILE = 324,   /* CERTIFICATION_PROFILE  */
    CERTIFICATION = 325,           /* CERTIFICATION  */
    WORKLOAD = 326,                /* WORKLOAD  */
    MEASUREMENT_PLAN = 327,        /* MEASUREMENT_PLAN  */
    AI_LIFECYCLE = 328,            /* AI_LIFECYCLE  */
    RAG_PIPELINE = 329,            /* RAG_PIPELINE  */
    TOKEN_BUDGET = 330,            /* TOKEN_BUDGET  */
    MODEL_ROUTING = 331,           /* MODEL_ROUTING  */
    GUARDRAILS = 332,              /* GUARDRAILS  */
    INT8 = 333,                    /* INT8  */
    FP16 = 334,                    /* FP16  */
    FP32 = 335,                    /* FP32  */
    BF16 = 336,                    /* BF16  */
    INT4 = 337,                    /* INT4  */
    FP64 = 338,                    /* FP64  */
    ONNX = 339,                    /* ONNX  */
    ENGINE = 340,                  /* ENGINE  */
    TORCHSCRIPT = 341,             /* TORCHSCRIPT  */
    OPENVINO_IR = 342,             /* OPENVINO_IR  */
    GGUF = 343,                    /* GGUF  */
    TENSORRT = 344,                /* TENSORRT  */
    ONNXRUNTIME_TENSORRT = 345,    /* ONNXRUNTIME_TENSORRT  */
    ONNXRUNTIME_CUDA = 346,        /* ONNXRUNTIME_CUDA  */
    ONNXRUNTIME_CPU = 347,         /* ONNXRUNTIME_CPU  */
    OPENVINO = 348,                /* OPENVINO  */
    LIBTORCH = 349,                /* LIBTORCH  */
    LLAMACPP = 350,                /* LLAMACPP  */
    FALLBACK = 351,                /* FALLBACK  */
    MQ1 = 352,                     /* MQ1  */
    MQ2 = 353,                     /* MQ2  */
    MQ3 = 354,                     /* MQ3  */
    MQ4 = 355,                     /* MQ4  */
    DQ1 = 356,                     /* DQ1  */
    DQ2 = 357,                     /* DQ2  */
    DQ3 = 358,                     /* DQ3  */
    DQ4 = 359,                     /* DQ4  */
    LOCATION = 360,                /* LOCATION  */
    CI_CD = 361,                   /* CI_CD  */
    THIRDPARTY = 362,              /* THIRDPARTY  */
    ACCELERATOR = 363,             /* ACCELERATOR  */
    COMPUTE = 364,                 /* COMPUTE  */
    STORAGE = 365,                 /* STORAGE  */
    NETWORK = 366                  /* NETWORK  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */

/* Location type.  */
#if ! defined YYLTYPE && ! defined YYLTYPE_IS_DECLARED
typedef struct YYLTYPE YYLTYPE;
struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
};
# define YYLTYPE_IS_DECLARED 1
# define YYLTYPE_IS_TRIVIAL 1
#endif


extern YYSTYPE yylval;
extern YYLTYPE yylloc;

int yyparse (void);


#endif /* !YY_YY_PARSER_TAB_HH_INCLUDED  */
