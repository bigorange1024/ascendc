/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#pragma once
#include "mlkem_basemul_vf.hpp"
#include "register_butterfly_layout.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
template <bool Inverse, int Stage>
__simd_callee__ inline void KemRegisterButterfly(AscendC::Reg::RegTensor<int32_t>& a,
                                                 AscendC::Reg::RegTensor<int32_t>& b,
                                                 __ubuf__ int32_t* tables,
                                                 int chunk,
                                                 AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    RegTensor<int32_t> r, t, u, c;
    LoadAlign(r, tables + ((Inverse ? 7 : 0) + Stage) * 640 + 512 + chunk);
    if constexpr (Inverse) {
        if constexpr (Stage == 0) {
            Duplicate(c, 1441);
            Mul(a, a, c, m);
            MlKemMontgomeryReg(a, m);
            Mul(b, b, c, m);
            MlKemMontgomeryReg(b, m);
        }
        Add(t, a, b, m);
        Sub(b, b, a, m);
        Duplicate(c, 20159);
        Mul(u, t, c, m);
        Adds(u, u, int32_t(1 << 25), m);
        ShiftRights(u, u, int16_t(26), m);
        Duplicate(c, 3329);
        Mul(u, u, c, m);
        Sub(a, t, u, m);
        Mul(b, b, r, m);
        MlKemMontgomeryReg(b, m);
        if constexpr (Stage == 6) {
            MlKemMontgomeryReg(a, m);
            MlKemMontgomeryReg(b, m);
        }
    } else {
        Mul(t, b, r, m);
        MlKemMontgomeryReg(t, m);
        Sub(b, a, t, m);
        Add(a, a, t, m);
    }
    if constexpr (Stage == 6) {
        if constexpr (!Inverse) {
            Duplicate(c, 20159);
            Mul(t, a, c, m);
            Mul(u, b, c, m);
            Adds(t, t, int32_t(1 << 25), m);
            Adds(u, u, int32_t(1 << 25), m);
            ShiftRights(t, t, int16_t(26), m);
            ShiftRights(u, u, int16_t(26), m);
            Duplicate(c, 3329);
            Mul(t, t, c, m);
            Mul(u, u, c, m);
            Sub(a, a, t, m);
            Sub(b, b, u, m);
        }
        ShiftRights(t, a, int16_t(31), m);
        ShiftRights(u, b, int16_t(31), m);
        Duplicate(c, 3329);
        And(t, t, c, m);
        And(u, u, c, m);
        Add(a, a, t, m);
        Add(b, b, u, m);
    }
}
template <bool Inverse, int Stage, int Shift>
__simd_callee__ inline void KemRegisterPair(AscendC::Reg::RegTensor<int32_t>& x,
                                            AscendC::Reg::RegTensor<int32_t>& y,
                                            __ubuf__ int32_t* tables,
                                            int chunk,
                                            AscendC::Reg::MaskReg& m) {
    AscendC::Reg::RegTensor<int32_t> a, b;
    PqcPackButterfly<Shift>(a, b, x, y, m);
    KemRegisterButterfly<Inverse, Stage>(a, b, tables, chunk, m);
    PqcUnpackButterfly<Shift>(x, y, a, b, m);
}
__simd_vf__ inline void
MlKemRegisterNttVF(__ubuf__ int32_t* values, __ubuf__ int32_t* tables, bool inverse) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
    RegTensor<int32_t> v0, v1, v2, v3;
    LoadAlign(v0, values);
    LoadAlign(v1, values + 64);
    LoadAlign(v2, values + 128);
    LoadAlign(v3, values + 192);
    if (inverse) {
        KemRegisterPair<true, 0, 1>(v0, v1, tables, 0, m);
        KemRegisterPair<true, 0, 1>(v2, v3, tables, 64, m);
        KemRegisterPair<true, 1, 2>(v0, v1, tables, 0, m);
        KemRegisterPair<true, 1, 2>(v2, v3, tables, 64, m);
        KemRegisterPair<true, 2, 3>(v0, v1, tables, 0, m);
        KemRegisterPair<true, 2, 3>(v2, v3, tables, 64, m);
        KemRegisterPair<true, 3, 4>(v0, v1, tables, 0, m);
        KemRegisterPair<true, 3, 4>(v2, v3, tables, 64, m);
        KemRegisterPair<true, 4, 5>(v0, v1, tables, 0, m);
        KemRegisterPair<true, 4, 5>(v2, v3, tables, 64, m);
        KemRegisterButterfly<true, 5>(v0, v1, tables, 0, m);
        KemRegisterButterfly<true, 5>(v2, v3, tables, 64, m);
        KemRegisterButterfly<true, 6>(v0, v2, tables, 0, m);
        KemRegisterButterfly<true, 6>(v1, v3, tables, 64, m);
    } else {
        KemRegisterButterfly<false, 0>(v0, v2, tables, 0, m);
        KemRegisterButterfly<false, 0>(v1, v3, tables, 64, m);
        KemRegisterButterfly<false, 1>(v0, v1, tables, 0, m);
        KemRegisterButterfly<false, 1>(v2, v3, tables, 64, m);
        KemRegisterPair<false, 2, 5>(v0, v1, tables, 0, m);
        KemRegisterPair<false, 2, 5>(v2, v3, tables, 64, m);
        KemRegisterPair<false, 3, 4>(v0, v1, tables, 0, m);
        KemRegisterPair<false, 3, 4>(v2, v3, tables, 64, m);
        KemRegisterPair<false, 4, 3>(v0, v1, tables, 0, m);
        KemRegisterPair<false, 4, 3>(v2, v3, tables, 64, m);
        KemRegisterPair<false, 5, 2>(v0, v1, tables, 0, m);
        KemRegisterPair<false, 5, 2>(v2, v3, tables, 64, m);
        KemRegisterPair<false, 6, 1>(v0, v1, tables, 0, m);
        KemRegisterPair<false, 6, 1>(v2, v3, tables, 64, m);
    }
    StoreAlign(values, v0, m);
    StoreAlign(values + 64, v1, m);
    StoreAlign(values + 128, v2, m);
    StoreAlign(values + 192, v3, m);
}
} // namespace ascend_pqc
#endif
