/**
 * ML-DSA 稀疏挑战 × 多项式的融合乘加原语。
 *
 * Sign 响应 / Verify 重构路径用于 cp·s / cp·t 一类稀疏运算。
 */
#pragma once
#include "mldsa_norm_vf.hpp"
#include "mldsa_sparse_window_vf.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// Complete one polynomial before checking its public acceptance bound.
// Small and t0 products stay within tau*4096, hence signed int32 is exact.
__simd_vf__ inline void DsaSparseResponseVF(__ubuf__ int32_t* accumulator,
                                            __ubuf__ int32_t* secret,
                                            __ubuf__ uint32_t* sparse,
                                            __ubuf__ int32_t* window,
                                            __ubuf__ int32_t* maximum,
                                            uint32_t tau,
                                            uint32_t mode) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t off = 0; off < 256; off += 64) {
        RegTensor<int32_t> a, n, z;
        LoadAlign(a, secret + off);
        Duplicate(z, 0);
        Sub(n, z, a, m);
        StoreAlign(window + off, n, m);
        StoreAlign(window + 256 + off, a, m);
        StoreAlign(window + 512 + off, a, m);
        StoreAlign(window + 768 + off, n, m);
    }
    LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
    RegTensor<uint32_t> positions, starts, c, index, lane, base;
    RegTensor<int32_t> signs, negative;
    LoadAlign(positions, sparse);
    LoadAlign(signs, (__ubuf__ int32_t*) sparse + 64);
    Duplicate(c, 256U);
    Sub(starts, c, positions, m);
    ShiftRights(negative, signs, int16_t(31), m);
    Duplicate(c, 512U);
    And(c, c, (RegTensor<uint32_t>&) negative, m);
    Add(starts, starts, c, m);
    Arange((RegTensor<int32_t>&) lane, int32_t(0));
    RegTensor<int32_t> s0, s1, s2, s3, v;
    Duplicate(s0, 0);
    Duplicate(s1, 0);
    Duplicate(s2, 0);
    Duplicate(s3, 0);
#pragma nounroll
    for (uint16_t j = 0; j < tau; ++j) {
        Duplicate(index, uint32_t(j));
        Gather(base, starts, index);
        Add(index, lane, base, m);
        Gather(v, window, index, m);
        Add(s0, s0, v, m);
        Adds(index, index, 64U, m);
        Gather(v, window, index, m);
        Add(s1, s1, v, m);
        Adds(index, index, 64U, m);
        Gather(v, window, index, m);
        Add(s2, s2, v, m);
        Adds(index, index, 64U, m);
        Gather(v, window, index, m);
        Add(s3, s3, v, m);
    }
    RegTensor<int32_t> largest, a, b, magnitude;
    Duplicate(largest, 0);
#pragma unroll
    for (uint16_t quarter = 0; quarter < 4; ++quarter) {
        if (quarter == 0)
            b = s0;
        else if (quarter == 1)
            b = s1;
        else if (quarter == 2)
            b = s2;
        else
            b = s3;
        LoadAlign(a, accumulator + quarter * 64);
        // Same centered arithmetic as the unfused path.
        MlDsaCenterReg(b, m);
        if (mode == 1)
            Sub(a, a, b, m);
        else
            Add(a, a, b, m);
        MlDsaCenterReg(a, m);
        if (mode == 2)
            Abs(magnitude, b, m);
        else
            Abs(magnitude, a, m);
        Max(largest, largest, magnitude, m);
        StoreAlign(accumulator + quarter * 64, a, m);
    }
    Reduce<ReduceType::MAX>(largest, largest, m);
    StoreAlign(maximum, largest, m);
}
} // namespace ascend_pqc
#endif
