/**
 * K1024-R-u：与本核标量 BasemulAdd 同构的 packed even/odd basemul VF。
 * 普通域 Mul + MlKemRemainderReg（非 Montgomery）；禁当批处理 MlKemBaseMulReg 直挂。
 * 布局：a/b/acc 均为 even@0..127 / odd@128..255；roots[0..127]=γ。
 */
#pragma once
#include "kernel_operator.h"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
namespace r_u_basemul {

// |n|<2^26 时 floor(2^32/q) 高乘估计；符号修正后收到约 [0,q)。
__simd_callee__ inline void RemainderReg(AscendC::Reg::RegTensor<int32_t>& r,
                                         AscendC::Reg::RegTensor<int32_t>& n,
                                         AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    RegTensor<int32_t> lo, h, c, t;
    Duplicate(c, 1290167);
    Mull(lo, h, n, c, m);
    Duplicate(c, 3329);
    Mul(t, h, c, m);
    Sub(r, n, t, m);
    ShiftRights(t, r, int16_t(31), m);
    And(t, t, c, m);
    Add(r, r, t, m);
    Sub(r, r, c, m);
    ShiftRights(t, r, int16_t(31), m);
    And(t, t, c, m);
    Add(r, r, t, m);
}

/**
 * packedAcc += BaseMul(a,b)（二次扩域），逐步 Remainder，对齐标量 BarrettRed 节奏。
 */
__simd_vf__ inline void BaseMulBarrettPackAdd(__ubuf__ int32_t* a,
                                              __ubuf__ int32_t* b,
                                              __ubuf__ int32_t* roots,
                                              __ubuf__ int32_t* packedAcc) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t offset = 0; offset < 128; offset += 64) {
        RegTensor<int32_t> a0, a1, b0, b1, r, p0, p1, e, o, t, old;

        LoadAlign(a0, a + offset);
        LoadAlign(a1, a + 128 + offset);
        LoadAlign(b0, b + offset);
        LoadAlign(b1, b + 128 + offset);
        LoadAlign(r, roots + offset);

        // e = rem(a0·b0) + rem( rem(a1·b1) · γ )
        Mul(p0, a0, b0, mask);
        RemainderReg(p0, p0, mask);
        Mul(p1, a1, b1, mask);
        RemainderReg(p1, p1, mask);
        Mul(p1, p1, r, mask);
        RemainderReg(p1, p1, mask);
        Add(e, p0, p1, mask);
        RemainderReg(e, e, mask);

        // o = rem(a0·b1) + rem(a1·b0)
        Mul(o, a0, b1, mask);
        RemainderReg(o, o, mask);
        Mul(t, a1, b0, mask);
        RemainderReg(t, t, mask);
        Add(o, o, t, mask);
        RemainderReg(o, o, mask);

        LoadAlign(old, packedAcc + offset);
        Add(e, e, old, mask);
        RemainderReg(e, e, mask);
        LoadAlign(old, packedAcc + 128 + offset);
        Add(o, o, old, mask);
        RemainderReg(o, o, mask);

        StoreAlign(packedAcc + offset, e, mask);
        StoreAlign(packedAcc + 128 + offset, o, mask);
    }
}

} // namespace r_u_basemul
} // namespace ascend_pqc
#endif
