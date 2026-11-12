/** R01 本地副本自 probe-f203-mlkem-batch-950/.../keccak_single.hpp；禁 merge 批处理树。 */
/**
 * Keccak/SHAKE 设备侧辅助（批处理路径复用）。
 *
 * 为矩阵采样、噪声 PRF、DSA 哈希等提供置换/海绵原语；可含单条、双掩码、向量流水实现。
 * 本文件是算子积木，不单独 launch；由 matrix_batch / noise / flow 等核调用。
 */
#pragma once

#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {

// One Keccak state occupies 50 of the 64 uint32 elements in a vector register.
// Even/odd elements hold the low/high halves of each little-endian lane.
// The complete 24-round permutation stays inside one VF invocation.
constexpr uint32_t kKeccakSingleTableWords = 38 * 64;

__aicore__ inline void InitKeccakSingleTables(AscendC::LocalTensor<uint32_t> table,
                                              const uint32_t* rcLo,
                                              const uint32_t* rcHi) {
    constexpr uint32_t rho[25] = {0,  1,  62, 28, 27, 36, 44, 6,  55, 20, 3,  10, 43,
                                  25, 39, 41, 45, 15, 21, 8,  18, 2,  61, 56, 14};
    AscendC::Duplicate(table, 0U, kKeccakSingleTableWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t lane = 0; lane < 25; ++lane) {
        const uint32_t x = lane % 5, y = lane / 5;
        const uint32_t destination = y + 5 * ((2 * x + 3 * y) % 5);
        const uint32_t rotation = rho[lane];
        for (uint32_t half = 0; half < 2; ++half) {
            const uint32_t i = 2 * lane + half;
            for (uint32_t row = 1; row <= 4; ++row)
                table.SetValue((row - 1) * 64 + i, (i + row * 10) % 50);
            table.SetValue(4 * 64 + i, 2 * ((x + 4) % 5) + half);
            table.SetValue(5 * 64 + i, 2 * ((x + 1) % 5) + half);
            table.SetValue(6 * 64 + i, 2 * ((x + 1) % 5) + (half ^ 1U));
            const uint32_t d = 2 * destination + half;
            const uint32_t source = 2 * lane + (half ^ (rotation >= 32 ? 1U : 0U));
            table.SetValue(7 * 64 + d, source);
            table.SetValue(8 * 64 + d, source ^ 1U);
            table.SetValue(9 * 64 + d, rotation & 31U);
            table.SetValue(10 * 64 + d, 32U - (rotation & 31U));
            table.SetValue(11 * 64 + d, (rotation & 31U) == 0 ? 0U : 0xffffffffU);
            table.SetValue(12 * 64 + i, 2 * (5 * y + (x + 1) % 5) + half);
            table.SetValue(13 * 64 + i, 2 * (5 * y + (x + 2) % 5) + half);
        }
    }
    for (uint32_t round = 0; round < 24; ++round) {
        table.SetValue((14 + round) * 64, rcLo[round]);
        table.SetValue((14 + round) * 64 + 1, rcHi[round]);
    }
    AscendC::PipeBarrier<PIPE_ALL>();
}

__simd_vf__ inline void KeccakSinglePermutation(__ubuf__ uint32_t* state,
                                                __ubuf__ uint32_t* table) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<uint32_t>();
    RegTensor<uint32_t> a, c, d, u, v, w;
    RegTensor<uint32_t> row1, row2, row3, row4, left, right, cross;
    RegTensor<uint32_t> source, other, crossMask, next1, next2;
    RegTensor<int32_t> shl, shr;
    LoadAlign(a, state);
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
__simd_vf__ inline void KeccakSingleSqueeze(__ubuf__ uint32_t* state,
                                            __ubuf__ uint32_t* table,
                                            __ubuf__ uint32_t* output,
                                            uint32_t outputWords,
                                            uint32_t rateWords) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<uint32_t>();
    RegTensor<uint32_t> a, c, d, u, v, w;
    RegTensor<uint32_t> row1, row2, row3, row4, left, right, cross;
    RegTensor<uint32_t> source, other, crossMask, next1, next2;
    RegTensor<int32_t> shl, shr;
    LoadAlign(a, state);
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
    for (uint16_t generated = 0; generated < outputWords; generated += rateWords) {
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
        uint32_t count = outputWords - generated;
        if (count > rateWords)
            count = rateWords;
        MaskReg outMask = UpdateMask<uint32_t>(count);
        Adds(target, index, uint32_t(generated), mask);
        Scatter(output, a, target, outMask);
    }
    StoreAlign(state, a, mask);
}
__simd_vf__ inline void KeccakSingleHash(__ubuf__ uint32_t* input,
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
}
} // namespace ascend_pqc
#endif
