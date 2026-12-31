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
    TYPE_IDENTIFIER = 271,         /* "type identifier"  */
    AI_INFER_BUILTIN = 272,        /* "'ai_infer'"  */
    GREENAI_REPORT_BUILTIN = 273,  /* "'greenai'"  */
    INT_LITERAL = 274,             /* "integer literal"  */
    FLOAT_LITERAL = 275,           /* "float literal"  */
    READ = 276,                    /* "'read'"  */
    PRINT = 277,                   /* "'print'"  */
    GOTO = 278,                    /* "'goto'"  */
    BREAK = 279,                   /* "'break'"  */
    WHILE = 280,                   /* "'while'"  */
    LOOP = 281,                    /* "'loop'"  */
    ELSE = 282,                    /* "'else'"  */
    IF = 283,                      /* "'if'"  */
    DEF = 284,                     /* "'def'"  */
    LOAD_TENSOR = 285,             /* "'load_tensor'"  */
    INT = 286,                     /* "'int'"  */
    FLOAT = 287,                   /* "'float'"  */
    STRING = 288,                  /* "'string'"  */
    VOID = 289,                    /* "'void'"  */
    BOOL = 290,                    /* "'bool'"  */
    DOUBLE = 291,                  /* "'double'"  */
    RETURN = 292,                  /* "'return'"  */
    CONTINUE = 293,                /* "'continue'"  */
    TRUE = 294,                    /* "'true'"  */
    FALSE = 295,                   /* "'false'"  */
    RECORD = 296,                  /* "'record'"  */
    ENUM = 297,                    /* "'enum'"  */
    OPTION = 298,                  /* "'option'"  */
    RESULT = 299,                  /* "'result'"  */
    SLICE = 300,                   /* "'slice'"  */
    PACKAGE = 301,                 /* "'package'"  */
    MODULE = 302,                  /* "'module'"  */
    IMPORT = 303,                  /* "'import'"  */
    AS = 304,                      /* "'as'"  */
    MODEL = 305,                   /* "'model'"  */
    FORMAT = 306,                  /* "'format'"  */
    PATH = 307,                    /* "'path'"  */
    TASK = 308,                    /* "'task'"  */
    PRECISION = 309,               /* "'precision'"  */
    INPUT_SHAPE = 310,             /* "'input_shape'"  */
    OUTPUT_SHAPE = 311,            /* "'output_shape'"  */
    BACKEND_PREFERENCE = 312,      /* "'backend_preference'"  */
    COMPACT = 313,                 /* "'compact'"  */
    QUALITY_GUARDRAIL = 314,       /* "'quality_guardrail'"  */
    GREENAI_CONTRACT_T = 315,      /* "'greenai_contract'"  */
    FUNCTIONAL_UNIT = 316,         /* "'functional_unit'"  */
    SUCCESS_CRITERIA = 317,        /* "'success_criteria'"  */
    BOUNDARY = 318,                /* "'boundary'"  */
    MEASUREMENT_QUALITY = 319,     /* "'measurement_quality'"  */
    DATA_QUALITY = 320,            /* "'data_quality'"  */
    CARBON_FACTOR = 321,           /* "'carbon_factor'"  */
    ENERGY_BUDGET_J = 322,         /* "'energy_budget_j'"  */
    CARBON_BUDGET_GCO2E = 323,     /* "'carbon_budget_gco2e'"  */
    EVIDENCE_RETENTION = 324,      /* "'evidence_retention'"  */
    CLAIMS_MODE = 325,             /* "'claims_mode'"  */
    EVIDENCE_ONLY = 326,           /* "'evidence_only'"  */
    GREENAI_MEASURE = 327,         /* "'greenai_measure'"  */
    INFER = 328,                   /* "'infer'"  */
    TENSOR = 329,                  /* "'tensor'"  */
    CERTIFICATION_PROFILE = 330,   /* "'certification_profile'"  */
    CERTIFICATION = 331,           /* "'certification'"  */
    WORKLOAD = 332,                /* "'workload'"  */
    MEASUREMENT_PLAN = 333,        /* "'measurement_plan'"  */
    AI_LIFECYCLE = 334,            /* "'ai_lifecycle'"  */
    RAG_PIPELINE = 335,            /* "'rag_pipeline'"  */
    TOKEN_BUDGET = 336,            /* "'token_budget'"  */
    MODEL_ROUTING = 337,           /* "'model_routing'"  */
    GUARDRAILS = 338,              /* "'guardrails'"  */
    INT8 = 339,                    /* "'int8'"  */
    UINT8 = 340,                   /* "'uint8'"  */
    INT32 = 341,                   /* "'int32'"  */
    INT64 = 342,                   /* "'int64'"  */
    FP16 = 343,                    /* "'fp16'"  */
    FP32 = 344,                    /* "'fp32'"  */
    BF16 = 345,                    /* "'bf16'"  */
    INT4 = 346,                    /* "'int4'"  */
    FP64 = 347,                    /* "'fp64'"  */
    ONNX = 348,                    /* "'onnx'"  */
    ENGINE = 349,                  /* "'engine'"  */
    TORCHSCRIPT = 350,             /* "'torchscript'"  */
    OPENVINO_IR = 351,             /* "'openvino_ir'"  */
    GGUF = 352,                    /* "'gguf'"  */
    TENSORRT = 353,                /* "'tensorrt'"  */
    ONNXRUNTIME_TENSORRT = 354,    /* "'onnxruntime_tensorrt'"  */
    ONNXRUNTIME_CUDA = 355,        /* "'onnxruntime_cuda'"  */
    ONNXRUNTIME_CPU = 356,         /* "'onnxruntime_cpu'"  */
    OPENVINO = 357,                /* "'openvino'"  */
    LIBTORCH = 358,                /* "'libtorch'"  */
    LLAMACPP = 359,                /* "'llamacpp'"  */
    FALLBACK = 360,                /* "'fallback'"  */
    MQ1 = 361,                     /* "'MQ1'"  */
    MQ2 = 362,                     /* "'MQ2'"  */
    MQ3 = 363,                     /* "'MQ3'"  */
    MQ4 = 364,                     /* "'MQ4'"  */
    DQ1 = 365,                     /* "'DQ1'"  */
    DQ2 = 366,                     /* "'DQ2'"  */
    DQ3 = 367,                     /* "'DQ3'"  */
    DQ4 = 368,                     /* "'DQ4'"  */
    LOCATION = 369,                /* "'location'"  */
    CI_CD = 370,                   /* "'ci_cd'"  */
    THIRDPARTY = 371,              /* "'thirdparty'"  */
    ACCELERATOR = 372,             /* "'accelerator'"  */
    COMPUTE = 373,                 /* "'compute'"  */
    STORAGE = 374,                 /* "'storage'"  */
    NETWORK = 375                  /* "'network'"  */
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
