/**
 * ML-DSA 寄存器级 NTT 布局 / 原语。
 */
#pragma once
#include "register_butterfly_layout.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
template <bool Inverse, int Stage>
__simd_callee__ inline void DsaRegisterButterfly(AscendC::Reg::RegTensor<int32_t>& a,
                                                 AscendC::Reg::RegTensor<int32_t>& b,
                                                 __ubuf__ int32_t* roots,
                                                 int chunk,
                                                 AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    constexpr int offset = Inverse ? (Stage < 4 ? kMldsaInverseSmallRootOffset + Stage * 128
                                                : kMldsaInverseWideRootOffset + (Stage - 4) * 128)
                                   : (Stage < 4 ? kMldsaForwardWideRootOffset + Stage * 128
                                                : kMldsaForwardSmallRootOffset + (Stage - 4) * 128);
    RegTensor<int32_t> r, t, u, c;
    LoadAlign(r, roots + offset + chunk);
    if constexpr (Inverse) {
        MlDsaSubReg(t, a, b, m);
        MlDsaAddReg(a, a, b, m);
        MlDsaMulWideReg(u, t, r, m);
        b = u;
        if constexpr (Stage == 7) {
            Duplicate(c, 8347681);
            MlDsaMulWideReg(a, a, c, m);
            MlDsaMulWideReg(b, b, c, m);
        }
    } else {
        if constexpr (Stage == 0) {
            ShiftRights(t, a, int16_t(31), m);
            Duplicate(c, 8380417);
            And(t, t, c, m);
            Add(a, a, t, m);
            ShiftRights(t, b, int16_t(31), m);
            And(t, t, c, m);
            Add(b, b, t, m);
        }
        MlDsaMulWideReg(t, b, r, m);
        MlDsaSubReg(u, a, t, m);
        MlDsaAddReg(a, a, t, m);
        b = u;
    }
}
template <bool Inverse, int Stage, int Shift>
__simd_callee__ inline void DsaRegisterPair(AscendC::Reg::RegTensor<int32_t>& x,
                                            AscendC::Reg::RegTensor<int32_t>& y,
                                            __ubuf__ int32_t* roots,
                                            int chunk,
                                            AscendC::Reg::MaskReg& m) {
    AscendC::Reg::RegTensor<int32_t> a, b;
    PqcPackButterfly<Shift>(a, b, x, y, m);
    DsaRegisterButterfly<Inverse, Stage>(a, b, roots, chunk, m);
    PqcUnpackButterfly<Shift>(x, y, a, b, m);
}
__simd_vf__ inline void
MlDsaRegisterNttVF(__ubuf__ int32_t* values, __ubuf__ int32_t* roots, bool inverse) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
    RegTensor<int32_t> v0, v1, v2, v3;
    LoadAlign(v0, values);
    LoadAlign(v1, values + 64);
    LoadAlign(v2, values + 128);
    LoadAlign(v3, values + 192);
    if (inverse) {
        DsaRegisterPair<true, 0, 0>(v0, v1, roots, 0, m);
        DsaRegisterPair<true, 0, 0>(v2, v3, roots, 64, m);
        DsaRegisterPair<true, 1, 1>(v0, v1, roots, 0, m);
        DsaRegisterPair<true, 1, 1>(v2, v3, roots, 64, m);
        DsaRegisterPair<true, 2, 2>(v0, v1, roots, 0, m);
        DsaRegisterPair<true, 2, 2>(v2, v3, roots, 64, m);
        DsaRegisterPair<true, 3, 3>(v0, v1, roots, 0, m);
        DsaRegisterPair<true, 3, 3>(v2, v3, roots, 64, m);
        DsaRegisterPair<true, 4, 4>(v0, v1, roots, 0, m);
        DsaRegisterPair<true, 4, 4>(v2, v3, roots, 64, m);
        DsaRegisterPair<true, 5, 5>(v0, v1, roots, 0, m);
        DsaRegisterPair<true, 5, 5>(v2, v3, roots, 64, m);
        DsaRegisterButterfly<true, 6>(v0, v1, roots, 0, m);
        DsaRegisterButterfly<true, 6>(v2, v3, roots, 64, m);
        DsaRegisterButterfly<true, 7>(v0, v2, roots, 0, m);
        DsaRegisterButterfly<true, 7>(v1, v3, roots, 64, m);
    } else {
        DsaRegisterButterfly<false, 0>(v0, v2, roots, 0, m);
        DsaRegisterButterfly<false, 0>(v1, v3, roots, 64, m);
        DsaRegisterButterfly<false, 1>(v0, v1, roots, 0, m);
        DsaRegisterButterfly<false, 1>(v2, v3, roots, 64, m);
        DsaRegisterPair<false, 2, 5>(v0, v1, roots, 0, m);
        DsaRegisterPair<false, 2, 5>(v2, v3, roots, 64, m);
        DsaRegisterPair<false, 3, 4>(v0, v1, roots, 0, m);
        DsaRegisterPair<false, 3, 4>(v2, v3, roots, 64, m);
        DsaRegisterPair<false, 4, 3>(v0, v1, roots, 0, m);
        DsaRegisterPair<false, 4, 3>(v2, v3, roots, 64, m);
        DsaRegisterPair<false, 5, 2>(v0, v1, roots, 0, m);
        DsaRegisterPair<false, 5, 2>(v2, v3, roots, 64, m);
        DsaRegisterPair<false, 6, 1>(v0, v1, roots, 0, m);
        DsaRegisterPair<false, 6, 1>(v2, v3, roots, 64, m);
        DsaRegisterPair<false, 7, 0>(v0, v1, roots, 0, m);
        DsaRegisterPair<false, 7, 0>(v2, v3, roots, 64, m);
    }
    StoreAlign(values, v0, m);
    StoreAlign(values + 64, v1, m);
    StoreAlign(values + 128, v2, m);
    StoreAlign(values + 192, v3, m);
}
} // namespace ascend_pqc
#endif
