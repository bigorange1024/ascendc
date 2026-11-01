/**
 * @file shake_inc.hpp
 * @brief 设备侧增量 SHAKE128/256（吸收一次 + 按块挤出），供 Dilithium rej 采样。
 * 语义对齐 FIPS 202 / pqcrystals stream128|256；置换用 KeccakF1600Kernel::PermuteFast（本实验对齐 SLH/F203 Sha3；相对原 KeyGen Chain）。
 */
#pragma once

#include "keccak_f1600.h"
#include "params.hpp"

#include <cstdint>

namespace mldsa44_device {

constexpr uint32_t kShake128Rate = 168U;
constexpr uint32_t kShake256Rate = 136U;

struct ShakeState {
    uint64_t a[25];
    uint32_t rate;
    uint32_t pos; // 挤出游标（字节）
    uint8_t absorbing; // 1=仍可吸收；0=已切换挤出
};

__aicore__ inline void ShakeClear(ShakeState &st)
{
    for (int i = 0; i < 25; ++i) {
        st.a[i] = 0;
    }
    st.pos = 0;
    st.absorbing = 1;
}

__aicore__ inline uint64_t LoadPartialLane(const uint8_t *p, uint32_t n)
{
    uint64_t v = 0;
    for (uint32_t i = 0; i < n; ++i) {
        v |= static_cast<uint64_t>(p[i]) << (8U * i);
    }
    return v;
}

__aicore__ inline void XorBytes(uint64_t a[25], const uint8_t *p, uint32_t n)
{
    // 禁止对本地缓冲做未对齐 u64 宽读（SIM 会错数；CPU 孪生常仍过）
    uint32_t lane = 0;
    while (n >= 8U) {
        a[lane] ^= LoadPartialLane(p, 8U);
        p += 8U;
        n -= 8U;
        ++lane;
    }
    if (n > 0U) {
        a[lane] ^= LoadPartialLane(p, n);
    }
}

__aicore__ inline void ShakeAbsorb(ShakeState &st, const uint8_t *in, uint32_t inlen)
{
    // 本探针 KeyGen 路径消息均短于 rate（ρ‖nonce≤34B / ρ'‖nonce≤66B / ξ‖K‖L=34B）
    // 故走单次吸收；若未来需要长消息，再补满块循环。
    XorBytes(st.a, in, inlen);
    st.pos = inlen; // 暂存已吸收长度，Finalize 用
}

__aicore__ inline void ShakeFinalize(ShakeState &st)
{
    const uint32_t rem = st.pos;
    const uint32_t suffixLane = rem / 8U;
    const uint32_t suffixShift = (rem % 8U) * 8U;
    st.a[suffixLane] ^= static_cast<uint64_t>(0x1fU) << suffixShift;
    const uint32_t padPos = st.rate - 1U;
    const uint32_t padLane = padPos / 8U;
    const uint32_t padShift = (padPos % 8U) * 8U;
    st.a[padLane] ^= static_cast<uint64_t>(0x80U) << padShift;
    KeccakF1600Kernel::PermuteFast(st.a);
    st.pos = 0;
    st.absorbing = 0;
}

__aicore__ inline void ShakeSqueeze(ShakeState &st, uint8_t *out, uint32_t outlen)
{
    uint32_t produced = 0;
    while (produced < outlen) {
        if (st.pos == st.rate) {
            KeccakF1600Kernel::PermuteFast(st.a);
            st.pos = 0;
        }
        const uint32_t avail = st.rate - st.pos;
        uint32_t chunk = outlen - produced;
        if (chunk > avail) {
            chunk = avail;
        }
        for (uint32_t i = 0; i < chunk; ++i) {
            const uint32_t bytePos = st.pos + i;
            const uint32_t lane = bytePos / 8U;
            const uint32_t shift = (bytePos % 8U) * 8U;
            out[produced + i] = static_cast<uint8_t>((st.a[lane] >> shift) & 0xffU);
        }
        st.pos += chunk;
        produced += chunk;
    }
}

__aicore__ inline void Shake128InitAbsorb(ShakeState &st, const uint8_t *in, uint32_t inlen)
{
    ShakeClear(st);
    st.rate = kShake128Rate;
    ShakeAbsorb(st, in, inlen);
    ShakeFinalize(st);
}

__aicore__ inline void Shake256InitAbsorb(ShakeState &st, const uint8_t *in, uint32_t inlen)
{
    ShakeClear(st);
    st.rate = kShake256Rate;
    ShakeAbsorb(st, in, inlen);
    ShakeFinalize(st);
}

/** SHAKE256 oneshot（短消息）：seed expand / H(pk)。 */
__aicore__ inline void Shake256OneShot(uint8_t *out, uint32_t outlen, const uint8_t *in, uint32_t inlen)
{
    ShakeState st;
    Shake256InitAbsorb(st, in, inlen);
    ShakeSqueeze(st, out, outlen);
}

} // namespace mldsa44_device
