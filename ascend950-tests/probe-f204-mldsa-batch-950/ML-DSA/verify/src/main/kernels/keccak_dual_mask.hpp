/**
 * Keccak/SHAKE 设备侧辅助（批处理路径复用）。
 *
 * 为矩阵采样、噪声 PRF、DSA 哈希等提供置换/海绵原语；可含单条、双掩码、向量流水实现。
 * 本文件是算子积木，不单独 launch；由 matrix_batch / noise / flow 等核调用。
 */
#pragma once
#include "keccak_single.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// Two independent, already-padded SHAKE256 states share lookup registers.
// Interleave their dependent instructions to expose independent Gather work.
// Inputs occupy words [0,64) and [64,128); outputs occupy [0,256), [256,512).
__simd_vf__ inline void
KeccakDualMaskSqueeze(__ubuf__ uint32_t* io, __ubuf__ uint32_t* table, uint32_t outputWords) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<uint32_t>();
    RegTensor<uint32_t> a0, c0, d0, u0, v0, a1, c1, d1, u1, v1, w;
    RegTensor<uint32_t> row1, row2, row3, row4, left, right, cross, source, other, crossMask, next1,
        next2, index, target;
    RegTensor<int32_t> shl, shr;
    LoadAlign(a0, io);
    LoadAlign(a1, io + 64);
    LoadAlign(row1, table);
    LoadAlign(row2, table + 64);
    LoadAlign(row3, table + 128);
    LoadAlign(row4, table + 192);
    LoadAlign(left, table + 4 * 64);
    LoadAlign(right, table + 5 * 64);
    LoadAlign(cross, table + 6 * 64);
    LoadAlign(source, table + 7 * 64);
    LoadAlign(other, table + 8 * 64);
    LoadAlign(shl, (__ubuf__ int32_t*) table + 9 * 64);
    LoadAlign(shr, (__ubuf__ int32_t*) table + 10 * 64);
    LoadAlign(crossMask, table + 11 * 64);
    LoadAlign(next1, table + 12 * 64);
    LoadAlign(next2, table + 13 * 64);
    Arange((RegTensor<int32_t>&) index, int32_t(0));
#pragma nounroll
    for (uint16_t generated = 0; generated < outputWords; generated += 34) {
#pragma nounroll
        for (uint16_t round = 0; round < 24; ++round) {
            Gather(u0, a0, row1);
            Gather(u1, a1, row1);
            Xor(c0, a0, u0, mask);
            Xor(c1, a1, u1, mask);
            Gather(u0, a0, row2);
            Gather(u1, a1, row2);
            Xor(c0, c0, u0, mask);
            Xor(c1, c1, u1, mask);
            Gather(u0, a0, row3);
            Gather(u1, a1, row3);
            Xor(c0, c0, u0, mask);
            Xor(c1, c1, u1, mask);
            Gather(u0, a0, row4);
            Gather(u1, a1, row4);
            Xor(c0, c0, u0, mask);
            Xor(c1, c1, u1, mask);
            Gather(d0, c0, left);
            Gather(d1, c1, left);
            Gather(u0, c0, right);
            Gather(u1, c1, right);
            Gather(v0, c0, cross);
            Gather(v1, c1, cross);
            ShiftLefts(u0, u0, int16_t(1), mask);
            ShiftLefts(u1, u1, int16_t(1), mask);
            ShiftRights(v0, v0, int16_t(31), mask);
            ShiftRights(v1, v1, int16_t(31), mask);
            Or(u0, u0, v0, mask);
            Or(u1, u1, v1, mask);
            Xor(d0, d0, u0, mask);
            Xor(d1, d1, u1, mask);
            Xor(a0, a0, d0, mask);
            Xor(a1, a1, d1, mask);
            Gather(u0, a0, source);
            Gather(u1, a1, source);
            Gather(v0, a0, other);
            Gather(v1, a1, other);
            ShiftLeft(u0, u0, shl, mask);
            ShiftLeft(u1, u1, shl, mask);
            ShiftRight(v0, v0, shr, mask);
            ShiftRight(v1, v1, shr, mask);
            And(v0, v0, crossMask, mask);
            And(v1, v1, crossMask, mask);
            Or(a0, u0, v0, mask);
            Or(a1, u1, v1, mask);
            Gather(u0, a0, next1);
            Gather(u1, a1, next1);
            Gather(v0, a0, next2);
            Gather(v1, a1, next2);
            Not(u0, u0, mask);
            Not(u1, u1, mask);
            And(u0, u0, v0, mask);
            And(u1, u1, v1, mask);
            Xor(a0, a0, u0, mask);
            Xor(a1, a1, u1, mask);
            LoadAlign(w, table + (14 + round) * 64);
            Xor(a0, a0, w, mask);
            Xor(a1, a1, w, mask);
        }
        uint32_t count = outputWords - generated;
        if (count > 34)
            count = 34;
        MaskReg outMask = UpdateMask<uint32_t>(count);
        Adds(target, index, uint32_t(generated), mask);
        Scatter(io, a0, target, outMask);
        Scatter(io + 256, a1, target, outMask);
    }
}
#if PQC_MLDSA_QUAD_Y
// Four independent, already-padded SHAKE256 states share lookup registers.
// Interleave their dependent instructions to expose independent Gather work.
// Inputs use four 64-word slots; outputs use four 192-word slots.
__simd_vf__ inline void
KeccakQuadMaskSqueeze(__ubuf__ uint32_t* io, __ubuf__ uint32_t* table, uint32_t outputWords) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<uint32_t>();
    RegTensor<uint32_t> a0, c0, d0, u0, v0, a1, c1, d1, u1, v1, a2, c2, d2, u2, v2, a3, c3, d3, u3,
        v3, w;
    RegTensor<uint32_t> row1, row2, row3, row4, left, right, cross, source, other, crossMask, next1,
        next2, index, target;
    RegTensor<int32_t> shl, shr;
    LoadAlign(a0, io);
    LoadAlign(a1, io + 64);
    LoadAlign(a2, io + 128);
    LoadAlign(a3, io + 192);
    LoadAlign(row1, table);
    LoadAlign(row2, table + 64);
    LoadAlign(row3, table + 128);
    LoadAlign(row4, table + 192);
    LoadAlign(left, table + 4 * 64);
    LoadAlign(right, table + 5 * 64);
    LoadAlign(cross, table + 6 * 64);
    LoadAlign(source, table + 7 * 64);
    LoadAlign(other, table + 8 * 64);
    LoadAlign(shl, (__ubuf__ int32_t*) table + 9 * 64);
    LoadAlign(shr, (__ubuf__ int32_t*) table + 10 * 64);
    LoadAlign(crossMask, table + 11 * 64);
    LoadAlign(next1, table + 12 * 64);
    LoadAlign(next2, table + 13 * 64);
    Arange((RegTensor<int32_t>&) index, int32_t(0));
#pragma nounroll
    for (uint16_t generated = 0; generated < outputWords; generated += 34) {
#pragma nounroll
        for (uint16_t round = 0; round < 24; ++round) {
            Gather(u0, a0, row1);
            Gather(u1, a1, row1);
            Gather(u2, a2, row1);
            Gather(u3, a3, row1);
            Xor(c0, a0, u0, mask);
            Xor(c1, a1, u1, mask);
            Xor(c2, a2, u2, mask);
            Xor(c3, a3, u3, mask);
            Gather(u0, a0, row2);
            Gather(u1, a1, row2);
            Gather(u2, a2, row2);
            Gather(u3, a3, row2);
            Xor(c0, c0, u0, mask);
            Xor(c1, c1, u1, mask);
            Xor(c2, c2, u2, mask);
            Xor(c3, c3, u3, mask);
            Gather(u0, a0, row3);
            Gather(u1, a1, row3);
            Gather(u2, a2, row3);
            Gather(u3, a3, row3);
            Xor(c0, c0, u0, mask);
            Xor(c1, c1, u1, mask);
            Xor(c2, c2, u2, mask);
            Xor(c3, c3, u3, mask);
            Gather(u0, a0, row4);
            Gather(u1, a1, row4);
            Gather(u2, a2, row4);
            Gather(u3, a3, row4);
            Xor(c0, c0, u0, mask);
            Xor(c1, c1, u1, mask);
            Xor(c2, c2, u2, mask);
            Xor(c3, c3, u3, mask);
            Gather(d0, c0, left);
            Gather(d1, c1, left);
            Gather(d2, c2, left);
            Gather(d3, c3, left);
            Gather(u0, c0, right);
            Gather(u1, c1, right);
            Gather(u2, c2, right);
            Gather(u3, c3, right);
            Gather(v0, c0, cross);
            Gather(v1, c1, cross);
            Gather(v2, c2, cross);
            Gather(v3, c3, cross);
            ShiftLefts(u0, u0, int16_t(1), mask);
            ShiftLefts(u1, u1, int16_t(1), mask);
            ShiftLefts(u2, u2, int16_t(1), mask);
            ShiftLefts(u3, u3, int16_t(1), mask);
            ShiftRights(v0, v0, int16_t(31), mask);
            ShiftRights(v1, v1, int16_t(31), mask);
            ShiftRights(v2, v2, int16_t(31), mask);
            ShiftRights(v3, v3, int16_t(31), mask);
            Or(u0, u0, v0, mask);
            Or(u1, u1, v1, mask);
            Or(u2, u2, v2, mask);
            Or(u3, u3, v3, mask);
            Xor(d0, d0, u0, mask);
            Xor(d1, d1, u1, mask);
            Xor(d2, d2, u2, mask);
            Xor(d3, d3, u3, mask);
            Xor(a0, a0, d0, mask);
            Xor(a1, a1, d1, mask);
            Xor(a2, a2, d2, mask);
            Xor(a3, a3, d3, mask);
            Gather(u0, a0, source);
            Gather(u1, a1, source);
            Gather(u2, a2, source);
            Gather(u3, a3, source);
            Gather(v0, a0, other);
            Gather(v1, a1, other);
            Gather(v2, a2, other);
            Gather(v3, a3, other);
            ShiftLeft(u0, u0, shl, mask);
            ShiftLeft(u1, u1, shl, mask);
            ShiftLeft(u2, u2, shl, mask);
            ShiftLeft(u3, u3, shl, mask);
            ShiftRight(v0, v0, shr, mask);
            ShiftRight(v1, v1, shr, mask);
            ShiftRight(v2, v2, shr, mask);
            ShiftRight(v3, v3, shr, mask);
            And(v0, v0, crossMask, mask);
            And(v1, v1, crossMask, mask);
            And(v2, v2, crossMask, mask);
            And(v3, v3, crossMask, mask);
            Or(a0, u0, v0, mask);
            Or(a1, u1, v1, mask);
            Or(a2, u2, v2, mask);
            Or(a3, u3, v3, mask);
            Gather(u0, a0, next1);
            Gather(u1, a1, next1);
            Gather(u2, a2, next1);
            Gather(u3, a3, next1);
            Gather(v0, a0, next2);
            Gather(v1, a1, next2);
            Gather(v2, a2, next2);
            Gather(v3, a3, next2);
            Not(u0, u0, mask);
            Not(u1, u1, mask);
            Not(u2, u2, mask);
            Not(u3, u3, mask);
            And(u0, u0, v0, mask);
            And(u1, u1, v1, mask);
            And(u2, u2, v2, mask);
            And(u3, u3, v3, mask);
            Xor(a0, a0, u0, mask);
            Xor(a1, a1, u1, mask);
            Xor(a2, a2, u2, mask);
            Xor(a3, a3, u3, mask);
            LoadAlign(w, table + (14 + round) * 64);
            Xor(a0, a0, w, mask);
            Xor(a1, a1, w, mask);
            Xor(a2, a2, w, mask);
            Xor(a3, a3, w, mask);
        }
        uint32_t count = outputWords - generated;
        if (count > 34)
            count = 34;
        MaskReg outMask = UpdateMask<uint32_t>(count);
        Adds(target, index, uint32_t(generated), mask);
        Scatter(io, a0, target, outMask);
        Scatter(io + 192, a1, target, outMask);
        Scatter(io + 384, a2, target, outMask);
        Scatter(io + 576, a3, target, outMask);
    }
}
#endif
} // namespace ascend_pqc
#endif
