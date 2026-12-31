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
    INT_CAST = 296,                /* INT_CAST  */
    FLOAT_CAST = 297,              /* FLOAT_CAST  */
    RECORD = 298,                  /* "'record'"  */
    ENUM = 299,                    /* "'enum'"  */
    OPTION = 300,                  /* "'option'"  */
    RESULT = 301,                  /* "'result'"  */
    SLICE = 302,                   /* "'slice'"  */
    PACKAGE = 303,                 /* "'package'"  */
    MODULE = 304,                  /* "'module'"  */
    IMPORT = 305,                  /* "'import'"  */
    AS = 306,                      /* "'as'"  */
    MODEL = 307,                   /* "'model'"  */
    FORMAT = 308,                  /* "'format'"  */
    PATH = 309,                    /* "'path'"  */
    TASK = 310,                    /* "'task'"  */
    PRECISION = 311,               /* "'precision'"  */
    INPUT_SHAPE = 312,             /* "'input_shape'"  */
    OUTPUT_SHAPE = 313,            /* "'output_shape'"  */
    BACKEND_PREFERENCE = 314,      /* "'backend_preference'"  */
    COMPACT = 315,                 /* "'compact'"  */
    QUALITY_GUARDRAIL = 316,       /* "'quality_guardrail'"  */
    GREENAI_CONTRACT_T = 317,      /* "'greenai_contract'"  */
    FUNCTIONAL_UNIT = 318,         /* "'functional_unit'"  */
    SUCCESS_CRITERIA = 319,        /* "'success_criteria'"  */
    BOUNDARY = 320,                /* "'boundary'"  */
    MEASUREMENT_QUALITY = 321,     /* "'measurement_quality'"  */
    DATA_QUALITY = 322,            /* "'data_quality'"  */
    CARBON_FACTOR = 323,           /* "'carbon_factor'"  */
    ENERGY_BUDGET_J = 324,         /* "'energy_budget_j'"  */
    CARBON_BUDGET_GCO2E = 325,     /* "'carbon_budget_gco2e'"  */
    EVIDENCE_RETENTION = 326,      /* "'evidence_retention'"  */
    CLAIMS_MODE = 327,             /* "'claims_mode'"  */
    EVIDENCE_ONLY = 328,           /* "'evidence_only'"  */
    GREENAI_MEASURE = 329,         /* "'greenai_measure'"  */
    INFER = 330,                   /* "'infer'"  */
    TENSOR = 331,                  /* "'tensor'"  */
    CERTIFICATION_PROFILE = 332,   /* "'certification_profile'"  */
    CERTIFICATION = 333,           /* "'certification'"  */
    WORKLOAD = 334,                /* "'workload'"  */
    MEASUREMENT_PLAN = 335,        /* "'measurement_plan'"  */
    AI_LIFECYCLE = 336,            /* "'ai_lifecycle'"  */
    RAG_PIPELINE = 337,            /* "'rag_pipeline'"  */
    TOKEN_BUDGET = 338,            /* "'token_budget'"  */
    MODEL_ROUTING = 339,           /* "'model_routing'"  */
    GUARDRAILS = 340,              /* "'guardrails'"  */
    INT8 = 341,                    /* "'int8'"  */
    UINT8 = 342,                   /* "'uint8'"  */
    INT32 = 343,                   /* "'int32'"  */
    INT64 = 344,                   /* "'int64'"  */
    FP16 = 345,                    /* "'fp16'"  */
    FP32 = 346,                    /* "'fp32'"  */
    BF16 = 347,                    /* "'bf16'"  */
    INT4 = 348,                    /* "'int4'"  */
    FP64 = 349,                    /* "'fp64'"  */
    ONNX = 350,                    /* "'onnx'"  */
    ENGINE = 351,                  /* "'engine'"  */
    TORCHSCRIPT = 352,             /* "'torchscript'"  */
    OPENVINO_IR = 353,             /* "'openvino_ir'"  */
    GGUF = 354,                    /* "'gguf'"  */
    TENSORRT = 355,                /* "'tensorrt'"  */
    ONNXRUNTIME_TENSORRT = 356,    /* "'onnxruntime_tensorrt'"  */
    ONNXRUNTIME_CUDA = 357,        /* "'onnxruntime_cuda'"  */
    ONNXRUNTIME_CPU = 358,         /* "'onnxruntime_cpu'"  */
    OPENVINO = 359,                /* "'openvino'"  */
    LIBTORCH = 360,                /* "'libtorch'"  */
    LLAMACPP = 361,                /* "'llamacpp'"  */
    FALLBACK = 362,                /* "'fallback'"  */
    MQ1 = 363,                     /* "'MQ1'"  */
    MQ2 = 364,                     /* "'MQ2'"  */
    MQ3 = 365,                     /* "'MQ3'"  */
    MQ4 = 366,                     /* "'MQ4'"  */
    DQ1 = 367,                     /* "'DQ1'"  */
    DQ2 = 368,                     /* "'DQ2'"  */
    DQ3 = 369,                     /* "'DQ3'"  */
    DQ4 = 370,                     /* "'DQ4'"  */
    LOCATION = 371,                /* "'location'"  */
    CI_CD = 372,                   /* "'ci_cd'"  */
    THIRDPARTY = 373,              /* "'thirdparty'"  */
    ACCELERATOR = 374,             /* "'accelerator'"  */
    COMPUTE = 375,                 /* "'compute'"  */
    STORAGE = 376,                 /* "'storage'"  */
    NETWORK = 377                  /* "'network'"  */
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
