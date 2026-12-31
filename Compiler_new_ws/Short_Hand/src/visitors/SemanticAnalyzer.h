#ifndef SHORTHAND_SEMANTIC_ANALYZER_H
#define SHORTHAND_SEMANTIC_ANALYZER_H

#include "../ast/AST.h"
#include "../type_system/ProductionTypeSystem.h"
#include "Diagnostics.h"

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

class SemanticAnalyzer : public Visitor {
public:
    struct FunctionSignature {
        ShortType return_type = ShortType::Void;
        std::string return_composite_name;
        std::vector<ShortType> parameter_types;
        std::vector<std::string> parameter_composite_names;
        std::string resolved_symbol;
    };

    struct GlobalSymbol {
        ShortType type = ShortType::Void;
        std::string composite_name;
        bool is_array = false;
        int array_size = 0;
        std::string resolved_symbol;
    };

    struct ModuleExports {
        std::string module_name;
        std::map<std::string, FunctionSignature> functions;
        std::map<std::string, GlobalSymbol> globals;
        std::map<std::string, AST_COMPOSITE_TYPE_DECLARATION> composites;
    };

    Diagnostics diagnostics;

    static std::set<std::string> functionNames(AST_PROGRAM *program);
    static std::map<std::string, std::size_t> functionArities(AST_PROGRAM *program);
    static std::map<std::string, FunctionSignature> functionSignatures(AST_PROGRAM *program);
    static std::set<std::string> globalNames(AST_PROGRAM *program);
    static ModuleExports collectModuleExports(AST_PROGRAM *program,
                                              const std::string &module_name,
                                              bool mangle_symbols);
    void setImportedFunctions(const std::map<std::string, std::size_t> &arities,
                              bool allow_external_calls);
    void setImportedFunctions(const std::map<std::string, FunctionSignature> &signatures,
                              bool allow_external_calls);
    void setModuleContext(const std::string &current_module_name,
                          bool mangle_module_symbols,
                          const std::map<std::string, std::string> &alias_to_module,
                          const std::vector<std::string> &unaliased_import_modules,
                          const std::map<std::string, ModuleExports> &all_module_exports,
                          bool allow_external_calls);

    int visit(AST_PROGRAM*) override;
    int visit(AST_DATA_DECLARATION_BLOCK*) override;
    int visit(AST_FUNCTION_LIST_RULE*) override;
    int visit(AST_LOGIC_BLOCK*) override;
    int visit(AST_EXPRESSION_STATEMENT_RULE*) override;
    int visit(AST_FUNCTION_RULE*) override;
    int visit(AST_FUNCTION_CALL_RULE*) override;
    int visit(AST_ASSIGNMENT_RULE*) override;
    int visit(AST_STATEMENTS_BLOCK*) override;
    int visit(AST_IF_STATEMENT*) override;
    int visit(AST_BREAK*) override;
    int visit(AST_IF_ELSE_STATEMENT*) override;
    int visit(AST_FOR_LOOP_STATEMENT_RULE*) override;
    int visit(AST_WHILE_LOOP_STATEMENT_RULE*) override;
    int visit(AST_GOTO_STATEMENT_RULE*) override;
    int visit(AST_READ_RULE*) override;
    int visit(AST_PRINT_RULE*) override;
    int visit(AST_LABEL_RULE*) override;
    int visit(AST_GREENAI_REPORT_RULE*) override;
    int visit(AST_AI_INFER_RULE*) override;
    int visit(AST_MODEL_DECLARATION*) override;
    int visit(AST_TENSOR_DECLARATION*) override;
    int visit(AST_GREENAI_CONTRACT*) override;
    int visit(AST_GREENAI_MEASUREMENT*) override;
    int visit(AST_C3ECO_DECLARATION*) override;
    int visit(AST_INFER_STATEMENT*) override;
    int visit(AST_LOAD_TENSOR_STATEMENT *) override;
    int visit(AST_CONTINUE*) override;
    int visit(AST_RETURN_STATEMENT*) override;
    int visit(AST_BINARY_EXPRESSION_RULE*) override;
    int visit(AST_UNARY_EXPRESSION_RULE*) override;
    int visit(AST_SIMPLE_VARIABLE*) override;
    int visit(AST_ARRAY_VARIABLE*) override;
    int visit(AST_MEMBER_VARIABLE*) override;
    int visit(AST_LITERAL*) override;
    int visit(AST_STRING_LITERAL*) override;
    int visit(AST_BOOL_LITERAL*) override;
    int visit(AST_FLOAT_LITERAL*) override;
    int visit(AST_FUNCTION_CALL_EXPRESSION*) override;
    int visit(AST_MEMBER_CALL_EXPRESSION*) override;

private:
    struct ResolvedType {
        ShortType kind = ShortType::Void;
        std::string composite_name;
        bool is_array = false;
        bool operator==(const ResolvedType &other) const {
            return kind == other.kind && composite_name == other.composite_name && is_array == other.is_array;
        }
        bool operator!=(const ResolvedType &other) const { return !(*this == other); }
    };

    struct VariableInfo {
        ShortType type = ShortType::Void;
        std::string composite_name;
        bool is_array = false;
        std::string resolved_symbol;
    };

    std::map<std::string, ModelDeclarationData> models;
    std::map<std::string, TensorDeclarationData> tensors;
    std::map<std::string, AST_TENSOR_DECLARATION *> tensor_nodes;
    std::map<std::string, AST_MODEL_DECLARATION *> model_nodes;
    std::vector<AST_INFER_STATEMENT *> tensor_inferences;
    std::map<std::string, GreenAIContractData> contracts;
    std::set<std::string> c3eco_declarations;
    std::vector<AST_C3ECO_DECLARATION *> c3eco_profile_nodes;
    std::set<std::string> functions;
    std::map<std::string, std::size_t> function_arity;
    std::set<std::string> imported_functions;
    std::set<std::string> globals;
    std::map<std::string, GlobalSymbol> global_symbols;
    std::map<std::string, ShortType> global_types;
    std::map<std::string, ShortType> global_array_types;
    std::map<std::string, AST_COMPOSITE_TYPE_DECLARATION> composite_types;
    std::map<std::string, AST_COMPOSITE_TYPE_DECLARATION> composite_types_by_canonical;
    std::vector<std::map<std::string, VariableInfo>> local_scopes;
    std::vector<std::set<std::string>> block_label_scopes;
    std::map<std::string, FunctionSignature> function_signatures;
    std::map<std::string, ShortType> function_return_types;
    std::map<std::string, std::vector<ShortType>> function_parameter_types;
    std::vector<ResolvedType> return_types;
    std::string current_module_name;
    bool mangle_module_symbols = false;
    std::map<std::string, std::string> alias_to_module;
    std::map<std::string, ModuleExports> module_exports;
    bool allow_external_function_calls = true;
    int loopDepth = 0;

    std::string mangleLocalSymbol(const std::string &name) const;
    bool isDeclared(const std::string &name) const;
    static bool isExecutableScalarType(ShortType type);
    bool lookupVariable(const std::string &name, VariableInfo &info, bool &is_local) const;
    bool lookupType(const std::string &name, ShortType &type, bool &is_array) const;
    const AST_COMPOSITE_TYPE_DECLARATION *lookupComposite(const std::string &name) const;
    std::string resolveCompositeName(const std::string &name) const;
    std::string describeType(const ResolvedType &type) const;
    ResolvedType expressionResolvedType(AST_EXPRESSION_RULE *expression);
    ShortType expressionType(AST_EXPRESSION_RULE *expression);
    bool requireConditionType(const void *node, AST_EXPRESSION_RULE *expression);
    bool definitelyReturns(AST_STATEMENT_RULE *statement) const;
    void declareInCurrentScope(AST_DATA_DECLARATION_BLOCK *block);
    void validateCompositeDeclaration(const void *node, const AST_COMPOSITE_TYPE_DECLARATION &decl);
    void validateCall(const void *node, const std::string &name, std::size_t arity);
    void validateSignatureCall(const void *node,
                               const std::string &display_name,
                               const FunctionSignature &signature,
                               const std::vector<AST_EXPRESSION_RULE *> &arguments,
                               bool is_imported);
    void validateCallTypes(const void *node,
                           const std::string &name,
                           const std::vector<AST_EXPRESSION_RULE *> &arguments);
    void validateC3EcoProfiles();
    void validateC3EcoTypedDeclaration(AST_C3ECO_DECLARATION *node);
};

#endif
