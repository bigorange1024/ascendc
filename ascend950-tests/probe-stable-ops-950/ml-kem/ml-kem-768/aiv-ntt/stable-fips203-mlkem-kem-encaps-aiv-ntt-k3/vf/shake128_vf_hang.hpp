/**
 * R01：SampleNTT 用 Shake128，置换走 KeccakSinglePermutation（需已 Init 的 table + state UB）。
 * 吸收/填充/挤出语义对齐 F203SeDeviceKeccak::Shake128OneShot；仅替换 PermuteChain。
 */
#pragma once
#include "fips203_device_sha3.hpp"
#include "keccak_single.hpp"

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)

namespace r01_shake_vf {

__aicore__ inline void PackState(AscendC::LocalTensor<uint32_t> state, const uint64_t a[25])
{
    for (int i = 0; i < 25; ++i) {
        state.SetValue(2 * i, static_cast<uint32_t>(a[i] & 0xffffffffU));
        state.SetValue(2 * i + 1, static_cast<uint32_t>(a[i] >> 32));
    }
}

__aicore__ inline void UnpackState(uint64_t a[25], AscendC::LocalTensor<uint32_t> state)
{
    for (int i = 0; i < 25; ++i) {
        const uint32_t lo = state.GetValue(2 * i);
        const uint32_t hi = state.GetValue(2 * i + 1);
        a[i] = static_cast<uint64_t>(lo) | (static_cast<uint64_t>(hi) << 32);
    }
}

__aicore__ inline void PermuteVf(uint64_t a[25], AscendC::LocalTensor<uint32_t> state,
                                 AscendC::LocalTensor<uint32_t> table)
{
    PackState(state, a);
    AscendC::PipeBarrier<PIPE_ALL>();
    ascend_pqc::KeccakSinglePermutation(reinterpret_cast<__ubuf__ uint32_t *>(state.GetPhyAddr()),
                                        reinterpret_cast<__ubuf__ uint32_t *>(table.GetPhyAddr()));
    AscendC::PipeBarrier<PIPE_ALL>();
    UnpackState(a, state);
}

/** 与 F203SeDeviceKeccak::Shake128OneShot 同构；置换走 VF。 */
__aicore__ inline void Shake128OneShotVf(uint8_t *out, uint32_t outlen, const uint8_t *in,
                                         uint32_t inlen, AscendC::LocalTensor<uint32_t> state,
                                         AscendC::LocalTensor<uint32_t> table)
{
    using namespace F203SeDeviceKeccak;
    uint64_t a[25];
    for (int i = 0; i < 25; ++i) {
        a[i] = 0;
    }
    uint32_t offset = 0;
    while (offset + SHAKE128_RATE <= inlen) {
        XorBytes(a, in + offset, SHAKE128_RATE);
        PermuteVf(a, state, table);
        offset += SHAKE128_RATE;
    }
    const uint32_t rem = inlen - offset;
    XorBytes(a, in + offset, rem);
    const uint32_t suffixLane = rem / 8U;
    const uint32_t suffixShift = (rem % 8U) * 8U;
    a[suffixLane] ^= static_cast<uint64_t>(0x1fU) << suffixShift;
    const uint32_t padPos = SHAKE128_RATE - 1U;
    const uint32_t padLane = padPos / 8U;
    const uint32_t padShift = (padPos % 8U) * 8U;
    a[padLane] ^= static_cast<uint64_t>(0x80U) << padShift;
    PermuteVf(a, state, table);

    uint32_t produced = 0;
    while (produced < outlen) {
        uint32_t chunk = outlen - produced;
        if (chunk > SHAKE128_RATE) {
            chunk = SHAKE128_RATE;
        }
        StoreOutputBytes(out + produced, a, 0, chunk);
        produced += chunk;
        if (produced < outlen) {
            PermuteVf(a, state, table);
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
