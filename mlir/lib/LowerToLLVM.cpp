#include "ShortHand/Conversion/Lowering.h"
#include "ShortHand/IR/ShortHandOps.h"
#include "LoweringSupport.h"
#include "TensorRuntimeLowering.h"
#include "mlir/Conversion/LLVMCommon/TypeConverter.h"
#include "mlir/Conversion/FuncToLLVM/ConvertFuncToLLVM.h"
#include "mlir/Conversion/ArithToLLVM/ArithToLLVM.h"
#include "mlir/Conversion/ControlFlowToLLVM/ControlFlowToLLVM.h"
#include "mlir/Conversion/MemRefToLLVM/MemRefToLLVM.h"
#include "mlir/Conversion/SCFToControlFlow/SCFToControlFlow.h"
#include "mlir/Conversion/ReconcileUnrealizedCasts/ReconcileUnrealizedCasts.h"
#include "mlir/Dialect/Arith/IR/Arith.h"
#include "mlir/Dialect/ControlFlow/IR/ControlFlow.h"
#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Dialect/Linalg/IR/Linalg.h"
#include "mlir/Dialect/Linalg/Passes.h"
#include "mlir/Dialect/MemRef/IR/MemRef.h"
#include "mlir/Dialect/SCF/IR/SCF.h"
#include "mlir/Pass/PassManager.h"
#include "mlir/Transforms/DialectConversion.h"
#include "mlir/Transforms/Passes.h"
#include "mlir/IR/Verifier.h"
#include "llvm/Config/llvm-config.h"
#include <cctype>
#include <iomanip>
#include <sstream>

using namespace mlir;
namespace shorthand::lowering {
namespace {
std::string number(double value) { std::ostringstream s; s<<std::setprecision(17)<<value; return s.str(); }
std::string jsonEscape(StringRef value) {
    std::string out;
    out.reserve(value.size() + 8);
    for (unsigned char c : value) {
        if (c == '"' || c == '\\') {
            out.push_back('\\');
            out.push_back(static_cast<char>(c));
        } else if (c == '\n')
            out += "\\n";
        else if (c == '\r')
            out += "\\r";
        else if (c == '\t')
            out += "\\t";
        else if (c >= 32 && c != 127)
            out.push_back(static_cast<char>(c));
    }
    return out;
}
std::string resolveContractPolicy(ir::GreenAIContractOp contract) {
    std::string raw;
    if (auto attr = contract->getAttrOfType<StringAttr>("policy"))
        raw = attr.str();
    else {
        const std::string mode = contract.getEvidence().getClaimsMode().str();
        const auto pos = mode.find("policy=");
        if (pos != std::string::npos) {
            const auto end = mode.find(';', pos + 7);
            raw = mode.substr(pos + 7,
                              end == std::string::npos ? std::string::npos : end - (pos + 7));
        }
    }
    std::string upper;
    for (unsigned char c : raw)
        upper.push_back(static_cast<char>(std::toupper(c)));
    if (upper == "FAST" || upper == "BALANCED" || upper == "ECO")
        return upper;
    return "ECO";
}
std::string buildContractClaimsDirective(ir::GreenAIContractOp contract) {
    std::string directive = contract.getEvidence().getClaimsMode().str();
    directive += ";energy_budget_j=" + number(contract.getEnergyBudgetJ().convertToDouble());
    directive +=
        ";carbon_budget_gco2e=" + number(contract.getCarbonBudgetGco2e().convertToDouble());
    directive += ";quality_guardrail=" + contract.getQualityGuardrail().str();
    directive += ";policy=" + resolveContractPolicy(contract);
    return directive;
}
std::string buildExecutionPlanArtifactJson(ir::GreenAIContractOp contract) {
    auto evidence = contract.getEvidence();
    std::ostringstream out;
    out << "{\"schema\":\"shorthand.energy.execution_plan.v1\"" << ",\"workload\":\""
        << jsonEscape(contract.getSymName()) << "\"" << ",\"functional_unit\":\""
        << jsonEscape(contract.getFunctionalUnit()) << "\"" << ",\"success_criteria\":\""
        << jsonEscape(contract.getSuccessCriteria()) << "\"" << ",\"quality_guardrail\":\""
        << jsonEscape(contract.getQualityGuardrail()) << "\"" << ",\"policy\":\""
        << resolveContractPolicy(contract) << "\""
        << ",\"energy_budget_j\":" << number(contract.getEnergyBudgetJ().convertToDouble())
        << ",\"carbon_budget_gco2e\":" << number(contract.getCarbonBudgetGco2e().convertToDouble())
        << ",\"carbon_factor_gco2e_per_kwh\":"
        << number(contract.getCarbonFactor().convertToDouble()) << ",\"measurement_quality\":\""
        << jsonEscape(evidence.getMeasurementQuality()) << "\"" << ",\"data_quality\":\""
        << jsonEscape(evidence.getDataQuality()) << "\"" << ",\"claims_mode\":\""
        << jsonEscape(evidence.getClaimsMode()) << "\"" << ",\"boundary\":[";
    bool first = true;
    for (auto part : contract.getBoundary()) {
        if (!first)
            out << ",";
        first = false;
        out << "\"" << jsonEscape(cast<StringAttr>(part).str()) << "\"";
    }
    out << "]" << ",\"comparative_energy_claim\":false"
        << ",\"fallback_candidate_id\":\"cpu_fp32_baseline\""
        << ",\"fallback_reason\":\"physical_energy_telemetry_pending_runtime_qualification\"}";
    return out.str();
}
void failIf(ConversionPatternRewriter &r,CodeBuilder &c,Value condition,StringRef reason,StringRef code="SHD7030") {
    Block *current=r.getInsertionBlock();
    Block *next=r.splitBlock(current,r.getInsertionPoint());
    Block *bad=r.createBlock(next);
    r.setInsertionPointToEnd(current); r.create<LLVM::CondBrOp>(c.loc,condition,bad,next);
    r.setInsertionPointToStart(bad); c.failureBody(code,reason);
    r.setInsertionPointToStart(next);
}
void checkStatus(ConversionPatternRewriter &r,CodeBuilder &c,Value status,StringRef reason) {
    failIf(r,c,r.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,status,c.integer(0)),reason);
}
Value callStrings(CodeBuilder &c,StringRef name,ArrayRef<std::string> strings) {
    SmallVector<Value> args; for(const auto &s:strings) args.push_back(c.string(s));
    return c.call(name,c.b.getI32Type(),args).getResult();
}
struct TensorPattern:OpConversionPattern<ir::TensorOp> {
    using OpConversionPattern::OpConversionPattern;
    LogicalResult matchAndRewrite(ir::TensorOp op,OpAdaptor,ConversionPatternRewriter &r) const override {
        auto type=cast<RankedTensorType>(op.getResult().getType());
        auto dense=dyn_cast<DenseElementsAttr>(op.getValue());
        if(!dense) return op.emitOpError("LLVM lowering requires dense initialized tensor data");
        auto module = op->getParentOfType<ModuleOp>();
        auto flat=dense.reshape(RankedTensorType::get({type.getNumElements()},type.getElementType()));
        auto arrayType = LLVM::LLVMArrayType::get(type.getElementType(), type.getNumElements());
        LLVM::GlobalOp global;
        {
            OpBuilder::InsertionGuard guard(r);
            unsigned index = 0;
            std::string name;
            do {
                name = ("__sh_const_tensor_" + llvm::Twine(index++)).str();
            } while (module.lookupSymbol(name));
            r.setInsertionPointToStart(module.getBody());
            global = r.create<LLVM::GlobalOp>(op.getLoc(), arrayType, true, LLVM::Linkage::Private,
                                              name, flat);
        }
        r.replaceOpWithNewOp<LLVM::AddressOfOp>(op, global);
        return success();
    }
};
struct CastPattern:OpConversionPattern<UnrealizedConversionCastOp> {
    using OpConversionPattern::OpConversionPattern;
    LogicalResult matchAndRewrite(UnrealizedConversionCastOp op,OpAdaptor adapt,ConversionPatternRewriter &r) const override {
        if(op.getNumResults()!=1||adapt.getInputs().size()!=1||getTypeConverter()->convertType(op.getResult(0).getType())!=adapt.getInputs()[0].getType()) return failure();
        r.replaceOp(op,adapt.getInputs()); return success();
    }
};
struct InferPattern:OpConversionPattern<ir::InferOp> {
    using OpConversionPattern::OpConversionPattern;
    LogicalResult matchAndRewrite(ir::InferOp op,OpAdaptor adapt,ConversionPatternRewriter &r) const override {
        auto model=SymbolTable::lookupNearestSymbolFrom<ir::ModelOp>(op,op.getModelAttr());
        if(!model) return op.emitOpError("model symbol is unresolved");
        auto signature=cast<ir::ModelType>(model.getSignature());
        auto input=signature.getInput(),output=signature.getOutput();
        if (!input.getElementType().isF32() || !output.getElementType().isF32())
            return op.emitOpError("runtime inference lowering requires float32 tensors");
        auto module=op->getParentOfType<ModuleOp>(); CodeBuilder c{r,module,op.getLoc()};
        auto outputArrayType =
            LLVM::LLVMArrayType::get(output.getElementType(), output.getNumElements());
        LLVM::GlobalOp outputGlobal;
        {
            OpBuilder::InsertionGuard guard(r);
            unsigned index = 0;
            std::string name;
            do {
                name = ("__sh_infer_out_" + llvm::Twine(index++)).str();
            } while (module.lookupSymbol(name));
            r.setInsertionPointToEnd(module.getBody());
            outputGlobal = r.create<LLVM::GlobalOp>(c.loc, outputArrayType, false,
                                                    LLVM::Linkage::Internal, name, Attribute());
            auto *entry = new Block;
            outputGlobal.getInitializerRegion().push_back(entry);
            r.setInsertionPointToStart(entry);
            r.create<LLVM::ReturnOp>(c.loc, r.create<LLVM::ZeroOp>(c.loc, outputArrayType));
        }
        Value inputBuffer = adapt.getInput();
        Value outputBuffer = r.create<LLVM::AddressOfOp>(c.loc, outputGlobal);
        inferTensorBuffers(c,model,inputBuffer,outputBuffer,[&](Value bad,StringRef reason){failIf(r,c,bad,reason);});
        r.replaceOp(op, outputBuffer);
        return success();
    }
};
struct MeasurePattern:OpConversionPattern<ir::GreenAIMeasureOp> {
    using OpConversionPattern::OpConversionPattern;
    LogicalResult matchAndRewrite(ir::GreenAIMeasureOp op,OpAdaptor,ConversionPatternRewriter &r) const override {
        auto contract=SymbolTable::lookupNearestSymbolFrom<ir::GreenAIContractOp>(op,op.getWorkloadAttr());
        if(!contract) return op.emitOpError("contract symbol is unresolved");
        CodeBuilder c{r,op->getParentOfType<ModuleOp>(),op.getLoc()};
        std::string boundary; for(auto part:contract.getBoundary()) { if(!boundary.empty()) boundary+=','; boundary+=cast<StringAttr>(part).str(); }
        auto evidence=contract.getEvidence();
        auto status = callStrings(
            c, "short_greenai_register_contract",
            {contract.getSymName().str(), contract.getFunctionalUnit().str(),
             contract.getSuccessCriteria().str(), boundary, evidence.getMeasurementQuality().str(),
             evidence.getDataQuality().str(), number(contract.getCarbonFactor().convertToDouble()),
             buildContractClaimsDirective(contract)});
        checkStatus(r,c,status,"contract registration failed");
        status=callStrings(c,"short_greenai_record_measurement",{contract.getSymName().str(),op.getBackend().getName().str(),std::to_string(op.getInferencesAttr().getInt()),
            number(op.getWatts().convertToDouble()),number(op.getSeconds().convertToDouble())});
        checkStatus(r,c,status,"declared measurement recording failed");
        r.eraseOp(op); return success();
    }
};
SmallVector<Type> compositeFields(ir::CompositeType type) {
    auto *ctx=type.getContext(); SmallVector<Type> fields;
    StringRef kind=type.getKind();
    if(kind=="enum"||kind=="option"||kind=="result") fields.push_back(IntegerType::get(ctx,32));
    if(kind=="slice") return {LLVM::LLVMPointerType::get(ctx),IntegerType::get(ctx,64)};
    for(auto field:type.getFields()) fields.push_back(cast<TypeAttr>(field).getValue());
    return fields;
}
void checkComposite(ConversionPatternRewriter &r,CodeBuilder &c,ir::CompositeType type,Value tag,Value pointer={}) {
    StringRef kind=type.getKind();
    if(kind=="enum"||kind=="option"||kind=="result") {
        auto low=r.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,tag,c.integer(0));
        auto high=r.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sge,tag,c.integer(kind=="enum"?type.getNames().size():2));
        failIf(r,c,r.create<LLVM::OrOp>(c.loc,low,high),"invalid composite tag","SHD7031");
    } else if(kind=="slice") {
        auto negative=r.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::slt,tag,c.integer(0,64));
        auto nonempty=r.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::sgt,tag,c.integer(0,64));
        auto null=r.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::eq,pointer,r.create<LLVM::ZeroOp>(c.loc,c.ptr()));
        failIf(r,c,r.create<LLVM::OrOp>(c.loc,negative,r.create<LLVM::AndOp>(c.loc,nonempty,null)),"invalid borrowed slice descriptor","SHD7002");
    }
}
struct ValuePattern:OpConversionPattern<ir::ValueOp> {
    using OpConversionPattern::OpConversionPattern;
    LogicalResult matchAndRewrite(ir::ValueOp op,OpAdaptor adapt,ConversionPatternRewriter &r) const override {
        auto type=op.getResult().getType(); CodeBuilder c{r,op->getParentOfType<ModuleOp>(),op.getLoc()};
        StringRef kind=type.getKind();
        if(kind=="enum"||kind=="option"||kind=="result") checkComposite(r,c,type,adapt.getFields()[0]);
        else if(kind=="slice") checkComposite(r,c,type,adapt.getFields()[1],adapt.getFields()[0]);
        Value value=r.create<LLVM::ZeroOp>(c.loc,getTypeConverter()->convertType(type));
        for(auto field:llvm::enumerate(adapt.getFields())) value=r.create<LLVM::InsertValueOp>(c.loc,value,field.value(),ArrayRef<int64_t>{static_cast<int64_t>(field.index())});
        r.replaceOp(op,value); return success();
    }
};
struct ProjectPattern:OpConversionPattern<ir::ProjectOp> {
    using OpConversionPattern::OpConversionPattern;
    LogicalResult matchAndRewrite(ir::ProjectOp op,OpAdaptor adapt,ConversionPatternRewriter &r) const override {
        auto type=op.getValue().getType(); CodeBuilder c{r,op->getParentOfType<ModuleOp>(),op.getLoc()};
        StringRef kind=type.getKind(); int64_t index=op.getIndexAttr().getInt();
        if(kind=="enum"||kind=="option"||kind=="result") {
            auto tag=r.create<LLVM::ExtractValueOp>(c.loc,adapt.getValue(),ArrayRef<int64_t>{0});
            checkComposite(r,c,type,tag);
            if(index>0) {
                int64_t expected=kind=="option"?1:index-1;
                failIf(r,c,r.create<LLVM::ICmpOp>(c.loc,LLVM::ICmpPredicate::ne,tag,c.integer(expected)),"inactive option/result payload","SHD7031");
            }
        } else if(kind=="slice") {
            auto ptr=r.create<LLVM::ExtractValueOp>(c.loc,adapt.getValue(),ArrayRef<int64_t>{0});
            auto length=r.create<LLVM::ExtractValueOp>(c.loc,adapt.getValue(),ArrayRef<int64_t>{1});
            checkComposite(r,c,type,length,ptr);
        }
        r.replaceOpWithNewOp<LLVM::ExtractValueOp>(op,adapt.getValue(),ArrayRef<int64_t>{index}); return success();
    }
};
struct UpdatePattern:OpConversionPattern<ir::UpdateOp> {
    using OpConversionPattern::OpConversionPattern;
    LogicalResult matchAndRewrite(ir::UpdateOp op,OpAdaptor adapt,ConversionPatternRewriter &r) const override {
        r.replaceOpWithNewOp<LLVM::InsertValueOp>(op,adapt.getRecord(),adapt.getValue(),ArrayRef<int64_t>{op.getIndexAttr().getInt()}); return success();
    }
};
struct LegalizeLLVMFuncBlockArgs:OpConversionPattern<LLVM::LLVMFuncOp> {
    using OpConversionPattern::OpConversionPattern;
    LogicalResult matchAndRewrite(LLVM::LLVMFuncOp op,OpAdaptor,ConversionPatternRewriter &r) const override {
        if(failed(r.convertRegionTypes(&op.getBody(),*getTypeConverter()))) return failure();
        r.modifyOpInPlace(op,[]{});
        return success();
    }
};
struct LowerPass:PassWrapper<LowerPass,OperationPass<ModuleOp>> {
    MLIR_DEFINE_EXPLICIT_INTERNAL_INLINE_TYPE_ID(LowerPass)
    StringRef getArgument() const final { return "lower-shorthand-to-llvm"; }
    StringRef getDescription() const final { return "Lower verified ShortHand operations and checked runtime calls to LLVM"; }
    void getDependentDialects(DialectRegistry &registry) const override {
        registry.insert<LLVM::LLVMDialect, memref::MemRefDialect, arith::ArithDialect,
                        cf::ControlFlowDialect, scf::SCFDialect, linalg::LinalgDialect>();
    }
    void runOnOperation() override {
        auto module=getOperation(); auto *ctx=&getContext();
        if(failed(verify(module))) { signalPassFailure(); return; }
        bool invalidPlacement=false;
        module.walk([&](Operation *op) {
            if(isa<ir::TensorOp,ir::InferOp,ir::GreenAIMeasureOp,ir::ValueOp,ir::ProjectOp,ir::UpdateOp>(op) &&
               !op->getParentOfType<LLVM::LLVMFuncOp>() && !op->getParentOfType<func::FuncOp>()) {
                op->emitError("executable ShortHand operations require a function body for LLVM lowering");
                invalidPlacement=true;
            }
        });
        if(invalidPlacement) { signalPassFailure(); return; }
        // A module must not impersonate the runtime or change a C entry signature.
        const auto ptr=LLVM::LLVMPointerType::get(ctx); OpBuilder b(ctx);
        auto check=[&](StringRef name,Type ret,ArrayRef<Type> args,bool variadic=false)->LogicalResult {
            auto *symbol=module.lookupSymbol(name); if(!symbol) return success();
            auto fn=dyn_cast<LLVM::LLVMFuncOp>(symbol);
            if(!fn||!fn.isExternal()||fn.getFunctionType()!=LLVM::LLVMFunctionType::get(ret,args,variadic)) return module.emitError()<<"runtime ABI symbol conflict: "<<name;
            return success();
        };
        const bool windows=targetTriple(module).isOSWindows();
        SmallVector<Type> modelArgs(8, ptr), tensorArgs(5, ptr), contractArgs(8, ptr),
            measureArgs(5, ptr), prepareArgs(4, ptr);
        if (failed(check("short_ai_register_model", b.getI32Type(), modelArgs)) ||
            failed(check("short_ai_register_tensor", b.getI32Type(), tensorArgs)) ||
            failed(check("short_greenai_register_contract", b.getI32Type(), contractArgs)) ||
            failed(check("short_greenai_record_measurement", b.getI32Type(), measureArgs)) ||
            failed(check("short_ai_infer_f32", b.getI32Type(),
                         {ptr, ptr, ptr, b.getI32Type(), ptr, ptr, b.getI32Type(), ptr})) ||
            failed(check("short_ai_infer_v2", b.getI32Type(),
                         {ptr, ptr, ptr, b.getI32Type(), ptr, b.getI32Type()})) ||
            failed(check("short_ai_prepare_handle", b.getI32Type(), prepareArgs)) ||
            failed(check("short_ai_infer_f32_handle", b.getI32Type(),
                         {ptr, ptr, b.getI32Type(), ptr, b.getI32Type(), ptr})) ||
            failed(check(windows ? "_write" : "write", b.getIntegerType(windows ? 32 : 64),
                         {b.getI32Type(), ptr, b.getIntegerType(windows ? 32 : 64)})) ||
            failed(check("exit", LLVM::LLVMVoidType::get(ctx), {b.getI32Type()}))) {
            signalPassFailure();
            return;
        }
        LLVMTypeConverter converter(ctx);
        converter.addConversion([&](RankedTensorType type) -> Type {
            if (!type.hasStaticShape() || type.getRank() == 0 || type.getEncoding() ||
                type.getNumElements() <= 0)
                return {};
            return LLVM::LLVMPointerType::get(ctx);
        });
        converter.addConversion([&](ir::CompositeType type)->Type { return LLVM::LLVMStructType::getLiteral(ctx,compositeFields(type)); });
        RewritePatternSet patterns(ctx);
        patterns.add<TensorPattern,InferPattern,MeasurePattern,CastPattern,ValuePattern,ProjectPattern,UpdatePattern,LegalizeLLVMFuncBlockArgs>(converter,ctx);
        populateFuncToLLVMConversionPatterns(converter,patterns);
        arith::populateArithToLLVMConversionPatterns(converter,patterns);
        cf::populateControlFlowToLLVMConversionPatterns(converter,patterns);
        populateFinalizeMemRefToLLVMConversionPatterns(converter,patterns);
        ConversionTarget target(*ctx);
        target.addLegalDialect<LLVM::LLVMDialect>(); target.addLegalOp<ModuleOp,ir::ModelOp,ir::GreenAIContractOp>();
        target.addDynamicallyLegalOp<LLVM::LLVMFuncOp>([&](LLVM::LLVMFuncOp fn) {
            for(Block &blk:fn.getBody())
                for(BlockArgument arg:blk.getArguments())
                    if(!converter.isLegal(arg.getType())) return false;
            return true;
        });
        target.addIllegalDialect<ir::ShortHandDialect,memref::MemRefDialect,arith::ArithDialect,cf::ControlFlowDialect>(); target.addIllegalOp<UnrealizedConversionCastOp>();
        if(failed(applyFullConversion(module,target,std::move(patterns)))) { signalPassFailure(); return; }
        finalizeModuleInit(module);
        SmallVector<Operation *> declarations;
        module.walk([&](Operation *op) { if(isa<ir::ModelOp,ir::GreenAIContractOp>(op)) declarations.push_back(op); });
        for(auto *op:declarations) {
            b.setInsertionPoint(op); CodeBuilder c{b,module,op->getLoc()}; std::string text; llvm::raw_string_ostream stream(text); op->print(stream);
            auto global = c.stringGlobal(text, "__sh_declaration_");
            global.setSectionAttr(b.getStringAttr(metadataSection(module)));
            if (auto contract = dyn_cast<ir::GreenAIContractOp>(op)) {
                auto planGlobal =
                    c.stringGlobal(buildExecutionPlanArtifactJson(contract), "__sh_energy_plan_");
                planGlobal.setSectionAttr(b.getStringAttr(metadataSection(module)));
            }
            op->erase();
        }
        SmallVector<LLVM::GlobalOp> metadata;
        for(auto global:module.getOps<LLVM::GlobalOp>()) if(global.getSection().value_or("")==metadataSection(module)) metadata.push_back(global);
        if(!metadata.empty()) {
            if(module.lookupSymbol("llvm.used")) { module.emitError("reserved llvm.used conflicts with retained ShortHand metadata"); signalPassFailure(); return; }
            b.setInsertionPointToEnd(module.getBody()); auto loc=module.getLoc(); auto array=LLVM::LLVMArrayType::get(ptr,metadata.size());
            auto used=b.create<LLVM::GlobalOp>(loc,array,false,LLVM::Linkage::Appending,"llvm.used",Attribute()); used.setSectionAttr(b.getStringAttr("llvm.metadata"));
            auto *entry=new Block; used.getInitializerRegion().push_back(entry); b.setInsertionPointToStart(entry); Value value=b.create<LLVM::ZeroOp>(loc,array);
            for(auto item:llvm::enumerate(metadata)) { Value address=b.create<LLVM::AddressOfOp>(loc,item.value()); value=b.create<LLVM::InsertValueOp>(loc,value,address,ArrayRef<int64_t>{static_cast<int64_t>(item.index())}); }
            b.create<LLVM::ReturnOp>(loc,value);
        }
        if(failed(verify(module))) signalPassFailure();
    }
};
}
std::unique_ptr<Pass> createLowerToLLVMPass() { return std::make_unique<LowerPass>(); }
void registerLoweringPasses() { PassRegistration<LowerPass>(); }
LogicalResult lowerToLLVM(ModuleOp module,bool optimize) {
    PassManager manager(module.getContext()); manager.enableVerifier(true);
    manager.addPass(createConvertLinalgToLoopsPass());
#if LLVM_VERSION_MAJOR >= 20
    manager.addPass(createSCFToControlFlowPass());
#else
    manager.addPass(createConvertSCFToCFPass());
#endif
    manager.addPass(createLowerToLLVMPass());
    manager.addPass(createReconcileUnrealizedCastsPass());
    if(optimize) { manager.addPass(createCanonicalizerPass()); manager.addPass(createCSEPass()); }
    return manager.run(module);
}
}
