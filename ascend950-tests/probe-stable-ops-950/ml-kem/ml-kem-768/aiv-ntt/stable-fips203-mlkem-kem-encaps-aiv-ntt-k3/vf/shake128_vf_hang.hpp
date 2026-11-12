/**
 * R01/R01b：SampleNTT Shake128，置换走 KeccakSinglePermutation。
 * R01b：状态常驻 UB（u32 even/odd lane），禁止每轮 permute pack/unpack uint64[25]。
 */
#pragma once
#include "fips203_device_sha3.hpp"
#include "keccak_single.hpp"

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)

namespace r01_shake_vf {

__aicore__ inline void ZeroState(AscendC::LocalTensor<uint32_t> state)
{
    AscendC::Duplicate(state, 0U, 64);
    AscendC::PipeBarrier<PIPE_ALL>();
}

/** 按小端把字节异或进 Keccak 状态（lane i → state[2i]/state[2i+1]）。 */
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

__aicore__ inline void Shake128OneShotVf(uint8_t *out, uint32_t outlen, const uint8_t *in,
                                         uint32_t inlen, AscendC::LocalTensor<uint32_t> state,
                                         AscendC::LocalTensor<uint32_t> table)
{
    using namespace F203SeDeviceKeccak;
    ZeroState(state);
    uint32_t offset = 0;
    while (offset + SHAKE128_RATE <= inlen) {
        XorBytesUb(state, in + offset, SHAKE128_RATE);
        PermuteInPlace(state, table);
        offset += SHAKE128_RATE;
    }
    const uint32_t rem = inlen - offset;
    XorBytesUb(state, in + offset, rem);
    XorByteAt(state, rem, 0x1fU);
    XorByteAt(state, SHAKE128_RATE - 1U, 0x80U);
    PermuteInPlace(state, table);

    uint32_t produced = 0;
    while (produced < outlen) {
        uint32_t chunk = outlen - produced;
        if (chunk > SHAKE128_RATE) {
            chunk = SHAKE128_RATE;
        }
        StoreOutputBytesUb(out + produced, state, chunk);
        produced += chunk;
        if (produced < outlen) {
            PermuteInPlace(state, table);
        }
    }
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

}  // namespace r01_shake_vf

#endif
