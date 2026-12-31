#ifndef _codePrintVisitor_H
#define _codePrintVisitor_H

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/IRPrintingPasses.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Bitcode/BitcodeWriter.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Config/llvm-config.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <typeinfo>
#include <vector>

namespace llvm {
class TargetMachine;
class MDNode;
class Instruction;
class BranchInst;
} // namespace llvm

#include "../ai_runtime/AI_Types.h"
#include "../ast/AST.h"

class IR_Generator;

llvm::Value *ShowError(const char *str);

class IR_Generator : public Visitor
{
private:
    struct LocalTypeInfo {
        ShortType type = ShortType::Void;
        std::string composite_name;
        bool is_array = false;
    };

    std::string module_name;
    llvm::Value * ret;
    llvm::Function * main_function;
    int load_variable;
    bool load_tensor = false;
    bool load_is_array = false;
    shorthand::ai::ElementType load_tensor_element_type = shorthand::ai::ElementType::Float32;
    std::map<std::string, shorthand::ai::ElementType> tensor_element_types;
    int is_condition;
    int is_expression;
    std::string str_;

    struct TensorIRInfo {
        std::string element_type;
        int rank = 0;
        bool dynamic = false;
        std::vector<std::int64_t> static_dims;
        std::int64_t static_total = 0;
        llvm::GlobalVariable *data_ptr_global = nullptr;
        llvm::GlobalVariable *dims_global = nullptr;
        llvm::GlobalVariable *total_elems_global = nullptr;
        llvm::GlobalVariable *ready_global = nullptr;
    };
    std::map<std::string, TensorIRInfo> tensor_ir_info;
    std::map<std::string, ModelDeclarationData> model_ir_info;
    std::vector<std::map<std::string, llvm::BasicBlock*>> goto_label_scopes;
    std::vector<llvm::BasicBlock*> break_targets;
    std::vector<llvm::BasicBlock*> continue_targets;
    std::map<std::string, ShortType> global_scalar_types;
    std::map<std::string, std::string> global_scalar_composites;
    std::map<std::string, ShortType> global_array_types;
    std::map<std::string, AST_COMPOSITE_TYPE_DECLARATION> composite_types;
    std::map<std::string, llvm::StructType *> composite_llvm_types;
    std::vector<std::map<std::string, LocalTypeInfo>> local_type_scopes;
    std::map<std::string, ShortType> function_return_types;
    std::map<std::string, std::vector<ShortType>> function_parameter_types;
    ShortType active_function_return_type;
    ShortType ret_type;
    ShortType load_type;
    std::string load_composite_name;
    bool emitting_global_declarations = false;

    struct StaticIntInterval {
        bool known = false;
        std::int64_t lo = 0;
        std::int64_t hi = 0;
    };
    std::map<std::string, StaticIntInterval> static_int_intervals;
    std::set<const AST_ARRAY_VARIABLE *> loop_versioned_safe_arrays;
    std::map<std::string, std::vector<double>> immutable_float_arrays;
    std::set<std::string> library_poisoned_arrays;
    std::map<std::string, std::int64_t> tensor_element_counts;
    std::set<std::string> heap_tensors;

    llvm::Value *emitTensorDataPointer(const std::string &name);

    void emitRuntimeFailureIf(llvm::Value *condition,
                              const std::string &code,
                              const std::string &message);
    ShortType variableType(const std::string &name, bool array) const;
    std::string variableCompositeName(const std::string &name) const;
    llvm::StructType *compositeType(const std::string &canonical_name);
    llvm::Type *parseValueType(ShortType type, const std::string &composite_name);
    llvm::Constant *zeroValue(ShortType type);
    llvm::Constant *zeroValue(ShortType type, const std::string &composite_name);
    llvm::Value *emitSliceConstruct(const std::string &composite_name,
                                    const std::string &owner_symbol,
                                    AST_EXPRESSION_RULE *offset_expr,
                                    AST_EXPRESSION_RULE *length_expr);
    void emitDirectFunctionCall(const std::string &callee_symbol,
                                const std::vector<AST_EXPRESSION_RULE *> &arguments);
    llvm::Value *safeStringPointer(llvm::Value *value);
    StaticIntInterval evaluateStaticIntInterval(AST_EXPRESSION_RULE *expr) const;
    void invalidateGlobalIntIntervals();
    StaticIntInterval evaluateStaticIntIntervalWith(
        AST_EXPRESSION_RULE *expr,
        const std::map<std::string, StaticIntInterval> &intervals) const;
    bool expressionArraysStaticallyInBounds(
        AST_EXPRESSION_RULE *expr,
        const std::map<std::string, StaticIntInterval> &intervals) const;
    void collectModifiedScalars(AST_STATEMENT_RULE *stmt,
                                std::vector<std::string> &modified,
                                bool &has_unknown_effects) const;
    bool expressionContainsCall(AST_EXPRESSION_RULE *expr) const;
    bool expressionContainsImpureCall(AST_EXPRESSION_RULE *expr) const;
    bool expressionContainsArray(AST_EXPRESSION_RULE *expr) const;
    bool expressionReferencesVar(AST_EXPRESSION_RULE *expr, const std::string &var_name) const;
    std::set<std::string> pure_helper_functions;
    void analyzePureHelperFunctions(AST_FUNCTION_LIST_RULE *functions);
    bool isPureHelperFunction(const std::string &name) const;
    void refineIntervalFromCondition(AST_EXPRESSION_RULE *cond, bool branch_taken);
    bool tryEmitUnrollAndJamReductionLoop(AST_FOR_LOOP_STATEMENT_RULE *for_statement);
    bool tryEmitStep4TiledSimd(AST_FOR_LOOP_STATEMENT_RULE *for_statement);
    bool tryEmitVersionedAffineForLoop(AST_FOR_LOOP_STATEMENT_RULE *for_statement);
    static bool blockHasDeclOrNonLocalControl(AST_STATEMENTS_BLOCK *blk);
    static bool expressionHasDivOrMod(AST_EXPRESSION_RULE *expr);
    static bool expressionReferencesAnyVar(AST_EXPRESSION_RULE *expr, const std::set<std::string> &vars);
    static void collectArraysInExpr(AST_EXPRESSION_RULE *expr, std::vector<AST_ARRAY_VARIABLE *> &out);
    static bool collectSimpleStmtArrays(AST_STATEMENT_RULE *stmt, std::vector<AST_ARRAY_VARIABLE *> &out);
    void preAnalyzeImmutableFloatArrays(AST_PROGRAM *program);
    llvm::GlobalVariable *getOrCreateTransposedConstantGlobal(const std::string &name, int M, int K);
    llvm::Value *splatF64Vector(llvm::Value *scalar, unsigned width);
    void promoteConstantGlobalArrays();
    void localizeMainOnlyGlobals();
    bool specialize_veda_input = false;
    llvm::GlobalVariable *stdin_buffer = nullptr;
    llvm::GlobalVariable *stdin_position = nullptr;
    llvm::GlobalVariable *stdin_length = nullptr;
    llvm::GlobalVariable *stdin_ungot = nullptr;
    llvm::Function *ensureTrapFail();
    llvm::FunctionCallee inputByteReader();
    llvm::FunctionCallee inputByteUnreader();
    llvm::Function *ensureFastReadI32();
    llvm::Function *ensureFastReadF64();
    llvm::Function *ensureFlushStdout();
    llvm::Function *ensureFastPrintI32();
    llvm::Function *ensureTrackStringAlloc();
    llvm::Function *ensureCleanupAll();
    llvm::Function *ensureUtf8ValidateHelper();
    bool emitBuiltinCall(AST_FUNCTION_CALL_EXPRESSION *call);
    llvm::Type *tensorElemLLVMType(const std::string &dtype);
    std::size_t tensorElemByteWidth(const std::string &dtype);

    std::optional<int> cli_opt_level;
    std::string target_cpu;
    std::string target_features;
    bool native_mode = false;
    bool fp_contract_explicit = false;
    enum class FpContractModeInternal { Off, On, Fast };
    FpContractModeInternal fp_contract_mode = FpContractModeInternal::On;
    FpContractModeInternal effectiveFpContractMode() const;

    llvm::MDNode *tbaa_root = nullptr;
    llvm::MDNode *tbaa_char = nullptr;
    llvm::MDNode *tbaa_scalar_int = nullptr;
    llvm::MDNode *tbaa_scalar_float = nullptr;
    llvm::MDNode *tbaa_scalar_bool = nullptr;
    llvm::MDNode *tbaa_scalar_string = nullptr;
    llvm::MDNode *tbaa_array_int = nullptr;
    llvm::MDNode *tbaa_array_float = nullptr;
    llvm::MDNode *tbaa_array_bool = nullptr;
    llvm::MDNode *tbaa_array_string = nullptr;
    void initTBAAMetadata();
    llvm::MDNode *getTBAATag(ShortType type, bool is_array);
    void attachTBAAMetadata(llvm::Instruction *inst, ShortType type, bool is_array);
    void attachLoopVectorizeMetadata(llvm::BranchInst *latch_br);
    llvm::Value *emitFmaOrMulAdd(llvm::Value *lhs, llvm::Value *rhs, llvm::Value *acc,
                                 const llvm::Twine &name);

    void resolveTargetCpuAndFeatures(std::string &cpu_out, std::string &features_out) const;
    std::unique_ptr<llvm::TargetMachine>
    createConfiguredTargetMachine(int opt_level, std::string &cpu_out,
                                  std::string &features_out) const;
    unsigned targetF64VectorWidth(llvm::Function *funct) const;
    int effectiveOptLevel(bool is_native) const;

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
    static const int UMINUS = 1;
    static const int NOT = 2;
    static const int TO_INT = 3;
    static const int TO_FLOAT = 4;

  public:
    enum class FpContractMode { Off, On, Fast };

    IR_Generator();
    void enableVedaInputSpecialization() { specialize_veda_input = true; }
    void setNativeMode(bool enabled) { native_mode = enabled; }
    void setOptLevel(int level) { cli_opt_level = level; }
    void setTargetCpu(const std::string &cpu) { target_cpu = cpu; }
    void setTargetFeatures(const std::string &features) { target_features = features; }
    void setFpContractMode(FpContractMode mode);
    bool hasExplicitOptLevel() const { return cli_opt_level.has_value(); }
    int explicitOptLevel() const { return cli_opt_level.value_or(0); }
    bool validateTargetOptions(std::string &error_out) const;
    void optimizeModuleForNative();
    virtual ~IR_Generator();
    void dump();
    bool dumpBitcode();
    bool dumpNativeBinary();
    bool addLibraryProgram(AST_PROGRAM *program);
    llvm::Value *get_expression();
    llvm::Value *get_condition();
    void setModuleName(std::string mod_name);
    std::string getModuleName() { return this->module_name; }
    llvm::Type *parseType(ShortType type);

    int visit(AST_PROGRAM *program);
    int visit(AST_DATA_DECLARATION_BLOCK *decl_block);
    int visit(AST_FUNCTION_LIST_RULE *functions);
    int visit(AST_LOGIC_BLOCK *code_block);
    int visit(AST_FUNCTION_RULE *function);
    int visit(AST_FUNCTION_CALL_RULE *function_called);
    int visit(AST_EXPRESSION_STATEMENT_RULE *expression_statement);
    int visit(AST_ASSIGNMENT_RULE *assignment_statement);
    int visit(AST_STATEMENTS_BLOCK *block_statement);
    int visit(AST_IF_STATEMENT *if_statement);
    int visit(AST_BREAK *);
    int visit(AST_IF_ELSE_STATEMENT *ifelse_statement);
    int visit(AST_FOR_LOOP_STATEMENT_RULE *for_statement);
    int visit(AST_WHILE_LOOP_STATEMENT_RULE *while_statement);
    int visit(AST_GOTO_STATEMENT_RULE *goto_statement);
    int visit(AST_READ_RULE *read_statement);
    int visit(AST_PRINT_RULE *print_statement);
    int visit(AST_LABEL_RULE *label_statement);
    int visit(AST_GREENAI_REPORT_RULE *greenai_report);
    int visit(AST_AI_INFER_RULE *ai_infer);
    int visit(AST_MODEL_DECLARATION *);
    int visit(AST_TENSOR_DECLARATION *);
    int visit(AST_GREENAI_CONTRACT *);
    int visit(AST_GREENAI_MEASUREMENT *);
    int visit(AST_C3ECO_DECLARATION *);
    int visit(AST_INFER_STATEMENT *);
    int visit(AST_LOAD_TENSOR_STATEMENT *);
    int visit(AST_CONTINUE *);
    int visit(AST_RETURN_STATEMENT *);

    int visit(AST_BINARY_EXPRESSION_RULE *binary_operator_expression);
    int visit(AST_UNARY_EXPRESSION_RULE *unary_operator_expression);

    int visit(AST_SIMPLE_VARIABLE *variable_single_int);
    int visit(AST_ARRAY_VARIABLE *variable_array_int);
    int visit(AST_MEMBER_VARIABLE *member_variable);
    int visit(AST_LITERAL *int_literal);
    int visit(AST_STRING_LITERAL *string_literal);
    int visit(AST_BOOL_LITERAL *);
    int visit(AST_FLOAT_LITERAL *);
    int visit(AST_FUNCTION_CALL_EXPRESSION *);
    int visit(AST_MEMBER_CALL_EXPRESSION *);
};

#endif
