/**
 * ML-KEM 矩阵-向量点积相关 VF。
 */
#pragma once
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// At k<=4 both unreduced sums are below 8*q*q < 2^31. The reciprocal
// quotient is low by at most one throughout this wider nonnegative interval.
template <uint32_t Mode = PQC_MLKEM_BASE_REDUCTION>
__simd_vf__ inline void MlKemMatrixDotVF(__ubuf__ int32_t* out,
                                         __ubuf__ int32_t* matrix,
                                         __ubuf__ int32_t* vector,
                                         __ubuf__ int32_t* roots,
                                         uint32_t k,
                                         uint32_t row,
                                         bool transpose) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t off = 0; off < 128; off += 64) {
        RegTensor<uint32_t> i, j;
        RegTensor<int32_t> a0, a1, b0, b1, r, p0, p1, t, u, e, o, se, so, q;
        Arange((RegTensor<int32_t>&) i, int32_t(0));
        Adds(i, i, uint32_t(off), m);
        ShiftLefts(i, i, int16_t(1), m);
        Adds(j, i, 1U, m);
        LoadAlign(r, roots + off);
        MlKemMontgomeryReg(r, m);
        MlKemCanonicalReg(r, m);
        Duplicate(se, 0);
        Duplicate(so, 0);
#pragma nounroll
        for (uint16_t col = 0; col < k; ++col) {
            auto* a = matrix + (transpose ? (col * k + row) : (row * k + col)) * 256;
            auto* b = vector + col * 256;
            Gather(a0, a, i, m);
            Gather(a1, a, j, m);
            Gather(b0, b, i, m);
            Gather(b1, b, j, m);
            Mul(p0, a0, b0, m);
            Mul(p1, a1, b1, m);
            if constexpr (Mode == 0)
                MlKemDivideReg(q, u, p1, m);
            else
                MlKemRemainderReg(u, p1, m);
            Mul(t, u, r, m);
            Add(e, p0, t, m);
            Add(se, se, e, m);
            if constexpr (Mode == 2) {
                Add(t, a0, a1, m);
                Add(o, b0, b1, m);
                Mul(o, o, t, m);
                Sub(o, o, p0, m);
                Sub(o, o, p1, m);
            } else {
                Mul(o, a0, b1, m);
                Mul(t, a1, b0, m);
                Add(o, o, t, m);
            }
            Add(so, so, o, m);
        }
        if constexpr (Mode == 0) {
            MlKemDivideReg(q, u, se, m);
            MlKemDivideReg(q, e, so, m);
        } else {
            MlKemRemainderReg(u, se, m);
            MlKemRemainderReg(e, so, m);
        }
        Scatter(out, u, i, m);
        Scatter(out, e, j, m);
    }
}
} // namespace ascend_pqc
#endif
