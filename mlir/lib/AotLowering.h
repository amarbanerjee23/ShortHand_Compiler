#pragma once
#include "LoweringSupport.h"
#include "ShortHand/SemanticIR.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
namespace shorthand::lowering {
inline std::string aotSymbol(const semantic_ir::AffineKernel &a){return "__sh_aot_v1_"+a.sha256;}
// Conservative upper bound M on |input[i]| guaranteeing every intermediate
// product, running sum and biased FP32 output stays finite. Returns -1.0f when
// direct-to-output must be disabled and staged workspace writes are required.
inline float safeInputBound(const semantic_ir::AffineLayer &a) {
    const double fltMax = static_cast<double>(std::numeric_limits<float>::max());
    const double headroomLimit = 0.99 * fltMax;
    double bound = fltMax;
    for (std::size_t col = 0; col < a.outputs; ++col) {
        const double absBias = a.bias.empty() ? 0.0 : std::fabs(static_cast<double>(a.bias[col]));
        double weightSum = 0.0;
        for (std::size_t k = 0; k < a.inputs; ++k)
            weightSum += std::fabs(static_cast<double>(a.weights[k * a.outputs + col]));
        if (weightSum == 0.0)
            continue;
        if (absBias >= headroomLimit)
            return -1.0f;
        // 1.005 covers worst-case (1+2^-24)^(inputs+1) rounding for inputs<=65536.
        const double colBound = (headroomLimit - absBias) / (weightSum * 1.005);
        if (colBound < bound)
            bound = colBound;
    }
    if (!(bound > 0.0))
        return -1.0f;
    if (bound >= fltMax)
        return std::numeric_limits<float>::max();
    float result = static_cast<float>(bound);
    if (static_cast<double>(result) > bound)
        result = std::nextafter(result, 0.0f);
    return result;
}
inline void emitAffineKernel(CodeBuilder &c,const semantic_ir::AffineKernel &a) {
    using namespace mlir;
    auto &b=c.b;const auto name=aotSymbol(a);if(c.module.lookupSymbol(name)) return;
    OpBuilder::InsertionGuard guard(b);
    const auto layers = a.effectiveLayers();
    const std::size_t numLayers = layers.size();
    const std::size_t expectedInput = a.inputElements();
    const std::size_t expectedOutput = a.outputElements();
    const std::size_t requiredWorkspace = a.workspaceElements();

    // Fast path for standard single-layer non-transposed affine kernel with bias and no activation:
    // strict-FP 4-row register-tiled SIMD kernel + direct-to-output fast path.
    if (numLayers == 1 && !layers[0].trans_a && !layers[0].trans_b && layers[0].alpha == 1.0f &&
        layers[0].beta == 1.0f && layers[0].activation == semantic_ir::ActivationKind::None &&
        !layers[0].bias.empty()) {
        const auto &layer = layers[0];
        constexpr std::size_t kVecWidth = 8;
        const std::size_t m = layer.m, kDim = layer.inputs, n = layer.outputs;
        const std::size_t nPad = ((n + kVecWidth - 1) / kVecWidth) * kVecWidth;
        const std::size_t fullCols = (n / kVecWidth) * kVecWidth;
        const std::size_t remCols = n - fullCols;
        const std::size_t mFull = (m / 4) * 4;
        std::vector<float> paddedWeights(kDim * nPad, 0.0f);
        for (std::size_t ki = 0; ki < kDim; ++ki)
            for (std::size_t col = 0; col < n; ++col)
                paddedWeights[ki * nPad + col] = layer.weights[ki * n + col];
        std::vector<float> paddedBias(nPad, 0.0f);
        for (std::size_t col = 0; col < n; ++col)
            paddedBias[col] = layer.bias[col];
        auto constant = [&](StringRef suffix, const std::vector<float> &values) {
            b.setInsertionPointToEnd(c.module.getBody());
            auto type = LLVM::LLVMArrayType::get(b.getF32Type(), values.size());
            auto data = DenseElementsAttr::get(
                RankedTensorType::get({static_cast<int64_t>(values.size())}, b.getF32Type()),
                ArrayRef<float>(values));
            auto global = b.create<LLVM::GlobalOp>(c.loc, type, true, LLVM::Linkage::Private,
                                                   name + suffix.str(), Attribute());
            global.setAlignment(64);
            auto *block = new Block;
            global.getInitializerRegion().push_back(block);
            b.setInsertionPointToStart(block);
            auto value = b.create<LLVM::ConstantOp>(c.loc, type, data);
            b.create<LLVM::ReturnOp>(c.loc, value.getResult());
            return global;
        };
        auto weights = constant("_weights", paddedWeights), bias = constant("_bias", paddedBias);

        // Internal compute kernel: sh_aot_v1_prepare proves input and workspace are disjoint.
        auto kernelFn = c.function(name + "_kernel", c.voidTy(), {c.ptr(), c.ptr()});
        kernelFn.setLinkage(LLVM::Linkage::Internal);
        kernelFn.setArgAttr(0, "llvm.noalias", b.getUnitAttr());
        kernelFn.setArgAttr(0, "llvm.readonly", b.getUnitAttr());
        kernelFn.setArgAttr(1, "llvm.noalias", b.getUnitAttr());
        auto *kEntry = c.entryBlock(kernelFn);
        auto kBlock = [&]() {
            auto *v = new Block;
            kernelFn.getBody().push_back(v);
            return v;
        };
        b.setInsertionPointToStart(kEntry);
        auto kInput = kEntry->getArgument(0), kWork = kEntry->getArgument(1);
        auto wp = b.create<LLVM::AddressOfOp>(c.loc, weights).getResult();
        auto bp = b.create<LLVM::AddressOfOp>(c.loc, bias).getResult();

        auto emitColBlock = [&](Value rowBase, std::size_t numRows, Value colOffset,
                                std::size_t vecWidth, std::size_t storeWidth, Block *&cur) {
            b.setInsertionPointToEnd(cur);
            auto vecTy = VectorType::get({static_cast<int64_t>(vecWidth)}, b.getF32Type());
            auto zeroVec = b.create<LLVM::ZeroOp>(c.loc, vecTy).getResult();
            auto poisonVec = b.create<LLVM::PoisonOp>(c.loc, vecTy).getResult();
            llvm::SmallVector<Value, 4> inRowBase, outRowBase;
            for (std::size_t r = 0; r < numRows; ++r) {
                Value rIdx = r == 0 ? rowBase
                                    : b.create<LLVM::AddOp>(c.loc, rowBase,
                                                            c.integer(static_cast<int64_t>(r), 64))
                                          .getResult();
                inRowBase.push_back(
                    b.create<LLVM::MulOp>(c.loc, rIdx, c.integer(static_cast<int64_t>(kDim), 64))
                        .getResult());
                Value rowOut =
                    b.create<LLVM::MulOp>(c.loc, rIdx, c.integer(static_cast<int64_t>(n), 64))
                        .getResult();
                outRowBase.push_back(b.create<LLVM::AddOp>(c.loc, rowOut, colOffset).getResult());
            }
            auto *kHdr = kBlock(), *kBody = kBlock(), *kExit = kBlock();
            kHdr->addArgument(b.getI64Type(), c.loc);
            for (std::size_t r = 0; r < numRows; ++r)
                kHdr->addArgument(vecTy, c.loc);
            llvm::SmallVector<Value, 5> initArgs;
            initArgs.push_back(c.integer(0, 64));
            for (std::size_t r = 0; r < numRows; ++r)
                initArgs.push_back(zeroVec);
            b.create<LLVM::BrOp>(c.loc, initArgs, kHdr);

            b.setInsertionPointToStart(kHdr);
            auto ki = kHdr->getArgument(0);
            auto kCond = b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, ki,
                                                c.integer(static_cast<int64_t>(kDim), 64));
            b.create<LLVM::CondBrOp>(c.loc, kCond, kBody, ValueRange{}, kExit, ValueRange{});

            b.setInsertionPointToStart(kBody);
            auto wOff =
                b.create<LLVM::AddOp>(
                     c.loc,
                     b.create<LLVM::MulOp>(c.loc, ki, c.integer(static_cast<int64_t>(nPad), 64)),
                     colOffset)
                    .getResult();
            auto wVec = b.create<LLVM::LoadOp>(c.loc, vecTy, c.gep(b.getF32Type(), wp, {wOff}));
            wVec.setAlignment(32);
            llvm::SmallVector<int32_t, 8> splatMask(vecWidth, 0);
            auto idx0 = c.integer(0, 32);
            llvm::SmallVector<Value, 5> nextArgs;
            nextArgs.push_back(b.create<LLVM::AddOp>(c.loc, ki, c.integer(1, 64)).getResult());
            // Strict increasing-k FP32 vector reduction; no fast-math, FMA, or reassociation.
            for (std::size_t r = 0; r < numRows; ++r) {
                auto xi = b.create<LLVM::AddOp>(c.loc, inRowBase[r], ki).getResult();
                auto xLoad = b.create<LLVM::LoadOp>(c.loc, b.getF32Type(),
                                                    c.gep(b.getF32Type(), kInput, {xi}));
                xLoad.setAlignment(4);
                auto xIns =
                    b.create<LLVM::InsertElementOp>(c.loc, poisonVec, xLoad.getResult(), idx0);
                auto xVec =
                    b.create<LLVM::ShuffleVectorOp>(c.loc, xIns.getResult(), poisonVec, splatMask);
                auto prod = b.create<LLVM::FMulOp>(c.loc, xVec.getResult(), wVec.getResult());
                auto acc =
                    b.create<LLVM::FAddOp>(c.loc, kHdr->getArgument(1 + r), prod.getResult());
                nextArgs.push_back(acc.getResult());
            }
            b.create<LLVM::BrOp>(c.loc, nextArgs, kHdr);

            b.setInsertionPointToStart(kExit);
            auto bVec =
                b.create<LLVM::LoadOp>(c.loc, vecTy, c.gep(b.getF32Type(), bp, {colOffset}));
            bVec.setAlignment(32);
            for (std::size_t r = 0; r < numRows; ++r) {
                auto res = b.create<LLVM::FAddOp>(c.loc, kHdr->getArgument(1 + r), bVec.getResult())
                               .getResult();
                if (storeWidth == vecWidth) {
                    auto st = b.create<LLVM::StoreOp>(
                        c.loc, res, c.gep(b.getF32Type(), kWork, {outRowBase[r]}));
                    st.setAlignment(4);
                } else {
                    for (std::size_t lane = 0; lane < storeWidth; ++lane) {
                        auto elem = b.create<LLVM::ExtractElementOp>(
                            c.loc, res, c.integer(static_cast<int64_t>(lane), 32));
                        Value dst =
                            lane == 0
                                ? outRowBase[r]
                                : b.create<LLVM::AddOp>(c.loc, outRowBase[r],
                                                        c.integer(static_cast<int64_t>(lane), 64))
                                      .getResult();
                        auto st = b.create<LLVM::StoreOp>(c.loc, elem.getResult(),
                                                          c.gep(b.getF32Type(), kWork, {dst}));
                        st.setAlignment(4);
                    }
                }
            }
            cur = kExit;
        };

        auto emitColPair = [&](Value rowBase, std::size_t numRows, std::size_t tailWidth,
                               std::size_t storeTail, Block *&cur) {
            b.setInsertionPointToEnd(cur);
            auto vecTy0 = VectorType::get({static_cast<int64_t>(kVecWidth)}, b.getF32Type());
            auto vecTy1 = VectorType::get({static_cast<int64_t>(tailWidth)}, b.getF32Type());
            auto zero0 = b.create<LLVM::ZeroOp>(c.loc, vecTy0).getResult();
            auto zero1 = b.create<LLVM::ZeroOp>(c.loc, vecTy1).getResult();
            auto poison0 = b.create<LLVM::PoisonOp>(c.loc, vecTy0).getResult();
            auto poison1 = b.create<LLVM::PoisonOp>(c.loc, vecTy1).getResult();
            llvm::SmallVector<Value, 4> inRowBase, outRowBase0, outRowBase1;
            for (std::size_t r = 0; r < numRows; ++r) {
                Value rIdx = r == 0 ? rowBase
                                    : b.create<LLVM::AddOp>(c.loc, rowBase,
                                                            c.integer(static_cast<int64_t>(r), 64))
                                          .getResult();
                inRowBase.push_back(
                    b.create<LLVM::MulOp>(c.loc, rIdx, c.integer(static_cast<int64_t>(kDim), 64))
                        .getResult());
                Value rowOut =
                    b.create<LLVM::MulOp>(c.loc, rIdx, c.integer(static_cast<int64_t>(n), 64))
                        .getResult();
                outRowBase0.push_back(rowOut);
                outRowBase1.push_back(
                    b.create<LLVM::AddOp>(c.loc, rowOut,
                                          c.integer(static_cast<int64_t>(kVecWidth), 64))
                        .getResult());
            }
            auto *kHdr = kBlock(), *kBody = kBlock(), *kExit = kBlock();
            kHdr->addArgument(b.getI64Type(), c.loc);
            for (std::size_t r = 0; r < numRows; ++r)
                kHdr->addArgument(vecTy0, c.loc);
            for (std::size_t r = 0; r < numRows; ++r)
                kHdr->addArgument(vecTy1, c.loc);
            llvm::SmallVector<Value, 9> initArgs;
            initArgs.push_back(c.integer(0, 64));
            for (std::size_t r = 0; r < numRows; ++r)
                initArgs.push_back(zero0);
            for (std::size_t r = 0; r < numRows; ++r)
                initArgs.push_back(zero1);
            b.create<LLVM::BrOp>(c.loc, initArgs, kHdr);

            b.setInsertionPointToStart(kHdr);
            auto ki = kHdr->getArgument(0);
            auto kCond = b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, ki,
                                                c.integer(static_cast<int64_t>(kDim), 64));
            b.create<LLVM::CondBrOp>(c.loc, kCond, kBody, ValueRange{}, kExit, ValueRange{});

            b.setInsertionPointToStart(kBody);
            auto wOff0 = b.create<LLVM::MulOp>(c.loc, ki, c.integer(static_cast<int64_t>(nPad), 64))
                             .getResult();
            auto wOff1 =
                b.create<LLVM::AddOp>(c.loc, wOff0, c.integer(static_cast<int64_t>(kVecWidth), 64))
                    .getResult();
            auto wVec0 = b.create<LLVM::LoadOp>(c.loc, vecTy0, c.gep(b.getF32Type(), wp, {wOff0}));
            wVec0.setAlignment(32);
            auto wVec1 = b.create<LLVM::LoadOp>(c.loc, vecTy1, c.gep(b.getF32Type(), wp, {wOff1}));
            wVec1.setAlignment(32);
            llvm::SmallVector<int32_t, 8> splatMask0(kVecWidth, 0);
            llvm::SmallVector<int32_t, 8> splatMask1(tailWidth, 0);
            auto idx0 = c.integer(0, 32);
            llvm::SmallVector<Value, 4> next0, next1;
            // Strict increasing-k FP32 vector reduction; no fast-math, FMA, or reassociation.
            for (std::size_t r = 0; r < numRows; ++r) {
                auto xi = b.create<LLVM::AddOp>(c.loc, inRowBase[r], ki).getResult();
                auto xLoad = b.create<LLVM::LoadOp>(c.loc, b.getF32Type(),
                                                    c.gep(b.getF32Type(), kInput, {xi}));
                xLoad.setAlignment(4);
                auto xIns0 =
                    b.create<LLVM::InsertElementOp>(c.loc, poison0, xLoad.getResult(), idx0);
                auto xVec0 =
                    b.create<LLVM::ShuffleVectorOp>(c.loc, xIns0.getResult(), poison0, splatMask0);
                auto prod0 = b.create<LLVM::FMulOp>(c.loc, xVec0.getResult(), wVec0.getResult());
                next0.push_back(
                    b.create<LLVM::FAddOp>(c.loc, kHdr->getArgument(1 + r), prod0.getResult())
                        .getResult());
                auto xIns1 =
                    b.create<LLVM::InsertElementOp>(c.loc, poison1, xLoad.getResult(), idx0);
                auto xVec1 =
                    b.create<LLVM::ShuffleVectorOp>(c.loc, xIns1.getResult(), poison1, splatMask1);
                auto prod1 = b.create<LLVM::FMulOp>(c.loc, xVec1.getResult(), wVec1.getResult());
                next1.push_back(b.create<LLVM::FAddOp>(c.loc, kHdr->getArgument(1 + numRows + r),
                                                       prod1.getResult())
                                    .getResult());
            }
            llvm::SmallVector<Value, 9> nextArgs;
            nextArgs.push_back(b.create<LLVM::AddOp>(c.loc, ki, c.integer(1, 64)).getResult());
            for (auto v : next0)
                nextArgs.push_back(v);
            for (auto v : next1)
                nextArgs.push_back(v);
            b.create<LLVM::BrOp>(c.loc, nextArgs, kHdr);

            b.setInsertionPointToStart(kExit);
            auto bVec0 = b.create<LLVM::LoadOp>(c.loc, vecTy0,
                                                c.gep(b.getF32Type(), bp, {c.integer(0, 64)}));
            bVec0.setAlignment(32);
            auto bVec1 = b.create<LLVM::LoadOp>(
                c.loc, vecTy1,
                c.gep(b.getF32Type(), bp, {c.integer(static_cast<int64_t>(kVecWidth), 64)}));
            bVec1.setAlignment(32);
            for (std::size_t r = 0; r < numRows; ++r) {
                auto res0 =
                    b.create<LLVM::FAddOp>(c.loc, kHdr->getArgument(1 + r), bVec0.getResult())
                        .getResult();
                auto st0 = b.create<LLVM::StoreOp>(c.loc, res0,
                                                   c.gep(b.getF32Type(), kWork, {outRowBase0[r]}));
                st0.setAlignment(4);
                auto res1 = b.create<LLVM::FAddOp>(c.loc, kHdr->getArgument(1 + numRows + r),
                                                   bVec1.getResult())
                                .getResult();
                for (std::size_t lane = 0; lane < storeTail; ++lane) {
                    auto elem = b.create<LLVM::ExtractElementOp>(
                        c.loc, res1, c.integer(static_cast<int64_t>(lane), 32));
                    Value dst =
                        lane == 0 ? outRowBase1[r]
                                  : b.create<LLVM::AddOp>(c.loc, outRowBase1[r],
                                                          c.integer(static_cast<int64_t>(lane), 64))
                                        .getResult();
                    auto st = b.create<LLVM::StoreOp>(c.loc, elem.getResult(),
                                                      c.gep(b.getF32Type(), kWork, {dst}));
                    st.setAlignment(4);
                }
            }
            cur = kExit;
        };

        auto emitRowGroup = [&](std::size_t rowBegin, std::size_t rowEnd, std::size_t rowStep,
                                Block *&cur) {
            b.setInsertionPointToEnd(cur);
            auto *rHdr = kBlock(), *rBody = kBlock(), *rExit = kBlock();
            rHdr->addArgument(b.getI64Type(), c.loc);
            b.create<LLVM::BrOp>(c.loc, ValueRange{c.integer(static_cast<int64_t>(rowBegin), 64)},
                                 rHdr);
            b.setInsertionPointToStart(rHdr);
            auto row = rHdr->getArgument(0);
            auto rCond = b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, row,
                                                c.integer(static_cast<int64_t>(rowEnd), 64));
            b.create<LLVM::CondBrOp>(c.loc, rCond, rBody, ValueRange{}, rExit, ValueRange{});
            Block *bodyCur = rBody;
            b.setInsertionPointToEnd(bodyCur);
            if (fullCols == kVecWidth && remCols > 0 && remCols <= 4) {
                emitColPair(row, rowStep, 4, remCols, bodyCur);
            } else {
                if (fullCols > 0) {
                    if (fullCols == kVecWidth) {
                        emitColBlock(row, rowStep, c.integer(0, 64), kVecWidth, kVecWidth, bodyCur);
                    } else {
                        auto *cHdr = kBlock(), *cBody = kBlock(), *cExit = kBlock();
                        cHdr->addArgument(b.getI64Type(), c.loc);
                        b.create<LLVM::BrOp>(c.loc, ValueRange{c.integer(0, 64)}, cHdr);
                        b.setInsertionPointToStart(cHdr);
                        auto col = cHdr->getArgument(0);
                        auto cCond =
                            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, col,
                                                   c.integer(static_cast<int64_t>(fullCols), 64));
                        b.create<LLVM::CondBrOp>(c.loc, cCond, cBody, ValueRange{}, cExit,
                                                 ValueRange{});
                        Block *colCur = cBody;
                        emitColBlock(row, rowStep, col, kVecWidth, kVecWidth, colCur);
                        b.setInsertionPointToEnd(colCur);
                        b.create<LLVM::BrOp>(
                            c.loc,
                            ValueRange{
                                b.create<LLVM::AddOp>(
                                     c.loc, col, c.integer(static_cast<int64_t>(kVecWidth), 64))
                                    .getResult()},
                            cHdr);
                        bodyCur = cExit;
                    }
                }
                b.setInsertionPointToEnd(bodyCur);
                if (remCols > 0) {
                    const std::size_t tailWidth = remCols <= 4 ? 4 : kVecWidth;
                    emitColBlock(row, rowStep, c.integer(static_cast<int64_t>(fullCols), 64),
                                 tailWidth, remCols, bodyCur);
                }
            }
            b.setInsertionPointToEnd(bodyCur);
            b.create<LLVM::BrOp>(
                c.loc,
                ValueRange{
                    b.create<LLVM::AddOp>(c.loc, row, c.integer(static_cast<int64_t>(rowStep), 64))
                        .getResult()},
                rHdr);
            cur = rExit;
        };

        Block *curBlock = kEntry;
        if (mFull > 0)
            emitRowGroup(0, mFull, 4, curBlock);
        if (mFull < m)
            emitRowGroup(mFull, m, 1, curBlock);
        b.setInsertionPointToEnd(curBlock);
        b.create<LLVM::ReturnOp>(c.loc, ValueRange{});

        auto fn =
            c.function(name, b.getI32Type(),
                       {c.ptr(), b.getI64Type(), c.ptr(), b.getI64Type(), c.ptr(), b.getI64Type()});
        auto *entry = c.entryBlock(fn);
        auto block = [&]() {
            auto *v = new Block;
            fn.getBody().push_back(v);
            return v;
        };
        auto *denied = block(), *compute = block(), *directDone = block(), *stagedCommit = block();
        b.setInsertionPointToStart(entry);
        auto directSlot = c.slot(b.getI32Type());
        b.setInsertionPointToEnd(entry);
        auto input = entry->getArgument(0), output = entry->getArgument(2),
             workspace = entry->getArgument(4);
        auto safeBound = b.create<LLVM::ConstantOp>(c.loc, b.getF32Type(),
                                                    b.getF32FloatAttr(safeInputBound(layer)));
        auto status = c.call("sh_aot_v1_prepare_direct", b.getI32Type(),
                             {input, entry->getArgument(1), output, entry->getArgument(3),
                              workspace, entry->getArgument(5), c.integer(expectedInput, 64),
                              c.integer(expectedOutput, 64), safeBound, directSlot})
                          .getResult();
        auto directFlag = b.create<LLVM::LoadOp>(c.loc, b.getI32Type(), directSlot);
        auto useDirect =
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, directFlag, c.integer(0));
        auto dest = b.create<LLVM::SelectOp>(c.loc, useDirect, output, workspace);
        b.create<LLVM::CondBrOp>(
            c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, status, c.integer(0)),
            denied, ValueRange{}, compute, ValueRange{});
        b.setInsertionPointToStart(denied);
        b.create<LLVM::ReturnOp>(c.loc, status);
        b.setInsertionPointToStart(compute);
        b.create<LLVM::CallOp>(c.loc, kernelFn, ValueRange{input, dest});
        b.create<LLVM::CondBrOp>(c.loc, useDirect, directDone, ValueRange{}, stagedCommit,
                                 ValueRange{});
        b.setInsertionPointToStart(directDone);
        b.create<LLVM::ReturnOp>(c.loc, c.integer(0));
        b.setInsertionPointToStart(stagedCommit);
        auto committed =
            c.call("sh_aot_v1_commit", b.getI32Type(),
                   {output, entry->getArgument(3), workspace, c.integer(expectedOutput, 64)})
                .getResult();
        b.create<LLVM::ReturnOp>(c.loc, committed);
        return;
    }

    std::size_t maxIntermediate = 0;
    for (std::size_t l = 0; l + 1 < numLayers; ++l)
        maxIntermediate = std::max(maxIntermediate, layers[l].m * layers[l].outputs);

    auto constant = [&](const std::string &suffix, const std::vector<float> &values) {
        b.setInsertionPointToEnd(c.module.getBody());
        auto type = LLVM::LLVMArrayType::get(b.getF32Type(), values.size());
        auto data=DenseElementsAttr::get(RankedTensorType::get({static_cast<int64_t>(values.size())},b.getF32Type()),ArrayRef<float>(values));
        auto global = b.create<LLVM::GlobalOp>(c.loc, type, true, LLVM::Linkage::Private,
                                               name + suffix, Attribute());
        auto *block=new Block;
        global.getInitializerRegion().push_back(block);
        b.setInsertionPointToStart(block);
        auto value=b.create<LLVM::ConstantOp>(c.loc,type,data);
        b.create<LLVM::ReturnOp>(c.loc, value.getResult());
        return global;
    };
    SmallVector<LLVM::GlobalOp> weightGlobals;
    SmallVector<std::optional<LLVM::GlobalOp>> biasGlobals;
    for (std::size_t l = 0; l < numLayers; ++l) {
        const std::string tag = numLayers == 1 ? "" : ("_l" + std::to_string(l));
        weightGlobals.push_back(constant(tag + "_weights", layers[l].weights));
        if (!layers[l].bias.empty())
            biasGlobals.push_back(constant(tag + "_bias", layers[l].bias));
        else
            biasGlobals.push_back(std::nullopt);
    }

    auto fn=c.function(name,b.getI32Type(),{c.ptr(),b.getI64Type(),c.ptr(),b.getI64Type(),c.ptr(),b.getI64Type()});
    auto *entry=c.entryBlock(fn);auto block=[&](){auto *v=new Block;fn.getBody().push_back(v);return v;};
    auto *badWorkspace = block(), *prepareBlock = block(), *denied = block(), *commit = block();
    auto f32 = b.getF32Type();
    auto i64 = b.getI64Type();
    b.setInsertionPointToStart(entry);
    auto input = entry->getArgument(0), inputCount = entry->getArgument(1);
    auto output = entry->getArgument(2), outputCount = entry->getArgument(3);
    auto workspace = entry->getArgument(4), workspaceCount = entry->getArgument(5);
    auto zero = c.integer(0, 64);
    auto tooSmall = b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, workspaceCount,
                                           c.integer(requiredWorkspace, 64));
    b.create<LLVM::CondBrOp>(c.loc, tooSmall, badWorkspace, prepareBlock);

    b.setInsertionPointToStart(badWorkspace);
    b.create<LLVM::ReturnOp>(c.loc, c.integer(1));

    b.setInsertionPointToStart(prepareBlock);
    auto status = c.call("sh_aot_v1_prepare", b.getI32Type(),
                         {input, inputCount, output, outputCount, workspace, workspaceCount,
                          c.integer(expectedInput, 64), c.integer(expectedOutput, 64)})
                      .getResult();
    Value pingA, pingB;
    if (numLayers >= 2)
        pingA = c.gep(f32, workspace, {c.integer(expectedOutput, 64)});
    if (numLayers >= 3)
        pingB = c.gep(f32, workspace, {c.integer(expectedOutput + maxIntermediate, 64)});
    SmallVector<Block *> layerEntries;
    for (std::size_t l = 0; l < numLayers; ++l) {
        auto *outer = block();
        outer->addArgument(i64, c.loc);
        layerEntries.push_back(outer);
    }
    b.create<LLVM::CondBrOp>(
        c.loc, b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ne, status, c.integer(0)), denied,
        ValueRange{}, layerEntries[0], ValueRange{zero});

    b.setInsertionPointToStart(denied);
    b.create<LLVM::ReturnOp>(c.loc, status);

    for (std::size_t l = 0; l < numLayers; ++l) {
        const auto &layer = layers[l];
        auto *outer = layerEntries[l];
        auto *inner = block(), *multiply = block(), *store = block();
        inner->addArgument(i64, c.loc);
        inner->addArgument(f32, c.loc);
        Value srcPtr = (l == 0) ? input : ((l % 2 == 1) ? pingA : pingB);
        Value dstPtr = (l + 1 == numLayers) ? workspace : ((l % 2 == 0) ? pingA : pingB);
        Block *nextStage = (l + 1 == numLayers) ? commit : layerEntries[l + 1];
        SmallVector<Value> nextStageArgs;
        if (l + 1 < numLayers)
            nextStageArgs.push_back(zero);

        b.setInsertionPointToStart(outer);
        auto index = outer->getArgument(0);
        auto row = b.create<LLVM::UDivOp>(c.loc, index, c.integer(layer.outputs, 64));
        auto column = b.create<LLVM::URemOp>(c.loc, index, c.integer(layer.outputs, 64));
        auto fpzero = b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(0.0f));
        b.create<LLVM::CondBrOp>(c.loc,
                                 b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, index,
                                                        c.integer(layer.m * layer.outputs, 64)),
                                 inner, ValueRange{zero, fpzero}, nextStage, nextStageArgs);

        b.setInsertionPointToStart(inner);
        auto k = inner->getArgument(0), sum = inner->getArgument(1);
        b.create<LLVM::CondBrOp>(
            c.loc,
            b.create<LLVM::ICmpOp>(c.loc, LLVM::ICmpPredicate::ult, k, c.integer(layer.inputs, 64)),
            multiply, store);

        b.setInsertionPointToStart(multiply);
        auto wp = b.create<LLVM::AddressOfOp>(c.loc, weightGlobals[l]);
        Value xi =
            layer.trans_a
                ? Value(b.create<LLVM::AddOp>(
                      c.loc, b.create<LLVM::MulOp>(c.loc, k, c.integer(layer.m, 64)), row))
                : Value(b.create<LLVM::AddOp>(
                      c.loc, b.create<LLVM::MulOp>(c.loc, row, c.integer(layer.inputs, 64)), k));
        Value wi =
            layer.trans_b
                ? Value(b.create<LLVM::AddOp>(
                      c.loc, b.create<LLVM::MulOp>(c.loc, column, c.integer(layer.inputs, 64)), k))
                : Value(b.create<LLVM::AddOp>(
                      c.loc, b.create<LLVM::MulOp>(c.loc, k, c.integer(layer.outputs, 64)),
                      column));
        auto x = b.create<LLVM::LoadOp>(c.loc, f32, c.gep(f32, srcPtr, {xi}));
        auto w = b.create<LLVM::LoadOp>(c.loc, f32, c.gep(f32, wp, {wi}));
        // Strict increasing-k FP32 reduction; no fast-math, FMA or reassociation.
        auto product = b.create<LLVM::FMulOp>(c.loc, x, w);
        auto next = b.create<LLVM::FAddOp>(c.loc, sum, product);
        b.create<LLVM::BrOp>(
            c.loc, ValueRange{b.create<LLVM::AddOp>(c.loc, k, c.integer(1, 64)), next}, inner);

        b.setInsertionPointToStart(store);
        Value val = sum;
        if (layer.alpha != 1.0f) {
            auto alphaConst =
                b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(layer.alpha));
            val = b.create<LLVM::FMulOp>(c.loc, val, alphaConst);
        }
        if (biasGlobals[l].has_value()) {
            auto bp = b.create<LLVM::AddressOfOp>(c.loc, *biasGlobals[l]);
            Value bv = b.create<LLVM::LoadOp>(c.loc, f32, c.gep(f32, bp, {column.getResult()}));
            if (layer.beta != 1.0f) {
                auto betaConst =
                    b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(layer.beta));
                bv = b.create<LLVM::FMulOp>(c.loc, bv, betaConst);
            }
            val = b.create<LLVM::FAddOp>(c.loc, val, bv);
        }
        // Fused elementwise activation epilogue.
        if (layer.activation == semantic_ir::ActivationKind::Relu) {
            auto zf = b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(0.0f));
            auto isNeg = b.create<LLVM::FCmpOp>(c.loc, LLVM::FCmpPredicate::olt, val, zf);
            val = b.create<LLVM::SelectOp>(c.loc, isNeg, zf, val);
        } else if (layer.activation == semantic_ir::ActivationKind::Sigmoid) {
            auto one = b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(1.0f));
            auto neg = b.create<LLVM::FNegOp>(c.loc, val);
            auto expv = c.call("expf", f32, {neg}).getResult();
            auto denom = b.create<LLVM::FAddOp>(c.loc, one, expv);
            val = b.create<LLVM::FDivOp>(c.loc, one, denom);
        } else if (layer.activation == semantic_ir::ActivationKind::Gelu) {
            auto half = b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(0.5f));
            auto one = b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(1.0f));
            auto invSqrt2 =
                b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(0.70710678118654752440f));
            auto scaled = b.create<LLVM::FMulOp>(c.loc, val, invSqrt2);
            auto erfv = c.call("erff", f32, {scaled}).getResult();
            auto onePlusErf = b.create<LLVM::FAddOp>(c.loc, one, erfv);
            auto halfX = b.create<LLVM::FMulOp>(c.loc, half, val);
            val = b.create<LLVM::FMulOp>(c.loc, halfX, onePlusErf);
        } else if (layer.activation == semantic_ir::ActivationKind::GeluTanh) {
            auto half = b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(0.5f));
            auto one = b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(1.0f));
            auto coeff = b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(0.044715f));
            auto sqrt2OverPi =
                b.create<LLVM::ConstantOp>(c.loc, f32, b.getF32FloatAttr(0.7978845608028654f));
            auto x2 = b.create<LLVM::FMulOp>(c.loc, val, val);
            auto x3 = b.create<LLVM::FMulOp>(c.loc, x2, val);
            auto innerArg =
                b.create<LLVM::FAddOp>(c.loc, val, b.create<LLVM::FMulOp>(c.loc, coeff, x3));
            auto scaled = b.create<LLVM::FMulOp>(c.loc, sqrt2OverPi, innerArg);
            auto tanhv = c.call("tanhf", f32, {scaled}).getResult();
            auto onePlusTanh = b.create<LLVM::FAddOp>(c.loc, one, tanhv);
            auto halfX = b.create<LLVM::FMulOp>(c.loc, half, val);
            val = b.create<LLVM::FMulOp>(c.loc, halfX, onePlusTanh);
        }
        b.create<LLVM::StoreOp>(c.loc, val, c.gep(f32, dstPtr, {index}));
        b.create<LLVM::BrOp>(
            c.loc, ValueRange{b.create<LLVM::AddOp>(c.loc, index, c.integer(1, 64))}, outer);
    }

    b.setInsertionPointToStart(commit);
    auto committed = c.call("sh_aot_v1_commit", b.getI32Type(),
                            {output, outputCount, workspace, c.integer(expectedOutput, 64)})
                         .getResult();
    b.create<LLVM::ReturnOp>(c.loc, committed);
}
}
