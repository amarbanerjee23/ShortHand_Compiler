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
# define YYDEBUG 0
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
    INT = 284,                     /* INT  */
    FLOAT = 285,                   /* FLOAT  */
    STRING = 286,                  /* STRING  */
    VOID = 287,                    /* VOID  */
    BOOL = 288,                    /* BOOL  */
    DOUBLE = 289,                  /* DOUBLE  */
    RETURN = 290,                  /* RETURN  */
    CONTINUE = 291,                /* CONTINUE  */
    TRUE = 292,                    /* TRUE  */
    FALSE = 293,                   /* FALSE  */
    INT_CAST = 294,                /* INT_CAST  */
    FLOAT_CAST = 295,              /* FLOAT_CAST  */
    PACKAGE = 296,                 /* PACKAGE  */
    MODULE = 297,                  /* MODULE  */
    IMPORT = 298,                  /* IMPORT  */
    AS = 299,                      /* AS  */
    MODEL = 300,                   /* MODEL  */
    FORMAT = 301,                  /* FORMAT  */
    PATH = 302,                    /* PATH  */
    TASK = 303,                    /* TASK  */
    PRECISION = 304,               /* PRECISION  */
    INPUT_SHAPE = 305,             /* INPUT_SHAPE  */
    OUTPUT_SHAPE = 306,            /* OUTPUT_SHAPE  */
    BACKEND_PREFERENCE = 307,      /* BACKEND_PREFERENCE  */
    COMPACT = 308,                 /* COMPACT  */
    QUALITY_GUARDRAIL = 309,       /* QUALITY_GUARDRAIL  */
    GREENAI_CONTRACT_T = 310,      /* GREENAI_CONTRACT_T  */
    FUNCTIONAL_UNIT = 311,         /* FUNCTIONAL_UNIT  */
    SUCCESS_CRITERIA = 312,        /* SUCCESS_CRITERIA  */
    BOUNDARY = 313,                /* BOUNDARY  */
    MEASUREMENT_QUALITY = 314,     /* MEASUREMENT_QUALITY  */
    DATA_QUALITY = 315,            /* DATA_QUALITY  */
    CARBON_FACTOR = 316,           /* CARBON_FACTOR  */
    ENERGY_BUDGET_J = 317,         /* ENERGY_BUDGET_J  */
    CARBON_BUDGET_GCO2E = 318,     /* CARBON_BUDGET_GCO2E  */
    EVIDENCE_RETENTION = 319,      /* EVIDENCE_RETENTION  */
    CLAIMS_MODE = 320,             /* CLAIMS_MODE  */
    EVIDENCE_ONLY = 321,           /* EVIDENCE_ONLY  */
    GREENAI_MEASURE = 322,         /* GREENAI_MEASURE  */
    INFER = 323,                   /* INFER  */
    TENSOR = 324,                  /* TENSOR  */
    CERTIFICATION_PROFILE = 325,   /* CERTIFICATION_PROFILE  */
    CERTIFICATION = 326,           /* CERTIFICATION  */
    WORKLOAD = 327,                /* WORKLOAD  */
    MEASUREMENT_PLAN = 328,        /* MEASUREMENT_PLAN  */
    AI_LIFECYCLE = 329,            /* AI_LIFECYCLE  */
    RAG_PIPELINE = 330,            /* RAG_PIPELINE  */
    TOKEN_BUDGET = 331,            /* TOKEN_BUDGET  */
    MODEL_ROUTING = 332,           /* MODEL_ROUTING  */
    GUARDRAILS = 333,              /* GUARDRAILS  */
    INT8 = 334,                    /* INT8  */
    INT32 = 335,                   /* INT32  */
    FP16 = 336,                    /* FP16  */
    FP32 = 337,                    /* FP32  */
    BF16 = 338,                    /* BF16  */
    INT4 = 339,                    /* INT4  */
    FP64 = 340,                    /* FP64  */
    ONNX = 341,                    /* ONNX  */
    ENGINE = 342,                  /* ENGINE  */
    TORCHSCRIPT = 343,             /* TORCHSCRIPT  */
    OPENVINO_IR = 344,             /* OPENVINO_IR  */
    GGUF = 345,                    /* GGUF  */
    TENSORRT = 346,                /* TENSORRT  */
    ONNXRUNTIME_TENSORRT = 347,    /* ONNXRUNTIME_TENSORRT  */
    ONNXRUNTIME_CUDA = 348,        /* ONNXRUNTIME_CUDA  */
    ONNXRUNTIME_CPU = 349,         /* ONNXRUNTIME_CPU  */
    OPENVINO = 350,                /* OPENVINO  */
    LIBTORCH = 351,                /* LIBTORCH  */
    LLAMACPP = 352,                /* LLAMACPP  */
    FALLBACK = 353,                /* FALLBACK  */
    MQ1 = 354,                     /* MQ1  */
    MQ2 = 355,                     /* MQ2  */
    MQ3 = 356,                     /* MQ3  */
    MQ4 = 357,                     /* MQ4  */
    DQ1 = 358,                     /* DQ1  */
    DQ2 = 359,                     /* DQ2  */
    DQ3 = 360,                     /* DQ3  */
    DQ4 = 361,                     /* DQ4  */
    LOCATION = 362,                /* LOCATION  */
    CI_CD = 363,                   /* CI_CD  */
    THIRDPARTY = 364,              /* THIRDPARTY  */
    ACCELERATOR = 365,             /* ACCELERATOR  */
    COMPUTE = 366,                 /* COMPUTE  */
    STORAGE = 367,                 /* STORAGE  */
    NETWORK = 368                  /* NETWORK  */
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
