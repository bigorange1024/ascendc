/**
 * ML-DSA Montgomery 域 NTT 实现。
 *
 * Sign/Verify independent 路径在 PQC_MLDSA_MONT_NTT 下使用。
 */
#pragma once
#include "mldsa_arithmetic_vf.hpp"
#include "register_butterfly_layout.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// Exact Montgomery product for canonical operands. m is the signed low word
// of a*b*q^-1; low(a*b)==low(m*q), so high-word subtraction has no borrow.
__simd_callee__ inline void MlDsaMontMulReg(AscendC::Reg::RegTensor<int32_t>& out,
                                            AscendC::Reg::RegTensor<int32_t>& a,
                                            AscendC::Reg::RegTensor<int32_t>& b,
                                            AscendC::Reg::MaskReg& mask) {
    using namespace AscendC::Reg;
    RegTensor<int32_t> lo, hi, c, t, unused, mhi;
    Mull(lo, hi, a, b, mask);
    Duplicate(c, 58728449);
    Mul(t, lo, c, mask);
    Duplicate(c, 8380417);
    Mull(unused, mhi, t, c, mask);
    Sub(out, hi, mhi, mask);
    ShiftRights(t, out, int16_t(31), mask);
    And(t, t, c, mask);
    Add(out, out, t, mask);
}
template <bool Inverse, int Stage>
__simd_callee__ inline void DsaStockhamRootStage(__ubuf__ int32_t* dst, __ubuf__ int32_t* src) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
    constexpr int offset = Inverse ? (Stage < 4 ? kMldsaInverseSmallRootOffset + Stage * 128
                                                : kMldsaInverseWideRootOffset + (Stage - 4) * 128)
                                   : (Stage < 4 ? kMldsaForwardWideRootOffset + Stage * 128
                                                : kMldsaForwardSmallRootOffset + (Stage - 4) * 128);
    constexpr int rotation = Inverse ? Stage : 7 - Stage;
#pragma unroll
    for (uint16_t chunk = 0; chunk < 128; chunk += 64) {
        RegTensor<uint32_t> lane, index, lo, hi, c;
        RegTensor<int32_t> a, b, t, q;
        Arange((RegTensor<int32_t>&) lane, int32_t(0));
        Adds(lane, lane, uint32_t(chunk), m);
        if constexpr (rotation == 0 || rotation == 7)
            index = lane;
        else {
            ShiftLefts(lo, lane, int16_t(rotation), m);
            Duplicate(c, 127U);
            And(lo, lo, c, m);
            ShiftRights(hi, lane, int16_t(7 - rotation), m);
            Or(index, lo, hi, m);
        }
        Gather(a, src + offset, index, m);
        Duplicate(q, 8380417);
        ShiftRights(t, a, int16_t(31), m);
        And(t, t, q, m);
        Add(a, a, t, m);
        Duplicate(b, 2365951);
        MlDsaMontMulReg(t, a, b, m);
        StoreAlign(dst + offset + chunk, t, m);
    }
}
__simd_vf__ inline void MlDsaMontRootsVF(__ubuf__ int32_t* dst, __ubuf__ int32_t* src) {
    DsaStockhamRootStage<false, 0>(dst, src);
    DsaStockhamRootStage<false, 1>(dst, src);
    DsaStockhamRootStage<false, 2>(dst, src);
    DsaStockhamRootStage<false, 3>(dst, src);
    DsaStockhamRootStage<false, 4>(dst, src);
    DsaStockhamRootStage<false, 5>(dst, src);
    DsaStockhamRootStage<false, 6>(dst, src);
    DsaStockhamRootStage<false, 7>(dst, src);
    DsaStockhamRootStage<true, 0>(dst, src);
    DsaStockhamRootStage<true, 1>(dst, src);
    DsaStockhamRootStage<true, 2>(dst, src);
    DsaStockhamRootStage<true, 3>(dst, src);
    DsaStockhamRootStage<true, 4>(dst, src);
    DsaStockhamRootStage<true, 5>(dst, src);
    DsaStockhamRootStage<true, 6>(dst, src);
    DsaStockhamRootStage<true, 7>(dst, src);
}

// Twiddles are canonical Montgomery residues. Intermediate signed values
// stay in int32: forward < 5.1q; inverse <= 256(q-1) < INT32_MAX.
// Low(a*b)==low(m*q), hence high-word subtraction is exact without borrow.
__simd_callee__ inline void DsaLazyMontMul(AscendC::Reg::RegTensor<int32_t>& out,
                                           AscendC::Reg::RegTensor<int32_t>& a,
                                           AscendC::Reg::RegTensor<int32_t>& b,
                                           AscendC::Reg::MaskReg& mask) {
    using namespace AscendC::Reg;
    RegTensor<int32_t> lo, hi, c, t, unused, mhi;
    Mull(lo, hi, a, b, mask);
    Duplicate(c, 58728449);
    Mul(t, lo, c, mask);
    Duplicate(c, 8380417);
    Mull(unused, mhi, t, c, mask);
    Sub(out, hi, mhi, mask);
}
__simd_callee__ inline void DsaLazyCanonical(AscendC::Reg::RegTensor<int32_t>& a,
                                             AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    RegTensor<int32_t> t, u, c;
    Adds(t, a, int32_t(1 << 22), m);
    ShiftRights(t, t, int16_t(23), m);
    ShiftLefts(u, t, int16_t(23), m);
    Duplicate(c, 8191);
    Mul(t, t, c, m);
    Sub(u, u, t, m);
    Sub(a, a, u, m);
    ShiftRights(t, a, int16_t(31), m);
    Duplicate(c, 8380417);
    And(t, t, c, m);
    Add(a, a, t, m);
}

template <bool Inverse, int Stage>
__simd_callee__ inline void DsaMontRegisterButterfly(AscendC::Reg::RegTensor<int32_t>& a,
                                                     AscendC::Reg::RegTensor<int32_t>& b,
                                                     __ubuf__ int32_t* roots,
                                                     int chunk,
                                                     AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    constexpr int offset = Inverse ? (Stage < 4 ? kMldsaInverseSmallRootOffset + Stage * 128
                                                : kMldsaInverseWideRootOffset + (Stage - 4) * 128)
                                   : (Stage < 4 ? kMldsaForwardWideRootOffset + Stage * 128
                                                : kMldsaForwardSmallRootOffset + (Stage - 4) * 128);
    RegTensor<int32_t> r, t, u, c;
    LoadAlign(r, roots + offset + chunk);
    if constexpr (Inverse) {
        Sub(t, a, b, m);
        Add(a, a, b, m);
        DsaLazyMontMul(u, t, r, m);
        b = u;
        if constexpr (Stage == 7) {
            Duplicate(c, 16382);
            DsaLazyMontMul(a, a, c, m);
            DsaLazyMontMul(b, b, c, m);
        }
    } else {
        if constexpr (Stage == 0) {
            ShiftRights(t, a, int16_t(31), m);
            Duplicate(c, 8380417);
            And(t, t, c, m);
            Add(a, a, t, m);
            ShiftRights(t, b, int16_t(31), m);
            And(t, t, c, m);
            Add(b, b, t, m);
        }
        DsaLazyMontMul(t, b, r, m);
        Sub(u, a, t, m);
        Add(a, a, t, m);
        b = u;
    }
}
template <bool Inverse, int Stage, int Shift>
__simd_callee__ inline void DsaMontRegisterPair(AscendC::Reg::RegTensor<int32_t>& x,
                                                AscendC::Reg::RegTensor<int32_t>& y,
                                                __ubuf__ int32_t* roots,
                                                int chunk,
                                                AscendC::Reg::MaskReg& m) {
    AscendC::Reg::RegTensor<int32_t> a, b;
    PqcPackButterfly<Shift>(a, b, x, y, m);
    DsaMontRegisterButterfly<Inverse, Stage>(a, b, roots, chunk, m);
    PqcUnpackButterfly<Shift>(x, y, a, b, m);
}
__simd_vf__ inline void
MlDsaMontRegisterNttVF(__ubuf__ int32_t* values, __ubuf__ int32_t* roots, bool inverse) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
    RegTensor<int32_t> v0, v1, v2, v3, a0, b0, a1, b1;
    LoadAlign(v0, values);
    LoadAlign(v1, values + 64);
    LoadAlign(v2, values + 128);
    LoadAlign(v3, values + 192);
    if (inverse) {
        DeInterleave(a0, b0, v0, v1);
        DeInterleave(a1, b1, v2, v3);
        DsaMontRegisterButterfly<true, 0>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<true, 0>(a1, b1, roots, 64, m);
        v0 = a0;
        v1 = a1;
        v2 = b0;
        v3 = b1;
        DeInterleave(a0, b0, v0, v1);
        DeInterleave(a1, b1, v2, v3);
        DsaMontRegisterButterfly<true, 1>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<true, 1>(a1, b1, roots, 64, m);
        v0 = a0;
        v1 = a1;
        v2 = b0;
        v3 = b1;
        DeInterleave(a0, b0, v0, v1);
        DeInterleave(a1, b1, v2, v3);
        DsaMontRegisterButterfly<true, 2>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<true, 2>(a1, b1, roots, 64, m);
        v0 = a0;
        v1 = a1;
        v2 = b0;
        v3 = b1;
        DeInterleave(a0, b0, v0, v1);
        DeInterleave(a1, b1, v2, v3);
        DsaMontRegisterButterfly<true, 3>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<true, 3>(a1, b1, roots, 64, m);
        v0 = a0;
        v1 = a1;
        v2 = b0;
        v3 = b1;
        DeInterleave(a0, b0, v0, v1);
        DeInterleave(a1, b1, v2, v3);
        DsaMontRegisterButterfly<true, 4>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<true, 4>(a1, b1, roots, 64, m);
        v0 = a0;
        v1 = a1;
        v2 = b0;
        v3 = b1;
        DeInterleave(a0, b0, v0, v1);
        DeInterleave(a1, b1, v2, v3);
        DsaMontRegisterButterfly<true, 5>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<true, 5>(a1, b1, roots, 64, m);
        v0 = a0;
        v1 = a1;
        v2 = b0;
        v3 = b1;
        DeInterleave(a0, b0, v0, v1);
        DeInterleave(a1, b1, v2, v3);
        DsaMontRegisterButterfly<true, 6>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<true, 6>(a1, b1, roots, 64, m);
        v0 = a0;
        v1 = a1;
        v2 = b0;
        v3 = b1;
        DeInterleave(a0, b0, v0, v1);
        DeInterleave(a1, b1, v2, v3);
        DsaMontRegisterButterfly<true, 7>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<true, 7>(a1, b1, roots, 64, m);
        v0 = a0;
        v1 = a1;
        v2 = b0;
        v3 = b1;
    } else {
        a0 = v0;
        b0 = v2;
        a1 = v1;
        b1 = v3;
        DsaMontRegisterButterfly<false, 0>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<false, 0>(a1, b1, roots, 64, m);
        Interleave(v0, v1, a0, b0);
        Interleave(v2, v3, a1, b1);
        a0 = v0;
        b0 = v2;
        a1 = v1;
        b1 = v3;
        DsaMontRegisterButterfly<false, 1>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<false, 1>(a1, b1, roots, 64, m);
        Interleave(v0, v1, a0, b0);
        Interleave(v2, v3, a1, b1);
        a0 = v0;
        b0 = v2;
        a1 = v1;
        b1 = v3;
        DsaMontRegisterButterfly<false, 2>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<false, 2>(a1, b1, roots, 64, m);
        Interleave(v0, v1, a0, b0);
        Interleave(v2, v3, a1, b1);
        a0 = v0;
        b0 = v2;
        a1 = v1;
        b1 = v3;
        DsaMontRegisterButterfly<false, 3>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<false, 3>(a1, b1, roots, 64, m);
        Interleave(v0, v1, a0, b0);
        Interleave(v2, v3, a1, b1);
        a0 = v0;
        b0 = v2;
        a1 = v1;
        b1 = v3;
        DsaMontRegisterButterfly<false, 4>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<false, 4>(a1, b1, roots, 64, m);
        Interleave(v0, v1, a0, b0);
        Interleave(v2, v3, a1, b1);
        a0 = v0;
        b0 = v2;
        a1 = v1;
        b1 = v3;
        DsaMontRegisterButterfly<false, 5>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<false, 5>(a1, b1, roots, 64, m);
        Interleave(v0, v1, a0, b0);
        Interleave(v2, v3, a1, b1);
        a0 = v0;
        b0 = v2;
        a1 = v1;
        b1 = v3;
        DsaMontRegisterButterfly<false, 6>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<false, 6>(a1, b1, roots, 64, m);
        Interleave(v0, v1, a0, b0);
        Interleave(v2, v3, a1, b1);
        a0 = v0;
        b0 = v2;
        a1 = v1;
        b1 = v3;
        DsaMontRegisterButterfly<false, 7>(a0, b0, roots, 0, m);
        DsaMontRegisterButterfly<false, 7>(a1, b1, roots, 64, m);
        Interleave(v0, v1, a0, b0);
        Interleave(v2, v3, a1, b1);
    }
    DsaLazyCanonical(v0, m);
    DsaLazyCanonical(v1, m);
    DsaLazyCanonical(v2, m);
    DsaLazyCanonical(v3, m);
    StoreAlign(values, v0, m);
    StoreAlign(values + 64, v1, m);
    StoreAlign(values + 128, v2, m);
    StoreAlign(values + 192, v3, m);
}

__simd_vf__ inline void MlDsaMontNttStageVF(__ubuf__ int32_t* values,
                                            __ubuf__ int32_t* roots,
                                            uint16_t stage,
                                            bool inverse) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<int32_t>();
    {
        const uint16_t shift = inverse ? stage : 7 - stage;
        const uint32_t length = 1U << shift;
        const uint32_t rootOffset =
            inverse ? (stage < 4 ? kMldsaInverseSmallRootOffset + stage * 128
                                 : kMldsaInverseWideRootOffset + (stage - 4) * 128)
                    : (stage < 4 ? kMldsaForwardWideRootOffset + stage * 128
                                 : kMldsaForwardSmallRootOffset + (stage - 4) * 128);
#pragma nounroll
        for (uint16_t chunk = 0; chunk < 128; chunk += 64) {
            RegTensor<int32_t> a, b, r, t, u, c;
            RegTensor<uint32_t> pair, index, other, low, high;
            Arange((RegTensor<int32_t>&) pair, int32_t(0));
            Adds(pair, pair, uint32_t(chunk), mask);
            Duplicate(low, length - 1);
            And(low, pair, low, mask);
            ShiftRights(high, pair, int16_t(shift), mask);
            ShiftLefts(high, high, int16_t(shift + 1), mask);
            Add(index, high, low, mask);
            Adds(other, index, length, mask);
            Gather(a, values, index, mask);
            Gather(b, values, other, mask);
            LoadAlign(r, roots + rootOffset + chunk);
            if (!inverse) {
                ShiftRights(t, a, int16_t(31), mask);
                Duplicate(c, 8380417);
                And(t, t, c, mask);
                Add(a, a, t, mask);
                ShiftRights(t, b, int16_t(31), mask);
                And(t, t, c, mask);
                Add(b, b, t, mask);
                MlDsaMontMulReg(t, b, r, mask);
                MlDsaSubReg(u, a, t, mask);
                MlDsaAddReg(a, a, t, mask);
            } else {
                MlDsaSubReg(t, a, b, mask);
                MlDsaAddReg(a, a, b, mask);
                MlDsaMontMulReg(u, t, r, mask);
                if (stage == 7) {
                    Duplicate(c, 16382);
                    MlDsaMontMulReg(a, a, c, mask);
                    MlDsaMontMulReg(u, u, c, mask);
                }
            }
            Scatter(values, a, index, mask);
            Scatter(values, u, other, mask);
        }
        AscendC::Reg::LocalMemBar<AscendC::Reg::MemType::VEC_STORE,
                                  AscendC::Reg::MemType::VEC_LOAD>();
    }
}
__aicore__ inline void
MlDsaMontNttWideVF(__ubuf__ int32_t* values, __ubuf__ int32_t* roots, bool inverse) {
    for (uint16_t stage = 0; stage < 8; ++stage) {
        MlDsaMontNttStageVF(values, roots, stage, inverse);
        AscendC::PipeBarrier<PIPE_V>();
    }
}
} // namespace ascend_pqc
#endif
