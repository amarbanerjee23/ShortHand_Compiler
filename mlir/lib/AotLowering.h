#pragma once
#include "LoweringSupport.h"
#include "ShortHand/SemanticIR.h"
#include <cmath>
#include <limits>
namespace shorthand::lowering {
inline std::string aotSymbol(const semantic_ir::AffineKernel &a){return "__sh_aot_v1_"+a.sha256;}
// Conservative upper bound M on |input[i]| guaranteeing every intermediate
// product, running sum and biased FP32 output stays finite. Returns -1.0f when
// direct-to-output must be disabled and staged workspace writes are required.
inline float safeInputBound(const semantic_ir::AffineKernel &a) {
    const double fltMax=static_cast<double>(std::numeric_limits<float>::max());
    const double headroomLimit=0.99*fltMax;
    double bound=fltMax;
    for(std::size_t col=0;col<a.outputs;++col) {
        const double absBias=std::fabs(static_cast<double>(a.bias[col]));
        double weightSum=0.0;
        for(std::size_t k=0;k<a.inputs;++k)
            weightSum+=std::fabs(static_cast<double>(a.weights[k*a.outputs+col]));
        if(weightSum==0.0) continue;
        if(absBias>=headroomLimit) return -1.0f;
        // 1.005 covers worst-case (1+2^-24)^(inputs+1) rounding for inputs<=65536.
        const double colBound=(headroomLimit-absBias)/(weightSum*1.005);
        if(colBound<bound) bound=colBound;
    }
    if(!(bound>0.0)) return -1.0f;
    if(bound>=fltMax) return std::numeric_limits<float>::max();
    float result=static_cast<float>(bound);
    if(static_cast<double>(result)>bound) result=std::nextafter(result,0.0f);
    return result;
}
inline void emitAffineKernel(CodeBuilder &c,const semantic_ir::AffineKernel &a) {
    using namespace mlir;
    auto &b=c.b;const auto name=aotSymbol(a);if(c.module.lookupSymbol(name)) return;
    OpBuilder::InsertionGuard guard(b);
    auto constant=[&](StringRef suffix,const std::vector<float> &values){
        b.setInsertionPointToEnd(c.module.getBody());auto type=LLVM::LLVMArrayType::get(b.getF32Type(),values.size());
        auto data=DenseElementsAttr::get(RankedTensorType::get({static_cast<int64_t>(values.size())},b.getF32Type()),ArrayRef<float>(values));
        auto global=b.create<LLVM::GlobalOp>(c.loc,type,true,LLVM::Linkage::Private,name+suffix.str(),Attribute());
        auto *block=new Block;global.getInitializerRegion().push_back(block);b.setInsertionPointToStart(block);
        auto value=b.create<LLVM::ConstantOp>(c.loc,type,data);b.create<LLVM::ReturnOp>(c.loc,value.getResult());return global;
    };
    auto weights=constant("_weights",a.weights),bias=constant("_bias",a.bias);
    auto fn=c.function(name,b.getI32Type(),{c.ptr(),b.getI64Type(),c.ptr(),b.getI64Type(),c.ptr(),b.getI64Type()});
    auto *entry=c.entryBlock(fn);auto block=[&](){auto *v=new Block;fn.getBody().push_back(v);return v;};
    auto *denied=block(),*outer=block(),*inner=block(),*multiply=block(),*store=block(),*commit=block(),*directDone=block(),*stagedCommit=block();
    outer->addArgument(b.getI64Type(),c.loc);inner->addArgument(b.getI64Type(),c.loc);inner->addArgument(b.getF32Type(),c.loc);
    b.setInsertionPointToStart(entry);auto directSlot=c.slot(b.getI32Type());b.setInsertionPointToEnd(entry);
    auto input=entry->getArgument(0),output=entry->getArgument(2),workspace=entry->getArgument(4);
    auto safeBound=b.create<LLVM::ConstantOp>(c.loc,b.getF32Type(),b.getF32FloatAttr(safeInputBound(a)));
    auto status=c.call("sh_aot_v1_prepare_direct",b.getI32Type(),{input,entry->getArgument(1),output,entry->getArgument(3),workspace,entry->getArgument(5),c.integer(a.batch*a.inputs,64),c.integer(a.batch*a.outputs,64),safeBound,directSlot}).getResult();
    auto directFlag=b.create<LLVM::LoadOp>(c.loc,b.getI32Type(),directSlot);
    auto useDirect=b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,directFlag,c.integer(0));
    auto dest=b.create<LLVM::SelectOp>(c.loc,useDirect,output,workspace);
    auto wp=b.create<LLVM::AddressOfOp>(c.loc,weights),bp=b.create<LLVM::AddressOfOp>(c.loc,bias);auto zero=c.integer(0,64);
    b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,status,c.integer(0)),denied,ValueRange{},outer,ValueRange{zero});
    b.setInsertionPointToStart(denied);b.create<LLVM::ReturnOp>(c.loc,status);
    b.setInsertionPointToStart(outer);auto index=outer->getArgument(0);
    auto row=b.create<LLVM::UDivOp>(c.loc,index,c.integer(a.outputs,64));auto column=b.create<LLVM::URemOp>(c.loc,index,c.integer(a.outputs,64));auto begin=b.create<LLVM::MulOp>(c.loc,row,c.integer(a.inputs,64));
    auto fpzero=b.create<LLVM::ConstantOp>(c.loc,b.getF32Type(),b.getF32FloatAttr(0));
    b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ult,index,c.integer(a.batch*a.outputs,64)),inner,ValueRange{zero,fpzero},commit,ValueRange{});
    b.setInsertionPointToStart(inner);auto k=inner->getArgument(0),sum=inner->getArgument(1);
    b.create<LLVM::CondBrOp>(c.loc,b.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ult,k,c.integer(a.inputs,64)),multiply,store);
    b.setInsertionPointToStart(multiply);auto xi=b.create<LLVM::AddOp>(c.loc,begin,k);auto wi=b.create<LLVM::AddOp>(c.loc,b.create<LLVM::MulOp>(c.loc,k,c.integer(a.outputs,64)),column);
    auto x=b.create<LLVM::LoadOp>(c.loc,b.getF32Type(),c.gep(b.getF32Type(),input,{xi.getResult()}));auto w=b.create<LLVM::LoadOp>(c.loc,b.getF32Type(),c.gep(b.getF32Type(),wp,{wi.getResult()}));
    // Strict increasing-k FP32 reduction; no fast-math, FMA or reassociation.
    auto product=b.create<LLVM::FMulOp>(c.loc,x,w);auto next=b.create<LLVM::FAddOp>(c.loc,sum,product);
    b.create<LLVM::BrOp>(c.loc,ValueRange{b.create<LLVM::AddOp>(c.loc,k,c.integer(1,64)),next},inner);
    b.setInsertionPointToStart(store);auto bv=b.create<LLVM::LoadOp>(c.loc,b.getF32Type(),c.gep(b.getF32Type(),bp,{column.getResult()}));auto result=b.create<LLVM::FAddOp>(c.loc,sum,bv);
    b.create<LLVM::StoreOp>(c.loc,result,c.gep(b.getF32Type(),dest,{index}));b.create<LLVM::BrOp>(c.loc,ValueRange{b.create<LLVM::AddOp>(c.loc,index,c.integer(1,64))},outer);
    b.setInsertionPointToStart(commit);b.create<LLVM::CondBrOp>(c.loc,useDirect,directDone,ValueRange{},stagedCommit,ValueRange{});
    b.setInsertionPointToStart(directDone);b.create<LLVM::ReturnOp>(c.loc,c.integer(0));
    b.setInsertionPointToStart(stagedCommit);auto committed=c.call("sh_aot_v1_commit",b.getI32Type(),{output,entry->getArgument(3),workspace,entry->getArgument(5)}).getResult();b.create<LLVM::ReturnOp>(c.loc,committed);
}
}
