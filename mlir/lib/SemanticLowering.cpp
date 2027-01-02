#include "ShortHand/Conversion/Lowering.h"
#include "ShortHand/IR/ShortHandOps.h"
#include "LoweringSupport.h"
#include "TensorRuntimeLowering.h"
#include "AotLowering.h"
#include "mlir/IR/Verifier.h"
#include "mlir/Target/LLVMIR/Export.h"
#include "mlir/Target/LLVMIR/Dialect/Builtin/BuiltinToLLVMIRTranslation.h"
#include "mlir/Target/LLVMIR/Dialect/LLVMIR/LLVMToLLVMIRTranslation.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/Support/raw_ostream.h"
#include <map>
#include <functional>
#include <limits>
#include <ostream>

using namespace mlir;
namespace shorthand::lowering {
namespace {
namespace sir=semantic_ir;
using T=sir::ScalarType;
using E=sir::Expression;
using S=sir::Statement;
StringRef backend(sir::BackendKind kind) {
    switch(kind) {
    case sir::BackendKind::Fallback:return "fallback";
    case sir::BackendKind::OnnxRuntimeCPU:return "onnxruntime_cpu";
    case sir::BackendKind::OnnxRuntimeCUDA:return "onnxruntime_cuda";
    case sir::BackendKind::OnnxRuntimeTensorRT:return "onnxruntime_tensorrt";
    case sir::BackendKind::TensorRT:return "tensorrt";
    case sir::BackendKind::OpenVINO:return "openvino";
    case sir::BackendKind::LibTorch:return "libtorch";
    case sir::BackendKind::LlamaCpp:return "llamacpp";
    }
    return "unknown";
}
StringRef format(sir::ModelFormat kind) {
    switch(kind) {
    case sir::ModelFormat::Onnx:return "onnx";
    case sir::ModelFormat::TensorRTEngine:return "tensorrt_engine";
    case sir::ModelFormat::TorchScript:return "torchscript";
    case sir::ModelFormat::OpenVINOIR:return "openvino_ir";
    case sir::ModelFormat::GGUF:return "gguf";
    default:return "unknown";
    }
}
struct Generator {
    const sir::ProgramIR &p;
    OpBuilder b;
    OwningOpRef<ModuleOp> module;
    CodeBuilder c;
    struct Binding { Value pointer; Type storage; T type; int64_t extent; std::string composite; };
    std::map<std::string,ir::CompositeType> composites;
    std::map<std::string,sir::Variable> globals;
    std::vector<std::map<std::string,Binding>> scopes;
    std::map<std::string,ir::ModelOp> models;
    std::map<std::string,const sir::AffineKernel *> aotModels;
    Value aotWorkspace;
    std::map<std::string,RankedTensorType> tensors;
    std::map<std::string,ir::GreenAIContractOp> contracts;
    std::vector<std::map<std::string,Block *>> labels;
    std::vector<Block *> breaks,continues;
    LLVM::LLVMFuncOp function;
    bool invalid=false;
    Generator(MLIRContext &ctx,const sir::ProgramIR &program):p(program),b(&ctx),
        module(ModuleOp::create(b.getUnknownLoc())),c{b,*module,b.getUnknownLoc()} {
        (*module)->setAttr("llvm.target_triple",b.getStringAttr(llvm::sys::getDefaultTargetTriple()));
    }
    Location location(const sir::SourceRange &r) {
        return r.isKnown()?Location(FileLineColLoc::get(b.getContext(),r.begin.file,r.begin.line,r.begin.column)):b.getUnknownLoc();
    }
    Type type(T t,const std::string &identity="") {
        switch(t) {
        case T::Int32:case T::Bool:return b.getI32Type();
        case T::Float64:return b.getF64Type();
        case T::String:return c.ptr();
        case T::Void:return c.voidTy();
        case T::Composite: {
            auto ct=composites.at(identity); SmallVector<Type> fields;
            if(ct.getKind()=="slice") fields={c.ptr(),b.getI64Type()};
            else { if(ct.getKind()!="record") fields.push_back(b.getI32Type()); for(auto field:ct.getFields()) fields.push_back(cast<TypeAttr>(field).getValue()); }
            return LLVM::LLVMStructType::getLiteral(b.getContext(),fields);
        }
        }
        return {};
    }
    Type element(sir::ElementType t) {
        switch(t) {
        case sir::ElementType::Float32:return b.getF32Type();
        case sir::ElementType::Float16:return b.getF16Type();
        case sir::ElementType::BFloat16:return b.getBF16Type();
        case sir::ElementType::Int4:return b.getIntegerType(4);
        case sir::ElementType::Int8:return b.getI8Type();
        case sir::ElementType::UInt8:
            return b.getI8Type();
        case sir::ElementType::Int32:return b.getI32Type();
        case sir::ElementType::Int64:
            return b.getI64Type();
        case sir::ElementType::Bool:
            return b.getI1Type();
        default:return {};
        }
    }
    RankedTensorType tensorType(const sir::TensorShape &s,sir::ElementType e) {
        auto t=element(e); return t?RankedTensorType::get(s.dims,t):RankedTensorType();
    }
    Type storage(const sir::Variable &v) { return v.extent?Type(LLVM::LLVMArrayType::get(type(v.type,v.composite),v.extent)):type(v.type,v.composite); }
    Type tensorStorage(RankedTensorType t) { return LLVM::LLVMArrayType::get(t.getElementType(),t.getNumElements()); }
    template<class Op> Op op(TypeRange results,ValueRange args,ArrayRef<NamedAttribute> attrs) {
        OperationState state(c.loc,Op::getOperationName()); state.addTypes(results); state.addOperands(args); state.addAttributes(attrs);
        return cast<Op>(b.create(state));
    }
    NamedAttribute attr(StringRef name,Attribute value) { return b.getNamedAttr(name,value); }
    Value zero(Type t) { return b.create<LLVM::ZeroOp>(c.loc,t); }
    void global(StringRef name,Type t) {
        OpBuilder::InsertionGuard guard(b); b.setInsertionPointToEnd(module->getBody());
        auto g=b.create<LLVM::GlobalOp>(c.loc,t,false,LLVM::Linkage::Internal,name,Attribute());
        auto *entry=new Block; g.getInitializerRegion().push_back(entry); b.setInsertionPointToStart(entry);
        b.create<LLVM::ReturnOp>(c.loc,zero(t));
    }
    LLVM::LLVMFuncOp ensureStdinGetc() {
        if (auto existing = module->lookupSymbol<LLVM::LLVMFuncOp>("__sh_stdin_getc"))
            return existing;
        constexpr int64_t kBufSize = 65536;
        auto bufTy = LLVM::LLVMArrayType::get(b.getI8Type(), kBufSize);
        if (!module->lookupSymbol("__sh_stdin_buf")) {
            global("__sh_stdin_buf", bufTy);
            global("__sh_stdin_pos", b.getI32Type());
            global("__sh_stdin_len", b.getI32Type());
        }
        OpBuilder::InsertionGuard guard(b);
        b.setInsertionPointToEnd(module->getBody());
        auto fn = b.create<LLVM::LLVMFuncOp>(c.loc, "__sh_stdin_getc",
                                             LLVM::LLVMFunctionType::get(b.getI32Type(), {}, false),
                                             LLVM::Linkage::Internal);
        auto *entry = c.entryBlock(fn);
        auto *hit = new Block, *refill = new Block, *eof = new Block, *ok = new Block;
        fn.getBody().push_back(hit);
        fn.getBody().push_back(refill);
        fn.getBody().push_back(eof);
        fn.getBody().push_back(ok);

        auto bufGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdin_buf");
        auto posGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdin_pos");
        auto lenGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdin_len");

        b.setInsertionPointToStart(entry);
        Value posPtr = b.create<LLVM::AddressOfOp>(c.loc, posGv);
        Value lenPtr = b.create<LLVM::AddressOfOp>(c.loc, lenGv);
        Value pos = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), posPtr);
        Value len = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), lenPtr);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::slt, pos, len), hit, refill);

        b.setInsertionPointToStart(hit);
        Value bufPtr = b.create<LLVM::AddressOfOp>(c.loc, bufGv);
        Value bytePtr = c.gep(bufTy, bufPtr, ArrayRef<LLVM::GEPArg>{0, pos});
        Value ch = b.create<LLVM::LoadOp>(c.loc, b.getI8Type(), bytePtr);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::AddOp>(c.loc, pos, c.integer(1)), posPtr);
        b.create<LLVM::ReturnOp>(c.loc, Value(b.create<LLVM::ZExtOp>(c.loc, b.getI32Type(), ch)));

        b.setInsertionPointToStart(refill);
        Value bufBase = b.create<LLVM::AddressOfOp>(c.loc, bufGv);
        Value nRead =
            c.call("read", b.getI64Type(), {c.integer(0), bufBase, c.integer(kBufSize, 64)})
                .getResult();
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sle, nRead, c.integer(0, 64)),
            eof, ok);

        b.setInsertionPointToStart(eof);
        b.create<LLVM::ReturnOp>(c.loc, c.integer(-1));

        b.setInsertionPointToStart(ok);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::TruncOp>(c.loc, b.getI32Type(), nRead),
                                lenPtr);
        b.create<LLVM::StoreOp>(c.loc, c.integer(1), posPtr);
        Value firstCh = b.create<LLVM::LoadOp>(c.loc, b.getI8Type(), bufBase);
        b.create<LLVM::ReturnOp>(c.loc,
                                 Value(b.create<LLVM::ZExtOp>(c.loc, b.getI32Type(), firstCh)));
        return fn;
    }
    LLVM::LLVMFuncOp ensureFastReadI32() {
        if (auto existing = module->lookupSymbol<LLVM::LLVMFuncOp>("__sh_read_i32"))
            return existing;
        auto getcFn = ensureStdinGetc();
        OpBuilder::InsertionGuard guard(b);
        b.setInsertionPointToEnd(module->getBody());
        auto fn = b.create<LLVM::LLVMFuncOp>(
            c.loc, "__sh_read_i32",
            LLVM::LLVMFunctionType::get(b.getI32Type(), {b.getI32Type()}, false),
            LLVM::Linkage::Internal);
        auto *entry = c.entryBlock(fn);
        Value defArg = entry->getArgument(0);
        auto *wsLoop = new Block, *wsCheck = new Block, *eof = new Block;
        auto *signCheck = new Block, *signAdv = new Block, *digLoop = new Block;
        auto *digBody = new Block, *done = new Block;
        for (Block *bb : {wsLoop, wsCheck, eof, signCheck, signAdv, digLoop, digBody, done})
            fn.getBody().push_back(bb);

        b.setInsertionPointToStart(entry);
        Value cSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value negSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI1Type(), c.integer(1, 64));
        Value accSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value cntSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        b.create<LLVM::StoreOp>(c.loc, c.integer(0, 1), negSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0), accSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0), cntSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, wsLoop);

        b.setInsertionPointToStart(wsLoop);
        Value chWs = b.create<LLVM::CallOp>(c.loc, getcFn, ValueRange{}).getResult();
        b.create<LLVM::StoreOp>(c.loc, chWs, cSlot);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::slt, chWs, c.integer(0)), eof,
            wsCheck);

        b.setInsertionPointToStart(eof);
        b.create<LLVM::ReturnOp>(c.loc, defArg);

        b.setInsertionPointToStart(wsCheck);
        Value chChk = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), cSlot);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sle, chChk, c.integer(32)),
            wsLoop, signCheck);

        b.setInsertionPointToStart(signCheck);
        Value chSgn = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), cSlot);
        Value isMinus =
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::eq, chSgn, c.integer(45));
        Value isPlus = b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::eq, chSgn, c.integer(43));
        b.create<LLVM::StoreOp>(c.loc, isMinus, negSlot);
        b.create<LLVM::CondBrOp>(c.loc, b.create<LLVM::OrOp>(c.loc, isMinus, isPlus), signAdv,
                                 digLoop);

        b.setInsertionPointToStart(signAdv);
        Value chAfter = b.create<LLVM::CallOp>(c.loc, getcFn, ValueRange{}).getResult();
        b.create<LLVM::StoreOp>(c.loc, chAfter, cSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, digLoop);

        b.setInsertionPointToStart(digLoop);
        Value chCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), cSlot);
        Value dig = b.create<LLVM::SubOp>(c.loc, chCur, c.integer(48));
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, dig, c.integer(10)),
            digBody, done);

        b.setInsertionPointToStart(digBody);
        Value accCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), accSlot);
        Value accNext =
            b.create<LLVM::AddOp>(c.loc, b.create<LLVM::MulOp>(c.loc, accCur, c.integer(10)), dig);
        b.create<LLVM::StoreOp>(c.loc, accNext, accSlot);
        Value cntCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), cntSlot);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::AddOp>(c.loc, cntCur, c.integer(1)), cntSlot);
        Value chNext = b.create<LLVM::CallOp>(c.loc, getcFn, ValueRange{}).getResult();
        b.create<LLVM::StoreOp>(c.loc, chNext, cSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, digLoop);

        b.setInsertionPointToStart(done);
        Value cntFin = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), cntSlot);
        Value hasDigs =
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sgt, cntFin, c.integer(0));
        Value accFin = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), accSlot);
        Value isNegFin = b.create<LLVM::LoadOp>(c.loc, b.getI1Type(), negSlot);
        Value negAcc = b.create<LLVM::SubOp>(c.loc, c.integer(0), accFin);
        Value signedVal = b.create<LLVM::SelectOp>(c.loc, isNegFin, negAcc, accFin);
        b.create<LLVM::ReturnOp>(
            c.loc, Value(b.create<LLVM::SelectOp>(c.loc, hasDigs, signedVal, defArg)));
        return fn;
    }
    LLVM::LLVMFuncOp ensureFastReadF64() {
        if (auto existing = module->lookupSymbol<LLVM::LLVMFuncOp>("__sh_read_f64"))
            return existing;
        auto getcFn = ensureStdinGetc();
        OpBuilder::InsertionGuard guard(b);
        auto pow10Ty = LLVM::LLVMArrayType::get(b.getF64Type(), 10);
        auto pow10Gv = module->lookupSymbol<LLVM::GlobalOp>("__sh_pow10_table");
        if (!pow10Gv) {
            b.setInsertionPointToEnd(module->getBody());
            SmallVector<double> p10{1.0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9};
            auto dense = DenseElementsAttr::get(RankedTensorType::get({10}, b.getF64Type()),
                                                ArrayRef<double>(p10));
            pow10Gv = b.create<LLVM::GlobalOp>(c.loc, pow10Ty, true, LLVM::Linkage::Private,
                                               "__sh_pow10_table", dense);
        }

        b.setInsertionPointToEnd(module->getBody());
        auto fnType = LLVM::LLVMFunctionType::get(b.getF64Type(), {b.getF64Type()}, false);
        auto slowFn = b.create<LLVM::LLVMFuncOp>(c.loc, "__sh_read_f64_slow", fnType,
                                                 LLVM::Linkage::Internal);
        auto *entry = c.entryBlock(slowFn);
        Value defArg = entry->getArgument(0);
        auto *wsLoop = new Block, *wsCheck = new Block, *eof = new Block;
        auto *signCheck = new Block, *signAdv = new Block, *parseLoop = new Block;
        auto *bufStore = new Block, *bufOverflow = new Block, *charDispatch = new Block;
        auto *digitBb = new Block, *fracInc = new Block, *nonDigit = new Block;
        auto *dotBb = new Block, *otherChar = new Block, *nextChar = new Block;
        auto *finishCheck = new Block, *fastPath = new Block, *strtodBb = new Block;
        for (Block *bb : {wsLoop, wsCheck, eof, signCheck, signAdv, parseLoop, bufStore,
                          bufOverflow, charDispatch, digitBb, fracInc, nonDigit, dotBb, otherChar,
                          nextChar, finishCheck, fastPath, strtodBb})
            slowFn.getBody().push_back(bb);

        auto bufArrTy = LLVM::LLVMArrayType::get(b.getI8Type(), 64);
        b.setInsertionPointToStart(entry);
        Value cSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value negSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI1Type(), c.integer(1, 64));
        Value mantSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI64Type(), c.integer(1, 64));
        Value sigSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value totSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value fracSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value inFracSlot =
            b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI1Type(), c.integer(1, 64));
        Value fbSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI1Type(), c.integer(1, 64));
        Value lenSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value bufSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), bufArrTy, c.integer(1, 64));
        b.create<LLVM::StoreOp>(c.loc, c.integer(0, 1), negSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0, 64), mantSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0), sigSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0), totSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0), fracSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0, 1), inFracSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0, 1), fbSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0), lenSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, wsLoop);

        b.setInsertionPointToStart(wsLoop);
        Value chWs = b.create<LLVM::CallOp>(c.loc, getcFn, ValueRange{}).getResult();
        b.create<LLVM::StoreOp>(c.loc, chWs, cSlot);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::slt, chWs, c.integer(0)), eof,
            wsCheck);

        b.setInsertionPointToStart(eof);
        b.create<LLVM::ReturnOp>(c.loc, defArg);

        b.setInsertionPointToStart(wsCheck);
        Value chChk = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), cSlot);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sle, chChk, c.integer(32)),
            wsLoop, signCheck);

        b.setInsertionPointToStart(signCheck);
        Value chSgn = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), cSlot);
        Value isMinus =
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::eq, chSgn, c.integer(45));
        Value isPlus = b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::eq, chSgn, c.integer(43));
        b.create<LLVM::StoreOp>(c.loc, isMinus, negSlot);
        b.create<LLVM::CondBrOp>(c.loc, b.create<LLVM::OrOp>(c.loc, isMinus, isPlus), signAdv,
                                 parseLoop);

        b.setInsertionPointToStart(signAdv);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::TruncOp>(c.loc, b.getI8Type(), chSgn),
                                c.gep(bufArrTy, bufSlot, ArrayRef<LLVM::GEPArg>{0, 0}));
        b.create<LLVM::StoreOp>(c.loc, c.integer(1), lenSlot);
        Value chAfter = b.create<LLVM::CallOp>(c.loc, getcFn, ValueRange{}).getResult();
        b.create<LLVM::StoreOp>(c.loc, chAfter, cSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, parseLoop);

        b.setInsertionPointToStart(parseLoop);
        Value chCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), cSlot);
        Value isDelim =
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sle, chCur, c.integer(32));
        Value lenCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), lenSlot);
        b.create<LLVM::CondBrOp>(c.loc, isDelim, finishCheck, bufStore);

        b.setInsertionPointToStart(bufStore);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::slt, lenCur, c.integer(62)),
            charDispatch, bufOverflow);

        b.setInsertionPointToStart(bufOverflow);
        b.create<LLVM::StoreOp>(c.loc, c.integer(1, 1), fbSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, nextChar);

        b.setInsertionPointToStart(charDispatch);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::TruncOp>(c.loc, b.getI8Type(), chCur),
                                c.gep(bufArrTy, bufSlot, ArrayRef<LLVM::GEPArg>{0, lenCur}));
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::AddOp>(c.loc, lenCur, c.integer(1)), lenSlot);
        Value dig = b.create<LLVM::SubOp>(c.loc, chCur, c.integer(48));
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, dig, c.integer(10)),
            digitBb, nonDigit);

        b.setInsertionPointToStart(digitBb);
        Value totCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), totSlot);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::AddOp>(c.loc, totCur, c.integer(1)), totSlot);
        Value d64 = b.create<LLVM::ZExtOp>(c.loc, b.getI64Type(), dig);
        Value mantCur = b.create<LLVM::LoadOp>(c.loc, b.getI64Type(), mantSlot);
        Value sigCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), sigSlot);
        Value incSig = b.create<LLVM::OrOp>(
            c.loc,
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, mantCur, c.integer(0, 64)),
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, d64, c.integer(0, 64)));
        Value sigNext = b.create<LLVM::SelectOp>(
            c.loc, incSig, b.create<LLVM::AddOp>(c.loc, sigCur, c.integer(1)), sigCur);
        b.create<LLVM::StoreOp>(c.loc, sigNext, sigSlot);
        Value sigFits =
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sle, sigNext, c.integer(18));
        Value mantMul = b.create<LLVM::AddOp>(
            c.loc, b.create<LLVM::MulOp>(c.loc, mantCur, c.integer(10, 64)), d64);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::SelectOp>(c.loc, sigFits, mantMul, mantCur),
                                mantSlot);
        Value inFrac = b.create<LLVM::LoadOp>(c.loc, b.getI1Type(), inFracSlot);
        b.create<LLVM::CondBrOp>(c.loc, inFrac, fracInc, nextChar);

        b.setInsertionPointToStart(fracInc);
        Value fracCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), fracSlot);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::AddOp>(c.loc, fracCur, c.integer(1)),
                                fracSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, nextChar);

        b.setInsertionPointToStart(nonDigit);
        Value isDot = b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::eq, chCur, c.integer(46));
        Value alreadyFrac = b.create<LLVM::LoadOp>(c.loc, b.getI1Type(), inFracSlot);
        Value notFrac = b.create<LLVM::XOrOp>(c.loc, alreadyFrac, c.integer(1, 1));
        b.create<LLVM::CondBrOp>(c.loc, b.create<LLVM::AndOp>(c.loc, isDot, notFrac), dotBb,
                                 otherChar);

        b.setInsertionPointToStart(dotBb);
        b.create<LLVM::StoreOp>(c.loc, c.integer(1, 1), inFracSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, nextChar);

        b.setInsertionPointToStart(otherChar);
        b.create<LLVM::StoreOp>(c.loc, c.integer(1, 1), fbSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, nextChar);

        b.setInsertionPointToStart(nextChar);
        Value chNxt = b.create<LLVM::CallOp>(c.loc, getcFn, ValueRange{}).getResult();
        b.create<LLVM::StoreOp>(c.loc, chNxt, cSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, parseLoop);

        b.setInsertionPointToStart(finishCheck);
        Value fb = b.create<LLVM::LoadOp>(c.loc, b.getI1Type(), fbSlot);
        Value notFb = b.create<LLVM::XOrOp>(c.loc, fb, c.integer(1, 1));
        Value totFin = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), totSlot);
        Value sigFin = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), sigSlot);
        Value fracFin = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), fracSlot);
        Value ok1 = b.create<LLVM::AndOp>(
            c.loc, notFb,
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sgt, totFin, c.integer(0)));
        Value ok2 = b.create<LLVM::AndOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sle, sigFin, c.integer(15)),
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sle, fracFin, c.integer(9)));
        b.create<LLVM::CondBrOp>(c.loc, b.create<LLVM::AndOp>(c.loc, ok1, ok2), fastPath, strtodBb);

        b.setInsertionPointToStart(fastPath);
        Value mantFin = b.create<LLVM::LoadOp>(c.loc, b.getI64Type(), mantSlot);
        Value fpMant = b.create<LLVM::UIToFPOp>(c.loc, b.getF64Type(), mantFin);
        Value p10Addr = b.create<LLVM::AddressOfOp>(c.loc, pow10Gv);
        Value scale = b.create<LLVM::LoadOp>(
            c.loc, b.getF64Type(), c.gep(pow10Ty, p10Addr, ArrayRef<LLVM::GEPArg>{0, fracFin}));
        Value scaled = b.create<LLVM::FDivOp>(c.loc, fpMant, scale);
        Value negFin = b.create<LLVM::LoadOp>(c.loc, b.getI1Type(), negSlot);
        Value negScaled = b.create<LLVM::FNegOp>(c.loc, scaled);
        b.create<LLVM::ReturnOp>(c.loc,
                                 Value(b.create<LLVM::SelectOp>(c.loc, negFin, negScaled, scaled)));

        b.setInsertionPointToStart(strtodBb);
        Value lenFin = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), lenSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0, 8),
                                c.gep(bufArrTy, bufSlot, ArrayRef<LLVM::GEPArg>{0, lenFin}));
        Value bufBase = c.gep(bufArrTy, bufSlot, ArrayRef<LLVM::GEPArg>{0, 0});
        Value strtodRes = c.call("strtod", b.getF64Type(), {bufBase, zero(c.ptr())}).getResult();
        Value hasAny =
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sgt, lenFin, c.integer(0));
        b.create<LLVM::ReturnOp>(c.loc,
                                 Value(b.create<LLVM::SelectOp>(c.loc, hasAny, strtodRes, defArg)));

        // Fast inline wrapper for 1- or 2-digit non-negative integers in stdin buffer.
        b.setInsertionPointToEnd(module->getBody());
        auto readerFn =
            b.create<LLVM::LLVMFuncOp>(c.loc, "__sh_read_f64", fnType, LLVM::Linkage::Internal);
        auto *fEntry = c.entryBlock(readerFn);
        Value fDef = fEntry->getArgument(0);
        auto *fDig0 = new Block, *fDig1 = new Block, *fDig2 = new Block;
        auto *fAcc1 = new Block, *fAcc2 = new Block, *fSlow = new Block;
        for (Block *bb : {fDig0, fDig1, fDig2, fAcc1, fAcc2, fSlow})
            readerFn.getBody().push_back(bb);

        auto stdinBufTy = LLVM::LLVMArrayType::get(b.getI8Type(), 65536);
        auto stdinBufGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdin_buf");
        auto stdinPosGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdin_pos");
        auto stdinLenGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdin_len");

        b.setInsertionPointToStart(fEntry);
        Value sPosPtr = b.create<LLVM::AddressOfOp>(c.loc, stdinPosGv);
        Value sLenPtr = b.create<LLVM::AddressOfOp>(c.loc, stdinLenGv);
        Value sBufPtr = b.create<LLVM::AddressOfOp>(c.loc, stdinBufGv);
        Value pos0 = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), sPosPtr);
        Value end0 = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), sLenPtr);
        Value avail = b.create<LLVM::SubOp>(c.loc, end0, pos0);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sge, avail, c.integer(3)),
            fDig0, fSlow);

        auto loadByte = [&](Value idx) -> Value {
            Value p = c.gep(stdinBufTy, sBufPtr, ArrayRef<LLVM::GEPArg>{0, idx});
            return b.create<LLVM::ZExtOp>(c.loc, b.getI32Type(),
                                          b.create<LLVM::LoadOp>(c.loc, b.getI8Type(), p));
        };

        b.setInsertionPointToStart(fDig0);
        Value b0 = loadByte(pos0);
        Value d0 = b.create<LLVM::SubOp>(c.loc, b0, c.integer('0'));
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, d0, c.integer(10)),
            fDig1, fSlow);

        b.setInsertionPointToStart(fDig1);
        Value b1 = loadByte(b.create<LLVM::AddOp>(c.loc, pos0, c.integer(1)));
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ule, b1, c.integer(32)),
            fAcc1, fDig2);

        b.setInsertionPointToStart(fAcc1);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::AddOp>(c.loc, pos0, c.integer(2)), sPosPtr);
        b.create<LLVM::ReturnOp>(c.loc, Value(b.create<LLVM::UIToFPOp>(c.loc, b.getF64Type(), d0)));

        b.setInsertionPointToStart(fDig2);
        Value d1 = b.create<LLVM::SubOp>(c.loc, b1, c.integer('0'));
        Value b2 = loadByte(b.create<LLVM::AddOp>(c.loc, pos0, c.integer(2)));
        Value okTwo = b.create<LLVM::AndOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, d1, c.integer(10)),
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ule, b2, c.integer(32)));
        b.create<LLVM::CondBrOp>(c.loc, okTwo, fAcc2, fSlow);

        b.setInsertionPointToStart(fAcc2);
        Value val2 =
            b.create<LLVM::AddOp>(c.loc, b.create<LLVM::MulOp>(c.loc, d0, c.integer(10)), d1);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::AddOp>(c.loc, pos0, c.integer(3)), sPosPtr);
        b.create<LLVM::ReturnOp>(c.loc,
                                 Value(b.create<LLVM::UIToFPOp>(c.loc, b.getF64Type(), val2)));

        b.setInsertionPointToStart(fSlow);
        Value slowVal = b.create<LLVM::CallOp>(c.loc, slowFn, ValueRange{fDef}).getResult();
        b.create<LLVM::ReturnOp>(c.loc, slowVal);
        return readerFn;
    }
    LLVM::LLVMFuncOp ensureFlushStdout() {
        if (auto existing = module->lookupSymbol<LLVM::LLVMFuncOp>("__sh_flush_stdout"))
            return existing;
        constexpr int64_t kStdoutBufSize = 4096;
        auto bufTy = LLVM::LLVMArrayType::get(b.getI8Type(), kStdoutBufSize);
        if (!module->lookupSymbol("__sh_stdout_buf")) {
            global("__sh_stdout_buf", bufTy);
            global("__sh_stdout_pos", b.getI32Type());
        }
        OpBuilder::InsertionGuard guard(b);
        b.setInsertionPointToEnd(module->getBody());
        auto fn = b.create<LLVM::LLVMFuncOp>(c.loc, "__sh_flush_stdout",
                                             LLVM::LLVMFunctionType::get(c.voidTy(), {}, false),
                                             LLVM::Linkage::Internal);
        auto *entry = c.entryBlock(fn);
        auto *flushBody = new Block, *loopCond = new Block, *loopBody = new Block;
        auto *loopDone = new Block, *done = new Block;
        for (Block *bb : {flushBody, loopCond, loopBody, loopDone, done})
            fn.getBody().push_back(bb);

        auto bufGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdout_buf");
        auto posGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdout_pos");

        b.setInsertionPointToStart(entry);
        Value writtenSlot =
            b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI64Type(), c.integer(1, 64));
        Value posPtr = b.create<LLVM::AddressOfOp>(c.loc, posGv);
        Value pos = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), posPtr);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sgt, pos, c.integer(0)),
            flushBody, done);

        b.setInsertionPointToStart(flushBody);
        c.call("fflush", b.getI32Type(), {zero(c.ptr())});
        Value pos64 = b.create<LLVM::SExtOp>(c.loc, b.getI64Type(), pos);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0, 64), writtenSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, loopCond);

        b.setInsertionPointToStart(loopCond);
        Value written = b.create<LLVM::LoadOp>(c.loc, b.getI64Type(), writtenSlot);
        Value rem = b.create<LLVM::SubOp>(c.loc, pos64, written);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sgt, rem, c.integer(0, 64)),
            loopBody, loopDone);

        b.setInsertionPointToStart(loopBody);
        Value bufPtr = b.create<LLVM::AddressOfOp>(c.loc, bufGv);
        Value ptr = c.gep(bufTy, bufPtr, ArrayRef<LLVM::GEPArg>{0, written});
        Value nw = c.call("write", b.getI64Type(), {c.integer(1), ptr, rem}).getResult();
        Value nextWritten = b.create<LLVM::AddOp>(c.loc, written, nw);
        b.create<LLVM::StoreOp>(c.loc, nextWritten, writtenSlot);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sgt, nw, c.integer(0, 64)),
            loopCond, loopDone);

        b.setInsertionPointToStart(loopDone);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0), posPtr);
        b.create<LLVM::ReturnOp>(c.loc, ValueRange{});

        b.setInsertionPointToStart(done);
        b.create<LLVM::ReturnOp>(c.loc, ValueRange{});
        return fn;
    }
    LLVM::LLVMFuncOp ensureFastPrintI32() {
        if (auto existing = module->lookupSymbol<LLVM::LLVMFuncOp>("__sh_print_i32"))
            return existing;
        auto flushFn = ensureFlushStdout();
        OpBuilder::InsertionGuard guard(b);
        b.setInsertionPointToEnd(module->getBody());
        auto fn = b.create<LLVM::LLVMFuncOp>(
            c.loc, "__sh_print_i32",
            LLVM::LLVMFunctionType::get(c.voidTy(), {b.getI32Type(), b.getI32Type()}, false),
            LLVM::Linkage::Internal);
        auto *entry = c.entryBlock(fn);
        Value valArg = entry->getArgument(0), sepArg = entry->getArgument(1);
        auto *doFlush = new Block, *afterFlush = new Block;
        auto *digLoop = new Block, *copyLoop = new Block, *done = new Block;
        for (Block *bb : {doFlush, afterFlush, digLoop, copyLoop, done})
            fn.getBody().push_back(bb);

        auto bufTy = LLVM::LLVMArrayType::get(b.getI8Type(), 4096);
        auto tmpTy = LLVM::LLVMArrayType::get(b.getI8Type(), 16);
        auto bufGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdout_buf");
        auto posGv = module->lookupSymbol<LLVM::GlobalOp>("__sh_stdout_pos");

        b.setInsertionPointToStart(entry);
        Value tmp = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), tmpTy, c.integer(1, 64));
        Value magSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI64Type(), c.integer(1, 64));
        Value dlenSlot = b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value outPosSlot =
            b.create<LLVM::AllocaOp>(c.loc, c.ptr(), b.getI32Type(), c.integer(1, 64));
        Value posPtr = b.create<LLVM::AddressOfOp>(c.loc, posGv);
        Value pos0 = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), posPtr);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sgt, pos0, c.integer(4060)),
            doFlush, afterFlush);

        b.setInsertionPointToStart(doFlush);
        b.create<LLVM::CallOp>(c.loc, flushFn, ValueRange{});
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, afterFlush);

        b.setInsertionPointToStart(afterFlush);
        Value posCur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), posPtr);
        Value bufPtr = b.create<LLVM::AddressOfOp>(c.loc, bufGv);
        Value val64 = b.create<LLVM::SExtOp>(c.loc, b.getI64Type(), valArg);
        Value isNeg =
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::slt, val64, c.integer(0, 64));
        Value negV = b.create<LLVM::SubOp>(c.loc, c.integer(0, 64), val64);
        Value mag0 = b.create<LLVM::SelectOp>(c.loc, isNeg, negV, val64);
        b.create<LLVM::StoreOp>(c.loc, c.integer(45, 8),
                                c.gep(bufTy, bufPtr, ArrayRef<LLVM::GEPArg>{0, posCur}));
        Value startPos = b.create<LLVM::AddOp>(
            c.loc, posCur, b.create<LLVM::ZExtOp>(c.loc, b.getI32Type(), isNeg));
        b.create<LLVM::StoreOp>(c.loc, mag0, magSlot);
        b.create<LLVM::StoreOp>(c.loc, c.integer(0), dlenSlot);
        b.create<LLVM::StoreOp>(c.loc, startPos, outPosSlot);
        b.create<LLVM::BrOp>(c.loc, ValueRange{}, digLoop);

        b.setInsertionPointToStart(digLoop);
        Value mag = b.create<LLVM::LoadOp>(c.loc, b.getI64Type(), magSlot);
        Value dlen = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), dlenSlot);
        Value rem10 = b.create<LLVM::URemOp>(c.loc, mag, c.integer(10, 64));
        Value chDig = b.create<LLVM::AddOp>(
            c.loc, b.create<LLVM::TruncOp>(c.loc, b.getI8Type(), rem10), c.integer(48, 8));
        b.create<LLVM::StoreOp>(c.loc, chDig, c.gep(tmpTy, tmp, ArrayRef<LLVM::GEPArg>{0, dlen}));
        Value magNext = b.create<LLVM::UDivOp>(c.loc, mag, c.integer(10, 64));
        Value dlenNext = b.create<LLVM::AddOp>(c.loc, dlen, c.integer(1));
        b.create<LLVM::StoreOp>(c.loc, magNext, magSlot);
        b.create<LLVM::StoreOp>(c.loc, dlenNext, dlenSlot);
        b.create<LLVM::CondBrOp>(
            c.loc,
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, magNext, c.integer(0, 64)),
            digLoop, copyLoop);

        b.setInsertionPointToStart(copyLoop);
        Value remIdx = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), dlenSlot);
        Value revIdx = b.create<LLVM::SubOp>(c.loc, remIdx, c.integer(1));
        Value outPos = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), outPosSlot);
        Value dch = b.create<LLVM::LoadOp>(c.loc, b.getI8Type(),
                                           c.gep(tmpTy, tmp, ArrayRef<LLVM::GEPArg>{0, revIdx}));
        b.create<LLVM::StoreOp>(c.loc, dch,
                                c.gep(bufTy, bufPtr, ArrayRef<LLVM::GEPArg>{0, outPos}));
        Value outNext = b.create<LLVM::AddOp>(c.loc, outPos, c.integer(1));
        b.create<LLVM::StoreOp>(c.loc, revIdx, dlenSlot);
        b.create<LLVM::StoreOp>(c.loc, outNext, outPosSlot);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::sgt, revIdx, c.integer(0)),
            copyLoop, done);

        b.setInsertionPointToStart(done);
        Value finPos = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), outPosSlot);
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::TruncOp>(c.loc, b.getI8Type(), sepArg),
                                c.gep(bufTy, bufPtr, ArrayRef<LLVM::GEPArg>{0, finPos}));
        b.create<LLVM::StoreOp>(c.loc, b.create<LLVM::AddOp>(c.loc, finPos, c.integer(1)), posPtr);
        b.create<LLVM::ReturnOp>(c.loc, ValueRange{});
        return fn;
    }
    void flushStdoutIfBuffered() {
        if (!targetTriple(*module).isOSWindows())
            b.create<LLVM::CallOp>(c.loc, ensureFlushStdout(), ValueRange{});
    }
    Binding lookup(StringRef name) {
        for(auto it=scopes.rbegin();it!=scopes.rend();++it) { auto found=it->find(name.str()); if(found!=it->end()) return found->second; }
        const auto &v=globals.at(name.str());
        return {b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>(name)),storage(v),v.type,v.extent,v.composite};
    }
    Block *block() { auto *result=new Block; function.getBody().push_back(result); return result; }
    bool terminated() { auto *at=b.getInsertionBlock(); return !at->empty()&&at->back().hasTrait<OpTrait::IsTerminator>(); }
    void branch(Block *to) { if(!terminated()) b.create<LLVM::BrOp>(c.loc,ValueRange{},to); }
    Value boolValue(Value v) { return b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,v,c.integer(0)); }
    Value boolean(Value v) { return b.create<LLVM::ZExtOp>(c.loc,b.getI32Type(),v); }
    void failureIf(Value condition,StringRef code,StringRef text) {
        Block *bad=block(),*next=block(); b.create<LLVM::CondBrOp>(c.loc,condition,bad,next);
        b.setInsertionPointToStart(bad); c.failureBody(code,text); b.setInsertionPointToStart(next);
    }
    void tensorReady(const std::string &name) {
        auto ptr=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_ready_"+name));
        auto ready=b.create<LLVM::LoadOp>(c.loc,b.getI1Type(),ptr);
        failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,ready,zero(b.getI1Type())),"SHD7004","tensor declaration has not executed");
    }
    bool isHeapTensor(const std::string &name) const {
        auto it = tensors.find(name);
        return it != tensors.end() && it->second.getNumElements() > 65536;
    }
    Value tensorDataPtr(const std::string &name) {
        auto addr = b.create<LLVM::AddressOfOp>(
            c.loc, module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_" + name));
        if (isHeapTensor(name))
            return b.create<LLVM::LoadOp>(c.loc, c.ptr(), addr);
        return addr;
    }
    Value pointer(const E &e) {
        if(e.kind==E::Kind::TensorIndex) {
            auto index=expr(e.operands[0]); auto tensor=tensors.at(e.name);
            tensorReady(e.name);
            failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::uge,index,c.integer(tensor.getNumElements())),"SHD7002","tensor index is outside bounds");
            if (isHeapTensor(e.name)) {
                auto base = tensorDataPtr(e.name);
                return c.gep(b.getF32Type(), base, ArrayRef<LLVM::GEPArg>{index});
            }
            auto ptr=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_"+e.name));
            return c.gep(tensorStorage(tensor),ptr,ArrayRef<LLVM::GEPArg>{0,index});
        }
        // Index evaluation precedes variable access, matching the reference backend.
        Value index; if(e.kind==E::Kind::Index) index=expr(e.operands[0]);
        auto v=lookup(e.name); if(e.kind==E::Kind::Variable) return v.pointer;
        Value negative=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,index,c.integer(0));
        Value high=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sge,index,c.integer(v.extent));
        failureIf(b.create<LLVM::OrOp>(c.loc,negative,high),"SHD7002","array index is outside declared bounds");
        return c.gep(v.storage,v.pointer,ArrayRef<LLVM::GEPArg>{0,index});
    }
    Value safeString(Value value) {
        auto isNull=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,value,zero(c.ptr()));
        return b.create<LLVM::SelectOp>(c.loc,isNull,c.string(""),value);
    }
    Value binary(const E &e,Value l,Value r) {
        T t=e.operands[0].type; int op=e.opcode;
        if(t==T::String) {
            auto compare=c.call("strcmp",b.getI32Type(),{safeString(l),safeString(r)}).getResult();
            return boolean(b.create<LLVM::ICmpOp>(c.loc,op==10?LLVM::ICmpPredicate::eq:LLVM::ICmpPredicate::ne,compare,c.integer(0)));
        }
        if(t==T::Float64) {
            if(op==1) return b.create<LLVM::FAddOp>(c.loc,l,r);
            if(op==2) return b.create<LLVM::FSubOp>(c.loc,l,r);
            if(op==3) return b.create<LLVM::FMulOp>(c.loc,l,r);
            if(op==4) {
                failureIf(b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::oeq,r,c.floating(0)),"SHD7001","float division by zero");
                return b.create<LLVM::FDivOp>(c.loc,l,r);
            }
            const LLVM::FCmpPredicate predicates[]={LLVM::FCmpPredicate::olt,LLVM::FCmpPredicate::ogt,
                LLVM::FCmpPredicate::ole,LLVM::FCmpPredicate::oge,LLVM::FCmpPredicate::oeq,LLVM::FCmpPredicate::une};
            return boolean(b.create<LLVM::FCmpOp>(c.loc,predicates[op-6],l,r));
        }
        if(op==1) return b.create<LLVM::AddOp>(c.loc,l,r);
        if(op==2) return b.create<LLVM::SubOp>(c.loc,l,r);
        if(op==3) return b.create<LLVM::MulOp>(c.loc,l,r);
        if(op==4||op==5) {
            auto z=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,r,c.integer(0));
            auto min=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,l,c.integer(INT32_MIN));
            auto neg=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,r,c.integer(-1));
            failureIf(b.create<LLVM::OrOp>(c.loc,z,b.create<LLVM::AndOp>(c.loc,min,neg)),"SHD7001","integer division/remainder domain error");
            return op==4?Value(b.create<LLVM::SDivOp>(c.loc,l,r)):Value(b.create<LLVM::SRemOp>(c.loc,l,r));
        }
        const LLVM::ICmpPredicate predicates[]={LLVM::ICmpPredicate::slt,LLVM::ICmpPredicate::sgt,
            LLVM::ICmpPredicate::sle,LLVM::ICmpPredicate::sge,LLVM::ICmpPredicate::eq,LLVM::ICmpPredicate::ne};
        return boolean(b.create<LLVM::ICmpOp>(c.loc,predicates[op-6],l,r));
    }
    Value expr(const E &e) {
        c.loc=location(e.source_range);
        switch(e.kind) {
        case E::Kind::Integer:case E::Kind::Boolean:return c.integer(e.integer);
        case E::Kind::Float:return c.floating(e.decimal);
        case E::Kind::String:return c.string(e.name);
        case E::Kind::Variable:case E::Kind::Index:return b.create<LLVM::LoadOp>(c.loc,type(e.type,e.composite),pointer(e));
        case E::Kind::Unary: {
            auto value=expr(e.operands[0]);
            return e.type==T::Float64?Value(b.create<LLVM::FNegOp>(c.loc,value)):Value(b.create<LLVM::SubOp>(c.loc,c.integer(0),value));
        }
        case E::Kind::Binary: {
            if (e.opcode == 12 || e.opcode == 13) {
                const Location loc = c.loc;
                Value lhsVal = expr(e.operands[0]);
                c.loc = loc;
                Value lhs = boolValue(lhsVal);
                Block *rhs = block();
                Block *merge = block();
                merge->addArgument(b.getI1Type(), loc);
                if (e.opcode == 13) {
                    b.create<LLVM::CondBrOp>(loc, lhs, rhs, ValueRange{}, merge,
                                             ValueRange{c.integer(0, 1)});
                } else {
                    b.create<LLVM::CondBrOp>(loc, lhs, merge, ValueRange{c.integer(1, 1)}, rhs,
                                             ValueRange{});
                }
                b.setInsertionPointToStart(rhs);
                Value rhsVal = expr(e.operands[1]);
                c.loc = loc;
                if (!terminated()) {
                    b.create<LLVM::BrOp>(loc, ValueRange{boolValue(rhsVal)}, merge);
                }
                b.setInsertionPointToStart(merge);
                return boolean(merge->getArgument(0));
            }
            auto l=expr(e.operands[0]); auto r=expr(e.operands[1]); return binary(e,l,r);
        }
        case E::Kind::Call: {
            SmallVector<Value> args; for(const auto &a:e.operands) args.push_back(expr(a));
            auto call=b.create<LLVM::CallOp>(c.loc,module->lookupSymbol<LLVM::LLVMFuncOp>(e.name),args);
            return call.getNumResults()?call.getResult():Value();
        }
        case E::Kind::Construct: {
            SmallVector<Value> fields; for(const auto &field:e.operands) fields.push_back(expr(field));
            auto value=op<ir::ValueOp>(TypeRange{composites.at(e.composite)},fields,{}).getResult();
            return b.create<UnrealizedConversionCastOp>(c.loc,TypeRange{type(e.type,e.composite)},ValueRange{value}).getResult(0);
        }
        case E::Kind::Project: {
            const auto &source=e.operands[0]; auto loaded=expr(source);
            auto ct = composites.at(source.composite);
            auto value =
                b.create<UnrealizedConversionCastOp>(c.loc, TypeRange{ct}, ValueRange{loaded})
                    .getResult(0);
            if (ct.getKind() == "slice" && e.integer == 1) {
                auto len64 = op<ir::ProjectOp>(TypeRange{b.getI64Type()}, ValueRange{value},
                                               {attr("index", b.getI64IntegerAttr(1))})
                                 .getResult();
                return b.create<LLVM::TruncOp>(c.loc, b.getI32Type(), len64);
            }
            return op<ir::ProjectOp>(TypeRange{type(e.type)},ValueRange{value},{attr("index",b.getI64IntegerAttr(e.integer))}).getResult();
        }
        case E::Kind::Slice: {
            auto offset=expr(e.operands[0]),length=expr(e.operands[1]); auto owner=lookup(e.name);
            Value offset64=b.create<LLVM::SExtOp>(c.loc,b.getI64Type(),offset),length64=b.create<LLVM::SExtOp>(c.loc,b.getI64Type(),length);
            auto negative=b.create<LLVM::OrOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,offset,c.integer(0)),b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,length,c.integer(0)));
            auto end=b.create<LLVM::AddOp>(c.loc,offset64,length64);
            auto high=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sgt,end,c.integer(owner.extent,64));
            failureIf(b.create<LLVM::OrOp>(c.loc,negative,high),"SHD7002","slice exceeds its owner array");
            auto pointer=c.gep(owner.storage,owner.pointer,ArrayRef<LLVM::GEPArg>{0,offset64});
            auto value=op<ir::ValueOp>(TypeRange{composites.at(e.composite)},ValueRange{pointer,length64},{}).getResult();
            return b.create<UnrealizedConversionCastOp>(c.loc,TypeRange{type(e.type,e.composite)},ValueRange{value}).getResult(0);
        }
        case E::Kind::SliceIndex: {
            auto index=expr(e.operands[0]); auto owner=lookup(e.name); auto ct=composites.at(owner.composite);
            auto loaded=b.create<LLVM::LoadOp>(c.loc,owner.storage,owner.pointer);
            auto value=b.create<UnrealizedConversionCastOp>(c.loc,TypeRange{ct},ValueRange{loaded}).getResult(0);
            auto pointer=op<ir::ProjectOp>(TypeRange{c.ptr()},ValueRange{value},{attr("index",b.getI64IntegerAttr(0))}).getResult();
            auto length=op<ir::ProjectOp>(TypeRange{b.getI64Type()},ValueRange{value},{attr("index",b.getI64IntegerAttr(1))}).getResult();
            Value index64=b.create<LLVM::SExtOp>(c.loc,b.getI64Type(),index);
            failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::uge,index64,length),"SHD7002","slice index is outside bounds");
            auto address=c.gep(type(e.type),pointer,ArrayRef<LLVM::GEPArg>{index64});
            return b.create<LLVM::LoadOp>(c.loc,type(e.type),address);
        }
        case E::Kind::TensorIndex: {
            auto address=pointer(e);
            auto value=b.create<LLVM::LoadOp>(c.loc,b.getF32Type(),address);
            return b.create<LLVM::FPExtOp>(c.loc,b.getF64Type(),value);
        }
        }
        return {};
    }
    void declare(const sir::Variable &v) {
        Type t=storage(v); Value slot=c.slot(t); b.create<LLVM::StoreOp>(c.loc,zero(t),slot);
        scopes.back()[v.name]={slot,t,v.type,v.extent,v.composite};
    }
    void statements(const std::vector<S> &list) { for(const auto &s:list) if(!terminated()||s.kind==S::Kind::Label) stmt(s); }
    void stmt(const S &s) {
        c.loc=location(s.source_range);
        switch(s.kind) {
        case S::Kind::Block: {
            if(s.lexical_scope) scopes.push_back({});
            std::map<std::string,Block *> table;
            for(const auto &child:s.body) if(child.kind==S::Kind::Label) table[child.name]=block();
            labels.push_back(std::move(table)); statements(s.body); labels.pop_back();
            if(s.lexical_scope) scopes.pop_back(); break;
        }
        case S::Kind::Declare:for(const auto &v:s.variables) declare(v);break;
        case S::Kind::Assign: {
            Value value=expr(s.expressions[1]); auto target=pointer(s.expressions[0]);
            if(s.expressions[0].kind==E::Kind::TensorIndex) {
                auto maximum=b.create<LLVM::ConstantOp>(c.loc,b.getF64Type(),b.getF64FloatAttr(std::numeric_limits<float>::max()));
                auto minimum=b.create<LLVM::ConstantOp>(c.loc,b.getF64Type(),b.getF64FloatAttr(-std::numeric_limits<float>::max()));
                auto high=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::ugt,value,maximum);
                auto low=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::ult,value,minimum);
                failureIf(b.create<LLVM::OrOp>(c.loc,high,low),"SHD7004","tensor store is outside the finite FP32 range");
                value=b.create<LLVM::FPTruncOp>(c.loc,b.getF32Type(),value);
            }
            b.create<LLVM::StoreOp>(c.loc,value,target); break;
        }
        case S::Kind::Update: {
            const auto &record=s.expressions[0]; auto loaded=expr(record),field=expr(s.expressions[1]); auto ct=composites.at(record.composite);
            auto value=b.create<UnrealizedConversionCastOp>(c.loc,TypeRange{ct},ValueRange{loaded}).getResult(0);
            auto updated=op<ir::UpdateOp>(TypeRange{ct},ValueRange{value,field},{attr("index",b.getI64IntegerAttr(s.declaration))}).getResult();
            auto stored=b.create<UnrealizedConversionCastOp>(c.loc,TypeRange{type(record.type,record.composite)},ValueRange{updated}).getResult(0);
            b.create<LLVM::StoreOp>(c.loc,stored,pointer(record)); break;
        }
        case S::Kind::Expression:expr(s.expressions[0]);break;
        case S::Kind::Read: {
            const bool windows = targetTriple(*module).isOSWindows();
            for (const auto &e : s.expressions) {
                auto target = pointer(e);
                if (e.kind == E::Kind::TensorIndex) {
                    Value value;
                    if (!windows) {
                        auto cur = b.create<LLVM::FPExtOp>(
                            c.loc, b.getF64Type(),
                            b.create<LLVM::LoadOp>(c.loc, b.getF32Type(), target));
                        value = b.create<LLVM::CallOp>(c.loc, ensureFastReadF64(), ValueRange{cur})
                                    .getResult();
                    } else {
                        auto tmp = c.slot(b.getF64Type());
                        auto cur = b.create<LLVM::FPExtOp>(
                            c.loc, b.getF64Type(),
                            b.create<LLVM::LoadOp>(c.loc, b.getF32Type(), target));
                        b.create<LLVM::StoreOp>(c.loc, cur, tmp);
                        c.call("scanf", b.getI32Type(), {c.string("%lf"), tmp}, true);
                        value = b.create<LLVM::LoadOp>(c.loc, b.getF64Type(), tmp);
                    }
                    auto maximum = b.create<LLVM::ConstantOp>(
                        c.loc, b.getF64Type(),
                        b.getF64FloatAttr(std::numeric_limits<float>::max()));
                    auto minimum = b.create<LLVM::ConstantOp>(
                        c.loc, b.getF64Type(),
                        b.getF64FloatAttr(-std::numeric_limits<float>::max()));
                    auto high =
                        b.create<LLVM::FCmpOp>(c.loc, LLVM::FCmpPredicate::ugt, value, maximum);
                    auto low =
                        b.create<LLVM::FCmpOp>(c.loc, LLVM::FCmpPredicate::ult, value, minimum);
                    failureIf(b.create<LLVM::OrOp>(c.loc, high, low), "SHD7004",
                              "tensor store is outside the finite FP32 range");
                    b.create<LLVM::StoreOp>(
                        c.loc, b.create<LLVM::FPTruncOp>(c.loc, b.getF32Type(), value), target);
                } else if (!windows && e.type == T::Float64) {
                    auto cur = b.create<LLVM::LoadOp>(c.loc, b.getF64Type(), target);
                    auto parsed =
                        b.create<LLVM::CallOp>(c.loc, ensureFastReadF64(), ValueRange{cur})
                            .getResult();
                    b.create<LLVM::StoreOp>(c.loc, parsed, target);
                } else if (!windows && (e.type == T::Int32 || e.type == T::Bool)) {
                    auto cur = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), target);
                    auto parsed =
                        b.create<LLVM::CallOp>(c.loc, ensureFastReadI32(), ValueRange{cur})
                            .getResult();
                    b.create<LLVM::StoreOp>(c.loc, parsed, target);
                } else {
                    c.call("scanf", b.getI32Type(),
                           {c.string(e.type == T::Float64 ? "%lf" : "%d"), target}, true);
                }
            }
            break;
        }
        case S::Kind::Print: {
            const bool windows = targetTriple(*module).isOSWindows();
            for (std::size_t i = 0; i < s.expressions.size(); ++i) {
                const auto &e = s.expressions[i];
                auto value = expr(e);
                const char *sep = (i + 1 == s.expressions.size()) ? "\n" : " ";
                if (!windows && (e.type == T::Int32 || e.type == T::Bool)) {
                    b.create<LLVM::CallOp>(
                        c.loc, ensureFastPrintI32(),
                        ValueRange{value, c.integer(static_cast<unsigned char>(sep[0]))});
                    continue;
                }
                flushStdoutIfBuffered();
                if (e.type == T::String)
                    value = safeString(value);
                std::string fmt = (e.type == T::Float64  ? "%.17g"
                                   : e.type == T::String ? "%s"
                                                         : "%d");
                fmt += sep;
                c.call("printf", b.getI32Type(), {c.string(fmt), value}, true);
            }
            break;
        }
        case S::Kind::If: {
            auto *yes=block(),*no=block(),*next=block(); auto condition=boolValue(expr(s.expressions[0]));
            b.create<LLVM::CondBrOp>(c.loc,condition,yes,no);
            b.setInsertionPointToStart(yes); statements(s.body); branch(next);
            b.setInsertionPointToStart(no); statements(s.alternative); branch(next);
            b.setInsertionPointToStart(next); break;
        }
        case S::Kind::While: {
            auto *cond=block(),*body=block(),*next=block(); branch(cond);
            b.setInsertionPointToStart(cond); auto test=boolValue(expr(s.expressions[0])); b.create<LLVM::CondBrOp>(c.loc,test,body,next);
            b.setInsertionPointToStart(body); breaks.push_back(next); continues.push_back(cond); statements(s.body); continues.pop_back(); breaks.pop_back(); branch(cond);
            b.setInsertionPointToStart(next); break;
        }
        case S::Kind::For: {
            auto start=expr(s.expressions[1]); auto ptr=pointer(s.expressions[0]); b.create<LLVM::StoreOp>(c.loc,start,ptr); auto saved=c.slot(b.getI32Type());
            auto *cond=block(),*body=block(),*stepBlock=block(),*next=block(); branch(cond);
            b.setInsertionPointToStart(cond); auto current=b.create<LLVM::LoadOp>(c.loc,b.getI32Type(),ptr); auto step=expr(s.expressions[2]);
            failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,step,c.integer(0)),"SHD7003","loop step must be non-zero");
            b.create<LLVM::StoreOp>(c.loc,step,saved); auto end=expr(s.expressions[3]);
            auto positive=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sgt,step,c.integer(0));
            auto forward=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,current,end);
            auto reverse=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sgt,current,end);
            b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::SelectOp>(c.loc,positive,forward,reverse),body,next);
            b.setInsertionPointToStart(body); breaks.push_back(next); continues.push_back(stepBlock); statements(s.body); continues.pop_back(); breaks.pop_back(); branch(stepBlock);
            b.setInsertionPointToStart(stepBlock); auto a=b.create<LLVM::LoadOp>(c.loc,b.getI32Type(),ptr); auto add=b.create<LLVM::LoadOp>(c.loc,b.getI32Type(),saved);
            b.create<LLVM::StoreOp>(c.loc,b.create<LLVM::AddOp>(c.loc,a,add),ptr); branch(cond); b.setInsertionPointToStart(next); break;
        }
        case S::Kind::Break:branch(breaks.back());break;
        case S::Kind::Continue:branch(continues.back());break;
        case S::Kind::Return:
            if(s.expressions.empty()) b.create<LLVM::ReturnOp>(c.loc,ValueRange{});
            else b.create<LLVM::ReturnOp>(c.loc,expr(s.expressions[0])); break;
        case S::Kind::Goto:
            if(s.expressions.empty()) branch(labels.back().at(s.name));
            else { auto *next=block(); b.create<LLVM::CondBrOp>(c.loc,boolValue(expr(s.expressions[0])),labels.back().at(s.name),next); b.setInsertionPointToStart(next); }
            break;
        case S::Kind::Label:branch(labels.back().at(s.name));b.setInsertionPointToStart(labels.back().at(s.name));break;
        case S::Kind::Model:case S::Kind::Contract:break; // resolved static declarations
        case S::Kind::Tensor: {
            const auto &t = p.tensors[s.declaration];
            auto tensor = tensors.at(t.name);
            auto elem = tensor.getElementType();
            const int64_t elemBytes = (elem.getIntOrFloatBitWidth() + 7) / 8;
            if (isHeapTensor(t.name)) {
                auto slot = b.create<LLVM::AddressOfOp>(
                    c.loc, module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_" + t.name));
                auto cur = b.create<LLVM::LoadOp>(c.loc, c.ptr(), slot);
                auto isNull =
                    b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::eq, cur, zero(c.ptr()));
                auto *allocB = block(), *resetB = block(), *doneB = block();
                b.create<LLVM::CondBrOp>(c.loc, isNull, allocB, resetB);
                b.setInsertionPointToStart(allocB);
                auto allocated =
                    c.call("calloc", c.ptr(),
                           {c.integer(tensor.getNumElements(), 64), c.integer(elemBytes, 64)})
                        .getResult();
                failureIf(b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::eq, allocated,
                                                 zero(c.ptr())),
                          "SHD7004", "tensor heap allocation failed");
                b.create<LLVM::StoreOp>(c.loc, allocated, slot);
                branch(doneB);
                b.setInsertionPointToStart(resetB);
                b.create<LLVM::MemsetOp>(
                    c.loc, cur,
                    b.create<LLVM::ConstantOp>(c.loc, b.getI8Type(), b.getI8IntegerAttr(0)),
                    c.integer(tensor.getNumElements() * elemBytes, 64), false);
                branch(doneB);
                b.setInsertionPointToStart(doneB);
            } else {
                SmallVector<Attribute> values;
                for (double v : t.values)
                    values.push_back(isa<FloatType>(elem) ? Attribute(b.getFloatAttr(elem, v))
                                                          : Attribute(b.getIntegerAttr(
                                                                elem, static_cast<int64_t>(v))));
                if (values.empty())
                    values.push_back(isa<FloatType>(elem) ? Attribute(b.getFloatAttr(elem, 0.0))
                                                          : Attribute(b.getIntegerAttr(elem, 0)));
                auto dense = DenseElementsAttr::get(tensor, values)
                                 .reshape(RankedTensorType::get({tensor.getNumElements()}, elem));
                LLVM::GlobalOp initial;
                {
                    OpBuilder::InsertionGuard guard(b);
                    b.setInsertionPointToEnd(module->getBody());
                    initial = b.create<LLVM::GlobalOp>(
                        c.loc, tensorStorage(tensor), true, LLVM::Linkage::Private,
                        "__sh_tensor_initial_" + t.name, Attribute());
                    auto *entry = new Block;
                    initial.getInitializerRegion().push_back(entry);
                    b.setInsertionPointToStart(entry);
                    auto value = b.create<LLVM::ConstantOp>(c.loc, tensorStorage(tensor), dense);
                    b.create<LLVM::ReturnOp>(c.loc, value.getResult());
                }
                auto target = b.create<LLVM::AddressOfOp>(
                    c.loc, module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_" + t.name));
                auto source = b.create<LLVM::AddressOfOp>(c.loc, initial);
                // Storage copies keep O0 codegen bounded and reinitialize each execution.
                b.create<LLVM::MemcpyOp>(c.loc, target, source,
                                         c.integer(tensor.getNumElements() * elemBytes, 64), false);
            }
            b.create<LLVM::StoreOp>(c.loc,c.integer(1,1),b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_ready_"+t.name)));
            break;
        }
        case S::Kind::Infer: {
            const auto &i=p.inferences[s.declaration];
            tensorReady(i.input_tensor_name); tensorReady(i.output_tensor_name);
            auto input = tensorDataPtr(i.input_tensor_name);
            auto output = tensorDataPtr(i.output_tensor_name);
            auto aot=aotModels.find(i.model_name);
            if(aot!=aotModels.end()) {
                const auto &a=*aot->second;
                auto status = c.call(aotSymbol(a), b.getI32Type(),
                                     {input, c.integer(a.inputElements(), 64), output,
                                      c.integer(a.outputElements(), 64), aotWorkspace,
                                      c.integer(a.workspaceElements(), 64)})
                                  .getResult();
                failureIf(boolValue(status),"SHD7030","AOT inference rejected buffers, data, CPU policy or FP environment");
            } else inferTensorBuffers(c,models.at(i.model_name),input,output,
                [&](Value bad,StringRef reason){failureIf(bad,"SHD7030",reason);});
            break;
        }
        case S::Kind::LoadTensor: {
            tensorReady(s.name);
            auto path = safeString(expr(s.expressions[0]));
            auto fmt = s.expressions.size() > 1 ? safeString(expr(s.expressions[1])) : c.string("");
            auto dst = tensorDataPtr(s.name);
            auto count = c.integer(tensors.at(s.name).getNumElements());
            auto status =
                c.call("shorthand_tensor_load_f32", b.getI32Type(), {path, fmt, dst, count})
                    .getResult();
            failureIf(boolValue(status), "SHD7004", "tensor bulk load failed");
            break;
        }
        case S::Kind::Measurement: {
            const auto &m=p.measurements[s.declaration]; StringRef policy=m.backend;
            auto found=models.find(m.backend); if(found!=models.end()) policy=found->second.getBackend().getName();
            auto bk=ir::BackendAttr::getChecked([&]{return emitError(c.loc);},b.getContext(),policy);
            if(!bk) { invalid=true; break; }
            op<ir::GreenAIMeasureOp>({}, {},{attr("workload",FlatSymbolRefAttr::get(b.getContext(),"__sh_contract_"+m.workload)),
                attr("backend",bk),attr("inferences",b.getI64IntegerAttr(m.inferences)),attr("watts",b.getF64FloatAttr(m.watts)),attr("seconds",b.getF64FloatAttr(m.seconds))}); break;
        }
        case S::Kind::LegacyInfer: {
            flushStdoutIfBuffered();
            SmallVector<Value> args; for(const auto &str:s.strings) args.push_back(c.string(str));
            c.call("printf",b.getI32Type(),{c.string("AI inference request: model=%s shape=%s input=%s\n"),args[0],args[1],args[2]},true);
            auto status=c.call("short_ai_infer_legacy",b.getI32Type(),args).getResult();
            failureIf(boolValue(status),"SHD7030","AI runtime did not execute inference");break;
        }
        case S::Kind::GreenReport: {
            flushStdoutIfBuffered();
            auto inferences=expr(s.expressions[0]),watts=expr(s.expressions[1]),seconds=expr(s.expressions[2]);
            auto energy=b.create<LLVM::MulOp>(c.loc,watts,seconds); auto z=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,energy,c.integer(0));
            auto safe=b.create<LLVM::SelectOp>(c.loc,z,c.integer(1),energy); auto overflow=b.create<LLVM::AndOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,inferences,c.integer(INT32_MIN)),b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,safe,c.integer(-1)));
            failureIf(overflow,"SHD7001","GreenAI integer division overflow");
            auto efficiency=b.create<LLVM::SDivOp>(c.loc,inferences,safe);
            auto result=b.create<LLVM::SelectOp>(c.loc,z,c.integer(0),efficiency);
            c.call("printf",b.getI32Type(),{c.string("GreenAI workload %s: inferences=%d energy_j=%d inf_per_j=%d\n"),c.string(s.name),inferences,energy,result},true);break;
        }
        case S::Kind::Evidence: {
            std::string text="shorthand.c3eco|"+s.name; for(const auto &str:s.strings) text+="|"+str;
            auto g=c.stringGlobal(text,"__sh_evidence_"); g.setSectionAttr(b.getStringAttr(metadataSection(*module)));break;
        }
        }
    }
    LogicalResult metadata() {
        b.setInsertionPointToEnd(module->getBody());
        for(const auto &m:p.models) {
            c.loc=location(m.source_range); auto in=tensorType(m.input_shape,m.precision),out=tensorType(m.output_shape,m.precision);
            if(!in||!out) return failure();
            auto signature=ir::ModelType::getChecked([&]{return emitError(c.loc);},b.getContext(),in,out);
            auto policy=ir::BackendAttr::getChecked([&]{return emitError(c.loc);},b.getContext(),backend(m.backend_preference.front()));
            if(!signature||!policy) return failure();
            SmallVector<StringRef> preferences; for(auto kind:m.backend_preference) preferences.push_back(backend(kind));
            models[m.name]=op<ir::ModelOp>({}, {},{attr("sym_name",b.getStringAttr("__sh_model_"+m.name)),attr("signature",TypeAttr::get(signature)),
                attr("format",b.getStringAttr(format(m.format))),attr("path",b.getStringAttr(m.path)),attr("task",b.getStringAttr(m.task)),
                attr("quality_guardrail",b.getStringAttr(m.quality_guardrail)),attr("backend",policy),attr("shorthand.backend_preference",b.getStrArrayAttr(preferences))});
            if(m.aot) {
                aotModels[m.name]=&*m.aot;
                models[m.name]->setAttr("shorthand.execution",b.getStringAttr("experimental_aot_f32_v1"));
                models[m.name]->setAttr("shorthand.snapshot_sha256",b.getStringAttr(m.aot->sha256));
                models[m.name]->setAttr("shorthand.artifact_symbol",b.getStringAttr(aotSymbol(*m.aot)));
                models[m.name]->setAttr("shorthand.workspace_elements",
                                        b.getI64IntegerAttr(m.aot->workspaceElements()));
                models[m.name]->setAttr(
                    "shorthand.aot_layers",
                    b.getI64IntegerAttr(m.aot->layers.empty() ? 1 : m.aot->layers.size()));
                if (m.aot_dispatch) {
                    models[m.name]->setAttr("shorthand.dispatch_backend",
                                            b.getStringAttr(m.aot_dispatch->backend));
                    models[m.name]->setAttr("shorthand.dispatch_reason",
                                            b.getStringAttr(m.aot_dispatch->reason));
                    if (m.aot_dispatch->has_cost_estimate) {
                        models[m.name]->setAttr(
                            "shorthand.estimated_aot_us",
                            b.getF64FloatAttr(m.aot_dispatch->estimated_aot_us));
                        models[m.name]->setAttr(
                            "shorthand.estimated_ort_us",
                            b.getF64FloatAttr(m.aot_dispatch->estimated_ort_us));
                        models[m.name]->setAttr("shorthand.cost_threshold",
                                                b.getF64FloatAttr(m.aot_dispatch->cost_threshold));
                    }
                }
                emitAffineKernel(c,*m.aot);
            } else if (p.aot_mode == sir::AotMode::Hybrid) {
                if (m.aot_dispatch) {
                    models[m.name]->setAttr(
                        "shorthand.execution",
                        b.getStringAttr(m.aot_dispatch->has_cost_estimate
                                            ? "onnxruntime_cpu_cost_dispatch"
                                            : "requires_real_backend_validation"));
                    models[m.name]->setAttr("shorthand.dispatch_backend",
                                            b.getStringAttr(m.aot_dispatch->backend));
                    models[m.name]->setAttr("shorthand.dispatch_reason",
                                            b.getStringAttr(m.aot_dispatch->reason));
                    if (m.aot_dispatch->has_cost_estimate) {
                        models[m.name]->setAttr(
                            "shorthand.estimated_aot_us",
                            b.getF64FloatAttr(m.aot_dispatch->estimated_aot_us));
                        models[m.name]->setAttr(
                            "shorthand.estimated_ort_us",
                            b.getF64FloatAttr(m.aot_dispatch->estimated_ort_us));
                        models[m.name]->setAttr("shorthand.cost_threshold",
                                                b.getF64FloatAttr(m.aot_dispatch->cost_threshold));
                    }
                } else {
                    models[m.name]->setAttr("shorthand.execution",
                                            b.getStringAttr("requires_real_backend_validation"));
                }
            }
        }
        for (const auto &t : p.tensors) {
            auto ty = tensorType(t.shape, t.element_type);
            if (!ty)
                return failure();
            tensors[t.name] = ty;
            global("__sh_tensor_" + t.name,
                   ty.getNumElements() > 65536 ? Type(c.ptr()) : tensorStorage(ty));
            global("__sh_tensor_ready_" + t.name, b.getI1Type());
        }
        for(const auto &d:p.contracts) {
            c.loc=location(d.source_range);
            auto evidence=ir::EvidenceAttr::getChecked([&]{return emitError(c.loc);},b.getContext(),StringRef(d.measurement_quality),StringRef(d.data_quality),StringRef(d.claims_mode));
            if(!evidence) return failure();
            SmallVector<StringRef> boundary; for(const auto &part:d.boundary) boundary.push_back(part);
            contracts[d.name]=op<ir::GreenAIContractOp>({}, {},{attr("sym_name",b.getStringAttr("__sh_contract_"+d.name)),
                attr("functional_unit",b.getStringAttr(d.functional_unit)),attr("success_criteria",b.getStringAttr(d.success_criteria)),
                attr("quality_guardrail",b.getStringAttr(d.quality_guardrail)),attr("boundary",b.getStrArrayAttr(boundary)),attr("evidence",evidence),
                attr("carbon_factor",b.getF64FloatAttr(d.carbon_factor)),attr("energy_budget_j",b.getF64FloatAttr(d.energy_budget_j)),attr("carbon_budget_gco2e",b.getF64FloatAttr(d.carbon_budget_gco2e))});
        }
        return verify(*module);
    }
    OwningOpRef<ModuleOp> run() {
        for(const auto &d:p.composites) {
            StringRef kind;
            switch(d.kind) {
            case sir::Composite::Kind::Record:kind="record";break;
            case sir::Composite::Kind::Enum:kind="enum";break;
            case sir::Composite::Kind::Option:kind="option";break;
            case sir::Composite::Kind::Result:kind="result";break;
            case sir::Composite::Kind::Slice:kind="slice";break;
            }
            SmallVector<Attribute> fields,names;
            for(T field:d.fields) fields.push_back(TypeAttr::get(type(field)));
            for(const auto &name:d.names) names.push_back(b.getStringAttr(name));
            composites[d.name]=ir::CompositeType::get(b.getContext(),kind,d.name,b.getArrayAttr(fields),b.getArrayAttr(names));
        }
        if(failed(metadata())) return {};
        for(const auto &v:p.globals) { globals[v.name]=v; global(v.name,storage(v)); }
        for(const auto &f:p.functions) { SmallVector<Type> args; for(const auto &v:f.parameters) args.push_back(type(v.type,v.composite)); c.function(f.name,type(f.result,f.result_composite),args); }
        auto emitFunction=[&](LLVM::LLVMFuncOp fn,const std::vector<sir::Variable> &params,const S &body,bool main) {
            function=fn; auto *entry=c.entryBlock(fn); b.setInsertionPointToStart(entry); scopes.push_back({});
            // One scratch region per invocation, reused across sequential sites.
            // Recursive calls get distinct frames; exported kernels borrow workspace.
            std::function<std::size_t(const S &)> workspaceSize=[&](const S &s) {
                std::size_t size=0;
                if(s.kind==S::Kind::Infer) {
                    auto a=aotModels.find(p.inferences[s.declaration].model_name);
                    if (a != aotModels.end())
                        size = a->second->workspaceElements();
                }
                for(const auto &v:s.body) size=std::max(size,workspaceSize(v));
                for(const auto &v:s.alternative) size=std::max(size,workspaceSize(v));
                return size;
            };
            const auto scratchSize=workspaceSize(body);
            aotWorkspace=scratchSize?c.slot(LLVM::LLVMArrayType::get(b.getF32Type(),scratchSize)):Value{};
            for(std::size_t i=0;i<params.size();++i) { declare(params[i]); b.create<LLVM::StoreOp>(c.loc,entry->getArgument(i),scopes.back().at(params[i].name).pointer); }
            stmt(body);
            if(!terminated()) {
                if(main) b.create<LLVM::ReturnOp>(c.loc,c.integer(0));
                else if(isa<LLVM::LLVMVoidType>(fn.getFunctionType().getReturnType())) b.create<LLVM::ReturnOp>(c.loc,ValueRange{});
                else c.failureBody("SHD7004","non-void function completed without returning a value");
            }
            if (main) {
                if (auto flushFn = module->lookupSymbol<LLVM::LLVMFuncOp>("__sh_flush_stdout")) {
                    fn.walk([&](LLVM::ReturnOp retOp) {
                        OpBuilder::InsertionGuard guard(b);
                        b.setInsertionPoint(retOp);
                        b.create<LLVM::CallOp>(retOp.getLoc(), flushFn, ValueRange{});
                    });
                }
            }
            scopes.pop_back();
        };
        for(const auto &f:p.functions) emitFunction(module->lookupSymbol<LLVM::LLVMFuncOp>(f.name),f.parameters,f.body,false);
        emitFunction(c.function("main",b.getI32Type(),{}),{},p.body,true);
        if(invalid||failed(verify(*module))) return {};
        return std::move(module);
    }
};
}
OwningOpRef<ModuleOp> lowerSemanticIR(MLIRContext &context,const semantic_ir::ProgramIR &program) {
    std::string error;
    if(!verifySemanticIR(program,error)) { emitError(UnknownLoc::get(&context))<<error; return {}; }
    context.getOrLoadDialect<ir::ShortHandDialect>(); context.getOrLoadDialect<LLVM::LLVMDialect>();
    Generator generator(context,program); return generator.run();
}
bool emitProgram(const semantic_ir::ProgramIR &program,std::ostream &output,bool llvmIR,std::string &error,bool optimize) {
    MLIRContext context;
    context.disableMultithreading();
    ScopedDiagnosticHandler handler(&context,[&](Diagnostic &diagnostic) {
        llvm::raw_string_ostream stream(error); diagnostic.print(stream); stream<<'\n'; return success();
    });
    auto module=lowerSemanticIR(context,program); if(!module) return false;
    std::string text; llvm::raw_string_ostream stream(text);
    if(llvmIR) {
        if(failed(lowerToLLVM(*module,optimize))) return false;
        registerBuiltinDialectTranslation(context); registerLLVMDialectTranslation(context); llvm::LLVMContext llvmContext;
        auto translated=translateModuleToLLVMIR(*module,llvmContext,"shorthand.mlir.lowering.v1");
        if(!translated) { error+="LLVM IR translation failed"; return false; }
        translated->print(stream,nullptr);
    } else { module->print(stream,OpPrintingFlags().enableDebugInfo()); stream<<'\n'; }
    output<<text; return output.good();
}
}
