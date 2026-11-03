/**
 * ML-DSA 球采样 / 范数相关向量辅助。
 *
 * 供拒绝采样与范数检查路径使用（与 gamma1/gamma2 阈值相关）。
 */
#pragma once
#include "kernel_operator.h"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
__simd_vf__ inline void DsaBallVectorVF(__ubuf__ uint32_t* output,
                                        __ubuf__ uint32_t* accepted,
                                        uint32_t tau,
                                        uint32_t signLo,
                                        uint32_t signHi) {
    using namespace AscendC::Reg;
    MaskReg all = CreateMask<uint32_t>(), older, same, low;
    RegTensor<uint32_t> original, positions, lane, index, b, next, lo, hi, shift, c, sign;
    LoadAlign(original, accepted);
    positions = original;
    Arange((RegTensor<int32_t>&) lane, int32_t(0));
#pragma nounroll
    for (uint16_t k = 1; k < tau; ++k) {
        Duplicate(index, uint32_t(k));
        Gather(b, original, index);
        Compares<uint32_t, AscendC::CMPMODE::LT>(older, lane, uint32_t(k), all);
        Compare<uint32_t, AscendC::CMPMODE::EQ>(same, positions, b, older);
        Duplicate(next, 256U - tau + uint32_t(k));
        Select(positions, next, positions, same);
    }
    Duplicate(lo, signLo);
    Duplicate(hi, signHi);
    Duplicate(c, 31U);
    And(shift, lane, c, all);
    ShiftRight(lo, lo, (RegTensor<int32_t>&) shift, all);
    ShiftRight(hi, hi, (RegTensor<int32_t>&) shift, all);
    Compares<uint32_t, AscendC::CMPMODE::LT>(low, lane, 32U, all);
    Select(sign, lo, hi, low);
    Duplicate(c, 1U);
    And(sign, sign, c, all);
    Add(sign, sign, sign, all);
    Sub(sign, c, sign, all);
    uint32_t count = tau;
    MaskReg valid = UpdateMask<uint32_t>(count);
    StoreAlign(output, positions, valid);
    StoreAlign(output + 64, sign, valid);
}
} // namespace ascend_pqc
#endif
