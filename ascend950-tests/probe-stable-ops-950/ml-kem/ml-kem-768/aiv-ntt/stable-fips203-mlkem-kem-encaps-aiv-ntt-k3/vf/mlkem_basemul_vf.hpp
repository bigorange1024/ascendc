/**
 * R03 本地副本（只读参照自 probe-f203-mlkem-batch-950/.../mlkem_basemul_vf.hpp）。
 * 禁止再 #include 批处理树；适配改动只落本文件/调用点。
 */
/**
 * ML-KEM 基环乘（basemul）向量原语 — 单对多项式 × 多项式。
 *
 * 与 `mlkem_matrix_dot_vf.hpp` 的差异：
 *   - 本文件做 **一对** (a,b) 的 NTT 域乘法并 **累加** 到 packedAcc；
 *   - matrix_dot 则对一整行矩阵元 Σ_col BaseMul(A[row,col], v[col])，用 gather 交错布局。
 *
 * 系数布局（与 matrix_dot 的 i/j 交错不同）：
 *   a[0..127] / a[128..255] 分别为 even/odd 半区连续存放（LoadAlign 友好）。
 * 公式仍是二次扩域：
 *   e = a0·b0 + a1·b1·ζ    （偶部）
 *   o = a0·b1 + a1·b0      （奇部）
 * 全程 Montgomery：先把 b 乘 R²(=1353) 再 mont，乘积每次 Mul 后 mont 收回。
 *
 * q=3329；Montgomery 常数 -q^{-1} mod 2^{16} = -3327（见 MlKemMontgomeryReg）。
 */
#pragma once
#include "kernel_operator.h"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {

/**
 * Montgomery 约化一步（寄存器版）：value ← mont(value)。
 * 实现：t = (value * (-q^{-1})) mod 2^{16}；value ← (value - t·q) >> 16。
 * 调用约定：输入已是「Montgomery 域乘积」或待缩尺的量。
 */
__simd_callee__ inline void MlKemMontgomeryReg(AscendC::Reg::RegTensor<int32_t>& value,
                                               AscendC::Reg::MaskReg& mask) {
    using namespace AscendC::Reg;
    RegTensor<int32_t> t, c;
    Duplicate(c, -3327); // -q^{-1} mod 2^16
    Mul(t, value, c, mask);
    ShiftLefts(t, t, int16_t(16), mask); // 截断到低 16 位再符号扩展回去
    ShiftRights(t, t, int16_t(16), mask);
    Duplicate(c, 3329); // q
    Mul(t, t, c, mask);
    Sub(value, value, t, mask);
    ShiftRights(value, value, int16_t(16), mask);
}

// Inputs are canonical [0,q); all products fit int32. Convert B with R^2,
// multiply in Montgomery form, then return canonical ordinary coefficients.
/**
 * MlKemBaseMulReg：a × b → 累加进 packedAcc（同布局 even@0..127 / odd@128..）。
 * roots[offset] 提供本批 even 半区对应的 ζ。
 */
__simd_vf__ inline void MlKemBaseMulReg(__ubuf__ int32_t* a,
                                        __ubuf__ int32_t* b,
                                        __ubuf__ int32_t* roots,
                                        __ubuf__ int32_t* packedAcc) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t offset = 0; offset < 128; offset += 64) {
        RegTensor<int32_t> a0, a1, b0, b1, r, u, v, e, o, c, old;

        // 半区连续加载：a0/b0 ← even 半区；a1/b1 ← odd 半区（+128）。
        LoadAlign(a0, a + offset);
        LoadAlign(a1, a + 128 + offset);
        LoadAlign(b0, b + offset);
        LoadAlign(b1, b + 128 + offset);
        LoadAlign(r, roots + offset);

        // b ← b · R² 再 mont → Montgomery 域，后续 a·b 一次 mont 即回普通域。
        Duplicate(c, 1353); // R² mod q
        Mul(b0, b0, c, mask);
        MlKemMontgomeryReg(b0, mask);
        Mul(b1, b1, c, mask);
        MlKemMontgomeryReg(b1, mask);

        // e = mont(a0·b0) + mont( mont(a1·b1) · ζ )
        Mul(e, a0, b0, mask);
        MlKemMontgomeryReg(e, mask);
        Mul(u, a1, b1, mask);
        MlKemMontgomeryReg(u, mask);
        Mul(u, u, r, mask);
        MlKemMontgomeryReg(u, mask);
        Add(e, e, u, mask);

        // o = mont(a0·b1) + mont(a1·b0)
        Mul(o, a0, b1, mask);
        MlKemMontgomeryReg(o, mask);
        Mul(v, a1, b0, mask);
        MlKemMontgomeryReg(v, mask);
        Add(o, o, v, mask);

        // 与已有累加器相加（多列点积时反复调用）。
        LoadAlign(old, packedAcc + offset);
        Add(e, e, old, mask);
        LoadAlign(old, packedAcc + 128 + offset);
        Add(o, o, old, mask);

        // The sum lies in (-2q,3q); centered Barrett followed by one correction.
        // Barrett：mu=20159 ≈ 2^26/q；再按符号位加回 q 收到 [0,q)。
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
        ShiftRights(u, e, int16_t(31), mask); // 符号掩码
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
