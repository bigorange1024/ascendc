/**
 * S44-R-u：与本核标量 MontgomeryReduce(a·b) 同构的 pointwise Mul VF（c⊙ŝ 路径）。
 * 布局：连续 int32[256]；域：DSA q=8380417 · QINV=58728449。
 * 异于 65 matvec MulAdd：本砖写出 out[i]=mont(a[i]·b[i])，无累加。
 */
#pragma once
#include "kernel_operator.h"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
namespace s44_r_u_pointwise {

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

/** out[i] = MontgomeryReduce(a[i]·b[i])，i∈[0,256)。 */
__simd_vf__ inline void PointwiseMontMul(__ubuf__ int32_t* a, __ubuf__ int32_t* b,
                                         __ubuf__ int32_t* out)
{
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t offset = 0; offset < 256; offset += 64) {
        RegTensor<int32_t> av, bv, p;
        LoadAlign(av, a + offset);
        LoadAlign(bv, b + offset);
        LazyMontMulReg(p, av, bv, mask);
        StoreAlign(out + offset, p, mask);
    }
}

} // namespace s44_r_u_pointwise
} // namespace ascend_pqc
#endif
