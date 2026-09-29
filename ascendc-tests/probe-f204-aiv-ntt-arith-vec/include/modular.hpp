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

} // namespace single_ntt
#endif
