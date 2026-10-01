#ifndef SINGLE_NTT_VECTOR_MATH_HPP
#define SINGLE_NTT_VECTOR_MATH_HPP

#include "kernel_operator.h"

namespace single_ntt {

using AscendC::LocalTensor;

constexpr int32_t kMlDsaModulus = 8380417;

// Map x from (-q,q) to [0,q).  Arithmetic right shift produces either zero
// or -1, so the correction is branch-free for every SIMD element.
__aicore__ inline void AddModulusIfNegative(LocalTensor<int32_t> x, LocalTensor<int32_t> scratch,
                                            LocalTensor<int32_t> auxiliary, int32_t q,
                                            uint32_t count) {
    AscendC::ShiftRight(scratch, x, 31, count);
    if (q == kMlDsaModulus) {
        AscendC::ShiftLeft(auxiliary, scratch, 23, count);
        AscendC::Muls(scratch, scratch, 8191, count);
        AscendC::Sub(scratch, scratch, auxiliary, count);
    } else {
        AscendC::Muls(scratch, scratch, -q, count);
    }
    AscendC::Add(x, x, scratch, count);
}

// Map x from [0,2q) to [0,q) with one conditional subtraction expressed as
// an arithmetic mask, without a data-dependent branch.
__aicore__ inline void SubtractModulusIfNeeded(LocalTensor<int32_t> x, LocalTensor<int32_t> scratch,
                                               int32_t q, LocalTensor<int32_t> auxiliary,
                                               uint32_t count) {
    if (q == kMlDsaModulus) {
        // For x in [0,2q), (x+8191)>>23 is exactly the predicate x>=q.
        // Materialize predicate*q using q=2^23-8191, avoiding a q tensor,
        // a subtract-and-restore path, and its sign-mask dependency chain.
        AscendC::Adds(scratch, x, 8191, count);
        AscendC::ShiftRight(scratch, scratch, 23, count);
        AscendC::ShiftLeft(auxiliary, scratch, 23, count);
        AscendC::Muls(scratch, scratch, 8191, count);
        AscendC::Sub(auxiliary, auxiliary, scratch, count);
        AscendC::Sub(x, x, auxiliary, count);
        return;
    } else {
        AscendC::Duplicate(auxiliary, q, count);
    }
    AscendC::Sub(x, x, auxiliary, count);
    AscendC::Muls(scratch, x, 1, count);
    AscendC::ShiftRight(scratch, scratch, 31, count);
    if (q == kMlDsaModulus) {
        AscendC::ShiftLeft(auxiliary, scratch, 23, count);
        AscendC::Muls(scratch, scratch, 8191, count);
        AscendC::Sub(scratch, scratch, auxiliary, count);
    } else {
        AscendC::Muls(scratch, scratch, -q, count);
    }
    AscendC::Add(x, x, scratch, count);
}

// Map x from (-q,2q) to its canonical representative in [0,q).
__aicore__ inline void CanonicalizeSigned(LocalTensor<int32_t> x, LocalTensor<int32_t> scratch,
                                          LocalTensor<int32_t> auxiliary, int32_t q,
                                          uint32_t count) {
    AddModulusIfNegative(x, scratch, auxiliary, q, count);
    SubtractModulusIfNeeded(x, scratch, q, auxiliary, count);
}

// Exact fold without rounding/canonicalization. If k=floor(x/2^23),
// x-k*q = low23(x)+8191*k. Horner bounds are proved in check_lazy_bounds.py.
__aicore__ inline void MlDsaFold23(LocalTensor<int32_t> x, LocalTensor<int32_t> scratch,
                                   LocalTensor<int32_t> auxiliary, uint32_t count) {
    AscendC::ShiftRight(scratch, x, 23, count);
    AscendC::ShiftLeft(auxiliary, scratch, 23, count);
    AscendC::Muls(scratch, scratch, 8191, count);
    AscendC::Sub(auxiliary, auxiliary, scratch, count);
    AscendC::Sub(x, x, auxiliary, count);
}

/** Dilithium reduce32：t=(a+2^22)>>23；a-t*q；q=2^23-8191。 */
__aicore__ inline void MlDsaReduce32(LocalTensor<int32_t> x, LocalTensor<int32_t> scratch,
                                     LocalTensor<int32_t> auxiliary, uint32_t count) {
    AscendC::Adds(scratch, x, 1 << 22, count);
    AscendC::ShiftRight(scratch, scratch, 23, count);
    AscendC::ShiftLeft(auxiliary, scratch, 23, count);
    AscendC::Muls(scratch, scratch, 8191, count);
    AscendC::Sub(auxiliary, auxiliary, scratch, count);
    AscendC::Sub(x, x, auxiliary, count);
}

/** Caddq ≡ AddModulusIfNegative(q)。 */
__aicore__ inline void MlDsaCaddq(LocalTensor<int32_t> x, LocalTensor<int32_t> scratch,
                                  LocalTensor<int32_t> auxiliary, uint32_t count) {
    AddModulusIfNegative(x, scratch, auxiliary, kMlDsaModulus, count);
}

/**
 * Power2Round（d=13）：a1=(a+2^{d-1}-1)>>d；a0=a-(a1<<d)。
 * a1→a1Out，a0→a0Out；a 只读。
 */
__aicore__ inline void MlDsaPower2Round(LocalTensor<int32_t> a1Out, LocalTensor<int32_t> a0Out,
                                        LocalTensor<int32_t> a, LocalTensor<int32_t> scratch,
                                        int d, uint32_t count) {
    const int32_t bias = (1 << (d - 1)) - 1;
    AscendC::Adds(scratch, a, bias, count);
    AscendC::ShiftRight(a1Out, scratch, d, count);
    AscendC::ShiftLeft(scratch, a1Out, d, count);
    AscendC::Sub(a0Out, a, scratch, count);
}

/**
 * Decompose γ₂=(q−1)/88：a1∈[0,43]→a1Out，a0→a0Out（ML-DSA-44）。
 * 对齐 f204_rounding_44：a1=(a+127)>>7；×11275+(1<<23)>>24；a1>43 则清零。
 * 禁 int32 And：超界清零用 mask=(43−a1)>>31∈{0,−1}，a1←a1+mask·a1（≡ a1^=mask&a1）；
 * 中心化用算术右移×q。
 *
 * 2026-10-01 修：旧式 a1+mask·(−a1) 在 mask=−1 时得 2·a1（假绿根因）；须 a1+mask·a1→0。
 */
__aicore__ inline void MlDsaDecompose(LocalTensor<int32_t> a1Out, LocalTensor<int32_t> a0Out,
                                      LocalTensor<int32_t> a, LocalTensor<int32_t> scratch,
                                      LocalTensor<int32_t> auxiliary, uint32_t count) {
    constexpr int32_t kGamma2 = (kMlDsaModulus - 1) / 88;
    constexpr int32_t kAlpha = 2 * kGamma2;
    constexpr int32_t kMid = (kMlDsaModulus - 1) / 2;
    AscendC::Adds(scratch, a, 127, count);
    AscendC::ShiftRight(a1Out, scratch, 7, count);
    AscendC::Muls(scratch, a1Out, 11275, count);
    AscendC::Adds(scratch, scratch, 1 << 23, count);
    AscendC::ShiftRight(a1Out, scratch, 24, count);
    // a1 ^= ((43-a1)>>31) & a1  ≡  a1 + mask*a1，mask∈{0,−1}
    AscendC::Duplicate(scratch, 43, count);
    AscendC::Sub(scratch, scratch, a1Out, count);
    AscendC::ShiftRight(scratch, scratch, 31, count);
    AscendC::Mul(scratch, scratch, a1Out, count);
    AscendC::Add(a1Out, a1Out, scratch, count);
    AscendC::Muls(scratch, a1Out, kAlpha, count);
    AscendC::Sub(a0Out, a, scratch, count);
    AscendC::Duplicate(auxiliary, kMid, count);
    AscendC::Sub(scratch, auxiliary, a0Out, count);
    AscendC::ShiftRight(scratch, scratch, 31, count);
    AscendC::Muls(scratch, scratch, kMlDsaModulus, count);
    AscendC::Add(a0Out, a0Out, scratch, count);
}

/** |x| = Max(x,-x)（Abs 无 int32）。 */
__aicore__ inline void MlDsaAbs(LocalTensor<int32_t> out, LocalTensor<int32_t> x,
                                LocalTensor<int32_t> scratch, uint32_t count) {
    AscendC::Muls(scratch, x, -1, count);
    AscendC::Max(out, x, scratch, count);
}

} // namespace single_ntt
#endif
