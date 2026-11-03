/**
 * ML-DSA 稀疏窗 VF（窗口化稀疏乘）。
 */
#pragma once
#include "mldsa_sparse_vf.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// Pre-expand the negacyclic boundary and both challenge signs. For position p,
// lane i reads window[256-p+i] for +1, or window[768-p+i] for -1.
// The four 256-word quarters are [-s,s,s,-s]. This removes modulo, sign
// correction and multiplication from every coefficient in the sparse loop.
__simd_vf__ inline void MlDsaSparseWindowInitVF(__ubuf__ int32_t* window,
                                                __ubuf__ int32_t* secret) {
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
}
__simd_vf__ inline void MlDsaSparseWindowProductVF(__ubuf__ int32_t* output,
                                                   __ubuf__ int32_t* window,
                                                   __ubuf__ uint32_t* sparse,
                                                   uint32_t tau) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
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
    StoreAlign(output, s0, m);
    StoreAlign(output + 64, s1, m);
    StoreAlign(output + 128, s2, m);
    StoreAlign(output + 192, s3, m);
}
} // namespace ascend_pqc
#endif
