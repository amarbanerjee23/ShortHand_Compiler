#include <vector>
#include <string>
#include <iostream>
#include "AST.h"
using namespace std;

void SymbolTableInsert(AST_DATA_DECLARATION_VARIABLE * var)
{
    (void)var;
}

AST_PROGRAM::AST_PROGRAM(AST_DATA_DECLARATION_BLOCK * decl_block, AST_FUNCTION_LIST_RULE * functions, AST_LOGIC_BLOCK * code_block)
{
    this->decl_block = decl_block;
    this->code_block = code_block;
    this->functions = functions;
}
int AST_PROGRAM::accept(Visitor & v) { return v.visit(this); }
void AST_PROGRAM::setProgramName(char * progName){ this->program_name = progName; }

void AST_DATA_DECLARATION_BLOCK::push_back(string name)
{
    single_ints.push_back(name);
    AST_TYPED_SCALAR_DECLARATION typed;
    typed.name = name;
    typed_scalars.push_back(typed);
}
void AST_DATA_DECLARATION_BLOCK::push_back(string name, int size)
{
    array_ints.push_back(make_pair(name, size));
    AST_TYPED_ARRAY_DECLARATION typed;
    typed.name = name;
    typed.size = size;
    typed_arrays.push_back(typed);
}
void AST_DATA_DECLARATION_BLOCK::push_back(AST_DATA_DECLARATION_BLOCK * decl_block)
{
    if (decl_block == nullptr) return;
    single_ints.insert(single_ints.end(), decl_block->single_ints.begin(), decl_block->single_ints.end());
    array_ints.insert(array_ints.end(), decl_block->array_ints.begin(), decl_block->array_ints.end());
    typed_scalars.insert(typed_scalars.end(), decl_block->typed_scalars.begin(), decl_block->typed_scalars.end());
    typed_arrays.insert(typed_arrays.end(), decl_block->typed_arrays.begin(), decl_block->typed_arrays.end());
    composite_types.insert(composite_types.end(), decl_block->composite_types.begin(),
                           decl_block->composite_types.end());
}
void AST_DATA_DECLARATION_BLOCK::push_back(const AST_COMPOSITE_TYPE_DECLARATION &composite_decl) {
    composite_types.push_back(composite_decl);
}
void AST_DATA_DECLARATION_BLOCK::setType(ShortType type)
{
    for (auto &entry : typed_scalars) entry.type = type;
    for (auto &entry : typed_arrays) entry.type = type;
}
void AST_DATA_DECLARATION_BLOCK::setCompositeType(const string &composite_name) {
    for (auto &entry : typed_scalars) {
        entry.type = ShortType::Composite;
        entry.composite_type_name = composite_name;
    }
    for (auto &entry : typed_arrays) {
        entry.type = ShortType::Composite;
        entry.composite_type_name = composite_name;
    }
}
int AST_DATA_DECLARATION_BLOCK::accept(Visitor & v) { return v.visit(this); }

void AST_FUNCTION_LIST_RULE::push_back(AST_FUNCTION_RULE * function) { functions.push_back(function); }
int AST_FUNCTION_LIST_RULE::accept(Visitor & v) { return v.visit(this); }

AST_FUNCTION_RULE::AST_FUNCTION_RULE(ShortType type,char * functionName, AST_DATA_DECLARATION_BLOCK * parameters, AST_STATEMENTS_BLOCK * block_statement)
{
    this->type = type;
    this->function_name = functionName;
    this->block_statement = block_statement;
    this->parameters = parameters;
}
AST_FUNCTION_RULE::AST_FUNCTION_RULE(string return_composite_name, char *functionName,
                                     AST_DATA_DECLARATION_BLOCK *parameters,
                                     AST_STATEMENTS_BLOCK *block_statement) {
    this->type = ShortType::Composite;
    this->return_composite_name = return_composite_name;
    this->function_name = functionName;
    this->block_statement = block_statement;
    this->parameters = parameters;
}
int AST_FUNCTION_RULE::accept(Visitor & v) { return v.visit(this); }

AST_LOGIC_BLOCK::AST_LOGIC_BLOCK(AST_STATEMENTS_BLOCK * block_statement) { this->block_statement = block_statement; }
int AST_LOGIC_BLOCK::accept(Visitor & v) { return v.visit(this); }

AST_EXPRESSION_STATEMENT_RULE::AST_EXPRESSION_STATEMENT_RULE(AST_EXPRESSION_RULE * expression) { this->expression = expression; }
int AST_EXPRESSION_STATEMENT_RULE::accept(Visitor & v) { return v.visit(this); }

AST_FUNCTION_CALL_RULE::AST_FUNCTION_CALL_RULE(char * functionName, AST_READ_RULE * param)
{
    this->function_name = functionName;
    this->parameters = param;
}
int AST_FUNCTION_CALL_RULE::accept(Visitor & v) { return v.visit(this); }

AST_ASSIGNMENT_RULE::AST_ASSIGNMENT_RULE(AST_VARIABLE_RULE * variable, AST_EXPRESSION_RULE * expression)
{
    this->variable = variable;
    this->expression = expression;
}
int AST_ASSIGNMENT_RULE::accept(Visitor & v) { return v.visit(this); }

void AST_STATEMENTS_BLOCK::push_back(AST_STATEMENT_RULE * statement) { statements.push_back(statement); }
int AST_STATEMENTS_BLOCK::accept(Visitor & v) { return v.visit(this); }

AST_IF_STATEMENT::AST_IF_STATEMENT(AST_EXPRESSION_RULE * condition, AST_STATEMENTS_BLOCK * if_block)
{
    this->condition = condition;
    this->if_block = if_block;
}
int AST_IF_STATEMENT::accept(Visitor & v) { return v.visit(this); }

AST_IF_ELSE_STATEMENT::AST_IF_ELSE_STATEMENT(AST_EXPRESSION_RULE * condition, AST_STATEMENTS_BLOCK * if_block, AST_STATEMENTS_BLOCK * else_block)
{
    this->condition = condition;
    this->if_block = if_block;
    this->else_block = else_block;
}
int AST_IF_ELSE_STATEMENT::accept(Visitor & v) { return v.visit(this); }

AST_FOR_LOOP_STATEMENT_RULE::AST_FOR_LOOP_STATEMENT_RULE(AST_VARIABLE_RULE * variable, AST_EXPRESSION_RULE * from, AST_EXPRESSION_RULE * step, AST_EXPRESSION_RULE * to, AST_STATEMENTS_BLOCK * for_block)
{
    this->variable = variable;
    this->from = from;
    this->step = step;
    this->to = to;
    this->for_block = for_block;
}
AST_FOR_LOOP_STATEMENT_RULE::AST_FOR_LOOP_STATEMENT_RULE(AST_VARIABLE_RULE * variable, AST_EXPRESSION_RULE * from, AST_EXPRESSION_RULE * to, AST_STATEMENTS_BLOCK * for_block)
{
    static AST_LITERAL implicit_step_one(1);
    this->variable = variable;
    this->from = from;
    this->step = &implicit_step_one;
    this->to = to;
    this->for_block = for_block;
}
int AST_FOR_LOOP_STATEMENT_RULE::accept(Visitor & v) { return v.visit(this); }
int AST_BREAK::accept(Visitor & v) { return v.visit(this); }

AST_WHILE_LOOP_STATEMENT_RULE::AST_WHILE_LOOP_STATEMENT_RULE(AST_EXPRESSION_RULE * condition, AST_STATEMENTS_BLOCK * while_block)
{
    this->condition = condition;
    this->while_block = while_block;
}
int AST_WHILE_LOOP_STATEMENT_RULE::accept(Visitor & v) { return v.visit(this); }

AST_GOTO_STATEMENT_RULE::AST_GOTO_STATEMENT_RULE(AST_EXPRESSION_RULE * condition, string label)
{
    this->condition = condition;
    this->label = label;
}
AST_GOTO_STATEMENT_RULE::AST_GOTO_STATEMENT_RULE(string label)
{
    this->condition = NULL;
    this->label = label;
}
int AST_GOTO_STATEMENT_RULE::accept(Visitor & v) { return v.visit(this); }

void AST_READ_RULE::push_back(AST_VARIABLE_RULE * variable) { variables.push_back(variable); }
int AST_READ_RULE::accept(Visitor & v) { return v.visit(this); }

void AST_PRINT_RULE::push_back(AST_STRING_LITERAL * string_literal)
{
    AST_PRINTABLE_ITEM x{};
    x.string_literal = string_literal;
    x.expression = NULL;
    printables.push_back(x);
}
void AST_PRINT_RULE::push_back(AST_EXPRESSION_RULE * expression)
{
    AST_PRINTABLE_ITEM x{};
    x.string_literal = NULL;
    x.expression = expression;
    printables.push_back(x);
}
int AST_PRINT_RULE::accept(Visitor & v) { return v.visit(this); }

AST_LABEL_RULE::AST_LABEL_RULE(string label) { this->label = label; }
int AST_LABEL_RULE::accept(Visitor & v) { return v.visit(this); }

AST_GREENAI_REPORT_RULE::AST_GREENAI_REPORT_RULE(string workload_name, AST_EXPRESSION_RULE * inferences, AST_EXPRESSION_RULE * watts, AST_EXPRESSION_RULE * seconds)
{
    this->workload_name = workload_name;
    this->inferences = inferences;
    this->watts = watts;
    this->seconds = seconds;
}
int AST_GREENAI_REPORT_RULE::accept(Visitor & v) { return v.visit(this); }

AST_AI_INFER_RULE::AST_AI_INFER_RULE(string model_path, string shape_csv, string input_csv)
{
    this->model_path = model_path;
    this->shape_csv = shape_csv;
    this->input_csv = input_csv;
}
int AST_AI_INFER_RULE::accept(Visitor & v) { return v.visit(this); }

AST_LOAD_TENSOR_STATEMENT::AST_LOAD_TENSOR_STATEMENT(std::string name, AST_EXPRESSION_RULE *path,
                                                     AST_EXPRESSION_RULE *format)
    : tensor_name(std::move(name)), path_expr(path), format_expr(format) {}
int AST_LOAD_TENSOR_STATEMENT::accept(Visitor &v) { return v.visit(this); }

AST_BINARY_EXPRESSION_RULE::AST_BINARY_EXPRESSION_RULE(AST_EXPRESSION_RULE * left, AST_EXPRESSION_RULE * right, string op)
{
    this->left = left;
    this->right = right;
    if (op == "+") this->op = PLUS;
    else if(op == "-") this->op = MINUS;
    else if(op == "/") this->op = DIVIDE;
    else if(op == "*") this->op = MULTIPLY;
    else if(op == "%") this->op = MODULO;
    else if(op == "<") this->op = LESS;
    else if(op == ">") this->op = GREATER;
    else if(op == ">=") this->op = GREATER_OR_EQUAL;
    else if(op == "<=") this->op = LESS_OR_EQUAL;
    else if(op == "==") this->op = EQUAL;
    else if(op == "!=") this->op = NOT_EQUAL;
    else if(op == "||") this->op = OR;
    else if(op == "&&") this->op = AND;
    else this->op = ERROR;
}
int AST_BINARY_EXPRESSION_RULE::accept(Visitor & v) { return v.visit(this); }

AST_UNARY_EXPRESSION_RULE::AST_UNARY_EXPRESSION_RULE(AST_EXPRESSION_RULE * expression, string op)
{
    this->expression = expression;
    if(op == "-") this->op = UMINUS;
    else if (op == "!")
        this->op = NOT;
    else if (op == "int")
        this->op = TO_INT;
    else if (op == "float")
        this->op = TO_FLOAT;
    else this->op = ERROR;
}
int AST_UNARY_EXPRESSION_RULE::accept(Visitor & v) { return v.visit(this); }

AST_SIMPLE_VARIABLE::AST_SIMPLE_VARIABLE(string variable_name)
{
    this->type = "single";
    this->variable_name = variable_name;
}
int AST_SIMPLE_VARIABLE::accept(Visitor & v) { return v.visit(this); }

AST_ARRAY_VARIABLE::AST_ARRAY_VARIABLE(string array_name, AST_EXPRESSION_RULE * index)
{
    this->type = "array";
    this->array_name = array_name;
    this->index = index;
    if (index != nullptr)
        this->indices.push_back(index);
}
AST_ARRAY_VARIABLE::AST_ARRAY_VARIABLE(string array_name, vector<AST_EXPRESSION_RULE *> indices) {
    this->type = "array";
    this->array_name = array_name;
    this->indices = std::move(indices);
    this->index = this->indices.empty() ? nullptr : this->indices[0];
}
AST_ARRAY_VARIABLE::AST_ARRAY_VARIABLE(string qualifier, string array_name,
                                       AST_EXPRESSION_RULE *index) {
    this->type = "array";
    this->qualifier = qualifier;
    this->array_name = array_name;
    this->index = index;
}
int AST_ARRAY_VARIABLE::accept(Visitor & v) { return v.visit(this); }

AST_MEMBER_VARIABLE::AST_MEMBER_VARIABLE(string base_name, string member_name) {
    this->type = "member";
    this->base_name = base_name;
    this->member_name = member_name;
}
int AST_MEMBER_VARIABLE::accept(Visitor &v) { return v.visit(this); }

AST_LITERAL::AST_LITERAL(int int_literal) { this->int_literal = int_literal; }
int AST_LITERAL::accept(Visitor & v) { return v.visit(this); }

AST_STRING_LITERAL::AST_STRING_LITERAL(string string_literal) { this->string_literal = string_literal; }
int AST_STRING_LITERAL::accept(Visitor & v) { return v.visit(this); }

int AST_CONTINUE::accept(Visitor & v){ return v.visit(this); }
AST_RETURN_STATEMENT::AST_RETURN_STATEMENT(AST_EXPRESSION_RULE * expression){ this->expression = expression; }
int AST_RETURN_STATEMENT::accept(Visitor & v){ return v.visit(this); }
AST_MODEL_DECLARATION::AST_MODEL_DECLARATION(const ModelDeclarationData &data){ this->data = data; }
int AST_MODEL_DECLARATION::accept(Visitor & v){ return v.visit(this); }
AST_TENSOR_DECLARATION::AST_TENSOR_DECLARATION(const TensorDeclarationData &data){ this->data = data; }
int AST_TENSOR_DECLARATION::accept(Visitor & v){ return v.visit(this); }
AST_GREENAI_CONTRACT::AST_GREENAI_CONTRACT(const GreenAIContractData &data){ this->data = data; }
int AST_GREENAI_CONTRACT::accept(Visitor & v){ return v.visit(this); }
AST_GREENAI_MEASUREMENT::AST_GREENAI_MEASUREMENT(const GreenAIMeasurementData &data){ this->data = data; }
int AST_GREENAI_MEASUREMENT::accept(Visitor & v){ return v.visit(this); }
const char *c3EcoDeclarationKindName(C3EcoDeclarationKind kind) {
    switch (kind) {
        case C3EcoDeclarationKind::CertificationProfile: return "certification_profile";
        case C3EcoDeclarationKind::Certification: return "certification";
        case C3EcoDeclarationKind::FunctionalUnit: return "functional_unit";
        case C3EcoDeclarationKind::Workload: return "workload";
        case C3EcoDeclarationKind::Boundary: return "boundary";
        case C3EcoDeclarationKind::MeasurementPlan: return "measurement_plan";
        case C3EcoDeclarationKind::AILifecycle: return "ai_lifecycle";
        case C3EcoDeclarationKind::RAGPipeline: return "rag_pipeline";
        case C3EcoDeclarationKind::TokenBudget: return "token_budget";
        case C3EcoDeclarationKind::ModelRouting: return "model_routing";
        case C3EcoDeclarationKind::Guardrails: return "guardrails";
    }
    return "unknown";
}
const char *c3EcoValueKindName(C3EcoValueKind kind) {
    switch (kind) {
        case C3EcoValueKind::String: return "string";
        case C3EcoValueKind::Identifier: return "identifier";
        case C3EcoValueKind::Integer: return "integer";
        case C3EcoValueKind::Decimal: return "decimal";
        case C3EcoValueKind::Boolean: return "boolean";
    }
    return "unknown";
}
AST_C3ECO_DECLARATION::AST_C3ECO_DECLARATION(const C3EcoDeclarationData &data){ this->data = data; }
int AST_C3ECO_DECLARATION::accept(Visitor & v){ return v.visit(this); }
AST_INFER_STATEMENT::AST_INFER_STATEMENT(string m, string i, string o) {
    model_name = m;
    input_name = i;
    output_name = o;
    input_names = {i};
    output_names = {o};
}
AST_INFER_STATEMENT::AST_INFER_STATEMENT(string m, vector<string> inputs, vector<string> outputs) {
    model_name = std::move(m);
    input_names = std::move(inputs);
    output_names = std::move(outputs);
    input_name = input_names.empty() ? string() : input_names.front();
    output_name = output_names.empty() ? string() : output_names.front();
}
int AST_INFER_STATEMENT::accept(Visitor & v){ return v.visit(this); }
AST_BOOL_LITERAL::AST_BOOL_LITERAL(bool value){ this->value = value; }
int AST_BOOL_LITERAL::accept(Visitor & v){ return v.visit(this); }
AST_FLOAT_LITERAL::AST_FLOAT_LITERAL(double value){ this->value = value; }
int AST_FLOAT_LITERAL::accept(Visitor & v){ return v.visit(this); }
AST_FUNCTION_CALL_EXPRESSION::AST_FUNCTION_CALL_EXPRESSION(string name, vector<AST_EXPRESSION_RULE*> args){ function_name=name; arguments=args; }
int AST_FUNCTION_CALL_EXPRESSION::accept(Visitor & v){ return v.visit(this); }
AST_MEMBER_CALL_EXPRESSION::AST_MEMBER_CALL_EXPRESSION(string qualifier, string member_name,
                                                       vector<AST_EXPRESSION_RULE *> args) {
    this->qualifier = qualifier;
    this->member_name = member_name;
    this->arguments = args;
}
int AST_MEMBER_CALL_EXPRESSION::accept(Visitor &v) { return v.visit(this); }
