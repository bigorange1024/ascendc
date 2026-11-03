/**
 * ML-DSA Challenge（c̃）采样向量原语。
 *
 * 供 mldsa_flow 在 Sign/Verify 中生成稀疏挑战多项式；依赖 keccak_single。
 * 与 910 aiv-ntt-shard 无关：此处服务「一块 AIV 一个独立请求」批路径。
 */
#pragma once
#include "kernel_operator.h"
#include "keccak_single.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
__simd_vf__ inline void DsaChallengeInitVF(__ubuf__ uint32_t* state,
                                           __ubuf__ uint32_t* digest,
                                           uint32_t digestWords,
                                           __ubuf__ uint32_t* table) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<uint32_t>();
    RegTensor<uint32_t> a, c, d, u, v, w;
    RegTensor<uint32_t> row1, row2, row3, row4, left, right, cross;
    RegTensor<uint32_t> source, other, crossMask, next1, next2;
    RegTensor<int32_t> shl, shr;

    RegTensor<uint32_t> lane, zero, pad;
    RegTensor<int32_t> ilane;
    Arange(ilane, int32_t(0));
    lane = (RegTensor<uint32_t>&) ilane;
    LoadAlign(u, digest);
    Duplicate(zero, 0U);
    uint32_t count = digestWords;
    MaskReg valid = UpdateMask<uint32_t>(count), atPad, atEnd;
    Select(a, u, zero, valid);
    Compares<uint32_t, AscendC::CMPMODE::EQ>(atPad, lane, digestWords, mask);
    Duplicate(pad, 0x1fU);
    Select(pad, pad, zero, atPad);
    Xor(a, a, pad, mask);
    Compares<uint32_t, AscendC::CMPMODE::EQ>(atEnd, lane, 33U, mask);
    Duplicate(pad, 0x80000000U);
    Select(pad, pad, zero, atEnd);
    Xor(a, a, pad, mask);

    LoadAlign(row1, table);
    LoadAlign(row2, table + 64);
    LoadAlign(row3, table + 128);
    LoadAlign(row4, table + 192);
    LoadAlign(left, table + 4 * 64);
    LoadAlign(right, table + 5 * 64);
    LoadAlign(cross, table + 6 * 64);
    LoadAlign(source, table + 7 * 64);
    LoadAlign(other, table + 8 * 64);
    LoadAlign(shl, reinterpret_cast<__ubuf__ int32_t*>(table + 9 * 64));
    LoadAlign(shr, reinterpret_cast<__ubuf__ int32_t*>(table + 10 * 64));
    LoadAlign(crossMask, table + 11 * 64);
    LoadAlign(next1, table + 12 * 64);
    LoadAlign(next2, table + 13 * 64);
#pragma nounroll
    for (uint16_t round = 0; round < 24; ++round) {
        Gather(u, a, row1);
        Xor(c, a, u, mask);
#if PQC_SINGLE_THETA_TREE
        // c contains two adjacent rows. Rotating it by two contributes rows
        // two and three together, leaving only row four to merge.
        Gather(u, c, row2);
        Xor(c, c, u, mask);
#else
        Gather(u, a, row2);
        Xor(c, c, u, mask);
        Gather(u, a, row3);
        Xor(c, c, u, mask);
#endif
        Gather(u, a, row4);
        Xor(c, c, u, mask);
        Gather(d, c, left);
        Gather(u, c, right);
        Gather(v, c, cross);
        ShiftLefts(u, u, int16_t(1), mask);
        ShiftRights(v, v, int16_t(31), mask);
        Or(u, u, v, mask);
        Xor(d, d, u, mask);
        Xor(a, a, d, mask);
        Gather(u, a, source);
        Gather(v, a, other);
        ShiftLeft(u, u, shl, mask);
        ShiftRight(v, v, shr, mask);
        And(v, v, crossMask, mask);
        Or(a, u, v, mask);
        Gather(u, a, next1);
        Gather(v, a, next2);
        Not(u, u, mask);
        And(u, u, v, mask);
        Xor(a, a, u, mask);
        LoadAlign(w, table + (14 + round) * 64);
        Xor(a, a, w, mask);
    }
    StoreAlign(state, a, mask);
}
__simd_vf__ inline void DsaChallengeHashVF(__ubuf__ uint32_t* input,
                                           __ubuf__ uint32_t* nextState,
                                           __ubuf__ uint32_t* table,
                                           __ubuf__ uint32_t* output,
                                           uint32_t inputWords,
                                           uint32_t outputWords,
                                           uint32_t rateWords) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<uint32_t>();
    RegTensor<uint32_t> a, c, d, u, v, w;
    RegTensor<uint32_t> row1, row2, row3, row4, left, right, cross;
    RegTensor<uint32_t> source, other, crossMask, next1, next2;
    RegTensor<int32_t> shl, shr;
    Duplicate(a, uint32_t(0));
    LoadAlign(row1, table);
    LoadAlign(row2, table + 64);
    LoadAlign(row3, table + 128);
    LoadAlign(row4, table + 192);
    LoadAlign(left, table + 4 * 64);
    LoadAlign(right, table + 5 * 64);
    LoadAlign(cross, table + 6 * 64);
    LoadAlign(source, table + 7 * 64);
    LoadAlign(other, table + 8 * 64);
    LoadAlign(shl, reinterpret_cast<__ubuf__ int32_t*>(table + 9 * 64));
    LoadAlign(shr, reinterpret_cast<__ubuf__ int32_t*>(table + 10 * 64));
    LoadAlign(crossMask, table + 11 * 64);
    LoadAlign(next1, table + 12 * 64);
    LoadAlign(next2, table + 13 * 64);
    RegTensor<uint32_t> index, target;
    Arange((RegTensor<int32_t>&) index, int32_t(0));
#pragma nounroll
    for (uint16_t step = 0;
         step < inputWords / rateWords + (outputWords + rateWords - 1) / rateWords - 1;
         ++step) {
        if (step < inputWords / rateWords) {
            uint32_t count = rateWords;
            MaskReg inputMask = UpdateMask<uint32_t>(count);
            Duplicate(u, uint32_t(0));
            Adds(target, index, uint32_t(step * rateWords), mask);
            Gather(u, input, target, inputMask);
            Xor(a, a, u, mask);
        }
#pragma nounroll
        for (uint16_t round = 0; round < 24; ++round) {
            Gather(u, a, row1);
            Xor(c, a, u, mask);
#if PQC_SINGLE_THETA_TREE
            // c contains two adjacent rows. Rotating it by two contributes rows
            // two and three together, leaving only row four to merge.
            Gather(u, c, row2);
            Xor(c, c, u, mask);
#else
            Gather(u, a, row2);
            Xor(c, c, u, mask);
            Gather(u, a, row3);
            Xor(c, c, u, mask);
#endif
            Gather(u, a, row4);
            Xor(c, c, u, mask);
            Gather(d, c, left);
            Gather(u, c, right);
            Gather(v, c, cross);
            ShiftLefts(u, u, int16_t(1), mask);
            ShiftRights(v, v, int16_t(31), mask);
            Or(u, u, v, mask);
            Xor(d, d, u, mask);
            Xor(a, a, d, mask);
            Gather(u, a, source);
            Gather(v, a, other);
            ShiftLeft(u, u, shl, mask);
            ShiftRight(v, v, shr, mask);
            And(v, v, crossMask, mask);
            Or(a, u, v, mask);
            Gather(u, a, next1);
            Gather(v, a, next2);
            Not(u, u, mask);
            And(u, u, v, mask);
            Xor(a, a, u, mask);
            LoadAlign(w, table + (14 + round) * 64);
            Xor(a, a, w, mask);
        }
        if (step + 1 >= inputWords / rateWords) {
            uint32_t generated = (step + 1 - inputWords / rateWords) * rateWords;
            uint32_t count = outputWords - generated;
            if (count > rateWords)
                count = rateWords;
            MaskReg outMask = UpdateMask<uint32_t>(count);
            Adds(target, index, uint32_t(generated), mask);
            Scatter(output, a, target, outMask);
        }
    }

    uint32_t digestCount = outputWords;
    MaskReg digestMask = UpdateMask<uint32_t>(digestCount), atPad, atEnd;
    RegTensor<uint32_t> zero, pad;
    Duplicate(zero, 0U);
    Select(a, a, zero, digestMask);
    Compares<uint32_t, AscendC::CMPMODE::EQ>(atPad, index, outputWords, mask);
    Duplicate(pad, 0x1fU);
    Select(pad, pad, zero, atPad);
    Xor(a, a, pad, mask);
    Compares<uint32_t, AscendC::CMPMODE::EQ>(atEnd, index, 33U, mask);
    Duplicate(pad, 0x80000000U);
    Select(pad, pad, zero, atEnd);
    Xor(a, a, pad, mask);
#pragma nounroll
    for (uint16_t round = 0; round < 24; ++round) {
        Gather(u, a, row1);
        Xor(c, a, u, mask);
#if PQC_SINGLE_THETA_TREE
        // c contains two adjacent rows. Rotating it by two contributes rows
        // two and three together, leaving only row four to merge.
        Gather(u, c, row2);
        Xor(c, c, u, mask);
#else
        Gather(u, a, row2);
        Xor(c, c, u, mask);
        Gather(u, a, row3);
        Xor(c, c, u, mask);
#endif
        Gather(u, a, row4);
        Xor(c, c, u, mask);
        Gather(d, c, left);
        Gather(u, c, right);
        Gather(v, c, cross);
        ShiftLefts(u, u, int16_t(1), mask);
        ShiftRights(v, v, int16_t(31), mask);
        Or(u, u, v, mask);
        Xor(d, d, u, mask);
        Xor(a, a, d, mask);
        Gather(u, a, source);
        Gather(v, a, other);
        ShiftLeft(u, u, shl, mask);
        ShiftRight(v, v, shr, mask);
        And(v, v, crossMask, mask);
        Or(a, u, v, mask);
        Gather(u, a, next1);
        Gather(v, a, next2);
        Not(u, u, mask);
        And(u, u, v, mask);
        Xor(a, a, u, mask);
        LoadAlign(w, table + (14 + round) * 64);
        Xor(a, a, w, mask);
    }
    StoreAlign(nextState, a, mask);
}
} // namespace ascend_pqc
#endif
