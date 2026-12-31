#pragma once
#include "mlir/Dialect/LLVMIR/LLVMDialect.h"
#include "mlir/IR/Builders.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/SymbolTable.h"
#include "llvm/Config/llvm-config.h"
#include "llvm/TargetParser/Host.h"
#include "llvm/TargetParser/Triple.h"

namespace shorthand::lowering {
// Use the module target for both the C runtime ABI and object-file metadata.
inline llvm::Triple targetTriple(mlir::ModuleOp module) {
    auto attr=module->getAttrOfType<mlir::StringAttr>("llvm.target_triple");
    return llvm::Triple(attr?attr.str():llvm::sys::getDefaultTargetTriple());
}
inline llvm::StringRef metadataSection(mlir::ModuleOp module) {
    const auto triple=targetTriple(module);
    return triple.isOSDarwin()?"__DATA,__sh_ai_meta":triple.isOSWindows()?".sh_ai":"shorthand_ai_metadata";
}
struct CodeBuilder {
    mlir::OpBuilder &b;
    mlir::ModuleOp module;
    mlir::Location loc;
    mlir::Type ptr() const { return mlir::LLVM::LLVMPointerType::get(b.getContext()); }
    mlir::Type voidTy() const { return mlir::LLVM::LLVMVoidType::get(b.getContext()); }
    mlir::Value integer(int64_t n, unsigned bits=32) {
        return b.create<mlir::LLVM::ConstantOp>(loc,b.getIntegerType(bits),n);
    }
    mlir::Value floating(double n) { return b.create<mlir::LLVM::ConstantOp>(loc,b.getF64Type(),b.getF64FloatAttr(n)); }
    void annotateRuntimeFunction(mlir::LLVM::LLVMFuncOp fn) {
        if (!fn || !fn.isExternal())
            return;
        auto *ctx = b.getContext();
        auto unit = mlir::UnitAttr::get(ctx);
        auto ro = mlir::LLVM::LLVMDialect::getReadonlyAttrName();
        auto wo = mlir::LLVM::LLVMDialect::getWriteOnlyAttrName();
        auto nc = mlir::LLVM::LLVMDialect::getNoCaptureAttrName();
        auto setMem = [&](mlir::LLVM::ModRefInfo other, mlir::LLVM::ModRefInfo argMem,
                          mlir::LLVM::ModRefInfo inacc) {
#if LLVM_VERSION_MAJOR >= 22
            fn.setMemoryEffectsAttr(
                mlir::LLVM::MemoryEffectsAttr::get(ctx, other, argMem, inacc, other, other, other));
#else
            fn.setMemoryAttr(mlir::LLVM::MemoryEffectsAttr::get(ctx, other, argMem, inacc));
#endif
        };
        auto name = fn.getName();
        const unsigned n = fn.getNumArguments();
        if (name == "short_ai_register_model" || name == "short_ai_register_tensor" ||
            name == "short_greenai_register_contract" ||
            name == "short_greenai_record_measurement") {
            setMem(mlir::LLVM::ModRefInfo::NoModRef, mlir::LLVM::ModRefInfo::Ref,
                   mlir::LLVM::ModRefInfo::ModRef);
            for (unsigned i = 0; i < n; ++i) {
                fn.setArgAttr(i, ro, unit);
                fn.setArgAttr(i, nc, unit);
            }
        } else if (name == "short_ai_prepare_handle" && n == 4) {
            setMem(mlir::LLVM::ModRefInfo::NoModRef, mlir::LLVM::ModRefInfo::ModRef,
                   mlir::LLVM::ModRefInfo::ModRef);
            for (unsigned i = 0; i < 3; ++i) {
                fn.setArgAttr(i, ro, unit);
                fn.setArgAttr(i, nc, unit);
            }
            fn.setArgAttr(3, wo, unit);
            fn.setArgAttr(3, nc, unit);
        } else if (name == "short_ai_infer_f32_handle" && n == 6) {
            setMem(mlir::LLVM::ModRefInfo::NoModRef, mlir::LLVM::ModRefInfo::ModRef,
                   mlir::LLVM::ModRefInfo::ModRef);
            fn.setArgAttr(0, nc, unit);
            fn.setArgAttr(1, ro, unit);
            fn.setArgAttr(1, nc, unit);
            fn.setArgAttr(3, wo, unit);
            fn.setArgAttr(3, nc, unit);
            fn.setArgAttr(5, wo, unit);
            fn.setArgAttr(5, nc, unit);
        } else if (name == "short_ai_infer_f32" && n == 8) {
            setMem(mlir::LLVM::ModRefInfo::NoModRef, mlir::LLVM::ModRefInfo::ModRef,
                   mlir::LLVM::ModRefInfo::ModRef);
            for (unsigned i : {0u, 1u, 2u, 4u}) {
                fn.setArgAttr(i, ro, unit);
                fn.setArgAttr(i, nc, unit);
            }
            for (unsigned i : {5u, 7u}) {
                fn.setArgAttr(i, wo, unit);
                fn.setArgAttr(i, nc, unit);
            }
        }
    }
    mlir::LLVM::LLVMFuncOp function(llvm::StringRef name, mlir::Type result,
                                  mlir::TypeRange args, bool varargs=false) {
        llvm::SmallVector<mlir::Type> argumentTypes(args.begin(), args.end());
        auto type=mlir::LLVM::LLVMFunctionType::get(result, argumentTypes, varargs);
        auto fn=module.lookupSymbol<mlir::LLVM::LLVMFuncOp>(name);
        if(fn) return fn;
        mlir::OpBuilder::InsertionGuard guard(b);
        b.setInsertionPointToStart(module.getBody());
        fn = b.create<mlir::LLVM::LLVMFuncOp>(loc, name, type);
        annotateRuntimeFunction(fn);
        return fn;
    }
    mlir::LLVM::CallOp call(llvm::StringRef name, mlir::Type result,
                           mlir::ValueRange args, bool varargs=false) {
        llvm::SmallVector<mlir::Type> types;
        for(auto value:args) types.push_back(value.getType());
        if(varargs) types.resize(1);
        return b.create<mlir::LLVM::CallOp>(loc,function(name,result,types,varargs),args);
    }
    mlir::LLVM::GlobalOp stringGlobal(llvm::StringRef value, llvm::StringRef prefix="__sh_string_") {
        mlir::OpBuilder::InsertionGuard guard(b);
        std::string terminated = value.str();
        terminated.push_back('\0');
        auto attr = b.getStringAttr(terminated);
        for (auto existing : module.getOps<mlir::LLVM::GlobalOp>()) {
            if (existing.getLinkage() == mlir::LLVM::Linkage::Private && existing.getConstant() &&
                existing.getSymName().starts_with(prefix) && existing.getValueAttr() == attr)
                return existing;
        }
        unsigned index=0; std::string name;
        do { name=(prefix+llvm::Twine(index++)).str(); } while(module.lookupSymbol(name));
        b.setInsertionPointToStart(module.getBody());
        return b.create<mlir::LLVM::GlobalOp>(
            loc, mlir::LLVM::LLVMArrayType::get(b.getI8Type(), terminated.size()), true,
            mlir::LLVM::Linkage::Private, name, attr);
    }
    mlir::Value string(llvm::StringRef value) {
        return b.create<mlir::LLVM::AddressOfOp>(loc,stringGlobal(value));
    }
    mlir::Value slot(mlir::Type type) {
        mlir::OpBuilder::InsertionGuard guard(b);
        mlir::Block *block=b.getInsertionBlock();
        b.setInsertionPointToStart(&block->getParent()->front());
        return b.create<mlir::LLVM::AllocaOp>(loc,ptr(),type,integer(1,64));
    }
    mlir::Value gep(mlir::Type element, mlir::Value base,
                    llvm::ArrayRef<mlir::LLVM::GEPArg> indices) {
#if LLVM_VERSION_MAJOR >= 22
        return b.create<mlir::LLVM::GEPOp>(loc,ptr(),element,base,indices,
                                         mlir::LLVM::GEPNoWrapFlags::inbounds);
#else
        return b.create<mlir::LLVM::GEPOp>(loc,ptr(),element,base,indices,true);
#endif
    }
    mlir::Block *entryBlock(mlir::LLVM::LLVMFuncOp fn) {
#if LLVM_VERSION_MAJOR >= 22
        return fn.addEntryBlock(b);
#else
        return fn.addEntryBlock();
#endif
    }
    void failureBody(llvm::StringRef code, llvm::StringRef message) {
        std::string text;
        if(auto source=mlir::dyn_cast<mlir::FileLineColLoc>(loc)) text=source.getFilename().str()+":"+std::to_string(source.getLine())+":"+std::to_string(source.getColumn())+": ";
        text+=("error: ["+code+"] "+message+"\n").str();
        const bool windows=targetTriple(module).isOSWindows();
        call(windows?"_write":"write",b.getIntegerType(windows?32:64),
             {integer(2),string(text),integer(text.size(),windows?32:64)});
        if(auto cleanup=module.lookupSymbol<mlir::LLVM::LLVMFuncOp>("__sh_cleanup_all")) {
            b.create<mlir::LLVM::CallOp>(loc,cleanup,mlir::ValueRange{});
        }
        call("exit",voidTy(),{integer(1)});
        b.create<mlir::LLVM::UnreachableOp>(loc);
    }
};
}
