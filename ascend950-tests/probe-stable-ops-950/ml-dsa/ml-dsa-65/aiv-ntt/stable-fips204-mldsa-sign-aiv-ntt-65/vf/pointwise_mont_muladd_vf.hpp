/**
 * S65-R-u：与本核标量 MontgomeryReduce(a·b) 同构的 pointwise MulAdd VF。
 * 布局：连续 int32[256]（非 KEM even/odd packed）；域：DSA q=8380417 · QINV=58728449。
 * 只读参照 batch DsaLazyMontMul 数学；本文件自洽，禁 #include 批处理树。
 * 累加不做模约（对齐 Sign matvec：acc += mont(a·z)）。
 */
#pragma once
#include "kernel_operator.h"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
namespace s65_r_u_pointwise {

/** Lazy Mont mul：out = (a·b · R^{-1}) mod q 的有符号代表（可负），对齐标量 MontgomeryReduce。 */
__simd_callee__ inline void LazyMontMulReg(AscendC::Reg::RegTensor<int32_t>& out,
                                           AscendC::Reg::RegTensor<int32_t>& a,
                                           AscendC::Reg::RegTensor<int32_t>& b,
                                           AscendC::Reg::MaskReg& mask)
{
    using namespace AscendC::Reg;
    RegTensor<int32_t> lo, hi, c, t, unused, mhi;
    Mull(lo, hi, a, b, mask);
    Duplicate(c, 58728449); // kQinv
    Mul(t, lo, c, mask);
    Duplicate(c, 8380417); // kQ
    Mull(unused, mhi, t, c, mask);
    Sub(out, hi, mhi, mask);
}

/** acc[i] += MontgomeryReduce(a[i]·b[i])，i∈[0,256)。 */
__simd_vf__ inline void PointwiseMontMulAdd(__ubuf__ int32_t* a, __ubuf__ int32_t* b,
                                            __ubuf__ int32_t* acc)
{
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t offset = 0; offset < 256; offset += 64) {
        RegTensor<int32_t> av, bv, p, old;
        LoadAlign(av, a + offset);
        LoadAlign(bv, b + offset);
        LazyMontMulReg(p, av, bv, mask);
        LoadAlign(old, acc + offset);
        Add(p, p, old, mask);
        StoreAlign(acc + offset, p, mask);
    }
}

} // namespace s65_r_u_pointwise
} // namespace ascend_pqc
#endif
