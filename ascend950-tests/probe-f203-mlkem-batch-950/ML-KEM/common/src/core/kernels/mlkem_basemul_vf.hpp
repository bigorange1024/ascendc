/**
 * ML-KEM 基环乘（basemul）向量原语。
 *
 * NTT 域多项式逐项乘；Encaps/Decaps 矩阵-向量点积路径核心。
 */
#pragma once
#include "kernel_operator.h"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
__simd_callee__ inline void MlKemMontgomeryReg(AscendC::Reg::RegTensor<int32_t>& value,
                                               AscendC::Reg::MaskReg& mask) {
    using namespace AscendC::Reg;
    RegTensor<int32_t> t, c;
    Duplicate(c, -3327);
    Mul(t, value, c, mask);
    ShiftLefts(t, t, int16_t(16), mask);
    ShiftRights(t, t, int16_t(16), mask);
    Duplicate(c, 3329);
    Mul(t, t, c, mask);
    Sub(value, value, t, mask);
    ShiftRights(value, value, int16_t(16), mask);
}
// Inputs are canonical [0,q); all products fit int32. Convert B with R^2,
// multiply in Montgomery form, then return canonical ordinary coefficients.
__simd_vf__ inline void MlKemBaseMulReg(__ubuf__ int32_t* a,
                                        __ubuf__ int32_t* b,
                                        __ubuf__ int32_t* roots,
                                        __ubuf__ int32_t* packedAcc) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t offset = 0; offset < 128; offset += 64) {
        RegTensor<int32_t> a0, a1, b0, b1, r, u, v, e, o, c, old;
        LoadAlign(a0, a + offset);
        LoadAlign(a1, a + 128 + offset);
        LoadAlign(b0, b + offset);
        LoadAlign(b1, b + 128 + offset);
        LoadAlign(r, roots + offset);
        Duplicate(c, 1353);
        Mul(b0, b0, c, mask);
        MlKemMontgomeryReg(b0, mask);
        Mul(b1, b1, c, mask);
        MlKemMontgomeryReg(b1, mask);
        Mul(e, a0, b0, mask);
        MlKemMontgomeryReg(e, mask);
        Mul(u, a1, b1, mask);
        MlKemMontgomeryReg(u, mask);
        Mul(u, u, r, mask);
        MlKemMontgomeryReg(u, mask);
        Add(e, e, u, mask);
        Mul(o, a0, b1, mask);
        MlKemMontgomeryReg(o, mask);
        Mul(v, a1, b0, mask);
        MlKemMontgomeryReg(v, mask);
        Add(o, o, v, mask);
        LoadAlign(old, packedAcc + offset);
        Add(e, e, old, mask);
        LoadAlign(old, packedAcc + 128 + offset);
        Add(o, o, old, mask);
        // The sum lies in (-2q,3q); centered Barrett followed by one correction.
        Duplicate(c, 20159);
        Mul(u, e, c, mask);
        Mul(v, o, c, mask);
        Duplicate(c, 1 << 25);
        Add(u, u, c, mask);
        Add(v, v, c, mask);
        ShiftRights(u, u, int16_t(26), mask);
        ShiftRights(v, v, int16_t(26), mask);
        Duplicate(c, 3329);
        Mul(u, u, c, mask);
        Mul(v, v, c, mask);
        Sub(e, e, u, mask);
        Sub(o, o, v, mask);
        ShiftRights(u, e, int16_t(31), mask);
        ShiftRights(v, o, int16_t(31), mask);
        And(u, u, c, mask);
        And(v, v, c, mask);
        Add(e, e, u, mask);
        Add(o, o, v, mask);
        StoreAlign(packedAcc + offset, e, mask);
        StoreAlign(packedAcc + 128 + offset, o, mask);
    }
}
} // namespace ascend_pqc
#endif
