/**
 * ML-DSA 批处理设备/Host 组件（950）。
 * 隶属跨请求 batch 吞吐路线；勿与 910 aiv-ntt-shard 混读。
 */
#pragma once
#include "kernel_operator.h"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// acc is an ordinary, normalized inverse-NTT polynomial in [0,q).
// product is the exact signed tau-sparse convolution of t1<<13:
// |product| <= 60*(q-1), hence |acc-product| < 61*q < 2^29.
// The rounded 2^23 quotient leaves |r| <= 2^22+61*8191 < q;
// one masked add therefore returns exactly the canonical field residue.
__simd_vf__ inline void MlDsaSparseVerifySubtractVF(__ubuf__ int32_t* acc,
                                                    __ubuf__ int32_t* product) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t off = 0; off < 256; off += 64) {
        RegTensor<int32_t> a, b, t, u, c;
        LoadAlign(a, acc + off);
        LoadAlign(b, product + off);
        Sub(a, a, b, m);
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
        StoreAlign(acc + off, a, m);
    }
}
} // namespace ascend_pqc
#endif
