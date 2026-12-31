#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef NOGDI
#define NOGDI
#endif
#include <windows.h>
#ifdef ERROR
#undef ERROR
#endif
#endif

#include "IR_Generator.h"
#include "DiagnosticCodes.h"
#include "Symbol_Table.h"
#include "../util/StringUnescape.h"
#include "../util/util.h"
#include "../ai_runtime/AI_Types.h"

#include <llvm/Analysis/TargetTransformInfo.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Intrinsics.h>
#include <llvm/IR/MDBuilder.h>
#include <llvm/MC/MCSubtargetInfo.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#if LLVM_VERSION_MAJOR >= 17
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>
#else
#include <llvm/ADT/Triple.h>
#include <llvm/Support/Host.h>
#endif

#if defined(_WIN32)
#include <cerrno>
#else
#include <cerrno>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <sstream>

using namespace llvm;
using namespace std;
namespace diag = shorthand::diagnostics;

static Module *module = nullptr;
static map<string, Value*> NamedValues;
static LLVMContext ShortGlobalContext;
static IRBuilder<> Builder(ShortGlobalContext);
static Symbol_Table symbol_table_obj;
static FunctionCallee CalleeF;
static unsigned ShortHandMetadataCounter = 0;

static Type *i32Ty() { return Type::getInt32Ty(ShortGlobalContext); }
static Type *i64Ty() { return Type::getInt64Ty(ShortGlobalContext); }
static Type *i1Ty() { return Type::getInt1Ty(ShortGlobalContext); }
static Type *f64Ty() { return Type::getDoubleTy(ShortGlobalContext); }
static Type *voidTy() { return Type::getVoidTy(ShortGlobalContext); }

static PointerType *i8PtrTy() {
#if LLVM_VERSION_MAJOR >= 15
    return PointerType::get(ShortGlobalContext, 0);
#else
    return PointerType::get(Type::getInt8Ty(ShortGlobalContext), 0);
#endif
}

static PointerType *ptrTy(Type *elem) {
#if LLVM_VERSION_MAJOR >= 15
    (void)elem;
    return PointerType::get(ShortGlobalContext, 0);
#else
    return PointerType::get(elem, 0);
#endif
}

static Value *emitIsAsciiWhitespace(IRBuilder<> &b, Value *ch) {
    Value *is_space = b.CreateICmpEQ(ch, b.getInt32(32), "is_space");
    Value *ctrl_off = b.CreateSub(ch, b.getInt32(9), "ws_ctrl_off");
    Value *is_ctrl_ws = b.CreateICmpULE(ctrl_off, b.getInt32(4), "is_ctrl_ws");
    return b.CreateOr(is_space, is_ctrl_ws, "is_ws");
}

#if !defined(_WIN32)
static Value *emitPosixErrnoLoad(IRBuilder<> &b, Module *mod) {
#if defined(__APPLE__) || defined(__FreeBSD__)
    const char *errno_fn_name = "__error";
#elif defined(__linux__)
    const char *errno_fn_name = "__errno_location";
#else
    const char *errno_fn_name = "__errno";
#endif
    FunctionType *errno_ty = FunctionType::get(ptrTy(i32Ty()), {}, false);
    FunctionCallee errno_fn = mod->getOrInsertFunction(errno_fn_name, errno_ty);
    Value *errno_ptr = b.CreateCall(errno_fn, {}, "errno_ptr");
    return b.CreateLoad(i32Ty(), errno_ptr, "errno_val");
}
#endif

static void emitTrapCall(IRBuilder<> &b, Function *trapFn, const std::string &code,
                         const std::string &message) {
    const std::string text = "error: [" + code + "] " + message + "\n";
    Value *textValue = b.CreateGlobalStringPtr(text, "runtime_error_text");
#if defined(_WIN32)
    Value *lenVal = ConstantInt::get(i32Ty(), static_cast<std::uint32_t>(text.size()));
#else
    Value *lenVal = ConstantInt::get(i64Ty(), static_cast<std::uint64_t>(text.size()));
#endif
    CallInst *trapCall = b.CreateCall(trapFn, {textValue, lenVal});
    trapCall->setDoesNotReturn();
    b.CreateUnreachable();
}

static Value *typedLoad(Value *ptr, Type *ty, const Twine &name = "loadtmp") {
    return Builder.CreateLoad(ty, ptr, name);
}

static Value *asI32(Value *value) {
    if (!value) return value;
    if (value->getType()->isIntegerTy(32)) return value;
    if (value->getType()->isIntegerTy(1)) return Builder.CreateZExt(value, i32Ty(), "booltoint");
    if (value->getType()->isDoubleTy() || value->getType()->isPointerTy())
        return ShowError("implicit conversion to int32 reached lowering after semantic validation");
    return Builder.CreateIntCast(value, i32Ty(), true, "toint32");
}

static Value *asBool(Value *value) {
    if (!value) return value;
    if (value->getType()->isIntegerTy(1)) return value;
    if (value->getType()->isDoubleTy() || value->getType()->isPointerTy())
        return ShowError("non-condition type reached lowering after semantic validation");
    return Builder.CreateICmpNE(asI32(value), ConstantInt::get(i32Ty(), 0, true), "tobool");
}

static Value *asExactLoweredType(Value *value, ShortType expected) {
    if (!value) return value;
    if (expected == ShortType::Boolean) {
        if (value->getType()->isIntegerTy(1))
            return Builder.CreateZExt(value, i32Ty(), "bool_storage");
        if (value->getType()->isIntegerTy(32)) return value;
    } else if (expected == ShortType::Int && value->getType()->isIntegerTy(32)) {
        return value;
    } else if (expected == ShortType::Float && value->getType()->isDoubleTy()) {
        return value;
    } else if (expected == ShortType::String && value->getType()->isPointerTy()) {
        return value;
    } else if (expected == ShortType::Composite && value->getType()->isStructTy()) {
        return value;
    }
    return ShowError("exact type mismatch reached lowering after semantic validation");
}

static AllocaInst *createEntryBlockAlloca(Function *function, Type *type, const std::string &name) {
    IRBuilder<> tmp(&function->getEntryBlock(), function->getEntryBlock().begin());
    return tmp.CreateAlloca(type, nullptr, name);
}

static std::string stripQuotes(std::string value) {
    return shorthand::util::unescapeShortStringLiteral(value);
}

static std::string safeMetadataName(const std::string &value) {
    std::string out;
    for (char c : value) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) out += c;
        else out += '_';
    }
    if (out.empty()) out = "unnamed";
    return out;
}

static std::string joinStrings(const std::vector<std::string> &values, const std::string &sep) {
    std::string out;
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out += sep;
        out += values[i];
    }
    return out;
}

static Triple resolveTargetTriple(const Module *mod) {
    if (mod) {
#if LLVM_VERSION_MAJOR >= 21
        const Triple &mod_triple = mod->getTargetTriple();
        if (!mod_triple.str().empty())
            return mod_triple;
#else
        const std::string &mod_triple = mod->getTargetTriple();
        if (!mod_triple.empty())
            return Triple(mod_triple);
#endif
    }
    return Triple(sys::getDefaultTargetTriple());
}

static const char *shortHandMetadataSection(const Module *mod) {
    const Triple triple = resolveTargetTriple(mod);
    if (triple.isOSDarwin())
        return "__DATA,__sh_ai_meta";
    if (triple.isOSWindows())
        return ".sh_ai";
    return "shorthand_ai_metadata";
}

static void emitShortHandMetadata(const std::string &kind, const std::string &name, const std::string &payload) {
    if (!module) return;
    std::string text = "shorthand." + kind + "|" + payload;
    Constant *data = ConstantDataArray::getString(ShortGlobalContext, text, true);
    std::string global_name = "shorthand_ai_" + safeMetadataName(kind) + "_" + safeMetadataName(name) + "_" + std::to_string(++ShortHandMetadataCounter);
    GlobalVariable *gv = new GlobalVariable(*module, data->getType(), true, GlobalValue::PrivateLinkage, data, global_name);
    gv->setSection(shortHandMetadataSection(module));
}

static Function *ensureShortHandRuntimeHook(const std::string &name, size_t argc) {
    if (!module) return nullptr;
    if (Function *existing = module->getFunction(name)) return existing;
    std::vector<Type*> args(argc, i8PtrTy());
    FunctionType *ftype = FunctionType::get(i32Ty(), args, false);
    return Function::Create(ftype, GlobalValue::ExternalLinkage, name, module);
}

static void emitShortHandRuntimeCall(const std::string &hook, const std::vector<std::string> &args) {
    if (!module || !Builder.GetInsertBlock()) return;
    Function *fn = ensureShortHandRuntimeHook(hook, args.size());
    if (!fn) return;
    std::vector<Value*> llvmArgs;
    for (size_t i = 0; i < args.size(); ++i)
        llvmArgs.push_back(Builder.CreateGlobalStringPtr(args[i], safeMetadataName(hook) + "_arg" + std::to_string(i)));
    Builder.CreateCall(fn, llvmArgs, safeMetadataName(hook) + "_call");
}

Value *ShowError(const char *str) {
    cerr << "Error:\n" << str << "\n";
    return nullptr;
}

Value *ShowError(string str) {
    cerr << "Error:\n" << str << "\n";
    return nullptr;
}

static bool fileExists(const std::string &path) {
    std::ifstream in(path.c_str());
    return in.good();
}

#if defined(_WIN32)
static bool utf8ToWide(const std::string &input, std::wstring &out) {
    out.clear();
    if (input.empty())
        return true;
    const int needed =
        MultiByteToWideChar(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), nullptr, 0);
    if (needed <= 0)
        return false;
    out.assign(static_cast<size_t>(needed), L'\0');
    return MultiByteToWideChar(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), &out[0],
                               needed) > 0;
}

static std::wstring quoteWindowsCommandArg(const std::wstring &arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        return arg;
    }
    std::wstring out = L"\"";
    size_t backslashes = 0;
    for (wchar_t ch : arg) {
        if (ch == L'\\') {
            ++backslashes;
        } else if (ch == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
            out.push_back(L'"');
            backslashes = 0;
        } else {
            if (backslashes > 0) {
                out.append(backslashes, L'\\');
                backslashes = 0;
            }
            out.push_back(ch);
        }
    }
    if (backslashes > 0) {
        out.append(backslashes * 2, L'\\');
    }
    out.push_back(L'"');
    return out;
}
#endif

static bool runToolProcess(const std::vector<std::string> &args) {
    if (args.empty() || args[0].empty())
        return false;
#if defined(_WIN32)
    std::wstring cmd_line;
    for (size_t i = 0; i < args.size(); ++i) {
        if (i > 0)
            cmd_line.push_back(L' ');
        std::wstring wide_arg;
        if (!utf8ToWide(args[i], wide_arg))
            return false;
        cmd_line += quoteWindowsCommandArg(wide_arg);
    }
    std::vector<wchar_t> cmd_buf(cmd_line.begin(), cmd_line.end());
    cmd_buf.push_back(L'\0');

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, cmd_buf.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si,
                        &pi)) {
        return false;
    }
    const DWORD wait_rc = WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 1;
    const bool ok = (wait_rc == WAIT_OBJECT_0) &&
                    GetExitCodeProcess(pi.hProcess, &exit_code) != 0 && exit_code == 0;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return ok;
#else
    std::vector<char *> argv;
    argv.reserve(args.size() + 1);
    for (const std::string &arg : args) {
        argv.push_back(const_cast<char *>(arg.c_str()));
    }
    argv.push_back(nullptr);

    pid_t pid = 0;
    const int spawn_rc =
        posix_spawnp(&pid, args[0].c_str(), nullptr, nullptr, argv.data(), environ);
    if (spawn_rc != 0)
        return false;

    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR)
            continue;
        return false;
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}

static std::string resolveShortHandRuntimeLibrary() {
    const char *env = std::getenv("SHORTHAND_RUNTIME_LIB");
    if (env && *env) return std::string(env);

    const std::vector<std::string> candidates = {
        "Compiler_new_ws/Short_Hand/build/libshorthand_runtime.a",
        "../build/libshorthand_runtime.a",
        "build/libshorthand_runtime.a"
    };
    for (const auto &candidate : candidates) {
        if (fileExists(candidate)) return candidate;
    }
    return "";
}

static std::string resolveShortHandRuntimeV2Library() {
    const char *env = std::getenv("SHORTHAND_RUNTIME_V2_LIB");
    if (env && *env)
        return std::string(env);

    const std::vector<std::string> candidates = {
        "Compiler_new_ws/Short_Hand/build/libshorthand_runtime_v2.a",
        "../build/libshorthand_runtime_v2.a", "build/libshorthand_runtime_v2.a"};
    for (const auto &candidate : candidates) {
        if (fileExists(candidate))
            return candidate;
    }
    return "";
}

static std::string resolveShortHandNativeLinker() {
    const char *env = std::getenv("SHORTHAND_NATIVE_LINKER");
    if (env && *env)
        return std::string(env);
    return "clang++";
}

IR_Generator::IR_Generator() {
    module = new Module("short_hand_module", ShortGlobalContext);
    FunctionType *printfType = FunctionType::get(i32Ty(), {i8PtrTy()}, true);
    CalleeF = module->getOrInsertFunction("printf", printfType);
    load_variable = 0;
    load_is_array = false;
    is_condition = 0;
    is_expression = 0;
    ret = nullptr;
    main_function = nullptr;
    ret_type = ShortType::Int;
    load_type = ShortType::Int;
    active_function_return_type = ShortType::Void;
    initTBAAMetadata();
}

void IR_Generator::setFpContractMode(FpContractMode mode) {
    fp_contract_explicit = true;
    switch (mode) {
    case FpContractMode::Off:
        fp_contract_mode = FpContractModeInternal::Off;
        break;
    case FpContractMode::On:
        fp_contract_mode = FpContractModeInternal::On;
        break;
    case FpContractMode::Fast:
        fp_contract_mode = FpContractModeInternal::Fast;
        break;
    }
}

IR_Generator::FpContractModeInternal IR_Generator::effectiveFpContractMode() const {
    if (fp_contract_explicit)
        return fp_contract_mode;
    return (effectiveOptLevel(native_mode) >= 2) ? FpContractModeInternal::On
                                                 : FpContractModeInternal::Off;
}

void IR_Generator::initTBAAMetadata() {
    MDBuilder mdb(ShortGlobalContext);
    tbaa_root = mdb.createTBAARoot("ShortHand TBAA");
    tbaa_char = mdb.createTBAAScalarTypeNode("omnipotent char", tbaa_root);
    tbaa_scalar_int = mdb.createTBAAScalarTypeNode("shorthand.scalar.int", tbaa_char);
    tbaa_scalar_float = mdb.createTBAAScalarTypeNode("shorthand.scalar.float", tbaa_char);
    tbaa_scalar_bool = mdb.createTBAAScalarTypeNode("shorthand.scalar.bool", tbaa_char);
    tbaa_scalar_string = mdb.createTBAAScalarTypeNode("shorthand.scalar.string", tbaa_char);
    tbaa_array_int = mdb.createTBAAScalarTypeNode("shorthand.array.int", tbaa_char);
    tbaa_array_float = mdb.createTBAAScalarTypeNode("shorthand.array.float", tbaa_char);
    tbaa_array_bool = mdb.createTBAAScalarTypeNode("shorthand.array.bool", tbaa_char);
    tbaa_array_string = mdb.createTBAAScalarTypeNode("shorthand.array.string", tbaa_char);
}

MDNode *IR_Generator::getTBAATag(ShortType type, bool is_array) {
    if (!tbaa_root)
        initTBAAMetadata();
    MDNode *type_node = tbaa_char;
    if (is_array) {
        switch (type) {
        case ShortType::Int:
            type_node = tbaa_array_int;
            break;
        case ShortType::Float:
            type_node = tbaa_array_float;
            break;
        case ShortType::Boolean:
            type_node = tbaa_array_bool;
            break;
        case ShortType::String:
            type_node = tbaa_array_string;
            break;
        default:
            type_node = tbaa_char;
            break;
        }
    } else {
        switch (type) {
        case ShortType::Int:
            type_node = tbaa_scalar_int;
            break;
        case ShortType::Float:
            type_node = tbaa_scalar_float;
            break;
        case ShortType::Boolean:
            type_node = tbaa_scalar_bool;
            break;
        case ShortType::String:
            type_node = tbaa_scalar_string;
            break;
        default:
            type_node = tbaa_char;
            break;
        }
    }
    MDBuilder mdb(ShortGlobalContext);
    return mdb.createTBAAStructTagNode(type_node, type_node, 0);
}

void IR_Generator::attachTBAAMetadata(Instruction *inst, ShortType type, bool is_array) {
    if (!inst)
        return;
    inst->setMetadata(LLVMContext::MD_tbaa, getTBAATag(type, is_array));
}

void IR_Generator::attachLoopVectorizeMetadata(BranchInst *latch_br) {
    if (!latch_br)
        return;
    MDNode *enable_md = MDNode::get(
        ShortGlobalContext, {MDString::get(ShortGlobalContext, "llvm.loop.vectorize.enable"),
                             ConstantAsMetadata::get(ConstantInt::getTrue(ShortGlobalContext))});
    MDNode *loop_id = MDNode::getDistinct(ShortGlobalContext, {nullptr, enable_md});
    loop_id->replaceOperandWith(0, loop_id);
    latch_br->setMetadata(LLVMContext::MD_loop, loop_id);
}

Value *IR_Generator::emitFmaOrMulAdd(Value *lhs, Value *rhs, Value *acc, const Twine &name) {
    if (effectiveFpContractMode() == FpContractModeInternal::Off) {
        Value *prod = Builder.CreateFMul(lhs, rhs, name + "_mul");
        return Builder.CreateFAdd(acc, prod, name + "_add");
    }
    CallInst *fma = Builder.CreateIntrinsic(Intrinsic::fmuladd, {lhs->getType()}, {lhs, rhs, acc},
                                            nullptr, name);
    FastMathFlags fmf;
    fmf.setAllowContract(true);
    fma->setFastMathFlags(fmf);
    return fma;
}

IR_Generator::~IR_Generator() {
    delete module;
    module = nullptr;
}

void IR_Generator::setModuleName(std::string mod_name) {
    this->module_name = mod_name;
    if (module) {
        module->setModuleIdentifier(mod_name);
        module->setSourceFileName(mod_name + ".short");
    }
}

void IR_Generator::dump() {
    if (verifyModule(*module, &errs()))
        cerr << "LLVM module verification failed. IR was still written for inspection.\n";
    cerr << "Generating LLVM IR Code\n\n";
    std::string Str;
    raw_string_ostream OS(Str);
    OS << *module;
    OS.flush();
    cerr << Str;
    std::ofstream out((this->getModuleName() + ".ir").c_str());
    out << Str;
}

bool IR_Generator::dumpBitcode() {
    if (verifyModule(*module, &errs())) {
        cerr << "Refusing to write invalid LLVM bitcode.\n";
        return false;
    }
    std::string bc_file = this->getModuleName() + ".bc";
    std::error_code ec;
    raw_fd_ostream bc_out(bc_file, ec, sys::fs::OF_None);
    if (ec) {
        cerr << "Failed to create bitcode file: " << bc_file << "\n";
        return false;
    }
    WriteBitcodeToFile(*module, bc_out);
    bc_out.flush();
    cerr << "Generated LLVM bitcode: " << bc_file << "\n";
    return true;
}

static void ensureNativeTargetInitialized() {
    static const bool target_init = []() {
        InitializeNativeTarget();
        return true;
    }();
    (void)target_init;
}

static bool isValidCpuTokenChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
           c == '_' || c == '+';
}

static bool isValidFeatureTokenChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
           c == '_' || c == '.';
}

int IR_Generator::effectiveOptLevel(bool is_native) const {
    if (cli_opt_level.has_value()) {
        return *cli_opt_level;
    }
    if (is_native) {
        if (const char *env = std::getenv("SHORTHAND_OPT_LEVEL")) {
            std::string v(env);
            if (v == "0")
                return 0;
            if (v == "1")
                return 1;
            if (v == "2")
                return 2;
            if (v == "3")
                return 3;
        }
        return 3;
    }
    return 0;
}

void IR_Generator::resolveTargetCpuAndFeatures(std::string &cpu_out,
                                               std::string &features_out) const {
    const bool use_host = target_cpu.empty() || target_cpu == "native";
    if (use_host) {
        StringRef host_cpu = sys::getHostCPUName();
        cpu_out = host_cpu.empty() ? std::string("generic") : host_cpu.str();

        std::vector<std::string> host_feats;
#if LLVM_VERSION_MAJOR >= 19
        StringMap<bool> feat_map = sys::getHostCPUFeatures();
        for (const auto &entry : feat_map) {
            host_feats.push_back((entry.second ? "+" : "-") + entry.first().str());
        }
#else
        StringMap<bool> feat_map;
        if (sys::getHostCPUFeatures(feat_map)) {
            for (const auto &entry : feat_map) {
                host_feats.push_back((entry.second ? "+" : "-") + entry.first().str());
            }
        }
#endif
        std::sort(host_feats.begin(), host_feats.end());
        features_out = joinStrings(host_feats, ",");
        if (!target_features.empty()) {
            if (!features_out.empty())
                features_out += ",";
            features_out += target_features;
        }
    } else {
        cpu_out = target_cpu;
        features_out = target_features;
    }
}

bool IR_Generator::validateTargetOptions(std::string &error_out) const {
    if (!target_cpu.empty()) {
        for (char c : target_cpu) {
            if (!isValidCpuTokenChar(c)) {
                error_out =
                    "Invalid -mcpu value '" + target_cpu + "': contains unsupported character.";
                return false;
            }
        }
    }

    std::vector<std::string> parsed_feature_names;
    if (!target_features.empty()) {
        std::stringstream ss(target_features);
        std::string token;
        while (std::getline(ss, token, ',')) {
            if (token.size() < 2 || (token[0] != '+' && token[0] != '-')) {
                error_out = "Invalid -mattr feature '" + token +
                            "': each feature must start with '+' or '-'.";
                return false;
            }
            for (std::size_t i = 1; i < token.size(); ++i) {
                if (!isValidFeatureTokenChar(token[i])) {
                    error_out =
                        "Invalid -mattr feature '" + token + "': contains unsupported character.";
                    return false;
                }
            }
            parsed_feature_names.push_back(token.substr(1));
        }
        if (target_features.back() == ',') {
            error_out = "Invalid -mattr value '" + target_features + "': trailing comma.";
            return false;
        }
    }

    if (target_cpu.empty() && target_features.empty()) {
        return true;
    }

    ensureNativeTargetInitialized();
    const std::string triple_str = sys::getDefaultTargetTriple();
    if (triple_str.empty())
        return true;

    std::string target_err;
    std::unique_ptr<TargetMachine> probe_tm;
#if LLVM_VERSION_MAJOR >= 21
    Triple target_triple(triple_str);
    const Target *target = TargetRegistry::lookupTarget(target_triple, target_err);
    if (target) {
        probe_tm.reset(target->createTargetMachine(target_triple, "generic", "", TargetOptions(),
                                                   std::nullopt));
    }
#else
    const Target *target = TargetRegistry::lookupTarget(triple_str, target_err);
    if (target) {
        probe_tm.reset(
            target->createTargetMachine(triple_str, "generic", "", TargetOptions(), std::nullopt));
    }
#endif
    if (!probe_tm)
        return true;
    const MCSubtargetInfo *sti = probe_tm->getMCSubtargetInfo();
    if (!sti)
        return true;

    if (!target_cpu.empty() && target_cpu != "native" && target_cpu != "generic") {
        if (!sti->isCPUStringValid(target_cpu)) {
            error_out =
                "Invalid -mcpu value '" + target_cpu + "' for target triple '" + triple_str + "'.";
            return false;
        }
    }

    if (!parsed_feature_names.empty()) {
        const auto all_features = sti->getAllProcessorFeatures();
        if (!all_features.empty()) {
            for (const std::string &feat : parsed_feature_names) {
                bool found = false;
                for (const auto &kv : all_features) {
                    if (StringRef(kv.Key) == feat) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    error_out = "Invalid -mattr feature '" + feat + "' for target triple '" +
                                triple_str + "'.";
                    return false;
                }
            }
        }
    }
    return true;
}

std::unique_ptr<TargetMachine>
IR_Generator::createConfiguredTargetMachine(int opt_level, std::string &cpu_out,
                                            std::string &features_out) const {
    ensureNativeTargetInitialized();
    resolveTargetCpuAndFeatures(cpu_out, features_out);

#if LLVM_VERSION_MAJOR >= 18
    CodeGenOptLevel cg_level = CodeGenOptLevel::Default;
    if (opt_level <= 0)
        cg_level = CodeGenOptLevel::None;
    else if (opt_level == 1)
        cg_level = CodeGenOptLevel::Less;
    else if (opt_level >= 3)
        cg_level = CodeGenOptLevel::Aggressive;
#else
    CodeGenOpt::Level cg_level = CodeGenOpt::Default;
    if (opt_level <= 0)
        cg_level = CodeGenOpt::None;
    else if (opt_level == 1)
        cg_level = CodeGenOpt::Less;
    else if (opt_level >= 3)
        cg_level = CodeGenOpt::Aggressive;
#endif

    TargetOptions target_opts;
    const FpContractModeInternal eff_fp = effectiveFpContractMode();
    if (eff_fp == FpContractModeInternal::Fast) {
        target_opts.AllowFPOpFusion = FPOpFusion::Fast;
    } else if (eff_fp == FpContractModeInternal::On) {
        target_opts.AllowFPOpFusion = FPOpFusion::Standard;
    } else {
        target_opts.AllowFPOpFusion = FPOpFusion::Strict;
    }

    const std::string triple_str = sys::getDefaultTargetTriple();
    if (triple_str.empty())
        return nullptr;

    std::string target_err;
    std::unique_ptr<TargetMachine> tm;
#if LLVM_VERSION_MAJOR >= 21
    Triple target_triple(triple_str);
    const Target *target = TargetRegistry::lookupTarget(target_triple, target_err);
    if (target) {
        tm.reset(target->createTargetMachine(target_triple, cpu_out, features_out, target_opts,
                                             std::nullopt, std::nullopt, cg_level));
    }
#else
    const Target *target = TargetRegistry::lookupTarget(triple_str, target_err);
    if (target) {
        tm.reset(target->createTargetMachine(triple_str, cpu_out, features_out, target_opts,
                                             std::nullopt, std::nullopt, cg_level));
    }
#endif
    return tm;
}

unsigned IR_Generator::targetF64VectorWidth(Function *funct) const {
    if (!funct)
        return 2;
    std::string cpu_out;
    std::string features_out;
    std::unique_ptr<TargetMachine> tm =
        createConfiguredTargetMachine(effectiveOptLevel(true), cpu_out, features_out);
    if (!tm)
        return 2;
    TargetTransformInfo tti = tm->getTargetTransformInfo(*funct);
    const TypeSize reg_bits = tti.getRegisterBitWidth(TargetTransformInfo::RGK_FixedWidthVector);
    const unsigned fixed_bits =
        reg_bits.isScalable() ? 128u : static_cast<unsigned>(reg_bits.getFixedValue());
    if (fixed_bits >= 512)
        return 8;
    if (fixed_bits >= 256)
        return 4;
    return 2;
}

void IR_Generator::optimizeModuleForNative() {
    if (!module)
        return;
    const int opt_level = effectiveOptLevel(true);

    std::string resolved_cpu;
    std::string resolved_features;
    std::unique_ptr<TargetMachine> tm =
        createConfiguredTargetMachine(opt_level, resolved_cpu, resolved_features);

    const std::string triple_str = sys::getDefaultTargetTriple();
    if (!triple_str.empty()) {
#if LLVM_VERSION_MAJOR >= 21
        module->setTargetTriple(Triple(triple_str));
#else
        module->setTargetTriple(triple_str);
#endif
    }
    if (tm) {
        module->setDataLayout(tm->createDataLayout());
    }
    for (Function &fn : *module) {
        if (fn.isDeclaration())
            continue;
        if (!resolved_cpu.empty())
            fn.addFnAttr("target-cpu", resolved_cpu);
        if (!resolved_features.empty())
            fn.addFnAttr("target-features", resolved_features);
    }

    if (opt_level <= 0)
        return;

    OptimizationLevel level = OptimizationLevel::O3;
    if (opt_level == 1)
        level = OptimizationLevel::O1;
    else if (opt_level == 2)
        level = OptimizationLevel::O2;

    LoopAnalysisManager LAM;
    FunctionAnalysisManager FAM;
    CGSCCAnalysisManager CGAM;
    ModuleAnalysisManager MAM;
    PassBuilder PB(tm.get());
    PB.registerModuleAnalyses(MAM);
    PB.registerCGSCCAnalyses(CGAM);
    PB.registerFunctionAnalyses(FAM);
    PB.registerLoopAnalyses(LAM);
    PB.crossRegisterProxies(LAM, FAM, CGAM, MAM);
    ModulePassManager MPM = PB.buildPerModuleDefaultPipeline(level);
    MPM.run(*module, MAM);
}

static bool moduleNeedsExternalCppRuntime(const Module *mod) {
    if (!mod) return false;
    for (const Function &fn : mod->functions()) {
        if (!fn.isDeclaration() || fn.use_empty()) continue;
        const StringRef n = fn.getName();
        if (n.starts_with("shorthand_") || n.starts_with("green_ai_") ||
            n.starts_with("short_ai_") || n.starts_with("short_greenai_")) {
            return true;
        }
    }
    return false;
}

static BranchInst *createWeightedCondBr(IRBuilder<> &b,
                                        Value *cond,
                                        BasicBlock *true_bb,
                                        BasicBlock *false_bb,
                                        uint32_t true_w,
                                        uint32_t false_w) {
    MDBuilder mdb(ShortGlobalContext);
    return b.CreateCondBr(cond, true_bb, false_bb, mdb.createBranchWeights(true_w, false_w));
}

bool IR_Generator::dumpNativeBinary() {
    optimizeModuleForNative();
    if (!dumpBitcode()) return false;
    const std::string base = this->getModuleName();
    const std::string object_file = base + ".o";
#if defined(_WIN32)
    const std::string binary_file = base + ".exe";
#else
    const std::string binary_file = base;
#endif
    const int opt_level = effectiveOptLevel(true);
    std::string llc_opt_flag = "-O3";
    if (opt_level <= 0)
        llc_opt_flag = "-O0";
    else if (opt_level == 1)
        llc_opt_flag = "-O1";
    else if (opt_level == 2)
        llc_opt_flag = "-O2";

    std::string resolved_cpu;
    std::string resolved_features;
    resolveTargetCpuAndFeatures(resolved_cpu, resolved_features);

    std::vector<std::string> obj_args = {"llc", "-filetype=obj", base + ".bc", llc_opt_flag};
    if (!resolved_cpu.empty()) {
        obj_args.push_back("-mcpu=" + resolved_cpu);
    }
    if (!resolved_features.empty()) {
        obj_args.push_back("-mattr=" + resolved_features);
    }
    const FpContractModeInternal eff_fp = effectiveFpContractMode();
    if (eff_fp == FpContractModeInternal::Fast) {
        obj_args.push_back("-fp-contract=fast");
    } else if (eff_fp == FpContractModeInternal::On) {
        obj_args.push_back("-fp-contract=on");
    } else {
        obj_args.push_back("-fp-contract=off");
    }
    obj_args.push_back("-o");
    obj_args.push_back(object_file);
    const bool needs_cpp_runtime = moduleNeedsExternalCppRuntime(module);
    const bool needs_v2_runtime = module->getFunction("short_ai_infer_v2") != nullptr &&
                                  !module->getFunction("short_ai_infer_v2")->use_empty();
    const char *env_linker = std::getenv("SHORTHAND_NATIVE_LINKER");
    const bool use_c_driver = !needs_cpp_runtime && (!env_linker || !*env_linker);
    std::string runtime_lib = needs_cpp_runtime ? resolveShortHandRuntimeLibrary() : "";
    std::string runtime_v2_lib = needs_v2_runtime ? resolveShortHandRuntimeV2Library() : "";
#if !defined(_WIN32)
    std::string native_linker = use_c_driver ? std::string("clang") : resolveShortHandNativeLinker();
#else
    std::string native_linker = resolveShortHandNativeLinker();
#endif
    if (native_linker.empty()) return false;
    std::vector<std::string> link_args = {native_linker};
#if defined(__linux__)
    link_args.push_back("-no-pie");
#endif
    link_args.push_back(object_file);
    if (!runtime_v2_lib.empty()) {
        link_args.push_back(runtime_v2_lib);
    }
    if (!runtime_lib.empty()) {
        link_args.push_back(runtime_lib);
        if (const char *ort_root = std::getenv("ONNXRUNTIME_ROOT"); ort_root && *ort_root) {
            std::string ort_lib = std::string(ort_root) + "/lib";
            link_args.push_back("-L" + ort_lib);
            link_args.push_back("-Wl,-rpath," + ort_lib);
            link_args.push_back("-lonnxruntime");
        }
#if defined(__linux__)
        link_args.push_back("-Wl,--as-needed");
        link_args.push_back("-lm");
        link_args.push_back("-lpthread");
#elif !defined(_WIN32)
        link_args.push_back("-lm");
        link_args.push_back("-lpthread");
#endif
    } else if (needs_cpp_runtime) {
        cerr << "No ShortHand runtime library found. Native linking will fail if AI/GreenAI runtime hooks are referenced.\n";
    } else if (use_c_driver) {
#if defined(__linux__)
        link_args.push_back("-Wl,--as-needed");
        link_args.push_back("-lm");
#elif !defined(_WIN32)
        link_args.push_back("-lm");
#endif
    }
    link_args.push_back("-o");
    link_args.push_back(binary_file);

    if (!runToolProcess(obj_args)) {
        cerr << "Failed to run llc. Ensure LLVM tools are installed and in PATH.\n";
        return false;
    }
    if (!runToolProcess(link_args)) {
        cerr << "Failed to run C++ linker step. Build libshorthand_runtime.a or set SHORTHAND_RUNTIME_LIB for AI/GreenAI programs.\n";
        return false;
    }
    if (!runtime_lib.empty()) cerr << "Linked ShortHand runtime library: " << runtime_lib << "\n";
    cerr << "Native linker: " << native_linker << "\n";
    cerr << "Generated native binary: " << binary_file << "\n";
    return true;
}

Function *IR_Generator::ensureTrapFail() {
    if (!module)
        return nullptr;
    if (Function *existing = module->getFunction("__sh_trap_fail"))
        return existing;

#if defined(_WIN32)
    FunctionType *trapTy = FunctionType::get(voidTy(), {i8PtrTy(), i32Ty()}, false);
#else
    FunctionType *trapTy = FunctionType::get(voidTy(), {i8PtrTy(), i64Ty()}, false);
#endif
    Function *trapFn =
        Function::Create(trapTy, GlobalValue::InternalLinkage, "__sh_trap_fail", module);
    trapFn->addFnAttr(Attribute::NoInline);
    trapFn->addFnAttr(Attribute::Cold);
    trapFn->addFnAttr(Attribute::NoReturn);
    IRBuilder<> tb(BasicBlock::Create(ShortGlobalContext, "entry", trapFn));
    Argument *msg_arg = trapFn->getArg(0);
    Argument *len_arg = trapFn->getArg(1);
    if (Function *flush_fn = ensureFlushStdout()) {
        tb.CreateCall(flush_fn, {});
    }
    FunctionType *fflush_ty = FunctionType::get(i32Ty(), {i8PtrTy()}, false);
    FunctionCallee fflush_fn = module->getOrInsertFunction("fflush", fflush_ty);
    tb.CreateCall(fflush_fn, {ConstantPointerNull::get(i8PtrTy())});
#if defined(_WIN32)
    FunctionType *writeType = FunctionType::get(i32Ty(), {i32Ty(), i8PtrTy(), i32Ty()}, false);
    FunctionCallee writeFn = module->getOrInsertFunction("_write", writeType);
#else
    FunctionType *writeType = FunctionType::get(i64Ty(), {i32Ty(), i8PtrTy(), i64Ty()}, false);
    FunctionCallee writeFn = module->getOrInsertFunction("write", writeType);
#endif
    tb.CreateCall(writeFn, {ConstantInt::get(i32Ty(), 2), msg_arg, len_arg});
    FunctionType *exitType = FunctionType::get(voidTy(), {i32Ty()}, false);
    FunctionCallee exitFn = module->getOrInsertFunction("exit", exitType);
    tb.CreateCall(exitFn, {ConstantInt::get(i32Ty(), 1)});
    tb.CreateUnreachable();
    return trapFn;
}

void IR_Generator::emitRuntimeFailureIf(Value *condition,
                                        const std::string &code,
                                        const std::string &message) {
    if (!condition || !Builder.GetInsertBlock()) return;
    Function *function = Builder.GetInsertBlock()->getParent();
    BasicBlock *fail = BasicBlock::Create(ShortGlobalContext, "runtime_fail", function);
    BasicBlock *cont = BasicBlock::Create(ShortGlobalContext, "runtime_continue", function);
    createWeightedCondBr(Builder, asBool(condition), fail, cont, 1, 10000);

    Builder.SetInsertPoint(fail);
    emitTrapCall(Builder, ensureTrapFail(), code, message);

    Builder.SetInsertPoint(cont);
}

ShortType IR_Generator::variableType(const std::string &name, bool array) const {
    for (auto it = local_type_scopes.rbegin(); it != local_type_scopes.rend(); ++it) {
        const auto local = it->find(name);
        if (local != it->end() && local->second.is_array == array) return local->second.type;
    }
    if (!array) {
        const auto global = global_scalar_types.find(name);
        if (global != global_scalar_types.end()) return global->second;
    } else {
        const auto found = global_array_types.find(name);
        if (found != global_array_types.end()) return found->second;
    }
    return ShortType::Int;
}

std::string IR_Generator::variableCompositeName(const std::string &name) const {
    for (auto it = local_type_scopes.rbegin(); it != local_type_scopes.rend(); ++it) {
        const auto local = it->find(name);
        if (local != it->end() && !local->second.is_array)
            return local->second.composite_name;
    }
    const auto global = global_scalar_composites.find(name);
    if (global != global_scalar_composites.end())
        return global->second;
    return "";
}

StructType *IR_Generator::compositeType(const std::string &canonical_name) {
    const auto existing = composite_llvm_types.find(canonical_name);
    if (existing != composite_llvm_types.end())
        return existing->second;
    const auto decl_it = composite_types.find(canonical_name);
    if (decl_it == composite_types.end())
        return nullptr;
    const auto &decl = decl_it->second;
    std::vector<Type *> members;
    switch (decl.kind) {
    case CompositeTypeKind::Record:
        for (const auto &field : decl.fields)
            members.push_back(parseType(field.type));
        break;
    case CompositeTypeKind::Enum:
        members.push_back(i32Ty());
        break;
    case CompositeTypeKind::Option:
        members.push_back(i32Ty());
        members.push_back(parseType(decl.payload_type));
        break;
    case CompositeTypeKind::Result:
        members.push_back(i32Ty());
        members.push_back(parseType(decl.payload_type));
        members.push_back(parseType(decl.error_type));
        break;
    case CompositeTypeKind::Slice:
        members.push_back(i8PtrTy());
        members.push_back(i64Ty());
        break;
    }
    StructType *st =
        StructType::create(ShortGlobalContext, members, "sh.composite." + canonical_name);
    composite_llvm_types[canonical_name] = st;
    return st;
}

Type *IR_Generator::parseValueType(ShortType type, const std::string &composite_name) {
    if (type == ShortType::Composite) {
        if (StructType *st = compositeType(composite_name))
            return st;
        return i32Ty();
    }
    return parseType(type);
}

Constant *IR_Generator::zeroValue(ShortType type) {
    if (type == ShortType::Float) return ConstantFP::get(f64Ty(), 0.0);
    if (type == ShortType::String) return ConstantPointerNull::get(i8PtrTy());
    return ConstantInt::get(i32Ty(), 0, true);
}

Constant *IR_Generator::zeroValue(ShortType type, const std::string &composite_name) {
    if (type == ShortType::Composite) {
        if (StructType *st = compositeType(composite_name))
            return ConstantAggregateZero::get(st);
    }
    return zeroValue(type);
}

Value *IR_Generator::emitSliceConstruct(const std::string &composite_name,
                                        const std::string &owner_symbol,
                                        AST_EXPRESSION_RULE *offset_expr,
                                        AST_EXPRESSION_RULE *length_expr) {
    StructType *st = compositeType(composite_name);
    GlobalVariable *owner_gv = module->getNamedGlobal(owner_symbol);
    if (!st || !owner_gv)
        return ShowError("Unknown slice type or owner array " + owner_symbol);
    ArrayType *arr_ty = dyn_cast<ArrayType>(owner_gv->getValueType());
    if (!arr_ty)
        return ShowError("Slice owner is not an array " + owner_symbol);

    offset_expr->accept(*this);
    Value *off32 = asI32(get_expression());
    length_expr->accept(*this);
    Value *len32 = asI32(get_expression());
    if (!off32 || !len32)
        return nullptr;

    Value *off64 = Builder.CreateSExt(off32, i64Ty(), "slice_off64");
    Value *len64 = Builder.CreateSExt(len32, i64Ty(), "slice_len64");
    Value *zero64 = ConstantInt::get(i64Ty(), 0, true);
    Value *extent64 =
        ConstantInt::get(i64Ty(), static_cast<std::int64_t>(arr_ty->getNumElements()), true);

    Value *neg_off = Builder.CreateICmpSLT(off64, zero64, "slice_neg_off");
    Value *neg_len = Builder.CreateICmpSLT(len64, zero64, "slice_neg_len");
    Value *off_gt = Builder.CreateICmpSGT(off64, extent64, "slice_off_gt");
    Value *rem = Builder.CreateSub(extent64, off64, "slice_rem");
    Value *len_gt = Builder.CreateICmpSGT(len64, rem, "slice_len_gt");
    Value *oob = Builder.CreateOr(Builder.CreateOr(neg_off, neg_len),
                                  Builder.CreateOr(off_gt, len_gt), "slice_oob");
    emitRuntimeFailureIf(oob, diag::RuntimeArrayBounds,
                         "slice range is outside owner array bounds for `" + owner_symbol + "`");

    Value *base_ptr =
        Builder.CreateInBoundsGEP(arr_ty, owner_gv, {zero64, off64}, "slice_base_ptr");
    Value *agg = UndefValue::get(st);
    agg = Builder.CreateInsertValue(agg, base_ptr, {0}, "slice_with_ptr");
    agg = Builder.CreateInsertValue(agg, len64, {1}, "slice_val");
    return agg;
}

void IR_Generator::emitDirectFunctionCall(const std::string &callee_symbol,
                                          const std::vector<AST_EXPRESSION_RULE *> &arguments) {
    Function *func = module->getFunction(callee_symbol);
    if (!func) {
        ret = ShowError("Function Not Defined: " + callee_symbol);
        return;
    }
    if (func->arg_size() != arguments.size()) {
        ret = ShowError("Function arity mismatch after semantic validation");
        return;
    }
    vector<Value *> args;
    const auto parameter_types = function_parameter_types.find(callee_symbol);
    std::size_t argument_index = 0;
    for (AST_EXPRESSION_RULE *argument : arguments) {
        argument->accept(*this);
        Value *value = get_expression();
        if (!value)
            return;
        if (parameter_types != function_parameter_types.end() &&
            argument_index < parameter_types->second.size())
            value = asExactLoweredType(value, parameter_types->second[argument_index]);
        if (!value)
            return;
        args.push_back(value);
        ++argument_index;
    }
    ret = func->getReturnType()->isVoidTy() ? Builder.CreateCall(func, args)
                                            : Builder.CreateCall(func, args, "calltmp");
    const auto return_type = function_return_types.find(callee_symbol);
    ret_type = return_type == function_return_types.end() ? ShortType::Int : return_type->second;
    if (!isPureHelperFunction(callee_symbol)) {
        invalidateGlobalIntIntervals();
    }
    load_variable = 0;
    is_expression = !func->getReturnType()->isVoidTy();
}

Value *IR_Generator::safeStringPointer(Value *value) {
    Value *empty = Builder.CreateGlobalStringPtr("");
    if (!value) return empty;
    Value *is_null = Builder.CreateICmpEQ(
        value, ConstantPointerNull::get(i8PtrTy()), "string_is_null");
    return Builder.CreateSelect(is_null, empty, value, "safe_string");
}

static ShortType tensorElementShortTypeIR(shorthand::ai::ElementType et) {
    using shorthand::ai::ElementType;
    switch (et) {
    case ElementType::Float32:
    case ElementType::Float64:
    case ElementType::Float16:
        return ShortType::Float;
    case ElementType::Int8:
    case ElementType::UInt8:
    case ElementType::Int32:
    case ElementType::Int64:
        return ShortType::Int;
    case ElementType::Bool:
        return ShortType::Boolean;
    default:
        return ShortType::Void;
    }
}

static Value *loadTypedTensorElement(Value *ptr, shorthand::ai::ElementType et) {
    using shorthand::ai::ElementType;
    Type *i8Ty = Type::getInt8Ty(ShortGlobalContext);
    Type *i64Ty = Type::getInt64Ty(ShortGlobalContext);
    switch (et) {
    case ElementType::Float32:
        return Builder.CreateFPExt(typedLoad(ptr, Type::getFloatTy(ShortGlobalContext)), f64Ty());
    case ElementType::Float64:
        return typedLoad(ptr, f64Ty());
    case ElementType::Float16:
        return Builder.CreateFPExt(typedLoad(ptr, Type::getHalfTy(ShortGlobalContext)), f64Ty());
    case ElementType::Int8:
        return Builder.CreateSExt(typedLoad(ptr, i8Ty), i32Ty());
    case ElementType::UInt8:
        return Builder.CreateZExt(typedLoad(ptr, i8Ty), i32Ty());
    case ElementType::Int32:
        return typedLoad(ptr, i32Ty());
    case ElementType::Int64:
        return Builder.CreateTrunc(typedLoad(ptr, i64Ty), i32Ty());
    case ElementType::Bool:
        return Builder.CreateZExt(
            Builder.CreateICmpNE(typedLoad(ptr, i8Ty), ConstantInt::get(i8Ty, 0)), i32Ty());
    default:
        return ConstantInt::get(i32Ty(), 0);
    }
}

Value *IR_Generator::get_expression() {
    Value *v = ret;
    if (load_variable) {
        if (load_tensor) {
            v = loadTypedTensorElement(v, load_tensor_element_type);
            load_tensor = false;
        } else {
            Value *ld = typedLoad(v, parseValueType(load_type, load_composite_name));
            if (load_type != ShortType::Composite) {
                if (auto *li = dyn_cast<LoadInst>(ld)) {
                    attachTBAAMetadata(li, load_type, load_is_array);
                }
            }
            v = ld;
        }
        ret_type = load_type;
        load_variable = 0;
        load_is_array = false;
    }
    is_condition = 0;
    is_expression = 1;
    return v;
}

Value *IR_Generator::get_condition() {
    Value *v = ret;
    if (load_variable) {
        if (load_tensor) {
            v = loadTypedTensorElement(v, load_tensor_element_type);
            load_tensor = false;
        } else {
            Value *ld = typedLoad(v, parseType(load_type));
            if (auto *li = dyn_cast<LoadInst>(ld)) {
                attachTBAAMetadata(li, load_type, load_is_array);
            }
            v = ld;
        }
        ret_type = load_type;
        load_variable = 0;
        load_is_array = false;
    }
    v = asBool(v);
    is_condition = 1;
    is_expression = 0;
    return v;
}

IR_Generator::StaticIntInterval IR_Generator::evaluateStaticIntInterval(AST_EXPRESSION_RULE *expr) const {
    return evaluateStaticIntIntervalWith(expr, static_int_intervals);
}

void IR_Generator::invalidateGlobalIntIntervals() {
    for (const auto &g : global_scalar_types) {
        static_int_intervals.erase(g.first);
    }
}

IR_Generator::StaticIntInterval IR_Generator::evaluateStaticIntIntervalWith(
    AST_EXPRESSION_RULE *expr,
    const std::map<std::string, StaticIntInterval> &intervals) const {
    if (!expr) return {};
    if (auto *lit = dynamic_cast<AST_LITERAL *>(expr)) {
        return {true, static_cast<std::int64_t>(lit->int_literal), static_cast<std::int64_t>(lit->int_literal)};
    }
    if (auto *b = dynamic_cast<AST_BOOL_LITERAL *>(expr)) {
        const std::int64_t val = b->value ? 1 : 0;
        return {true, val, val};
    }
    if (auto *var = dynamic_cast<AST_SIMPLE_VARIABLE *>(expr)) {
        if (variableType(var->variable_name, false) != ShortType::Int &&
            variableType(var->variable_name, false) != ShortType::Boolean) {
            return {};
        }
        const auto found = intervals.find(var->variable_name);
        if (found != intervals.end()) return found->second;
        return {};
    }
    if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        if (un->op == UMINUS) {
            const auto sub = evaluateStaticIntIntervalWith(un->expression, intervals);
            if (sub.known && sub.lo > static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::min())) {
                return {true, -sub.hi, -sub.lo};
            }
        }
        return {};
    }
    if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        const auto L = evaluateStaticIntIntervalWith(bin->left, intervals);
        const auto R = evaluateStaticIntIntervalWith(bin->right, intervals);
        if (!L.known || !R.known) return {};
        constexpr std::int64_t kMin = std::numeric_limits<std::int32_t>::min();
        constexpr std::int64_t kMax = std::numeric_limits<std::int32_t>::max();
        if (bin->op == PLUS) {
            const std::int64_t lo = L.lo + R.lo;
            const std::int64_t hi = L.hi + R.hi;
            if (lo >= kMin && hi <= kMax) return {true, lo, hi};
        } else if (bin->op == MINUS) {
            const std::int64_t lo = L.lo - R.hi;
            const std::int64_t hi = L.hi - R.lo;
            if (lo >= kMin && hi <= kMax) return {true, lo, hi};
        } else if (bin->op == MULTIPLY) {
            if (L.lo >= -65536 && L.hi <= 65536 && R.lo >= -65536 && R.hi <= 65536) {
                const std::int64_t p1 = L.lo * R.lo;
                const std::int64_t p2 = L.lo * R.hi;
                const std::int64_t p3 = L.hi * R.lo;
                const std::int64_t p4 = L.hi * R.hi;
                const std::int64_t lo = std::min(std::min(p1, p2), std::min(p3, p4));
                const std::int64_t hi = std::max(std::max(p1, p2), std::max(p3, p4));
                if (lo >= kMin && hi <= kMax) return {true, lo, hi};
            }
        }
        return {};
    }
    return {};
}

bool IR_Generator::isPureHelperFunction(const std::string &name) const {
    return pure_helper_functions.count(name) > 0;
}

void IR_Generator::analyzePureHelperFunctions(AST_FUNCTION_LIST_RULE *functions) {
    if (!functions)
        return;

    struct FnPurityInfo {
        std::string name;
        bool locally_pure = true;
        std::set<std::string> callees;
    };

    std::vector<FnPurityInfo> infos;
    for (AST_FUNCTION_RULE *fn : functions->functions) {
        if (!fn || !fn->function_name || !fn->block_statement)
            continue;
        FnPurityInfo info;
        info.name = fn->function_name;

        std::set<std::string> local_vars;
        if (fn->parameters) {
            for (const auto &p : fn->parameters->typed_scalars)
                local_vars.insert(p.name);
            for (const auto &a : fn->parameters->typed_arrays)
                local_vars.insert(a.name);
        }

        std::function<void(AST_EXPRESSION_RULE *)> scanExpr = [&](AST_EXPRESSION_RULE *e) {
            if (!e)
                return;
            if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(e)) {
                scanExpr(un->expression);
            } else if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(e)) {
                scanExpr(bin->left);
                scanExpr(bin->right);
            } else if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(e)) {
                if (av->tensor_element)
                    info.locally_pure = false;
                scanExpr(av->index);
            } else if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(e)) {
                info.callees.insert(call->function_name);
                for (auto *arg : call->arguments)
                    scanExpr(arg);
            }
        };

        std::function<void(AST_STATEMENT_RULE *, std::set<std::string>)> scanStmt =
            [&](AST_STATEMENT_RULE *s, std::set<std::string> scope_locals) {
                if (!s || !info.locally_pure)
                    return;
                if (auto *decl = dynamic_cast<AST_DATA_DECLARATION_BLOCK *>(s)) {
                    for (const auto &v : decl->typed_scalars)
                        scope_locals.insert(v.name);
                    for (const auto &a : decl->typed_arrays)
                        scope_locals.insert(a.name);
                    return;
                }
                if (auto *blk = dynamic_cast<AST_STATEMENTS_BLOCK *>(s)) {
                    std::set<std::string> child_locals = scope_locals;
                    for (auto *st : blk->statements) {
                        if (auto *d = dynamic_cast<AST_DATA_DECLARATION_BLOCK *>(st)) {
                            for (const auto &v : d->typed_scalars)
                                child_locals.insert(v.name);
                            for (const auto &a : d->typed_arrays)
                                child_locals.insert(a.name);
                        } else {
                            scanStmt(st, child_locals);
                        }
                    }
                    return;
                }
                if (auto *assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(s)) {
                    scanExpr(assign->expression);
                    if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(assign->variable)) {
                        if (scope_locals.count(sv->variable_name) == 0)
                            info.locally_pure = false;
                    } else if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(assign->variable)) {
                        scanExpr(av->index);
                        if (av->tensor_element || scope_locals.count(av->array_name) == 0)
                            info.locally_pure = false;
                    } else {
                        info.locally_pure = false;
                    }
                    return;
                }
                if (auto *if_s = dynamic_cast<AST_IF_STATEMENT *>(s)) {
                    scanExpr(if_s->condition);
                    scanStmt(if_s->if_block, scope_locals);
                    return;
                }
                if (auto *ife_s = dynamic_cast<AST_IF_ELSE_STATEMENT *>(s)) {
                    scanExpr(ife_s->condition);
                    scanStmt(ife_s->if_block, scope_locals);
                    scanStmt(ife_s->else_block, scope_locals);
                    return;
                }
                if (auto *for_s = dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(s)) {
                    scanExpr(for_s->from);
                    scanExpr(for_s->step);
                    scanExpr(for_s->to);
                    if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(for_s->variable)) {
                        if (scope_locals.count(sv->variable_name) == 0)
                            info.locally_pure = false;
                    } else {
                        info.locally_pure = false;
                    }
                    scanStmt(for_s->for_block, scope_locals);
                    return;
                }
                if (auto *while_s = dynamic_cast<AST_WHILE_LOOP_STATEMENT_RULE *>(s)) {
                    scanExpr(while_s->condition);
                    scanStmt(while_s->while_block, scope_locals);
                    return;
                }
                if (auto *ret_s = dynamic_cast<AST_RETURN_STATEMENT *>(s)) {
                    scanExpr(ret_s->expression);
                    return;
                }
                if (auto *expr_s = dynamic_cast<AST_EXPRESSION_STATEMENT_RULE *>(s)) {
                    scanExpr(expr_s->expression);
                    return;
                }
                if (auto *call_s = dynamic_cast<AST_FUNCTION_CALL_RULE *>(s)) {
                    info.callees.insert(call_s->function_name);
                    if (call_s->parameters) {
                        for (auto *arg : call_s->parameters->variables)
                            scanExpr(arg);
                    }
                    return;
                }
                if (dynamic_cast<AST_BREAK *>(s) != nullptr ||
                    dynamic_cast<AST_CONTINUE *>(s) != nullptr) {
                    return;
                }
                // Any I/O, goto, label, or AI runtime statement is treated as impure.
                info.locally_pure = false;
            };

        scanStmt(fn->block_statement, local_vars);
        infos.push_back(std::move(info));
    }

    // Fixed-point propagation: start with locally pure functions and prune any calling non-pure
    // functions.
    std::set<std::string> candidate_pure = pure_helper_functions;
    for (const auto &info : infos) {
        if (info.locally_pure)
            candidate_pure.insert(info.name);
        else
            candidate_pure.erase(info.name);
    }
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto &info : infos) {
            if (candidate_pure.count(info.name) == 0)
                continue;
            for (const std::string &callee : info.callees) {
                if (candidate_pure.count(callee) == 0) {
                    candidate_pure.erase(info.name);
                    changed = true;
                    break;
                }
            }
        }
    }
    pure_helper_functions = std::move(candidate_pure);
}

bool IR_Generator::expressionContainsCall(AST_EXPRESSION_RULE *expr) const {
    if (!expr) return false;
    if (dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(expr) != nullptr) return true;
    if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        return expressionContainsCall(un->expression);
    }
    if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        return expressionContainsCall(bin->left) || expressionContainsCall(bin->right);
    }
    if (auto *arr = dynamic_cast<AST_ARRAY_VARIABLE *>(expr)) {
        return expressionContainsCall(arr->index);
    }
    return false;
}

bool IR_Generator::expressionContainsImpureCall(AST_EXPRESSION_RULE *expr) const {
    if (!expr)
        return false;
    if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(expr)) {
        if (!isPureHelperFunction(call->function_name))
            return true;
        for (auto *arg : call->arguments) {
            if (expressionContainsImpureCall(arg))
                return true;
        }
        return false;
    }
    if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        return expressionContainsImpureCall(un->expression);
    }
    if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        return expressionContainsImpureCall(bin->left) || expressionContainsImpureCall(bin->right);
    }
    if (auto *arr = dynamic_cast<AST_ARRAY_VARIABLE *>(expr)) {
        return expressionContainsImpureCall(arr->index);
    }
    return false;
}

bool IR_Generator::expressionContainsArray(AST_EXPRESSION_RULE *expr) const {
    if (!expr) return false;
    if (dynamic_cast<AST_ARRAY_VARIABLE *>(expr) != nullptr) return true;
    if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        return expressionContainsArray(un->expression);
    }
    if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        return expressionContainsArray(bin->left) || expressionContainsArray(bin->right);
    }
    if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(expr)) {
        for (auto *arg : call->arguments) {
            if (expressionContainsArray(arg)) return true;
        }
    }
    return false;
}

bool IR_Generator::expressionArraysStaticallyInBounds(
    AST_EXPRESSION_RULE *expr,
    const std::map<std::string, StaticIntInterval> &intervals) const {
    if (!expr) return true;
    if (auto *arr = dynamic_cast<AST_ARRAY_VARIABLE *>(expr)) {
        if (arr->tensor_element) return false;
        if (!expressionArraysStaticallyInBounds(arr->index, intervals)) return false;
        const auto idx = evaluateStaticIntIntervalWith(arr->index, intervals);
        if (!idx.known || idx.lo < 0) return false;
        Value *ptr = symbol_table_obj.return_locals(arr->array_name);
        GlobalVariable *gv = module ? module->getNamedGlobal(arr->array_name) : nullptr;
        Type *stored_type = nullptr;
        if (auto *alloca = dyn_cast_or_null<AllocaInst>(ptr)) stored_type = alloca->getAllocatedType();
        else if (gv != nullptr) stored_type = gv->getValueType();
        auto *arr_ty = dyn_cast_or_null<ArrayType>(stored_type);
        if (!arr_ty) return false;
        return idx.hi < static_cast<std::int64_t>(arr_ty->getNumElements());
    }
    if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        return expressionArraysStaticallyInBounds(un->expression, intervals);
    }
    if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        return expressionArraysStaticallyInBounds(bin->left, intervals) &&
               expressionArraysStaticallyInBounds(bin->right, intervals);
    }
    if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(expr)) {
        for (auto *arg : call->arguments) {
            if (!expressionArraysStaticallyInBounds(arg, intervals)) return false;
        }
    }
    return true;
}

bool IR_Generator::expressionReferencesVar(AST_EXPRESSION_RULE *expr, const std::string &var_name) const {
    if (!expr) return false;
    if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(expr)) {
        return sv->variable_name == var_name;
    }
    if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(expr)) {
        return av->array_name == var_name || expressionReferencesVar(av->index, var_name);
    }
    if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        return expressionReferencesVar(un->expression, var_name);
    }
    if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        return expressionReferencesVar(bin->left, var_name) || expressionReferencesVar(bin->right, var_name);
    }
    if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(expr)) {
        for (auto *arg : call->arguments) {
            if (expressionReferencesVar(arg, var_name)) return true;
        }
    }
    return false;
}

void IR_Generator::collectModifiedScalars(AST_STATEMENT_RULE *stmt,
                                          std::vector<std::string> &modified,
                                          bool &has_unknown_effects) const {
    if (!stmt) return;
    if (auto *blk = dynamic_cast<AST_STATEMENTS_BLOCK *>(stmt)) {
        for (auto *child : blk->statements) {
            collectModifiedScalars(child, modified, has_unknown_effects);
        }
        return;
    }
    if (auto *assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(stmt)) {
        if (expressionContainsImpureCall(assign->expression))
            has_unknown_effects = true;
        if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(assign->variable)) {
            modified.push_back(sv->variable_name);
        } else if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(assign->variable)) {
            if (expressionContainsImpureCall(av->index))
                has_unknown_effects = true;
        }
        return;
    }
    if (auto *read_stmt = dynamic_cast<AST_READ_RULE *>(stmt)) {
        for (auto *v : read_stmt->variables) {
            if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(v)) {
                modified.push_back(sv->variable_name);
            }
        }
        return;
    }
    if (auto *if_stmt = dynamic_cast<AST_IF_STATEMENT *>(stmt)) {
        if (expressionContainsImpureCall(if_stmt->condition))
            has_unknown_effects = true;
        collectModifiedScalars(if_stmt->if_block, modified, has_unknown_effects);
        return;
    }
    if (auto *ifelse_stmt = dynamic_cast<AST_IF_ELSE_STATEMENT *>(stmt)) {
        if (expressionContainsImpureCall(ifelse_stmt->condition))
            has_unknown_effects = true;
        collectModifiedScalars(ifelse_stmt->if_block, modified, has_unknown_effects);
        collectModifiedScalars(ifelse_stmt->else_block, modified, has_unknown_effects);
        return;
    }
    if (auto *for_stmt = dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(stmt)) {
        if (expressionContainsImpureCall(for_stmt->from) ||
            expressionContainsImpureCall(for_stmt->step) ||
            expressionContainsImpureCall(for_stmt->to)) {
            has_unknown_effects = true;
        }
        if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(for_stmt->variable)) {
            modified.push_back(sv->variable_name);
        }
        collectModifiedScalars(for_stmt->for_block, modified, has_unknown_effects);
        return;
    }
    if (auto *while_stmt = dynamic_cast<AST_WHILE_LOOP_STATEMENT_RULE *>(stmt)) {
        if (expressionContainsImpureCall(while_stmt->condition))
            has_unknown_effects = true;
        collectModifiedScalars(while_stmt->while_block, modified, has_unknown_effects);
        return;
    }
    if (auto *call_stmt = dynamic_cast<AST_FUNCTION_CALL_RULE *>(stmt)) {
        if (!isPureHelperFunction(call_stmt->function_name)) {
            has_unknown_effects = true;
        } else if (call_stmt->parameters) {
            for (auto *arg : call_stmt->parameters->variables) {
                if (expressionContainsImpureCall(arg))
                    has_unknown_effects = true;
            }
        }
        return;
    }
    if (dynamic_cast<AST_GOTO_STATEMENT_RULE *>(stmt) != nullptr ||
        dynamic_cast<AST_LABEL_RULE *>(stmt) != nullptr) {
        has_unknown_effects = true;
        return;
    }
    if (auto *expr_stmt = dynamic_cast<AST_EXPRESSION_STATEMENT_RULE *>(stmt)) {
        if (expressionContainsImpureCall(expr_stmt->expression))
            has_unknown_effects = true;
        return;
    }
    if (auto *print_stmt = dynamic_cast<AST_PRINT_RULE *>(stmt)) {
        for (const auto &item : print_stmt->printables) {
            if (item.expression && expressionContainsImpureCall(item.expression)) {
                has_unknown_effects = true;
            }
        }
        return;
    }
}

void IR_Generator::refineIntervalFromCondition(AST_EXPRESSION_RULE *cond, bool branch_taken) {
    auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(cond);
    if (!bin) return;
    auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(bin->left);
    if (!sv || variableType(sv->variable_name, false) != ShortType::Int) return;
    const auto rhs = evaluateStaticIntInterval(bin->right);
    if (!rhs.known || rhs.lo != rhs.hi) return;
    const std::int64_t c = rhs.lo;
    constexpr std::int64_t kMin = std::numeric_limits<std::int32_t>::min();
    constexpr std::int64_t kMax = std::numeric_limits<std::int32_t>::max();
    StaticIntInterval cur = {true, kMin, kMax};
    const auto found = static_int_intervals.find(sv->variable_name);
    if (found != static_int_intervals.end() && found->second.known) {
        cur = found->second;
    }
    int effective_op = bin->op;
    if (!branch_taken) {
        switch (bin->op) {
            case LESS: effective_op = GREATER_OR_EQUAL; break;
            case LESS_OR_EQUAL: effective_op = GREATER; break;
            case GREATER: effective_op = LESS_OR_EQUAL; break;
            case GREATER_OR_EQUAL: effective_op = LESS; break;
            case EQUAL: return;
            case NOT_EQUAL: effective_op = EQUAL; break;
            default: return;
        }
    }
    switch (effective_op) {
        case LESS:
            if (c > kMin) cur.hi = std::min(cur.hi, c - 1);
            break;
        case LESS_OR_EQUAL:
            cur.hi = std::min(cur.hi, c);
            break;
        case GREATER:
            if (c < kMax) cur.lo = std::max(cur.lo, c + 1);
            break;
        case GREATER_OR_EQUAL:
            cur.lo = std::max(cur.lo, c);
            break;
        case EQUAL:
            cur.lo = std::max(cur.lo, c);
            cur.hi = std::min(cur.hi, c);
            break;
        default:
            return;
    }
    if (cur.lo <= cur.hi) {
        static_int_intervals[sv->variable_name] = cur;
    }
}

void IR_Generator::promoteConstantGlobalArrays() {
    if (!module || !main_function || main_function->empty()) return;
    BasicBlock &entry_bb = main_function->getEntryBlock();
    for (GlobalVariable &gv : module->globals()) {
        if (!gv.hasInternalLinkage() || gv.isConstant() || !gv.hasInitializer()) continue;
        if (!isa<ConstantAggregateZero>(gv.getInitializer())) continue;
        auto *arr_ty = dyn_cast<ArrayType>(gv.getValueType());
        if (!arr_ty) continue;
        if (arr_ty->getNumElements() == 0 || arr_ty->getNumElements() > 65536)
            continue;
        const std::string name = gv.getName().str();
        if (name.rfind("__sh.", 0) == 0 || name.rfind("shorthand_ai_", 0) == 0) continue;

        bool can_promote = true;
        std::set<Instruction *> entry_stores_set;

        for (User *u : gv.users()) {
            if (isa<LoadInst>(u)) {
                continue;
            } else if (auto *st = dyn_cast<StoreInst>(u)) {
                if (st->getPointerOperand() == &gv &&
                    st->getValueOperand() != &gv &&
                    st->getParent() == &entry_bb &&
                    isa<Constant>(st->getValueOperand())) {
                    entry_stores_set.insert(st);
                    continue;
                }
                can_promote = false;
                break;
            } else if (auto *gep = dyn_cast<GetElementPtrInst>(u)) {
                if (gep->getNumIndices() != 2) { can_promote = false; break; }
                auto idx_it = gep->idx_begin();
                auto *c0 = dyn_cast<ConstantInt>(idx_it->get());
                ++idx_it;
                auto *c1 = dyn_cast<ConstantInt>(idx_it->get());
                for (User *gu : gep->users()) {
                    if (isa<LoadInst>(gu)) continue;
                    if (auto *st = dyn_cast<StoreInst>(gu)) {
                        if (st->getPointerOperand() == gep &&
                            st->getValueOperand() != gep &&
                            st->getParent() == &entry_bb &&
                            c0 && c0->isZero() && c1 &&
                            c1->getSExtValue() >= 0 &&
                            static_cast<std::uint64_t>(c1->getSExtValue()) < arr_ty->getNumElements() &&
                            isa<Constant>(st->getValueOperand())) {
                            entry_stores_set.insert(st);
                            continue;
                        }
                    }
                    can_promote = false;
                    break;
                }
            } else if (auto *ce = dyn_cast<ConstantExpr>(u)) {
                if (ce->getOpcode() != Instruction::GetElementPtr || ce->getNumOperands() != 3) {
                    can_promote = false;
                    break;
                }
                auto *c0 = dyn_cast<ConstantInt>(ce->getOperand(1));
                auto *c1 = dyn_cast<ConstantInt>(ce->getOperand(2));
                for (User *cu : ce->users()) {
                    if (isa<LoadInst>(cu)) continue;
                    if (auto *st = dyn_cast<StoreInst>(cu)) {
                        if (st->getPointerOperand() == ce &&
                            st->getValueOperand() != ce &&
                            st->getParent() == &entry_bb &&
                            c0 && c0->isZero() && c1 &&
                            c1->getSExtValue() >= 0 &&
                            static_cast<std::uint64_t>(c1->getSExtValue()) < arr_ty->getNumElements() &&
                            isa<Constant>(st->getValueOperand())) {
                            entry_stores_set.insert(st);
                            continue;
                        }
                    }
                    can_promote = false;
                    break;
                }
            } else {
                can_promote = false;
                break;
            }
            if (!can_promote) break;
        }

        if (!can_promote || entry_stores_set.empty()) continue;

        // Verify that no load from gv occurs in entry_bb before the last store to gv.
        std::size_t seen_stores = 0;
        for (Instruction &inst : entry_bb) {
            if (entry_stores_set.count(&inst)) {
                ++seen_stores;
            } else if (auto *ld = dyn_cast<LoadInst>(&inst)) {
                Value *ptr = ld->getPointerOperand();
                while (auto *gep_op = dyn_cast<GEPOperator>(ptr)) {
                    ptr = gep_op->getPointerOperand();
                }
                ptr = ptr->stripPointerCasts();
                if (ptr == &gv && seen_stores < entry_stores_set.size()) {
                    can_promote = false;
                    break;
                }
            } else if (auto *call = dyn_cast<CallInst>(&inst)) {
                if (seen_stores < entry_stores_set.size()) {
                    Function *callee = call->getCalledFunction();
                    if (!callee || !callee->isDeclaration()) {
                        can_promote = false;
                        break;
                    }
                }
            }
        }
        if (!can_promote) continue;

        Type *elem_ty = arr_ty->getElementType();
        std::vector<Constant *> elems(arr_ty->getNumElements(), Constant::getNullValue(elem_ty));
        std::vector<StoreInst *> stores_to_erase;
        for (Instruction &inst : entry_bb) {
            if (!entry_stores_set.count(&inst)) continue;
            auto *st = cast<StoreInst>(&inst);
            Value *ptr = st->getPointerOperand();
            std::int64_t idx = -1;
            if (ptr == &gv) {
                idx = 0;
            } else if (auto *gep = dyn_cast<GetElementPtrInst>(ptr)) {
                auto it = gep->idx_begin();
                ++it;
                idx = cast<ConstantInt>(it->get())->getSExtValue();
            } else if (auto *ce = dyn_cast<ConstantExpr>(ptr)) {
                idx = cast<ConstantInt>(ce->getOperand(2))->getSExtValue();
            }
            if (idx >= 0 && static_cast<std::uint64_t>(idx) < elems.size()) {
                elems[static_cast<std::size_t>(idx)] = cast<Constant>(st->getValueOperand());
                stores_to_erase.push_back(st);
            }
        }

        gv.setInitializer(ConstantArray::get(arr_ty, elems));
        gv.setConstant(true);
        gv.setUnnamedAddr(GlobalValue::UnnamedAddr::Local);
        gv.setAlignment(MaybeAlign(64));

        for (StoreInst *st : stores_to_erase) {
            Value *ptr = st->getPointerOperand();
            st->eraseFromParent();
            if (auto *gep = dyn_cast<GetElementPtrInst>(ptr)) {
                if (gep->use_empty()) gep->eraseFromParent();
            }
        }
    }
}

FunctionCallee IR_Generator::inputByteReader() {
    auto *type = FunctionType::get(i32Ty(), {}, false);
    const char *reader_name = "__sh_read_byte";
    if (auto *existing = module->getFunction(reader_name))
        return existing;

#if defined(_WIN32)
    auto standard = module->getOrInsertFunction("getchar", type);
#else
    auto standard = module->getOrInsertFunction("getchar_unlocked", type);
#endif

    const bool use_unbuffered_or_veda =
#if defined(_WIN32)
        true;
#else
        specialize_veda_input;
#endif

    if (use_unbuffered_or_veda) {
        FunctionCallee underlying = standard;
        if (specialize_veda_input) {
            // Dots keep this private protocol outside the source identifier namespace.
            // A separately linked LTO provider can specialize the native libc access.
            // Standalone bitcode retains the original byte-reader semantics.
            const char *symbol = "sh.veda.getchar.v1";
            if (auto *existing_veda = module->getFunction(symbol)) {
                underlying = existing_veda;
            } else {
                auto *fallback =
                    Function::Create(type, GlobalValue::WeakAnyLinkage, symbol, module);
                IRBuilder<> builder(BasicBlock::Create(ShortGlobalContext, "entry", fallback));
                builder.CreateRet(builder.CreateCall(standard));
                underlying = fallback;
            }
        }

        if (!stdin_ungot) {
            stdin_ungot = module->getNamedGlobal("__sh_stdin_ungot");
            if (!stdin_ungot) {
                stdin_ungot =
                    new GlobalVariable(*module, i32Ty(), false, GlobalValue::InternalLinkage,
                                       ConstantInt::get(i32Ty(), -1, true), "__sh_stdin_ungot");
            }
        }

        Function *reader_fn =
            Function::Create(type, GlobalValue::InternalLinkage, reader_name, module);
        reader_fn->addFnAttr(Attribute::AlwaysInline);
        IRBuilder<> b(ShortGlobalContext);
        BasicBlock *entry_bb = BasicBlock::Create(ShortGlobalContext, "entry", reader_fn);
        BasicBlock *ungot_bb = BasicBlock::Create(ShortGlobalContext, "ungot_hit", reader_fn);
        BasicBlock *read_bb = BasicBlock::Create(ShortGlobalContext, "read_underlying", reader_fn);

        b.SetInsertPoint(entry_bb);
        Value *saved = b.CreateLoad(i32Ty(), stdin_ungot, "saved");
        Value *has_saved = b.CreateICmpSGE(saved, ConstantInt::get(i32Ty(), 0, true), "has_saved");
        createWeightedCondBr(b, has_saved, ungot_bb, read_bb, 1, 100);

        b.SetInsertPoint(ungot_bb);
        b.CreateStore(ConstantInt::get(i32Ty(), -1, true), stdin_ungot);
        b.CreateRet(saved);

        b.SetInsertPoint(read_bb);
        b.CreateRet(b.CreateCall(underlying, {}, "ch"));
        return reader_fn;
    }

#if !defined(_WIN32)
    Type *i8_ty = Type::getInt8Ty(ShortGlobalContext);
    constexpr std::uint64_t kStdinBufSize = 8192;
    ArrayType *buf_arr_ty = ArrayType::get(i8_ty, kStdinBufSize);
    GlobalVariable *buf_gv = new GlobalVariable(
        *module, buf_arr_ty, false, GlobalValue::InternalLinkage,
        ConstantAggregateZero::get(buf_arr_ty), "__sh_stdin_buf");
    buf_gv->setAlignment(MaybeAlign(64));
    GlobalVariable *pos_gv = new GlobalVariable(
        *module, i32Ty(), false, GlobalValue::InternalLinkage,
        ConstantInt::get(i32Ty(), 0, true), "__sh_stdin_pos");
    GlobalVariable *len_gv = new GlobalVariable(
        *module, i32Ty(), false, GlobalValue::InternalLinkage,
        ConstantInt::get(i32Ty(), 0, true), "__sh_stdin_len");

    stdin_buffer = buf_gv;
    stdin_position = pos_gv;
    stdin_length = len_gv;
    FunctionType *read_type = FunctionType::get(i64Ty(), {i32Ty(), i8PtrTy(), i64Ty()}, false);
    FunctionCallee posix_read = module->getOrInsertFunction("read", read_type);

    Function *reader_fn = Function::Create(type, GlobalValue::InternalLinkage, reader_name, module);
    reader_fn->addFnAttr(Attribute::AlwaysInline);
    IRBuilder<> b(ShortGlobalContext);
    BasicBlock *entry_bb = BasicBlock::Create(ShortGlobalContext, "entry", reader_fn);
    BasicBlock *hit_bb = BasicBlock::Create(ShortGlobalContext, "hit", reader_fn);
    BasicBlock *refill_bb = BasicBlock::Create(ShortGlobalContext, "refill", reader_fn);
    BasicBlock *err_check_bb = BasicBlock::Create(ShortGlobalContext, "err_check", reader_fn);
    BasicBlock *eof_bb = BasicBlock::Create(ShortGlobalContext, "eof", reader_fn);
    BasicBlock *ok_bb = BasicBlock::Create(ShortGlobalContext, "ok", reader_fn);

    b.SetInsertPoint(entry_bb);
    Value *pos = b.CreateLoad(i32Ty(), pos_gv, "pos");
    Value *len = b.CreateLoad(i32Ty(), len_gv, "len");
    Value *has_byte = b.CreateICmpSLT(pos, len, "has_byte");
    createWeightedCondBr(b, has_byte, hit_bb, refill_bb, 10000, 1);

    b.SetInsertPoint(hit_bb);
    Value *byte_ptr = b.CreateInBoundsGEP(buf_arr_ty, buf_gv, {ConstantInt::get(i32Ty(), 0, true), pos}, "byte_ptr");
    Value *ch = b.CreateLoad(i8_ty, byte_ptr, "ch");
    b.CreateStore(b.CreateAdd(pos, ConstantInt::get(i32Ty(), 1, true), "next_pos"), pos_gv);
    b.CreateRet(b.CreateZExt(ch, i32Ty(), "ch_i32"));

    b.SetInsertPoint(refill_bb);
    Value *buf_base = b.CreateInBoundsGEP(buf_arr_ty, buf_gv, {ConstantInt::get(i32Ty(), 0, true), ConstantInt::get(i32Ty(), 0, true)}, "buf_base");
    Value *n_read = b.CreateCall(posix_read, {
        ConstantInt::get(i32Ty(), 0, true),
        buf_base,
        ConstantInt::get(i64Ty(), kStdinBufSize, false)
    }, "n_read");
    Value *got_bytes = b.CreateICmpSGT(n_read, ConstantInt::get(i64Ty(), 0, true), "got_bytes");
    createWeightedCondBr(b, got_bytes, ok_bb, err_check_bb, 10000, 1);

    b.SetInsertPoint(err_check_bb);
    Value *is_err = b.CreateICmpSLT(n_read, ConstantInt::get(i64Ty(), 0, true), "is_err");
    BasicBlock *eintr_bb = BasicBlock::Create(ShortGlobalContext, "eintr_check", reader_fn);
    b.CreateCondBr(is_err, eintr_bb, eof_bb);

    b.SetInsertPoint(eintr_bb);
    Value *err_val = emitPosixErrnoLoad(b, module);
    Value *is_eintr = b.CreateICmpEQ(err_val, ConstantInt::get(i32Ty(), EINTR, true), "is_eintr");
    b.CreateCondBr(is_eintr, refill_bb, eof_bb);

    b.SetInsertPoint(eof_bb);
    b.CreateRet(ConstantInt::get(i32Ty(), -1, true));

    b.SetInsertPoint(ok_bb);
    Value *n_i32 = b.CreateTrunc(n_read, i32Ty(), "n_i32");
    b.CreateStore(n_i32, len_gv);
    b.CreateStore(ConstantInt::get(i32Ty(), 1, true), pos_gv);
    Value *first_ch = b.CreateLoad(i8_ty, buf_base, "first_ch");
    b.CreateRet(b.CreateZExt(first_ch, i32Ty(), "first_ch_i32"));
    return reader_fn;
#else
    return standard;
#endif
}

FunctionCallee IR_Generator::inputByteUnreader() {
    // Ensure inputByteReader has initialized stdin_position / stdin_ungot first.
    inputByteReader();
    auto *type = FunctionType::get(voidTy(), {i32Ty()}, false);
    const char *unreader_name = "__sh_unread_byte";
    if (auto *existing = module->getFunction(unreader_name))
        return existing;

    Function *unreader_fn =
        Function::Create(type, GlobalValue::InternalLinkage, unreader_name, module);
    unreader_fn->addFnAttr(Attribute::AlwaysInline);
    Argument *ch_arg = unreader_fn->getArg(0);
    ch_arg->setName("ch");

    IRBuilder<> b(ShortGlobalContext);
    BasicBlock *entry_bb = BasicBlock::Create(ShortGlobalContext, "entry", unreader_fn);
    BasicBlock *push_bb = BasicBlock::Create(ShortGlobalContext, "push", unreader_fn);
    BasicBlock *done_bb = BasicBlock::Create(ShortGlobalContext, "done", unreader_fn);

    b.SetInsertPoint(entry_bb);
    Value *valid = b.CreateICmpSGE(ch_arg, ConstantInt::get(i32Ty(), 0, true), "valid");
    b.CreateCondBr(valid, push_bb, done_bb);

    b.SetInsertPoint(push_bb);
    if (stdin_position != nullptr) {
        Value *pos = b.CreateLoad(i32Ty(), stdin_position, "pos");
        Value *can_step_back =
            b.CreateICmpSGT(pos, ConstantInt::get(i32Ty(), 0, true), "can_step_back");
        Value *prev_pos = b.CreateSub(pos, ConstantInt::get(i32Ty(), 1, true), "prev_pos");
        b.CreateStore(b.CreateSelect(can_step_back, prev_pos, pos), stdin_position);
    } else if (stdin_ungot != nullptr) {
        b.CreateStore(ch_arg, stdin_ungot);
    }
    b.CreateBr(done_bb);

    b.SetInsertPoint(done_bb);
    b.CreateRetVoid();
    return unreader_fn;
}

Function *IR_Generator::ensureFastReadI32() {
    if (!module) return nullptr;
    if (Function *existing = module->getFunction("__sh_read_i32")) return existing;

    FunctionType *fn_type = FunctionType::get(i32Ty(), {}, false);
    Function *reader_fn =
        Function::Create(fn_type, GlobalValue::InternalLinkage, "__sh_read_i32", module);

    FunctionCallee getchar_fn = inputByteReader();
    FunctionCallee unreader_fn = inputByteUnreader();
    Function *trap_fn = ensureTrapFail();

    IRBuilder<> b(ShortGlobalContext);
    BasicBlock *entry_bb = BasicBlock::Create(ShortGlobalContext, "entry", reader_fn);
    BasicBlock *ws_loop_bb = BasicBlock::Create(ShortGlobalContext, "ws_loop", reader_fn);
    BasicBlock *ws_check_bb = BasicBlock::Create(ShortGlobalContext, "ws_check", reader_fn);
    BasicBlock *sign_check_bb = BasicBlock::Create(ShortGlobalContext, "sign_check", reader_fn);
    BasicBlock *sign_adv_bb = BasicBlock::Create(ShortGlobalContext, "sign_adv", reader_fn);
    BasicBlock *digit_loop_bb = BasicBlock::Create(ShortGlobalContext, "digit_loop", reader_fn);
    BasicBlock *digit_body_bb = BasicBlock::Create(ShortGlobalContext, "digit_body", reader_fn);
    BasicBlock *digit_next_bb = BasicBlock::Create(ShortGlobalContext, "digit_next", reader_fn);
    BasicBlock *done_bb = BasicBlock::Create(ShortGlobalContext, "done", reader_fn);
    BasicBlock *ok_bb = BasicBlock::Create(ShortGlobalContext, "ok", reader_fn);
    BasicBlock *fail_bb = BasicBlock::Create(ShortGlobalContext, "fail", reader_fn);

    b.SetInsertPoint(entry_bb);
    AllocaInst *c_slot = b.CreateAlloca(i32Ty(), nullptr, "c_slot");
    AllocaInst *neg_slot = b.CreateAlloca(i1Ty(), nullptr, "neg_slot");
    AllocaInst *acc_slot = b.CreateAlloca(i64Ty(), nullptr, "acc_slot");
    AllocaInst *has_dig_slot = b.CreateAlloca(i1Ty(), nullptr, "has_dig_slot");
    b.CreateStore(ConstantInt::getFalse(ShortGlobalContext), neg_slot);
    b.CreateStore(ConstantInt::get(i64Ty(), 0, true), acc_slot);
    b.CreateStore(ConstantInt::getFalse(ShortGlobalContext), has_dig_slot);
    b.CreateBr(ws_loop_bb);

    b.SetInsertPoint(ws_loop_bb);
    Value *ch_ws = b.CreateCall(getchar_fn, {}, "ch_ws");
    b.CreateStore(ch_ws, c_slot);
    Value *is_eof = b.CreateICmpSLT(ch_ws, ConstantInt::get(i32Ty(), 0, true), "is_eof");
    createWeightedCondBr(b, is_eof, fail_bb, ws_check_bb, 1, 1000);

    b.SetInsertPoint(ws_check_bb);
    Value *ch_chk = b.CreateLoad(i32Ty(), c_slot, "ch_chk");
    Value *is_ws = emitIsAsciiWhitespace(b, ch_chk);
    createWeightedCondBr(b, is_ws, ws_loop_bb, sign_check_bb, 1, 10);

    b.SetInsertPoint(sign_check_bb);
    Value *ch_sgn = b.CreateLoad(i32Ty(), c_slot, "ch_sgn");
    Value *is_minus = b.CreateICmpEQ(ch_sgn, ConstantInt::get(i32Ty(), 45, true), "is_minus");
    Value *is_plus = b.CreateICmpEQ(ch_sgn, ConstantInt::get(i32Ty(), 43, true), "is_plus");
    b.CreateStore(is_minus, neg_slot);
    Value *has_sign = b.CreateOr(is_minus, is_plus, "has_sign");
    createWeightedCondBr(b, has_sign, sign_adv_bb, digit_loop_bb, 1, 20);

    b.SetInsertPoint(sign_adv_bb);
    Value *ch_after = b.CreateCall(getchar_fn, {}, "ch_after");
    b.CreateStore(ch_after, c_slot);
    b.CreateBr(digit_loop_bb);

    b.SetInsertPoint(digit_loop_bb);
    Value *ch_cur = b.CreateLoad(i32Ty(), c_slot, "ch_cur");
    Value *dig = b.CreateSub(ch_cur, ConstantInt::get(i32Ty(), 48, true), "dig");
    Value *is_dig = b.CreateICmpULT(dig, ConstantInt::get(i32Ty(), 10, false), "is_dig");
    createWeightedCondBr(b, is_dig, digit_body_bb, done_bb, 10, 1);

    b.SetInsertPoint(digit_body_bb);
    Value *dig64 = b.CreateZExt(dig, i64Ty(), "dig64");
    Value *acc_cur = b.CreateLoad(i64Ty(), acc_slot, "acc_cur");
    Value *acc_next =
        b.CreateAdd(b.CreateMul(acc_cur, ConstantInt::get(i64Ty(), 10, true)), dig64, "acc_next");
    Value *is_neg_cur = b.CreateLoad(i1Ty(), neg_slot, "is_neg_cur");
    Value *limit = b.CreateSelect(is_neg_cur, ConstantInt::get(i64Ty(), 2147483648LL, true),
                                  ConstantInt::get(i64Ty(), 2147483647LL, true), "limit");
    Value *overflow = b.CreateICmpSGT(acc_next, limit, "overflow");
    createWeightedCondBr(b, overflow, fail_bb, digit_next_bb, 1, 10000);

    b.SetInsertPoint(digit_next_bb);
    b.CreateStore(acc_next, acc_slot);
    b.CreateStore(ConstantInt::getTrue(ShortGlobalContext), has_dig_slot);
    Value *ch_next = b.CreateCall(getchar_fn, {}, "ch_next");
    b.CreateStore(ch_next, c_slot);
    b.CreateBr(digit_loop_bb);

    b.SetInsertPoint(done_bb);
    Value *has_digs = b.CreateLoad(i1Ty(), has_dig_slot, "has_digs");
    createWeightedCondBr(b, has_digs, ok_bb, fail_bb, 10000, 1);

    b.SetInsertPoint(ok_bb);
    Value *ch_stop = b.CreateLoad(i32Ty(), c_slot, "ch_stop");
    b.CreateCall(unreader_fn, {ch_stop});
    Value *acc_fin = b.CreateLoad(i64Ty(), acc_slot, "acc_fin");
    Value *is_neg_fin = b.CreateLoad(i1Ty(), neg_slot, "is_neg_fin");
    Value *neg_acc = b.CreateSub(ConstantInt::get(i64Ty(), 0, true), acc_fin, "neg_acc");
    Value *signed_val64 = b.CreateSelect(is_neg_fin, neg_acc, acc_fin, "signed_val64");
    Value *res_val = b.CreateTrunc(signed_val64, i32Ty(), "res_val");
    b.CreateRet(res_val);

    b.SetInsertPoint(fail_bb);
    emitTrapCall(b, trap_fn, diag::RuntimeInvalidState, "read failed to parse typed input");

    return reader_fn;
}

Function *IR_Generator::ensureFastReadF64() {
    if (!module) return nullptr;
    if (Function *existing = module->getFunction("__sh_read_f64")) return existing;

    ArrayType *pow10_arr_ty = ArrayType::get(f64Ty(), 10);
    GlobalVariable *pow10_gv = module->getNamedGlobal("__sh_pow10_table");
    if (!pow10_gv) {
        std::vector<Constant *> pow10_vals = {
            ConstantFP::get(f64Ty(), 1.0),
            ConstantFP::get(f64Ty(), 10.0),
            ConstantFP::get(f64Ty(), 100.0),
            ConstantFP::get(f64Ty(), 1000.0),
            ConstantFP::get(f64Ty(), 10000.0),
            ConstantFP::get(f64Ty(), 100000.0),
            ConstantFP::get(f64Ty(), 1000000.0),
            ConstantFP::get(f64Ty(), 10000000.0),
            ConstantFP::get(f64Ty(), 100000000.0),
            ConstantFP::get(f64Ty(), 1000000000.0)
        };
        pow10_gv = new GlobalVariable(
            *module, pow10_arr_ty, true, GlobalValue::PrivateLinkage,
            ConstantArray::get(pow10_arr_ty, pow10_vals), "__sh_pow10_table");
        pow10_gv->setUnnamedAddr(GlobalValue::UnnamedAddr::Global);
        pow10_gv->setAlignment(MaybeAlign(64));
    }

    FunctionType *fn_type = FunctionType::get(f64Ty(), {}, false);
    FunctionCallee getchar_fn = inputByteReader();
    FunctionCallee unreader_fn = inputByteUnreader();
    Function *trap_fn = ensureTrapFail();
    const bool has_fast_wrapper =
#if !defined(_WIN32)
        (!specialize_veda_input && stdin_buffer != nullptr);
#else
        false;
#endif

    Function *slow_fn = Function::Create(
        fn_type,
        GlobalValue::InternalLinkage,
        has_fast_wrapper ? "__sh_read_f64_slow" : "__sh_read_f64",
        module);
    if (has_fast_wrapper) {
        slow_fn->addFnAttr(Attribute::NoInline);
        slow_fn->addFnAttr(Attribute::Cold);
    }

    FunctionType *strtod_type = FunctionType::get(f64Ty(), {i8PtrTy(), ptrTy(i8PtrTy())}, false);
    FunctionCallee strtod_fn = module->getOrInsertFunction("strtod", strtod_type);
    FunctionType *malloc_type = FunctionType::get(i8PtrTy(), {i64Ty()}, false);
    FunctionCallee malloc_fn = module->getOrInsertFunction("malloc", malloc_type);
    FunctionType *realloc_type = FunctionType::get(i8PtrTy(), {i8PtrTy(), i64Ty()}, false);
    FunctionCallee realloc_fn = module->getOrInsertFunction("realloc", realloc_type);
    FunctionType *free_type = FunctionType::get(voidTy(), {i8PtrTy()}, false);
    FunctionCallee free_fn = module->getOrInsertFunction("free", free_type);

    Type *i8_ty = Type::getInt8Ty(ShortGlobalContext);
    constexpr std::uint64_t kStackBufSize = 64;
    ArrayType *buf_arr_ty = ArrayType::get(i8_ty, kStackBufSize);

    IRBuilder<> b(ShortGlobalContext);
    BasicBlock *entry_bb = BasicBlock::Create(ShortGlobalContext, "entry", slow_fn);
    BasicBlock *ws_loop_bb = BasicBlock::Create(ShortGlobalContext, "ws_loop", slow_fn);
    BasicBlock *ws_check_bb = BasicBlock::Create(ShortGlobalContext, "ws_check", slow_fn);
    BasicBlock *sign_check_bb = BasicBlock::Create(ShortGlobalContext, "sign_check", slow_fn);
    BasicBlock *sign_adv_bb = BasicBlock::Create(ShortGlobalContext, "sign_adv", slow_fn);
    BasicBlock *parse_loop_bb = BasicBlock::Create(ShortGlobalContext, "parse_loop", slow_fn);
    BasicBlock *buf_ensure_bb = BasicBlock::Create(ShortGlobalContext, "buf_ensure", slow_fn);
    BasicBlock *buf_grow_bb = BasicBlock::Create(ShortGlobalContext, "buf_grow", slow_fn);
    BasicBlock *grow_malloc_bb = BasicBlock::Create(ShortGlobalContext, "grow_malloc", slow_fn);
    BasicBlock *grow_malloc_ok_bb =
        BasicBlock::Create(ShortGlobalContext, "grow_malloc_ok", slow_fn);
    BasicBlock *grow_realloc_bb = BasicBlock::Create(ShortGlobalContext, "grow_realloc", slow_fn);
    BasicBlock *grow_realloc_ok_bb =
        BasicBlock::Create(ShortGlobalContext, "grow_realloc_ok", slow_fn);
    BasicBlock *grow_realloc_fail_bb =
        BasicBlock::Create(ShortGlobalContext, "grow_realloc_fail", slow_fn);
    BasicBlock *alloc_fail_bb = BasicBlock::Create(ShortGlobalContext, "alloc_fail", slow_fn);
    BasicBlock *char_dispatch_bb = BasicBlock::Create(ShortGlobalContext, "char_dispatch", slow_fn);
    BasicBlock *digit_bb = BasicBlock::Create(ShortGlobalContext, "digit_bb", slow_fn);
    BasicBlock *frac_inc_bb = BasicBlock::Create(ShortGlobalContext, "frac_inc", slow_fn);
    BasicBlock *non_digit_bb = BasicBlock::Create(ShortGlobalContext, "non_digit", slow_fn);
    BasicBlock *dot_bb = BasicBlock::Create(ShortGlobalContext, "dot_bb", slow_fn);
    BasicBlock *other_char_bb = BasicBlock::Create(ShortGlobalContext, "other_char", slow_fn);
    BasicBlock *next_char_bb = BasicBlock::Create(ShortGlobalContext, "next_char", slow_fn);
    BasicBlock *finish_check_bb = BasicBlock::Create(ShortGlobalContext, "finish_check", slow_fn);
    BasicBlock *fast_path_bb = BasicBlock::Create(ShortGlobalContext, "fast_path", slow_fn);
    BasicBlock *fast_free_bb = BasicBlock::Create(ShortGlobalContext, "fast_free", slow_fn);
    BasicBlock *fast_ret_bb = BasicBlock::Create(ShortGlobalContext, "fast_ret", slow_fn);
    BasicBlock *strtod_bb = BasicBlock::Create(ShortGlobalContext, "strtod_fallback", slow_fn);
    BasicBlock *strtod_free_bb = BasicBlock::Create(ShortGlobalContext, "strtod_free", slow_fn);
    BasicBlock *strtod_check_bb = BasicBlock::Create(ShortGlobalContext, "strtod_check", slow_fn);
    BasicBlock *strtod_ret_bb = BasicBlock::Create(ShortGlobalContext, "strtod_ret", slow_fn);
    BasicBlock *fail_bb = BasicBlock::Create(ShortGlobalContext, "fail", slow_fn);

    b.SetInsertPoint(entry_bb);
    AllocaInst *c_slot = b.CreateAlloca(i32Ty(), nullptr, "c_slot");
    AllocaInst *neg_slot = b.CreateAlloca(i1Ty(), nullptr, "neg_slot");
    AllocaInst *mant_slot = b.CreateAlloca(i64Ty(), nullptr, "mant_slot");
    AllocaInst *sig_slot = b.CreateAlloca(i32Ty(), nullptr, "sig_slot");
    AllocaInst *tot_slot = b.CreateAlloca(i32Ty(), nullptr, "tot_slot");
    AllocaInst *frac_slot = b.CreateAlloca(i32Ty(), nullptr, "frac_slot");
    AllocaInst *in_frac_slot = b.CreateAlloca(i1Ty(), nullptr, "in_frac_slot");
    AllocaInst *fallback_slot = b.CreateAlloca(i1Ty(), nullptr, "fallback_slot");
    AllocaInst *len_slot = b.CreateAlloca(i64Ty(), nullptr, "len_slot");
    AllocaInst *buf_slot = b.CreateAlloca(buf_arr_ty, nullptr, "buf_slot");
    AllocaInst *buf_ptr_slot = b.CreateAlloca(i8PtrTy(), nullptr, "buf_ptr_slot");
    AllocaInst *buf_cap_slot = b.CreateAlloca(i64Ty(), nullptr, "buf_cap_slot");
    AllocaInst *is_heap_slot = b.CreateAlloca(i1Ty(), nullptr, "is_heap_slot");
    AllocaInst *endptr_slot = b.CreateAlloca(i8PtrTy(), nullptr, "endptr_slot");

    Value *stack_buf_base = b.CreateInBoundsGEP(
        buf_arr_ty, buf_slot,
        {ConstantInt::get(i32Ty(), 0, true), ConstantInt::get(i32Ty(), 0, true)}, "stack_buf_base");
    b.CreateStore(ConstantInt::getFalse(ShortGlobalContext), neg_slot);
    b.CreateStore(ConstantInt::get(i64Ty(), 0, false), mant_slot);
    b.CreateStore(ConstantInt::get(i32Ty(), 0, true), sig_slot);
    b.CreateStore(ConstantInt::get(i32Ty(), 0, true), tot_slot);
    b.CreateStore(ConstantInt::get(i32Ty(), 0, true), frac_slot);
    b.CreateStore(ConstantInt::getFalse(ShortGlobalContext), in_frac_slot);
    b.CreateStore(ConstantInt::getFalse(ShortGlobalContext), fallback_slot);
    b.CreateStore(ConstantInt::get(i64Ty(), 0, true), len_slot);
    b.CreateStore(stack_buf_base, buf_ptr_slot);
    b.CreateStore(ConstantInt::get(i64Ty(), kStackBufSize, true), buf_cap_slot);
    b.CreateStore(ConstantInt::getFalse(ShortGlobalContext), is_heap_slot);
    b.CreateBr(ws_loop_bb);

    b.SetInsertPoint(ws_loop_bb);
    Value *ch_ws = b.CreateCall(getchar_fn, {}, "ch_ws");
    b.CreateStore(ch_ws, c_slot);
    Value *is_eof = b.CreateICmpSLT(ch_ws, ConstantInt::get(i32Ty(), 0, true), "is_eof");
    createWeightedCondBr(b, is_eof, fail_bb, ws_check_bb, 1, 1000);

    b.SetInsertPoint(ws_check_bb);
    Value *ch_chk = b.CreateLoad(i32Ty(), c_slot, "ch_chk");
    Value *is_ws = emitIsAsciiWhitespace(b, ch_chk);
    b.CreateCondBr(is_ws, ws_loop_bb, sign_check_bb);

    b.SetInsertPoint(sign_check_bb);
    Value *ch_sgn = b.CreateLoad(i32Ty(), c_slot, "ch_sgn");
    Value *is_minus = b.CreateICmpEQ(ch_sgn, ConstantInt::get(i32Ty(), 45, true), "is_minus");
    Value *is_plus = b.CreateICmpEQ(ch_sgn, ConstantInt::get(i32Ty(), 43, true), "is_plus");
    b.CreateStore(is_minus, neg_slot);
    Value *has_sign = b.CreateOr(is_minus, is_plus, "has_sign");
    b.CreateCondBr(has_sign, sign_adv_bb, parse_loop_bb);

    b.SetInsertPoint(sign_adv_bb);
    Value *sgn_i8 = b.CreateTrunc(ch_sgn, i8_ty, "sgn_i8");
    b.CreateStore(sgn_i8, stack_buf_base);
    b.CreateStore(ConstantInt::get(i64Ty(), 1, true), len_slot);
    Value *ch_after = b.CreateCall(getchar_fn, {}, "ch_after");
    b.CreateStore(ch_after, c_slot);
    b.CreateBr(parse_loop_bb);

    b.SetInsertPoint(parse_loop_bb);
    Value *ch_cur = b.CreateLoad(i32Ty(), c_slot, "ch_cur");
    Value *cur_eof = b.CreateICmpSLT(ch_cur, ConstantInt::get(i32Ty(), 0, true), "cur_eof");
    Value *cur_ws = emitIsAsciiWhitespace(b, ch_cur);
    Value *is_delim = b.CreateOr(cur_eof, cur_ws, "is_delim");
    b.CreateCondBr(is_delim, finish_check_bb, buf_ensure_bb);

    b.SetInsertPoint(buf_ensure_bb);
    Value *len_cur = b.CreateLoad(i64Ty(), len_slot, "len_cur");
    Value *cap_cur = b.CreateLoad(i64Ty(), buf_cap_slot, "cap_cur");
    Value *need_space = b.CreateAdd(len_cur, ConstantInt::get(i64Ty(), 1, true), "need_space");
    Value *has_space = b.CreateICmpSLT(need_space, cap_cur, "has_space");
    createWeightedCondBr(b, has_space, char_dispatch_bb, buf_grow_bb, 10000, 1);

    b.SetInsertPoint(buf_grow_bb);
    Value *old_ptr = b.CreateLoad(i8PtrTy(), buf_ptr_slot, "old_ptr");
    Value *new_cap = b.CreateShl(cap_cur, ConstantInt::get(i64Ty(), 1, true), "new_cap");
    Value *is_heap_grow = b.CreateLoad(i1Ty(), is_heap_slot, "is_heap_grow");
    b.CreateCondBr(is_heap_grow, grow_realloc_bb, grow_malloc_bb);

    b.SetInsertPoint(grow_malloc_bb);
    Value *m_ptr = b.CreateCall(malloc_fn, {new_cap}, "m_ptr");
    Value *m_null = b.CreateICmpEQ(m_ptr, ConstantPointerNull::get(i8PtrTy()), "m_null");
    createWeightedCondBr(b, m_null, alloc_fail_bb, grow_malloc_ok_bb, 1, 10000);

    b.SetInsertPoint(grow_malloc_ok_bb);
    b.CreateMemCpy(m_ptr, MaybeAlign(1), old_ptr, MaybeAlign(1), len_cur);
    b.CreateStore(m_ptr, buf_ptr_slot);
    b.CreateStore(new_cap, buf_cap_slot);
    b.CreateStore(ConstantInt::getTrue(ShortGlobalContext), is_heap_slot);
    b.CreateBr(char_dispatch_bb);

    b.SetInsertPoint(grow_realloc_bb);
    Value *r_ptr = b.CreateCall(realloc_fn, {old_ptr, new_cap}, "r_ptr");
    Value *r_null = b.CreateICmpEQ(r_ptr, ConstantPointerNull::get(i8PtrTy()), "r_null");
    createWeightedCondBr(b, r_null, grow_realloc_fail_bb, grow_realloc_ok_bb, 1, 10000);

    b.SetInsertPoint(grow_realloc_fail_bb);
    b.CreateCall(free_fn, {old_ptr});
    b.CreateBr(alloc_fail_bb);

    b.SetInsertPoint(grow_realloc_ok_bb);
    b.CreateStore(r_ptr, buf_ptr_slot);
    b.CreateStore(new_cap, buf_cap_slot);
    b.CreateBr(char_dispatch_bb);

    b.SetInsertPoint(alloc_fail_bb);
    emitTrapCall(b, trap_fn, diag::RuntimeInvalidState, "read failed to allocate input buffer");

    b.SetInsertPoint(char_dispatch_bb);
    Value *buf_ptr_cur = b.CreateLoad(i8PtrTy(), buf_ptr_slot, "buf_ptr_cur");
    Value *ch_i8 = b.CreateTrunc(ch_cur, i8_ty, "ch_i8");
    Value *buf_idx_ptr = b.CreateInBoundsGEP(i8_ty, buf_ptr_cur, len_cur, "buf_idx");
    b.CreateStore(ch_i8, buf_idx_ptr);
    b.CreateStore(b.CreateAdd(len_cur, ConstantInt::get(i64Ty(), 1, true)), len_slot);
    Value *dig = b.CreateSub(ch_cur, ConstantInt::get(i32Ty(), 48, true), "dig");
    Value *is_dig = b.CreateICmpULT(dig, ConstantInt::get(i32Ty(), 10, false), "is_dig");
    b.CreateCondBr(is_dig, digit_bb, non_digit_bb);

    b.SetInsertPoint(digit_bb);
    Value *tot_cur = b.CreateLoad(i32Ty(), tot_slot, "tot_cur");
    b.CreateStore(b.CreateAdd(tot_cur, ConstantInt::get(i32Ty(), 1, true)), tot_slot);
    Value *d64 = b.CreateZExt(dig, i64Ty(), "d64");
    Value *mant_cur = b.CreateLoad(i64Ty(), mant_slot, "mant_cur");
    Value *sig_cur = b.CreateLoad(i32Ty(), sig_slot, "sig_cur");
    Value *mant_nz = b.CreateICmpNE(mant_cur, ConstantInt::get(i64Ty(), 0, false), "mant_nz");
    Value *dig_nz = b.CreateICmpNE(d64, ConstantInt::get(i64Ty(), 0, false), "dig_nz");
    Value *inc_sig = b.CreateOr(mant_nz, dig_nz, "inc_sig");
    Value *sig_next = b.CreateSelect(inc_sig, b.CreateAdd(sig_cur, ConstantInt::get(i32Ty(), 1, true)), sig_cur, "sig_next");
    b.CreateStore(sig_next, sig_slot);
    Value *sig_fits = b.CreateICmpSLE(sig_next, ConstantInt::get(i32Ty(), 18, true), "sig_fits");
    Value *mant_mul = b.CreateAdd(b.CreateMul(mant_cur, ConstantInt::get(i64Ty(), 10, false)), d64, "mant_mul");
    b.CreateStore(b.CreateSelect(sig_fits, mant_mul, mant_cur), mant_slot);
    Value *in_frac = b.CreateLoad(i1Ty(), in_frac_slot, "in_frac");
    b.CreateCondBr(in_frac, frac_inc_bb, next_char_bb);

    b.SetInsertPoint(frac_inc_bb);
    Value *frac_cur = b.CreateLoad(i32Ty(), frac_slot, "frac_cur");
    b.CreateStore(b.CreateAdd(frac_cur, ConstantInt::get(i32Ty(), 1, true)), frac_slot);
    b.CreateBr(next_char_bb);

    b.SetInsertPoint(non_digit_bb);
    Value *is_dot = b.CreateICmpEQ(ch_cur, ConstantInt::get(i32Ty(), 46, true), "is_dot");
    Value *already_frac = b.CreateLoad(i1Ty(), in_frac_slot, "already_frac");
    Value *valid_dot = b.CreateAnd(is_dot, b.CreateNot(already_frac), "valid_dot");
    b.CreateCondBr(valid_dot, dot_bb, other_char_bb);

    b.SetInsertPoint(dot_bb);
    b.CreateStore(ConstantInt::getTrue(ShortGlobalContext), in_frac_slot);
    b.CreateBr(next_char_bb);

    b.SetInsertPoint(other_char_bb);
    b.CreateStore(ConstantInt::getTrue(ShortGlobalContext), fallback_slot);
    b.CreateBr(next_char_bb);

    b.SetInsertPoint(next_char_bb);
    Value *ch_nxt = b.CreateCall(getchar_fn, {}, "ch_nxt");
    b.CreateStore(ch_nxt, c_slot);
    b.CreateBr(parse_loop_bb);

    b.SetInsertPoint(finish_check_bb);
    b.CreateCall(unreader_fn, {ch_cur});
    Value *fb = b.CreateLoad(i1Ty(), fallback_slot, "fb");
    Value *tot_fin = b.CreateLoad(i32Ty(), tot_slot, "tot_fin");
    Value *sig_fin = b.CreateLoad(i32Ty(), sig_slot, "sig_fin");
    Value *frac_fin = b.CreateLoad(i32Ty(), frac_slot, "frac_fin");
    Value *has_tot = b.CreateICmpSGT(tot_fin, ConstantInt::get(i32Ty(), 0, true), "has_tot");
    Value *sig_ok = b.CreateICmpSLE(sig_fin, ConstantInt::get(i32Ty(), 15, true), "sig_ok");
    Value *frac_ok = b.CreateICmpSLE(frac_fin, ConstantInt::get(i32Ty(), 9, true), "frac_ok");
    Value *use_fast = b.CreateAnd(b.CreateAnd(b.CreateNot(fb), has_tot), b.CreateAnd(sig_ok, frac_ok), "use_fast");
    b.CreateCondBr(use_fast, fast_path_bb, strtod_bb);

    b.SetInsertPoint(fast_path_bb);
    Value *mant_fin = b.CreateLoad(i64Ty(), mant_slot, "mant_fin");
    Value *fp_mant = b.CreateUIToFP(mant_fin, f64Ty(), "fp_mant");
    Value *pow10_ptr = b.CreateInBoundsGEP(pow10_arr_ty, pow10_gv, {ConstantInt::get(i32Ty(), 0, true), frac_fin}, "pow10_ptr");
    Value *scale = b.CreateLoad(f64Ty(), pow10_ptr, "scale");
    Value *scaled = b.CreateFDiv(fp_mant, scale, "scaled");
    Value *neg_fin = b.CreateLoad(i1Ty(), neg_slot, "neg_fin");
    Value *neg_scaled = b.CreateFNeg(scaled, "neg_scaled");
    Value *fast_res = b.CreateSelect(neg_fin, neg_scaled, scaled, "fast_res");
    Value *fast_is_heap = b.CreateLoad(i1Ty(), is_heap_slot, "fast_is_heap");
    createWeightedCondBr(b, fast_is_heap, fast_free_bb, fast_ret_bb, 1, 10000);

    b.SetInsertPoint(fast_free_bb);
    b.CreateCall(free_fn, {b.CreateLoad(i8PtrTy(), buf_ptr_slot, "fast_heap_ptr")});
    b.CreateBr(fast_ret_bb);

    b.SetInsertPoint(fast_ret_bb);
    b.CreateRet(fast_res);

    b.SetInsertPoint(strtod_bb);
    Value *buf_base = b.CreateLoad(i8PtrTy(), buf_ptr_slot, "buf_base");
    Value *len_fin = b.CreateLoad(i64Ty(), len_slot, "len_fin");
    Value *term_ptr = b.CreateInBoundsGEP(i8_ty, buf_base, len_fin, "term_ptr");
    b.CreateStore(ConstantInt::get(i8_ty, 0, false), term_ptr);
    Value *strtod_res = b.CreateCall(strtod_fn, {buf_base, endptr_slot}, "strtod_res");
    Value *endptr_val = b.CreateLoad(i8PtrTy(), endptr_slot, "endptr_val");
    Value *has_any = b.CreateICmpSGT(len_fin, ConstantInt::get(i64Ty(), 0, true), "has_any");
    Value *end_matched = b.CreateICmpEQ(endptr_val, term_ptr, "end_matched");
    Value *parse_valid = b.CreateAnd(has_any, end_matched, "parse_valid");
    Value *strtod_is_heap = b.CreateLoad(i1Ty(), is_heap_slot, "strtod_is_heap");
    createWeightedCondBr(b, strtod_is_heap, strtod_free_bb, strtod_check_bb, 1, 10000);

    b.SetInsertPoint(strtod_free_bb);
    b.CreateCall(free_fn, {buf_base});
    b.CreateBr(strtod_check_bb);

    b.SetInsertPoint(strtod_check_bb);
    createWeightedCondBr(b, parse_valid, strtod_ret_bb, fail_bb, 10000, 1);

    b.SetInsertPoint(strtod_ret_bb);
    b.CreateRet(strtod_res);

    b.SetInsertPoint(fail_bb);
    emitTrapCall(b, trap_fn, diag::RuntimeInvalidState, "read failed to parse typed input");

    if (!has_fast_wrapper) return slow_fn;

    Function *reader_fn = Function::Create(fn_type, GlobalValue::InternalLinkage, "__sh_read_f64", module);
    reader_fn->addFnAttr(Attribute::AlwaysInline);

    BasicBlock *f_entry = BasicBlock::Create(ShortGlobalContext, "entry", reader_fn);
    BasicBlock *f_dig0 = BasicBlock::Create(ShortGlobalContext, "dig0", reader_fn);
    BasicBlock *f_dig1 = BasicBlock::Create(ShortGlobalContext, "dig1", reader_fn);
    BasicBlock *f_dig2 = BasicBlock::Create(ShortGlobalContext, "dig2", reader_fn);
    BasicBlock *f_accept1 = BasicBlock::Create(ShortGlobalContext, "accept1", reader_fn);
    BasicBlock *f_accept2 = BasicBlock::Create(ShortGlobalContext, "accept2", reader_fn);
    BasicBlock *f_slow = BasicBlock::Create(ShortGlobalContext, "slow", reader_fn);

    auto loadBufByte = [&](Value *idx_val, const char *nm) -> Value * {
        Value *ptr = b.CreateInBoundsGEP(stdin_buffer->getValueType(), stdin_buffer, {b.getInt32(0), idx_val});
        return b.CreateZExt(b.CreateLoad(i8_ty, ptr, nm), i32Ty());
    };

    b.SetInsertPoint(f_entry);
    Value *pos0 = b.CreateLoad(i32Ty(), stdin_position, "pos0");
    Value *end0 = b.CreateLoad(i32Ty(), stdin_length, "end0");
    Value *avail = b.CreateSub(end0, pos0, "avail");
    createWeightedCondBr(b, b.CreateICmpSGE(avail, b.getInt32(3), "avail_ok"), f_dig0, f_slow, 10000, 1);

    b.SetInsertPoint(f_dig0);
    Value *b0 = loadBufByte(pos0, "b0");
    Value *d0 = b.CreateSub(b0, b.getInt32('0'), "d0");
    createWeightedCondBr(b, b.CreateICmpULT(d0, b.getInt32(10), "is_d0"), f_dig1, f_slow, 10000, 1);

    b.SetInsertPoint(f_dig1);
    Value *b1 = loadBufByte(b.CreateAdd(pos0, b.getInt32(1), "p1"), "b1");
    createWeightedCondBr(b, emitIsAsciiWhitespace(b, b1), f_accept1, f_dig2, 50, 50);

    b.SetInsertPoint(f_accept1);
    b.CreateStore(b.CreateAdd(pos0, b.getInt32(2), "np1"), stdin_position);
    b.CreateRet(b.CreateUIToFP(d0, f64Ty(), "f_acc1"));

    b.SetInsertPoint(f_dig2);
    Value *d1 = b.CreateSub(b1, b.getInt32('0'), "d1");
    Value *b2 = loadBufByte(b.CreateAdd(pos0, b.getInt32(2), "p2"), "b2");
    Value *ok2 = b.CreateAnd(b.CreateICmpULT(d1, b.getInt32(10), "is_d1"),
                             emitIsAsciiWhitespace(b, b2), "ok2");
    createWeightedCondBr(b, ok2, f_accept2, f_slow, 10000, 1);

    b.SetInsertPoint(f_accept2);
    Value *val2 = b.CreateAdd(b.CreateMul(d0, b.getInt32(10)), d1, "val2");
    b.CreateStore(b.CreateAdd(pos0, b.getInt32(3), "np2"), stdin_position);
    b.CreateRet(b.CreateUIToFP(val2, f64Ty(), "f_acc2"));

    b.SetInsertPoint(f_slow);
    CallInst *slow_call = b.CreateCall(slow_fn, {}, "slow_val");
    slow_call->setTailCallKind(CallInst::TCK_Tail);
    b.CreateRet(slow_call);

    return reader_fn;
}

Function *IR_Generator::ensureFlushStdout() {
#if defined(_WIN32)
    return nullptr;
#else
    if (!module || specialize_veda_input) return nullptr;
    const char *flush_name = "__sh_flush_stdout";
    if (Function *existing = module->getFunction(flush_name)) return existing;

    Type *i8_ty = Type::getInt8Ty(ShortGlobalContext);
    constexpr std::uint64_t kStdoutBufSize = 4096;
    ArrayType *buf_arr_ty = ArrayType::get(i8_ty, kStdoutBufSize);
    GlobalVariable *buf_gv = module->getNamedGlobal("__sh_stdout_buf");
    if (!buf_gv) {
        buf_gv = new GlobalVariable(
            *module, buf_arr_ty, false, GlobalValue::InternalLinkage,
            ConstantAggregateZero::get(buf_arr_ty), "__sh_stdout_buf");
        buf_gv->setAlignment(MaybeAlign(64));
    }
    GlobalVariable *pos_gv = module->getNamedGlobal("__sh_stdout_pos");
    if (!pos_gv) {
        pos_gv = new GlobalVariable(
            *module, i32Ty(), false, GlobalValue::InternalLinkage,
            ConstantInt::get(i32Ty(), 0, true), "__sh_stdout_pos");
    }

    FunctionType *flush_ty = FunctionType::get(voidTy(), {}, false);
    Function *flush_fn = Function::Create(flush_ty, GlobalValue::InternalLinkage, flush_name, module);
    flush_fn->addFnAttr(Attribute::NoInline);
    flush_fn->addFnAttr(Attribute::Cold);

    FunctionType *fflush_ty = FunctionType::get(i32Ty(), {i8PtrTy()}, false);
    FunctionCallee fflush_fn = module->getOrInsertFunction("fflush", fflush_ty);
    FunctionType *write_ty = FunctionType::get(i64Ty(), {i32Ty(), i8PtrTy(), i64Ty()}, false);
    FunctionCallee posix_write = module->getOrInsertFunction("write", write_ty);

    IRBuilder<> b(ShortGlobalContext);
    BasicBlock *entry_bb = BasicBlock::Create(ShortGlobalContext, "entry", flush_fn);
    BasicBlock *flush_body_bb = BasicBlock::Create(ShortGlobalContext, "flush_body", flush_fn);
    BasicBlock *loop_cond_bb = BasicBlock::Create(ShortGlobalContext, "loop_cond", flush_fn);
    BasicBlock *loop_body_bb = BasicBlock::Create(ShortGlobalContext, "loop_body", flush_fn);
    BasicBlock *loop_step_bb = BasicBlock::Create(ShortGlobalContext, "loop_step", flush_fn);
    BasicBlock *write_err_bb = BasicBlock::Create(ShortGlobalContext, "write_err", flush_fn);
    BasicBlock *eintr_check_bb = BasicBlock::Create(ShortGlobalContext, "eintr_check", flush_fn);
    BasicBlock *err_done_bb = BasicBlock::Create(ShortGlobalContext, "err_done", flush_fn);
    BasicBlock *shift_bb = BasicBlock::Create(ShortGlobalContext, "shift_unwritten", flush_fn);
    BasicBlock *store_rem_bb = BasicBlock::Create(ShortGlobalContext, "store_rem", flush_fn);
    BasicBlock *loop_done_bb = BasicBlock::Create(ShortGlobalContext, "loop_done", flush_fn);
    BasicBlock *done_bb = BasicBlock::Create(ShortGlobalContext, "done", flush_fn);

    b.SetInsertPoint(entry_bb);
    Value *pos = b.CreateLoad(i32Ty(), pos_gv, "pos");
    Value *has_data = b.CreateICmpSGT(pos, ConstantInt::get(i32Ty(), 0, true), "has_data");
    b.CreateCondBr(has_data, flush_body_bb, done_bb);

    b.SetInsertPoint(flush_body_bb);
    b.CreateCall(fflush_fn, {ConstantPointerNull::get(i8PtrTy())});
    Value *pos64 = b.CreateSExt(pos, i64Ty(), "pos64");
    b.CreateBr(loop_cond_bb);

    b.SetInsertPoint(loop_cond_bb);
    PHINode *written = b.CreatePHI(i64Ty(), 3, "written");
    written->addIncoming(ConstantInt::get(i64Ty(), 0, true), flush_body_bb);
    Value *rem = b.CreateSub(pos64, written, "rem");
    Value *more = b.CreateICmpSGT(rem, ConstantInt::get(i64Ty(), 0, true), "more");
    b.CreateCondBr(more, loop_body_bb, loop_done_bb);

    b.SetInsertPoint(loop_body_bb);
    Value *ptr = b.CreateInBoundsGEP(buf_arr_ty, buf_gv, {ConstantInt::get(i32Ty(), 0, true), written}, "ptr");
    Value *nw = b.CreateCall(posix_write, {ConstantInt::get(i32Ty(), 1, true), ptr, rem}, "nw");
    Value *ok = b.CreateICmpSGT(nw, ConstantInt::get(i64Ty(), 0, true), "ok");
    b.CreateCondBr(ok, loop_step_bb, write_err_bb);

    b.SetInsertPoint(loop_step_bb);
    Value *written_next = b.CreateAdd(written, nw, "written_next");
    written->addIncoming(written_next, loop_step_bb);
    b.CreateBr(loop_cond_bb);

    b.SetInsertPoint(write_err_bb);
    Value *is_neg = b.CreateICmpSLT(nw, ConstantInt::get(i64Ty(), 0, true), "is_neg");
    b.CreateCondBr(is_neg, eintr_check_bb, err_done_bb);

    b.SetInsertPoint(eintr_check_bb);
    Value *err_val = emitPosixErrnoLoad(b, module);
    Value *is_eintr = b.CreateICmpEQ(err_val, ConstantInt::get(i32Ty(), EINTR, true), "is_eintr");
    written->addIncoming(written, eintr_check_bb);
    b.CreateCondBr(is_eintr, loop_cond_bb, err_done_bb);

    b.SetInsertPoint(err_done_bb);
    Value *has_written =
        b.CreateICmpSGT(written, ConstantInt::get(i64Ty(), 0, true), "has_written");
    b.CreateCondBr(has_written, shift_bb, store_rem_bb);

    b.SetInsertPoint(shift_bb);
    Value *buf_base = b.CreateInBoundsGEP(
        buf_arr_ty, buf_gv,
        {ConstantInt::get(i32Ty(), 0, true), ConstantInt::get(i32Ty(), 0, true)}, "buf_base");
    Value *src_unwritten = b.CreateInBoundsGEP(
        buf_arr_ty, buf_gv, {ConstantInt::get(i32Ty(), 0, true), written}, "src_unwritten");
    b.CreateMemMove(buf_base, MaybeAlign(1), src_unwritten, MaybeAlign(1), rem);
    b.CreateBr(store_rem_bb);

    b.SetInsertPoint(store_rem_bb);
    b.CreateStore(b.CreateTrunc(rem, i32Ty(), "rem_i32"), pos_gv);
    b.CreateRetVoid();

    b.SetInsertPoint(loop_done_bb);
    b.CreateStore(ConstantInt::get(i32Ty(), 0, true), pos_gv);
    b.CreateRetVoid();

    b.SetInsertPoint(done_bb);
    b.CreateRetVoid();

    return flush_fn;
#endif
}

Function *IR_Generator::ensureFastPrintI32() {
#if defined(_WIN32)
    return nullptr;
#else
    if (!module || specialize_veda_input) return nullptr;
    const char *print_name = "__sh_print_i32";
    if (Function *existing = module->getFunction(print_name)) return existing;

    Function *flush_fn = ensureFlushStdout();
    if (!flush_fn) return nullptr;

    GlobalVariable *buf_gv = module->getNamedGlobal("__sh_stdout_buf");
    GlobalVariable *pos_gv = module->getNamedGlobal("__sh_stdout_pos");
    Type *i8_ty = Type::getInt8Ty(ShortGlobalContext);
    ArrayType *buf_arr_ty = ArrayType::get(i8_ty, 4096);
    ArrayType *tmp_arr_ty = ArrayType::get(i8_ty, 16);

    FunctionType *print_ty = FunctionType::get(voidTy(), {i32Ty(), i32Ty()}, false);
    Function *print_fn = Function::Create(print_ty, GlobalValue::InternalLinkage, print_name, module);
    print_fn->addFnAttr(Attribute::AlwaysInline);
    Argument *val_arg = print_fn->getArg(0);
    Argument *sep_arg = print_fn->getArg(1);
    val_arg->setName("val");
    sep_arg->setName("sep");

    IRBuilder<> b(ShortGlobalContext);
    BasicBlock *entry_bb = BasicBlock::Create(ShortGlobalContext, "entry", print_fn);
    BasicBlock *do_flush_bb = BasicBlock::Create(ShortGlobalContext, "do_flush", print_fn);
    BasicBlock *after_flush_bb = BasicBlock::Create(ShortGlobalContext, "after_flush", print_fn);
    BasicBlock *digit_loop_bb = BasicBlock::Create(ShortGlobalContext, "digit_loop", print_fn);
    BasicBlock *copy_loop_bb = BasicBlock::Create(ShortGlobalContext, "copy_loop", print_fn);
    BasicBlock *done_bb = BasicBlock::Create(ShortGlobalContext, "done", print_fn);

    b.SetInsertPoint(entry_bb);
    AllocaInst *tmp = b.CreateAlloca(tmp_arr_ty, nullptr, "tmp");
    Value *pos0 = b.CreateLoad(i32Ty(), pos_gv, "pos0");
    Value *need_flush = b.CreateICmpSGT(pos0, ConstantInt::get(i32Ty(), 4060, true), "need_flush");
    createWeightedCondBr(b, need_flush, do_flush_bb, after_flush_bb, 1, 10000);

    b.SetInsertPoint(do_flush_bb);
    b.CreateCall(flush_fn, {});
    Value *pos_after_flush = b.CreateLoad(i32Ty(), pos_gv, "pos_after_flush");
    Value *still_full =
        b.CreateICmpSGT(pos_after_flush, ConstantInt::get(i32Ty(), 4060, true), "still_full");
    BasicBlock *flush_fail_bb = BasicBlock::Create(ShortGlobalContext, "flush_fail", print_fn);
    createWeightedCondBr(b, still_full, flush_fail_bb, after_flush_bb, 1, 10000);

    b.SetInsertPoint(flush_fail_bb);
    const std::string flush_err_text =
        std::string("error: [") + diag::RuntimeInvalidState + "] failed to flush stdout\n";
    Value *flush_err_ptr = b.CreateGlobalStringPtr(flush_err_text, "flush_err_text");
    FunctionType *write_ty = FunctionType::get(i64Ty(), {i32Ty(), i8PtrTy(), i64Ty()}, false);
    FunctionCallee posix_write = module->getOrInsertFunction("write", write_ty);
    b.CreateCall(
        posix_write,
        {ConstantInt::get(i32Ty(), 2, true), flush_err_ptr,
         ConstantInt::get(i64Ty(), static_cast<std::uint64_t>(flush_err_text.size()), false)});
    FunctionType *exit_ty = FunctionType::get(voidTy(), {i32Ty()}, false);
    FunctionCallee exit_fn = module->getOrInsertFunction("exit", exit_ty);
    b.CreateCall(exit_fn, {ConstantInt::get(i32Ty(), 1, true)});
    b.CreateUnreachable();

    b.SetInsertPoint(after_flush_bb);
    Value *pos_cur = b.CreateLoad(i32Ty(), pos_gv, "pos_cur");
    Value *val64 = b.CreateSExt(val_arg, i64Ty(), "val64");
    Value *is_neg = b.CreateICmpSLT(val64, ConstantInt::get(i64Ty(), 0, true), "is_neg");
    Value *neg_v = b.CreateSub(ConstantInt::get(i64Ty(), 0, true), val64, "neg_v");
    Value *mag0 = b.CreateSelect(is_neg, neg_v, val64, "mag0");
    Value *sign_ptr = b.CreateInBoundsGEP(buf_arr_ty, buf_gv, {ConstantInt::get(i32Ty(), 0, true), pos_cur}, "sign_ptr");
    b.CreateStore(ConstantInt::get(i8_ty, 45, false), sign_ptr);
    Value *start_pos = b.CreateAdd(pos_cur, b.CreateZExt(is_neg, i32Ty(), "neg_ext"), "start_pos");
    b.CreateBr(digit_loop_bb);

    b.SetInsertPoint(digit_loop_bb);
    PHINode *mag = b.CreatePHI(i64Ty(), 2, "mag");
    mag->addIncoming(mag0, after_flush_bb);
    PHINode *dlen = b.CreatePHI(i32Ty(), 2, "dlen");
    dlen->addIncoming(ConstantInt::get(i32Ty(), 0, true), after_flush_bb);
    Value *rem10 = b.CreateURem(mag, ConstantInt::get(i64Ty(), 10, false), "rem10");
    Value *ch_dig = b.CreateAdd(b.CreateTrunc(rem10, i8_ty, "dig_i8"), ConstantInt::get(i8_ty, 48, false), "ch_dig");
    Value *tptr = b.CreateInBoundsGEP(tmp_arr_ty, tmp, {ConstantInt::get(i32Ty(), 0, true), dlen}, "tptr");
    b.CreateStore(ch_dig, tptr);
    Value *mag_next = b.CreateUDiv(mag, ConstantInt::get(i64Ty(), 10, false), "mag_next");
    Value *dlen_next = b.CreateAdd(dlen, ConstantInt::get(i32Ty(), 1, true), "dlen_next");
    mag->addIncoming(mag_next, digit_loop_bb);
    dlen->addIncoming(dlen_next, digit_loop_bb);
    Value *more_dig = b.CreateICmpNE(mag_next, ConstantInt::get(i64Ty(), 0, false), "more_dig");
    b.CreateCondBr(more_dig, digit_loop_bb, copy_loop_bb);

    b.SetInsertPoint(copy_loop_bb);
    PHINode *rem_idx = b.CreatePHI(i32Ty(), 2, "rem_idx");
    rem_idx->addIncoming(dlen_next, digit_loop_bb);
    PHINode *out_pos = b.CreatePHI(i32Ty(), 2, "out_pos");
    out_pos->addIncoming(start_pos, digit_loop_bb);
    Value *rev_idx = b.CreateSub(rem_idx, ConstantInt::get(i32Ty(), 1, true), "rev_idx");
    Value *src_ptr = b.CreateInBoundsGEP(tmp_arr_ty, tmp, {ConstantInt::get(i32Ty(), 0, true), rev_idx}, "src_ptr");
    Value *dst_ptr = b.CreateInBoundsGEP(buf_arr_ty, buf_gv, {ConstantInt::get(i32Ty(), 0, true), out_pos}, "dst_ptr");
    b.CreateStore(b.CreateLoad(i8_ty, src_ptr, "dch"), dst_ptr);
    Value *out_next = b.CreateAdd(out_pos, ConstantInt::get(i32Ty(), 1, true), "out_next");
    rem_idx->addIncoming(rev_idx, copy_loop_bb);
    out_pos->addIncoming(out_next, copy_loop_bb);
    Value *more_cp = b.CreateICmpSGT(rev_idx, ConstantInt::get(i32Ty(), 0, true), "more_cp");
    b.CreateCondBr(more_cp, copy_loop_bb, done_bb);

    b.SetInsertPoint(done_bb);
    Value *sep_ptr = b.CreateInBoundsGEP(buf_arr_ty, buf_gv, {ConstantInt::get(i32Ty(), 0, true), out_next}, "sep_ptr");
    b.CreateStore(b.CreateTrunc(sep_arg, i8_ty, "sep_i8"), sep_ptr);
    Value *pos_fin = b.CreateAdd(out_next, ConstantInt::get(i32Ty(), 1, true), "pos_fin");
    b.CreateStore(pos_fin, pos_gv);
    b.CreateRetVoid();

    return print_fn;
#endif
}

void IR_Generator::preAnalyzeImmutableFloatArrays(AST_PROGRAM *program) {
    immutable_float_arrays.clear();
    if (!program || !program->decl_block || !program->code_block || !program->code_block->block_statement) {
        return;
    }

    std::map<std::string, std::vector<double>> candidates;
    std::set<std::string> poisoned = library_poisoned_arrays;
    for (const auto &entry : program->decl_block->typed_arrays) {
        if (entry.type == ShortType::Float && entry.size > 0 && entry.size <= 65536 &&
            poisoned.count(entry.name) == 0) {
            if (!candidates.emplace(entry.name, std::vector<double>(static_cast<std::size_t>(entry.size), 0.0)).second) {
                poisoned.insert(entry.name);
            }
        }
    }
    if (candidates.empty()) return;

    auto extractConstInt = [](AST_EXPRESSION_RULE *e, int &out) -> bool {
        if (auto *il = dynamic_cast<AST_LITERAL *>(e)) {
            out = il->int_literal;
            return true;
        }
        if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(e)) {
            if (un->op == UMINUS) {
                if (auto *il = dynamic_cast<AST_LITERAL *>(un->expression)) {
                    if (il->int_literal != std::numeric_limits<int>::min()) {
                        out = -il->int_literal;
                        return true;
                    }
                }
            }
        }
        return false;
    };

    std::function<bool(AST_EXPRESSION_RULE *, double &)> extractConstDouble =
        [&](AST_EXPRESSION_RULE *e, double &out) -> bool {
        if (auto *fl = dynamic_cast<AST_FLOAT_LITERAL *>(e)) {
            out = fl->value;
            return true;
        }
        if (auto *il = dynamic_cast<AST_LITERAL *>(e)) {
            out = static_cast<double>(il->int_literal);
            return true;
        }
        if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(e)) {
            if (un->op == UMINUS && extractConstDouble(un->expression, out)) {
                out = -out;
                return true;
            }
        }
        return false;
    };

    std::map<std::string, std::size_t> total_writes;
    std::set<std::string> func_touched_arrays;
    std::function<void(AST_EXPRESSION_RULE *, std::set<std::string> *, bool &)> scanExpr =
        [&](AST_EXPRESSION_RULE *e, std::set<std::string> *touched, bool &has_call) {
        if (!e) return;
        if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(e)) {
            if (!av->tensor_element && touched) touched->insert(av->array_name);
            scanExpr(av->index, touched, has_call);
        } else if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(e)) {
            scanExpr(un->expression, touched, has_call);
        } else if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(e)) {
            scanExpr(bin->left, touched, has_call);
            scanExpr(bin->right, touched, has_call);
        } else if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(e)) {
            has_call = true;
            for (auto *arg : call->arguments) scanExpr(arg, touched, has_call);
        }
    };

    std::function<void(AST_STATEMENT_RULE *, std::set<std::string> *, bool, bool &)> scanStmt =
        [&](AST_STATEMENT_RULE *s, std::set<std::string> *touched, bool count_writes, bool &has_call) {
        if (!s) return;
        if (auto *decl = dynamic_cast<AST_DATA_DECLARATION_BLOCK *>(s)) {
            for (const auto &entry : decl->typed_arrays) poisoned.insert(entry.name);
        } else if (auto *blk = dynamic_cast<AST_STATEMENTS_BLOCK *>(s)) {
            for (auto *child : blk->statements) scanStmt(child, touched, count_writes, has_call);
        } else if (auto *assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(s)) {
            if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(assign->variable)) {
                if (!av->tensor_element) {
                    if (count_writes) ++total_writes[av->array_name];
                    if (touched) touched->insert(av->array_name);
                    scanExpr(av->index, touched, has_call);
                }
            }
            scanExpr(assign->expression, touched, has_call);
        } else if (auto *read_s = dynamic_cast<AST_READ_RULE *>(s)) {
            for (auto *v : read_s->variables) {
                if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(v)) {
                    if (!av->tensor_element) {
                        if (count_writes) ++total_writes[av->array_name];
                        if (touched) touched->insert(av->array_name);
                        scanExpr(av->index, touched, has_call);
                    }
                }
            }
        } else if (auto *if_s = dynamic_cast<AST_IF_STATEMENT *>(s)) {
            scanExpr(if_s->condition, touched, has_call);
            scanStmt(if_s->if_block, touched, count_writes, has_call);
        } else if (auto *ife_s = dynamic_cast<AST_IF_ELSE_STATEMENT *>(s)) {
            scanExpr(ife_s->condition, touched, has_call);
            scanStmt(ife_s->if_block, touched, count_writes, has_call);
            scanStmt(ife_s->else_block, touched, count_writes, has_call);
        } else if (auto *for_s = dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(s)) {
            if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(for_s->variable)) {
                if (!av->tensor_element) poisoned.insert(av->array_name);
            }
            scanExpr(for_s->from, touched, has_call);
            scanExpr(for_s->step, touched, has_call);
            scanExpr(for_s->to, touched, has_call);
            scanStmt(for_s->for_block, touched, count_writes, has_call);
        } else if (auto *wh_s = dynamic_cast<AST_WHILE_LOOP_STATEMENT_RULE *>(s)) {
            scanExpr(wh_s->condition, touched, has_call);
            scanStmt(wh_s->while_block, touched, count_writes, has_call);
        } else if (auto *call_s = dynamic_cast<AST_FUNCTION_CALL_RULE *>(s)) {
            has_call = true;
            if (call_s->parameters) {
                for (auto *arg : call_s->parameters->variables) scanExpr(arg, touched, has_call);
            }
        } else if (auto *expr_s = dynamic_cast<AST_EXPRESSION_STATEMENT_RULE *>(s)) {
            scanExpr(expr_s->expression, touched, has_call);
        } else if (auto *ret_s = dynamic_cast<AST_RETURN_STATEMENT *>(s)) {
            scanExpr(ret_s->expression, touched, has_call);
        } else if (auto *print_s = dynamic_cast<AST_PRINT_RULE *>(s)) {
            for (const auto &item : print_s->printables) scanExpr(item.expression, touched, has_call);
        } else if (auto *gai_s = dynamic_cast<AST_GREENAI_REPORT_RULE *>(s)) {
            scanExpr(gai_s->inferences, touched, has_call);
            scanExpr(gai_s->watts, touched, has_call);
            scanExpr(gai_s->seconds, touched, has_call);
        } else if (auto *goto_s = dynamic_cast<AST_GOTO_STATEMENT_RULE *>(s)) {
            scanExpr(goto_s->condition, touched, has_call);
        }
    };

    bool dummy_call = false;
    if (program->functions) {
        for (AST_FUNCTION_RULE *fn : program->functions->functions) {
            if (fn && fn->block_statement) {
                scanStmt(fn->block_statement, &func_touched_arrays, true, dummy_call);
            }
        }
    }
    scanStmt(program->code_block->block_statement, nullptr, true, dummy_call);

    std::set<std::string> already_read;
    std::map<std::string, std::size_t> prefix_writes;
    for (AST_STATEMENT_RULE *stmt : program->code_block->block_statement->statements) {
        if (!stmt) continue;
        if (dynamic_cast<AST_LABEL_RULE *>(stmt) != nullptr ||
            dynamic_cast<AST_GOTO_STATEMENT_RULE *>(stmt) != nullptr ||
            dynamic_cast<AST_RETURN_STATEMENT *>(stmt) != nullptr) {
            break;
        }
        if (auto *assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(stmt)) {
            if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(assign->variable)) {
                auto it = candidates.find(av->array_name);
                int idx = -1;
                double val = 0.0;
                if (!av->tensor_element &&
                    it != candidates.end() &&
                    poisoned.count(av->array_name) == 0 &&
                    already_read.count(av->array_name) == 0 &&
                    extractConstInt(av->index, idx) &&
                    idx >= 0 &&
                    static_cast<std::size_t>(idx) < it->second.size() &&
                    extractConstDouble(assign->expression, val)) {
                    it->second[static_cast<std::size_t>(idx)] = val;
                    ++prefix_writes[av->array_name];
                    continue;
                }
            }
        }
        bool stmt_call = false;
        scanStmt(stmt, &already_read, false, stmt_call);
        if (stmt_call) {
            already_read.insert(func_touched_arrays.begin(), func_touched_arrays.end());
        }
    }

    for (auto &kv : candidates) {
        const std::string &name = kv.first;
        if (poisoned.count(name) > 0) continue;
        auto pw = prefix_writes.find(name);
        auto tw = total_writes.find(name);
        const std::size_t pw_cnt = (pw != prefix_writes.end()) ? pw->second : 0;
        const std::size_t tw_cnt = (tw != total_writes.end()) ? tw->second : 0;
        if (pw_cnt > 0 && pw_cnt == tw_cnt) {
            immutable_float_arrays.emplace(name, std::move(kv.second));
        }
    }
}

GlobalVariable *IR_Generator::getOrCreateTransposedConstantGlobal(const std::string &name, int M, int K) {
    if (!module || M <= 0 || K <= 0) return nullptr;
    auto it = immutable_float_arrays.find(name);
    if (it == immutable_float_arrays.end()) return nullptr;
    const std::size_t need = static_cast<std::size_t>(M) * static_cast<std::size_t>(K);
    if (need > it->second.size()) return nullptr;

    const std::string gv_name = "__sh.packed_T." + name + "." + std::to_string(M) + "x" + std::to_string(K);
    if (GlobalVariable *existing = module->getNamedGlobal(gv_name)) return existing;

    std::vector<Constant *> packed;
    packed.reserve(need);
    for (int i = 0; i < K; ++i) {
        for (int c = 0; c < M; ++c) {
            const std::size_t src_idx = static_cast<std::size_t>(c) * static_cast<std::size_t>(K) + static_cast<std::size_t>(i);
            packed.push_back(ConstantFP::get(f64Ty(), it->second[src_idx]));
        }
    }
    ArrayType *arr_ty = ArrayType::get(f64Ty(), static_cast<std::uint64_t>(need));
    GlobalVariable *gv = new GlobalVariable(
        *module, arr_ty, true, GlobalValue::PrivateLinkage,
        ConstantArray::get(arr_ty, packed), gv_name);
    gv->setUnnamedAddr(GlobalValue::UnnamedAddr::Global);
    gv->setAlignment(MaybeAlign(64));
    return gv;
}

Value *IR_Generator::splatF64Vector(Value *scalar, unsigned width) {
    auto *vec_ty = FixedVectorType::get(f64Ty(), width);
    Value *ins = Builder.CreateInsertElement(
        PoisonValue::get(vec_ty), scalar, ConstantInt::get(i32Ty(), 0, false), "splat_ins");
    std::vector<int> mask(width, 0);
    return Builder.CreateShuffleVector(ins, PoisonValue::get(vec_ty), mask, "splat_vec");
}

void IR_Generator::localizeMainOnlyGlobals() {
    if (!module || !main_function || main_function->empty() || !main_function->use_empty()) return;

    BasicBlock &entry_bb = main_function->getEntryBlock();
    std::vector<GlobalVariable *> to_localize;
    std::size_t total_localized_array_bytes = 0;

    for (GlobalVariable &gv : module->globals()) {
        if (!gv.hasInternalLinkage() || gv.isConstant() || !gv.hasInitializer()) continue;
        if (!gv.getInitializer()->isNullValue()) continue;
        const std::string name = gv.getName().str();
        if (name.rfind("__sh", 0) == 0 || name.rfind("shorthand_ai_", 0) == 0 || name.rfind("string_literal", 0) == 0) {
            continue;
        }

        Type *val_ty = gv.getValueType();
        std::size_t array_bytes = 0;
        if (val_ty->isIntegerTy(32) || val_ty->isIntegerTy(1) || val_ty->isDoubleTy()) {
            // Scalar i32/bool/double.
        } else if (auto *arr_ty = dyn_cast<ArrayType>(val_ty)) {
            Type *elem = arr_ty->getElementType();
            if (!elem->isIntegerTy(32) && !elem->isIntegerTy(1) && !elem->isDoubleTy()) continue;
            const std::uint64_t elems = arr_ty->getNumElements();
            const std::size_t elem_bytes = elem->isDoubleTy() ? 8 : 4;
            if (elems == 0 || elems > 4096 / elem_bytes) continue;
            array_bytes = static_cast<std::size_t>(elems) * elem_bytes;
            if (total_localized_array_bytes + array_bytes > 16384) continue;
        } else {
            continue;
        }

        bool safe = true;
        auto checkLeafUser = [&](User *leaf, Value *ptr_expected) -> bool {
            if (auto *ld = dyn_cast<LoadInst>(leaf)) {
                return ld->getFunction() == main_function && ld->getPointerOperand() == ptr_expected;
            }
            if (auto *st = dyn_cast<StoreInst>(leaf)) {
                return st->getFunction() == main_function &&
                       st->getPointerOperand() == ptr_expected &&
                       st->getValueOperand() != ptr_expected;
            }
            return false;
        };

        std::vector<Value *> stack = {&gv};
        std::set<Value *> visited = {&gv};
        while (!stack.empty() && safe) {
            Value *cur = stack.back();
            stack.pop_back();
            for (User *u : cur->users()) {
                if (checkLeafUser(u, cur)) continue;
                if (auto *gep = dyn_cast<GetElementPtrInst>(u)) {
                    if (gep->getFunction() != main_function || gep->getPointerOperand() != cur) {
                        safe = false;
                        break;
                    }
                    if (visited.insert(gep).second) stack.push_back(gep);
                } else if (cur == &gv) {
                    if (auto *ce = dyn_cast<ConstantExpr>(u)) {
                        if (ce->getOpcode() == Instruction::GetElementPtr && ce->getOperand(0) == &gv) {
                            for (User *cu : ce->users()) {
                                if (!checkLeafUser(cu, ce)) {
                                    safe = false;
                                    break;
                                }
                            }
                            continue;
                        }
                    }
                    safe = false;
                    break;
                } else {
                    safe = false;
                    break;
                }
            }
        }
        if (safe) {
            total_localized_array_bytes += array_bytes;
            to_localize.push_back(&gv);
        }
    }

    for (GlobalVariable *gv : to_localize) {
        // Materialize direct ConstantExpr GEP users into instructions before replacing gv with AllocaInst.
        std::vector<User *> gv_users(gv->user_begin(), gv->user_end());
        std::vector<ConstantExpr *> dead_ces;
        for (User *u : gv_users) {
            auto *ce = dyn_cast<ConstantExpr>(u);
            if (!ce) continue;
            std::vector<Use *> ce_uses;
            for (Use &use : ce->uses()) ce_uses.push_back(&use);
            SmallVector<Value *, 4> idxs;
            for (unsigned i = 1; i < ce->getNumOperands(); ++i) idxs.push_back(ce->getOperand(i));
            const bool is_inbounds = cast<GEPOperator>(ce)->isInBounds();
            for (Use *use_ptr : ce_uses) {
                Instruction *user_inst = cast<Instruction>(use_ptr->getUser());
                IRBuilder<> gb(user_inst);
                Value *gep = is_inbounds
                    ? gb.CreateInBoundsGEP(gv->getValueType(), gv, idxs, "loc_gep")
                    : gb.CreateGEP(gv->getValueType(), gv, idxs, "loc_gep");
                use_ptr->set(gep);
            }
            dead_ces.push_back(ce);
        }
        for (ConstantExpr *ce : dead_ces) {
            if (ce->use_empty()) ce->destroyConstant();
        }
        gv->removeDeadConstantUsers();

        bool has_non_inst_user = false;
        for (User *u : gv->users()) {
            if (!isa<Instruction>(u)) {
                has_non_inst_user = true;
                break;
            }
        }
        if (has_non_inst_user) continue;

        Type *val_ty = gv->getValueType();
        Instruction *insert_pt = nullptr;
        for (Instruction &inst : entry_bb) {
            if (!isa<AllocaInst>(&inst)) {
                insert_pt = &inst;
                break;
            }
        }
        if (!insert_pt) continue;
        AllocaInst *local = createEntryBlockAlloca(main_function, val_ty, gv->getName().str() + ".local");
        IRBuilder<> eb(insert_pt);
        if (auto *arr_ty = dyn_cast<ArrayType>(val_ty)) {
            local->setAlignment(Align(64));
            const std::size_t elem_bytes = arr_ty->getElementType()->isDoubleTy() ? 8 : 4;
            const std::uint64_t total_bytes = arr_ty->getNumElements() * elem_bytes;
            eb.CreateMemSet(local, eb.getInt8(0), total_bytes, MaybeAlign(64));
        } else {
            eb.CreateStore(Constant::getNullValue(val_ty), local);
        }

        gv->replaceAllUsesWith(local);
        gv->eraseFromParent();
    }
}

bool IR_Generator::blockHasDeclOrNonLocalControl(AST_STATEMENTS_BLOCK *blk) {
    if (!blk) return true;
    for (AST_STATEMENT_RULE *stmt : blk->statements) {
        if (!stmt) continue;
        if (dynamic_cast<AST_DATA_DECLARATION_BLOCK *>(stmt) != nullptr ||
            dynamic_cast<AST_BREAK *>(stmt) != nullptr ||
            dynamic_cast<AST_CONTINUE *>(stmt) != nullptr ||
            dynamic_cast<AST_RETURN_STATEMENT *>(stmt) != nullptr ||
            dynamic_cast<AST_GOTO_STATEMENT_RULE *>(stmt) != nullptr ||
            dynamic_cast<AST_LABEL_RULE *>(stmt) != nullptr) {
            return true;
        }
        if (auto *sub = dynamic_cast<AST_STATEMENTS_BLOCK *>(stmt)) {
            if (blockHasDeclOrNonLocalControl(sub)) return true;
        } else if (auto *if_s = dynamic_cast<AST_IF_STATEMENT *>(stmt)) {
            if (blockHasDeclOrNonLocalControl(if_s->if_block)) return true;
        } else if (auto *ife_s = dynamic_cast<AST_IF_ELSE_STATEMENT *>(stmt)) {
            if (blockHasDeclOrNonLocalControl(ife_s->if_block) ||
                blockHasDeclOrNonLocalControl(ife_s->else_block)) return true;
        } else if (auto *for_s = dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(stmt)) {
            if (blockHasDeclOrNonLocalControl(for_s->for_block)) return true;
        } else if (auto *wh_s = dynamic_cast<AST_WHILE_LOOP_STATEMENT_RULE *>(stmt)) {
            if (blockHasDeclOrNonLocalControl(wh_s->while_block)) return true;
        }
    }
    return false;
}

bool IR_Generator::tryEmitUnrollAndJamReductionLoop(AST_FOR_LOOP_STATEMENT_RULE *for_statement) {
    if (!for_statement || !for_statement->for_block || blockHasDeclOrNonLocalControl(for_statement->for_block)) return false;
    auto *outer_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(for_statement->variable);
    auto *outer_from = dynamic_cast<AST_LITERAL *>(for_statement->from);
    auto *outer_step = dynamic_cast<AST_LITERAL *>(for_statement->step);
    auto *outer_to = dynamic_cast<AST_LITERAL *>(for_statement->to);
    if (!outer_var || !outer_from || !outer_step || !outer_to) return false;
    if (outer_from->int_literal != 0 || outer_step->int_literal != 1) return false;
    const int M = outer_to->int_literal;
    if (M < 2 || M > 128) return false;
    if (variableType(outer_var->variable_name, false) != ShortType::Int) return false;

    const auto &stmts = for_statement->for_block->statements;
    if (stmts.size() < 3 || stmts.size() > 5) return false;

    auto *init_assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(stmts[0]);
    if (!init_assign) return false;
    auto *acc_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(init_assign->variable);
    if (!acc_var || variableType(acc_var->variable_name, false) != ShortType::Float) return false;
    if (expressionContainsCall(init_assign->expression) ||
        expressionReferencesVar(init_assign->expression, acc_var->variable_name)) {
        return false;
    }

    std::size_t idx_pos = 1;
    AST_SIMPLE_VARIABLE *pre_inner_var = nullptr;
    if (dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(stmts[1]) == nullptr) {
        auto *pre_assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(stmts[1]);
        if (!pre_assign) return false;
        pre_inner_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(pre_assign->variable);
        auto *pre_lit = dynamic_cast<AST_LITERAL *>(pre_assign->expression);
        if (!pre_inner_var || !pre_lit || pre_lit->int_literal != 0) return false;
        idx_pos = 2;
    }
    if (idx_pos + 1 >= stmts.size()) return false;

    auto *inner_loop = dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(stmts[idx_pos]);
    if (!inner_loop || !inner_loop->for_block || blockHasDeclOrNonLocalControl(inner_loop->for_block)) return false;

    auto *inner_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(inner_loop->variable);
    auto *inner_from = dynamic_cast<AST_LITERAL *>(inner_loop->from);
    auto *inner_step = dynamic_cast<AST_LITERAL *>(inner_loop->step);
    auto *inner_to = dynamic_cast<AST_LITERAL *>(inner_loop->to);
    if (!inner_var || !inner_from || !inner_step || !inner_to) return false;
    if (pre_inner_var && pre_inner_var->variable_name != inner_var->variable_name) return false;
    if (inner_from->int_literal != 0 || inner_step->int_literal != 1 || inner_to->int_literal < 1) return false;
    if (variableType(inner_var->variable_name, false) != ShortType::Int) return false;
    const int K = inner_to->int_literal;

    const auto &inner_stmts = inner_loop->for_block->statements;
    if (inner_stmts.size() != 1 && inner_stmts.size() != 2) return false;

    AST_ASSIGNMENT_RULE *idx_assign = nullptr;
    AST_SIMPLE_VARIABLE *idx_var = nullptr;
    AST_ASSIGNMENT_RULE *acc_update = nullptr;
    if (inner_stmts.size() == 2) {
        idx_assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(inner_stmts[0]);
        acc_update = dynamic_cast<AST_ASSIGNMENT_RULE *>(inner_stmts[1]);
        if (!idx_assign) return false;
        idx_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(idx_assign->variable);
        if (!idx_var || variableType(idx_var->variable_name, false) != ShortType::Int) return false;
        if (expressionContainsCall(idx_assign->expression) ||
            expressionReferencesVar(idx_assign->expression, idx_var->variable_name) ||
            expressionReferencesVar(idx_assign->expression, acc_var->variable_name)) {
            return false;
        }
    } else {
        acc_update = dynamic_cast<AST_ASSIGNMENT_RULE *>(inner_stmts[0]);
    }
    if (!acc_update) return false;
    auto *acc_lhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(acc_update->variable);
    auto *acc_bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(acc_update->expression);
    if (!acc_lhs || acc_lhs->variable_name != acc_var->variable_name || !acc_bin || acc_bin->op != PLUS) return false;
    auto *acc_add_lhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(acc_bin->left);
    if (!acc_add_lhs || acc_add_lhs->variable_name != acc_var->variable_name) return false;
    AST_EXPRESSION_RULE *term_expr = acc_bin->right;
    if (!term_expr || expressionContainsCall(term_expr) ||
        expressionReferencesVar(term_expr, acc_var->variable_name)) {
        return false;
    }

    enum class EpilogueKind { Argmax, LinearStore, ReluStore };
    EpilogueKind ep_kind = EpilogueKind::Argmax;
    AST_SIMPLE_VARIABLE *max_var = nullptr;
    AST_SIMPLE_VARIABLE *best_var = nullptr;
    AST_ARRAY_VARIABLE *out_arr = nullptr;
    AST_EXPRESSION_RULE *out_base = nullptr;

    const std::size_t rem_stmts = stmts.size() - (idx_pos + 1);
    auto matchOutStore = [&](AST_STATEMENT_RULE *st) -> bool {
        auto *store_assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(st);
        if (!store_assign) return false;
        auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(store_assign->variable);
        auto *rhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(store_assign->expression);
        if (!av || av->tensor_element || !rhs || rhs->variable_name != acc_var->variable_name) return false;
        if (variableType(av->array_name, true) != ShortType::Float) return false;
        if (expressionContainsCall(av->index) || expressionHasDivOrMod(av->index)) return false;

        AST_EXPRESSION_RULE *base = nullptr;
        if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(av->index)) {
            if (sv->variable_name != outer_var->variable_name) return false;
        } else if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(av->index)) {
            if (bin->op != PLUS) return false;
            auto *l_sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(bin->left);
            auto *r_sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(bin->right);
            if (l_sv && l_sv->variable_name == outer_var->variable_name &&
                !expressionReferencesVar(bin->right, outer_var->variable_name)) {
                base = bin->right;
            } else if (r_sv && r_sv->variable_name == outer_var->variable_name &&
                       !expressionReferencesVar(bin->left, outer_var->variable_name)) {
                base = bin->left;
            } else {
                return false;
            }
        } else {
            return false;
        }
        out_arr = av;
        out_base = base;
        return true;
    };

    if (rem_stmts == 1) {
        if (auto *argmax_if = dynamic_cast<AST_IF_STATEMENT *>(stmts[idx_pos + 1])) {
            if (!argmax_if->if_block || blockHasDeclOrNonLocalControl(argmax_if->if_block)) return false;
            auto *cmp_bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(argmax_if->condition);
            if (!cmp_bin || cmp_bin->op != GREATER) return false;
            auto *cmp_lhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(cmp_bin->left);
            max_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(cmp_bin->right);
            if (!cmp_lhs || !max_var || cmp_lhs->variable_name != acc_var->variable_name) return false;
            if (variableType(max_var->variable_name, false) != ShortType::Float) return false;

            const auto &if_stmts = argmax_if->if_block->statements;
            if (if_stmts.size() != 2) return false;
            auto *max_assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(if_stmts[0]);
            auto *best_assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(if_stmts[1]);
            if (!max_assign || !best_assign) return false;
            auto *max_lhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(max_assign->variable);
            auto *max_rhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(max_assign->expression);
            best_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(best_assign->variable);
            auto *best_rhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(best_assign->expression);
            if (!max_lhs || !max_rhs || !best_var || !best_rhs) return false;
            if (max_lhs->variable_name != max_var->variable_name ||
                max_rhs->variable_name != acc_var->variable_name ||
                best_rhs->variable_name != outer_var->variable_name ||
                variableType(best_var->variable_name, false) != ShortType::Int) {
                return false;
            }
            ep_kind = EpilogueKind::Argmax;
        } else if (matchOutStore(stmts[idx_pos + 1])) {
            ep_kind = EpilogueKind::LinearStore;
        } else {
            return false;
        }
    } else if (rem_stmts == 2) {
        auto *relu_if = dynamic_cast<AST_IF_STATEMENT *>(stmts[idx_pos + 1]);
        if (!relu_if || !relu_if->if_block || blockHasDeclOrNonLocalControl(relu_if->if_block)) return false;
        auto *cmp_bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(relu_if->condition);
        if (!cmp_bin || cmp_bin->op != LESS) return false;
        auto *cmp_lhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(cmp_bin->left);
        auto *cmp_rhs = dynamic_cast<AST_FLOAT_LITERAL *>(cmp_bin->right);
        if (!cmp_lhs || cmp_lhs->variable_name != acc_var->variable_name || !cmp_rhs || cmp_rhs->value != 0.0) {
            return false;
        }
        const auto &relu_stmts = relu_if->if_block->statements;
        if (relu_stmts.size() != 1) return false;
        auto *relu_assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(relu_stmts[0]);
        if (!relu_assign) return false;
        auto *relu_lhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(relu_assign->variable);
        auto *relu_rhs = dynamic_cast<AST_FLOAT_LITERAL *>(relu_assign->expression);
        if (!relu_lhs || relu_lhs->variable_name != acc_var->variable_name ||
            !relu_rhs || relu_rhs->value != 0.0 || std::signbit(relu_rhs->value)) {
            return false;
        }
        if (!matchOutStore(stmts[idx_pos + 2])) return false;
        ep_kind = EpilogueKind::ReluStore;
    } else {
        return false;
    }

    // Ensure all scalar variables involved are pairwise distinct and not read across roles.
    std::set<std::string> roles = {
        outer_var->variable_name,
        inner_var->variable_name,
        acc_var->variable_name
    };
    if (roles.size() != 3) return false;
    if (idx_var && !roles.insert(idx_var->variable_name).second) return false;
    if (ep_kind == EpilogueKind::Argmax) {
        if (!roles.insert(max_var->variable_name).second) return false;
        if (!roles.insert(best_var->variable_name).second) return false;
    }
    if (expressionReferencesVar(init_assign->expression, inner_var->variable_name) ||
        (idx_var && expressionReferencesVar(init_assign->expression, idx_var->variable_name))) {
        return false;
    }
    if (ep_kind == EpilogueKind::Argmax) {
        if (expressionReferencesVar(init_assign->expression, max_var->variable_name) ||
            expressionReferencesVar(init_assign->expression, best_var->variable_name) ||
            expressionReferencesVar(term_expr, max_var->variable_name) ||
            expressionReferencesVar(term_expr, best_var->variable_name)) {
            return false;
        }
        if (idx_assign &&
            (expressionReferencesVar(idx_assign->expression, max_var->variable_name) ||
             expressionReferencesVar(idx_assign->expression, best_var->variable_name))) {
            return false;
        }
    } else {
        // Store epilogues must not alias or read out_arr inside initialization, reduction, or base index.
        const std::string &out_name = out_arr->array_name;
        if (roles.count(out_name) > 0) return false;
        if (expressionReferencesVar(init_assign->expression, out_name) ||
            expressionReferencesVar(term_expr, out_name) ||
            (idx_assign && expressionReferencesVar(idx_assign->expression, out_name)) ||
            (out_base && (expressionReferencesAnyVar(out_base, roles) ||
                          expressionReferencesVar(out_base, out_name)))) {
            return false;
        }
    }

    // Verify all array accesses inside init_assign, out_arr, idx_assign, and term_expr are statically in bounds
    // so fission + unroll-and-jam preserves exact runtime error semantics even on malformed inputs.
    std::map<std::string, StaticIntInterval> check_intervals = static_int_intervals;
    check_intervals[outer_var->variable_name] = {true, 0, M - 1};
    check_intervals.erase(inner_var->variable_name);
    if (!expressionArraysStaticallyInBounds(init_assign->expression, check_intervals)) return false;
    if (out_arr && !expressionArraysStaticallyInBounds(out_arr, check_intervals)) return false;
    check_intervals[inner_var->variable_name] = {true, 0, K - 1};
    if (idx_assign) {
        if (!expressionArraysStaticallyInBounds(idx_assign->expression, check_intervals)) return false;
        const auto idx_iv = evaluateStaticIntIntervalWith(idx_assign->expression, check_intervals);
        if (idx_iv.known) check_intervals[idx_var->variable_name] = idx_iv;
        else check_intervals.erase(idx_var->variable_name);
    }
    if (!expressionArraysStaticallyInBounds(term_expr, check_intervals)) return false;

    // Resolve out_arr LLVM storage if storing to an output array.
    Value *out_arr_ptr = nullptr;
    ArrayType *out_arr_ty = nullptr;
    if (out_arr) {
        Value *local_ptr = symbol_table_obj.return_locals(out_arr->array_name);
        GlobalVariable *gv_ptr = module->getNamedGlobal(out_arr->array_name);
        out_arr_ptr = local_ptr ? local_ptr : gv_ptr;
        Type *stored_ty = nullptr;
        if (auto *al = dyn_cast_or_null<AllocaInst>(local_ptr)) stored_ty = al->getAllocatedType();
        else if (gv_ptr) stored_ty = gv_ptr->getValueType();
        out_arr_ty = dyn_cast_or_null<ArrayType>(stored_ty);
        if (!out_arr_ptr || !out_arr_ty) return false;
    }

    // Attempt to match an explicit outer-SIMD vectorizable dot-product term:
    //   term_expr == inv_expr * w_arr[w_base + outer_var]   (UnitStrideOuter)
    //   OR        == inv_expr * W_const[outer_var * K + inner_var] (StridedConstantOuter -> auto-transpose!)
    struct SimdTermMatch {
        bool matched = false;
        bool inv_is_left = true;
        bool is_transposed_const = false;
        AST_EXPRESSION_RULE *inv_expr = nullptr;
        AST_EXPRESSION_RULE *w_base_expr = nullptr;
        Value *w_ptr = nullptr;
        ArrayType *w_arr_ty = nullptr;
    } simd;

    if (!idx_assign) {
        auto *term_bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(term_expr);
        if (term_bin && term_bin->op == MULTIPLY) {
            auto tryMatchSide = [&](AST_EXPRESSION_RULE *cand_w, AST_EXPRESSION_RULE *cand_inv, bool inv_left) -> bool {
                auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(cand_w);
                if (!av || av->tensor_element || variableType(av->array_name, true) != ShortType::Float) return false;
                if (expressionReferencesVar(cand_inv, outer_var->variable_name)) return false;

                // Match unit-stride outer access: av->index == outer_var OR (w_base + outer_var)
                AST_EXPRESSION_RULE *base_e = nullptr;
                bool unit_stride = false;
                if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(av->index)) {
                    if (sv->variable_name == outer_var->variable_name) unit_stride = true;
                } else if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(av->index)) {
                    if (bin->op == PLUS) {
                        auto *l_sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(bin->left);
                        auto *r_sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(bin->right);
                        if (l_sv && l_sv->variable_name == outer_var->variable_name &&
                            !expressionReferencesVar(bin->right, outer_var->variable_name) &&
                            !expressionContainsArray(bin->right)) {
                            base_e = bin->right;
                            unit_stride = true;
                        } else if (r_sv && r_sv->variable_name == outer_var->variable_name &&
                                   !expressionReferencesVar(bin->left, outer_var->variable_name) &&
                                   !expressionContainsArray(bin->left)) {
                            base_e = bin->left;
                            unit_stride = true;
                        }
                    }
                }
                if (unit_stride) {
                    Value *lp = symbol_table_obj.return_locals(av->array_name);
                    GlobalVariable *gp = module->getNamedGlobal(av->array_name);
                    Value *wp = lp ? lp : gp;
                    Type *sty = nullptr;
                    if (auto *al = dyn_cast_or_null<AllocaInst>(lp)) sty = al->getAllocatedType();
                    else if (gp) sty = gp->getValueType();
                    ArrayType *aty = dyn_cast_or_null<ArrayType>(sty);
                    if (wp && aty && aty->getElementType()->isDoubleTy()) {
                        simd.matched = true;
                        simd.inv_is_left = inv_left;
                        simd.is_transposed_const = false;
                        simd.inv_expr = cand_inv;
                        simd.w_base_expr = base_e;
                        simd.w_ptr = wp;
                        simd.w_arr_ty = aty;
                        return true;
                    }
                }

                // Match strided constant global access: W[outer_var * K + inner_var] (or commuted forms)
                auto isOuterMulK = [&](AST_EXPRESSION_RULE *e) -> bool {
                    auto *mul = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(e);
                    if (!mul || mul->op != MULTIPLY) return false;
                    auto *l_sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(mul->left);
                    auto *r_sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(mul->right);
                    auto *l_lit = dynamic_cast<AST_LITERAL *>(mul->left);
                    auto *r_lit = dynamic_cast<AST_LITERAL *>(mul->right);
                    return (l_sv && l_sv->variable_name == outer_var->variable_name && r_lit && r_lit->int_literal == K) ||
                           (r_sv && r_sv->variable_name == outer_var->variable_name && l_lit && l_lit->int_literal == K);
                };
                auto isInnerVar = [&](AST_EXPRESSION_RULE *e) -> bool {
                    auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(e);
                    return sv && sv->variable_name == inner_var->variable_name;
                };

                if (symbol_table_obj.return_locals(av->array_name) == nullptr &&
                    immutable_float_arrays.count(av->array_name) > 0) {
                    bool strided_match = false;
                    if (auto *plus = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(av->index); plus && plus->op == PLUS) {
                        strided_match = (isOuterMulK(plus->left) && isInnerVar(plus->right)) ||
                                        (isOuterMulK(plus->right) && isInnerVar(plus->left));
                    }
                    if (strided_match) {
                        if (GlobalVariable *packed = getOrCreateTransposedConstantGlobal(av->array_name, M, K)) {
                            simd.matched = true;
                            simd.inv_is_left = inv_left;
                            simd.is_transposed_const = true;
                            simd.inv_expr = cand_inv;
                            simd.w_base_expr = nullptr;
                            simd.w_ptr = packed;
                            simd.w_arr_ty = cast<ArrayType>(packed->getValueType());
                            return true;
                        }
                    }
                }
                return false;
            };

            if (!tryMatchSide(term_bin->right, term_bin->left, true)) {
                tryMatchSide(term_bin->left, term_bin->right, false);
            }
        }
    }

    // Pattern verified! Emit Strip-Mined Loop Fission + Outer-SIMD Unroll-and-Jam + Epilogue.
    Function *funct = Builder.GetInsertBlock()->getParent();
    const auto saved_intervals = static_int_intervals;

    outer_var->accept(*this);
    Value *outer_var_ptr = ret;
    load_variable = 0;

    inner_var->accept(*this);
    Value *inner_var_ptr = ret;
    load_variable = 0;

    acc_var->accept(*this);
    Value *acc_var_ptr = ret;
    load_variable = 0;

    Value *max_var_ptr = nullptr;
    Value *best_var_ptr = nullptr;
    Value *cur_max = nullptr;
    Value *cur_best = nullptr;
    if (ep_kind == EpilogueKind::Argmax) {
        max_var->accept(*this);
        max_var_ptr = ret;
        load_variable = 0;

        best_var->accept(*this);
        best_var_ptr = ret;
        load_variable = 0;

        cur_max = typedLoad(max_var_ptr, f64Ty(), "jam_max_init");
        cur_best = typedLoad(best_var_ptr, i32Ty(), "jam_best_init");
    }

    Value *out_base_val = nullptr;
    if (out_arr && out_base) {
        static_int_intervals = saved_intervals;
        out_base->accept(*this);
        out_base_val = asI32(get_expression());
        load_variable = 0;
    }

    constexpr int kTileM = 16;
    std::vector<AllocaInst *> scalar_acc_slots;
    if (!simd.matched) {
        const int max_tile = std::min(M, kTileM);
        scalar_acc_slots.resize(static_cast<std::size_t>(max_tile));
        for (int lc = 0; lc < max_tile; ++lc) {
            scalar_acc_slots[static_cast<std::size_t>(lc)] =
                createEntryBlockAlloca(funct, f64Ty(), "jam_acc_" + std::to_string(lc));
        }
    }

    Value *last_acc = nullptr;
    Value *f64_zero = ConstantFP::get(f64Ty(), 0.0);

    for (int c_start = 0; c_start < M; c_start += kTileM) {
        const int c_end = std::min(M, c_start + kTileM);
        const int tile_w = c_end - c_start;

        // Stage 1: Fissioned accumulator initialization for tile c = c_start .. c_end - 1.
        std::vector<Value *> init_vals(static_cast<std::size_t>(tile_w));
        for (int lc = 0; lc < tile_w; ++lc) {
            const int c = c_start + lc;
            Builder.CreateStore(ConstantInt::get(i32Ty(), c, true), outer_var_ptr);
            static_int_intervals[outer_var->variable_name] = {true, c, c};
            init_assign->expression->accept(*this);
            Value *init_val = asExactLoweredType(get_expression(), ShortType::Float);
            init_vals[static_cast<std::size_t>(lc)] = init_val;
            if (!simd.matched) {
                Builder.CreateStore(init_val, scalar_acc_slots[static_cast<std::size_t>(lc)]);
            }
        }

        if (simd.matched) {
            // Greedy power-of-two chunking parameterized by TargetTransformInfo register width.
            const unsigned max_vec_w = targetF64VectorWidth(funct);
            struct VecChunk {
                int local_off = 0;
                int abs_off = 0;
                unsigned width = 1;
                Type *ty = nullptr;
                Value *init_val = nullptr;
                PHINode *phi = nullptr;
            };
            std::vector<VecChunk> chunks;
            int pos = 0;
            while (pos < tile_w) {
                unsigned w = max_vec_w;
                while (w > 1 && static_cast<int>(w) > (tile_w - pos))
                    w >>= 1;
                Type *cty = (w == 1) ? f64Ty() : static_cast<Type *>(FixedVectorType::get(f64Ty(), w));
                Value *iv = nullptr;
                if (w == 1) {
                    iv = init_vals[static_cast<std::size_t>(pos)];
                } else {
                    iv = PoisonValue::get(cty);
                    for (unsigned lane = 0; lane < w; ++lane) {
                        iv = Builder.CreateInsertElement(
                            iv,
                            init_vals[static_cast<std::size_t>(pos + static_cast<int>(lane))],
                            ConstantInt::get(i32Ty(), static_cast<int>(lane), false),
                            "init_pack");
                    }
                }
                chunks.push_back(VecChunk{pos, c_start + pos, w, cty, iv, nullptr});
                pos += static_cast<int>(w);
            }

            BasicBlock *preheader_BB = Builder.GetInsertBlock();
            BasicBlock *cond_BB = BasicBlock::Create(ShortGlobalContext, "simd_for_cond", funct);
            BasicBlock *body_BB = BasicBlock::Create(ShortGlobalContext, "simd_for_body", funct);
            BasicBlock *after_BB = BasicBlock::Create(ShortGlobalContext, "simd_for_after", funct);
            Builder.CreateBr(cond_BB);

            Builder.SetInsertPoint(cond_BB);
            PHINode *i_phi = Builder.CreatePHI(i32Ty(), 2, "simd_i");
            i_phi->addIncoming(ConstantInt::get(i32Ty(), 0, true), preheader_BB);
            for (std::size_t g = 0; g < chunks.size(); ++g) {
                PHINode *phi = Builder.CreatePHI(chunks[g].ty, 2, "simd_acc_" + std::to_string(g));
                phi->addIncoming(chunks[g].init_val, preheader_BB);
                chunks[g].phi = phi;
            }
            Value *cond = Builder.CreateICmpSLT(i_phi, ConstantInt::get(i32Ty(), K, true), "simd_cond");
            Builder.CreateCondBr(cond, body_BB, after_BB);

            Builder.SetInsertPoint(body_BB);
            Builder.CreateStore(i_phi, inner_var_ptr);
            static_int_intervals[inner_var->variable_name] = {true, 0, K - 1};
            static_int_intervals.erase(outer_var->variable_name);

            simd.inv_expr->accept(*this);
            Value *inv_scalar = asExactLoweredType(get_expression(), ShortType::Float);
            Value *base_idx_val = nullptr;
            if (simd.is_transposed_const) {
                base_idx_val = Builder.CreateMul(i_phi, ConstantInt::get(i32Ty(), M, true), "tr_row_off");
            } else if (simd.w_base_expr) {
                simd.w_base_expr->accept(*this);
                base_idx_val = asI32(get_expression());
            }

            std::map<unsigned, Value *> inv_vecs;
            for (auto &chk : chunks) {
                Value *idx_val = base_idx_val
                    ? (chk.abs_off == 0
                        ? base_idx_val
                        : Builder.CreateAdd(base_idx_val, ConstantInt::get(i32Ty(), chk.abs_off, true), "vec_idx"))
                    : ConstantInt::get(i32Ty(), chk.abs_off, true);
                Value *elem_ptr = Builder.CreateInBoundsGEP(
                    simd.w_arr_ty, simd.w_ptr, {ConstantInt::get(i32Ty(), 0, true), idx_val}, "vec_elem_ptr");
                Value *w_val = nullptr;
                Value *inv_op = nullptr;
                if (chk.width == 1) {
                    LoadInst *ld = Builder.CreateLoad(f64Ty(), elem_ptr, "w_scalar_ld");
                    ld->setAlignment(Align(8));
                    attachTBAAMetadata(ld, ShortType::Float, true);
                    w_val = ld;
                    inv_op = inv_scalar;
                } else {
                    auto it = inv_vecs.find(chk.width);
                    if (it == inv_vecs.end()) {
                        Value *splat = splatF64Vector(inv_scalar, chk.width);
                        inv_vecs[chk.width] = splat;
                        inv_op = splat;
                    } else {
                        inv_op = it->second;
                    }
                    Value *vec_ptr = elem_ptr;
#if LLVM_VERSION_MAJOR < 15
                    vec_ptr = Builder.CreateBitCast(elem_ptr, PointerType::get(chk.ty, 0), "w_vec_ptr");
#endif
                    LoadInst *ld = Builder.CreateLoad(chk.ty, vec_ptr, "w_vec_ld");
                    ld->setAlignment(Align(8));
                    attachTBAAMetadata(ld, ShortType::Float, true);
                    w_val = ld;
                }
                Value *lhs_op = simd.inv_is_left ? inv_op : w_val;
                Value *rhs_op = simd.inv_is_left ? w_val : inv_op;
                Value *acc_next = emitFmaOrMulAdd(lhs_op, rhs_op, chk.phi, "simd_fma");
                chk.phi->addIncoming(acc_next, body_BB);
            }
            Value *i_next = Builder.CreateAdd(i_phi, ConstantInt::get(i32Ty(), 1, true), "simd_next_i");
            i_phi->addIncoming(i_next, body_BB);
            BranchInst *simd_latch = Builder.CreateBr(cond_BB);
            attachLoopVectorizeMetadata(simd_latch);

            // Stage 3: Extract vector lanes and execute epilogue across tile c = c_start .. c_end - 1.
            Builder.SetInsertPoint(after_BB);
            for (const auto &chk : chunks) {
                for (unsigned lane = 0; lane < chk.width; ++lane) {
                    const int c = chk.abs_off + static_cast<int>(lane);
                    Value *acc_c = (chk.width == 1)
                        ? static_cast<Value *>(chk.phi)
                        : Builder.CreateExtractElement(
                              chk.phi, ConstantInt::get(i32Ty(), static_cast<int>(lane), false), "simd_lane");
                    if (ep_kind == EpilogueKind::Argmax) {
                        last_acc = acc_c;
                        Value *is_greater = Builder.CreateFCmpOGT(acc_c, cur_max, "jam_argmax_cmp");
                        cur_max = Builder.CreateSelect(is_greater, acc_c, cur_max, "jam_max_sel");
                        cur_best = Builder.CreateSelect(is_greater, ConstantInt::get(i32Ty(), c, true), cur_best, "jam_best_sel");
                    } else {
                        Value *store_v = acc_c;
                        if (ep_kind == EpilogueKind::ReluStore) {
                            Value *is_lt = Builder.CreateFCmpOLT(acc_c, f64_zero, "relu_lt_zero");
                            store_v = Builder.CreateSelect(is_lt, f64_zero, acc_c, "relu_sel");
                        }
                        last_acc = store_v;
                        Value *out_idx = out_base_val
                            ? Builder.CreateAdd(out_base_val, ConstantInt::get(i32Ty(), c, true), "out_idx")
                            : ConstantInt::get(i32Ty(), c, true);
                        Value *out_ptr = Builder.CreateInBoundsGEP(
                            out_arr_ty, out_arr_ptr, {ConstantInt::get(i32Ty(), 0, true), out_idx}, "out_ptr");
                        StoreInst *out_st = Builder.CreateStore(store_v, out_ptr);
                        attachTBAAMetadata(out_st, ShortType::Float, true);
                    }
                }
            }
        } else {
            // General scalar unroll-and-jammed tile over inner_var = 0 .. K-1.
            Builder.CreateStore(ConstantInt::get(i32Ty(), 0, true), inner_var_ptr);
            BasicBlock *cond_BB = BasicBlock::Create(ShortGlobalContext, "jam_for_cond", funct);
            BasicBlock *body_BB = BasicBlock::Create(ShortGlobalContext, "jam_for_body", funct);
            BasicBlock *after_BB = BasicBlock::Create(ShortGlobalContext, "jam_for_after", funct);
            Builder.CreateBr(cond_BB);

            Builder.SetInsertPoint(cond_BB);
            Value *cur_i = typedLoad(inner_var_ptr, i32Ty(), "jam_i");
            Value *cond = Builder.CreateICmpSLT(cur_i, ConstantInt::get(i32Ty(), K, true), "jam_cond");
            Builder.CreateCondBr(cond, body_BB, after_BB);

            Builder.SetInsertPoint(body_BB);
            static_int_intervals[inner_var->variable_name] = {true, 0, K - 1};
            for (int lc = 0; lc < tile_w; ++lc) {
                const int c = c_start + lc;
                Builder.CreateStore(ConstantInt::get(i32Ty(), c, true), outer_var_ptr);
                static_int_intervals[outer_var->variable_name] = {true, c, c};
                if (idx_assign) {
                    idx_assign->accept(*this);
                }
                term_expr->accept(*this);
                Value *term_val = asExactLoweredType(get_expression(), ShortType::Float);
                Value *prev_acc = typedLoad(scalar_acc_slots[static_cast<std::size_t>(lc)], f64Ty(), "jam_acc_load");
                Value *next_acc = Builder.CreateFAdd(prev_acc, term_val, "jam_acc_add");
                Builder.CreateStore(next_acc, scalar_acc_slots[static_cast<std::size_t>(lc)]);
            }
            Value *next_i = Builder.CreateAdd(typedLoad(inner_var_ptr, i32Ty()), ConstantInt::get(i32Ty(), 1, true), "jam_next_i");
            Builder.CreateStore(next_i, inner_var_ptr);
            Builder.CreateBr(cond_BB);

            Builder.SetInsertPoint(after_BB);
            for (int lc = 0; lc < tile_w; ++lc) {
                const int c = c_start + lc;
                Value *acc_c = typedLoad(scalar_acc_slots[static_cast<std::size_t>(lc)], f64Ty(), "jam_acc_final");
                if (ep_kind == EpilogueKind::Argmax) {
                    last_acc = acc_c;
                    Value *is_greater = Builder.CreateFCmpOGT(acc_c, cur_max, "jam_argmax_cmp");
                    cur_max = Builder.CreateSelect(is_greater, acc_c, cur_max, "jam_max_sel");
                    cur_best = Builder.CreateSelect(is_greater, ConstantInt::get(i32Ty(), c, true), cur_best, "jam_best_sel");
                } else {
                    Value *store_v = acc_c;
                    if (ep_kind == EpilogueKind::ReluStore) {
                        Value *is_lt = Builder.CreateFCmpOLT(acc_c, f64_zero, "relu_lt_zero");
                        store_v = Builder.CreateSelect(is_lt, f64_zero, acc_c, "relu_sel");
                    }
                    last_acc = store_v;
                    Value *out_idx = out_base_val
                        ? Builder.CreateAdd(out_base_val, ConstantInt::get(i32Ty(), c, true), "out_idx")
                        : ConstantInt::get(i32Ty(), c, true);
                    Value *out_ptr = Builder.CreateInBoundsGEP(
                        out_arr_ty, out_arr_ptr, {ConstantInt::get(i32Ty(), 0, true), out_idx}, "out_ptr");
                    Builder.CreateStore(store_v, out_ptr);
                }
            }
        }
    }

    if (last_acc) Builder.CreateStore(last_acc, acc_var_ptr);
    if (ep_kind == EpilogueKind::Argmax) {
        Builder.CreateStore(cur_max, max_var_ptr);
        Builder.CreateStore(cur_best, best_var_ptr);
    }
    Builder.CreateStore(ConstantInt::get(i32Ty(), M, true), outer_var_ptr);
    Builder.CreateStore(ConstantInt::get(i32Ty(), K, true), inner_var_ptr);

    static_int_intervals = saved_intervals;
    static_int_intervals[outer_var->variable_name] = {true, M, M};
    static_int_intervals[inner_var->variable_name] = {true, K, K};
    if (ep_kind == EpilogueKind::Argmax) {
        static_int_intervals[best_var->variable_name] = {false, 0, 0};
    }
    if (idx_var) static_int_intervals.erase(idx_var->variable_name);
    load_variable = 0;
    return true;
}

bool IR_Generator::tryEmitStep4TiledSimd(AST_FOR_LOOP_STATEMENT_RULE *for_statement) {
    if (!for_statement || !for_statement->for_block || blockHasDeclOrNonLocalControl(for_statement->for_block)) return false;
    auto *outer_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(for_statement->variable);
    auto *outer_from = dynamic_cast<AST_LITERAL *>(for_statement->from);
    auto *outer_step = dynamic_cast<AST_LITERAL *>(for_statement->step);
    auto *outer_to = dynamic_cast<AST_LITERAL *>(for_statement->to);
    if (!outer_var || !outer_from || !outer_step || !outer_to) return false;
    const int M0 = outer_from->int_literal;
    const int M1 = outer_to->int_literal;
    if (M0 < 0 || outer_step->int_literal != 4 || M1 <= M0 || ((M1 - M0) % 4) != 0) return false;
    if (variableType(outer_var->variable_name, false) != ShortType::Int) return false;

    const auto &stmts = for_statement->for_block->statements;
    if (stmts.size() < 9 || stmts.size() > 14) return false;

    std::array<AST_ASSIGNMENT_RULE *, 4> init_assigns{};
    std::array<AST_SIMPLE_VARIABLE *, 4> acc_vars{};
    std::set<std::string> acc_names;
    for (int c = 0; c < 4; ++c) {
        init_assigns[c] = dynamic_cast<AST_ASSIGNMENT_RULE *>(stmts[static_cast<std::size_t>(c)]);
        if (!init_assigns[c]) return false;
        acc_vars[c] = dynamic_cast<AST_SIMPLE_VARIABLE *>(init_assigns[c]->variable);
        if (!acc_vars[c] || variableType(acc_vars[c]->variable_name, false) != ShortType::Float) return false;
        if (acc_vars[c]->variable_name == outer_var->variable_name) return false;
        if (!acc_names.insert(acc_vars[c]->variable_name).second) return false;
        if (expressionContainsCall(init_assigns[c]->expression)) return false;
    }

    std::size_t idx_pos = 4;
    AST_SIMPLE_VARIABLE *pre_inner_var = nullptr;
    if (dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(stmts[4]) == nullptr) {
        auto *pre_assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(stmts[4]);
        if (!pre_assign) return false;
        pre_inner_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(pre_assign->variable);
        auto *pre_lit = dynamic_cast<AST_LITERAL *>(pre_assign->expression);
        if (!pre_inner_var || !pre_lit || pre_lit->int_literal != 0) return false;
        idx_pos = 5;
    }
    if (idx_pos + 1 >= stmts.size()) return false;

    auto *inner_loop = dynamic_cast<AST_FOR_LOOP_STATEMENT_RULE *>(stmts[idx_pos]);
    if (!inner_loop || !inner_loop->for_block || blockHasDeclOrNonLocalControl(inner_loop->for_block)) return false;
    auto *inner_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(inner_loop->variable);
    auto *inner_from = dynamic_cast<AST_LITERAL *>(inner_loop->from);
    auto *inner_step = dynamic_cast<AST_LITERAL *>(inner_loop->step);
    auto *inner_to = dynamic_cast<AST_LITERAL *>(inner_loop->to);
    if (!inner_var || !inner_from || !inner_step || !inner_to) return false;
    if (pre_inner_var && pre_inner_var->variable_name != inner_var->variable_name) return false;
    if (inner_from->int_literal != 0 || inner_step->int_literal != 1 || inner_to->int_literal < 1) return false;
    if (variableType(inner_var->variable_name, false) != ShortType::Int) return false;
    if (inner_var->variable_name == outer_var->variable_name || acc_names.count(inner_var->variable_name) > 0) return false;
    const int K = inner_to->int_literal;

    const auto &inner_stmts = inner_loop->for_block->statements;
    if (inner_stmts.size() != 4) return false;

    std::function<bool(AST_EXPRESSION_RULE *, AST_EXPRESSION_RULE *)> sameExpr =
        [&](AST_EXPRESSION_RULE *a, AST_EXPRESSION_RULE *b) -> bool {
        if (a == b) return true;
        if (!a || !b) return false;
        if (auto *la = dynamic_cast<AST_LITERAL *>(a)) {
            auto *lb = dynamic_cast<AST_LITERAL *>(b);
            return lb && la->int_literal == lb->int_literal;
        }
        if (auto *fa = dynamic_cast<AST_FLOAT_LITERAL *>(a)) {
            auto *fb = dynamic_cast<AST_FLOAT_LITERAL *>(b);
            return fb && fa->value == fb->value && std::signbit(fa->value) == std::signbit(fb->value);
        }
        if (auto *sa = dynamic_cast<AST_SIMPLE_VARIABLE *>(a)) {
            auto *sb = dynamic_cast<AST_SIMPLE_VARIABLE *>(b);
            return sb && sa->variable_name == sb->variable_name;
        }
        if (auto *aa = dynamic_cast<AST_ARRAY_VARIABLE *>(a)) {
            auto *ab = dynamic_cast<AST_ARRAY_VARIABLE *>(b);
            return ab && aa->tensor_element == ab->tensor_element &&
                   aa->array_name == ab->array_name && sameExpr(aa->index, ab->index);
        }
        if (auto *ua = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(a)) {
            auto *ub = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(b);
            return ub && ua->op == ub->op && sameExpr(ua->expression, ub->expression);
        }
        if (auto *ba = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(a)) {
            auto *bb = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(b);
            return bb && ba->op == bb->op && sameExpr(ba->left, bb->left) && sameExpr(ba->right, bb->right);
        }
        return false;
    };

    auto extractOffset = [](AST_EXPRESSION_RULE *e, AST_EXPRESSION_RULE *&base, int &off) {
        if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(e)) {
            if (bin->op == PLUS) {
                if (auto *rlit = dynamic_cast<AST_LITERAL *>(bin->right)) {
                    base = bin->left;
                    off = rlit->int_literal;
                    return;
                }
            }
        }
        base = e;
        off = 0;
    };

    AST_EXPRESSION_RULE *inv_expr = nullptr;
    AST_EXPRESSION_RULE *w_base_expr = nullptr;
    std::string w_name;
    bool inv_is_left = true;
    std::array<AST_ARRAY_VARIABLE *, 4> w_vars{};
    for (int c = 0; c < 4; ++c) {
        auto *upd = dynamic_cast<AST_ASSIGNMENT_RULE *>(inner_stmts[static_cast<std::size_t>(c)]);
        if (!upd) return false;
        auto *lhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(upd->variable);
        if (!lhs || lhs->variable_name != acc_vars[c]->variable_name) return false;
        auto *add = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(upd->expression);
        if (!add || add->op != PLUS) return false;
        auto *acc_lhs = dynamic_cast<AST_SIMPLE_VARIABLE *>(add->left);
        if (!acc_lhs || acc_lhs->variable_name != acc_vars[c]->variable_name) return false;
        auto *mul = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(add->right);
        if (!mul || mul->op != MULTIPLY) return false;

        AST_ARRAY_VARIABLE *w_cand = dynamic_cast<AST_ARRAY_VARIABLE *>(mul->right);
        AST_EXPRESSION_RULE *inv_cand = mul->left;
        bool cand_left = true;
        if (!w_cand || w_cand->tensor_element) {
            w_cand = dynamic_cast<AST_ARRAY_VARIABLE *>(mul->left);
            inv_cand = mul->right;
            cand_left = false;
        }
        if (!w_cand || w_cand->tensor_element || variableType(w_cand->array_name, true) != ShortType::Float) return false;
        if (expressionContainsCall(inv_cand) || expressionReferencesVar(inv_cand, outer_var->variable_name) ||
            expressionReferencesAnyVar(inv_cand, acc_names)) {
            return false;
        }
        AST_EXPRESSION_RULE *base = nullptr;
        int off = -1;
        extractOffset(w_cand->index, base, off);
        if (off != c) return false;
        if (c == 0) {
            inv_expr = inv_cand;
            w_base_expr = base;
            w_name = w_cand->array_name;
            inv_is_left = cand_left;
        } else {
            if (cand_left != inv_is_left || w_cand->array_name != w_name ||
                !sameExpr(inv_expr, inv_cand) || !sameExpr(w_base_expr, base)) {
                return false;
            }
        }
        w_vars[c] = w_cand;
    }

    Value *w_local_ptr = symbol_table_obj.return_locals(w_name);
    GlobalVariable *w_gv_ptr = module->getNamedGlobal(w_name);
    Value *w_ptr = w_local_ptr ? w_local_ptr : w_gv_ptr;
    Type *w_stored_ty = nullptr;
    if (auto *al = dyn_cast_or_null<AllocaInst>(w_local_ptr)) w_stored_ty = al->getAllocatedType();
    else if (w_gv_ptr) w_stored_ty = w_gv_ptr->getValueType();
    auto *w_arr_ty = dyn_cast_or_null<ArrayType>(w_stored_ty);
    if (!w_ptr || !w_arr_ty) return false;

    enum class Step4Ep { Store, ReluStore, Argmax };
    Step4Ep ep_kind = Step4Ep::Store;
    const std::size_t rem = stmts.size() - (idx_pos + 1);
    std::string out_name;
    AST_EXPRESSION_RULE *out_base_expr = nullptr;
    std::array<AST_ARRAY_VARIABLE *, 4> out_vars{};
    Value *out_ptr = nullptr;
    ArrayType *out_arr_ty = nullptr;
    AST_SIMPLE_VARIABLE *max_var = nullptr;
    AST_SIMPLE_VARIABLE *best_var = nullptr;

    auto matchVarPlusC = [&](AST_EXPRESSION_RULE *e, int c) -> bool {
        AST_EXPRESSION_RULE *b = nullptr;
        int off = -1;
        extractOffset(e, b, off);
        auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(b);
        return sv && sv->variable_name == outer_var->variable_name && off == c;
    };

    if (rem == 4 || rem == 8) {
        bool maybe_argmax = (rem == 8 && dynamic_cast<AST_IF_STATEMENT *>(stmts[idx_pos + 2]) != nullptr);
        if (maybe_argmax) {
            for (int c = 0; c < 4; ++c) {
                auto *if_z = dynamic_cast<AST_IF_STATEMENT *>(stmts[idx_pos + 1 + static_cast<std::size_t>(2 * c)]);
                auto *if_m = dynamic_cast<AST_IF_STATEMENT *>(stmts[idx_pos + 2 + static_cast<std::size_t>(2 * c)]);
                if (!if_z || !if_m || !if_z->if_block || !if_m->if_block ||
                    blockHasDeclOrNonLocalControl(if_z->if_block) || blockHasDeclOrNonLocalControl(if_m->if_block)) {
                    return false;
                }
                auto *cz = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(if_z->condition);
                auto *zl = cz ? dynamic_cast<AST_LITERAL *>(cz->right) : nullptr;
                if (!cz || cz->op != EQUAL || !zl || zl->int_literal != 0 || !matchVarPlusC(cz->left, c)) return false;
                if (if_z->if_block->statements.size() != 1) return false;
                auto *za = dynamic_cast<AST_ASSIGNMENT_RULE *>(if_z->if_block->statements[0]);
                auto *zm = za ? dynamic_cast<AST_SIMPLE_VARIABLE *>(za->variable) : nullptr;
                auto *zr = za ? dynamic_cast<AST_SIMPLE_VARIABLE *>(za->expression) : nullptr;
                if (!zm || !zr || zr->variable_name != acc_vars[c]->variable_name ||
                    variableType(zm->variable_name, false) != ShortType::Float) {
                    return false;
                }
                if (c == 0) max_var = zm;
                else if (zm->variable_name != max_var->variable_name) return false;

                auto *cm = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(if_m->condition);
                auto *cml = cm ? dynamic_cast<AST_SIMPLE_VARIABLE *>(cm->left) : nullptr;
                auto *cmr = cm ? dynamic_cast<AST_SIMPLE_VARIABLE *>(cm->right) : nullptr;
                if (!cm || cm->op != GREATER || !cml || !cmr ||
                    cml->variable_name != acc_vars[c]->variable_name ||
                    cmr->variable_name != max_var->variable_name) {
                    return false;
                }
                if (if_m->if_block->statements.size() != 2) return false;
                auto *ma = dynamic_cast<AST_ASSIGNMENT_RULE *>(if_m->if_block->statements[0]);
                auto *ba = dynamic_cast<AST_ASSIGNMENT_RULE *>(if_m->if_block->statements[1]);
                auto *ml = ma ? dynamic_cast<AST_SIMPLE_VARIABLE *>(ma->variable) : nullptr;
                auto *mr = ma ? dynamic_cast<AST_SIMPLE_VARIABLE *>(ma->expression) : nullptr;
                auto *bv = ba ? dynamic_cast<AST_SIMPLE_VARIABLE *>(ba->variable) : nullptr;
                if (!ml || !mr || !bv || ml->variable_name != max_var->variable_name ||
                    mr->variable_name != acc_vars[c]->variable_name ||
                    !matchVarPlusC(ba->expression, c) ||
                    variableType(bv->variable_name, false) != ShortType::Int) {
                    return false;
                }
                if (c == 0) best_var = bv;
                else if (bv->variable_name != best_var->variable_name) return false;
            }
            if (!max_var || !best_var || max_var->variable_name == best_var->variable_name ||
                max_var->variable_name == outer_var->variable_name || best_var->variable_name == outer_var->variable_name ||
                max_var->variable_name == inner_var->variable_name || best_var->variable_name == inner_var->variable_name ||
                acc_names.count(max_var->variable_name) > 0 || acc_names.count(best_var->variable_name) > 0) {
                return false;
            }
            ep_kind = Step4Ep::Argmax;
        } else {
            const std::size_t stride = (rem == 8) ? 2 : 1;
            ep_kind = (rem == 8) ? Step4Ep::ReluStore : Step4Ep::Store;
            for (int c = 0; c < 4; ++c) {
                const std::size_t base_s = idx_pos + 1 + static_cast<std::size_t>(c) * stride;
                if (rem == 8) {
                    auto *rif = dynamic_cast<AST_IF_STATEMENT *>(stmts[base_s]);
                    if (!rif || !rif->if_block || blockHasDeclOrNonLocalControl(rif->if_block)) return false;
                    auto *rcmp = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(rif->condition);
                    auto *rlhs = rcmp ? dynamic_cast<AST_SIMPLE_VARIABLE *>(rcmp->left) : nullptr;
                    auto *rrhs = rcmp ? dynamic_cast<AST_FLOAT_LITERAL *>(rcmp->right) : nullptr;
                    if (!rcmp || rcmp->op != LESS || !rlhs || rlhs->variable_name != acc_vars[c]->variable_name ||
                        !rrhs || rrhs->value != 0.0 || rif->if_block->statements.size() != 1) {
                        return false;
                    }
                    auto *ra = dynamic_cast<AST_ASSIGNMENT_RULE *>(rif->if_block->statements[0]);
                    auto *ral = ra ? dynamic_cast<AST_SIMPLE_VARIABLE *>(ra->variable) : nullptr;
                    auto *rar = ra ? dynamic_cast<AST_FLOAT_LITERAL *>(ra->expression) : nullptr;
                    if (!ral || ral->variable_name != acc_vars[c]->variable_name ||
                        !rar || rar->value != 0.0 || std::signbit(rar->value)) {
                        return false;
                    }
                }
                auto *st = dynamic_cast<AST_ASSIGNMENT_RULE *>(stmts[base_s + stride - 1]);
                auto *av = st ? dynamic_cast<AST_ARRAY_VARIABLE *>(st->variable) : nullptr;
                auto *rhs = st ? dynamic_cast<AST_SIMPLE_VARIABLE *>(st->expression) : nullptr;
                if (!av || av->tensor_element || !rhs || rhs->variable_name != acc_vars[c]->variable_name ||
                    variableType(av->array_name, true) != ShortType::Float) {
                    return false;
                }
                AST_EXPRESSION_RULE *ob = nullptr;
                int off = -1;
                extractOffset(av->index, ob, off);
                if (off != c) return false;
                if (c == 0) {
                    out_name = av->array_name;
                    out_base_expr = ob;
                } else if (av->array_name != out_name || !sameExpr(out_base_expr, ob)) {
                    return false;
                }
                out_vars[c] = av;
            }
            if (out_name == w_name || expressionReferencesVar(inv_expr, out_name)) return false;
            Value *olp = symbol_table_obj.return_locals(out_name);
            GlobalVariable *ogp = module->getNamedGlobal(out_name);
            out_ptr = olp ? olp : ogp;
            Type *osty = nullptr;
            if (auto *al = dyn_cast_or_null<AllocaInst>(olp)) osty = al->getAllocatedType();
            else if (ogp) osty = ogp->getValueType();
            out_arr_ty = dyn_cast_or_null<ArrayType>(osty);
            if (!out_ptr || !out_arr_ty) return false;
        }
    } else {
        return false;
    }

    // Verify bounds statically across outer tiles and inner loop.
    std::map<std::string, StaticIntInterval> chk = static_int_intervals;
    chk[outer_var->variable_name] = {true, M0, M1 - 4};
    chk.erase(inner_var->variable_name);
    for (int c = 0; c < 4; ++c) {
        if (!expressionArraysStaticallyInBounds(init_assigns[c]->expression, chk)) return false;
        if (ep_kind != Step4Ep::Argmax && !expressionArraysStaticallyInBounds(out_vars[c], chk)) return false;
    }
    chk[inner_var->variable_name] = {true, 0, K - 1};
    if (!expressionArraysStaticallyInBounds(inv_expr, chk)) return false;
    for (int c = 0; c < 4; ++c) {
        if (!expressionArraysStaticallyInBounds(w_vars[c], chk)) return false;
    }

    auto lookupScalarPtr = [&](const std::string &nm) -> Value * {
        if (Value *lp = symbol_table_obj.return_locals(nm)) return lp;
        return module->getNamedGlobal(nm);
    };
    Value *outer_var_ptr = lookupScalarPtr(outer_var->variable_name);
    Value *inner_var_ptr = lookupScalarPtr(inner_var->variable_name);
    std::array<Value *, 4> acc_ptrs{};
    for (int c = 0; c < 4; ++c) acc_ptrs[c] = lookupScalarPtr(acc_vars[c]->variable_name);
    Value *max_var_ptr = (ep_kind == Step4Ep::Argmax) ? lookupScalarPtr(max_var->variable_name) : nullptr;
    Value *best_var_ptr = (ep_kind == Step4Ep::Argmax) ? lookupScalarPtr(best_var->variable_name) : nullptr;
    if (!outer_var_ptr || !inner_var_ptr) return false;
    for (int c = 0; c < 4; ++c) if (!acc_ptrs[c]) return false;
    if (ep_kind == Step4Ep::Argmax && (!max_var_ptr || !best_var_ptr)) return false;

    Function *funct = Builder.GetInsertBlock()->getParent();
    const auto saved_intervals = static_int_intervals;
    const unsigned vec_w = std::min(4u, targetF64VectorWidth(funct));
    const unsigned num_vecs = 4u / vec_w;
    Type *vec_ty = FixedVectorType::get(f64Ty(), vec_w);
    Value *zero_vec = ConstantAggregateZero::get(vec_ty);

    BasicBlock *outer_pre_BB = Builder.GetInsertBlock();
    BasicBlock *outer_cond_BB = BasicBlock::Create(ShortGlobalContext, "s4_cond", funct);
    BasicBlock *outer_body_BB = BasicBlock::Create(ShortGlobalContext, "s4_body", funct);
    BasicBlock *outer_after_BB = BasicBlock::Create(ShortGlobalContext, "s4_after", funct);
    Builder.CreateBr(outer_cond_BB);

    Builder.SetInsertPoint(outer_cond_BB);
    PHINode *col_phi = Builder.CreatePHI(i32Ty(), 2, "s4_col");
    col_phi->addIncoming(ConstantInt::get(i32Ty(), M0, true), outer_pre_BB);
    Value *outer_cond = Builder.CreateICmpSLT(col_phi, ConstantInt::get(i32Ty(), M1, true), "s4_outer_cond");
    Builder.CreateCondBr(outer_cond, outer_body_BB, outer_after_BB);

    Builder.SetInsertPoint(outer_body_BB);
    Builder.CreateStore(col_phi, outer_var_ptr);
    static_int_intervals[outer_var->variable_name] = {true, M0, M1 - 4};

    std::array<Value *, 4> init_v{};
    for (int c = 0; c < 4; ++c) {
        init_assigns[c]->expression->accept(*this);
        init_v[c] = asExactLoweredType(get_expression(), ShortType::Float);
    }
    std::vector<Value *> init_vecs(num_vecs, nullptr);
    for (unsigned vi = 0; vi < num_vecs; ++vi) {
        Value *v = PoisonValue::get(vec_ty);
        for (unsigned lane = 0; lane < vec_w; ++lane) {
            v = Builder.CreateInsertElement(v, init_v[vi * vec_w + lane], Builder.getInt32(lane),
                                            "s4_v_init");
        }
        init_vecs[vi] = v;
    }

    BasicBlock *inner_pre_BB = Builder.GetInsertBlock();
    BasicBlock *inner_cond_BB = BasicBlock::Create(ShortGlobalContext, "s4_k_cond", funct);
    BasicBlock *inner_body_BB = BasicBlock::Create(ShortGlobalContext, "s4_k_body", funct);
    BasicBlock *inner_after_BB = BasicBlock::Create(ShortGlobalContext, "s4_k_after", funct);
    Builder.CreateBr(inner_cond_BB);

    Builder.SetInsertPoint(inner_cond_BB);
    PHINode *k_phi = Builder.CreatePHI(i32Ty(), 2, "s4_k");
    k_phi->addIncoming(Builder.getInt32(0), inner_pre_BB);
    std::vector<PHINode *> vec_phis(num_vecs, nullptr);
    for (unsigned vi = 0; vi < num_vecs; ++vi) {
        vec_phis[vi] = Builder.CreatePHI(vec_ty, 2, "s4_v" + std::to_string(vi));
        vec_phis[vi]->addIncoming(init_vecs[vi], inner_pre_BB);
    }
    Value *k_cond = Builder.CreateICmpSLT(k_phi, ConstantInt::get(i32Ty(), K, true), "s4_inner_cond");
    Builder.CreateCondBr(k_cond, inner_body_BB, inner_after_BB);

    Builder.SetInsertPoint(inner_body_BB);
    Builder.CreateStore(k_phi, inner_var_ptr);
    static_int_intervals[inner_var->variable_name] = {true, 0, K - 1};
    inv_expr->accept(*this);
    Value *inv_scalar = asExactLoweredType(get_expression(), ShortType::Float);
    Value *inv_vec = splatF64Vector(inv_scalar, vec_w);
    w_base_expr->accept(*this);
    Value *base_idx = asI32(get_expression());

    for (unsigned vi = 0; vi < num_vecs; ++vi) {
        Value *idx_vi =
            (vi == 0) ? base_idx
                      : Builder.CreateAdd(base_idx, Builder.getInt32(vi * vec_w), "s4_base_off");
        Value *p_vi =
            Builder.CreateInBoundsGEP(w_arr_ty, w_ptr, {Builder.getInt32(0), idx_vi}, "s4_w_ptr");
#if LLVM_VERSION_MAJOR < 15
        p_vi = Builder.CreateBitCast(p_vi, PointerType::get(vec_ty, 0), "s4_w_bc");
#endif
        LoadInst *w_vi = Builder.CreateLoad(vec_ty, p_vi, "s4_w");
        w_vi->setAlignment(Align(8));
        attachTBAAMetadata(w_vi, ShortType::Float, true);
        Value *lhs_op = inv_is_left ? inv_vec : static_cast<Value *>(w_vi);
        Value *rhs_op = inv_is_left ? static_cast<Value *>(w_vi) : inv_vec;
        Value *v_next = emitFmaOrMulAdd(lhs_op, rhs_op, vec_phis[vi], "s4_fma");
        vec_phis[vi]->addIncoming(v_next, inner_body_BB);
    }
    Value *k_next = Builder.CreateAdd(k_phi, Builder.getInt32(1), "s4_k_next");
    k_phi->addIncoming(k_next, inner_body_BB);
    BranchInst *s4_inner_latch = Builder.CreateBr(inner_cond_BB);
    attachLoopVectorizeMetadata(s4_inner_latch);

    Builder.SetInsertPoint(inner_after_BB);
    std::vector<Value *> fin_vecs(num_vecs, nullptr);
    for (unsigned vi = 0; vi < num_vecs; ++vi)
        fin_vecs[vi] = vec_phis[vi];
    if (ep_kind == Step4Ep::Argmax) {
        std::array<Value *, 4> avs{};
        for (unsigned c = 0; c < 4; ++c) {
            avs[c] = Builder.CreateExtractElement(fin_vecs[c / vec_w], Builder.getInt32(c % vec_w),
                                                  "s4_a" + std::to_string(c));
        }
        Value *cur_max = typedLoad(max_var_ptr, f64Ty(), "s4_cur_max");
        Value *cur_best = typedLoad(best_var_ptr, i32Ty(), "s4_cur_best");
        for (int c = 0; c < 4; ++c) {
            Builder.CreateStore(avs[c], acc_ptrs[c]);
            Value *col_c = (c == 0) ? static_cast<Value *>(col_phi)
                                    : Builder.CreateAdd(col_phi, Builder.getInt32(c), "s4_col_c");
            Value *is_z = Builder.CreateICmpEQ(col_c, Builder.getInt32(0), "s4_is_z");
            cur_max = Builder.CreateSelect(is_z, avs[c], cur_max, "s4_init_max");
            Value *gt = Builder.CreateFCmpOGT(avs[c], cur_max, "s4_gt");
            cur_max = Builder.CreateSelect(gt, avs[c], cur_max, "s4_sel_max");
            cur_best = Builder.CreateSelect(gt, col_c, cur_best, "s4_sel_best");
        }
        Builder.CreateStore(cur_max, max_var_ptr);
        Builder.CreateStore(cur_best, best_var_ptr);
    } else {
        if (ep_kind == Step4Ep::ReluStore) {
            for (unsigned vi = 0; vi < num_vecs; ++vi) {
                fin_vecs[vi] =
                    Builder.CreateSelect(Builder.CreateFCmpOLT(fin_vecs[vi], zero_vec, "s4_lt"),
                                         zero_vec, fin_vecs[vi], "s4_relu");
            }
        }
        for (unsigned c = 0; c < 4; ++c) {
            Value *lane_val = Builder.CreateExtractElement(fin_vecs[c / vec_w],
                                                           Builder.getInt32(c % vec_w), "s4_fin");
            Builder.CreateStore(lane_val, acc_ptrs[c]);
        }
        out_base_expr->accept(*this);
        Value *ob_val = asI32(get_expression());
        for (unsigned vi = 0; vi < num_vecs; ++vi) {
            Value *out_idx =
                (vi == 0) ? ob_val
                          : Builder.CreateAdd(ob_val, Builder.getInt32(vi * vec_w), "s4_out_off");
            Value *op = Builder.CreateInBoundsGEP(out_arr_ty, out_ptr,
                                                  {Builder.getInt32(0), out_idx}, "s4_out");
#if LLVM_VERSION_MAJOR < 15
            op = Builder.CreateBitCast(op, PointerType::get(vec_ty, 0), "s4_out_bc");
#endif
            StoreInst *st = Builder.CreateStore(fin_vecs[vi], op);
            st->setAlignment(Align(8));
            attachTBAAMetadata(st, ShortType::Float, true);
        }
    }
    Value *col_next = Builder.CreateAdd(col_phi, Builder.getInt32(4), "s4_col_next");
    col_phi->addIncoming(col_next, Builder.GetInsertBlock());
    BranchInst *s4_outer_latch = Builder.CreateBr(outer_cond_BB);
    attachLoopVectorizeMetadata(s4_outer_latch);

    Builder.SetInsertPoint(outer_after_BB);
    Builder.CreateStore(ConstantInt::get(i32Ty(), M1, true), outer_var_ptr);
    Builder.CreateStore(ConstantInt::get(i32Ty(), K, true), inner_var_ptr);

    static_int_intervals = saved_intervals;
    static_int_intervals[outer_var->variable_name] = {true, M1, M1};
    static_int_intervals[inner_var->variable_name] = {true, K, K};
    if (ep_kind == Step4Ep::Argmax) {
        static_int_intervals[best_var->variable_name] = {false, 0, 0};
    }
    load_variable = 0;
    return true;
}

int IR_Generator::visit(AST_PROGRAM *program) {
    static_int_intervals.clear();
    preAnalyzeImmutableFloatArrays(program);
    emitting_global_declarations = true;
    program->decl_block->accept(*this);
    emitting_global_declarations = false;
    program->functions->accept(*this);

    FunctionType *ftype = FunctionType::get(i32Ty(), false);
    main_function = Function::Create(ftype, GlobalValue::ExternalLinkage, "main", module);
    BasicBlock *BB = BasicBlock::Create(ShortGlobalContext, "entry", main_function);
    Builder.SetInsertPoint(BB);
    symbol_table_obj.push_block(BB);
    local_type_scopes.push_back({});
    static_int_intervals.clear();
    program->code_block->accept(*this);
    if (!Builder.GetInsertBlock()->getTerminator())
        Builder.CreateRet(ConstantInt::get(i32Ty(), 0, true));
    if (module->getFunction("__sh_print_i32") != nullptr) {
        if (Function *flush_fn = ensureFlushStdout()) {
            for (BasicBlock &bb : *main_function) {
                if (auto *ri = dyn_cast<ReturnInst>(bb.getTerminator())) {
                    IRBuilder<> rb(ri);
                    rb.CreateCall(flush_fn, {});
                }
            }
        }
    }
    if (!tensor_ir_info.empty() || module->getNamedGlobal("__sh_str_head") != nullptr) {
        Function *cleanup_fn = ensureCleanupAll();
        for (BasicBlock &bb : *main_function) {
            if (auto *ri = dyn_cast<ReturnInst>(bb.getTerminator())) {
                IRBuilder<> rb(ri);
                rb.CreateCall(cleanup_fn, {});
            }
        }
        if (Function *trap_fn = module->getFunction("__sh_trap_fail")) {
            for (BasicBlock &bb : *trap_fn) {
                for (Instruction &inst : bb) {
                    if (auto *ci = dyn_cast<CallInst>(&inst)) {
                        if (ci->getCalledFunction() &&
                            ci->getCalledFunction()->getName() == "exit") {
                            IRBuilder<> rb(ci);
                            rb.CreateCall(cleanup_fn, {});
                            break;
                        }
                    }
                }
            }
        }
    }
    local_type_scopes.pop_back();
    symbol_table_obj.pop_block();
    static_int_intervals.clear();
    promoteConstantGlobalArrays();
    localizeMainOnlyGlobals();
    immutable_float_arrays.clear();
    return 0;
}

int IR_Generator::visit(AST_DATA_DECLARATION_BLOCK *decl_block) {
    for (const auto &comp : decl_block->composite_types) {
        const std::string key = comp.mangled_name.empty() ? comp.name : comp.mangled_name;
        composite_types[key] = comp;
        compositeType(key);
    }
    if (!emitting_global_declarations) {
        if (Builder.GetInsertBlock() == nullptr || local_type_scopes.empty()) {
            ShowError("local declaration reached lowering without an active lexical scope");
            return 0;
        }
        Function *function = Builder.GetInsertBlock()->getParent();
        for (const auto &entry : decl_block->typed_scalars) {
            const std::string comp_name = entry.resolved_composite_name.empty()
                                              ? entry.composite_type_name
                                              : entry.resolved_composite_name;
            AllocaInst *alloca =
                createEntryBlockAlloca(function, parseValueType(entry.type, comp_name), entry.name);
            Builder.CreateStore(zeroValue(entry.type, comp_name), alloca);
            symbol_table_obj.declare_locals(entry.name, alloca);
            local_type_scopes.back()[entry.name] = LocalTypeInfo{entry.type, comp_name, false};
            if (entry.type == ShortType::Int || entry.type == ShortType::Boolean) {
                static_int_intervals[entry.name] = {true, 0, 0};
            }
        }
        for (const auto &entry : decl_block->typed_arrays) {
            ArrayType *array_type = ArrayType::get(parseType(entry.type), entry.size);
            AllocaInst *alloca = createEntryBlockAlloca(function, array_type, entry.name);
            alloca->setAlignment(Align(64));
            Builder.CreateStore(ConstantAggregateZero::get(array_type), alloca);
            symbol_table_obj.declare_locals(entry.name, alloca);
            local_type_scopes.back()[entry.name] = LocalTypeInfo{entry.type, "", true};
        }
        return 0;
    }
    for (const auto &entry : decl_block->typed_scalars) {
        const std::string sym = entry.resolved_symbol.empty() ? entry.name : entry.resolved_symbol;
        const std::string comp_name = entry.resolved_composite_name.empty()
                                          ? entry.composite_type_name
                                          : entry.resolved_composite_name;
        global_scalar_types[sym] = entry.type;
        if (entry.type == ShortType::Composite)
            global_scalar_composites[sym] = comp_name;
        if (module->getNamedGlobal(sym))
            continue;
        auto *gv =
            new GlobalVariable(*module, parseValueType(entry.type, comp_name), false,
                               GlobalValue::InternalLinkage, zeroValue(entry.type, comp_name), sym);
        gv->setUnnamedAddr(GlobalValue::UnnamedAddr::Local);
    }
    for (const auto &entry : decl_block->typed_arrays) {
        const std::string sym = entry.resolved_symbol.empty() ? entry.name : entry.resolved_symbol;
        global_array_types[sym] = entry.type;
        if (module->getNamedGlobal(sym))
            continue;
        ArrayType *arr_type = ArrayType::get(parseType(entry.type), entry.size);
        auto *gv = new GlobalVariable(*module, arr_type, false, GlobalValue::InternalLinkage,
                                      ConstantAggregateZero::get(arr_type), sym);
        gv->setUnnamedAddr(GlobalValue::UnnamedAddr::Local);
        gv->setAlignment(MaybeAlign(64));
    }
    return 0;
}

int IR_Generator::visit(AST_FUNCTION_LIST_RULE *functions) {
    analyzePureHelperFunctions(functions);
    for (AST_FUNCTION_RULE *function : functions->functions) {
        if (!function || !function->function_name) continue;
        const std::string sym = function->resolved_symbol.empty()
                                    ? std::string(function->function_name)
                                    : function->resolved_symbol;
        const std::string ret_comp = function->resolved_return_composite_name.empty()
                                         ? function->return_composite_name
                                         : function->resolved_return_composite_name;
        function_return_types[sym] = function->type;
        std::vector<ShortType> parameter_types;
        for (const auto &parameter : function->parameters->typed_scalars)
            parameter_types.push_back(parameter.type);
        function_parameter_types[sym] = parameter_types;
        if (module->getFunction(sym))
            continue;
        std::vector<Type*> args;
        for (const auto &parameter : function->parameters->typed_scalars) {
            const std::string pcomp = parameter.resolved_composite_name.empty()
                                          ? parameter.composite_type_name
                                          : parameter.resolved_composite_name;
            args.push_back(parseValueType(parameter.type, pcomp));
        }
        FunctionType *ftype =
            FunctionType::get(parseValueType(function->type, ret_comp), args, false);
        Function *fn = Function::Create(ftype, GlobalValue::ExternalLinkage, sym, module);
        unsigned param_idx = 0;
        for (const auto &parameter : function->parameters->typed_scalars) {
            if (parameter.type == ShortType::String &&
                fn->getArg(param_idx)->getType()->isPointerTy()) {
                fn->addParamAttr(param_idx, Attribute::ReadOnly);
                fn->addParamAttr(param_idx, Attribute::NoAlias);
            }
            ++param_idx;
        }
    }
    for (AST_FUNCTION_RULE *function : functions->functions) {
        if (function) function->accept(*this);
    }
    return 0;
}

int IR_Generator::visit(AST_FUNCTION_RULE *function) {
    const std::string sym = function->resolved_symbol.empty() ? std::string(function->function_name)
                                                              : function->resolved_symbol;
    const std::string ret_comp = function->resolved_return_composite_name.empty()
                                     ? function->return_composite_name
                                     : function->resolved_return_composite_name;
    function_return_types[sym] = function->type;
    std::vector<ShortType> parameter_types;
    for (const auto &parameter : function->parameters->typed_scalars)
        parameter_types.push_back(parameter.type);
    function_parameter_types[sym] = parameter_types;
    Function *llvm_function = module->getFunction(sym);
    if (!llvm_function) {
        std::vector<Type*> args;
        for (const auto &parameter : function->parameters->typed_scalars) {
            const std::string pcomp = parameter.resolved_composite_name.empty()
                                          ? parameter.composite_type_name
                                          : parameter.resolved_composite_name;
            args.push_back(parseValueType(parameter.type, pcomp));
        }
        FunctionType *ftype =
            FunctionType::get(parseValueType(function->type, ret_comp), args, false);
        llvm_function = Function::Create(ftype, GlobalValue::ExternalLinkage, sym, module);
        unsigned param_idx = 0;
        for (const auto &parameter : function->parameters->typed_scalars) {
            if (parameter.type == ShortType::String &&
                llvm_function->getArg(param_idx)->getType()->isPointerTy()) {
                llvm_function->addParamAttr(param_idx, Attribute::ReadOnly);
                llvm_function->addParamAttr(param_idx, Attribute::NoAlias);
            }
            ++param_idx;
        }
    }
    if (!llvm_function->empty()) return 0;

    BasicBlock *BB = BasicBlock::Create(ShortGlobalContext, "entry", llvm_function);
    symbol_table_obj.push_block(BB);
    Builder.SetInsertPoint(BB);
    local_type_scopes.push_back({});
    static_int_intervals.clear();
    const ShortType saved_return_type = active_function_return_type;
    active_function_return_type = function->type;

    unsigned idx = 0;
    for (Function::arg_iterator ai = llvm_function->arg_begin(); ai != llvm_function->arg_end(); ++ai, ++idx) {
        const auto &parameter = function->parameters->typed_scalars[idx];
        const std::string pcomp = parameter.resolved_composite_name.empty()
                                      ? parameter.composite_type_name
                                      : parameter.resolved_composite_name;
        std::string name = parameter.name;
        ai->setName(name);
        AllocaInst *alloca =
            createEntryBlockAlloca(llvm_function, parseValueType(parameter.type, pcomp), name);
        Builder.CreateStore(&*ai, alloca);
        symbol_table_obj.declare_locals(name, alloca);
        local_type_scopes.back()[name] = LocalTypeInfo{parameter.type, pcomp, false};
    }

    const std::size_t saved_break = break_targets.size();
    const std::size_t saved_continue = continue_targets.size();
    function->block_statement->accept(*this);
    if (!Builder.GetInsertBlock()->getTerminator()) {
        if (llvm_function->getReturnType()->isVoidTy()) Builder.CreateRetVoid();
        else Builder.CreateUnreachable();
    }
    break_targets.resize(saved_break);
    continue_targets.resize(saved_continue);
    symbol_table_obj.pop_block();
    local_type_scopes.pop_back();
    static_int_intervals.clear();
    active_function_return_type = saved_return_type;
    return 0;
}

int IR_Generator::visit(AST_LOGIC_BLOCK *code_block) {
    code_block->block_statement->accept(*this);
    load_variable = 0;
    return 0;
}

int IR_Generator::visit(AST_FUNCTION_CALL_RULE *function_called) {
    const std::string sym = !function_called->resolved_symbol.empty()
                                ? function_called->resolved_symbol
                                : (function_called->function_name == nullptr
                                       ? std::string()
                                       : std::string(function_called->function_name));
    std::vector<AST_EXPRESSION_RULE *> args;
    if (function_called->parameters) {
        for (auto *variable : function_called->parameters->variables)
            args.push_back(variable);
    }
    emitDirectFunctionCall(sym, args);
    return 0;
}

int IR_Generator::visit(AST_EXPRESSION_STATEMENT_RULE *expression_statement) {
    expression_statement->expression->accept(*this);
    if (ret && !ret->getType()->isVoidTy()) get_expression();
    return 0;
}

int IR_Generator::visit(AST_ASSIGNMENT_RULE *assignment_statement) {
    assignment_statement->expression->accept(*this);
    Value *expr_value = get_expression();
    if (!expr_value)
        return 0;
    const StaticIntInterval rhs_interval =
        expressionContainsCall(assignment_statement->expression)
            ? StaticIntInterval{}
            : evaluateStaticIntInterval(assignment_statement->expression);
    if (auto *member = dynamic_cast<AST_MEMBER_VARIABLE *>(assignment_statement->variable)) {
        if (member->resolved_kind == AST_MEMBER_VARIABLE::ResolvedKind::FieldProject) {
            const std::string base_sym = member->resolved_base_symbol;
            Value *base_ptr = symbol_table_obj.return_locals(base_sym);
            if (!base_ptr)
                base_ptr = module->getNamedGlobal(base_sym);
            StructType *st = compositeType(member->resolved_composite_name);
            if (!base_ptr || !st) {
                ShowError("Unknown record target for field update: " + base_sym);
                return 0;
            }
            Value *cur = typedLoad(base_ptr, st, "rec_load");
            expr_value = asExactLoweredType(expr_value, member->field_type);
            if (!expr_value)
                return 0;
            Value *updated = Builder.CreateInsertValue(
                cur, expr_value, {static_cast<unsigned>(member->field_index)}, "rec_update");
            ret = Builder.CreateStore(updated, base_ptr);
            load_variable = 0;
            return 0;
        }
    }
    assignment_statement->variable->accept(*this);
    Value *variable_value = ret;
    const ShortType target_type = ret_type;
    if (load_tensor) {
        using shorthand::ai::ElementType;
        Type *i8Ty = Type::getInt8Ty(ShortGlobalContext);
        Type *i64Ty = Type::getInt64Ty(ShortGlobalContext);
        switch (load_tensor_element_type) {
        case ElementType::Float32: {
            Value *maximum = ConstantFP::get(f64Ty(), std::numeric_limits<float>::max());
            Value *minimum = ConstantFP::get(f64Ty(), -std::numeric_limits<float>::max());
            emitRuntimeFailureIf(Builder.CreateOr(Builder.CreateFCmpUGT(expr_value, maximum),
                                                  Builder.CreateFCmpULT(expr_value, minimum)),
                                 diag::RuntimeInvalidState,
                                 "tensor store is outside the finite FP32 range");
            ret = Builder.CreateStore(
                Builder.CreateFPTrunc(expr_value, Type::getFloatTy(ShortGlobalContext)),
                variable_value);
            break;
        }
        case ElementType::Float64: {
            Value *maximum = ConstantFP::get(f64Ty(), std::numeric_limits<double>::max());
            Value *minimum = ConstantFP::get(f64Ty(), -std::numeric_limits<double>::max());
            emitRuntimeFailureIf(Builder.CreateOr(Builder.CreateFCmpUGT(expr_value, maximum),
                                                  Builder.CreateFCmpULT(expr_value, minimum)),
                                 diag::RuntimeInvalidState,
                                 "tensor store is outside the finite FP64 range");
            ret = Builder.CreateStore(expr_value, variable_value);
            break;
        }
        case ElementType::Float16: {
            Value *maximum = ConstantFP::get(f64Ty(), 65504.0);
            Value *minimum = ConstantFP::get(f64Ty(), -65504.0);
            emitRuntimeFailureIf(Builder.CreateOr(Builder.CreateFCmpUGT(expr_value, maximum),
                                                  Builder.CreateFCmpULT(expr_value, minimum)),
                                 diag::RuntimeInvalidState,
                                 "tensor store is outside the finite FP16 range");
            ret = Builder.CreateStore(
                Builder.CreateFPTrunc(expr_value, Type::getHalfTy(ShortGlobalContext)),
                variable_value);
            break;
        }
        case ElementType::Int8: {
            Value *low = Builder.CreateICmpSLT(expr_value, ConstantInt::get(i32Ty(), -128, true));
            Value *high = Builder.CreateICmpSGT(expr_value, ConstantInt::get(i32Ty(), 127, true));
            emitRuntimeFailureIf(Builder.CreateOr(low, high), diag::RuntimeInvalidState,
                                 "tensor store is outside the int8 range [-128, 127]");
            ret = Builder.CreateStore(Builder.CreateTrunc(expr_value, i8Ty), variable_value);
            break;
        }
        case ElementType::UInt8: {
            Value *low = Builder.CreateICmpSLT(expr_value, ConstantInt::get(i32Ty(), 0, true));
            Value *high = Builder.CreateICmpSGT(expr_value, ConstantInt::get(i32Ty(), 255, true));
            emitRuntimeFailureIf(Builder.CreateOr(low, high), diag::RuntimeInvalidState,
                                 "tensor store is outside the uint8 range [0, 255]");
            ret = Builder.CreateStore(Builder.CreateTrunc(expr_value, i8Ty), variable_value);
            break;
        }
        case ElementType::Int32:
            ret = Builder.CreateStore(expr_value, variable_value);
            break;
        case ElementType::Int64:
            ret = Builder.CreateStore(Builder.CreateSExt(expr_value, i64Ty), variable_value);
            break;
        case ElementType::Bool:
            ret = Builder.CreateStore(
                Builder.CreateZExt(Builder.CreateICmpNE(expr_value, ConstantInt::get(i32Ty(), 0)),
                                   i8Ty),
                variable_value);
            break;
        default:
            ret = ShowError("Unsupported tensor element type for store");
            break;
        }
        load_tensor = false;
        load_variable = 0;
        return 0;
    }
    expr_value = asExactLoweredType(expr_value, target_type);
    if (!expr_value) return 0;
    StoreInst *st = Builder.CreateStore(expr_value, variable_value);
    const bool is_array_target =
        dynamic_cast<AST_ARRAY_VARIABLE *>(assignment_statement->variable) != nullptr;
    attachTBAAMetadata(st, target_type, is_array_target);
    ret = st;
    if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(assignment_statement->variable)) {
        const std::string key =
            sv->resolved_symbol.empty() ? sv->variable_name : sv->resolved_symbol;
        if (rhs_interval.known && (target_type == ShortType::Int || target_type == ShortType::Boolean)) {
            static_int_intervals[key] = rhs_interval;
        } else {
            static_int_intervals.erase(key);
        }
    }
    load_variable = 0;
    return 0;
}

int IR_Generator::visit(AST_STATEMENTS_BLOCK *block_statement) {
    if (block_statement == nullptr || Builder.GetInsertBlock() == nullptr) return 0;
    if (block_statement->lexical_scope) {
        symbol_table_obj.push_block(Builder.GetInsertBlock());
        local_type_scopes.push_back({});
    }

    Function *function = Builder.GetInsertBlock()->getParent();
    std::map<std::string, BasicBlock*> labels;
    for (AST_STATEMENT_RULE *statement : block_statement->statements) {
        auto *label = dynamic_cast<AST_LABEL_RULE *>(statement);
        if (label != nullptr) {
            labels.emplace(label->label,
                           BasicBlock::Create(ShortGlobalContext, "label_" + label->label, function));
        }
    }
    if (!labels.empty()) static_int_intervals.clear();
    goto_label_scopes.push_back(labels);

    for (AST_STATEMENT_RULE *statement : block_statement->statements) {
        if (Builder.GetInsertBlock() && Builder.GetInsertBlock()->getTerminator() &&
            dynamic_cast<AST_LABEL_RULE *>(statement) == nullptr) {
            continue;
        }
        if (statement) statement->accept(*this);
        load_variable = 0;
    }

    goto_label_scopes.pop_back();
    if (block_statement->lexical_scope) {
        for (const auto &entry : local_type_scopes.back()) {
            static_int_intervals.erase(entry.first);
        }
        local_type_scopes.pop_back();
        symbol_table_obj.pop_block();
    }
    return 0;
}

int IR_Generator::visit(AST_IF_STATEMENT *if_statement) {
    Function *funct = Builder.GetInsertBlock()->getParent();
    BasicBlock *if_BB = BasicBlock::Create(ShortGlobalContext, "if", funct);
    BasicBlock *next_BB = BasicBlock::Create(ShortGlobalContext, "ifnext", funct);
    if_statement->condition->accept(*this);
    Value *condition_value = get_condition();
    Builder.CreateCondBr(condition_value, if_BB, next_BB);

    const auto saved_intervals = static_int_intervals;
    std::vector<std::string> modified;
    bool has_unknown = false;
    collectModifiedScalars(if_statement->if_block, modified, has_unknown);

    Builder.SetInsertPoint(if_BB);
    refineIntervalFromCondition(if_statement->condition, true);
    if_statement->if_block->accept(*this);
    if (!Builder.GetInsertBlock()->getTerminator()) Builder.CreateBr(next_BB);

    Builder.SetInsertPoint(next_BB);
    if (has_unknown) {
        static_int_intervals.clear();
    } else {
        static_int_intervals = saved_intervals;
        for (const auto &name : modified) static_int_intervals.erase(name);
    }
    return 0;
}

int IR_Generator::visit(AST_IF_ELSE_STATEMENT *ifelse_statement) {
    Function *funct = Builder.GetInsertBlock()->getParent();
    BasicBlock *if_BB = BasicBlock::Create(ShortGlobalContext, "if", funct);
    BasicBlock *else_BB = BasicBlock::Create(ShortGlobalContext, "else", funct);
    BasicBlock *next_BB = BasicBlock::Create(ShortGlobalContext, "ifnext", funct);
    ifelse_statement->condition->accept(*this);
    Value *condition_value = get_condition();
    Builder.CreateCondBr(condition_value, if_BB, else_BB);

    const auto saved_intervals = static_int_intervals;
    std::vector<std::string> modified;
    bool has_unknown = false;
    collectModifiedScalars(ifelse_statement->if_block, modified, has_unknown);
    collectModifiedScalars(ifelse_statement->else_block, modified, has_unknown);

    Builder.SetInsertPoint(if_BB);
    refineIntervalFromCondition(ifelse_statement->condition, true);
    ifelse_statement->if_block->accept(*this);
    if (!Builder.GetInsertBlock()->getTerminator()) Builder.CreateBr(next_BB);

    Builder.SetInsertPoint(else_BB);
    static_int_intervals = saved_intervals;
    refineIntervalFromCondition(ifelse_statement->condition, false);
    ifelse_statement->else_block->accept(*this);
    if (!Builder.GetInsertBlock()->getTerminator()) Builder.CreateBr(next_BB);

    Builder.SetInsertPoint(next_BB);
    if (has_unknown) {
        static_int_intervals.clear();
    } else {
        static_int_intervals = saved_intervals;
        for (const auto &name : modified) static_int_intervals.erase(name);
    }
    return 0;
}

bool IR_Generator::expressionHasDivOrMod(AST_EXPRESSION_RULE *expr) {
    if (!expr) return false;
    if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        return expressionHasDivOrMod(un->expression);
    }
    if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        if (bin->op == DIVIDE || bin->op == MODULO) return true;
        return expressionHasDivOrMod(bin->left) || expressionHasDivOrMod(bin->right);
    }
    if (auto *arr = dynamic_cast<AST_ARRAY_VARIABLE *>(expr)) {
        return expressionHasDivOrMod(arr->index);
    }
    return false;
}

bool IR_Generator::expressionReferencesAnyVar(AST_EXPRESSION_RULE *expr, const std::set<std::string> &vars) {
    if (!expr) return false;
    if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(expr)) {
        return vars.count(sv->variable_name) > 0;
    }
    if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(expr)) {
        return vars.count(av->array_name) > 0 || expressionReferencesAnyVar(av->index, vars);
    }
    if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        return expressionReferencesAnyVar(un->expression, vars);
    }
    if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        return expressionReferencesAnyVar(bin->left, vars) || expressionReferencesAnyVar(bin->right, vars);
    }
    if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(expr)) {
        for (auto *arg : call->arguments) {
            if (expressionReferencesAnyVar(arg, vars)) return true;
        }
    }
    return false;
}

void IR_Generator::collectArraysInExpr(AST_EXPRESSION_RULE *expr, std::vector<AST_ARRAY_VARIABLE *> &out) {
    if (!expr) return;
    if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(expr)) {
        out.push_back(av);
        collectArraysInExpr(av->index, out);
    } else if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(expr)) {
        collectArraysInExpr(un->expression, out);
    } else if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
        collectArraysInExpr(bin->left, out);
        collectArraysInExpr(bin->right, out);
    } else if (auto *call = dynamic_cast<AST_FUNCTION_CALL_EXPRESSION *>(expr)) {
        for (auto *arg : call->arguments) collectArraysInExpr(arg, out);
    }
}

bool IR_Generator::collectSimpleStmtArrays(AST_STATEMENT_RULE *stmt, std::vector<AST_ARRAY_VARIABLE *> &out) {
    if (!stmt) return true;
    if (auto *blk = dynamic_cast<AST_STATEMENTS_BLOCK *>(stmt)) {
        for (auto *s : blk->statements) {
            if (!collectSimpleStmtArrays(s, out)) return false;
        }
        return true;
    }
    if (auto *assign = dynamic_cast<AST_ASSIGNMENT_RULE *>(stmt)) {
        if (auto *av = dynamic_cast<AST_ARRAY_VARIABLE *>(assign->variable)) {
            if (av->tensor_element) return false;
            out.push_back(av);
            collectArraysInExpr(av->index, out);
        } else if (dynamic_cast<AST_SIMPLE_VARIABLE *>(assign->variable) == nullptr) {
            return false;
        }
        collectArraysInExpr(assign->expression, out);
        return true;
    }
    if (auto *if_s = dynamic_cast<AST_IF_STATEMENT *>(stmt)) {
        collectArraysInExpr(if_s->condition, out);
        return collectSimpleStmtArrays(if_s->if_block, out);
    }
    if (auto *ife_s = dynamic_cast<AST_IF_ELSE_STATEMENT *>(stmt)) {
        collectArraysInExpr(ife_s->condition, out);
        return collectSimpleStmtArrays(ife_s->if_block, out) &&
               collectSimpleStmtArrays(ife_s->else_block, out);
    }
    return false;
}

struct AffineIndexSpec {
    std::int64_t coeff = 0;
    int base_sign = 1;
    AST_EXPRESSION_RULE *base_expr = nullptr;
};

bool IR_Generator::tryEmitVersionedAffineForLoop(AST_FOR_LOOP_STATEMENT_RULE *for_statement) {
    if (!for_statement || !for_statement->for_block || blockHasDeclOrNonLocalControl(for_statement->for_block)) {
        return false;
    }
    auto *sv_iv = dynamic_cast<AST_SIMPLE_VARIABLE *>(for_statement->variable);
    auto *step_lit = dynamic_cast<AST_LITERAL *>(for_statement->step);
    if (!sv_iv || !step_lit || (step_lit->int_literal != 1 && step_lit->int_literal != -1)) {
        return false;
    }
    const int step_val = step_lit->int_literal;
    const std::string &iv_name = sv_iv->variable_name;
    if (variableType(iv_name, false) != ShortType::Int) return false;

    std::vector<std::string> modified;
    bool has_unknown = false;
    collectModifiedScalars(for_statement->for_block, modified, has_unknown);
    if (has_unknown || expressionContainsImpureCall(for_statement->from) ||
        expressionContainsImpureCall(for_statement->to) ||
        expressionContainsArray(for_statement->from) ||
        expressionContainsArray(for_statement->to)) {
        return false;
    }

    std::set<std::string> mutated_set(modified.begin(), modified.end());
    if (mutated_set.count(iv_name) > 0) return false;
    if (expressionReferencesAnyVar(for_statement->to, mutated_set) ||
        expressionReferencesVar(for_statement->to, iv_name)) {
        return false;
    }

    std::vector<AST_ARRAY_VARIABLE *> all_arrays;
    if (!collectSimpleStmtArrays(for_statement->for_block, all_arrays) || all_arrays.empty()) {
        return false;
    }

    std::set<std::string> invariant_blocklist = mutated_set;
    invariant_blocklist.insert(iv_name);

    auto extractAffine = [&](AST_EXPRESSION_RULE *expr, AffineIndexSpec &spec) -> bool {
        if (!expr || expressionContainsCall(expr) || expressionContainsArray(expr) || expressionHasDivOrMod(expr)) {
            return false;
        }
        auto isPureInvariant = [&](AST_EXPRESSION_RULE *e) {
            return !expressionReferencesAnyVar(e, invariant_blocklist);
        };
        auto matchLinearTerm = [&](AST_EXPRESSION_RULE *e, std::int64_t &coeff) -> bool {
            if (auto *v = dynamic_cast<AST_SIMPLE_VARIABLE *>(e)) {
                if (v->variable_name == iv_name) {
                    coeff = 1;
                    return true;
                }
                return false;
            }
            if (auto *un = dynamic_cast<AST_UNARY_EXPRESSION_RULE *>(e)) {
                if (un->op == UMINUS) {
                    if (auto *v = dynamic_cast<AST_SIMPLE_VARIABLE *>(un->expression)) {
                        if (v->variable_name == iv_name) {
                            coeff = -1;
                            return true;
                        }
                    }
                }
                return false;
            }
            if (auto *b = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(e)) {
                if (b->op == MULTIPLY) {
                    auto *l_lit = dynamic_cast<AST_LITERAL *>(b->left);
                    auto *l_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(b->left);
                    auto *r_lit = dynamic_cast<AST_LITERAL *>(b->right);
                    auto *r_var = dynamic_cast<AST_SIMPLE_VARIABLE *>(b->right);
                    if (l_lit && r_var && r_var->variable_name == iv_name &&
                        std::abs(static_cast<std::int64_t>(l_lit->int_literal)) <= 65536) {
                        coeff = l_lit->int_literal;
                        return true;
                    }
                    if (r_lit && l_var && l_var->variable_name == iv_name &&
                        std::abs(static_cast<std::int64_t>(r_lit->int_literal)) <= 65536) {
                        coeff = r_lit->int_literal;
                        return true;
                    }
                }
            }
            return false;
        };

        if (isPureInvariant(expr)) {
            spec = {0, 1, expr};
            return true;
        }
        std::int64_t coeff = 0;
        if (matchLinearTerm(expr, coeff)) {
            spec = {coeff, 1, nullptr};
            return true;
        }
        if (auto *bin = dynamic_cast<AST_BINARY_EXPRESSION_RULE *>(expr)) {
            if (bin->op == PLUS) {
                if (matchLinearTerm(bin->left, coeff) && isPureInvariant(bin->right)) {
                    spec = {coeff, 1, bin->right};
                    return true;
                }
                if (matchLinearTerm(bin->right, coeff) && isPureInvariant(bin->left)) {
                    spec = {coeff, 1, bin->left};
                    return true;
                }
            } else if (bin->op == MINUS) {
                if (matchLinearTerm(bin->right, coeff) && isPureInvariant(bin->left)) {
                    spec = {-coeff, 1, bin->left};
                    return true;
                }
                if (matchLinearTerm(bin->left, coeff) && isPureInvariant(bin->right)) {
                    spec = {coeff, -1, bin->right};
                    return true;
                }
            }
        }
        return false;
    };

    const StaticIntInterval from_interval = evaluateStaticIntInterval(for_statement->from);
    const StaticIntInterval to_interval = evaluateStaticIntInterval(for_statement->to);
    auto body_static_intervals = static_int_intervals;
    for (const auto &name : modified) body_static_intervals.erase(name);
    body_static_intervals.erase(iv_name);
    if (from_interval.known && to_interval.known) {
        constexpr std::int64_t kMin = std::numeric_limits<std::int32_t>::min();
        constexpr std::int64_t kMax = std::numeric_limits<std::int32_t>::max();
        if (step_val > 0 && from_interval.lo < to_interval.hi && to_interval.hi - 1 <= kMax - step_val) {
            body_static_intervals[iv_name] = {true, from_interval.lo, to_interval.hi - 1};
        } else if (step_val < 0 && from_interval.hi > to_interval.lo && to_interval.lo + 1 >= kMin - step_val) {
            body_static_intervals[iv_name] = {true, to_interval.lo + 1, from_interval.hi};
        }
    }

    struct DynamicCheck {
        const AST_ARRAY_VARIABLE *node = nullptr;
        std::int64_t num_elems = 0;
        AffineIndexSpec spec{};
    };
    std::vector<DynamicCheck> checks;
    for (AST_ARRAY_VARIABLE *av : all_arrays) {
        if (av->tensor_element) return false;
        Value *ptr = symbol_table_obj.return_locals(av->array_name);
        GlobalVariable *gv = module->getNamedGlobal(av->array_name);
        Type *stored_type = nullptr;
        if (auto *alloca = dyn_cast_or_null<AllocaInst>(ptr)) stored_type = alloca->getAllocatedType();
        else if (gv != nullptr) stored_type = gv->getValueType();
        auto *arr_ty = dyn_cast_or_null<ArrayType>(stored_type);
        if (!arr_ty) return false;
        const auto num_elems = static_cast<std::int64_t>(arr_ty->getNumElements());
        if (num_elems <= 0 || num_elems > std::numeric_limits<std::int32_t>::max()) return false;

        const auto static_idx = evaluateStaticIntIntervalWith(av->index, body_static_intervals);
        if (static_idx.known && static_idx.lo >= 0 && static_idx.hi < num_elems) {
            continue;
        }
        AffineIndexSpec spec;
        if (!extractAffine(av->index, spec)) return false;
        checks.push_back({av, num_elems, spec});
    }

    if (checks.empty()) {
        return false;
    }

    Function *funct = Builder.GetInsertBlock()->getParent();
    const auto saved_intervals = static_int_intervals;

    for_statement->from->accept(*this);
    Value *start_val = get_expression();
    for_statement->to->accept(*this);
    Value *to_val = get_expression();
    for_statement->variable->accept(*this);
    Value *iv_ptr = ret;
    load_variable = 0;
    Builder.CreateStore(start_val, iv_ptr);

    BasicBlock *precheck_BB = BasicBlock::Create(ShortGlobalContext, "for_v_precheck", funct);
    BasicBlock *fast_body_BB = BasicBlock::Create(ShortGlobalContext, "for_v_fast_body", funct);
    BasicBlock *fast_step_BB = BasicBlock::Create(ShortGlobalContext, "for_v_fast_step", funct);
    BasicBlock *slow_cond_BB = BasicBlock::Create(ShortGlobalContext, "for_v_slow_cond", funct);
    BasicBlock *slow_body_BB = BasicBlock::Create(ShortGlobalContext, "for_v_slow_body", funct);
    BasicBlock *slow_step_BB = BasicBlock::Create(ShortGlobalContext, "for_v_slow_step", funct);
    BasicBlock *after_BB = BasicBlock::Create(ShortGlobalContext, "for_v_after", funct);

    Value *enter_cond = (step_val > 0)
        ? Builder.CreateICmpSLT(start_val, to_val, "for_v_enter")
        : Builder.CreateICmpSGT(start_val, to_val, "for_v_enter");
    Builder.CreateCondBr(enter_cond, precheck_BB, after_BB);

    Builder.SetInsertPoint(precheck_BB);
    Value *start64 = Builder.CreateSExt(start_val, i64Ty(), "for_v_start64");
    Value *to64 = Builder.CreateSExt(to_val, i64Ty(), "for_v_to64");
    Value *iv_min64 = (step_val > 0)
        ? start64
        : Builder.CreateAdd(to64, ConstantInt::get(i64Ty(), 1, true), "for_v_min64");
    Value *iv_max64 = (step_val > 0)
        ? Builder.CreateSub(to64, ConstantInt::get(i64Ty(), 1, true), "for_v_max64")
        : start64;

    Value *all_ok = ConstantInt::getTrue(ShortGlobalContext);
    for (const auto &chk : checks) {
        Value *base64 = ConstantInt::get(i64Ty(), 0, true);
        Value *base_not_min = ConstantInt::getTrue(ShortGlobalContext);
        if (chk.spec.base_expr != nullptr) {
            chk.spec.base_expr->accept(*this);
            Value *base32 = get_expression();
            if (chk.spec.base_sign < 0) {
                base_not_min = Builder.CreateICmpNE(
                    base32, ConstantInt::get(i32Ty(), std::numeric_limits<std::int32_t>::min(), true), "for_v_not_min");
                base64 = Builder.CreateSub(ConstantInt::get(i64Ty(), 0, true), Builder.CreateSExt(base32, i64Ty()), "for_v_neg_base64");
            } else {
                base64 = Builder.CreateSExt(base32, i64Ty(), "for_v_base64");
            }
        }
        Value *coeff64 = ConstantInt::get(i64Ty(), chk.spec.coeff, true);
        Value *e1 = Builder.CreateAdd(base64, Builder.CreateMul(coeff64, iv_min64), "for_v_e1");
        Value *e2 = Builder.CreateAdd(base64, Builder.CreateMul(coeff64, iv_max64), "for_v_e2");
        Value *e1_lt = Builder.CreateICmpSLT(e1, e2);
        Value *emin = Builder.CreateSelect(e1_lt, e1, e2, "for_v_emin");
        Value *emax = Builder.CreateSelect(e1_lt, e2, e1, "for_v_emax");
        Value *lo_ok = Builder.CreateICmpSGE(emin, ConstantInt::get(i64Ty(), 0, true), "for_v_lo_ok");
        Value *hi_ok = Builder.CreateICmpSLT(emax, ConstantInt::get(i64Ty(), chk.num_elems, true), "for_v_hi_ok");
        Value *ok = Builder.CreateAnd(base_not_min, Builder.CreateAnd(lo_ok, hi_ok), "for_v_chk");
        all_ok = Builder.CreateAnd(all_ok, ok, "for_v_all_ok");
    }
    Builder.CreateCondBr(all_ok, fast_body_BB, slow_cond_BB);

    // Fast path (zero per-iteration array bounds checks on verified affine accesses).
    Builder.SetInsertPoint(fast_body_BB);
    static_int_intervals = body_static_intervals;
    loop_versioned_safe_arrays.clear();
    for (const auto &chk : checks) loop_versioned_safe_arrays.insert(chk.node);
    break_targets.push_back(after_BB);
    continue_targets.push_back(fast_step_BB);
    for_statement->for_block->accept(*this);
    continue_targets.pop_back();
    break_targets.pop_back();
    loop_versioned_safe_arrays.clear();
    if (!Builder.GetInsertBlock()->getTerminator()) Builder.CreateBr(fast_step_BB);

    Builder.SetInsertPoint(fast_step_BB);
    Value *fast_next = Builder.CreateAdd(typedLoad(iv_ptr, i32Ty()), ConstantInt::get(i32Ty(), step_val, true), "for_v_fast_next");
    Builder.CreateStore(fast_next, iv_ptr);
    Value *fast_cont = (step_val > 0)
        ? Builder.CreateICmpSLT(fast_next, to_val, "for_v_fast_cont")
        : Builder.CreateICmpSGT(fast_next, to_val, "for_v_fast_cont");
    BranchInst *fast_latch = Builder.CreateCondBr(fast_cont, fast_body_BB, after_BB);
    attachLoopVectorizeMetadata(fast_latch);

    // Fallback checked path preserving exact iteration-by-iteration runtime diagnostics.
    Builder.SetInsertPoint(slow_cond_BB);
    Value *slow_cur = typedLoad(iv_ptr, i32Ty(), "for_v_slow_cur");
    Value *slow_cond = (step_val > 0)
        ? Builder.CreateICmpSLT(slow_cur, to_val, "for_v_slow_cond")
        : Builder.CreateICmpSGT(slow_cur, to_val, "for_v_slow_cond");
    Builder.CreateCondBr(slow_cond, slow_body_BB, after_BB);

    Builder.SetInsertPoint(slow_body_BB);
    static_int_intervals = body_static_intervals;
    break_targets.push_back(after_BB);
    continue_targets.push_back(slow_step_BB);
    for_statement->for_block->accept(*this);
    continue_targets.pop_back();
    break_targets.pop_back();
    if (!Builder.GetInsertBlock()->getTerminator()) Builder.CreateBr(slow_step_BB);

    Builder.SetInsertPoint(slow_step_BB);
    Value *slow_next = Builder.CreateAdd(typedLoad(iv_ptr, i32Ty()), ConstantInt::get(i32Ty(), step_val, true), "for_v_slow_next");
    Builder.CreateStore(slow_next, iv_ptr);
    Builder.CreateBr(slow_cond_BB);

    Builder.SetInsertPoint(after_BB);
    static_int_intervals = saved_intervals;
    for (const auto &name : modified) static_int_intervals.erase(name);
    static_int_intervals.erase(iv_name);
    load_variable = 0;
    return true;
}

int IR_Generator::visit(AST_FOR_LOOP_STATEMENT_RULE *for_statement) {
    if (tryEmitUnrollAndJamReductionLoop(for_statement)) {
        return 0;
    }
    if (tryEmitStep4TiledSimd(for_statement)) {
        return 0;
    }
    if (tryEmitVersionedAffineForLoop(for_statement)) {
        return 0;
    }

    Function *funct = Builder.GetInsertBlock()->getParent();
    for_statement->from->accept(*this);
    Value *start = get_expression();
    const StaticIntInterval from_interval = expressionContainsCall(for_statement->from)
                                                ? StaticIntInterval{}
                                                : evaluateStaticIntInterval(for_statement->from);
    const StaticIntInterval step_interval = expressionContainsCall(for_statement->step)
                                                ? StaticIntInterval{}
                                                : evaluateStaticIntInterval(for_statement->step);
    const StaticIntInterval to_interval = expressionContainsCall(for_statement->to)
                                              ? StaticIntInterval{}
                                              : evaluateStaticIntInterval(for_statement->to);
    for_statement->variable->accept(*this);
    Value *variable = ret;
    Builder.CreateStore(start, variable);
    load_variable = 0;

    std::vector<std::string> modified;
    bool has_unknown = false;
    collectModifiedScalars(for_statement->for_block, modified, has_unknown);
    if (expressionContainsImpureCall(for_statement->step) ||
        expressionContainsImpureCall(for_statement->to)) {
        has_unknown = true;
    }
    if (has_unknown) {
        static_int_intervals.clear();
    } else {
        for (const auto &name : modified) static_int_intervals.erase(name);
    }

    std::string loop_var_name;
    bool loop_var_modified_in_body = false;
    if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(for_statement->variable)) {
        loop_var_name = sv->variable_name;
        for (const auto &name : modified) {
            if (name == loop_var_name) {
                loop_var_modified_in_body = true;
                break;
            }
        }
        static_int_intervals.erase(loop_var_name);
    }

    auto *const_step_lit = dynamic_cast<AST_LITERAL *>(for_statement->step);
    const bool has_nonzero_const_step = (const_step_lit != nullptr && const_step_lit->int_literal != 0);
    const int const_step_val = has_nonzero_const_step ? const_step_lit->int_literal : 0;

    AllocaInst *step_slot = has_nonzero_const_step ? nullptr : createEntryBlockAlloca(funct, i32Ty(), "for_step");
    BasicBlock *cond_BB = BasicBlock::Create(ShortGlobalContext, "for_condition", funct);
    BasicBlock *body_BB = BasicBlock::Create(ShortGlobalContext, "for_body", funct);
    BasicBlock *step_BB = BasicBlock::Create(ShortGlobalContext, "for_step_block", funct);
    BasicBlock *after_BB = BasicBlock::Create(ShortGlobalContext, "for_after", funct);
    Builder.CreateBr(cond_BB);

    Builder.SetInsertPoint(cond_BB);
    Value *cur_val = typedLoad(variable, i32Ty(), "for_current");
    Value *cond = nullptr;
    if (has_nonzero_const_step) {
        for_statement->to->accept(*this);
        Value *to_val = get_expression();
        if (const_step_val > 0) {
            cond = Builder.CreateICmpSLT(cur_val, to_val, "for_forward_cond");
        } else {
            cond = Builder.CreateICmpSGT(cur_val, to_val, "for_reverse_cond");
        }
    } else {
        for_statement->step->accept(*this);
        Value *step = get_expression();
        emitRuntimeFailureIf(Builder.CreateICmpEQ(step, ConstantInt::get(i32Ty(), 0, true), "for_step_zero"),
                             diag::RuntimeLoopStepZero, "loop step must be non-zero");
        Builder.CreateStore(step, step_slot);
        for_statement->to->accept(*this);
        Value *to_val = get_expression();
        Value *positive = Builder.CreateICmpSGT(step, ConstantInt::get(i32Ty(), 0, true), "for_step_positive");
        Value *positive_cond = Builder.CreateICmpSLT(cur_val, to_val, "for_forward_cond");
        Value *negative_cond = Builder.CreateICmpSGT(cur_val, to_val, "for_reverse_cond");
        cond = Builder.CreateSelect(positive, positive_cond, negative_cond, "forcond");
    }
    Builder.CreateCondBr(cond, body_BB, after_BB);

    Builder.SetInsertPoint(body_BB);
    if (!loop_var_name.empty() && !loop_var_modified_in_body && !has_unknown &&
        from_interval.known && to_interval.known && step_interval.known &&
        step_interval.lo == step_interval.hi && step_interval.lo != 0) {
        const std::int64_t step_c = step_interval.lo;
        constexpr std::int64_t kMin = std::numeric_limits<std::int32_t>::min();
        constexpr std::int64_t kMax = std::numeric_limits<std::int32_t>::max();
        if (step_c > 0 && from_interval.lo < to_interval.hi &&
            to_interval.hi - 1 <= kMax - step_c) {
            static_int_intervals[loop_var_name] = {true, from_interval.lo, to_interval.hi - 1};
        } else if (step_c < 0 && from_interval.hi > to_interval.lo &&
                   to_interval.lo + 1 >= kMin - step_c) {
            static_int_intervals[loop_var_name] = {true, to_interval.lo + 1, from_interval.hi};
        }
    }
    break_targets.push_back(after_BB);
    continue_targets.push_back(step_BB);
    for_statement->for_block->accept(*this);
    continue_targets.pop_back();
    break_targets.pop_back();
    if (!Builder.GetInsertBlock()->getTerminator()) Builder.CreateBr(step_BB);

    Builder.SetInsertPoint(step_BB);
    Value *saved_step = has_nonzero_const_step
        ? ConstantInt::get(i32Ty(), const_step_val, true)
        : typedLoad(step_slot, i32Ty(), "for_saved_step");
    Value *next = Builder.CreateAdd(typedLoad(variable, i32Ty()), saved_step, "for_next");
    Builder.CreateStore(next, variable);
    BranchInst *for_latch = Builder.CreateBr(cond_BB);
    attachLoopVectorizeMetadata(for_latch);

    Builder.SetInsertPoint(after_BB);
    if (has_unknown) {
        static_int_intervals.clear();
    } else {
        for (const auto &name : modified) static_int_intervals.erase(name);
        if (!loop_var_name.empty()) static_int_intervals.erase(loop_var_name);
    }
    return 0;
}

int IR_Generator::visit(AST_WHILE_LOOP_STATEMENT_RULE *while_statement) {
    std::vector<std::string> modified;
    bool has_unknown = false;
    collectModifiedScalars(while_statement->while_block, modified, has_unknown);
    if (expressionContainsImpureCall(while_statement->condition))
        has_unknown = true;
    if (has_unknown) {
        static_int_intervals.clear();
    } else {
        for (const auto &name : modified) static_int_intervals.erase(name);
    }

    Function *funct = Builder.GetInsertBlock()->getParent();
    BasicBlock *cond_BB = BasicBlock::Create(ShortGlobalContext, "while_condition", funct);
    BasicBlock *body_BB = BasicBlock::Create(ShortGlobalContext, "while_body", funct);
    BasicBlock *after_BB = BasicBlock::Create(ShortGlobalContext, "while_after", funct);
    Builder.CreateBr(cond_BB);
    Builder.SetInsertPoint(cond_BB);
    while_statement->condition->accept(*this);
    Value *condition_value = get_condition();
    Builder.CreateCondBr(condition_value, body_BB, after_BB);
    Builder.SetInsertPoint(body_BB);
    break_targets.push_back(after_BB);
    continue_targets.push_back(cond_BB);
    while_statement->while_block->accept(*this);
    continue_targets.pop_back();
    break_targets.pop_back();
    if (!Builder.GetInsertBlock()->getTerminator()) Builder.CreateBr(cond_BB);
    Builder.SetInsertPoint(after_BB);
    if (has_unknown) {
        static_int_intervals.clear();
    } else {
        for (const auto &name : modified) static_int_intervals.erase(name);
    }
    return 0;
}

int IR_Generator::visit(AST_BREAK *) {
    if (break_targets.empty()) {
        ShowError("break reached lowering outside loop");
        return 0;
    }
    Builder.CreateBr(break_targets.back());
    return 0;
}

int IR_Generator::visit(AST_CONTINUE *) {
    if (continue_targets.empty()) {
        ShowError("continue reached lowering outside loop");
        return 0;
    }
    Builder.CreateBr(continue_targets.back());
    return 0;
}

int IR_Generator::visit(AST_RETURN_STATEMENT *statement) {
    Function *function = Builder.GetInsertBlock()->getParent();
    if (function->getReturnType()->isVoidTy()) {
        Builder.CreateRetVoid();
        return 0;
    }
    if (statement->expression) {
        statement->expression->accept(*this);
        Value *value = asExactLoweredType(get_expression(), active_function_return_type);
        if (value) Builder.CreateRet(value);
    } else {
        ShowError("non-void return reached lowering without a value");
        Builder.CreateUnreachable();
    }
    return 0;
}

int IR_Generator::visit(AST_GOTO_STATEMENT_RULE *goto_statement) {
    static_int_intervals.clear();
    if (goto_label_scopes.empty()) {
        ShowError("goto reached lowering without a lexical label scope");
        return 0;
    }
    const auto target = goto_label_scopes.back().find(goto_statement->label);
    if (target == goto_label_scopes.back().end()) {
        ShowError("goto target was not resolved by semantic analysis");
        return 0;
    }
    if (goto_statement->condition == nullptr) {
        Builder.CreateBr(target->second);
        return 0;
    }
    goto_statement->condition->accept(*this);
    Value *condition = get_condition();
    Function *function = Builder.GetInsertBlock()->getParent();
    BasicBlock *next = BasicBlock::Create(ShortGlobalContext, "goto_next", function);
    Builder.CreateCondBr(condition, target->second, next);
    Builder.SetInsertPoint(next);
    return 0;
}

int IR_Generator::visit(AST_READ_RULE *read_statement) {
    FunctionType *fflush_ty = FunctionType::get(i32Ty(), {i8PtrTy()}, false);
    FunctionCallee fflush_fn = module->getOrInsertFunction("fflush", fflush_ty);
    for (auto *var : read_statement->variables) {
        var->accept(*this);
        Value *v = ret;
        const ShortType type = load_type;
        const bool is_tensor = load_tensor;
        load_tensor = false;
        load_variable = 0;
        if (auto *sv = dynamic_cast<AST_SIMPLE_VARIABLE *>(var)) {
            static_int_intervals.erase(sv->variable_name);
        }
        if (Function *flush_fn = ensureFlushStdout()) {
            Builder.CreateCall(flush_fn, {});
        }
        Builder.CreateCall(fflush_fn, {ConstantPointerNull::get(i8PtrTy())});
        if (is_tensor) {
            Function *reader = ensureFastReadF64();
            Value *parsed = Builder.CreateCall(reader, {}, "fastReadTensorF64Call");
            Value *maximum = ConstantFP::get(f64Ty(), std::numeric_limits<float>::max());
            Value *minimum = ConstantFP::get(f64Ty(), -std::numeric_limits<float>::max());
            emitRuntimeFailureIf(Builder.CreateOr(Builder.CreateFCmpUGT(parsed, maximum),
                                                  Builder.CreateFCmpULT(parsed, minimum)),
                                 diag::RuntimeInvalidState,
                                 "tensor store is outside the finite FP32 range");
            ret = Builder.CreateStore(
                Builder.CreateFPTrunc(parsed, Type::getFloatTy(ShortGlobalContext)), v);
            continue;
        }
        if (type == ShortType::Float) {
            Function *reader = ensureFastReadF64();
            Value *parsed = Builder.CreateCall(reader, {}, "fastReadF64Call");
            ret = Builder.CreateStore(parsed, v);
        } else if (type == ShortType::Int || type == ShortType::Boolean) {
            Function *reader = ensureFastReadI32();
            Value *parsed = Builder.CreateCall(reader, {}, "fastReadI32Call");
            ret = Builder.CreateStore(parsed, v);
        } else {
            ShowError("unsupported read target type reached lowering after semantic validation");
            return 0;
        }
    }
    return 0;
}

int IR_Generator::visit(AST_PRINT_RULE *print_statement) {
    const int sz = static_cast<int>(print_statement->printables.size());
    for (int i = 0; i < sz; i++) {
        const char *sep = (i != sz - 1) ? " " : "\n";
        vector<Value*> args;
        AST_PRINTABLE_ITEM &p = print_statement->printables[i];
        if (p.expression) {
            p.expression->accept(*this);
            Value *v = get_expression();
            if (ret_type == ShortType::Float) {
                if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
                args.push_back(Builder.CreateGlobalStringPtr(std::string("%.17g") + sep));
                args.push_back(v);
            } else if (ret_type == ShortType::String) {
                if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
                args.push_back(Builder.CreateGlobalStringPtr(std::string("%s") + sep));
                args.push_back(safeStringPointer(v));
            } else {
                Value *print_value = asExactLoweredType(v, ret_type);
                if (!print_value) return 0;
                if (Function *fast_print = ensureFastPrintI32()) {
                    ret = Builder.CreateCall(
                        fast_print,
                        {print_value, ConstantInt::get(i32Ty(), static_cast<unsigned char>(sep[0]), true)});
                    continue;
                }
                args.push_back(Builder.CreateGlobalStringPtr(std::string("%d") + sep));
                args.push_back(print_value);
            }
        } else {
            if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
            p.string_literal->accept(*this);
            string printable = stripQuotes(str_);
            args.push_back(Builder.CreateGlobalStringPtr(std::string("%s") + sep));
            args.push_back(Builder.CreateGlobalStringPtr(printable));
        }
        ret = Builder.CreateCall(CalleeF, args, "printfCall");
    }
    return 0;
}

int IR_Generator::visit(AST_LABEL_RULE *label_statement) {
    static_int_intervals.clear();
    if (goto_label_scopes.empty()) {
        ShowError("label reached lowering without a lexical label scope");
        return 0;
    }
    const auto target = goto_label_scopes.back().find(label_statement->label);
    if (target == goto_label_scopes.back().end()) {
        ShowError("label was not registered before lowering");
        return 0;
    }
    if (Builder.GetInsertBlock() && !Builder.GetInsertBlock()->getTerminator())
        Builder.CreateBr(target->second);
    Builder.SetInsertPoint(target->second);
    return 0;
}

int IR_Generator::visit(AST_GREENAI_REPORT_RULE *greenai_report) {
    greenai_report->inferences->accept(*this);
    Value *inferences = get_expression();
    greenai_report->watts->accept(*this);
    Value *watts = get_expression();
    greenai_report->seconds->accept(*this);
    Value *seconds = get_expression();
    Value *energy = Builder.CreateMul(watts, seconds, "greenai_energy_j");
    Value *min_inferences = Builder.CreateICmpEQ(
        inferences, ConstantInt::get(i32Ty(), std::numeric_limits<std::int32_t>::min(), true),
        "greenai_min_inferences");
    Value *negative_one_energy = Builder.CreateICmpEQ(energy, ConstantInt::get(i32Ty(), -1, true),
                                                      "greenai_negative_one_energy");
    Value *div_overflow =
        Builder.CreateAnd(min_inferences, negative_one_energy, "greenai_div_overflow");
    emitRuntimeFailureIf(div_overflow, diag::RuntimeArithmeticDomainError,
                         "greenai report division overflow for INT_MIN / -1");
    Value *zero_energy = Builder.CreateICmpEQ(energy, ConstantInt::get(i32Ty(), 0, true), "greenai_zero_energy");
    Value *safe_energy = Builder.CreateSelect(zero_energy, ConstantInt::get(i32Ty(), 1, true), energy);
    Value *raw_efficiency = Builder.CreateSDiv(inferences, safe_energy, "greenai_raw_inf_per_j");
    Value *efficiency = Builder.CreateSelect(zero_energy, ConstantInt::get(i32Ty(), 0, true), raw_efficiency, "greenai_inf_per_j");
    std::string workload = stripQuotes(greenai_report->workload_name);
    if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
    vector<Value*> args;
    args.push_back(Builder.CreateGlobalStringPtr("GreenAI workload %s: inferences=%d energy_j=%d inf_per_j=%d\n"));
    args.push_back(Builder.CreateGlobalStringPtr(workload));
    args.push_back(inferences);
    args.push_back(energy);
    args.push_back(efficiency);
    ret = Builder.CreateCall(CalleeF, args, "greenaiPrintfCall");
    return 0;
}

int IR_Generator::visit(AST_AI_INFER_RULE *ai_infer) {
    std::string model_path = stripQuotes(ai_infer->model_path);
    std::string shape_csv = stripQuotes(ai_infer->shape_csv);
    std::string input_csv = stripQuotes(ai_infer->input_csv);
    if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
    vector<Value*> args;
    args.push_back(Builder.CreateGlobalStringPtr("AI inference request: model=%s shape=%s input=%s\n"));
    args.push_back(Builder.CreateGlobalStringPtr(model_path));
    args.push_back(Builder.CreateGlobalStringPtr(shape_csv));
    args.push_back(Builder.CreateGlobalStringPtr(input_csv));
    ret = Builder.CreateCall(CalleeF, args, "aiInferPrintfCall");
    emitShortHandRuntimeCall("short_ai_infer_legacy", {model_path, shape_csv, input_csv});
    return 0;
}

int IR_Generator::visit(AST_BINARY_EXPRESSION_RULE *binary_operator_expression) {
    const int op = binary_operator_expression->op;
    binary_operator_expression->left->accept(*this);
    Value *L = get_expression();
    const ShortType left_type = ret_type;

    if (op == AND || op == OR) {
        is_condition = is_expression = 0;
        Value *lhs_bool = asBool(L);
        BasicBlock *lhs_end_bb = Builder.GetInsertBlock();
        if (!lhs_bool || !lhs_end_bb) {
            ret = ShowError("invalid left operand in logical expression");
            load_variable = 0;
            return 0;
        }
        Function *function = lhs_end_bb->getParent();
        BasicBlock *rhs_bb =
            BasicBlock::Create(ShortGlobalContext, op == AND ? "and.rhs" : "or.rhs", function);
        BasicBlock *merge_bb =
            BasicBlock::Create(ShortGlobalContext, op == AND ? "and.merge" : "or.merge", function);
        if (op == AND) {
            Builder.CreateCondBr(lhs_bool, rhs_bb, merge_bb);
        } else {
            Builder.CreateCondBr(lhs_bool, merge_bb, rhs_bb);
        }

        Builder.SetInsertPoint(rhs_bb);
        binary_operator_expression->right->accept(*this);
        Value *R = get_expression();
        const ShortType right_type = ret_type;
        if (left_type != right_type) {
            ret = ShowError("type mismatch reached lowering after semantic validation");
            load_variable = 0;
            return 0;
        }
        Value *rhs_bool = asBool(R);
        BasicBlock *rhs_end_bb = Builder.GetInsertBlock();
        if (!rhs_bool || !rhs_end_bb) {
            ret = ShowError("invalid right operand in logical expression");
            load_variable = 0;
            return 0;
        }
        const bool rhs_terminated = (rhs_end_bb->getTerminator() != nullptr);
        if (!rhs_terminated) {
            Builder.CreateBr(merge_bb);
        }

        Builder.SetInsertPoint(merge_bb);
        PHINode *phi =
            Builder.CreatePHI(i1Ty(), rhs_terminated ? 1 : 2, op == AND ? "andtmp" : "ortmp");
        phi->addIncoming(ConstantInt::get(i1Ty(), op == AND ? 0 : 1), lhs_end_bb);
        if (!rhs_terminated) {
            phi->addIncoming(rhs_bool, rhs_end_bb);
        }
        ret = phi;
        ret_type = ShortType::Boolean;
        is_condition = 1;
        load_variable = 0;
        return 0;
    }

    binary_operator_expression->right->accept(*this);
    Value *R = get_expression();
    const ShortType right_type = ret_type;

    if (left_type == ShortType::Boolean && right_type == ShortType::Boolean) {
        L = asExactLoweredType(L, ShortType::Boolean);
        R = asExactLoweredType(R, ShortType::Boolean);
    }
    is_condition = is_expression = 0;
    if (left_type != right_type) {
        ret = ShowError("type mismatch reached lowering after semantic validation");
        return 0;
    }
    if (left_type == ShortType::String && (op == EQUAL || op == NOT_EQUAL)) {
        FunctionType *strcmpType = FunctionType::get(i32Ty(), {i8PtrTy(), i8PtrTy()}, false);
        FunctionCallee strcmpFn = module->getOrInsertFunction("strcmp", strcmpType);
        Value *comparison = Builder.CreateCall(
            strcmpFn, {safeStringPointer(L), safeStringPointer(R)}, "strcmp_result");
        Value *equal = Builder.CreateICmpEQ(comparison, ConstantInt::get(i32Ty(), 0, true), "string_equal");
        ret = op == EQUAL ? equal : Builder.CreateNot(equal, "string_not_equal");
        ret_type = ShortType::Boolean;
        is_condition = 1;
    }
    else if (left_type == ShortType::Float) {
        auto applyFpContract = [&](Value *v) -> Value * {
            if (effectiveFpContractMode() == FpContractModeInternal::Fast) {
                if (auto *fpo = dyn_cast_or_null<FPMathOperator>(v)) {
                    (void)fpo;
                    if (auto *inst = dyn_cast<Instruction>(v)) {
                        FastMathFlags fmf = inst->getFastMathFlags();
                        fmf.setAllowContract(true);
                        inst->setFastMathFlags(fmf);
                    }
                }
            }
            return v;
        };
        if (op == PLUS)
            ret = applyFpContract(Builder.CreateFAdd(L, R, "faddtmp")), ret_type = ShortType::Float,
            is_expression = 1;
        else if (op == MINUS)
            ret = applyFpContract(Builder.CreateFSub(L, R, "fsubtmp")), ret_type = ShortType::Float,
            is_expression = 1;
        else if (op == MULTIPLY)
            ret = applyFpContract(Builder.CreateFMul(L, R, "fmultmp")), ret_type = ShortType::Float,
            is_expression = 1;
        else if (op == DIVIDE) {
            if (auto *cfp = dyn_cast<ConstantFP>(R)) {
                const double divisor = cfp->getValueAPF().convertToDouble();
                if (std::isfinite(divisor) && divisor != 0.0) {
                    int exp = 0;
                    const double mant = std::frexp(divisor, &exp);
                    if (std::abs(mant) == 0.5) {
                        ret = Builder.CreateFMul(L, ConstantFP::get(f64Ty(), 1.0 / divisor), "fdivtmp");
                    } else {
                        ret = Builder.CreateFDiv(L, R, "fdivtmp");
                    }
                    ret_type = ShortType::Float;
                    is_expression = 1;
                    load_variable = 0;
                    return 0;
                }
            }
            Value *zero = Builder.CreateFCmpOEQ(R, ConstantFP::get(f64Ty(), 0.0), "float_zero_divisor");
            emitRuntimeFailureIf(zero, diag::RuntimeArithmeticDomainError,
                                 "float division by zero is forbidden");
            ret = Builder.CreateFDiv(L, R, "fdivtmp");
            ret_type = ShortType::Float;
            is_expression = 1;
        }
        else if (op == LESS) ret = Builder.CreateFCmpOLT(L, R, "flttmp"), ret_type = ShortType::Boolean, is_condition = 1;
        else if (op == GREATER) ret = Builder.CreateFCmpOGT(L, R, "fgttmp"), ret_type = ShortType::Boolean, is_condition = 1;
        else if (op == LESS_OR_EQUAL) ret = Builder.CreateFCmpOLE(L, R, "fletmp"), ret_type = ShortType::Boolean, is_condition = 1;
        else if (op == GREATER_OR_EQUAL) ret = Builder.CreateFCmpOGE(L, R, "fgetmp"), ret_type = ShortType::Boolean, is_condition = 1;
        else if (op == EQUAL) ret = Builder.CreateFCmpOEQ(L, R, "feqtmp"), ret_type = ShortType::Boolean, is_condition = 1;
        else if (op == NOT_EQUAL) ret = Builder.CreateFCmpUNE(L, R, "fnetmp"), ret_type = ShortType::Boolean, is_condition = 1;
        else ret = ShowError("unsupported float operator reached lowering");
    }
    else if (op == PLUS) ret = Builder.CreateAdd(L, R, "addtmp"), ret_type = ShortType::Int, is_expression = 1;
    else if (op == MINUS) ret = Builder.CreateSub(L, R, "subtmp"), ret_type = ShortType::Int, is_expression = 1;
    else if (op == MULTIPLY) ret = Builder.CreateMul(L, R, "multmp"), ret_type = ShortType::Int, is_expression = 1;
    else if (op == DIVIDE || op == MODULO) {
        bool proven_safe_int_div = false;
        if (auto *ci = dyn_cast<ConstantInt>(R)) {
            const std::int64_t div_val = ci->getSExtValue();
            if (div_val != 0 && div_val != -1) proven_safe_int_div = true;
        }
        if (!proven_safe_int_div) {
            Value *zero = Builder.CreateICmpEQ(R, ConstantInt::get(i32Ty(), 0, true), "arith_zero_divisor");
            Value *min_value = Builder.CreateICmpEQ(L, ConstantInt::get(i32Ty(), std::numeric_limits<std::int32_t>::min(), true), "arith_min_value");
            Value *negative_one = Builder.CreateICmpEQ(R, ConstantInt::get(i32Ty(), -1, true), "arith_negative_one");
            Value *overflow = Builder.CreateAnd(min_value, negative_one, "arith_div_overflow");
            emitRuntimeFailureIf(Builder.CreateOr(zero, overflow, "arith_domain_error"),
                                 diag::RuntimeArithmeticDomainError,
                                 op == DIVIDE ? "integer division domain error" : "integer remainder domain error");
        }
        ret = op == DIVIDE ? Builder.CreateSDiv(L, R, "divtmp") : Builder.CreateSRem(L, R, "modtmp");
        ret_type = ShortType::Int;
        is_expression = 1;
    }
    else if (op == LESS) ret = Builder.CreateICmpSLT(L, R, "lttmp"), ret_type = ShortType::Boolean, is_condition = 1;
    else if (op == GREATER) ret = Builder.CreateICmpSGT(L, R, "gttmp"), ret_type = ShortType::Boolean, is_condition = 1;
    else if (op == LESS_OR_EQUAL) ret = Builder.CreateICmpSLE(L, R, "letmp"), ret_type = ShortType::Boolean, is_condition = 1;
    else if (op == GREATER_OR_EQUAL) ret = Builder.CreateICmpSGE(L, R, "getmp"), ret_type = ShortType::Boolean, is_condition = 1;
    else if (op == EQUAL) ret = Builder.CreateICmpEQ(L, R, "eqtmp"), ret_type = ShortType::Boolean, is_condition = 1;
    else if (op == NOT_EQUAL)
        ret = Builder.CreateICmpNE(L, R, "netmp"), ret_type = ShortType::Boolean, is_condition = 1;
    else ret = ShowError("Not a supported binary operator");
    load_variable = 0;
    return 0;
}

int IR_Generator::visit(AST_UNARY_EXPRESSION_RULE *unary_operator_expression) {
    unary_operator_expression->expression->accept(*this);
    Value *R = get_expression();
    if (unary_operator_expression->op == UMINUS) {
        if (ret_type == ShortType::Float) ret = Builder.CreateFNeg(R, "fnegtmp");
        else ret = Builder.CreateNeg(R, "negtmp");
    } else if (unary_operator_expression->op == NOT) {
        Value *b = asBool(R);
        ret = Builder.CreateZExt(Builder.CreateNot(b, "nottmp"), i32Ty(), "noti32");
        ret_type = ShortType::Boolean;
    } else if (unary_operator_expression->op == TO_INT) {
        if (ret_type == ShortType::Float) {
            Value *lo = ConstantFP::get(
                f64Ty(), static_cast<double>(std::numeric_limits<std::int32_t>::min()));
            Value *hi = ConstantFP::get(
                f64Ty(), static_cast<double>(std::numeric_limits<std::int32_t>::max()));
            Value *bad =
                Builder.CreateOr(Builder.CreateFCmpULT(R, lo, "f2i_low_or_nan"),
                                 Builder.CreateFCmpUGT(R, hi, "f2i_high_or_nan"), "f2i_invalid");
            emitRuntimeFailureIf(bad, diag::SemanticInvalidConversion,
                                 "cannot convert NaN, infinity, or out-of-range float64 to int32");
            ret = Builder.CreateFPToSI(R, i32Ty(), "f2i");
        } else {
            ret = R;
        }
        ret_type = ShortType::Int;
    } else if (unary_operator_expression->op == TO_FLOAT) {
        if (ret_type == ShortType::Float) {
            ret = R;
        } else {
            ret = Builder.CreateSIToFP(R, f64Ty(), "i2f");
        }
        ret_type = ShortType::Float;
    } else {
        ret = ShowError("Not a supported unary operator");
    }
    is_expression = 1;
    is_condition = 0;
    load_variable = 0;
    return 0;
}

int IR_Generator::visit(AST_SIMPLE_VARIABLE *variable_single_int) {
    load_tensor = false;
    load_is_array = false;
    const std::string var_name = variable_single_int->resolved_symbol.empty()
                                     ? variable_single_int->variable_name
                                     : variable_single_int->resolved_symbol;
    ret = symbol_table_obj.return_locals(var_name);
    if (!ret) ret = module->getNamedGlobal(var_name);
    if (!ret) ret = ShowError("Unknown Variable name " + var_name);
    load_type = variableType(var_name, false);
    load_composite_name = load_type == ShortType::Composite ? variableCompositeName(var_name) : "";
    ret_type = load_type;
    load_variable = 1;
    is_expression = 1;
    return 0;
}

int IR_Generator::visit(AST_ARRAY_VARIABLE *variable_array_int) {
    const std::string array_name = variable_array_int->resolved_symbol.empty()
                                       ? variable_array_int->array_name
                                       : variable_array_int->resolved_symbol;
    load_tensor = false;
    if (variable_array_int->tensor_element) {
        auto info_it = tensor_ir_info.find(array_name);
        if (info_it == tensor_ir_info.end()) {
            ret = ShowError("Unknown tensor " + array_name);
            return 0;
        }
        const TensorIRInfo &info = info_it->second;
        emitRuntimeFailureIf(Builder.CreateNot(typedLoad(info.ready_global, i1Ty())),
                             diag::RuntimeInvalidState, "tensor declaration has not executed");
        std::vector<AST_EXPRESSION_RULE *> idx_exprs = variable_array_int->indices;
        if (idx_exprs.empty() && variable_array_int->index != nullptr) {
            idx_exprs.push_back(variable_array_int->index);
        }
        Value *linear = ConstantInt::get(i64Ty(), 0);
        if (idx_exprs.size() == 1U) {
            idx_exprs[0]->accept(*this);
            Value *idx32 = get_expression();
            Value *idx64 = Builder.CreateSExt(idx32, i64Ty(), "tidx64");
            Value *total = typedLoad(info.total_elems_global, i64Ty(), "ttotal");
            Value *neg = Builder.CreateICmpSLT(idx64, ConstantInt::get(i64Ty(), 0));
            Value *ge = Builder.CreateICmpSGE(idx64, total);
            emitRuntimeFailureIf(Builder.CreateOr(neg, ge), diag::RuntimeArrayBounds,
                                 "tensor index is outside bounds");
            linear = idx64;
        } else {
            ArrayType *dims_arr_ty = ArrayType::get(i64Ty(), static_cast<uint64_t>(info.rank));
            for (std::size_t d = 0; d < idx_exprs.size(); ++d) {
                idx_exprs[d]->accept(*this);
                Value *idx32 = get_expression();
                Value *idx64 = Builder.CreateSExt(idx32, i64Ty(), "tmidx64");
                Value *dim_ptr = Builder.CreateInBoundsGEP(
                    dims_arr_ty, info.dims_global,
                    {ConstantInt::get(i32Ty(), 0),
                     ConstantInt::get(i32Ty(), static_cast<uint32_t>(d))});
                Value *dim_val = typedLoad(dim_ptr, i64Ty(), "tdim");
                Value *neg = Builder.CreateICmpSLT(idx64, ConstantInt::get(i64Ty(), 0));
                Value *ge = Builder.CreateICmpSGE(idx64, dim_val);
                emitRuntimeFailureIf(Builder.CreateOr(neg, ge), diag::RuntimeArrayBounds,
                                     "tensor multi-dimensional index is outside bounds");
                linear = Builder.CreateAdd(Builder.CreateMul(linear, dim_val), idx64);
            }
        }
        Value *base_ptr = typedLoad(info.data_ptr_global, i8PtrTy(), "tdata");
        Type *elem_ty = tensorElemLLVMType(info.element_type);
        ret = Builder.CreateInBoundsGEP(elem_ty, base_ptr, linear, "telem_ptr");
        const auto dt = shorthand::ai::parseElementType(info.element_type);
        load_tensor = true;
        load_tensor_element_type = dt;
        load_variable = 1;
        load_type = tensorElementShortTypeIR(dt);
        load_composite_name.clear();
        ret_type = load_type;
        is_expression = 1;
        return 0;
    }
    variable_array_int->index->accept(*this);
    Value *index = get_expression();
    const bool index_has_call = expressionContainsCall(variable_array_int->index);
    const StaticIntInterval idx_interval =
        index_has_call ? StaticIntInterval{} : evaluateStaticIntInterval(variable_array_int->index);
    if (variable_array_int->slice_element) {
        Value *slice_ptr = symbol_table_obj.return_locals(array_name);
        if (!slice_ptr)
            slice_ptr = module->getNamedGlobal(array_name);
        const std::string comp_name = variableCompositeName(array_name);
        StructType *st = compositeType(comp_name);
        if (!slice_ptr || !st) {
            ret = ShowError("Unknown slice " + array_name);
            return 0;
        }
        Value *slice_val = typedLoad(slice_ptr, st, "slice_load");
        Value *base_ptr = Builder.CreateExtractValue(slice_val, {0}, "slice_ptr");
        Value *len64 = Builder.CreateExtractValue(slice_val, {1}, "slice_len");
        Value *idx64 = Builder.CreateSExt(asI32(index), i64Ty(), "slice_idx64");
        Value *oob = Builder.CreateOr(
            Builder.CreateICmpSLT(idx64, ConstantInt::get(i64Ty(), 0, true), "slice_idx_neg"),
            Builder.CreateICmpSGE(idx64, len64, "slice_idx_oob"), "slice_bounds_err");
        emitRuntimeFailureIf(oob, diag::RuntimeArrayBounds,
                             "slice index is outside bounds for `" +
                                 variable_array_int->array_name + "`");
        Type *elem_ty = parseType(variable_array_int->slice_element_type);
        ret = Builder.CreateInBoundsGEP(elem_ty, base_ptr, idx64, "slice_elem_ptr");
        load_type = variable_array_int->slice_element_type;
        load_composite_name.clear();
        ret_type = load_type;
        load_variable = 1;
        is_expression = 1;
        return 0;
    }
    Value *array_pointer = symbol_table_obj.return_locals(array_name);
    GlobalVariable *array_global = module->getNamedGlobal(array_name);
    if (array_pointer == nullptr) array_pointer = array_global;
    if (!array_pointer) {
        ret = ShowError("Unknown Array name " + array_name);
        return 0;
    }
    Type *stored_type = nullptr;
    if (auto *alloca = dyn_cast<AllocaInst>(array_pointer)) stored_type = alloca->getAllocatedType();
    else if (array_global != nullptr) stored_type = array_global->getValueType();
    ArrayType *array_type = dyn_cast_or_null<ArrayType>(stored_type);
    if (!array_type) {
        ret = ShowError("Variable is not an array " + array_name);
        return 0;
    }
    const auto num_elems = static_cast<std::int64_t>(array_type->getNumElements());
    const bool proven_in_bounds =
        !index_has_call &&
        ((loop_versioned_safe_arrays.count(variable_array_int) > 0) ||
         (idx_interval.known && idx_interval.lo >= 0 && idx_interval.hi < num_elems));
    if (!proven_in_bounds) {
        Value *oob = nullptr;
        if (num_elems <= static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max())) {
            oob = Builder.CreateICmpUGE(
                index, ConstantInt::get(i32Ty(), array_type->getNumElements(), false), "array_bounds_error");
        } else {
            Value *negative = Builder.CreateICmpSLT(index, ConstantInt::get(i32Ty(), 0, true), "array_index_negative");
            Value *too_large = Builder.CreateICmpSGE(
                index, ConstantInt::get(i32Ty(), array_type->getNumElements(), false), "array_index_too_large");
            oob = Builder.CreateOr(negative, too_large, "array_bounds_error");
        }
        emitRuntimeFailureIf(oob,
                             diag::RuntimeArrayBounds,
                             "array index is outside declared bounds for `" + array_name + "`");
    }
    vector<Value*> array_index;
    array_index.push_back(ConstantInt::get(i32Ty(), 0, true));
    array_index.push_back(index);
    ret = Builder.CreateInBoundsGEP(array_type, array_pointer, array_index, array_name + "_IDX");
    load_type = variableType(array_name, true);
    load_composite_name.clear();
    ret_type = load_type;
    load_variable = 1;
    load_is_array = true;
    is_expression = 1;
    return 0;
}

int IR_Generator::visit(AST_MEMBER_VARIABLE *member) {
    load_tensor = false;
    switch (member->resolved_kind) {
    case AST_MEMBER_VARIABLE::ResolvedKind::ModuleGlobal: {
        ret = module->getNamedGlobal(member->resolved_symbol);
        if (!ret)
            ret = ShowError("Unknown module global " + member->resolved_symbol);
        load_type = member->field_type;
        load_composite_name = member->resolved_composite_name;
        ret_type = load_type;
        load_variable = 1;
        is_expression = 1;
        return 0;
    }
    case AST_MEMBER_VARIABLE::ResolvedKind::EnumVariant: {
        StructType *st = compositeType(member->resolved_composite_name);
        if (!st) {
            ret = ShowError("Unknown enum type " + member->resolved_composite_name);
            return 0;
        }
        Value *val = UndefValue::get(st);
        val = Builder.CreateInsertValue(val, ConstantInt::get(i32Ty(), member->field_index, true),
                                        {0}, "enum_val");
        ret = val;
        ret_type = ShortType::Composite;
        load_variable = 0;
        is_expression = 1;
        return 0;
    }
    case AST_MEMBER_VARIABLE::ResolvedKind::OptionNone: {
        StructType *st = compositeType(member->resolved_composite_name);
        if (!st) {
            ret = ShowError("Unknown option type " + member->resolved_composite_name);
            return 0;
        }
        ret = ConstantAggregateZero::get(st);
        ret_type = ShortType::Composite;
        load_variable = 0;
        is_expression = 1;
        return 0;
    }
    case AST_MEMBER_VARIABLE::ResolvedKind::FieldProject: {
        Value *base_ptr = symbol_table_obj.return_locals(member->resolved_base_symbol);
        if (!base_ptr)
            base_ptr = module->getNamedGlobal(member->resolved_base_symbol);
        StructType *st = compositeType(member->resolved_composite_name);
        const auto comp_it = composite_types.find(member->resolved_composite_name);
        if (!base_ptr || !st || comp_it == composite_types.end()) {
            ret = ShowError("Unknown composite variable " + member->resolved_base_symbol);
            return 0;
        }
        Value *base_val = typedLoad(base_ptr, st, "comp_load");
        const auto &comp = comp_it->second;
        switch (comp.kind) {
        case CompositeTypeKind::Record:
            ret = Builder.CreateExtractValue(base_val, {static_cast<unsigned>(member->field_index)},
                                             "rec_field");
            ret_type = member->field_type;
            break;
        case CompositeTypeKind::Enum: {
            Value *tag = Builder.CreateExtractValue(base_val, {0}, "enum_tag");
            Value *bad = Builder.CreateICmpUGE(
                tag, ConstantInt::get(i32Ty(), comp.variants.size(), false), "enum_tag_bad");
            emitRuntimeFailureIf(bad, diag::RuntimeCompositeTag,
                                 "enum tag is outside declared variant range");
            ret = tag;
            ret_type = ShortType::Int;
            break;
        }
        case CompositeTypeKind::Option: {
            Value *tag = Builder.CreateExtractValue(base_val, {0}, "opt_tag");
            if (member->field_index == 0) {
                ret = tag;
                ret_type = ShortType::Int;
            } else {
                Value *bad =
                    Builder.CreateICmpNE(tag, ConstantInt::get(i32Ty(), 1, true), "opt_not_some");
                emitRuntimeFailureIf(bad, diag::RuntimeCompositeTag,
                                     "option `.value` projection requires active `some` tag");
                ret = Builder.CreateExtractValue(base_val, {1}, "opt_value");
                ret_type = member->field_type;
            }
            break;
        }
        case CompositeTypeKind::Result: {
            Value *tag = Builder.CreateExtractValue(base_val, {0}, "res_tag");
            if (member->field_index == 0) {
                ret = tag;
                ret_type = ShortType::Int;
            } else if (member->field_index == 1) {
                Value *bad =
                    Builder.CreateICmpNE(tag, ConstantInt::get(i32Ty(), 0, true), "res_not_ok");
                emitRuntimeFailureIf(bad, diag::RuntimeCompositeTag,
                                     "result `.ok` projection requires active `ok` tag");
                ret = Builder.CreateExtractValue(base_val, {1}, "res_ok");
                ret_type = member->field_type;
            } else {
                Value *bad =
                    Builder.CreateICmpNE(tag, ConstantInt::get(i32Ty(), 1, true), "res_not_err");
                emitRuntimeFailureIf(bad, diag::RuntimeCompositeTag,
                                     "result `.error` projection requires active `error` tag");
                ret = Builder.CreateExtractValue(base_val, {2}, "res_err");
                ret_type = member->field_type;
            }
            break;
        }
        case CompositeTypeKind::Slice: {
            Value *len64 = Builder.CreateExtractValue(base_val, {1}, "slice_len64");
            ret = Builder.CreateTrunc(len64, i32Ty(), "slice_len32");
            ret_type = ShortType::Int;
            break;
        }
        }
        load_variable = 0;
        is_expression = 1;
        return 0;
    }
    case AST_MEMBER_VARIABLE::ResolvedKind::Unresolved:
        ret = ShowError("Unresolved member variable " + member->base_name + "." +
                        member->member_name);
        return 0;
    }
    return 0;
}

int IR_Generator::visit(AST_LITERAL *int_literal) {
    is_expression = 1;
    ret = ConstantInt::get(i32Ty(), int_literal->int_literal, true);
    ret_type = ShortType::Int;
    return 0;
}

int IR_Generator::visit(AST_STRING_LITERAL *string_literal) {
    str_ = string_literal->string_literal;
    ret = Builder.CreateGlobalStringPtr(stripQuotes(str_), "string_literal");
    ret_type = ShortType::String;
    load_variable = 0;
    is_expression = 1;
    return 0;
}

llvm::Type* IR_Generator::parseType(ShortType type) {
    switch (type) {
        case ShortType::Boolean: return i32Ty();
        case ShortType::Int: return i32Ty();
        case ShortType::Void: return voidTy();
        case ShortType::Float: return f64Ty();
        case ShortType::String: return i8PtrTy();
        case ShortType::Composite:
            return i32Ty();
    }
    return i32Ty();
}

int IR_Generator::visit(AST_MODEL_DECLARATION *n){
    const auto &d = n->data;
    model_ir_info[d.name] = d;
    std::string backend_preference = joinStrings(d.backend_preference, ",");
    const std::string in_shapes_str =
        d.input_shapes.size() > 1 ? joinStrings(d.input_shapes, ";") : d.input_shape;
    const std::string out_shapes_str =
        d.output_shapes.size() > 1 ? joinStrings(d.output_shapes, ";") : d.output_shape;
    const auto parsed_prec = shorthand::ai::parseElementType(d.precision);
    const std::string emitted_precision =
        d.source_tensor_values && shorthand::ai::isSupportedCpuElementType(parsed_prec)
            ? shorthand::ai::elementTypeToString(parsed_prec)
            : d.precision;
    emitShortHandMetadata("model", d.name,
                          "name=" + d.name + ";format=" + d.format +
                              ";path=" + stripQuotes(d.path) + ";task=" + stripQuotes(d.task) +
                              ";precision=" + d.precision + ";input_shape=" + in_shapes_str +
                              ";output_shape=" + out_shapes_str +
                              ";backend_preference=" + backend_preference +
                              ";compact=" + std::string(d.compact ? "true" : "false"));
    if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
    emitShortHandRuntimeCall("short_ai_register_model",
                             {d.name, d.format, stripQuotes(d.path), stripQuotes(d.task),
                              emitted_precision, in_shapes_str, out_shapes_str,
                              backend_preference});
    return 0;
}

llvm::Type *IR_Generator::tensorElemLLVMType(const std::string &dtype) {
    switch (shorthand::ai::parseElementType(dtype)) {
    case shorthand::ai::ElementType::Float64:
        return f64Ty();
    case shorthand::ai::ElementType::Float32:
        return Type::getFloatTy(ShortGlobalContext);
    case shorthand::ai::ElementType::Float16:
        return Type::getHalfTy(ShortGlobalContext);
    case shorthand::ai::ElementType::Int32:
        return i32Ty();
    case shorthand::ai::ElementType::Int64:
        return i64Ty();
    case shorthand::ai::ElementType::Int8:
    case shorthand::ai::ElementType::UInt8:
    case shorthand::ai::ElementType::Bool:
        return Type::getInt8Ty(ShortGlobalContext);
    default:
        return Type::getFloatTy(ShortGlobalContext);
    }
}

std::size_t IR_Generator::tensorElemByteWidth(const std::string &dtype) {
    switch (shorthand::ai::parseElementType(dtype)) {
    case shorthand::ai::ElementType::Float64:
        return 8;
    case shorthand::ai::ElementType::Float32:
        return 4;
    case shorthand::ai::ElementType::Float16:
        return 2;
    case shorthand::ai::ElementType::Int32:
        return 4;
    case shorthand::ai::ElementType::Int64:
        return 8;
    case shorthand::ai::ElementType::Int8:
    case shorthand::ai::ElementType::UInt8:
    case shorthand::ai::ElementType::Bool:
        return 1;
    default:
        return 0;
    }
}

Function *IR_Generator::ensureTrackStringAlloc() {
    if (Function *existing = module->getFunction("__sh_track_str"))
        return existing;
    GlobalVariable *head = module->getNamedGlobal("__sh_str_head");
    if (!head) {
        head = new GlobalVariable(*module, i8PtrTy(), false, GlobalValue::InternalLinkage,
                                  ConstantPointerNull::get(i8PtrTy()), "__sh_str_head");
    }
    StructType *node_ty =
        StructType::create(ShortGlobalContext, {i8PtrTy(), i8PtrTy()}, "__sh_str_node");
    Function *fn = Function::Create(FunctionType::get(voidTy(), {i8PtrTy()}, false),
                                    GlobalValue::InternalLinkage, "__sh_track_str", module);
    IRBuilder<> b(BasicBlock::Create(ShortGlobalContext, "entry", fn));
    FunctionCallee malloc_fn =
        module->getOrInsertFunction("malloc", FunctionType::get(i8PtrTy(), {i64Ty()}, false));
    Value *node = b.CreateCall(malloc_fn, {ConstantInt::get(i64Ty(), 16)});
    Value *is_null = b.CreateICmpEQ(node, ConstantPointerNull::get(i8PtrTy()));
    BasicBlock *ok_bb = BasicBlock::Create(ShortGlobalContext, "ok", fn);
    BasicBlock *done_bb = BasicBlock::Create(ShortGlobalContext, "done", fn);
    b.CreateCondBr(is_null, done_bb, ok_bb);
    b.SetInsertPoint(ok_bb);
    Value *ptr_slot = b.CreateStructGEP(node_ty, node, 0);
    Value *next_slot = b.CreateStructGEP(node_ty, node, 1);
    b.CreateStore(fn->getArg(0), ptr_slot);
    b.CreateStore(b.CreateLoad(i8PtrTy(), head), next_slot);
    b.CreateStore(node, head);
    b.CreateBr(done_bb);
    b.SetInsertPoint(done_bb);
    b.CreateRetVoid();
    return fn;
}

Function *IR_Generator::ensureCleanupAll() {
    if (Function *existing = module->getFunction("__sh_cleanup_all"))
        return existing;
    Function *fn = Function::Create(FunctionType::get(voidTy(), {}, false),
                                    GlobalValue::InternalLinkage, "__sh_cleanup_all", module);
    IRBuilder<> b(BasicBlock::Create(ShortGlobalContext, "entry", fn));
    FunctionCallee free_fn =
        module->getOrInsertFunction("free", FunctionType::get(voidTy(), {i8PtrTy()}, false));

    for (const auto &kv : tensor_ir_info) {
        if (!kv.second.data_ptr_global)
            continue;
        Value *ptr = b.CreateLoad(i8PtrTy(), kv.second.data_ptr_global);
        b.CreateCall(free_fn, {ptr});
        b.CreateStore(ConstantPointerNull::get(i8PtrTy()), kv.second.data_ptr_global);
    }

    if (GlobalVariable *head = module->getNamedGlobal("__sh_str_head")) {
        StructType *node_ty = StructType::getTypeByName(ShortGlobalContext, "__sh_str_node");
        if (!node_ty)
            node_ty =
                StructType::create(ShortGlobalContext, {i8PtrTy(), i8PtrTy()}, "__sh_str_node");
        Value *cur_slot = b.CreateAlloca(i8PtrTy());
        b.CreateStore(b.CreateLoad(i8PtrTy(), head), cur_slot);
        b.CreateStore(ConstantPointerNull::get(i8PtrTy()), head);
        BasicBlock *cond_bb = BasicBlock::Create(ShortGlobalContext, "str_cond", fn);
        BasicBlock *body_bb = BasicBlock::Create(ShortGlobalContext, "str_body", fn);
        BasicBlock *exit_bb = BasicBlock::Create(ShortGlobalContext, "str_exit", fn);
        b.CreateBr(cond_bb);
        b.SetInsertPoint(cond_bb);
        Value *cur = b.CreateLoad(i8PtrTy(), cur_slot);
        b.CreateCondBr(b.CreateICmpNE(cur, ConstantPointerNull::get(i8PtrTy())), body_bb, exit_bb);
        b.SetInsertPoint(body_bb);
        Value *str_ptr = b.CreateLoad(i8PtrTy(), b.CreateStructGEP(node_ty, cur, 0));
        Value *next_ptr = b.CreateLoad(i8PtrTy(), b.CreateStructGEP(node_ty, cur, 1));
        b.CreateCall(free_fn, {str_ptr});
        b.CreateCall(free_fn, {cur});
        b.CreateStore(next_ptr, cur_slot);
        b.CreateBr(cond_bb);
        b.SetInsertPoint(exit_bb);
    }

    b.CreateRetVoid();
    return fn;
}

Function *IR_Generator::ensureUtf8ValidateHelper() {
    if (Function *existing = module->getFunction("__sh_validate_utf8"))
        return existing;
    Function *fn = Function::Create(FunctionType::get(i1Ty(), {i8PtrTy(), i64Ty()}, false),
                                    GlobalValue::InternalLinkage, "__sh_validate_utf8", module);
    BasicBlock *entry_bb = BasicBlock::Create(ShortGlobalContext, "entry", fn);
    BasicBlock *loop = BasicBlock::Create(ShortGlobalContext, "loop", fn);
    BasicBlock *check = BasicBlock::Create(ShortGlobalContext, "check", fn);
    BasicBlock *c2 = BasicBlock::Create(ShortGlobalContext, "c2", fn);
    BasicBlock *c3 = BasicBlock::Create(ShortGlobalContext, "c3", fn);
    BasicBlock *c4 = BasicBlock::Create(ShortGlobalContext, "c4", fn);
    BasicBlock *fail = BasicBlock::Create(ShortGlobalContext, "fail", fn);
    BasicBlock *ok = BasicBlock::Create(ShortGlobalContext, "ok", fn);

    IRBuilder<> b(entry_bb);
    Value *ptr = fn->getArg(0);
    Value *len = fn->getArg(1);
    Value *idx_slot = b.CreateAlloca(i64Ty());
    b.CreateStore(ConstantInt::get(i64Ty(), 0), idx_slot);
    b.CreateBr(loop);

    b.SetInsertPoint(loop);
    Value *i = b.CreateLoad(i64Ty(), idx_slot);
    b.CreateCondBr(b.CreateICmpULT(i, len), check, ok);

    b.SetInsertPoint(check);
    Type *i8ty = Type::getInt8Ty(ShortGlobalContext);
    Value *b0 = b.CreateZExt(b.CreateLoad(i8ty, b.CreateInBoundsGEP(i8ty, ptr, i)), i32Ty());
    BasicBlock *ascii_bb = BasicBlock::Create(ShortGlobalContext, "ascii", fn);
    BasicBlock *non_ascii = BasicBlock::Create(ShortGlobalContext, "non_ascii", fn);
    b.CreateCondBr(b.CreateICmpULT(b0, ConstantInt::get(i32Ty(), 0x80)), ascii_bb, non_ascii);

    b.SetInsertPoint(ascii_bb);
    b.CreateStore(b.CreateAdd(i, ConstantInt::get(i64Ty(), 1)), idx_slot);
    b.CreateBr(loop);

    b.SetInsertPoint(non_ascii);
    Value *is2 = b.CreateAnd(b.CreateICmpUGE(b0, ConstantInt::get(i32Ty(), 0xC2)),
                             b.CreateICmpULE(b0, ConstantInt::get(i32Ty(), 0xDF)));
    BasicBlock *not2 = BasicBlock::Create(ShortGlobalContext, "not2", fn);
    b.CreateCondBr(is2, c2, not2);

    b.SetInsertPoint(c2);
    Value *rem2 = b.CreateICmpULT(b.CreateAdd(i, ConstantInt::get(i64Ty(), 1)), len);
    BasicBlock *c2_load = BasicBlock::Create(ShortGlobalContext, "c2_load", fn);
    b.CreateCondBr(rem2, c2_load, fail);
    b.SetInsertPoint(c2_load);
    Value *b1_2 = b.CreateZExt(
        b.CreateLoad(i8ty,
                     b.CreateInBoundsGEP(i8ty, ptr, b.CreateAdd(i, ConstantInt::get(i64Ty(), 1)))),
        i32Ty());
    Value *ok2 = b.CreateICmpEQ(b.CreateAnd(b1_2, ConstantInt::get(i32Ty(), 0xC0)),
                                ConstantInt::get(i32Ty(), 0x80));
    BasicBlock *c2_adv = BasicBlock::Create(ShortGlobalContext, "c2_adv", fn);
    b.CreateCondBr(ok2, c2_adv, fail);
    b.SetInsertPoint(c2_adv);
    b.CreateStore(b.CreateAdd(i, ConstantInt::get(i64Ty(), 2)), idx_slot);
    b.CreateBr(loop);

    b.SetInsertPoint(not2);
    Value *is3 = b.CreateAnd(b.CreateICmpUGE(b0, ConstantInt::get(i32Ty(), 0xE0)),
                             b.CreateICmpULE(b0, ConstantInt::get(i32Ty(), 0xEF)));
    BasicBlock *not3 = BasicBlock::Create(ShortGlobalContext, "not3", fn);
    b.CreateCondBr(is3, c3, not3);

    b.SetInsertPoint(c3);
    Value *rem3 = b.CreateICmpULT(b.CreateAdd(i, ConstantInt::get(i64Ty(), 2)), len);
    BasicBlock *c3_load = BasicBlock::Create(ShortGlobalContext, "c3_load", fn);
    b.CreateCondBr(rem3, c3_load, fail);
    b.SetInsertPoint(c3_load);
    Value *b1_3 = b.CreateZExt(
        b.CreateLoad(i8ty,
                     b.CreateInBoundsGEP(i8ty, ptr, b.CreateAdd(i, ConstantInt::get(i64Ty(), 1)))),
        i32Ty());
    Value *b2_3 = b.CreateZExt(
        b.CreateLoad(i8ty,
                     b.CreateInBoundsGEP(i8ty, ptr, b.CreateAdd(i, ConstantInt::get(i64Ty(), 2)))),
        i32Ty());
    Value *ok3 = b.CreateAnd(b.CreateICmpEQ(b.CreateAnd(b1_3, ConstantInt::get(i32Ty(), 0xC0)),
                                            ConstantInt::get(i32Ty(), 0x80)),
                             b.CreateICmpEQ(b.CreateAnd(b2_3, ConstantInt::get(i32Ty(), 0xC0)),
                                            ConstantInt::get(i32Ty(), 0x80)));
    Value *bad_overlong3 = b.CreateAnd(b.CreateICmpEQ(b0, ConstantInt::get(i32Ty(), 0xE0)),
                                       b.CreateICmpULT(b1_3, ConstantInt::get(i32Ty(), 0xA0)));
    Value *bad_surr = b.CreateAnd(b.CreateICmpEQ(b0, ConstantInt::get(i32Ty(), 0xED)),
                                  b.CreateICmpUGE(b1_3, ConstantInt::get(i32Ty(), 0xA0)));
    ok3 = b.CreateAnd(ok3, b.CreateNot(b.CreateOr(bad_overlong3, bad_surr)));
    BasicBlock *c3_adv = BasicBlock::Create(ShortGlobalContext, "c3_adv", fn);
    b.CreateCondBr(ok3, c3_adv, fail);
    b.SetInsertPoint(c3_adv);
    b.CreateStore(b.CreateAdd(i, ConstantInt::get(i64Ty(), 3)), idx_slot);
    b.CreateBr(loop);

    b.SetInsertPoint(not3);
    Value *is4 = b.CreateAnd(b.CreateICmpUGE(b0, ConstantInt::get(i32Ty(), 0xF0)),
                             b.CreateICmpULE(b0, ConstantInt::get(i32Ty(), 0xF4)));
    b.CreateCondBr(is4, c4, fail);

    b.SetInsertPoint(c4);
    Value *rem4 = b.CreateICmpULT(b.CreateAdd(i, ConstantInt::get(i64Ty(), 3)), len);
    BasicBlock *c4_load = BasicBlock::Create(ShortGlobalContext, "c4_load", fn);
    b.CreateCondBr(rem4, c4_load, fail);
    b.SetInsertPoint(c4_load);
    Value *b1_4 = b.CreateZExt(
        b.CreateLoad(i8ty,
                     b.CreateInBoundsGEP(i8ty, ptr, b.CreateAdd(i, ConstantInt::get(i64Ty(), 1)))),
        i32Ty());
    Value *b2_4 = b.CreateZExt(
        b.CreateLoad(i8ty,
                     b.CreateInBoundsGEP(i8ty, ptr, b.CreateAdd(i, ConstantInt::get(i64Ty(), 2)))),
        i32Ty());
    Value *b3_4 = b.CreateZExt(
        b.CreateLoad(i8ty,
                     b.CreateInBoundsGEP(i8ty, ptr, b.CreateAdd(i, ConstantInt::get(i64Ty(), 3)))),
        i32Ty());
    Value *ok4 =
        b.CreateAnd(b.CreateICmpEQ(b.CreateAnd(b1_4, ConstantInt::get(i32Ty(), 0xC0)),
                                   ConstantInt::get(i32Ty(), 0x80)),
                    b.CreateAnd(b.CreateICmpEQ(b.CreateAnd(b2_4, ConstantInt::get(i32Ty(), 0xC0)),
                                               ConstantInt::get(i32Ty(), 0x80)),
                                b.CreateICmpEQ(b.CreateAnd(b3_4, ConstantInt::get(i32Ty(), 0xC0)),
                                               ConstantInt::get(i32Ty(), 0x80))));
    Value *bad_overlong4 = b.CreateAnd(b.CreateICmpEQ(b0, ConstantInt::get(i32Ty(), 0xF0)),
                                       b.CreateICmpULT(b1_4, ConstantInt::get(i32Ty(), 0x90)));
    Value *bad_max4 = b.CreateAnd(b.CreateICmpEQ(b0, ConstantInt::get(i32Ty(), 0xF4)),
                                  b.CreateICmpUGE(b1_4, ConstantInt::get(i32Ty(), 0x90)));
    ok4 = b.CreateAnd(ok4, b.CreateNot(b.CreateOr(bad_overlong4, bad_max4)));
    BasicBlock *c4_adv = BasicBlock::Create(ShortGlobalContext, "c4_adv", fn);
    b.CreateCondBr(ok4, c4_adv, fail);
    b.SetInsertPoint(c4_adv);
    b.CreateStore(b.CreateAdd(i, ConstantInt::get(i64Ty(), 4)), idx_slot);
    b.CreateBr(loop);

    b.SetInsertPoint(fail);
    b.CreateRet(ConstantInt::getFalse(ShortGlobalContext));

    b.SetInsertPoint(ok);
    b.CreateRet(ConstantInt::getTrue(ShortGlobalContext));
    return fn;
}

Value *IR_Generator::emitTensorDataPointer(const std::string &name) {
    auto info_it = tensor_ir_info.find(name);
    if (info_it != tensor_ir_info.end() && info_it->second.data_ptr_global) {
        return typedLoad(info_it->second.data_ptr_global, i8PtrTy(), "tensor_heap_ptr");
    }
    auto *tensor = module->getNamedGlobal("__sh.tensor." + name);
    if (!tensor)
        return nullptr;
    if (heap_tensors.count(name) != 0) {
        return typedLoad(tensor, i8PtrTy(), "tensor_heap_ptr");
    }
    return tensor;
}

int IR_Generator::visit(AST_TENSOR_DECLARATION *n){
    const auto &d = n->data;
    const auto dt = shorthand::ai::parseElementType(d.element_type);
    const std::size_t elem_bytes = tensorElemByteWidth(d.element_type);
    if (elem_bytes > 0 && (!d.dynamic || !d.dynamic_dims.empty())) {
        TensorIRInfo &info = tensor_ir_info[d.name];
        info.element_type = d.element_type;
        info.rank = !d.dynamic_dims.empty() ? static_cast<int>(d.dynamic_dims.size()) : d.rank;
        info.dynamic = d.dynamic;
        tensor_element_types[d.name] = dt;
        if (!d.dynamic) {
            info.static_dims = shorthand::ai::parseShapeCsv(d.shape_csv);
            info.static_total = d.total_elements;
            tensor_element_counts[d.name] = d.total_elements;
        }
        if (!info.data_ptr_global) {
            info.data_ptr_global = new GlobalVariable(
                *module, i8PtrTy(), false, GlobalValue::InternalLinkage,
                ConstantPointerNull::get(i8PtrTy()), "__sh.tensor.data." + d.name);
        }
        ArrayType *dims_arr_ty =
            ArrayType::get(i64Ty(), static_cast<uint64_t>(std::max(info.rank, 1)));
        if (!info.dims_global) {
            info.dims_global = new GlobalVariable(
                *module, dims_arr_ty, false, GlobalValue::InternalLinkage,
                ConstantAggregateZero::get(dims_arr_ty), "__sh.tensor.dims." + d.name);
        }
        if (!info.total_elems_global) {
            info.total_elems_global =
                new GlobalVariable(*module, i64Ty(), false, GlobalValue::InternalLinkage,
                                   ConstantInt::get(i64Ty(), 0), "__sh.tensor.total." + d.name);
        }
        if (!info.ready_global) {
            info.ready_global = new GlobalVariable(
                *module, i1Ty(), false, GlobalValue::InternalLinkage,
                ConstantInt::getFalse(ShortGlobalContext), "__sh.tensor.ready." + d.name);
        }

        // Free previous heap buffer if re-declared in control flow
        FunctionCallee free_fn =
            module->getOrInsertFunction("free", FunctionType::get(voidTy(), {i8PtrTy()}, false));
        Value *old_ptr = typedLoad(info.data_ptr_global, i8PtrTy(), "old_tdata");
        Builder.CreateCall(free_fn, {old_ptr});
        Builder.CreateStore(ConstantPointerNull::get(i8PtrTy()), info.data_ptr_global);

        Value *total_elems = ConstantInt::get(i64Ty(), 1);
        constexpr std::int64_t kMaxTensorBytes = 1LL << 30;
        const std::int64_t max_elems = kMaxTensorBytes / static_cast<std::int64_t>(elem_bytes);

        if (!d.dynamic_dims.empty()) {
            for (std::size_t i = 0; i < d.dynamic_dims.size(); ++i) {
                d.dynamic_dims[i]->accept(*this);
                Value *dim32 = get_expression();
                emitRuntimeFailureIf(
                    Builder.CreateICmpSLE(dim32, ConstantInt::get(i32Ty(), 0, true)),
                    diag::SemanticStorageOverflow, "dynamic tensor dimension must be positive");
                Value *dim64 = Builder.CreateSExt(dim32, i64Ty(), "tdim64");
                Value *dim_slot = Builder.CreateInBoundsGEP(
                    dims_arr_ty, info.dims_global,
                    {ConstantInt::get(i32Ty(), 0),
                     ConstantInt::get(i32Ty(), static_cast<uint32_t>(i))});
                Builder.CreateStore(dim64, dim_slot);
                Value *limit_div = Builder.CreateSDiv(ConstantInt::get(i64Ty(), max_elems), dim64);
                emitRuntimeFailureIf(Builder.CreateICmpSGT(total_elems, limit_div),
                                     diag::SemanticStorageOverflow,
                                     "tensor shape multiplication overflow");
                total_elems = Builder.CreateMul(total_elems, dim64);
            }
        } else {
            for (std::size_t i = 0; i < info.static_dims.size(); ++i) {
                Value *dim_slot = Builder.CreateInBoundsGEP(
                    dims_arr_ty, info.dims_global,
                    {ConstantInt::get(i32Ty(), 0),
                     ConstantInt::get(i32Ty(), static_cast<uint32_t>(i))});
                Builder.CreateStore(ConstantInt::get(i64Ty(), info.static_dims[i]), dim_slot);
            }
            total_elems = ConstantInt::get(i64Ty(), d.total_elements);
        }

        Builder.CreateStore(total_elems, info.total_elems_global);
        FunctionCallee calloc_fn = module->getOrInsertFunction(
            "calloc", FunctionType::get(i8PtrTy(), {i64Ty(), i64Ty()}, false));
        Value *buf = Builder.CreateCall(
            calloc_fn, {total_elems, ConstantInt::get(i64Ty(), elem_bytes)}, "tbuf");
        emitRuntimeFailureIf(Builder.CreateICmpEQ(buf, ConstantPointerNull::get(i8PtrTy())),
                             diag::RuntimeInvalidState, "tensor heap allocation failed");
        Builder.CreateStore(buf, info.data_ptr_global);

        if (!d.values.empty()) {
            Type *elem_ty = tensorElemLLVMType(d.element_type);
            std::vector<Constant *> vals;
            vals.reserve(d.values.size());
            for (double v : d.values) {
                if (dt == shorthand::ai::ElementType::Float32)
                    vals.push_back(ConstantFP::get(elem_ty, static_cast<float>(v)));
                else if (dt == shorthand::ai::ElementType::Float64)
                    vals.push_back(ConstantFP::get(elem_ty, v));
                else if (dt == shorthand::ai::ElementType::Float16)
                    vals.push_back(ConstantFP::get(elem_ty, v));
                else if (dt == shorthand::ai::ElementType::Int32)
                    vals.push_back(ConstantInt::get(elem_ty, static_cast<std::int32_t>(v), true));
                else if (dt == shorthand::ai::ElementType::Int64)
                    vals.push_back(ConstantInt::get(elem_ty, static_cast<std::int64_t>(v), true));
                else if (dt == shorthand::ai::ElementType::Int8)
                    vals.push_back(ConstantInt::get(elem_ty, static_cast<std::int8_t>(v), true));
                else if (dt == shorthand::ai::ElementType::UInt8)
                    vals.push_back(ConstantInt::get(elem_ty, static_cast<std::uint8_t>(v), false));
                else if (dt == shorthand::ai::ElementType::Bool)
                    vals.push_back(ConstantInt::get(elem_ty, v != 0.0 ? 1 : 0, false));
            }
            ArrayType *init_arr_ty = ArrayType::get(elem_ty, vals.size());
            GlobalVariable *init_gv = new GlobalVariable(
                *module, init_arr_ty, true, GlobalValue::PrivateLinkage,
                ConstantArray::get(init_arr_ty, vals), "__sh.tensor.init." + d.name);
            Builder.CreateMemCpy(buf, MaybeAlign(elem_bytes), init_gv, MaybeAlign(elem_bytes),
                                 static_cast<uint64_t>(vals.size()) * elem_bytes);
        }
        Builder.CreateStore(ConstantInt::getTrue(ShortGlobalContext), info.ready_global);
    }
    emitShortHandMetadata("tensor", d.name,
        "name=" + d.name + ";element_type=" + d.element_type +
        ";shape=" + d.shape_csv + ";rank=" + std::to_string(d.rank) +
        ";total_elements=" + std::to_string(d.total_elements));
    if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
    emitShortHandRuntimeCall("short_ai_register_tensor", {
        d.name, d.element_type, d.shape_csv,
        std::to_string(d.rank), std::to_string(d.total_elements)});
    return 0;
}

int IR_Generator::visit(AST_GREENAI_CONTRACT *n){
    const auto &d = n->data;
    std::string boundary = joinStrings(d.boundary, ",");
    emitShortHandMetadata("greenai_contract", d.name,
        "name=" + d.name + ";functional_unit=" + stripQuotes(d.functional_unit) +
        ";success_criteria=" + stripQuotes(d.success_criteria) +
        ";boundary=" + boundary +
        ";measurement_quality=" + d.measurement_quality +
        ";data_quality=" + d.data_quality +
        ";carbon_factor=" + std::to_string(d.carbon_factor) +
        ";claims_mode=" + d.claims_mode);
    if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
    emitShortHandRuntimeCall("short_greenai_register_contract", {
        d.name, stripQuotes(d.functional_unit), stripQuotes(d.success_criteria), boundary,
        d.measurement_quality, d.data_quality, std::to_string(d.carbon_factor), d.claims_mode});
    return 0;
}

int IR_Generator::visit(AST_GREENAI_MEASUREMENT *n){
    const auto &d = n->data;
    emitShortHandMetadata("greenai_measurement", d.workload,
        "workload=" + d.workload + ";backend=" + d.backend +
        ";inferences=" + std::to_string(d.inferences) +
        ";watts=" + std::to_string(d.watts) +
        ";seconds=" + std::to_string(d.seconds));
    if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});
    emitShortHandRuntimeCall("short_greenai_record_measurement", {
        d.workload, d.backend, std::to_string(d.inferences),
        std::to_string(d.watts), std::to_string(d.seconds)});
    return 0;
}

int IR_Generator::visit(AST_C3ECO_DECLARATION *n){
    const auto &d = n->data;
    std::string payload = "kind=" + std::string(c3EcoDeclarationKindName(d.kind)) + ";name=" + d.name;
    for (const auto &field : d.fields) {
        std::vector<std::string> values;
        for (const auto &value : field.values)
            values.push_back(std::string(c3EcoValueKindName(value.kind)) + ":" + value.text);
        payload += ";" + field.name + "=" + joinStrings(values, "|");
    }
    emitShortHandMetadata("c3eco_declaration", d.name, payload);
    return 0;
}

int IR_Generator::visit(AST_INFER_STATEMENT *n){
    const std::vector<std::string> in_names =
        !n->input_names.empty() ? n->input_names : std::vector<std::string>{n->input_name};
    const std::vector<std::string> out_names =
        !n->output_names.empty() ? n->output_names : std::vector<std::string>{n->output_name};
    emitShortHandMetadata("infer", n->model_name,
                          "model=" + n->model_name + ";input=" + joinStrings(in_names, ",") +
                              ";output=" + joinStrings(out_names, ",") +
                              ";compiled_runtime_hook=true");
    if (Function *flush_fn = ensureFlushStdout()) Builder.CreateCall(flush_fn, {});

    bool typed = in_names.size() > 1 || out_names.size() > 1;
    for (const auto *d : n->input_declarations)
        if (d && (d->initialized || d->accessed))
            typed = true;
    for (const auto *d : n->output_declarations)
        if (d && (d->initialized || d->accessed))
            typed = true;
    if (!typed && ((n->input_declaration &&
                    (n->input_declaration->initialized || n->input_declaration->accessed)) ||
                   (n->output_declaration &&
                    (n->output_declaration->initialized || n->output_declaration->accessed)))) {
        typed = true;
    }

    if (typed) {
        for (const auto &nm : in_names) {
            auto it = tensor_ir_info.find(nm);
            if (it == tensor_ir_info.end()) {
                ShowError("Unknown input tensor " + nm);
                return 0;
            }
            emitRuntimeFailureIf(Builder.CreateNot(typedLoad(it->second.ready_global, i1Ty())),
                                 diag::RuntimeInvalidState, "tensor declaration has not executed");
        }
        for (const auto &nm : out_names) {
            auto it = tensor_ir_info.find(nm);
            if (it == tensor_ir_info.end()) {
                ShowError("Unknown output tensor " + nm);
                return 0;
            }
            emitRuntimeFailureIf(Builder.CreateNot(typedLoad(it->second.ready_global, i1Ty())),
                                 diag::RuntimeInvalidState, "tensor declaration has not executed");
        }

        auto isCpuBoundedStatic = [&](const std::string &nm) {
            const auto &info = tensor_ir_info.at(nm);
            const auto et = shorthand::ai::parseElementType(info.element_type);
            return !info.dynamic && shorthand::ai::isSupportedCpuElementType(et) &&
                   info.static_total > 0 && info.static_total <= 16777216;
        };
        bool all_cpu_static = true;
        for (const auto &nm : in_names)
            if (!isCpuBoundedStatic(nm))
                all_cpu_static = false;
        for (const auto &nm : out_names)
            if (!isCpuBoundedStatic(nm))
                all_cpu_static = false;

        const bool is_single_f32 =
            all_cpu_static && in_names.size() == 1 && out_names.size() == 1 &&
            shorthand::ai::parseElementType(tensor_ir_info.at(in_names[0]).element_type) ==
                shorthand::ai::ElementType::Float32 &&
            shorthand::ai::parseElementType(tensor_ir_info.at(out_names[0]).element_type) ==
                shorthand::ai::ElementType::Float32;

        if (is_single_f32) {
            const auto &in_info = tensor_ir_info.at(in_names[0]);
            const auto &out_info = tensor_ir_info.at(out_names[0]);
            Value *input_ptr = emitTensorDataPointer(in_names[0]);
            Value *output_ptr = emitTensorDataPointer(out_names[0]);
            const auto input_elems = static_cast<std::uint64_t>(in_info.static_total);
            const auto output_elems = static_cast<std::uint64_t>(out_info.static_total);
            auto *count = createEntryBlockAlloca(Builder.GetInsertBlock()->getParent(), i32Ty(),
                                                 "tensor_output_count");
            Builder.CreateStore(ConstantInt::get(i32Ty(), 0), count);
            auto callee = module->getOrInsertFunction(
                "short_ai_infer_f32", FunctionType::get(i32Ty(),
                                                        {i8PtrTy(), i8PtrTy(), i8PtrTy(), i32Ty(),
                                                         i8PtrTy(), i8PtrTy(), i32Ty(), i8PtrTy()},
                                                        false));
            auto result =
                Builder.CreateCall(callee, {Builder.CreateGlobalStringPtr(n->model_name),
                                            Builder.CreateGlobalStringPtr(in_names[0]), input_ptr,
                                            ConstantInt::get(i32Ty(), input_elems),
                                            Builder.CreateGlobalStringPtr(out_names[0]), output_ptr,
                                            ConstantInt::get(i32Ty(), output_elems), count});
            emitRuntimeFailureIf(Builder.CreateICmpNE(result, ConstantInt::get(i32Ty(), 0)),
                                 diag::RuntimeInferenceFailure, "typed inference failed");
            emitRuntimeFailureIf(Builder.CreateICmpNE(typedLoad(count, i32Ty()),
                                                      ConstantInt::get(i32Ty(), output_elems)),
                                 diag::RuntimeInferenceFailure,
                                 "typed inference returned unexpected tensor size");
        } else if (all_cpu_static) {
            Function *fn = Builder.GetInsertBlock()->getParent();
            std::vector<Value *> in_ptrs, out_ptrs;
            std::vector<std::uint64_t> in_elems, out_elems;
            for (const auto &name : in_names) {
                in_ptrs.push_back(emitTensorDataPointer(name));
                in_elems.push_back(
                    static_cast<std::uint64_t>(tensor_ir_info.at(name).static_total));
            }
            for (const auto &name : out_names) {
                out_ptrs.push_back(emitTensorDataPointer(name));
                out_elems.push_back(
                    static_cast<std::uint64_t>(tensor_ir_info.at(name).static_total));
            }

            const std::size_t nin = in_names.size();
            const std::size_t nout = out_names.size();
            auto *in_names_arr_ty = ArrayType::get(i8PtrTy(), nin);
            auto *in_bufs_arr_ty = ArrayType::get(i8PtrTy(), nin);
            auto *in_counts_arr_ty = ArrayType::get(i32Ty(), nin);
            auto *out_names_arr_ty = ArrayType::get(i8PtrTy(), nout);
            auto *out_bufs_arr_ty = ArrayType::get(i8PtrTy(), nout);
            auto *out_caps_arr_ty = ArrayType::get(i32Ty(), nout);
            auto *out_counts_arr_ty = ArrayType::get(i32Ty(), nout);

            auto *in_names_alloca = createEntryBlockAlloca(fn, in_names_arr_ty, "infer_in_names");
            auto *in_bufs_alloca = createEntryBlockAlloca(fn, in_bufs_arr_ty, "infer_in_bufs");
            auto *in_counts_alloca =
                createEntryBlockAlloca(fn, in_counts_arr_ty, "infer_in_counts");
            auto *out_names_alloca =
                createEntryBlockAlloca(fn, out_names_arr_ty, "infer_out_names");
            auto *out_bufs_alloca = createEntryBlockAlloca(fn, out_bufs_arr_ty, "infer_out_bufs");
            auto *out_caps_alloca = createEntryBlockAlloca(fn, out_caps_arr_ty, "infer_out_caps");
            auto *out_counts_alloca =
                createEntryBlockAlloca(fn, out_counts_arr_ty, "infer_out_counts");

            Value *zero32 = ConstantInt::get(i32Ty(), 0);
            for (std::size_t i = 0; i < nin; ++i) {
                Value *idx = ConstantInt::get(i32Ty(), i);
                Builder.CreateStore(
                    Builder.CreateGlobalStringPtr(in_names[i]),
                    Builder.CreateInBoundsGEP(in_names_arr_ty, in_names_alloca, {zero32, idx}));
                Builder.CreateStore(
                    Builder.CreateBitCast(in_ptrs[i], i8PtrTy()),
                    Builder.CreateInBoundsGEP(in_bufs_arr_ty, in_bufs_alloca, {zero32, idx}));
                Builder.CreateStore(
                    ConstantInt::get(i32Ty(), in_elems[i]),
                    Builder.CreateInBoundsGEP(in_counts_arr_ty, in_counts_alloca, {zero32, idx}));
            }
            for (std::size_t i = 0; i < nout; ++i) {
                Value *idx = ConstantInt::get(i32Ty(), i);
                Builder.CreateStore(
                    Builder.CreateGlobalStringPtr(out_names[i]),
                    Builder.CreateInBoundsGEP(out_names_arr_ty, out_names_alloca, {zero32, idx}));
                Builder.CreateStore(
                    Builder.CreateBitCast(out_ptrs[i], i8PtrTy()),
                    Builder.CreateInBoundsGEP(out_bufs_arr_ty, out_bufs_alloca, {zero32, idx}));
                Builder.CreateStore(
                    ConstantInt::get(i32Ty(), out_elems[i]),
                    Builder.CreateInBoundsGEP(out_caps_arr_ty, out_caps_alloca, {zero32, idx}));
                Builder.CreateStore(
                    zero32,
                    Builder.CreateInBoundsGEP(out_counts_arr_ty, out_counts_alloca, {zero32, idx}));
            }

            auto callee = module->getOrInsertFunction(
                "shorthand_ai_infer_typed",
                FunctionType::get(i32Ty(),
                                  {i8PtrTy(), i32Ty(), i8PtrTy(), i8PtrTy(), i8PtrTy(), i32Ty(),
                                   i8PtrTy(), i8PtrTy(), i8PtrTy(), i8PtrTy()},
                                  false));
            auto result =
                Builder.CreateCall(callee, {Builder.CreateGlobalStringPtr(n->model_name),
                                            ConstantInt::get(i32Ty(), nin),
                                            Builder.CreateBitCast(in_names_alloca, i8PtrTy()),
                                            Builder.CreateBitCast(in_bufs_alloca, i8PtrTy()),
                                            Builder.CreateBitCast(in_counts_alloca, i8PtrTy()),
                                            ConstantInt::get(i32Ty(), nout),
                                            Builder.CreateBitCast(out_names_alloca, i8PtrTy()),
                                            Builder.CreateBitCast(out_bufs_alloca, i8PtrTy()),
                                            Builder.CreateBitCast(out_caps_alloca, i8PtrTy()),
                                            Builder.CreateBitCast(out_counts_alloca, i8PtrTy())});
            emitRuntimeFailureIf(Builder.CreateICmpNE(result, zero32),
                                 diag::RuntimeInferenceFailure, "typed inference failed");
            for (std::size_t i = 0; i < nout; ++i) {
                Value *idx = ConstantInt::get(i32Ty(), i);
                Value *cnt_ptr =
                    Builder.CreateInBoundsGEP(out_counts_arr_ty, out_counts_alloca, {zero32, idx});
                emitRuntimeFailureIf(Builder.CreateICmpNE(typedLoad(cnt_ptr, i32Ty()),
                                                          ConstantInt::get(i32Ty(), out_elems[i])),
                                     diag::RuntimeInferenceFailure,
                                     "typed inference returned unexpected tensor size");
            }
        } else {
            // Struct layout matches short_tensor_desc_v2:
            // { const char* name, int32_t dtype, int32_t pad, const int64_t* dims, int32_t rank,
            // int32_t pad, void* data, int64_t element_count }
            StructType *desc_ty =
                StructType::getTypeByName(ShortGlobalContext, "short_tensor_desc_v2");
            if (!desc_ty) {
                desc_ty =
                    StructType::create(ShortGlobalContext,
                                       {i8PtrTy(), i32Ty(), i8PtrTy(), i32Ty(), i8PtrTy(), i64Ty()},
                                       "short_tensor_desc_v2");
            }
            auto dtypeCode = [](const std::string &et) -> int32_t {
                switch (shorthand::ai::parseElementType(et)) {
                case shorthand::ai::ElementType::Float32:
                    return 1;
                case shorthand::ai::ElementType::Float16:
                    return 2;
                case shorthand::ai::ElementType::Int8:
                    return 4;
                case shorthand::ai::ElementType::Int32:
                    return 6;
                case shorthand::ai::ElementType::Float64:
                    return 7;
                default:
                    return 0;
                }
            };
            Function *cur_fn = Builder.GetInsertBlock()->getParent();
            ArrayType *in_arr_ty = ArrayType::get(desc_ty, in_names.size());
            ArrayType *out_arr_ty = ArrayType::get(desc_ty, out_names.size());
            Value *in_arr = createEntryBlockAlloca(cur_fn, in_arr_ty, "infer_v2_in");
            Value *out_arr = createEntryBlockAlloca(cur_fn, out_arr_ty, "infer_v2_out");
            auto populate = [&](Value *arr, ArrayType *arr_ty,
                                const std::vector<std::string> &names) {
                for (std::size_t i = 0; i < names.size(); ++i) {
                    const TensorIRInfo &info = tensor_ir_info.at(names[i]);
                    Value *elem = Builder.CreateInBoundsGEP(
                        arr_ty, arr,
                        {ConstantInt::get(i32Ty(), 0),
                         ConstantInt::get(i32Ty(), static_cast<uint32_t>(i))});
                    Builder.CreateStore(Builder.CreateGlobalStringPtr(names[i]),
                                        Builder.CreateStructGEP(desc_ty, elem, 0));
                    Builder.CreateStore(ConstantInt::get(i32Ty(), dtypeCode(info.element_type)),
                                        Builder.CreateStructGEP(desc_ty, elem, 1));
                    Builder.CreateStore(info.dims_global,
                                        Builder.CreateStructGEP(desc_ty, elem, 2));
                    Builder.CreateStore(ConstantInt::get(i32Ty(), info.rank),
                                        Builder.CreateStructGEP(desc_ty, elem, 3));
                    Builder.CreateStore(typedLoad(info.data_ptr_global, i8PtrTy()),
                                        Builder.CreateStructGEP(desc_ty, elem, 4));
                    Builder.CreateStore(typedLoad(info.total_elems_global, i64Ty()),
                                        Builder.CreateStructGEP(desc_ty, elem, 5));
                }
            };
            populate(in_arr, in_arr_ty, in_names);
            populate(out_arr, out_arr_ty, out_names);
            std::string model_path;
            std::string backend_pref;
            auto mit = model_ir_info.find(n->model_name);
            if (mit != model_ir_info.end()) {
                model_path = stripQuotes(mit->second.path);
                backend_pref = joinStrings(mit->second.backend_preference, ",");
            }
            auto callee = module->getOrInsertFunction(
                "short_ai_infer_v2",
                FunctionType::get(i32Ty(),
                                  {i8PtrTy(), i8PtrTy(), i8PtrTy(), i32Ty(), i8PtrTy(), i32Ty()},
                                  false));
            Value *status = Builder.CreateCall(
                callee, {Builder.CreateGlobalStringPtr(model_path),
                         Builder.CreateGlobalStringPtr(backend_pref), in_arr,
                         ConstantInt::get(i32Ty(), static_cast<uint32_t>(in_names.size())), out_arr,
                         ConstantInt::get(i32Ty(), static_cast<uint32_t>(out_names.size()))});
            emitRuntimeFailureIf(Builder.CreateICmpNE(status, ConstantInt::get(i32Ty(), 0)),
                                 diag::RuntimeInferenceFailure, "typed v2 inference failed");
        }
        load_variable = 0;
        load_tensor = false;
    } else {
        emitShortHandRuntimeCall("short_ai_infer", {n->model_name, n->input_name, n->output_name});
    }
    return 0;
}

int IR_Generator::visit(AST_LOAD_TENSOR_STATEMENT *n) {
    auto count_it = tensor_element_counts.find(n->tensor_name);
    auto *ready = module->getNamedGlobal("__sh.tensor.ready." + n->tensor_name);
    if (count_it == tensor_element_counts.end() || !ready) {
        ShowError("load_tensor requires declared bounded tensor " + n->tensor_name);
        return 0;
    }
    emitRuntimeFailureIf(Builder.CreateNot(typedLoad(ready, i1Ty())), diag::RuntimeInvalidState,
                         "tensor declaration has not executed");
    n->path_expr->accept(*this);
    Value *path_val = safeStringPointer(get_expression());
    Value *fmt_val = nullptr;
    if (n->format_expr) {
        n->format_expr->accept(*this);
        fmt_val = safeStringPointer(get_expression());
    } else {
        fmt_val = Builder.CreateGlobalStringPtr("");
    }
    Value *dst_ptr = emitTensorDataPointer(n->tensor_name);
    if (!dst_ptr) {
        ShowError("load_tensor requires declared bounded tensor " + n->tensor_name);
        return 0;
    }
    if (Function *flush_fn = ensureFlushStdout())
        Builder.CreateCall(flush_fn, {});
    auto callee = module->getOrInsertFunction(
        "shorthand_tensor_load_f32",
        FunctionType::get(i32Ty(), {i8PtrTy(), i8PtrTy(), i8PtrTy(), i32Ty()}, false));
    Value *status = Builder.CreateCall(
        callee, {path_val, fmt_val, dst_ptr,
                 ConstantInt::get(i32Ty(), static_cast<std::uint64_t>(count_it->second))});
    emitRuntimeFailureIf(Builder.CreateICmpNE(status, ConstantInt::get(i32Ty(), 0)),
                         diag::RuntimeInvalidState, "tensor bulk load failed");
    load_variable = 0;
    load_tensor = false;
    return 0;
}

int IR_Generator::visit(AST_BOOL_LITERAL *n){
    ret = ConstantInt::get(i32Ty(), n->value ? 1 : 0, true);
    load_variable = 0;
    is_expression = 1;
    ret_type = ShortType::Boolean;
    return 0;
}

int IR_Generator::visit(AST_FLOAT_LITERAL *n){
    ret = ConstantFP::get(f64Ty(), n->value);
    load_variable = 0;
    is_expression = 1;
    ret_type = ShortType::Float;
    return 0;
}

bool IR_Generator::emitBuiltinCall(AST_FUNCTION_CALL_EXPRESSION *call) {
    const std::string &fn = call->function_name;
    if (fn.rfind("std.math.", 0) == 0) {
        const std::string op = fn.substr(9);
        if (op == "sqrt" || op == "exp" || op == "log" || op == "sin" || op == "cos") {
            call->arguments[0]->accept(*this);
            Value *x = get_expression();
            if (op == "sqrt") {
                emitRuntimeFailureIf(Builder.CreateFCmpOLT(x, ConstantFP::get(f64Ty(), 0.0)),
                                     diag::RuntimeArithmeticDomainError,
                                     "std.math.sqrt domain error");
            } else if (op == "log") {
                emitRuntimeFailureIf(Builder.CreateFCmpOLE(x, ConstantFP::get(f64Ty(), 0.0)),
                                     diag::RuntimeArithmeticDomainError,
                                     "std.math.log domain error");
            }
            FunctionCallee callee =
                module->getOrInsertFunction(op, FunctionType::get(f64Ty(), {f64Ty()}, false));
            ret = Builder.CreateCall(callee, {x}, op + "_res");
            ret_type = ShortType::Float;
            load_variable = 0;
            is_expression = 1;
            return true;
        }
        if (op == "abs") {
            call->arguments[0]->accept(*this);
            Value *x = get_expression();
            if (ret_type == ShortType::Float) {
                FunctionCallee callee = module->getOrInsertFunction(
                    "fabs", FunctionType::get(f64Ty(), {f64Ty()}, false));
                ret = Builder.CreateCall(callee, {x}, "fabs_res");
                ret_type = ShortType::Float;
            } else {
                Value *is_neg = Builder.CreateICmpSLT(x, ConstantInt::get(i32Ty(), 0, true));
                ret = Builder.CreateSelect(is_neg, Builder.CreateNeg(x), x, "iabs_res");
                ret_type = ShortType::Int;
            }
            load_variable = 0;
            is_expression = 1;
            return true;
        }
        if (op == "min" || op == "max") {
            call->arguments[0]->accept(*this);
            Value *a = get_expression();
            const ShortType ta = ret_type;
            call->arguments[1]->accept(*this);
            Value *b = get_expression();
            if (ta == ShortType::Float) {
                const char *cname = (op == "min") ? "fmin" : "fmax";
                FunctionCallee callee = module->getOrInsertFunction(
                    cname, FunctionType::get(f64Ty(), {f64Ty(), f64Ty()}, false));
                ret = Builder.CreateCall(callee, {a, b}, std::string(cname) + "_res");
                ret_type = ShortType::Float;
            } else {
                Value *cmp =
                    (op == "min") ? Builder.CreateICmpSLT(a, b) : Builder.CreateICmpSGT(a, b);
                ret = Builder.CreateSelect(cmp, a, b, op + "_res");
                ret_type = ShortType::Int;
            }
            load_variable = 0;
            is_expression = 1;
            return true;
        }
    }

    if (fn.rfind("std.str.", 0) == 0) {
        const std::string op = fn.substr(8);
        FunctionCallee strlen_fn =
            module->getOrInsertFunction("strlen", FunctionType::get(i64Ty(), {i8PtrTy()}, false));
        FunctionCallee malloc_fn =
            module->getOrInsertFunction("malloc", FunctionType::get(i8PtrTy(), {i64Ty()}, false));
        Function *utf8_fn = ensureUtf8ValidateHelper();
        if (op == "length") {
            call->arguments[0]->accept(*this);
            Value *s = safeStringPointer(get_expression());
            Value *len64 = Builder.CreateCall(strlen_fn, {s}, "slen64");
            Value *valid = Builder.CreateCall(utf8_fn, {s, len64}, "svalid");
            emitRuntimeFailureIf(Builder.CreateNot(valid), diag::RuntimeInvalidState,
                                 "std.str.length failed UTF-8 validation");
            ret = Builder.CreateTrunc(len64, i32Ty(), "slen32");
            ret_type = ShortType::Int;
            load_variable = 0;
            is_expression = 1;
            return true;
        }
        if (op == "from_utf8" || op == "create") {
            call->arguments[0]->accept(*this);
            Value *s = safeStringPointer(get_expression());
            Value *len64 = Builder.CreateCall(strlen_fn, {s}, "slen64");
            Value *valid = Builder.CreateCall(utf8_fn, {s, len64}, "svalid");
            emitRuntimeFailureIf(Builder.CreateNot(valid), diag::RuntimeInvalidState,
                                 fn + " failed UTF-8 validation");
            Value *buf = Builder.CreateCall(
                malloc_fn, {Builder.CreateAdd(len64, ConstantInt::get(i64Ty(), 1))}, "sbuf");
            emitRuntimeFailureIf(Builder.CreateICmpEQ(buf, ConstantPointerNull::get(i8PtrTy())),
                                 diag::RuntimeInvalidState, "string allocation failed");
            Builder.CreateMemCpy(buf, MaybeAlign(1), s, MaybeAlign(1),
                                 Builder.CreateAdd(len64, ConstantInt::get(i64Ty(), 1)));
            Builder.CreateCall(ensureTrackStringAlloc(), {buf});
            ret = buf;
            ret_type = ShortType::String;
            load_variable = 0;
            is_expression = 1;
            return true;
        }
        if (op == "concat") {
            call->arguments[0]->accept(*this);
            Value *a = safeStringPointer(get_expression());
            call->arguments[1]->accept(*this);
            Value *b = safeStringPointer(get_expression());
            Value *la = Builder.CreateCall(strlen_fn, {a}, "la");
            Value *lb = Builder.CreateCall(strlen_fn, {b}, "lb");
            Value *total = Builder.CreateAdd(la, lb);
            Value *buf = Builder.CreateCall(
                malloc_fn, {Builder.CreateAdd(total, ConstantInt::get(i64Ty(), 1))}, "catbuf");
            emitRuntimeFailureIf(Builder.CreateICmpEQ(buf, ConstantPointerNull::get(i8PtrTy())),
                                 diag::RuntimeInvalidState, "string concat allocation failed");
            Builder.CreateMemCpy(buf, MaybeAlign(1), a, MaybeAlign(1), la);
            Value *dst2 = Builder.CreateInBoundsGEP(Type::getInt8Ty(ShortGlobalContext), buf, la);
            Builder.CreateMemCpy(dst2, MaybeAlign(1), b, MaybeAlign(1), lb);
            Value *nul = Builder.CreateInBoundsGEP(Type::getInt8Ty(ShortGlobalContext), buf, total);
            Builder.CreateStore(ConstantInt::get(Type::getInt8Ty(ShortGlobalContext), 0), nul);
            Value *valid = Builder.CreateCall(utf8_fn, {buf, total}, "catvalid");
            Builder.CreateCall(ensureTrackStringAlloc(), {buf});
            emitRuntimeFailureIf(Builder.CreateNot(valid), diag::RuntimeInvalidState,
                                 "std.str.concat produced invalid UTF-8");
            ret = buf;
            ret_type = ShortType::String;
            load_variable = 0;
            is_expression = 1;
            return true;
        }
        if (op == "slice") {
            call->arguments[0]->accept(*this);
            Value *s = safeStringPointer(get_expression());
            call->arguments[1]->accept(*this);
            Value *start32 = get_expression();
            call->arguments[2]->accept(*this);
            Value *len32 = get_expression();
            Value *slen = Builder.CreateCall(strlen_fn, {s}, "slen");
            Value *start64 = Builder.CreateSExt(start32, i64Ty());
            Value *len64 = Builder.CreateSExt(len32, i64Ty());
            Value *neg_start = Builder.CreateICmpSLT(start64, ConstantInt::get(i64Ty(), 0));
            Value *neg_len = Builder.CreateICmpSLT(len64, ConstantInt::get(i64Ty(), 0));
            Value *end64 = Builder.CreateAdd(start64, len64);
            Value *oob = Builder.CreateOr(Builder.CreateOr(neg_start, neg_len),
                                          Builder.CreateICmpUGT(end64, slen));
            emitRuntimeFailureIf(oob, diag::RuntimeArrayBounds,
                                 "std.str.slice bounds out of range");
            Value *buf = Builder.CreateCall(
                malloc_fn, {Builder.CreateAdd(len64, ConstantInt::get(i64Ty(), 1))}, "slicebuf");
            emitRuntimeFailureIf(Builder.CreateICmpEQ(buf, ConstantPointerNull::get(i8PtrTy())),
                                 diag::RuntimeInvalidState, "string slice allocation failed");
            Value *src_off =
                Builder.CreateInBoundsGEP(Type::getInt8Ty(ShortGlobalContext), s, start64);
            Builder.CreateMemCpy(buf, MaybeAlign(1), src_off, MaybeAlign(1), len64);
            Value *nul = Builder.CreateInBoundsGEP(Type::getInt8Ty(ShortGlobalContext), buf, len64);
            Builder.CreateStore(ConstantInt::get(Type::getInt8Ty(ShortGlobalContext), 0), nul);
            Builder.CreateCall(ensureTrackStringAlloc(), {buf});
            Value *valid = Builder.CreateCall(utf8_fn, {buf, len64}, "slicevalid");
            emitRuntimeFailureIf(Builder.CreateNot(valid), diag::RuntimeInvalidState,
                                 "std.str.slice produced invalid UTF-8");
            ret = buf;
            ret_type = ShortType::String;
            load_variable = 0;
            is_expression = 1;
            return true;
        }
    }

    if (fn.rfind("std.tensor.", 0) == 0) {
        const std::string op = fn.substr(11);
        auto getInfo = [&](AST_EXPRESSION_RULE *arg) -> const TensorIRInfo * {
            auto *var = dynamic_cast<AST_SIMPLE_VARIABLE *>(arg);
            if (!var)
                return nullptr;
            auto it = tensor_ir_info.find(var->variable_name);
            if (it == tensor_ir_info.end())
                return nullptr;
            emitRuntimeFailureIf(Builder.CreateNot(typedLoad(it->second.ready_global, i1Ty())),
                                 diag::RuntimeInvalidState, "tensor declaration has not executed");
            return &it->second;
        };
        Function *cur_fn = Builder.GetInsertBlock()->getParent();
        if (op == "add" || op == "sub" || op == "mul" || op == "scale") {
            const TensorIRInfo *a = getInfo(call->arguments[0]);
            const TensorIRInfo *b = (op == "scale") ? nullptr : getInfo(call->arguments[1]);
            Value *scalar_val = nullptr;
            if (op == "scale") {
                call->arguments[1]->accept(*this);
                scalar_val = get_expression();
            }
            const TensorIRInfo *out = getInfo(call->arguments[2]);
            if (!a || !out || (op != "scale" && !b)) {
                ShowError("Invalid tensor argument in " + fn);
                return true;
            }
            Value *na = typedLoad(a->total_elems_global, i64Ty());
            Value *no = typedLoad(out->total_elems_global, i64Ty());
            emitRuntimeFailureIf(Builder.CreateICmpNE(na, no), diag::RuntimeArrayBounds,
                                 fn + " tensor size mismatch");
            if (b) {
                Value *nb = typedLoad(b->total_elems_global, i64Ty());
                emitRuntimeFailureIf(Builder.CreateICmpNE(na, nb), diag::RuntimeArrayBounds,
                                     fn + " tensor size mismatch");
            }
            Value *pa = typedLoad(a->data_ptr_global, i8PtrTy());
            Value *pb = b ? typedLoad(b->data_ptr_global, i8PtrTy()) : nullptr;
            Value *po = typedLoad(out->data_ptr_global, i8PtrTy());
            Type *elem_ty = tensorElemLLVMType(a->element_type);
            const auto dt = shorthand::ai::parseElementType(a->element_type);
            const bool is_int =
                (dt == shorthand::ai::ElementType::Int32 || dt == shorthand::ai::ElementType::Int8);
            Value *idx_slot = createEntryBlockAlloca(cur_fn, i64Ty(), "tew_i");
            Builder.CreateStore(ConstantInt::get(i64Ty(), 0), idx_slot);
            BasicBlock *cond_bb = BasicBlock::Create(ShortGlobalContext, "tew_cond", cur_fn);
            BasicBlock *body_bb = BasicBlock::Create(ShortGlobalContext, "tew_body", cur_fn);
            BasicBlock *exit_bb = BasicBlock::Create(ShortGlobalContext, "tew_exit", cur_fn);
            Builder.CreateBr(cond_bb);
            Builder.SetInsertPoint(cond_bb);
            Value *idx = typedLoad(idx_slot, i64Ty());
            Builder.CreateCondBr(Builder.CreateICmpSLT(idx, na), body_bb, exit_bb);
            Builder.SetInsertPoint(body_bb);
            Value *va = typedLoad(Builder.CreateInBoundsGEP(elem_ty, pa, idx), elem_ty);
            Value *res = nullptr;
            if (op == "scale") {
                Value *sv = scalar_val;
                if (dt == shorthand::ai::ElementType::Float32)
                    sv = Builder.CreateFPTrunc(sv, elem_ty);
                else if (dt == shorthand::ai::ElementType::Float16)
                    sv = Builder.CreateFPTrunc(sv, elem_ty);
                else if (dt == shorthand::ai::ElementType::Int8)
                    sv = Builder.CreateTrunc(sv, elem_ty);
                res = is_int ? Builder.CreateMul(va, sv) : Builder.CreateFMul(va, sv);
            } else {
                Value *vb = typedLoad(Builder.CreateInBoundsGEP(elem_ty, pb, idx), elem_ty);
                if (op == "add")
                    res = is_int ? Builder.CreateAdd(va, vb) : Builder.CreateFAdd(va, vb);
                else if (op == "sub")
                    res = is_int ? Builder.CreateSub(va, vb) : Builder.CreateFSub(va, vb);
                else
                    res = is_int ? Builder.CreateMul(va, vb) : Builder.CreateFMul(va, vb);
            }
            Builder.CreateStore(res, Builder.CreateInBoundsGEP(elem_ty, po, idx));
            Builder.CreateStore(Builder.CreateAdd(idx, ConstantInt::get(i64Ty(), 1)), idx_slot);
            Builder.CreateBr(cond_bb);
            Builder.SetInsertPoint(exit_bb);
            ret = nullptr;
            ret_type = ShortType::Void;
            load_variable = 0;
            is_expression = 0;
            return true;
        }
        if (op == "matmul") {
            const TensorIRInfo *a = getInfo(call->arguments[0]);
            const TensorIRInfo *b = getInfo(call->arguments[1]);
            const TensorIRInfo *out = getInfo(call->arguments[2]);
            if (!a || !b || !out) {
                ShowError("Invalid tensor argument in std.tensor.matmul");
                return true;
            }
            ArrayType *d2 = ArrayType::get(i64Ty(), 2);
            Value *M = typedLoad(Builder.CreateInBoundsGEP(
                                     d2, a->dims_global,
                                     {ConstantInt::get(i32Ty(), 0), ConstantInt::get(i32Ty(), 0)}),
                                 i64Ty());
            Value *K = typedLoad(Builder.CreateInBoundsGEP(
                                     d2, a->dims_global,
                                     {ConstantInt::get(i32Ty(), 0), ConstantInt::get(i32Ty(), 1)}),
                                 i64Ty());
            Value *Kb = typedLoad(Builder.CreateInBoundsGEP(
                                      d2, b->dims_global,
                                      {ConstantInt::get(i32Ty(), 0), ConstantInt::get(i32Ty(), 0)}),
                                  i64Ty());
            Value *N = typedLoad(Builder.CreateInBoundsGEP(
                                     d2, b->dims_global,
                                     {ConstantInt::get(i32Ty(), 0), ConstantInt::get(i32Ty(), 1)}),
                                 i64Ty());
            Value *Mo = typedLoad(Builder.CreateInBoundsGEP(
                                      d2, out->dims_global,
                                      {ConstantInt::get(i32Ty(), 0), ConstantInt::get(i32Ty(), 0)}),
                                  i64Ty());
            Value *No = typedLoad(Builder.CreateInBoundsGEP(
                                      d2, out->dims_global,
                                      {ConstantInt::get(i32Ty(), 0), ConstantInt::get(i32Ty(), 1)}),
                                  i64Ty());
            Value *bad_shape = Builder.CreateOr(
                Builder.CreateICmpNE(K, Kb),
                Builder.CreateOr(Builder.CreateICmpNE(M, Mo), Builder.CreateICmpNE(N, No)));
            emitRuntimeFailureIf(bad_shape, diag::RuntimeArrayBounds,
                                 "std.tensor.matmul runtime shape mismatch");

            Value *pa = typedLoad(a->data_ptr_global, i8PtrTy());
            Value *pb = typedLoad(b->data_ptr_global, i8PtrTy());
            Value *po = typedLoad(out->data_ptr_global, i8PtrTy());
            Type *elem_ty = tensorElemLLVMType(a->element_type);
            const auto dt = shorthand::ai::parseElementType(a->element_type);
            const bool is_int =
                (dt == shorthand::ai::ElementType::Int32 || dt == shorthand::ai::ElementType::Int8);
            Type *acc_ty = is_int ? i32Ty() : f64Ty();
            Value *i_slot = createEntryBlockAlloca(cur_fn, i64Ty(), "mm_i");
            Value *j_slot = createEntryBlockAlloca(cur_fn, i64Ty(), "mm_j");
            Value *k_slot = createEntryBlockAlloca(cur_fn, i64Ty(), "mm_k");
            Value *acc_slot = createEntryBlockAlloca(cur_fn, acc_ty, "mm_acc");

            BasicBlock *i_cond = BasicBlock::Create(ShortGlobalContext, "mm_ic", cur_fn);
            BasicBlock *i_body = BasicBlock::Create(ShortGlobalContext, "mm_ib", cur_fn);
            BasicBlock *j_cond = BasicBlock::Create(ShortGlobalContext, "mm_jc", cur_fn);
            BasicBlock *j_body = BasicBlock::Create(ShortGlobalContext, "mm_jb", cur_fn);
            BasicBlock *k_cond = BasicBlock::Create(ShortGlobalContext, "mm_kc", cur_fn);
            BasicBlock *k_body = BasicBlock::Create(ShortGlobalContext, "mm_kb", cur_fn);
            BasicBlock *k_exit = BasicBlock::Create(ShortGlobalContext, "mm_ke", cur_fn);
            BasicBlock *j_exit = BasicBlock::Create(ShortGlobalContext, "mm_je", cur_fn);
            BasicBlock *i_exit = BasicBlock::Create(ShortGlobalContext, "mm_ie", cur_fn);

            Builder.CreateStore(ConstantInt::get(i64Ty(), 0), i_slot);
            Builder.CreateBr(i_cond);

            Builder.SetInsertPoint(i_cond);
            Value *iv = typedLoad(i_slot, i64Ty());
            Builder.CreateCondBr(Builder.CreateICmpSLT(iv, M), i_body, i_exit);

            Builder.SetInsertPoint(i_body);
            Builder.CreateStore(ConstantInt::get(i64Ty(), 0), j_slot);
            Builder.CreateBr(j_cond);

            Builder.SetInsertPoint(j_cond);
            Value *jv = typedLoad(j_slot, i64Ty());
            Builder.CreateCondBr(Builder.CreateICmpSLT(jv, N), j_body, j_exit);

            Builder.SetInsertPoint(j_body);
            Builder.CreateStore(is_int ? static_cast<Value *>(ConstantInt::get(i32Ty(), 0))
                                       : static_cast<Value *>(ConstantFP::get(f64Ty(), 0.0)),
                                acc_slot);
            Builder.CreateStore(ConstantInt::get(i64Ty(), 0), k_slot);
            Builder.CreateBr(k_cond);

            Builder.SetInsertPoint(k_cond);
            Value *kv = typedLoad(k_slot, i64Ty());
            Builder.CreateCondBr(Builder.CreateICmpSLT(kv, K), k_body, k_exit);

            Builder.SetInsertPoint(k_body);
            Value *a_idx = Builder.CreateAdd(Builder.CreateMul(iv, K), kv);
            Value *b_idx = Builder.CreateAdd(Builder.CreateMul(kv, N), jv);
            Value *av = typedLoad(Builder.CreateInBoundsGEP(elem_ty, pa, a_idx), elem_ty);
            Value *bv = typedLoad(Builder.CreateInBoundsGEP(elem_ty, pb, b_idx), elem_ty);
            Value *acc = typedLoad(acc_slot, acc_ty);
            if (is_int) {
                Value *av32 =
                    (dt == shorthand::ai::ElementType::Int8) ? Builder.CreateSExt(av, i32Ty()) : av;
                Value *bv32 =
                    (dt == shorthand::ai::ElementType::Int8) ? Builder.CreateSExt(bv, i32Ty()) : bv;
                Builder.CreateStore(Builder.CreateAdd(acc, Builder.CreateMul(av32, bv32)),
                                    acc_slot);
            } else {
                Value *av64 = (dt == shorthand::ai::ElementType::Float64)
                                  ? av
                                  : Builder.CreateFPExt(av, f64Ty());
                Value *bv64 = (dt == shorthand::ai::ElementType::Float64)
                                  ? bv
                                  : Builder.CreateFPExt(bv, f64Ty());
                Builder.CreateStore(Builder.CreateFAdd(acc, Builder.CreateFMul(av64, bv64)),
                                    acc_slot);
            }
            Builder.CreateStore(Builder.CreateAdd(kv, ConstantInt::get(i64Ty(), 1)), k_slot);
            Builder.CreateBr(k_cond);

            Builder.SetInsertPoint(k_exit);
            Value *final_acc = typedLoad(acc_slot, acc_ty);
            Value *stored = final_acc;
            if (dt == shorthand::ai::ElementType::Float32 ||
                dt == shorthand::ai::ElementType::Float16)
                stored = Builder.CreateFPTrunc(final_acc, elem_ty);
            else if (dt == shorthand::ai::ElementType::Int8)
                stored = Builder.CreateTrunc(final_acc, elem_ty);
            Value *o_idx = Builder.CreateAdd(Builder.CreateMul(iv, N), jv);
            Builder.CreateStore(stored, Builder.CreateInBoundsGEP(elem_ty, po, o_idx));
            Builder.CreateStore(Builder.CreateAdd(jv, ConstantInt::get(i64Ty(), 1)), j_slot);
            Builder.CreateBr(j_cond);

            Builder.SetInsertPoint(j_exit);
            Builder.CreateStore(Builder.CreateAdd(iv, ConstantInt::get(i64Ty(), 1)), i_slot);
            Builder.CreateBr(i_cond);

            Builder.SetInsertPoint(i_exit);
            ret = nullptr;
            ret_type = ShortType::Void;
            load_variable = 0;
            is_expression = 0;
            return true;
        }
    }

    return false;
}

int IR_Generator::visit(AST_FUNCTION_CALL_EXPRESSION *call){
    if (emitBuiltinCall(call))
        return 0;
    if (call->resolved_kind == AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::RecordConstruct) {
        StructType *st = compositeType(call->resolved_composite_name);
        const auto comp_it = composite_types.find(call->resolved_composite_name);
        if (!st || comp_it == composite_types.end()) {
            ret = ShowError("Unknown record type " + call->resolved_composite_name);
            return 0;
        }
        Value *agg = UndefValue::get(st);
        for (std::size_t i = 0; i < call->arguments.size(); ++i) {
            call->arguments[i]->accept(*this);
            Value *val = asExactLoweredType(get_expression(), comp_it->second.fields[i].type);
            if (!val)
                return 0;
            agg = Builder.CreateInsertValue(agg, val, {static_cast<unsigned>(i)}, "rec_init");
        }
        ret = agg;
        ret_type = ShortType::Composite;
        load_variable = 0;
        is_expression = 1;
        return 0;
    }
    if (call->resolved_kind == AST_FUNCTION_CALL_EXPRESSION::ResolvedKind::SliceConstruct) {
        ret = emitSliceConstruct(call->resolved_composite_name, call->slice_owner_symbol,
                                 call->arguments[1], call->arguments[2]);
        ret_type = ShortType::Composite;
        load_variable = 0;
        is_expression = 1;
        return 0;
    }
    const std::string callee =
        call->resolved_symbol.empty() ? call->function_name : call->resolved_symbol;
    emitDirectFunctionCall(callee, call->arguments);
    return 0;
}

int IR_Generator::visit(AST_MEMBER_CALL_EXPRESSION *call) {
    switch (call->resolved_kind) {
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ModuleCall:
        emitDirectFunctionCall(call->resolved_symbol, call->arguments);
        return 0;
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::OptionSome: {
        StructType *st = compositeType(call->resolved_composite_name);
        const auto comp_it = composite_types.find(call->resolved_composite_name);
        if (!st || comp_it == composite_types.end()) {
            ret = ShowError("Unknown option type " + call->resolved_composite_name);
            return 0;
        }
        call->arguments[0]->accept(*this);
        Value *payload = asExactLoweredType(get_expression(), comp_it->second.payload_type);
        if (!payload)
            return 0;
        Value *agg = ConstantAggregateZero::get(st);
        agg =
            Builder.CreateInsertValue(agg, ConstantInt::get(i32Ty(), 1, true), {0}, "opt_some_tag");
        agg = Builder.CreateInsertValue(agg, payload, {1}, "opt_some");
        ret = agg;
        ret_type = ShortType::Composite;
        load_variable = 0;
        is_expression = 1;
        return 0;
    }
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultOk:
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultError: {
        const bool is_ok =
            (call->resolved_kind == AST_MEMBER_CALL_EXPRESSION::ResolvedKind::ResultOk);
        StructType *st = compositeType(call->resolved_composite_name);
        const auto comp_it = composite_types.find(call->resolved_composite_name);
        if (!st || comp_it == composite_types.end()) {
            ret = ShowError("Unknown result type " + call->resolved_composite_name);
            return 0;
        }
        call->arguments[0]->accept(*this);
        Value *payload = asExactLoweredType(get_expression(), is_ok ? comp_it->second.payload_type
                                                                    : comp_it->second.error_type);
        if (!payload)
            return 0;
        Value *agg = ConstantAggregateZero::get(st);
        agg = Builder.CreateInsertValue(agg, ConstantInt::get(i32Ty(), is_ok ? 0 : 1, true), {0},
                                        "res_tag");
        agg = Builder.CreateInsertValue(agg, payload, {is_ok ? 1U : 2U}, "res_val");
        ret = agg;
        ret_type = ShortType::Composite;
        load_variable = 0;
        is_expression = 1;
        return 0;
    }
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::SliceView:
        ret = emitSliceConstruct(call->resolved_composite_name, call->slice_owner_symbol,
                                 call->arguments[1], call->arguments[2]);
        ret_type = ShortType::Composite;
        load_variable = 0;
        is_expression = 1;
        return 0;
    case AST_MEMBER_CALL_EXPRESSION::ResolvedKind::Unresolved:
        ret = ShowError("Unresolved qualified call " + call->qualifier + "." + call->member_name);
        return 0;
    }
    return 0;
}
