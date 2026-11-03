/**
 * ML-DSA 矩阵行点积 VF。
 */
#pragma once
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// Canonical products are accumulated exactly in int32 (l<=7), then reduced once.
__simd_vf__ inline void MlDsaMatrixDotVF(__ubuf__ int32_t* out,
                                         __ubuf__ int32_t* matrix,
                                         __ubuf__ int32_t* vector,
                                         uint32_t columns) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t off = 0; off < 256; off += 64) {
        RegTensor<int32_t> sum, a, b, p, t, u, c;
        Duplicate(sum, 0);
#pragma nounroll
        for (uint16_t col = 0; col < columns; ++col) {
            LoadAlign(a, matrix + col * 256 + off);
            LoadAlign(b, vector + col * 256 + off);
            MlDsaMulWideReg(p, a, b, m);
            Add(sum, sum, p, m);
        }
        Adds(t, sum, int32_t(1 << 22), m);
        ShiftRights(t, t, int16_t(23), m);
        ShiftLefts(u, t, int16_t(23), m);
        Duplicate(c, 8191);
        Mul(t, t, c, m);
        Sub(u, u, t, m);
        Sub(sum, sum, u, m);
        ShiftRights(t, sum, int16_t(31), m);
        Duplicate(c, 8380417);
        And(t, t, c, m);
        Add(sum, sum, t, m);
        StoreAlign(out + off, sum, m);
    }
}
} // namespace ascend_pqc
#endif
