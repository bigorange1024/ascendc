/**
 * ML-DSA 稀疏运算 VF（挑战相关乘加）。
 */
#pragma once
#include "kernel_operator.h"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// Compact an exactly tau-sparse ternary challenge to public indices and signs.
__simd_vf__ inline void MlDsaSparseListVF(__ubuf__ int32_t* dense, __ubuf__ uint32_t* output) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<uint32_t>();
    RegTensor<uint32_t> base;
    Duplicate(base, 0U);
#pragma nounroll
    for (uint16_t chunk = 0; chunk < 4; ++chunk) {
        RegTensor<uint32_t> lane, index, flags, scan, prior, t, c, target, last, zero, one;
        RegTensor<int32_t> value;
        Arange((RegTensor<int32_t>&) lane, int32_t(0));
        LoadAlign(value, dense + chunk * 64);
        MaskReg valid;
        Compares<int32_t, AscendC::CMPMODE::NE>(valid, value, 0, m);
        Duplicate(one, 1U);
        Duplicate(zero, 0U);
        Select(flags, one, zero, valid);
        scan = flags;
#pragma nounroll
        for (uint16_t step = 1; step < 64; step *= 2) {
            Adds(index, lane, uint32_t(0U - step), m);
            Duplicate(c, 63U);
            And(index, index, c, m);
            Gather(prior, scan, index);
            Adds(t, lane, uint32_t(0U - step), m);
            ShiftRights((RegTensor<int32_t>&) t, (RegTensor<int32_t>&) t, int16_t(31), m);
            Not(t, t, m);
            And(prior, prior, t, m);
            Add(scan, scan, prior, m);
        }
        Add(target, base, scan, m);
        Adds(target, target, uint32_t(-1), m);
        Adds(index, lane, uint32_t(chunk * 64), m);
        Scatter(output, index, target, valid);
        Scatter((__ubuf__ int32_t*) output + 64, value, target, valid);
        Duplicate(index, 63U);
        Gather(last, scan, index);
        Add(base, base, last, m);
    }
}
// Reuse each public challenge index/sign across four coefficient registers.
__simd_callee__ inline void MlDsaSparseAccumulate(AscendC::Reg::RegTensor<int32_t>& sum,
                                                  AscendC::Reg::RegTensor<int32_t>& lane,
                                                  AscendC::Reg::RegTensor<uint32_t>& position,
                                                  AscendC::Reg::RegTensor<int32_t>& sign,
                                                  __ubuf__ int32_t* secret,
                                                  AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    RegTensor<uint32_t> index, c;
    RegTensor<int32_t> offset, negative, value;
    Sub(offset, lane, (RegTensor<int32_t>&) position, m);
    ShiftRights(negative, offset, int16_t(31), m);
    Duplicate(c, 255U);
    And(index, (RegTensor<uint32_t>&) offset, c, m);
    Gather(value, secret, index, m);
    Xor(value, value, negative, m);
    Sub(value, value, negative, m);
    Mul(value, value, sign, m);
    Add(sum, sum, value, m);
}
// Exact signed negacyclic product; tau*4096 < q/2, so reduction is unnecessary.
__simd_vf__ inline void MlDsaSparseProductVF(__ubuf__ int32_t* output,
                                             __ubuf__ int32_t* secret,
                                             __ubuf__ uint32_t* sparse,
                                             uint32_t tau) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
    RegTensor<uint32_t> positions;
    RegTensor<int32_t> signs;
    LoadAlign(positions, sparse);
    LoadAlign(signs, (__ubuf__ int32_t*) sparse + 64);
    RegTensor<int32_t> sum0, sum1, sum2, sum3, lane0, lane1, lane2, lane3;
    Duplicate(sum0, 0);
    Duplicate(sum1, 0);
    Duplicate(sum2, 0);
    Duplicate(sum3, 0);
    Arange(lane0, int32_t(0));
    Adds(lane1, lane0, 64, m);
    Adds(lane2, lane0, 128, m);
    Adds(lane3, lane0, 192, m);
#pragma nounroll
    for (uint16_t j = 0; j < tau; ++j) {
        RegTensor<uint32_t> index, position;
        RegTensor<int32_t> sign;
        Duplicate(index, uint32_t(j));
        Gather(position, positions, index);
        Gather(sign, signs, index);
        MlDsaSparseAccumulate(sum0, lane0, position, sign, secret, m);
        MlDsaSparseAccumulate(sum1, lane1, position, sign, secret, m);
        MlDsaSparseAccumulate(sum2, lane2, position, sign, secret, m);
        MlDsaSparseAccumulate(sum3, lane3, position, sign, secret, m);
    }
    StoreAlign(output, sum0, m);
    StoreAlign(output + 64, sum1, m);
    StoreAlign(output + 128, sum2, m);
    StoreAlign(output + 192, sum3, m);
}
} // namespace ascend_pqc
#endif
