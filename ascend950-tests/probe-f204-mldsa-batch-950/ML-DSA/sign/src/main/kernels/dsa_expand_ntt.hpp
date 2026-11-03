/**
 * ML-DSA 矩阵展开 + NTT 辅助原语（expand / NTT 相关 VF 或 inline）。
 *
 * 被 mldsa_flow 在 ExpandMatrix / 独立批预处理阶段包含。
 */
#pragma once
#include "kernel_operator.h"
#include "../include/pqc/tiling.hpp"
#include "mldsa_mont_ntt.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
template <int Bits>
__simd_callee__ inline void DsaDecodeYReg(AscendC::Reg::RegTensor<int32_t>& value,
                                          __ubuf__ uint32_t* packed,
                                          AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    RegTensor<uint32_t> lane, bit, index, shift, other, a, b, c, t;
    Arange((RegTensor<int32_t>&) lane, int32_t(0));
    Duplicate(c, uint32_t(Bits));
    Mul(bit, lane, c, m);
    ShiftRights(index, bit, int16_t(5), m);
    Duplicate(c, 31U);
    And(shift, bit, c, m);
    Adds(other, index, 1U, m);
    Gather(a, packed, index, m);
    Gather(b, packed, other, m);
    ShiftRight(a, a, (RegTensor<int32_t>&) shift, m);
    Duplicate(c, 32U);
    Sub(t, c, shift, m);
    ShiftLeft(b, b, (RegTensor<int32_t>&) t, m);
    Duplicate(t, 0U);
    Sub(t, t, shift, m);
    ShiftRights((RegTensor<int32_t>&) t, (RegTensor<int32_t>&) t, int16_t(31), m);
    And(b, b, t, m);
    Or(a, a, b, m);
    Duplicate(c, (1U << Bits) - 1);
    And(a, a, c, m);
    Duplicate(value, int32_t(1U << (Bits - 1)));
    Sub(value, value, (RegTensor<int32_t>&) a, m);
}
__simd_vf__ inline void DsaExpandMaskNttVF(__ubuf__ int32_t* y,
                                           __ubuf__ int32_t* hat,
                                           __ubuf__ uint32_t* packed,
                                           __ubuf__ int32_t* roots,
                                           uint32_t bits) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
    RegTensor<int32_t> v0, v1, v2, v3, a0, b0, a1, b1;
    if (bits == 18) {
        DsaDecodeYReg<18>(v0, packed, m);
        DsaDecodeYReg<18>(v1, packed + 36, m);
        DsaDecodeYReg<18>(v2, packed + 72, m);
        DsaDecodeYReg<18>(v3, packed + 108, m);
    } else {
        DsaDecodeYReg<20>(v0, packed, m);
        DsaDecodeYReg<20>(v1, packed + 40, m);
        DsaDecodeYReg<20>(v2, packed + 80, m);
        DsaDecodeYReg<20>(v3, packed + 120, m);
    }
    StoreAlign(y, v0, m);
    StoreAlign(y + 64, v1, m);
    StoreAlign(y + 128, v2, m);
    StoreAlign(y + 192, v3, m);

    a0 = v0;
    b0 = v2;
    a1 = v1;
    b1 = v3;
    DsaMontRegisterButterfly<false, 0>(a0, b0, roots, 0, m);
    DsaMontRegisterButterfly<false, 0>(a1, b1, roots, 64, m);
    Interleave(v0, v1, a0, b0);
    Interleave(v2, v3, a1, b1);
    a0 = v0;
    b0 = v2;
    a1 = v1;
    b1 = v3;
    DsaMontRegisterButterfly<false, 1>(a0, b0, roots, 0, m);
    DsaMontRegisterButterfly<false, 1>(a1, b1, roots, 64, m);
    Interleave(v0, v1, a0, b0);
    Interleave(v2, v3, a1, b1);
    a0 = v0;
    b0 = v2;
    a1 = v1;
    b1 = v3;
    DsaMontRegisterButterfly<false, 2>(a0, b0, roots, 0, m);
    DsaMontRegisterButterfly<false, 2>(a1, b1, roots, 64, m);
    Interleave(v0, v1, a0, b0);
    Interleave(v2, v3, a1, b1);
    a0 = v0;
    b0 = v2;
    a1 = v1;
    b1 = v3;
    DsaMontRegisterButterfly<false, 3>(a0, b0, roots, 0, m);
    DsaMontRegisterButterfly<false, 3>(a1, b1, roots, 64, m);
    Interleave(v0, v1, a0, b0);
    Interleave(v2, v3, a1, b1);
    a0 = v0;
    b0 = v2;
    a1 = v1;
    b1 = v3;
    DsaMontRegisterButterfly<false, 4>(a0, b0, roots, 0, m);
    DsaMontRegisterButterfly<false, 4>(a1, b1, roots, 64, m);
    Interleave(v0, v1, a0, b0);
    Interleave(v2, v3, a1, b1);
    a0 = v0;
    b0 = v2;
    a1 = v1;
    b1 = v3;
    DsaMontRegisterButterfly<false, 5>(a0, b0, roots, 0, m);
    DsaMontRegisterButterfly<false, 5>(a1, b1, roots, 64, m);
    Interleave(v0, v1, a0, b0);
    Interleave(v2, v3, a1, b1);
    a0 = v0;
    b0 = v2;
    a1 = v1;
    b1 = v3;
    DsaMontRegisterButterfly<false, 6>(a0, b0, roots, 0, m);
    DsaMontRegisterButterfly<false, 6>(a1, b1, roots, 64, m);
    Interleave(v0, v1, a0, b0);
    Interleave(v2, v3, a1, b1);
    a0 = v0;
    b0 = v2;
    a1 = v1;
    b1 = v3;
    DsaMontRegisterButterfly<false, 7>(a0, b0, roots, 0, m);
    DsaMontRegisterButterfly<false, 7>(a1, b1, roots, 64, m);
    Interleave(v0, v1, a0, b0);
    Interleave(v2, v3, a1, b1);

    DsaLazyCanonical(v0, m);
    DsaLazyCanonical(v1, m);
    DsaLazyCanonical(v2, m);
    DsaLazyCanonical(v3, m);
    StoreAlign(hat, v0, m);
    StoreAlign(hat + 64, v1, m);
    StoreAlign(hat + 128, v2, m);
    StoreAlign(hat + 192, v3, m);
}
} // namespace ascend_pqc
#endif
