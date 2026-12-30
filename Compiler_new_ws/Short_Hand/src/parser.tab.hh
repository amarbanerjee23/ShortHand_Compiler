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
    ETOK = 258,                    /* "invalid token"  */
    OR = 259,                      /* "'||'"  */
    AND = 260,                     /* "'&&'"  */
    EQUAL = 261,                   /* "'=='"  */
    NOT_EQUAL = 262,               /* "'!='"  */
    LESS = 263,                    /* "'<'"  */
    LESS_OR_EQUAL = 264,           /* "'<='"  */
    GREATER = 265,                 /* "'>'"  */
    GREATER_OR_EQUAL = 266,        /* "'>='"  */
    ARROW = 267,                   /* "'->'"  */
    UMINUS = 268,                  /* UMINUS  */
    STRING_LITERAL = 269,          /* "string literal"  */
    IDENTIFIER = 270,              /* "identifier"  */
    AI_INFER_BUILTIN = 271,        /* "'ai_infer'"  */
    GREENAI_REPORT_BUILTIN = 272,  /* "'greenai'"  */
    INT_LITERAL = 273,             /* "integer literal"  */
    FLOAT_LITERAL = 274,           /* "float literal"  */
    READ = 275,                    /* "'read'"  */
    PRINT = 276,                   /* "'print'"  */
    GOTO = 277,                    /* "'goto'"  */
    BREAK = 278,                   /* "'break'"  */
    WHILE = 279,                   /* "'while'"  */
    LOOP = 280,                    /* "'loop'"  */
    ELSE = 281,                    /* "'else'"  */
    IF = 282,                      /* "'if'"  */
    DEF = 283,                     /* "'def'"  */
    LOAD_TENSOR = 284,             /* "'load_tensor'"  */
    INT = 285,                     /* "'int'"  */
    FLOAT = 286,                   /* "'float'"  */
    STRING = 287,                  /* "'string'"  */
    VOID = 288,                    /* "'void'"  */
    BOOL = 289,                    /* "'bool'"  */
    DOUBLE = 290,                  /* "'double'"  */
    RETURN = 291,                  /* "'return'"  */
    CONTINUE = 292,                /* "'continue'"  */
    TRUE = 293,                    /* "'true'"  */
    FALSE = 294,                   /* "'false'"  */
    PACKAGE = 295,                 /* "'package'"  */
    MODULE = 296,                  /* "'module'"  */
    IMPORT = 297,                  /* "'import'"  */
    AS = 298,                      /* "'as'"  */
    MODEL = 299,                   /* "'model'"  */
    FORMAT = 300,                  /* "'format'"  */
    PATH = 301,                    /* "'path'"  */
    TASK = 302,                    /* "'task'"  */
    PRECISION = 303,               /* "'precision'"  */
    INPUT_SHAPE = 304,             /* "'input_shape'"  */
    OUTPUT_SHAPE = 305,            /* "'output_shape'"  */
    BACKEND_PREFERENCE = 306,      /* "'backend_preference'"  */
    COMPACT = 307,                 /* "'compact'"  */
    QUALITY_GUARDRAIL = 308,       /* "'quality_guardrail'"  */
    GREENAI_CONTRACT_T = 309,      /* "'greenai_contract'"  */
    FUNCTIONAL_UNIT = 310,         /* "'functional_unit'"  */
    SUCCESS_CRITERIA = 311,        /* "'success_criteria'"  */
    BOUNDARY = 312,                /* "'boundary'"  */
    MEASUREMENT_QUALITY = 313,     /* "'measurement_quality'"  */
    DATA_QUALITY = 314,            /* "'data_quality'"  */
    CARBON_FACTOR = 315,           /* "'carbon_factor'"  */
    ENERGY_BUDGET_J = 316,         /* "'energy_budget_j'"  */
    CARBON_BUDGET_GCO2E = 317,     /* "'carbon_budget_gco2e'"  */
    EVIDENCE_RETENTION = 318,      /* "'evidence_retention'"  */
    CLAIMS_MODE = 319,             /* "'claims_mode'"  */
    EVIDENCE_ONLY = 320,           /* "'evidence_only'"  */
    GREENAI_MEASURE = 321,         /* "'greenai_measure'"  */
    INFER = 322,                   /* "'infer'"  */
    TENSOR = 323,                  /* "'tensor'"  */
    CERTIFICATION_PROFILE = 324,   /* "'certification_profile'"  */
    CERTIFICATION = 325,           /* "'certification'"  */
    WORKLOAD = 326,                /* "'workload'"  */
    MEASUREMENT_PLAN = 327,        /* "'measurement_plan'"  */
    AI_LIFECYCLE = 328,            /* "'ai_lifecycle'"  */
    RAG_PIPELINE = 329,            /* "'rag_pipeline'"  */
    TOKEN_BUDGET = 330,            /* "'token_budget'"  */
    MODEL_ROUTING = 331,           /* "'model_routing'"  */
    GUARDRAILS = 332,              /* "'guardrails'"  */
    INT8 = 333,                    /* "'int8'"  */
    UINT8 = 334,                   /* "'uint8'"  */
    INT32 = 335,                   /* "'int32'"  */
    INT64 = 336,                   /* "'int64'"  */
    FP16 = 337,                    /* "'fp16'"  */
    FP32 = 338,                    /* "'fp32'"  */
    BF16 = 339,                    /* "'bf16'"  */
    INT4 = 340,                    /* "'int4'"  */
    FP64 = 341,                    /* "'fp64'"  */
    ONNX = 342,                    /* "'onnx'"  */
    ENGINE = 343,                  /* "'engine'"  */
    TORCHSCRIPT = 344,             /* "'torchscript'"  */
    OPENVINO_IR = 345,             /* "'openvino_ir'"  */
    GGUF = 346,                    /* "'gguf'"  */
    TENSORRT = 347,                /* "'tensorrt'"  */
    ONNXRUNTIME_TENSORRT = 348,    /* "'onnxruntime_tensorrt'"  */
    ONNXRUNTIME_CUDA = 349,        /* "'onnxruntime_cuda'"  */
    ONNXRUNTIME_CPU = 350,         /* "'onnxruntime_cpu'"  */
    OPENVINO = 351,                /* "'openvino'"  */
    LIBTORCH = 352,                /* "'libtorch'"  */
    LLAMACPP = 353,                /* "'llamacpp'"  */
    FALLBACK = 354,                /* "'fallback'"  */
    MQ1 = 355,                     /* "'MQ1'"  */
    MQ2 = 356,                     /* "'MQ2'"  */
    MQ3 = 357,                     /* "'MQ3'"  */
    MQ4 = 358,                     /* "'MQ4'"  */
    DQ1 = 359,                     /* "'DQ1'"  */
    DQ2 = 360,                     /* "'DQ2'"  */
    DQ3 = 361,                     /* "'DQ3'"  */
    DQ4 = 362,                     /* "'DQ4'"  */
    LOCATION = 363,                /* "'location'"  */
    CI_CD = 364,                   /* "'ci_cd'"  */
    THIRDPARTY = 365,              /* "'thirdparty'"  */
    ACCELERATOR = 366,             /* "'accelerator'"  */
    COMPUTE = 367,                 /* "'compute'"  */
    STORAGE = 368,                 /* "'storage'"  */
    NETWORK = 369                  /* "'network'"  */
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
