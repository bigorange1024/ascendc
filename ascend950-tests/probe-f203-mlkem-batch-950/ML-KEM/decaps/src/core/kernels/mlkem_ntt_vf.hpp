/**
 * ML-KEM NTT 向量原语（__simd_vf__）。
 *
 * 面向 AIV 寄存器/UB 上的蝶形与约化；被 encaps_main / device_core 包含。
 */
#pragma once
#include "mlkem_basemul_vf.hpp"
#if PQC_MLKEM_REGISTER_NTT
#include "mlkem_register_ntt.hpp"
#endif
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
__simd_vf__ inline void
MlKemStageNttVF(__ubuf__ int32_t* values, __ubuf__ int32_t* tables, bool inverse) {
    using namespace AscendC::Reg;
    MaskReg mask = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t stage = 0; stage < 7; ++stage) {
        const uint16_t shift = inverse ? stage + 1 : 7 - stage;
        const uint32_t length = 1U << shift;
#pragma nounroll
        for (uint16_t chunk = 0; chunk < 128; chunk += 64) {
            RegTensor<int32_t> a, b, r, t, u, c;
            RegTensor<uint32_t> pair, index, other, low, high;
            Arange((RegTensor<int32_t>&) pair, int32_t(0));
            Adds(pair, pair, uint32_t(chunk), mask);
            Duplicate(low, length - 1);
            And(low, pair, low, mask);
            ShiftRights(high, pair, int16_t(shift), mask);
            ShiftLefts(high, high, int16_t(shift + 1), mask);
            Add(index, high, low, mask);
            Adds(other, index, length, mask);
            Gather(a, values, index, mask);
            Gather(b, values, other, mask);
            LoadAlign(r, tables + ((inverse ? 7 : 0) + stage) * 640 + 512 + chunk);
            if (inverse) {
                if (stage == 0) {
                    Duplicate(c, 1441);
                    Mul(a, a, c, mask);
                    MlKemMontgomeryReg(a, mask);
                    Mul(b, b, c, mask);
                    MlKemMontgomeryReg(b, mask);
                }
                Add(t, a, b, mask);
                Sub(b, b, a, mask);
                Duplicate(c, 20159);
                Mul(u, t, c, mask);
                Adds(u, u, int32_t(1 << 25), mask);
                ShiftRights(u, u, int16_t(26), mask);
                Duplicate(c, 3329);
                Mul(u, u, c, mask);
                Sub(a, t, u, mask);
                Mul(b, b, r, mask);
                MlKemMontgomeryReg(b, mask);
                if (stage == 6) {
                    MlKemMontgomeryReg(a, mask);
                    MlKemMontgomeryReg(b, mask);
                }
            } else {
                Mul(t, b, r, mask);
                MlKemMontgomeryReg(t, mask);
                Sub(b, a, t, mask);
                Add(a, a, t, mask);
            }
            if (stage == 6) {
                // Return canonical coefficients directly, replacing the
                // level-2 Barrett/canonicalization passes after each NTT.
                if (!inverse) {
                    Duplicate(c, 20159);
                    Mul(t, a, c, mask);
                    Mul(u, b, c, mask);
                    Adds(t, t, int32_t(1 << 25), mask);
                    Adds(u, u, int32_t(1 << 25), mask);
                    ShiftRights(t, t, int16_t(26), mask);
                    ShiftRights(u, u, int16_t(26), mask);
                    Duplicate(c, 3329);
                    Mul(t, t, c, mask);
                    Mul(u, u, c, mask);
                    Sub(a, a, t, mask);
                    Sub(b, b, u, mask);
                }
                ShiftRights(t, a, int16_t(31), mask);
                ShiftRights(u, b, int16_t(31), mask);
                Duplicate(c, 3329);
                And(t, t, c, mask);
                And(u, u, c, mask);
                Add(a, a, t, mask);
                Add(b, b, u, mask);
            }
            Scatter(values, a, index, mask);
            Scatter(values, b, other, mask);
        }
        LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
    }
}
#ifndef PQC_MLKEM_REGISTER_NTT_MASK
#define PQC_MLKEM_REGISTER_NTT_MASK 3
#endif
__aicore__ inline void
MlKemNttVF(__ubuf__ int32_t* values, __ubuf__ int32_t* tables, bool inverse) {
#if PQC_MLKEM_REGISTER_NTT
    if ((inverse ? 2 : 1) & PQC_MLKEM_REGISTER_NTT_MASK) {
        MlKemRegisterNttVF(values, tables, inverse);
        return;
    }
#endif
    MlKemStageNttVF(values, tables, inverse);
}
} // namespace ascend_pqc
#endif
