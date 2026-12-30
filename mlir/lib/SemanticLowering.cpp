#include "ShortHand/Conversion/Lowering.h"
#include "ShortHand/IR/ShortHandOps.h"
#include "LoweringSupport.h"
#include "TensorRuntimeLowering.h"
#include "AotLowering.h"
#include "mlir/Dialect/Arith/IR/Arith.h"
#include "mlir/Dialect/ControlFlow/IR/ControlFlow.h"
#include "mlir/Dialect/Linalg/IR/Linalg.h"
#include "mlir/Dialect/MemRef/IR/MemRef.h"
#include "mlir/Dialect/SCF/IR/SCF.h"
#include "mlir/IR/AffineMap.h"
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
    std::map<std::string,const sir::ModelOp *> modelDecls;
    std::map<std::string,const sir::AffineKernel *> aotModels;
    Value aotWorkspace;
    struct TensorMeta {
        sir::ElementType elemType = sir::ElementType::Float32;
        Type mlirElemType;
        int rank = 0;
        bool dynamic = false;
        std::vector<int64_t> staticDims;
    };
    std::map<std::string,TensorMeta> tensors;
    bool hasTrackedStrings = false;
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
        case sir::ElementType::Float64:return b.getF64Type();
        case sir::ElementType::Float16:return b.getF16Type();
        case sir::ElementType::BFloat16:return b.getBF16Type();
        case sir::ElementType::Int4:return b.getIntegerType(4);
        case sir::ElementType::Int8:return b.getI8Type();
        case sir::ElementType::Int32:return b.getI32Type();
        default:return {};
        }
    }
    static int64_t elementBytes(sir::ElementType t) {
        switch(t) {
        case sir::ElementType::Float64:return 8;
        case sir::ElementType::Float32:case sir::ElementType::Int32:return 4;
        case sir::ElementType::Float16:case sir::ElementType::BFloat16:return 2;
        default:return 1;
        }
    }
    static int32_t dtypeCodeV2(sir::ElementType t) {
        switch(t) {
        case sir::ElementType::Float32:return 1;
        case sir::ElementType::Float16:return 2;
        case sir::ElementType::BFloat16:return 3;
        case sir::ElementType::Int8:return 4;
        case sir::ElementType::Int4:return 5;
        case sir::ElementType::Int32:return 6;
        case sir::ElementType::Float64:return 7;
        default:return 0;
        }
    }
    RankedTensorType tensorType(const sir::TensorShape &s,sir::ElementType e) {
        auto t=element(e); return t?RankedTensorType::get(s.dims,t):RankedTensorType();
    }
    Type storage(const sir::Variable &v) { return v.extent?Type(LLVM::LLVMArrayType::get(type(v.type,v.composite),v.extent)):type(v.type,v.composite); }
    Type tensorDimsType(int rank) { return LLVM::LLVMArrayType::get(b.getI64Type(), rank); }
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
    Value loadTensorDataPtr(const std::string &name) {
        auto g=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_data_"+name));
        return b.create<LLVM::LoadOp>(c.loc,c.ptr(),g);
    }
    Value loadTensorTotal(const std::string &name) {
        auto g=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_total_"+name));
        return b.create<LLVM::LoadOp>(c.loc,b.getI64Type(),g);
    }
    Value loadTensorDim(const std::string &name, int axis) {
        const auto &tm=tensors.at(name);
        auto g=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_dims_"+name));
        auto slot=c.gep(tensorDimsType(tm.rank),g,ArrayRef<LLVM::GEPArg>{0,axis});
        return b.create<LLVM::LoadOp>(c.loc,b.getI64Type(),slot);
    }
    Value pointer(const E &e) {
        if(e.kind==E::Kind::TensorIndex) {
            SmallVector<Value> idxs;
            for(const auto &opnd:e.operands) idxs.push_back(expr(opnd));
            const auto &tm=tensors.at(e.name);
            tensorReady(e.name);
            Value linear;
            if(idxs.size()==1 && tm.rank>=1) {
                Value idx64=b.create<LLVM::SExtOp>(c.loc,b.getI64Type(),idxs[0]);
                Value total=loadTensorTotal(e.name);
                failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::uge,idx64,total),"SHD7002","tensor index is outside bounds");
                linear=idx64;
            } else {
                linear=c.integer(0,64);
                for(int k=0;k<tm.rank;++k) {
                    Value idx64=b.create<LLVM::SExtOp>(c.loc,b.getI64Type(),idxs[k]);
                    Value dim=loadTensorDim(e.name,k);
                    failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::uge,idx64,dim),"SHD7002","tensor index is outside bounds");
                    linear=b.create<LLVM::AddOp>(c.loc,b.create<LLVM::MulOp>(c.loc,linear,dim),idx64);
                }
            }
            Value base=loadTensorDataPtr(e.name);
            return c.gep(tm.mlirElemType,base,ArrayRef<LLVM::GEPArg>{linear});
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
    void ensureStringHead() {
        if(!hasTrackedStrings) {
            hasTrackedStrings=true;
            if(!module->lookupSymbol("__sh_str_head")) global("__sh_str_head",c.ptr());
        }
    }
    void trackStringPtr(Value strPtr) {
        ensureStringHead();
        auto nodeTy=LLVM::LLVMStructType::getLiteral(b.getContext(),{c.ptr(),c.ptr()});
        Value node=c.call("malloc",c.ptr(),{c.integer(16,64)}).getResult();
        failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,node,zero(c.ptr())),"SHD7004","out of memory tracking string");
        auto headAddr=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_str_head"));
        Value prev=b.create<LLVM::LoadOp>(c.loc,c.ptr(),headAddr);
        b.create<LLVM::StoreOp>(c.loc,prev,c.gep(nodeTy,node,ArrayRef<LLVM::GEPArg>{0,0}));
        b.create<LLVM::StoreOp>(c.loc,strPtr,c.gep(nodeTy,node,ArrayRef<LLVM::GEPArg>{0,1}));
        b.create<LLVM::StoreOp>(c.loc,node,headAddr);
    }
    LLVM::LLVMFuncOp ensureUtf8ValidateHelper() {
        if(auto existing=module->lookupSymbol<LLVM::LLVMFuncOp>("__sh_validate_utf8")) return existing;
        OpBuilder::InsertionGuard guard(b);
        auto savedFn=function;
        auto fn=c.function("__sh_validate_utf8",b.getI32Type(),{c.ptr(),b.getI64Type()});
        fn.setLinkage(LLVM::Linkage::Internal);
        function=fn;
        auto *entryBb=c.entryBlock(fn);
        auto *loopCond=block(),*loopBody=block(),*check2=block(),*check3=block(),*check4=block(),
             *checkCont=block(),*contLoop=block(),*contCheck=block(),*failBb=block(),*okBb=block();
        b.setInsertionPointToStart(entryBb);
        Value data=entryBb->getArgument(0),len=entryBb->getArgument(1);
        Value idxSlot=c.slot(b.getI64Type()),remSlot=c.slot(b.getI32Type());
        b.create<LLVM::StoreOp>(c.loc,c.integer(0,64),idxSlot);
        b.create<LLVM::BrOp>(c.loc,ValueRange{},loopCond);

        b.setInsertionPointToStart(loopCond);
        Value i=b.create<LLVM::LoadOp>(c.loc,b.getI64Type(),idxSlot);
        b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ult,i,len),loopBody,okBb);

        b.setInsertionPointToStart(loopBody);
        Value b0raw=b.create<LLVM::LoadOp>(c.loc,b.getI8Type(),c.gep(b.getI8Type(),data,ArrayRef<LLVM::GEPArg>{i}));
        Value b0=b.create<LLVM::ZExtOp>(c.loc,b.getI32Type(),b0raw);
        Value isAscii=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ult,b0,c.integer(0x80));
        auto *next1=block();
        b.create<LLVM::CondBrOp>(c.loc,isAscii,next1,check2);
        b.setInsertionPointToStart(next1);
        b.create<LLVM::StoreOp>(c.loc,b.create<LLVM::AddOp>(c.loc,i,c.integer(1,64)),idxSlot);
        b.create<LLVM::BrOp>(c.loc,ValueRange{},loopCond);

        b.setInsertionPointToStart(check2);
        Value geC2=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::uge,b0,c.integer(0xC2));
        Value leDF=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ule,b0,c.integer(0xDF));
        auto *set2=block();
        b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::AndOp>(c.loc,geC2,leDF),set2,check3);
        b.setInsertionPointToStart(set2);
        b.create<LLVM::StoreOp>(c.loc,c.integer(1),remSlot);
        b.create<LLVM::BrOp>(c.loc,ValueRange{},checkCont);

        b.setInsertionPointToStart(check3);
        Value geE0=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::uge,b0,c.integer(0xE0));
        Value leEF=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ule,b0,c.integer(0xEF));
        auto *set3=block();
        b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::AndOp>(c.loc,geE0,leEF),set3,check4);
        b.setInsertionPointToStart(set3);
        b.create<LLVM::StoreOp>(c.loc,c.integer(2),remSlot);
        b.create<LLVM::BrOp>(c.loc,ValueRange{},checkCont);

        b.setInsertionPointToStart(check4);
        Value geF0=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::uge,b0,c.integer(0xF0));
        Value leF4=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ule,b0,c.integer(0xF4));
        auto *set4=block();
        b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::AndOp>(c.loc,geF0,leF4),set4,failBb);
        b.setInsertionPointToStart(set4);
        b.create<LLVM::StoreOp>(c.loc,c.integer(3),remSlot);
        b.create<LLVM::BrOp>(c.loc,ValueRange{},checkCont);

        b.setInsertionPointToStart(checkCont);
        Value rem=b.create<LLVM::LoadOp>(c.loc,b.getI32Type(),remSlot);
        Value rem64=b.create<LLVM::ZExtOp>(c.loc,b.getI64Type(),rem);
        Value endIdx=b.create<LLVM::AddOp>(c.loc,i,rem64);
        Value inBounds=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ult,endIdx,len);
        auto *contInit=block();
        b.create<LLVM::CondBrOp>(c.loc,inBounds,contInit,failBb);

        b.setInsertionPointToStart(contInit);
        Value curSlot=c.slot(b.getI64Type());
        b.create<LLVM::StoreOp>(c.loc,b.create<LLVM::AddOp>(c.loc,i,c.integer(1,64)),curSlot);
        b.create<LLVM::BrOp>(c.loc,ValueRange{},contLoop);

        b.setInsertionPointToStart(contLoop);
        Value cur=b.create<LLVM::LoadOp>(c.loc,b.getI64Type(),curSlot);
        Value more=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ule,cur,endIdx);
        auto *afterCont=block();
        b.create<LLVM::CondBrOp>(c.loc,more,contCheck,afterCont);

        b.setInsertionPointToStart(contCheck);
        Value cbRaw=b.create<LLVM::LoadOp>(c.loc,b.getI8Type(),c.gep(b.getI8Type(),data,ArrayRef<LLVM::GEPArg>{cur}));
        Value cb=b.create<LLVM::ZExtOp>(c.loc,b.getI32Type(),cbRaw);
        Value masked=b.create<LLVM::AndOp>(c.loc,cb,c.integer(0xC0));
        Value validCont=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,masked,c.integer(0x80));
        auto *contAdv=block();
        b.create<LLVM::CondBrOp>(c.loc,validCont,contAdv,failBb);
        b.setInsertionPointToStart(contAdv);
        b.create<LLVM::StoreOp>(c.loc,b.create<LLVM::AddOp>(c.loc,cur,c.integer(1,64)),curSlot);
        b.create<LLVM::BrOp>(c.loc,ValueRange{},contLoop);

        b.setInsertionPointToStart(afterCont);
        b.create<LLVM::StoreOp>(c.loc,b.create<LLVM::AddOp>(c.loc,endIdx,c.integer(1,64)),idxSlot);
        b.create<LLVM::BrOp>(c.loc,ValueRange{},loopCond);

        b.setInsertionPointToStart(failBb);
        b.create<LLVM::ReturnOp>(c.loc,c.integer(0));

        b.setInsertionPointToStart(okBb);
        b.create<LLVM::ReturnOp>(c.loc,c.integer(1));

        function=savedFn;
        return fn;
    }
    Value wrapMemRef(Value basePtr, ArrayRef<Value> dims, Type elemTy) {
        const int rank=static_cast<int>(dims.size());
        auto arrTy=LLVM::LLVMArrayType::get(b.getI64Type(),rank);
        auto descTy=LLVM::LLVMStructType::getLiteral(b.getContext(),{c.ptr(),c.ptr(),b.getI64Type(),arrTy,arrTy});
        Value desc=b.create<LLVM::UndefOp>(c.loc,descTy);
        desc=b.create<LLVM::InsertValueOp>(c.loc,desc,basePtr,ArrayRef<int64_t>{0});
        desc=b.create<LLVM::InsertValueOp>(c.loc,desc,basePtr,ArrayRef<int64_t>{1});
        desc=b.create<LLVM::InsertValueOp>(c.loc,desc,c.integer(0,64),ArrayRef<int64_t>{2});
        SmallVector<Value> strides(rank);
        strides[rank-1]=c.integer(1,64);
        for(int k=rank-2;k>=0;--k) strides[k]=b.create<LLVM::MulOp>(c.loc,strides[k+1],dims[k+1]);
        for(int k=0;k<rank;++k) {
            desc=b.create<LLVM::InsertValueOp>(c.loc,desc,dims[k],ArrayRef<int64_t>{3,k});
            desc=b.create<LLVM::InsertValueOp>(c.loc,desc,strides[k],ArrayRef<int64_t>{4,k});
        }
        SmallVector<int64_t> dynShape(rank,ShapedType::kDynamic);
        auto memRefTy=MemRefType::get(dynShape,elemTy);
        return b.create<UnrealizedConversionCastOp>(c.loc,TypeRange{memRefTy},ValueRange{desc}).getResult(0);
    }
    void emitLinalgElementwise(StringRef opName, const std::string &dstName, const std::string &aName, const std::string &bName) {
        tensorReady(dstName); tensorReady(aName); tensorReady(bName);
        const auto &dm=tensors.at(dstName), &am=tensors.at(aName), &bm=tensors.at(bName);
        if(dm.elemType!=am.elemType || dm.elemType!=bm.elemType) {
            failureIf(c.integer(1,1),"SHD7004","std.tensor elementwise operation requires matching tensor element types");
            return;
        }
        Value totalD=loadTensorTotal(dstName), totalA=loadTensorTotal(aName), totalB=loadTensorTotal(bName);
        Value bad=b.create<LLVM::OrOp>(c.loc,
            b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,totalD,totalA),
            b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,totalD,totalB));
        failureIf(bad,"SHD7004","std.tensor elementwise operation requires matching tensor sizes");
        Value dstMem=wrapMemRef(loadTensorDataPtr(dstName),{totalD},dm.mlirElemType);
        Value aMem=wrapMemRef(loadTensorDataPtr(aName),{totalA},am.mlirElemType);
        Value bMem=wrapMemRef(loadTensorDataPtr(bName),{totalB},bm.mlirElemType);
        auto idMap=AffineMap::getMultiDimIdentityMap(1,b.getContext());
        SmallVector<AffineMap> maps={idMap,idMap,idMap};
        SmallVector<utils::IteratorType> iters={utils::IteratorType::parallel};
        bool isFloat=isa<FloatType>(dm.mlirElemType);
        b.create<linalg::GenericOp>(c.loc,TypeRange{},ValueRange{aMem,bMem},ValueRange{dstMem},maps,iters,
            [&](OpBuilder &nb,Location loc,ValueRange args) {
                Value res;
                if(opName=="std.tensor.add") res=isFloat?Value(nb.create<arith::AddFOp>(loc,args[0],args[1])):Value(nb.create<arith::AddIOp>(loc,args[0],args[1]));
                else if(opName=="std.tensor.sub") res=isFloat?Value(nb.create<arith::SubFOp>(loc,args[0],args[1])):Value(nb.create<arith::SubIOp>(loc,args[0],args[1]));
                else res=isFloat?Value(nb.create<arith::MulFOp>(loc,args[0],args[1])):Value(nb.create<arith::MulIOp>(loc,args[0],args[1]));
                nb.create<linalg::YieldOp>(loc,res);
            });
    }
    void emitLinalgScale(const std::string &dstName, const std::string &srcName, const E &scaleExpr) {
        Value rawScale=expr(scaleExpr);
        tensorReady(dstName); tensorReady(srcName);
        const auto &dm=tensors.at(dstName), &sm=tensors.at(srcName);
        if(dm.elemType!=sm.elemType) {
            failureIf(c.integer(1,1),"SHD7004","std.tensor.scale requires matching tensor element types");
            return;
        }
        Value totalD=loadTensorTotal(dstName), totalS=loadTensorTotal(srcName);
        failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,totalD,totalS),"SHD7004","std.tensor.scale requires matching tensor sizes");
        bool isFloat=isa<FloatType>(dm.mlirElemType);
        Value factor=rawScale;
        if(isFloat) {
            if(scaleExpr.type==T::Int32) factor=b.create<LLVM::SIToFPOp>(c.loc,b.getF64Type(),factor);
            if(dm.mlirElemType!=b.getF64Type()) factor=b.create<LLVM::FPTruncOp>(c.loc,dm.mlirElemType,factor);
        } else {
            if(scaleExpr.type==T::Float64) factor=b.create<LLVM::FPToSIOp>(c.loc,b.getI32Type(),factor);
            if(dm.mlirElemType!=b.getI32Type()) factor=b.create<LLVM::TruncOp>(c.loc,dm.mlirElemType,factor);
        }
        Value dstMem=wrapMemRef(loadTensorDataPtr(dstName),{totalD},dm.mlirElemType);
        Value srcMem=wrapMemRef(loadTensorDataPtr(srcName),{totalS},sm.mlirElemType);
        auto idMap=AffineMap::getMultiDimIdentityMap(1,b.getContext());
        SmallVector<AffineMap> maps={idMap,idMap};
        SmallVector<utils::IteratorType> iters={utils::IteratorType::parallel};
        b.create<linalg::GenericOp>(c.loc,TypeRange{},ValueRange{srcMem},ValueRange{dstMem},maps,iters,
            [&](OpBuilder &nb,Location loc,ValueRange args) {
                Value res=isFloat?Value(nb.create<arith::MulFOp>(loc,args[0],factor)):Value(nb.create<arith::MulIOp>(loc,args[0],factor));
                nb.create<linalg::YieldOp>(loc,res);
            });
    }
    void emitLinalgMatmul(const std::string &dstName, const std::string &aName, const std::string &bName) {
        tensorReady(dstName); tensorReady(aName); tensorReady(bName);
        const auto &dm=tensors.at(dstName), &am=tensors.at(aName), &bm=tensors.at(bName);
        if(dm.rank!=2 || am.rank!=2 || bm.rank!=2 || dm.elemType!=am.elemType || dm.elemType!=bm.elemType) {
            failureIf(c.integer(1,1),"SHD7004","std.tensor.matmul requires rank-2 tensors with matching element types");
            return;
        }
        Value mA=loadTensorDim(aName,0), kA=loadTensorDim(aName,1);
        Value kB=loadTensorDim(bName,0), nB=loadTensorDim(bName,1);
        Value mD=loadTensorDim(dstName,0), nD=loadTensorDim(dstName,1);
        Value bad=b.create<LLVM::OrOp>(c.loc,
            b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,kA,kB),
            b.create<LLVM::OrOp>(c.loc,
                b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,mD,mA),
                b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,nD,nB)));
        failureIf(bad,"SHD7004","std.tensor.matmul shape mismatch");
        Value dstMem=wrapMemRef(loadTensorDataPtr(dstName),{mD,nD},dm.mlirElemType);
        Value aMem=wrapMemRef(loadTensorDataPtr(aName),{mA,kA},am.mlirElemType);
        Value bMem=wrapMemRef(loadTensorDataPtr(bName),{kB,nB},bm.mlirElemType);
        Value zeroVal=isa<FloatType>(dm.mlirElemType)
            ? Value(b.create<arith::ConstantOp>(c.loc,b.getFloatAttr(dm.mlirElemType,0.0)))
            : Value(b.create<arith::ConstantOp>(c.loc,b.getIntegerAttr(dm.mlirElemType,0)));
        b.create<linalg::FillOp>(c.loc,ValueRange{zeroVal},ValueRange{dstMem});
        b.create<linalg::MatmulOp>(c.loc,ValueRange{aMem,bMem},ValueRange{dstMem});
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
        if(op==12) return boolean(b.create<LLVM::OrOp>(c.loc,boolValue(l),boolValue(r)));
        if(op==13) return boolean(b.create<LLVM::AndOp>(c.loc,boolValue(l),boolValue(r)));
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
            if(e.opcode==2) {
                return boolean(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,value,c.integer(0)));
            }
            if(e.opcode==3) {
                if(e.operands[0].type==T::Float64) {
                    Value isOrd=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::oeq,value,value);
                    Value geMin=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::oge,value,c.floating(-2147483648.0));
                    Value leMax=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::ole,value,c.floating(2147483647.0));
                    Value inRange=b.create<LLVM::AndOp>(c.loc,isOrd,b.create<LLVM::AndOp>(c.loc,geMin,leMax));
                    failureIf(b.create<LLVM::XOrOp>(c.loc,inRange,c.integer(1,1)),"SHD3012","float to int conversion out of range or non-finite");
                    return b.create<LLVM::FPToSIOp>(c.loc,b.getI32Type(),value);
                }
                return value;
            }
            if(e.opcode==4) {
                if(e.operands[0].type==T::Float64) return value;
                return b.create<LLVM::SIToFPOp>(c.loc,b.getF64Type(),value);
            }
            return e.type==T::Float64?Value(b.create<LLVM::FNegOp>(c.loc,value)):Value(b.create<LLVM::SubOp>(c.loc,c.integer(0),value));
        }
        case E::Kind::Binary: { auto l=expr(e.operands[0]); auto r=expr(e.operands[1]); return binary(e,l,r); }
        case E::Kind::Call: {
            if(e.name=="std.math.sqrt") return c.call("sqrt",b.getF64Type(),{expr(e.operands[0])}).getResult();
            if(e.name=="std.math.exp") return c.call("exp",b.getF64Type(),{expr(e.operands[0])}).getResult();
            if(e.name=="std.math.log") return c.call("log",b.getF64Type(),{expr(e.operands[0])}).getResult();
            if(e.name=="std.math.sin") return c.call("sin",b.getF64Type(),{expr(e.operands[0])}).getResult();
            if(e.name=="std.math.cos") return c.call("cos",b.getF64Type(),{expr(e.operands[0])}).getResult();
            if(e.name=="std.math.abs") {
                Value v=expr(e.operands[0]);
                if(e.type==T::Float64) return c.call("fabs",b.getF64Type(),{v}).getResult();
                Value neg=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,v,c.integer(0));
                return b.create<LLVM::SelectOp>(c.loc,neg,b.create<LLVM::SubOp>(c.loc,c.integer(0),v),v);
            }
            if(e.name=="std.math.min"||e.name=="std.math.max") {
                Value a=expr(e.operands[0]),bv=expr(e.operands[1]);
                if(e.type==T::Float64) return c.call(e.name=="std.math.min"?"fmin":"fmax",b.getF64Type(),{a,bv}).getResult();
                auto pred=e.name=="std.math.min"?LLVM::ICmpPredicate::slt:LLVM::ICmpPredicate::sgt;
                return b.create<LLVM::SelectOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,pred,a,bv),a,bv);
            }
            if(e.name=="std.str.length") {
                Value s=safeString(expr(e.operands[0]));
                Value len=c.call("strlen",b.getI64Type(),{s}).getResult();
                return b.create<LLVM::TruncOp>(c.loc,b.getI32Type(),len);
            }
            if(e.name=="std.str.from_utf8"||e.name=="std.str.create") {
                Value s=safeString(expr(e.operands[0]));
                Value len=c.call("strlen",b.getI64Type(),{s}).getResult();
                auto vfn=ensureUtf8ValidateHelper();
                Value valid=b.create<LLVM::CallOp>(c.loc,vfn,ValueRange{s,len}).getResult();
                failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,valid,c.integer(0)),"SHD7004","invalid UTF-8 string");
                Value allocSize=b.create<LLVM::AddOp>(c.loc,len,c.integer(1,64));
                Value buf=c.call("malloc",c.ptr(),{allocSize}).getResult();
                failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,buf,zero(c.ptr())),"SHD7004","out of memory allocating string");
                b.create<LLVM::MemcpyOp>(c.loc,buf,s,allocSize,false);
                trackStringPtr(buf);
                return buf;
            }
            if(e.name=="std.str.concat") {
                Value sa=safeString(expr(e.operands[0])),sb=safeString(expr(e.operands[1]));
                Value la=c.call("strlen",b.getI64Type(),{sa}).getResult();
                Value lb=c.call("strlen",b.getI64Type(),{sb}).getResult();
                Value total=b.create<LLVM::AddOp>(c.loc,la,lb);
                Value allocSize=b.create<LLVM::AddOp>(c.loc,total,c.integer(1,64));
                Value buf=c.call("malloc",c.ptr(),{allocSize}).getResult();
                failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,buf,zero(c.ptr())),"SHD7004","out of memory allocating string");
                b.create<LLVM::MemcpyOp>(c.loc,buf,sa,la,false);
                b.create<LLVM::MemcpyOp>(c.loc,c.gep(b.getI8Type(),buf,ArrayRef<LLVM::GEPArg>{la}),sb,lb,false);
                b.create<LLVM::StoreOp>(c.loc,c.integer(0,8),c.gep(b.getI8Type(),buf,ArrayRef<LLVM::GEPArg>{total}));
                auto vfn=ensureUtf8ValidateHelper();
                Value valid=b.create<LLVM::CallOp>(c.loc,vfn,ValueRange{buf,total}).getResult();
                trackStringPtr(buf);
                failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,valid,c.integer(0)),"SHD7004","std.str.concat produced invalid UTF-8");
                return buf;
            }
            if(e.name=="std.str.slice") {
                Value s=safeString(expr(e.operands[0]));
                Value start=expr(e.operands[1]),slen=expr(e.operands[2]);
                Value n=c.call("strlen",b.getI64Type(),{s}).getResult();
                Value start64=b.create<LLVM::SExtOp>(c.loc,b.getI64Type(),start);
                Value slen64=b.create<LLVM::SExtOp>(c.loc,b.getI64Type(),slen);
                Value badStart=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,start,c.integer(0));
                Value badLen=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,slen,c.integer(0));
                Value end64=b.create<LLVM::AddOp>(c.loc,start64,slen64);
                Value badEnd=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sgt,end64,n);
                failureIf(b.create<LLVM::OrOp>(c.loc,b.create<LLVM::OrOp>(c.loc,badStart,badLen),badEnd),"SHD7002","std.str.slice out of bounds");
                Value allocSize=b.create<LLVM::AddOp>(c.loc,slen64,c.integer(1,64));
                Value buf=c.call("malloc",c.ptr(),{allocSize}).getResult();
                failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,buf,zero(c.ptr())),"SHD7004","out of memory allocating string");
                b.create<LLVM::MemcpyOp>(c.loc,buf,c.gep(b.getI8Type(),s,ArrayRef<LLVM::GEPArg>{start64}),slen64,false);
                b.create<LLVM::StoreOp>(c.loc,c.integer(0,8),c.gep(b.getI8Type(),buf,ArrayRef<LLVM::GEPArg>{slen64}));
                auto vfn=ensureUtf8ValidateHelper();
                Value valid=b.create<LLVM::CallOp>(c.loc,vfn,ValueRange{buf,slen64}).getResult();
                trackStringPtr(buf);
                failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,valid,c.integer(0)),"SHD7004","std.str.slice produced invalid UTF-8");
                return buf;
            }
            if(e.name=="std.tensor.add"||e.name=="std.tensor.sub"||e.name=="std.tensor.mul") {
                emitLinalgElementwise(e.name,e.operands[2].name,e.operands[0].name,e.operands[1].name);
                return Value();
            }
            if(e.name=="std.tensor.scale") {
                emitLinalgScale(e.operands[2].name,e.operands[0].name,e.operands[1]);
                return Value();
            }
            if(e.name=="std.tensor.matmul") {
                emitLinalgMatmul(e.operands[2].name,e.operands[0].name,e.operands[1].name);
                return Value();
            }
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
            auto value=b.create<UnrealizedConversionCastOp>(c.loc,TypeRange{composites.at(source.composite)},ValueRange{loaded}).getResult(0);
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
            const auto &tm=tensors.at(e.name);
            auto value=b.create<LLVM::LoadOp>(c.loc,tm.mlirElemType,address);
            if(tm.elemType==sir::ElementType::Float32 || tm.elemType==sir::ElementType::Float16)
                return b.create<LLVM::FPExtOp>(c.loc,b.getF64Type(),value);
            if(tm.elemType==sir::ElementType::Int8)
                return b.create<LLVM::SExtOp>(c.loc,b.getI32Type(),value);
            return value;
        }
        case E::Kind::TensorRef:
            return Value();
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
                const auto &tm=tensors.at(s.expressions[0].name);
                if(tm.elemType==sir::ElementType::Float32) {
                    auto maximum=b.create<LLVM::ConstantOp>(c.loc,b.getF64Type(),b.getF64FloatAttr(std::numeric_limits<float>::max()));
                    auto minimum=b.create<LLVM::ConstantOp>(c.loc,b.getF64Type(),b.getF64FloatAttr(-std::numeric_limits<float>::max()));
                    auto high=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::ugt,value,maximum);
                    auto low=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::ult,value,minimum);
                    failureIf(b.create<LLVM::OrOp>(c.loc,high,low),"SHD7004","tensor store is outside the finite FP32 range");
                    value=b.create<LLVM::FPTruncOp>(c.loc,b.getF32Type(),value);
                } else if(tm.elemType==sir::ElementType::Float16) {
                    auto maximum=b.create<LLVM::ConstantOp>(c.loc,b.getF64Type(),b.getF64FloatAttr(65504.0));
                    auto minimum=b.create<LLVM::ConstantOp>(c.loc,b.getF64Type(),b.getF64FloatAttr(-65504.0));
                    auto high=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::ugt,value,maximum);
                    auto low=b.create<LLVM::FCmpOp>(c.loc,LLVM::FCmpPredicate::ult,value,minimum);
                    failureIf(b.create<LLVM::OrOp>(c.loc,high,low),"SHD7004","tensor store is outside the finite FP16 range");
                    value=b.create<LLVM::FPTruncOp>(c.loc,b.getF16Type(),value);
                } else if(tm.elemType==sir::ElementType::Int8) {
                    auto high=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sgt,value,c.integer(127));
                    auto low=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,value,c.integer(-128));
                    failureIf(b.create<LLVM::OrOp>(c.loc,high,low),"SHD7004","tensor store is outside the INT8 range");
                    value=b.create<LLVM::TruncOp>(c.loc,b.getI8Type(),value);
                }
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
        case S::Kind::Read:
            for(const auto &e:s.expressions) c.call("scanf",b.getI32Type(),{c.string(e.type==T::Float64?"%lf":"%d"),pointer(e)},true);
            break;
        case S::Kind::Print:
            for(std::size_t i=0;i<s.expressions.size();++i) {
                const auto &e=s.expressions[i]; auto value=expr(e);
                if(e.type==T::String) value=safeString(value);
                c.call("printf",b.getI32Type(),{c.string(e.type==T::Float64?"%.17g":e.type==T::String?"%s":"%d"),value},true);
                c.call("printf",b.getI32Type(),{c.string("%s"),c.string(i+1==s.expressions.size()?"\n":" ")},true);
            } break;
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
            const auto &t=p.tensors[s.declaration];
            const auto &tm=tensors.at(t.name);
            const int64_t elemSz=elementBytes(t.element_type);
            const int64_t maxElems=(1LL<<30)/elemSz;
            // Free previous allocation if re-executed (e.g. inside a loop).
            auto dataGlobal=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_data_"+t.name));
            Value oldPtr=b.create<LLVM::LoadOp>(c.loc,c.ptr(),dataGlobal);
            auto *doFree=block(),*afterFree=block();
            b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,oldPtr,zero(c.ptr())),doFree,afterFree);
            b.setInsertionPointToStart(doFree);
            c.call("free",c.voidTy(),{oldPtr});
            b.create<LLVM::StoreOp>(c.loc,zero(c.ptr()),dataGlobal);
            b.create<LLVM::BrOp>(c.loc,ValueRange{},afterFree);
            b.setInsertionPointToStart(afterFree);

            auto dimsGlobal=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_dims_"+t.name));
            Value total=c.integer(1,64);
            for(int k=0;k<tm.rank;++k) {
                Value dim64;
                if(t.dynamic) {
                    Value d32=expr(s.expressions[k]);
                    failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sle,d32,c.integer(0)),"SHD3011","dynamic tensor dimension must be positive");
                    dim64=b.create<LLVM::SExtOp>(c.loc,b.getI64Type(),d32);
                    Value limit=b.create<LLVM::UDivOp>(c.loc,c.integer(maxElems,64),dim64);
                    failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ugt,total,limit),"SHD3011","tensor shape overflow");
                } else {
                    dim64=c.integer(t.shape.dims[k],64);
                }
                b.create<LLVM::StoreOp>(c.loc,dim64,c.gep(tensorDimsType(tm.rank),dimsGlobal,ArrayRef<LLVM::GEPArg>{0,k}));
                total=b.create<LLVM::MulOp>(c.loc,total,dim64);
            }
            auto totalGlobal=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_total_"+t.name));
            b.create<LLVM::StoreOp>(c.loc,total,totalGlobal);
            Value buf=c.call("calloc",c.ptr(),{total,c.integer(elemSz,64)}).getResult();
            failureIf(b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,buf,zero(c.ptr())),"SHD7004","out of memory allocating tensor");
            b.create<LLVM::StoreOp>(c.loc,buf,dataGlobal);
            if(!t.values.empty()) {
                auto elem=tm.mlirElemType;
                SmallVector<Attribute> values;
                for(double v:t.values) values.push_back(isa<FloatType>(elem)?Attribute(b.getFloatAttr(elem,v)):Attribute(b.getIntegerAttr(elem,static_cast<int64_t>(v))));
                auto flatType=RankedTensorType::get({static_cast<int64_t>(t.values.size())},elem);
                auto dense=DenseElementsAttr::get(flatType,values);
                auto arrType=LLVM::LLVMArrayType::get(elem,t.values.size());
                LLVM::GlobalOp initial;
                {
                    OpBuilder::InsertionGuard guard(b); b.setInsertionPointToEnd(module->getBody());
                    initial=b.create<LLVM::GlobalOp>(c.loc,arrType,true,LLVM::Linkage::Private,"__sh_tensor_initial_"+t.name,Attribute());
                    auto *entry=new Block; initial.getInitializerRegion().push_back(entry); b.setInsertionPointToStart(entry);
                    auto value=b.create<LLVM::ConstantOp>(c.loc,arrType,dense);
                    b.create<LLVM::ReturnOp>(c.loc,value.getResult());
                }
                auto source=b.create<LLVM::AddressOfOp>(c.loc,initial);
                b.create<LLVM::MemcpyOp>(c.loc,buf,source,c.integer(static_cast<int64_t>(t.values.size())*elemSz,64),false);
            }
            b.create<LLVM::StoreOp>(c.loc,c.integer(1,1),b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_ready_"+t.name)));
            break;
        }
        case S::Kind::Infer: {
            const auto &i=p.inferences[s.declaration];
            const std::vector<std::string> ins=i.input_tensor_names.empty()?std::vector<std::string>{i.input_tensor_name}:i.input_tensor_names;
            const std::vector<std::string> outs=i.output_tensor_names.empty()?std::vector<std::string>{i.output_tensor_name}:i.output_tensor_names;
            for(const auto &n:ins) tensorReady(n);
            for(const auto &n:outs) tensorReady(n);
            auto aot=aotModels.find(i.model_name);
            if(aot!=aotModels.end() && ins.size()==1 && outs.size()==1) {
                const auto &a=*aot->second;
                Value input=loadTensorDataPtr(ins[0]), output=loadTensorDataPtr(outs[0]);
                auto status=c.call(aotSymbol(a),b.getI32Type(),{input,c.integer(a.batch*a.inputs,64),output,c.integer(a.batch*a.outputs,64),aotWorkspace,c.integer(a.batch*a.outputs,64)}).getResult();
                failureIf(boolValue(status),"SHD7030","AOT inference rejected buffers, data, CPU policy or FP environment");
                break;
            }
            const auto *mDecl=modelDecls.at(i.model_name);
            bool useV1 = (ins.size()==1 && outs.size()==1 && mDecl->precision==sir::ElementType::Float32 &&
                          !tensors.at(ins[0]).dynamic && !tensors.at(outs[0]).dynamic &&
                          mDecl->input_shape.elementCount()<=65536 && mDecl->output_shape.elementCount()<=65536);
            if(useV1) {
                Value input=loadTensorDataPtr(ins[0]), output=loadTensorDataPtr(outs[0]);
                inferTensorBuffers(c,models.at(i.model_name),input,output,
                    [&](Value bad,StringRef reason){failureIf(bad,"SHD7030",reason);});
            } else {
                // Runtime ABI v2: short_ai_infer_v2(model_path, backend_pref, inputs, num_in, outputs, num_out)
                auto descTy=LLVM::LLVMStructType::getLiteral(b.getContext(),{c.ptr(),b.getI32Type(),c.ptr(),b.getI32Type(),c.ptr(),b.getI64Type()});
                auto inArrTy=LLVM::LLVMArrayType::get(descTy,ins.size());
                auto outArrTy=LLVM::LLVMArrayType::get(descTy,outs.size());
                Value inArr=c.slot(inArrTy), outArr=c.slot(outArrTy);
                auto populate=[&](Value arrPtr, Type arrTy, const std::vector<std::string> &names) {
                    for(std::size_t idx=0;idx<names.size();++idx) {
                        const auto &tName=names[idx];
                        const auto &tm=tensors.at(tName);
                        Value slot=c.gep(arrTy,arrPtr,ArrayRef<LLVM::GEPArg>{0,static_cast<int32_t>(idx)});
                        Value dimsPtr=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_dims_"+tName));
                        Value dataPtr=loadTensorDataPtr(tName);
                        Value total=loadTensorTotal(tName);
                        b.create<LLVM::StoreOp>(c.loc,c.string(tName),c.gep(descTy,slot,ArrayRef<LLVM::GEPArg>{0,0}));
                        b.create<LLVM::StoreOp>(c.loc,c.integer(dtypeCodeV2(tm.elemType)),c.gep(descTy,slot,ArrayRef<LLVM::GEPArg>{0,1}));
                        b.create<LLVM::StoreOp>(c.loc,dimsPtr,c.gep(descTy,slot,ArrayRef<LLVM::GEPArg>{0,2}));
                        b.create<LLVM::StoreOp>(c.loc,c.integer(tm.rank),c.gep(descTy,slot,ArrayRef<LLVM::GEPArg>{0,3}));
                        b.create<LLVM::StoreOp>(c.loc,dataPtr,c.gep(descTy,slot,ArrayRef<LLVM::GEPArg>{0,4}));
                        b.create<LLVM::StoreOp>(c.loc,total,c.gep(descTy,slot,ArrayRef<LLVM::GEPArg>{0,5}));
                    }
                };
                populate(inArr,inArrTy,ins);
                populate(outArr,outArrTy,outs);
                std::string pref;
                for(auto kind:mDecl->backend_preference) { if(!pref.empty()) pref+=','; pref+=backend(kind).str(); }
                Value status=c.call("short_ai_infer_v2",b.getI32Type(),
                    {c.string(mDecl->path),c.string(pref),inArr,c.integer(static_cast<int64_t>(ins.size())),
                     outArr,c.integer(static_cast<int64_t>(outs.size()))}).getResult();
                failureIf(boolValue(status),"SHD7030","AI runtime v2 did not execute inference");
            }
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
            SmallVector<Value> args; for(const auto &str:s.strings) args.push_back(c.string(str));
            c.call("printf",b.getI32Type(),{c.string("AI inference request: model=%s shape=%s input=%s\n"),args[0],args[1],args[2]},true);
            auto status=c.call("short_ai_infer_legacy",b.getI32Type(),args).getResult();
            failureIf(boolValue(status),"SHD7030","AI runtime did not execute inference");break;
        }
        case S::Kind::GreenReport: {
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
            modelDecls[m.name]=&m;
            if(m.aot) {
                aotModels[m.name]=&*m.aot;
                models[m.name]->setAttr("shorthand.execution",b.getStringAttr("experimental_aot_f32_v1"));
                models[m.name]->setAttr("shorthand.snapshot_sha256",b.getStringAttr(m.aot->sha256));
                models[m.name]->setAttr("shorthand.artifact_symbol",b.getStringAttr(aotSymbol(*m.aot)));
                models[m.name]->setAttr("shorthand.workspace_elements",b.getI64IntegerAttr(m.aot->batch*m.aot->outputs));
                emitAffineKernel(c,*m.aot);
            } else if(p.aot_mode==sir::AotMode::Hybrid) models[m.name]->setAttr("shorthand.execution",b.getStringAttr("requires_real_backend_validation"));
        }
        for(const auto &t:p.tensors) {
            auto elemTy=element(t.element_type);
            if(!elemTy) return failure();
            int rank=t.rank>0?t.rank:static_cast<int>(t.shape.dims.size());
            tensors[t.name]={t.element_type,elemTy,rank,t.dynamic,t.shape.dims};
            global("__sh_tensor_data_"+t.name,c.ptr());
            global("__sh_tensor_dims_"+t.name,tensorDimsType(rank));
            global("__sh_tensor_total_"+t.name,b.getI64Type());
            global("__sh_tensor_ready_"+t.name,b.getI1Type());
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
                    if(a!=aotModels.end()) size=a->second->batch*a->second->outputs;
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
            scopes.pop_back();
        };
        // Pre-declare __sh_cleanup_all if tensors exist so failureBody can call it.
        if(!p.tensors.empty()) {
            auto cf=c.function("__sh_cleanup_all",c.voidTy(),{});
            cf.setLinkage(LLVM::Linkage::Internal);
        }
        for(const auto &f:p.functions) emitFunction(module->lookupSymbol<LLVM::LLVMFuncOp>(f.name),f.parameters,f.body,false);
        auto mainFn=c.function("main",b.getI32Type(),{});
        emitFunction(mainFn,{},p.body,true);
        if(!p.tensors.empty() || hasTrackedStrings) {
            auto cleanupFn=c.function("__sh_cleanup_all",c.voidTy(),{});
            cleanupFn.setLinkage(LLVM::Linkage::Internal);
            function=cleanupFn;
            auto *entry=c.entryBlock(cleanupFn);
            b.setInsertionPointToStart(entry);
            for(const auto &t:p.tensors) {
                auto dataAddr=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_tensor_data_"+t.name));
                Value ptr=b.create<LLVM::LoadOp>(c.loc,c.ptr(),dataAddr);
                auto *doFree=block(),*next=block();
                b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,ptr,zero(c.ptr())),doFree,next);
                b.setInsertionPointToStart(doFree);
                c.call("free",c.voidTy(),{ptr});
                b.create<LLVM::StoreOp>(c.loc,zero(c.ptr()),dataAddr);
                b.create<LLVM::BrOp>(c.loc,ValueRange{},next);
                b.setInsertionPointToStart(next);
            }
            if(hasTrackedStrings) {
                auto nodeTy=LLVM::LLVMStructType::getLiteral(b.getContext(),{c.ptr(),c.ptr()});
                auto headAddr=b.create<LLVM::AddressOfOp>(c.loc,module->lookupSymbol<LLVM::GlobalOp>("__sh_str_head"));
                Value curSlot=c.slot(c.ptr());
                b.create<LLVM::StoreOp>(c.loc,b.create<LLVM::LoadOp>(c.loc,c.ptr(),headAddr),curSlot);
                b.create<LLVM::StoreOp>(c.loc,zero(c.ptr()),headAddr);
                auto *loopCond=block(),*loopBody=block(),*loopDone=block();
                b.create<LLVM::BrOp>(c.loc,ValueRange{},loopCond);
                b.setInsertionPointToStart(loopCond);
                Value cur=b.create<LLVM::LoadOp>(c.loc,c.ptr(),curSlot);
                b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,cur,zero(c.ptr())),loopBody,loopDone);
                b.setInsertionPointToStart(loopBody);
                Value nextNode=b.create<LLVM::LoadOp>(c.loc,c.ptr(),c.gep(nodeTy,cur,ArrayRef<LLVM::GEPArg>{0,0}));
                Value strData=b.create<LLVM::LoadOp>(c.loc,c.ptr(),c.gep(nodeTy,cur,ArrayRef<LLVM::GEPArg>{0,1}));
                c.call("free",c.voidTy(),{strData});
                c.call("free",c.voidTy(),{cur});
                b.create<LLVM::StoreOp>(c.loc,nextNode,curSlot);
                b.create<LLVM::BrOp>(c.loc,ValueRange{},loopCond);
                b.setInsertionPointToStart(loopDone);
            }
            b.create<LLVM::ReturnOp>(c.loc,ValueRange{});
            // Invoke __sh_cleanup_all right before every llvm.return in main.
            mainFn.walk([&](LLVM::ReturnOp ret) {
                OpBuilder::InsertionGuard guard(b);
                b.setInsertionPoint(ret);
                b.create<LLVM::CallOp>(ret.getLoc(),cleanupFn,ValueRange{});
            });
        }
        if(invalid||failed(verify(*module))) return {};
        return std::move(module);
    }
};
}
OwningOpRef<ModuleOp> lowerSemanticIR(MLIRContext &context,const semantic_ir::ProgramIR &program) {
    std::string error;
    if(!verifySemanticIR(program,error)) { emitError(UnknownLoc::get(&context))<<error; return {}; }
    context.getOrLoadDialect<ir::ShortHandDialect>(); context.getOrLoadDialect<LLVM::LLVMDialect>();
    context.getOrLoadDialect<arith::ArithDialect>(); context.getOrLoadDialect<memref::MemRefDialect>();
    context.getOrLoadDialect<linalg::LinalgDialect>(); context.getOrLoadDialect<scf::SCFDialect>();
    context.getOrLoadDialect<cf::ControlFlowDialect>();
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
