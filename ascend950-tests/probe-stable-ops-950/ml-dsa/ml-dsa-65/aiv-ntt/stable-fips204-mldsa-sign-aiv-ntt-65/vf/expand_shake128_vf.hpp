/**
 * S65-R-ub：ExpandA/PolyUniform 用 SHAKE128，置换走 KeccakSinglePermutation。
 * 状态常驻 UB（u32 even/odd lane）；禁每轮 pack/unpack uint64[25]（R01 hang 教训，非复用其挂接配方）。
 * 契约对齐本核 Shake128InitAbsorb + ShakeSqueeze + RejUniform。
 */
#pragma once
#include "keccak_single.hpp"

#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510

namespace ascend_pqc {
namespace s65_r_ub_expand {

constexpr uint32_t kShake128Rate = 168U;

__aicore__ inline void ZeroState(AscendC::LocalTensor<uint32_t> state)
{
    AscendC::Duplicate(state, 0U, 64);
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void XorBytesUb(AscendC::LocalTensor<uint32_t> state, const uint8_t *p,
                                  uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t lane = i / 8U;
        const uint32_t byteInLane = i % 8U;
        const uint32_t half = (byteInLane < 4U) ? 0U : 1U;
        const uint32_t shift = (byteInLane % 4U) * 8U;
        const uint32_t idx = 2U * lane + half;
        const uint32_t old = state.GetValue(idx);
        state.SetValue(idx, old ^ (static_cast<uint32_t>(p[i]) << shift));
    }
}

__aicore__ inline void XorByteAt(AscendC::LocalTensor<uint32_t> state, uint32_t pos, uint8_t v)
{
    const uint32_t lane = pos / 8U;
    const uint32_t byteInLane = pos % 8U;
    const uint32_t half = (byteInLane < 4U) ? 0U : 1U;
    const uint32_t shift = (byteInLane % 4U) * 8U;
    const uint32_t idx = 2U * lane + half;
    state.SetValue(idx, state.GetValue(idx) ^ (static_cast<uint32_t>(v) << shift));
}

__aicore__ inline void StoreOutputBytesUb(uint8_t *dst, AscendC::LocalTensor<uint32_t> state,
                                          uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t lane = i / 8U;
        const uint32_t byteInLane = i % 8U;
        const uint32_t half = (byteInLane < 4U) ? 0U : 1U;
        const uint32_t shift = (byteInLane % 4U) * 8U;
        const uint32_t idx = 2U * lane + half;
        dst[i] = static_cast<uint8_t>((state.GetValue(idx) >> shift) & 0xffU);
    }
}

__aicore__ inline void PermuteInPlace(AscendC::LocalTensor<uint32_t> state,
                                      AscendC::LocalTensor<uint32_t> table)
{
    AscendC::PipeBarrier<PIPE_ALL>();
    ascend_pqc::KeccakSinglePermutation(reinterpret_cast<__ubuf__ uint32_t *>(state.GetPhyAddr()),
                                        reinterpret_cast<__ubuf__ uint32_t *>(table.GetPhyAddr()));
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void InitTables(AscendC::LocalTensor<uint32_t> table)
{
    const uint32_t rcLo[24] = {
        1,      0x8082, 0x808a,     0x80008000, 0x808b,     0x80000001, 0x80008081, 0x8009,
        0x8a,   0x88,   0x80008009, 0x8000000a, 0x8000808b, 0x8b,       0x8089,     0x8003,
        0x8002, 0x80,   0x800a,     0x8000000a, 0x80008081, 0x8080,     0x80000001, 0x80008008};
    const uint32_t rcHi[24] = {0,          0,          0x80000000, 0x80000000, 0,
                               0,          0x80000000, 0x80000000, 0,          0,
                               0,          0,          0,          0x80000000, 0x80000000,
                               0x80000000, 0x80000000, 0x80000000, 0,          0x80000000,
                               0x80000000, 0x80000000, 0,          0x80000000};
    ascend_pqc::InitKeccakSingleTables(table, rcLo, rcHi);
}

/** 吸收 in 后 Finalize（域分隔 0x1f‖…‖0x80）；随后可反复 SqueezeRate。 */
__aicore__ inline void Shake128AbsorbFinalize(AscendC::LocalTensor<uint32_t> state,
                                              AscendC::LocalTensor<uint32_t> table,
                                              const uint8_t *in, uint32_t inlen)
{
    ZeroState(state);
    uint32_t offset = 0;
    while (offset + kShake128Rate <= inlen) {
        XorBytesUb(state, in + offset, kShake128Rate);
        PermuteInPlace(state, table);
        offset += kShake128Rate;
    }
    const uint32_t rem = inlen - offset;
    XorBytesUb(state, in + offset, rem);
    XorByteAt(state, rem, 0x1fU);
    XorByteAt(state, kShake128Rate - 1U, 0x80U);
    PermuteInPlace(state, table);
}

/** 挤出一整 rate 字节到 out[0..rate)；若非首块则先 permute。first=true 表示吸收后首块。 */
__aicore__ inline void Shake128SqueezeRate(uint8_t *out, AscendC::LocalTensor<uint32_t> state,
                                           AscendC::LocalTensor<uint32_t> table, bool first)
{
    if (!first) {
        PermuteInPlace(state, table);
    }
    StoreOutputBytesUb(out, state, kShake128Rate);
}

} // namespace s65_r_ub_expand
} // namespace ascend_pqc

#endif
