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
    TYPE_IDENTIFIER = 271,         /* TYPE_IDENTIFIER  */
    AI_INFER_BUILTIN = 272,        /* AI_INFER_BUILTIN  */
    GREENAI_REPORT_BUILTIN = 273,  /* GREENAI_REPORT_BUILTIN  */
    INT_LITERAL = 274,             /* INT_LITERAL  */
    FLOAT_LITERAL = 275,           /* FLOAT_LITERAL  */
    READ = 276,                    /* READ  */
    PRINT = 277,                   /* PRINT  */
    GOTO = 278,                    /* GOTO  */
    BREAK = 279,                   /* BREAK  */
    WHILE = 280,                   /* WHILE  */
    LOOP = 281,                    /* LOOP  */
    ELSE = 282,                    /* ELSE  */
    IF = 283,                      /* IF  */
    DEF = 284,                     /* DEF  */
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
    RECORD = 295,                  /* RECORD  */
    ENUM = 296,                    /* ENUM  */
    OPTION = 297,                  /* OPTION  */
    RESULT = 298,                  /* RESULT  */
    SLICE = 299,                   /* SLICE  */
    PACKAGE = 300,                 /* PACKAGE  */
    MODULE = 301,                  /* MODULE  */
    IMPORT = 302,                  /* IMPORT  */
    AS = 303,                      /* AS  */
    MODEL = 304,                   /* MODEL  */
    FORMAT = 305,                  /* FORMAT  */
    PATH = 306,                    /* PATH  */
    TASK = 307,                    /* TASK  */
    PRECISION = 308,               /* PRECISION  */
    INPUT_SHAPE = 309,             /* INPUT_SHAPE  */
    OUTPUT_SHAPE = 310,            /* OUTPUT_SHAPE  */
    BACKEND_PREFERENCE = 311,      /* BACKEND_PREFERENCE  */
    COMPACT = 312,                 /* COMPACT  */
    QUALITY_GUARDRAIL = 313,       /* QUALITY_GUARDRAIL  */
    GREENAI_CONTRACT_T = 314,      /* GREENAI_CONTRACT_T  */
    FUNCTIONAL_UNIT = 315,         /* FUNCTIONAL_UNIT  */
    SUCCESS_CRITERIA = 316,        /* SUCCESS_CRITERIA  */
    BOUNDARY = 317,                /* BOUNDARY  */
    MEASUREMENT_QUALITY = 318,     /* MEASUREMENT_QUALITY  */
    DATA_QUALITY = 319,            /* DATA_QUALITY  */
    CARBON_FACTOR = 320,           /* CARBON_FACTOR  */
    ENERGY_BUDGET_J = 321,         /* ENERGY_BUDGET_J  */
    CARBON_BUDGET_GCO2E = 322,     /* CARBON_BUDGET_GCO2E  */
    EVIDENCE_RETENTION = 323,      /* EVIDENCE_RETENTION  */
    CLAIMS_MODE = 324,             /* CLAIMS_MODE  */
    EVIDENCE_ONLY = 325,           /* EVIDENCE_ONLY  */
    GREENAI_MEASURE = 326,         /* GREENAI_MEASURE  */
    INFER = 327,                   /* INFER  */
    TENSOR = 328,                  /* TENSOR  */
    CERTIFICATION_PROFILE = 329,   /* CERTIFICATION_PROFILE  */
    CERTIFICATION = 330,           /* CERTIFICATION  */
    WORKLOAD = 331,                /* WORKLOAD  */
    MEASUREMENT_PLAN = 332,        /* MEASUREMENT_PLAN  */
    AI_LIFECYCLE = 333,            /* AI_LIFECYCLE  */
    RAG_PIPELINE = 334,            /* RAG_PIPELINE  */
    TOKEN_BUDGET = 335,            /* TOKEN_BUDGET  */
    MODEL_ROUTING = 336,           /* MODEL_ROUTING  */
    GUARDRAILS = 337,              /* GUARDRAILS  */
    INT8 = 338,                    /* INT8  */
    FP16 = 339,                    /* FP16  */
    FP32 = 340,                    /* FP32  */
    BF16 = 341,                    /* BF16  */
    INT4 = 342,                    /* INT4  */
    FP64 = 343,                    /* FP64  */
    ONNX = 344,                    /* ONNX  */
    ENGINE = 345,                  /* ENGINE  */
    TORCHSCRIPT = 346,             /* TORCHSCRIPT  */
    OPENVINO_IR = 347,             /* OPENVINO_IR  */
    GGUF = 348,                    /* GGUF  */
    TENSORRT = 349,                /* TENSORRT  */
    ONNXRUNTIME_TENSORRT = 350,    /* ONNXRUNTIME_TENSORRT  */
    ONNXRUNTIME_CUDA = 351,        /* ONNXRUNTIME_CUDA  */
    ONNXRUNTIME_CPU = 352,         /* ONNXRUNTIME_CPU  */
    OPENVINO = 353,                /* OPENVINO  */
    LIBTORCH = 354,                /* LIBTORCH  */
    LLAMACPP = 355,                /* LLAMACPP  */
    FALLBACK = 356,                /* FALLBACK  */
    MQ1 = 357,                     /* MQ1  */
    MQ2 = 358,                     /* MQ2  */
    MQ3 = 359,                     /* MQ3  */
    MQ4 = 360,                     /* MQ4  */
    DQ1 = 361,                     /* DQ1  */
    DQ2 = 362,                     /* DQ2  */
    DQ3 = 363,                     /* DQ3  */
    DQ4 = 364,                     /* DQ4  */
    LOCATION = 365,                /* LOCATION  */
    CI_CD = 366,                   /* CI_CD  */
    THIRDPARTY = 367,              /* THIRDPARTY  */
    ACCELERATOR = 368,             /* ACCELERATOR  */
    COMPUTE = 369,                 /* COMPUTE  */
    STORAGE = 370,                 /* STORAGE  */
    NETWORK = 371                  /* NETWORK  */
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
