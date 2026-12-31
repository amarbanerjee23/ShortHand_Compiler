#pragma once
#include "LoweringSupport.h"
#include "ShortHand/IR/ShortHandOps.h"
#include <set>

namespace shorthand::lowering {
inline mlir::LLVM::GlobalOp ensureModelHandleGlobal(CodeBuilder &c, ir::ModelOp model) {
    using namespace mlir;
    std::string handleName = ("__sh_handle_" + model.getSymName()).str();
    if (auto existing = c.module.lookupSymbol<LLVM::GlobalOp>(handleName))
        return existing;
    OpBuilder::InsertionGuard guard(c.b);
    c.b.setInsertionPointToEnd(c.module.getBody());
    auto global = c.b.create<LLVM::GlobalOp>(c.loc, c.ptr(), false, LLVM::Linkage::Internal,
                                             handleName, Attribute());
    auto *entry = new Block;
    global.getInitializerRegion().push_back(entry);
    c.b.setInsertionPointToStart(entry);
    c.b.create<LLVM::ReturnOp>(c.loc, c.b.create<LLVM::ZeroOp>(c.loc, c.ptr()));
    return global;
}

inline mlir::LLVM::LLVMFuncOp ensureModelInitFunction(CodeBuilder &c, ir::ModelOp model) {
    using namespace mlir;
    std::string initName = ("__sh_init_model_" + model.getSymName()).str();
    if (auto existing = c.module.lookupSymbol<LLVM::LLVMFuncOp>(initName))
        return existing;

    auto handleGlobal = ensureModelHandleGlobal(c, model);
    auto signature = cast<ir::ModelType>(model.getSignature());
    auto input = signature.getInput(), output = signature.getOutput();
    auto shape = [](RankedTensorType t) {
        std::string result;
        for (auto dim : t.getShape()) {
            if (!result.empty())
                result += ',';
            result += std::to_string(dim);
        }
        return result;
    };

    OpBuilder::InsertionGuard guard(c.b);
    c.b.setInsertionPointToEnd(c.module.getBody());
    auto fnType = LLVM::LLVMFunctionType::get(c.voidTy(), {}, false);
    auto fn = c.b.create<LLVM::LLVMFuncOp>(c.loc, initName, fnType, LLVM::Linkage::Internal);
    auto *entry = c.entryBlock(fn);
    c.b.setInsertionPointToStart(entry);

    auto failIfInit = [&](Value condition, StringRef reason) {
        auto *bad = new Block;
        auto *next = new Block;
        fn.getBody().push_back(bad);
        fn.getBody().push_back(next);
        c.b.create<LLVM::CondBrOp>(c.loc, condition, bad, next);
        c.b.setInsertionPointToStart(bad);
        c.failureBody("SHD7030", reason);
        c.b.setInsertionPointToStart(next);
    };
    auto checkStatus = [&](Value value, StringRef reason) {
        failIfInit(c.b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, value, c.integer(0)),
                   reason);
    };
    auto strings = [&](StringRef name, ArrayRef<std::string> text) {
        SmallVector<Value> args;
        for (const auto &value : text)
            args.push_back(c.string(value));
        return c.call(name, c.b.getI32Type(), args).getResult();
    };

    std::string preference = model.getBackend().getName().str();
    if (auto prefs = model->getAttrOfType<ArrayAttr>("shorthand.backend_preference")) {
        preference.clear();
        for (auto pref : prefs) {
            if (!preference.empty())
                preference += ',';
            preference += cast<StringAttr>(pref).str();
        }
    }
    checkStatus(
        strings("short_ai_register_model",
                {model.getSymName().str(), model.getFormat().str(), model.getPath().str(),
                 model.getTask().str(), "float32", shape(input), shape(output), preference}),
        "model registration failed");
    std::string inputName = model.getSymName().str() + "_input_" + shape(input);
    std::string outputName = model.getSymName().str() + "_output_" + shape(output);
    checkStatus(strings("short_ai_register_tensor",
                        {inputName, "float32", shape(input), std::to_string(input.getRank()),
                         std::to_string(input.getNumElements())}),
                "input registration failed");
    checkStatus(strings("short_ai_register_tensor",
                        {outputName, "float32", shape(output), std::to_string(output.getRank()),
                         std::to_string(output.getNumElements())}),
                "output registration failed");
    Value handleAddr = c.b.create<LLVM::AddressOfOp>(c.loc, handleGlobal);
    checkStatus(c.call("short_ai_prepare_handle", c.b.getI32Type(),
                       {c.string(model.getSymName()), c.string(inputName), c.string(outputName),
                        handleAddr})
                    .getResult(),
                "inference handle preparation failed");
    c.b.create<LLVM::ReturnOp>(c.loc, ValueRange{});
    return fn;
}

inline void finalizeModuleInit(mlir::ModuleOp module) {
    using namespace mlir;
    SmallVector<LLVM::LLVMFuncOp> initFns;
    for (auto fn : module.getOps<LLVM::LLVMFuncOp>()) {
        if (!fn.isExternal() && fn.getName().starts_with("__sh_init_model_"))
            initFns.push_back(fn);
    }
    if (initFns.empty())
        return;

    OpBuilder b(module.getContext());
    CodeBuilder c{b, module, module.getLoc()};
    auto moduleInit = module.lookupSymbol<LLVM::LLVMFuncOp>("__sh_module_init");
    if (!moduleInit) {
        b.setInsertionPointToEnd(module.getBody());
        moduleInit = b.create<LLVM::LLVMFuncOp>(c.loc, "__sh_module_init",
                                                LLVM::LLVMFunctionType::get(c.voidTy(), {}, false),
                                                LLVM::Linkage::Internal);
        auto *entry = c.entryBlock(moduleInit);
        b.setInsertionPointToStart(entry);
        for (auto initFn : initFns)
            b.create<LLVM::CallOp>(c.loc, initFn, ValueRange{});
        b.create<LLVM::ReturnOp>(c.loc, ValueRange{});
    }

    // Call __sh_module_init once at entry of main so loop bodies perform zero registrations.
    if (auto mainFn = module.lookupSymbol<LLVM::LLVMFuncOp>("main")) {
        if (!mainFn.isExternal() && !mainFn.getBody().empty()) {
            bool alreadyCalled = false;
            mainFn.walk([&](LLVM::CallOp callOp) {
                if (auto callee = callOp.getCallee())
                    if (*callee == "__sh_module_init")
                        alreadyCalled = true;
            });
            if (!alreadyCalled) {
                b.setInsertionPointToStart(&mainFn.getBody().front());
                b.create<LLVM::CallOp>(mainFn.getLoc(), moduleInit, ValueRange{});
            }
        }
    }

    // For non-main functions that invoke handle inference (e.g. library modules without main),
    // guard initialization once at function entry (outside any loop).
    for (auto fn : module.getOps<LLVM::LLVMFuncOp>()) {
        if (fn.isExternal() || fn.getBody().empty())
            continue;
        StringRef name = fn.getName();
        if (name == "main" || name == "__sh_module_init" || name.starts_with("__sh_init_model_"))
            continue;
        std::set<std::string> usedHandles;
        fn.walk([&](LLVM::AddressOfOp addrOp) {
            if (addrOp.getGlobalName().starts_with("__sh_handle_"))
                usedHandles.insert(addrOp.getGlobalName().str());
        });
        if (usedHandles.empty())
            continue;
        bool alreadyGuarded = false;
        fn.walk([&](LLVM::CallOp callOp) {
            if (auto callee = callOp.getCallee())
                if (callee->starts_with("__sh_init_model_") || *callee == "__sh_module_init")
                    alreadyGuarded = true;
        });
        if (alreadyGuarded)
            continue;
        for (const auto &handleSym : usedHandles) {
            std::string suffix = handleSym.substr(std::string("__sh_handle_").size());
            auto initFn = module.lookupSymbol<LLVM::LLVMFuncOp>("__sh_init_model_" + suffix);
            auto handleGlobal = module.lookupSymbol<LLVM::GlobalOp>(handleSym);
            if (!initFn || !handleGlobal)
                continue;
            Block *entry = &fn.getBody().front();
            Block *cont = entry->splitBlock(entry->begin());
            Block *doInit = new Block;
            fn.getBody().getBlocks().insert(cont->getIterator(), doInit);
            b.setInsertionPointToEnd(entry);
            Value addr = b.create<LLVM::AddressOfOp>(fn.getLoc(), handleGlobal);
            Value loaded = b.create<LLVM::LoadOp>(fn.getLoc(), c.ptr(), addr);
            Value isNull = b.create<LLVM::ICmpOp>(fn.getLoc(), LLVM::ICmpPredicate::eq, loaded,
                                                  b.create<LLVM::ZeroOp>(fn.getLoc(), c.ptr()));
            b.create<LLVM::CondBrOp>(fn.getLoc(), isNull, doInit, cont);
            b.setInsertionPointToStart(doInit);
            b.create<LLVM::CallOp>(fn.getLoc(), initFn, ValueRange{});
            b.create<LLVM::BrOp>(fn.getLoc(), ValueRange{}, cont);
        }
    }
}

// One handle-based ABI lowering for tensor SSA operations and source-owned buffers.
// Check receives an error predicate; its caller owns the surrounding CFG.
template <class Check>
void inferTensorBuffers(CodeBuilder &c, ir::ModelOp model, mlir::Value inputBuffer,
                        mlir::Value outputBuffer, Check check) {
    using namespace mlir;
    auto signature = cast<ir::ModelType>(model.getSignature());
    auto input = signature.getInput(), output = signature.getOutput();
    auto handleGlobal = ensureModelHandleGlobal(c, model);
    ensureModelInitFunction(c, model);
    auto status = [&](Value value, StringRef reason) {
        check(c.b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, value, c.integer(0)),
              reason);
    };
    Value handleAddr = c.b.create<LLVM::AddressOfOp>(c.loc, handleGlobal);
    Value handle = c.b.create<LLVM::LoadOp>(c.loc, c.ptr(), handleAddr);
    Value count = c.slot(c.b.getI32Type());
    c.b.create<LLVM::StoreOp>(c.loc, c.integer(0), count);
    status(c.call("short_ai_infer_f32_handle", c.b.getI32Type(),
                  {handle, inputBuffer, c.integer(input.getNumElements()), outputBuffer,
                   c.integer(output.getNumElements()), count})
               .getResult(),
           "AI runtime did not execute inference");
    auto actual = c.b.create<LLVM::LoadOp>(c.loc, c.b.getI32Type(), count);
    check(c.b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, actual,
                                   c.integer(output.getNumElements())),
          "AI runtime returned an unexpected tensor size");
}
}
