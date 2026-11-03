/**
 * Keccak/SHAKE 设备侧辅助（批处理路径复用）。
 *
 * 为矩阵采样、噪声 PRF、DSA 哈希等提供置换/海绵原语；可含单条、双掩码、向量流水实现。
 * 本文件是算子积木，不单独 launch；由 matrix_batch / noise / flow 等核调用。
 */
#pragma once
#include "keccak_single.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
__simd_vf__ inline void
PqcExtractKeccakStream(__ubuf__ uint32_t* state, __ubuf__ uint32_t* one, uint32_t stream) {
    using namespace AscendC::Reg;
    uint32_t n = 50;
    MaskReg m = UpdateMask<uint32_t>(n);
    RegTensor<uint32_t> i, v;
    Arange((RegTensor<int32_t>&) i, int32_t(0));
    ShiftLefts(i, i, int16_t(6), m);
    Adds(i, i, stream, m);
    Gather(v, state, i, m);
    StoreAlign(one, v, m);
}
__simd_vf__ inline void
PqcInsertKeccakStream(__ubuf__ uint32_t* state, __ubuf__ uint32_t* one, uint32_t stream) {
    using namespace AscendC::Reg;
    uint32_t n = 50;
    MaskReg m = UpdateMask<uint32_t>(n);
    RegTensor<uint32_t> i, v;
    Arange((RegTensor<int32_t>&) i, int32_t(0));
    ShiftLefts(i, i, int16_t(6), m);
    Adds(i, i, stream, m);
    LoadAlign(v, one);
    Scatter(state, v, i, m);
}
__aicore__ inline void PqcKeccakSingleStream(__ubuf__ uint32_t* state,
                                             __ubuf__ uint32_t* one,
                                             __ubuf__ uint32_t* table,
                                             uint32_t stream) {
    asc_vf_call<PqcExtractKeccakStream>(state, one, stream);
    AscendC::PipeBarrier<PIPE_V>();
    asc_vf_call<KeccakSinglePermutation>(one, table);
    AscendC::PipeBarrier<PIPE_V>();
    asc_vf_call<PqcInsertKeccakStream>(state, one, stream);
    AscendC::PipeBarrier<PIPE_V>();
}
} // namespace ascend_pqc
#endif
