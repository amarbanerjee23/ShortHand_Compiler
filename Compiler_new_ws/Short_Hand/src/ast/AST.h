#ifndef _AST_H
#define _AST_H

#include <vector>
#include <string>

using namespace std;

class AST_NODE;
class AST_PROGRAM;
class AST_DATA_DECLARATION_BLOCK;
class AST_DATA_DECLARATION_RULE;
class AST_DATA_DECLARATION_VARIABLE;
class AST_DATA_DECLARATION_SIMPLE;
class AST_DATA_DECLARATION_ARRAY;
class AST_FUNCTION_LIST_RULE;
class AST_FUNCTION_RULE;
class AST_LOGIC_BLOCK;
class AST_STATEMENT_RULE;
class AST_EXPRESSION_STATEMENT_RULE;
class AST_ASSIGNMENT_RULE;
class AST_STATEMENTS_BLOCK;
class AST_IF_STATEMENT;
class AST_FUNCTION_CALL_RULE;
class AST_IF_ELSE_STATEMENT;
class AST_FOR_LOOP_STATEMENT_RULE;
class AST_WHILE_LOOP_STATEMENT_RULE;
class AST_GOTO_STATEMENT_RULE;
class AST_READ_RULE;
class AST_PRINT_RULE;
class AST_LABEL_RULE;
class AST_BREAK;
class AST_GREENAI_REPORT_RULE;
class AST_AI_INFER_RULE;
class AST_MODEL_DECLARATION;
class AST_TENSOR_DECLARATION;
class AST_GREENAI_CONTRACT;
class AST_GREENAI_MEASUREMENT;
class AST_C3ECO_DECLARATION;
class AST_INFER_STATEMENT;
class AST_LOAD_TENSOR_STATEMENT;
class AST_CONTINUE;
class AST_RETURN_STATEMENT;
class AST_BOOL_LITERAL;
class AST_FLOAT_LITERAL;
class AST_FUNCTION_CALL_EXPRESSION;
class AST_MEMBER_CALL_EXPRESSION;
class AST_EXPRESSION_RULE;
class AST_BINARY_EXPRESSION_RULE;
class AST_UNARY_EXPRESSION_RULE;
class AST_VARIABLE_RULE;
class AST_SIMPLE_VARIABLE;
class AST_ARRAY_VARIABLE;
class AST_MEMBER_VARIABLE;
class AST_LITERAL;
class AST_STRING_LITERAL;

enum class ShortType { Int = 1, String = 2, Void = 3, Boolean = 4, Float = 5, Composite = 6 };

enum class CompositeTypeKind { Record = 1, Enum = 2, Option = 3, Result = 4, Slice = 5 };

struct AST_COMPOSITE_FIELD {
    string name;
    ShortType type = ShortType::Int;
};

struct AST_COMPOSITE_TYPE_DECLARATION {
    CompositeTypeKind kind = CompositeTypeKind::Record;
    string name;
    string mangled_name;
    vector<AST_COMPOSITE_FIELD> fields;
    vector<string> variants;
    ShortType payload_type = ShortType::Void;
    ShortType error_type = ShortType::Void;
};

struct AST_TYPED_SCALAR_DECLARATION {
    string name;
    ShortType type = ShortType::Int;
    string composite_type_name;
    string resolved_symbol;
    string resolved_composite_name;
};

struct AST_TYPED_ARRAY_DECLARATION {
    string name;
    int size = 0;
    ShortType type = ShortType::Int;
    string composite_type_name;
    string resolved_symbol;
};

// Preserve decimal magnitude for tensor literals without changing legacy Int32 conversion.
struct AST_INTEGER_TOKEN {
    int legacy;
    double tensor;
    bool exceeds_int32_max;
    bool overflows_int32;
    operator int() const { return legacy; }
};

union _NODE_
{
    int int_val;
    AST_INTEGER_TOKEN integer_token;
    std::vector<double> *tensor_values;
    double float_val;
    char * string_val;
    AST_PROGRAM * program;
    AST_DATA_DECLARATION_BLOCK * decl_block;
    AST_DATA_DECLARATION_RULE * decl_statement;
    AST_DATA_DECLARATION_VARIABLE * decl_variable;
    AST_DATA_DECLARATION_SIMPLE * decl_single_int;
    AST_DATA_DECLARATION_ARRAY * decl_int_array;
    AST_FUNCTION_LIST_RULE * functions;
    AST_FUNCTION_RULE * function;
    AST_LOGIC_BLOCK * code_block;
    AST_STATEMENT_RULE * statement;
    AST_FUNCTION_CALL_RULE * function_called;
    AST_ASSIGNMENT_RULE * assignment_statement;
    AST_STATEMENTS_BLOCK * block_statement;
    AST_IF_STATEMENT * if_statement;
    AST_IF_ELSE_STATEMENT * ifelse_statement;
    AST_FOR_LOOP_STATEMENT_RULE * for_statement;
    AST_BREAK * break_statement;
    AST_WHILE_LOOP_STATEMENT_RULE * while_statement;
    AST_GOTO_STATEMENT_RULE * goto_statement;
    AST_READ_RULE * read_statement;
    AST_PRINT_RULE * print_statement;
    AST_LABEL_RULE * label_statement;
    AST_GREENAI_REPORT_RULE * greenai_report;
    AST_AI_INFER_RULE * ai_infer;
    AST_MODEL_DECLARATION * model_decl;
    AST_TENSOR_DECLARATION * tensor_decl;
    AST_GREENAI_CONTRACT * greenai_contract;
    AST_GREENAI_MEASUREMENT * greenai_measure;
    AST_C3ECO_DECLARATION * c3eco_decl;
    AST_INFER_STATEMENT * infer_statement;
    AST_LOAD_TENSOR_STATEMENT *load_tensor_statement;
    AST_RETURN_STATEMENT * return_statement;
    AST_EXPRESSION_RULE * expression;
    AST_BINARY_EXPRESSION_RULE * binary_operator_expression;
    AST_UNARY_EXPRESSION_RULE * unary_operator_expression;
    AST_VARIABLE_RULE * variable;
    AST_SIMPLE_VARIABLE * variable_single_int;
    AST_ARRAY_VARIABLE * variable_array_int;
    AST_LITERAL * int_literal;
    AST_STRING_LITERAL * string_literal;
    AST_BOOL_LITERAL * bool_literal;
    AST_FLOAT_LITERAL * float_literal;
    vector<AST_EXPRESSION_RULE*> * expression_list;
    std::vector<std::string> *identifier_list;
    ShortType type;
};
typedef union _NODE_ YYSTYPE;
#define YYSTYPE_IS_DECLARED 1

class Visitor
{
public:
    virtual ~Visitor(){}
    virtual int visit(AST_PROGRAM *) = 0;
    virtual int visit(AST_DATA_DECLARATION_BLOCK *) = 0;
    virtual int visit(AST_FUNCTION_LIST_RULE*) = 0;
    virtual int visit(AST_LOGIC_BLOCK *) = 0;
    virtual int visit(AST_EXPRESSION_STATEMENT_RULE *) = 0;
    virtual int visit(AST_FUNCTION_RULE *) = 0;
    virtual int visit(AST_FUNCTION_CALL_RULE *) = 0;
    virtual int visit(AST_ASSIGNMENT_RULE *) = 0;
    virtual int visit(AST_STATEMENTS_BLOCK *) = 0;
    virtual int visit(AST_IF_STATEMENT *) = 0;
    virtual int visit(AST_BREAK *) = 0;
    virtual int visit(AST_IF_ELSE_STATEMENT *) = 0;
    virtual int visit(AST_FOR_LOOP_STATEMENT_RULE *) = 0;
    virtual int visit(AST_WHILE_LOOP_STATEMENT_RULE *) = 0;
    virtual int visit(AST_GOTO_STATEMENT_RULE *) = 0;
    virtual int visit(AST_READ_RULE *) = 0;
    virtual int visit(AST_PRINT_RULE *) = 0;
    virtual int visit(AST_LABEL_RULE *) = 0;
    virtual int visit(AST_GREENAI_REPORT_RULE *) = 0;
    virtual int visit(AST_AI_INFER_RULE *) = 0;
    virtual int visit(AST_MODEL_DECLARATION *) = 0;
    virtual int visit(AST_TENSOR_DECLARATION *) = 0;
    virtual int visit(AST_GREENAI_CONTRACT *) = 0;
    virtual int visit(AST_GREENAI_MEASUREMENT *) = 0;
    virtual int visit(AST_C3ECO_DECLARATION *) = 0;
    virtual int visit(AST_INFER_STATEMENT *) = 0;
    virtual int visit(AST_LOAD_TENSOR_STATEMENT *) = 0;
    virtual int visit(AST_CONTINUE *) = 0;
    virtual int visit(AST_RETURN_STATEMENT *) = 0;
    virtual int visit(AST_BINARY_EXPRESSION_RULE *) = 0;
    virtual int visit(AST_UNARY_EXPRESSION_RULE *) = 0;
    virtual int visit(AST_SIMPLE_VARIABLE *) = 0;
    virtual int visit(AST_ARRAY_VARIABLE *) = 0;
    virtual int visit(AST_MEMBER_VARIABLE *) = 0;
    virtual int visit(AST_LITERAL *) = 0;
    virtual int visit(AST_STRING_LITERAL *) = 0;
    virtual int visit(AST_BOOL_LITERAL *) = 0;
    virtual int visit(AST_FLOAT_LITERAL *) = 0;
    virtual int visit(AST_FUNCTION_CALL_EXPRESSION *) = 0;
    virtual int visit(AST_MEMBER_CALL_EXPRESSION *) = 0;
};

class AST_NODE
{
public:
    virtual int accept(Visitor &) = 0;
    virtual ~AST_NODE(){}
};

class AST_STATEMENT_RULE : public AST_NODE {};

class AST_PROGRAM : public AST_NODE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    char * program_name;
    AST_DATA_DECLARATION_BLOCK * decl_block;
    AST_LOGIC_BLOCK * code_block;
    AST_FUNCTION_LIST_RULE * functions;
public:
    void setProgramName(char *);
    AST_PROGRAM(AST_DATA_DECLARATION_BLOCK * decl_block, AST_FUNCTION_LIST_RULE * functions, AST_LOGIC_BLOCK * code_block);
    int accept(Visitor &);
};

class AST_DATA_DECLARATION_BLOCK : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    vector<string> single_ints;
    vector<pair<string, int> > array_ints;
    vector<AST_TYPED_SCALAR_DECLARATION> typed_scalars;
    vector<AST_TYPED_ARRAY_DECLARATION> typed_arrays;
    vector<AST_COMPOSITE_TYPE_DECLARATION> composite_types;

  public:
    void push_back(string name);
    void push_back(string name, int size);
    void push_back(AST_DATA_DECLARATION_BLOCK * decl_block);
    void push_back(const AST_COMPOSITE_TYPE_DECLARATION &composite_decl);
    void setType(ShortType type);
    void setCompositeType(const string &composite_name);
    int accept(Visitor &);
    virtual ~AST_DATA_DECLARATION_BLOCK(){}
};

class AST_FUNCTION_LIST_RULE: public AST_NODE{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    vector<AST_FUNCTION_RULE *> functions;
public:
    void push_back(AST_FUNCTION_RULE * function);
    int accept(Visitor &);
    virtual ~AST_FUNCTION_LIST_RULE(){}
};

class AST_FUNCTION_RULE{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    char * function_name;
    ShortType type;
    string return_composite_name;
    string resolved_symbol;
    string resolved_return_composite_name;
    AST_DATA_DECLARATION_BLOCK * parameters;
    AST_STATEMENTS_BLOCK * block_statement;
public:
    AST_FUNCTION_RULE(ShortType type,char * function_name,AST_DATA_DECLARATION_BLOCK * parameters, AST_STATEMENTS_BLOCK * block_statement);
    AST_FUNCTION_RULE(string return_composite_name, char *function_name,
                      AST_DATA_DECLARATION_BLOCK *parameters,
                      AST_STATEMENTS_BLOCK *block_statement);
    int accept(Visitor &);
};

class AST_LOGIC_BLOCK : public AST_NODE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_STATEMENTS_BLOCK * block_statement;
public:
    AST_LOGIC_BLOCK(AST_STATEMENTS_BLOCK * block_statement = NULL);
    int accept(Visitor &);
    virtual ~AST_LOGIC_BLOCK(){}
};

class AST_EXPRESSION_STATEMENT_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_EXPRESSION_RULE * expression;
public:
    AST_EXPRESSION_STATEMENT_RULE(AST_EXPRESSION_RULE * expression);
    int accept(Visitor &);
};

class AST_FUNCTION_CALL_RULE: public AST_STATEMENT_RULE{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    char * function_name;
    string resolved_symbol;
    AST_READ_RULE * parameters;
public:
    AST_FUNCTION_CALL_RULE(char * function_name, AST_READ_RULE * parameters);
    int accept(Visitor &);
};

class AST_BREAK: public AST_STATEMENT_RULE{ public: int accept(Visitor &); };
class AST_CONTINUE: public AST_STATEMENT_RULE{ public: int accept(Visitor &); };
class AST_RETURN_STATEMENT: public AST_STATEMENT_RULE{
private:
    friend class Interpreter; friend class IR_Generator; friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_EXPRESSION_RULE * expression;
public:
    AST_RETURN_STATEMENT(AST_EXPRESSION_RULE * expression=nullptr);
    int accept(Visitor &);
};

class AST_ASSIGNMENT_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_VARIABLE_RULE * variable;
    AST_EXPRESSION_RULE * expression;
public:
    AST_ASSIGNMENT_RULE(AST_VARIABLE_RULE * variable, AST_EXPRESSION_RULE * expression);
    int accept(Visitor &);
};

class AST_STATEMENTS_BLOCK : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    vector<AST_STATEMENT_RULE*> statements;
    bool lexical_scope = false;
public:
    void push_back(AST_STATEMENT_RULE * statement);
    void setLexicalScope(bool enabled) { lexical_scope = enabled; }
    int accept(Visitor &);
};

class AST_IF_STATEMENT : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_EXPRESSION_RULE * condition;
    AST_STATEMENTS_BLOCK * if_block;
public:
    AST_IF_STATEMENT(AST_EXPRESSION_RULE * condition, AST_STATEMENTS_BLOCK * if_block);
    int accept(Visitor &);
};

class AST_IF_ELSE_STATEMENT : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_EXPRESSION_RULE * condition;
    AST_STATEMENTS_BLOCK * if_block;
    AST_STATEMENTS_BLOCK * else_block;
public:
    AST_IF_ELSE_STATEMENT(AST_EXPRESSION_RULE * condition, AST_STATEMENTS_BLOCK * if_block, AST_STATEMENTS_BLOCK * else_block);
    int accept(Visitor &);
};

class AST_FOR_LOOP_STATEMENT_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_VARIABLE_RULE * variable;
    AST_EXPRESSION_RULE * from;
    AST_EXPRESSION_RULE * step;
    AST_EXPRESSION_RULE * to;
    AST_STATEMENTS_BLOCK * for_block;
public:
    AST_FOR_LOOP_STATEMENT_RULE(AST_VARIABLE_RULE * variable, AST_EXPRESSION_RULE * from, AST_EXPRESSION_RULE * step, AST_EXPRESSION_RULE * to, AST_STATEMENTS_BLOCK * for_block);
    AST_FOR_LOOP_STATEMENT_RULE(AST_VARIABLE_RULE * variable, AST_EXPRESSION_RULE * from, AST_EXPRESSION_RULE * to, AST_STATEMENTS_BLOCK * for_block);
    int accept(Visitor &);
};

class AST_WHILE_LOOP_STATEMENT_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_EXPRESSION_RULE * condition;
    AST_STATEMENTS_BLOCK * while_block;
public:
    AST_WHILE_LOOP_STATEMENT_RULE(AST_EXPRESSION_RULE * condition, AST_STATEMENTS_BLOCK * while_block);
    int accept(Visitor &);
};

class AST_GOTO_STATEMENT_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_EXPRESSION_RULE * condition;
    string label;
public:
    AST_GOTO_STATEMENT_RULE(AST_EXPRESSION_RULE * condition, string label);
    AST_GOTO_STATEMENT_RULE(string label);
    int accept(Visitor &);
};

class AST_READ_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    vector<AST_VARIABLE_RULE*> variables;
public:
    void push_back(AST_VARIABLE_RULE * variable);
    int accept(Visitor &);
};

struct AST_PRINTABLE_ITEM
{
    AST_STRING_LITERAL * string_literal;
    AST_BOOL_LITERAL * bool_literal;
    AST_FLOAT_LITERAL * float_literal;
    AST_EXPRESSION_RULE * expression;
};

class AST_PRINT_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    vector<AST_PRINTABLE_ITEM> printables;
public:
    void push_back(AST_STRING_LITERAL * string_literal);
    void push_back(AST_EXPRESSION_RULE * expression);
    int accept(Visitor &);
};

class AST_LABEL_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    string label;
public:
    AST_LABEL_RULE(string label);
    int accept(Visitor &);
};

struct QualityGuardrail { std::string metric; std::string op; double threshold; };
struct ModelDeclarationData {
    std::string name, format, path, task, precision, input_shape, output_shape;
    std::vector<std::string> input_shapes, output_shapes;
    std::vector<std::string> backend_preference;
    bool compact = false;
    bool source_tensor_values = false;
    bool has_quality_guardrail = false;
    QualityGuardrail quality_guardrail;
};
struct TensorDeclarationData {
    std::string name, element_type, shape_csv;
    bool dynamic = false, initialized = false, accessed = false;
    int rank = 0;
    long long total_elements = 0;
    std::vector<double> values;
    std::vector<AST_EXPRESSION_RULE *> dynamic_dims;
};
struct GreenAIContractData { std::string name, functional_unit, success_criteria, measurement_quality, data_quality, carbon_factor_scope, evidence_retention, claims_mode; std::vector<std::string> boundary; double carbon_factor=0, energy_budget_j=0, carbon_budget_gco2e=0; bool has_functional_unit=false, has_success_criteria=false, has_boundary=false, has_mq=false, has_dq=false, has_carbon_factor=false, has_quality_guardrail=false; QualityGuardrail quality_guardrail; };
struct GreenAIMeasurementData { std::string workload, backend; int inferences=0; double watts=0, seconds=0; };

enum class C3EcoDeclarationKind {
    CertificationProfile,
    Certification,
    FunctionalUnit,
    Workload,
    Boundary,
    MeasurementPlan,
    AILifecycle,
    RAGPipeline,
    TokenBudget,
    ModelRouting,
    Guardrails
};

const char *c3EcoDeclarationKindName(C3EcoDeclarationKind kind);

enum class C3EcoValueKind {
    String,
    Identifier,
    Integer,
    Decimal,
    Boolean
};

const char *c3EcoValueKindName(C3EcoValueKind kind);

struct C3EcoValueData {
    C3EcoValueKind kind = C3EcoValueKind::String;
    std::string text;
};

struct C3EcoFieldData {
    std::string name;
    std::vector<C3EcoValueData> values;
};

struct C3EcoDeclarationData {
    C3EcoDeclarationKind kind = C3EcoDeclarationKind::Certification;
    std::string name;
    std::vector<C3EcoFieldData> fields;
};

class AST_MODEL_DECLARATION : public AST_STATEMENT_RULE { private: friend class Interpreter; friend class IR_Generator; friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder; ModelDeclarationData data; public: AST_MODEL_DECLARATION(const ModelDeclarationData &data); int accept(Visitor &); };
class AST_TENSOR_DECLARATION : public AST_STATEMENT_RULE { private: friend class Interpreter; friend class IR_Generator; friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder; TensorDeclarationData data; public: AST_TENSOR_DECLARATION(const TensorDeclarationData &data); int accept(Visitor &); };
class AST_GREENAI_CONTRACT : public AST_STATEMENT_RULE { private: friend class Interpreter; friend class IR_Generator; friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder; GreenAIContractData data; public: AST_GREENAI_CONTRACT(const GreenAIContractData &data); int accept(Visitor &); };
class AST_GREENAI_MEASUREMENT : public AST_STATEMENT_RULE { private: friend class Interpreter; friend class IR_Generator; friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder; GreenAIMeasurementData data; public: AST_GREENAI_MEASUREMENT(const GreenAIMeasurementData &data); int accept(Visitor &); };
class AST_C3ECO_DECLARATION : public AST_STATEMENT_RULE { private: friend class Interpreter; friend class IR_Generator; friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder; C3EcoDeclarationData data; public: AST_C3ECO_DECLARATION(const C3EcoDeclarationData &data); int accept(Visitor &); };
class AST_INFER_STATEMENT : public AST_STATEMENT_RULE {
  private:
    friend class Interpreter;
    friend class IR_Generator;
    friend class AST_Printer;
    friend class SemanticAnalyzer;
    friend class EvidenceEmitter;
    friend class SemanticIRBuilder;
    std::string model_name, input_name, output_name;
    std::vector<std::string> input_names, output_names;
    const TensorDeclarationData *input_declaration = nullptr, *output_declaration = nullptr;
    std::vector<const TensorDeclarationData *> input_declarations, output_declarations;

  public:
    AST_INFER_STATEMENT(std::string m, std::string i, std::string o);
    AST_INFER_STATEMENT(std::string m, std::vector<std::string> inputs,
                        std::vector<std::string> outputs);
    int accept(Visitor &);
};
class AST_LOAD_TENSOR_STATEMENT : public AST_STATEMENT_RULE {
  private:
    friend class Interpreter;
    friend class IR_Generator;
    friend class AST_Printer;
    friend class SemanticAnalyzer;
    friend class EvidenceEmitter;
    friend class SemanticIRBuilder;
    std::string tensor_name;
    AST_EXPRESSION_RULE *path_expr = nullptr;
    AST_EXPRESSION_RULE *format_expr = nullptr;
    const TensorDeclarationData *tensor_declaration = nullptr;

  public:
    AST_LOAD_TENSOR_STATEMENT(std::string name, AST_EXPRESSION_RULE *path,
                              AST_EXPRESSION_RULE *format = nullptr);
    int accept(Visitor &);
};

class AST_GREENAI_REPORT_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    string workload_name;
    AST_EXPRESSION_RULE * inferences;
    AST_EXPRESSION_RULE * watts;
    AST_EXPRESSION_RULE * seconds;
public:
    AST_GREENAI_REPORT_RULE(string workload_name, AST_EXPRESSION_RULE * inferences, AST_EXPRESSION_RULE * watts, AST_EXPRESSION_RULE * seconds);
    int accept(Visitor &);
};

class AST_AI_INFER_RULE : public AST_STATEMENT_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    string model_path;
    string shape_csv;
    string input_csv;
public:
    AST_AI_INFER_RULE(string model_path, string shape_csv, string input_csv);
    int accept(Visitor &);
};

class AST_EXPRESSION_RULE : public AST_NODE {};

class AST_BINARY_EXPRESSION_RULE : public AST_EXPRESSION_RULE
{
public:
    static const int ERROR = 0;
    static const int PLUS = 1;
    static const int MINUS = 2;
    static const int MULTIPLY = 3;
    static const int DIVIDE = 4;
    static const int MODULO = 5;
    static const int LESS = 6;
    static const int GREATER = 7;
    static const int LESS_OR_EQUAL = 8;
    static const int GREATER_OR_EQUAL = 9;
    static const int EQUAL = 10;
    static const int NOT_EQUAL = 11;
    static const int OR = 12;
    static const int AND = 13;
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_EXPRESSION_RULE * left;
    AST_EXPRESSION_RULE * right;
    int op;
public:
    AST_BINARY_EXPRESSION_RULE(AST_EXPRESSION_RULE * left, AST_EXPRESSION_RULE * right, string op_);
    int accept(Visitor &);
};

class AST_UNARY_EXPRESSION_RULE : public AST_EXPRESSION_RULE
{
public:
    static const int ERROR = 0;
    static const int UMINUS = 1;
    static const int NOT = 2;
    static const int TO_INT = 3;
    static const int TO_FLOAT = 4;

  private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    AST_EXPRESSION_RULE * expression;
    int op;
public:
    AST_UNARY_EXPRESSION_RULE(AST_EXPRESSION_RULE * expression, string op);
    int accept(Visitor &);
};

class AST_VARIABLE_RULE : public AST_EXPRESSION_RULE
{
public:
    string type;
    string variable_name;
};

class AST_SIMPLE_VARIABLE : public AST_VARIABLE_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    string variable_name;
    string resolved_symbol;

  public:
    AST_SIMPLE_VARIABLE(string variable_name);
    int accept(Visitor &);
};

class AST_ARRAY_VARIABLE : public AST_VARIABLE_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    string qualifier;
    string array_name;
    string resolved_symbol;
    AST_EXPRESSION_RULE* index;
    vector<AST_EXPRESSION_RULE *> indices;
    bool tensor_element=false;
    string tensor_element_type;
    bool slice_element = false;
    ShortType slice_element_type = ShortType::Int;

  public:
    AST_ARRAY_VARIABLE(string array_name, AST_EXPRESSION_RULE * index);
    AST_ARRAY_VARIABLE(string array_name, vector<AST_EXPRESSION_RULE *> indices);
    AST_ARRAY_VARIABLE(string qualifier, string array_name, AST_EXPRESSION_RULE *index);
    int accept(Visitor &);
};

class AST_MEMBER_VARIABLE : public AST_VARIABLE_RULE {
  public:
    enum class ResolvedKind {
        Unresolved = 0,
        ModuleGlobal = 1,
        EnumVariant = 2,
        OptionNone = 3,
        FieldProject = 4
    };

  private:
    friend class Interpreter;
    friend class IR_Generator;
    friend class AST_Printer;
    friend class SemanticAnalyzer;
    friend class EvidenceEmitter;
    friend class SemanticIRBuilder;
    string base_name;
    string member_name;
    ResolvedKind resolved_kind = ResolvedKind::Unresolved;
    string resolved_symbol;
    string resolved_base_symbol;
    string resolved_composite_name;
    int field_index = -1;
    ShortType field_type = ShortType::Void;

  public:
    AST_MEMBER_VARIABLE(string base_name, string member_name);
    int accept(Visitor &);
};

class AST_LITERAL : public AST_EXPRESSION_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    int int_literal;
public:
    AST_LITERAL(int int_literal);
    int accept(Visitor &);
};

class AST_BOOL_LITERAL : public AST_EXPRESSION_RULE { private: friend class Interpreter; friend class IR_Generator; friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder; bool value; public: AST_BOOL_LITERAL(bool value); int accept(Visitor &); };
class AST_FLOAT_LITERAL : public AST_EXPRESSION_RULE { private: friend class Interpreter; friend class IR_Generator; friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder; double value; public: AST_FLOAT_LITERAL(double value); int accept(Visitor &); };
class AST_FUNCTION_CALL_EXPRESSION : public AST_EXPRESSION_RULE {
  public:
    enum class ResolvedKind { FunctionCall = 0, RecordConstruct = 1, SliceConstruct = 2 };

  private:
    friend class Interpreter;
    friend class IR_Generator;
    friend class AST_Printer;
    friend class SemanticAnalyzer;
    friend class EvidenceEmitter;
    friend class SemanticIRBuilder;
    std::string function_name;
    std::vector<AST_EXPRESSION_RULE *> arguments;
    ResolvedKind resolved_kind = ResolvedKind::FunctionCall;
    std::string resolved_symbol;
    std::string resolved_composite_name;
    std::string slice_owner_symbol;

  public:
    AST_FUNCTION_CALL_EXPRESSION(std::string name, std::vector<AST_EXPRESSION_RULE *> args);
    int accept(Visitor &);
};

class AST_MEMBER_CALL_EXPRESSION : public AST_EXPRESSION_RULE {
  public:
    enum class ResolvedKind {
        Unresolved = 0,
        ModuleCall = 1,
        OptionSome = 2,
        ResultOk = 3,
        ResultError = 4,
        SliceView = 5
    };

  private:
    friend class Interpreter;
    friend class IR_Generator;
    friend class AST_Printer;
    friend class SemanticAnalyzer;
    friend class EvidenceEmitter;
    friend class SemanticIRBuilder;
    std::string qualifier;
    std::string member_name;
    std::vector<AST_EXPRESSION_RULE *> arguments;
    ResolvedKind resolved_kind = ResolvedKind::Unresolved;
    std::string resolved_symbol;
    std::string resolved_composite_name;
    std::string slice_owner_symbol;

  public:
    AST_MEMBER_CALL_EXPRESSION(std::string qualifier, std::string member_name,
                               std::vector<AST_EXPRESSION_RULE *> args);
    int accept(Visitor &);
};

class AST_STRING_LITERAL : public AST_EXPRESSION_RULE
{
private:
    friend class Interpreter; friend class IR_Generator;
    friend class AST_Printer; friend class SemanticAnalyzer; friend class EvidenceEmitter; friend class SemanticIRBuilder;
    string string_literal;
public:
    AST_STRING_LITERAL(string string_literal);
    int accept(Visitor &);
};

#endif
