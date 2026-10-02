/**
 * @file shake_inc.hpp
 * @brief 设备侧增量 SHAKE128/256：多块吸收 + 多次 Absorb 后再 Finalize。
 *
 * 自 keygen-device 复制并修复 ShakeAbsorb（Sign 的 M' 可达 8KiB）。
 * XorBytes / 字节 XOR 均 lane-safe（禁止未对齐 u64 宽读）。
 */
#pragma once

#include "keccak_f1600.h"
#include "params.hpp"

#include <cstdint>

namespace mldsa65_verify_device {

constexpr uint32_t kShake128Rate = 168U;
constexpr uint32_t kShake256Rate = 136U;

struct ShakeState {
    uint64_t a[25];
    uint32_t rate;
    uint32_t pos;      // 吸收：块内已写字节；挤出：块内已读字节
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

/** 从状态字节偏移 0 起 XOR n 字节（整块吸收辅助；lane-safe）。 */
__aicore__ inline void XorBytes(uint64_t a[25], const uint8_t *p, uint32_t n)
{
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

/**
 * 增量吸收：支持 inlen ≫ rate，且可多次调用后再 Finalize。
 * 满 rate 字节则 Keccak-f 置换，pos 归零继续。
 */
__aicore__ inline void ShakeAbsorb(ShakeState &st, const uint8_t *in, uint32_t inlen)
{
    while (inlen > 0U) {
        const uint32_t space = st.rate - st.pos;
        uint32_t take = inlen;
        if (take > space) {
            take = space;
        }
        // 按字节 XOR 到当前块偏移（避免跨 lane 未对齐 u64）
        for (uint32_t i = 0; i < take; ++i) {
            const uint32_t bytePos = st.pos + i;
            const uint32_t lane = bytePos / 8U;
            const uint32_t shift = (bytePos % 8U) * 8U;
            st.a[lane] ^= static_cast<uint64_t>(in[i]) << shift;
        }
        st.pos += take;
        in += take;
        inlen -= take;
        if (st.pos == st.rate) {
            KeccakF1600Kernel::PermuteChain(st.a);
            st.pos = 0;
        }
    }
}

/** 从 GM 分块拷到本地再吸收（msg / w1packed 等长缓冲）。 */
__aicore__ inline void ShakeAbsorbGm(ShakeState &st, const __gm__ uint8_t *in, uint32_t inlen)
{
    uint8_t chunk[kShake256Rate];
    while (inlen > 0U) {
        uint32_t take = inlen;
        if (take > kShake256Rate) {
            take = kShake256Rate;
        }
        for (uint32_t i = 0; i < take; ++i) {
            chunk[i] = in[i];
        }
        ShakeAbsorb(st, chunk, take);
        in += take;
        inlen -= take;
    }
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
    KeccakF1600Kernel::PermuteChain(st.a);
    st.pos = 0;
    st.absorbing = 0;
}

__aicore__ inline void ShakeSqueeze(ShakeState &st, uint8_t *out, uint32_t outlen)
{
    uint32_t produced = 0;
    while (produced < outlen) {
        if (st.pos == st.rate) {
            KeccakF1600Kernel::PermuteChain(st.a);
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

__aicore__ inline void Shake128Init(ShakeState &st)
{
    ShakeClear(st);
    st.rate = kShake128Rate;
}

__aicore__ inline void Shake256Init(ShakeState &st)
{
    ShakeClear(st);
    st.rate = kShake256Rate;
}

/** 吸收一次并 Finalize（短消息 / PolyUniform 流初始化）。 */
__aicore__ inline void Shake128InitAbsorb(ShakeState &st, const uint8_t *in, uint32_t inlen)
{
    Shake128Init(st);
    ShakeAbsorb(st, in, inlen);
    ShakeFinalize(st);
}

__aicore__ inline void Shake256InitAbsorb(ShakeState &st, const uint8_t *in, uint32_t inlen)
{
    Shake256Init(st);
    ShakeAbsorb(st, in, inlen);
    ShakeFinalize(st);
}

/** SHAKE256 oneshot：短消息 H(key‖rnd‖mu) 等。 */
__aicore__ inline void Shake256OneShot(uint8_t *out, uint32_t outlen, const uint8_t *in,
                                       uint32_t inlen)
{
    ShakeState st;
    Shake256InitAbsorb(st, in, inlen);
    ShakeSqueeze(st, out, outlen);
}

} // namespace mldsa65_verify_device
