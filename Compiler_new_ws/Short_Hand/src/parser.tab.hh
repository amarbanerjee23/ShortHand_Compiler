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
    INT = 284,                     /* "'int'"  */
    FLOAT = 285,                   /* "'float'"  */
    STRING = 286,                  /* "'string'"  */
    VOID = 287,                    /* "'void'"  */
    BOOL = 288,                    /* "'bool'"  */
    DOUBLE = 289,                  /* "'double'"  */
    RETURN = 290,                  /* "'return'"  */
    CONTINUE = 291,                /* "'continue'"  */
    TRUE = 292,                    /* "'true'"  */
    FALSE = 293,                   /* "'false'"  */
    PACKAGE = 294,                 /* "'package'"  */
    MODULE = 295,                  /* "'module'"  */
    IMPORT = 296,                  /* "'import'"  */
    AS = 297,                      /* "'as'"  */
    MODEL = 298,                   /* "'model'"  */
    FORMAT = 299,                  /* "'format'"  */
    PATH = 300,                    /* "'path'"  */
    TASK = 301,                    /* "'task'"  */
    PRECISION = 302,               /* "'precision'"  */
    INPUT_SHAPE = 303,             /* "'input_shape'"  */
    OUTPUT_SHAPE = 304,            /* "'output_shape'"  */
    BACKEND_PREFERENCE = 305,      /* "'backend_preference'"  */
    COMPACT = 306,                 /* "'compact'"  */
    QUALITY_GUARDRAIL = 307,       /* "'quality_guardrail'"  */
    GREENAI_CONTRACT_T = 308,      /* "'greenai_contract'"  */
    FUNCTIONAL_UNIT = 309,         /* "'functional_unit'"  */
    SUCCESS_CRITERIA = 310,        /* "'success_criteria'"  */
    BOUNDARY = 311,                /* "'boundary'"  */
    MEASUREMENT_QUALITY = 312,     /* "'measurement_quality'"  */
    DATA_QUALITY = 313,            /* "'data_quality'"  */
    CARBON_FACTOR = 314,           /* "'carbon_factor'"  */
    ENERGY_BUDGET_J = 315,         /* "'energy_budget_j'"  */
    CARBON_BUDGET_GCO2E = 316,     /* "'carbon_budget_gco2e'"  */
    EVIDENCE_RETENTION = 317,      /* "'evidence_retention'"  */
    CLAIMS_MODE = 318,             /* "'claims_mode'"  */
    EVIDENCE_ONLY = 319,           /* "'evidence_only'"  */
    GREENAI_MEASURE = 320,         /* "'greenai_measure'"  */
    INFER = 321,                   /* "'infer'"  */
    TENSOR = 322,                  /* "'tensor'"  */
    CERTIFICATION_PROFILE = 323,   /* "'certification_profile'"  */
    CERTIFICATION = 324,           /* "'certification'"  */
    WORKLOAD = 325,                /* "'workload'"  */
    MEASUREMENT_PLAN = 326,        /* "'measurement_plan'"  */
    AI_LIFECYCLE = 327,            /* "'ai_lifecycle'"  */
    RAG_PIPELINE = 328,            /* "'rag_pipeline'"  */
    TOKEN_BUDGET = 329,            /* "'token_budget'"  */
    MODEL_ROUTING = 330,           /* "'model_routing'"  */
    GUARDRAILS = 331,              /* "'guardrails'"  */
    INT8 = 332,                    /* "'int8'"  */
    FP16 = 333,                    /* "'fp16'"  */
    FP32 = 334,                    /* "'fp32'"  */
    BF16 = 335,                    /* "'bf16'"  */
    INT4 = 336,                    /* "'int4'"  */
    FP64 = 337,                    /* "'fp64'"  */
    ONNX = 338,                    /* "'onnx'"  */
    ENGINE = 339,                  /* "'engine'"  */
    TORCHSCRIPT = 340,             /* "'torchscript'"  */
    OPENVINO_IR = 341,             /* "'openvino_ir'"  */
    GGUF = 342,                    /* "'gguf'"  */
    TENSORRT = 343,                /* "'tensorrt'"  */
    ONNXRUNTIME_TENSORRT = 344,    /* "'onnxruntime_tensorrt'"  */
    ONNXRUNTIME_CUDA = 345,        /* "'onnxruntime_cuda'"  */
    ONNXRUNTIME_CPU = 346,         /* "'onnxruntime_cpu'"  */
    OPENVINO = 347,                /* "'openvino'"  */
    LIBTORCH = 348,                /* "'libtorch'"  */
    LLAMACPP = 349,                /* "'llamacpp'"  */
    FALLBACK = 350,                /* "'fallback'"  */
    MQ1 = 351,                     /* "'MQ1'"  */
    MQ2 = 352,                     /* "'MQ2'"  */
    MQ3 = 353,                     /* "'MQ3'"  */
    MQ4 = 354,                     /* "'MQ4'"  */
    DQ1 = 355,                     /* "'DQ1'"  */
    DQ2 = 356,                     /* "'DQ2'"  */
    DQ3 = 357,                     /* "'DQ3'"  */
    DQ4 = 358,                     /* "'DQ4'"  */
    LOCATION = 359,                /* "'location'"  */
    CI_CD = 360,                   /* "'ci_cd'"  */
    THIRDPARTY = 361,              /* "'thirdparty'"  */
    ACCELERATOR = 362,             /* "'accelerator'"  */
    COMPUTE = 363,                 /* "'compute'"  */
    STORAGE = 364,                 /* "'storage'"  */
    NETWORK = 365                  /* "'network'"  */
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
