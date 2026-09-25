#pragma once

/**
 * @file expand_s_host.hpp
 * @brief FIPS 204 ExpandS / poly_uniform_eta（η=2）Host 实现。
 *
 * 语义对齐 pqcrystals-dilithium mldsa-87_ref：
 *   SHAKE256(seed‖nonce_le16) → rej_eta → coeffs ∈ [-2,2]
 * KeyGen：s1 ← ExpandS(ρ', 0..L-1)；s2 ← ExpandS(ρ', L..L+K-1)
 *
 * SHAKE 后端：调用方提供 squeeze 回调（探针用 tiny_sha3；golden 用 Python hashlib）。
 * 无 AscendC / 无 NTT；属 C-DSA-SAMPLE-KEYGEN（aiv-ntt 路线 Host 波）。
 */

#include "f204_sample_keygen/params.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace f204_sample_keygen {

/**
 * 从随机字节流拒绝采样 η=2 系数。
 * @return 写入 a 的系数个数（可 < len）。
 */
inline unsigned rej_eta2(int32_t *a, unsigned len, const uint8_t *buf, unsigned buflen)
{
    unsigned ctr = 0;
    unsigned pos = 0;
    while (ctr < len && pos < buflen) {
        uint32_t t0 = buf[pos] & 0x0Fu;
        uint32_t t1 = buf[pos++] >> 4;
        if (t0 < 15u) {
            t0 = t0 - ((205u * t0) >> 10) * 5u;
            a[ctr++] = static_cast<int32_t>(2 - t0);
        }
        if (t1 < 15u && ctr < len) {
            t1 = t1 - ((205u * t1) >> 10) * 5u;
            a[ctr++] = static_cast<int32_t>(2 - t1);
        }
    }
    return ctr;
}

/**
 * XOF 回调：写入 out[0..outlen) 为 SHAKE256(seed‖nonce) 的续挤出字节。
 * 约定：同一 (seed,nonce) 上多次调用时，offset 为已挤出总长，本次写 outlen 字节。
 */
using Shake256SqueezeFn = void (*)(void *ctx, const uint8_t seed[kCrhBytes], uint16_t nonce,
                                   size_t offset, uint8_t *out, size_t outlen);

/**
 * 采样单个多项式：coeffs[N] ∈ [-η,η]，η=2。
 */
inline void poly_uniform_eta2(int32_t coeffs[kN], const uint8_t seed[kCrhBytes], uint16_t nonce,
                              Shake256SqueezeFn squeeze, void *squeeze_ctx)
{
    uint8_t buf[kShake256Rate];
    unsigned ctr = 0;
    size_t offset = 0;

    const unsigned first_blocks = static_cast<unsigned>(kPolyUniformEtaNBlocks);
    for (unsigned b = 0; b < first_blocks; ++b) {
        squeeze(squeeze_ctx, seed, nonce, offset, buf, kShake256Rate);
        offset += static_cast<size_t>(kShake256Rate);
        ctr += rej_eta2(coeffs + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake256Rate);
    }

    while (ctr < static_cast<unsigned>(kN)) {
        squeeze(squeeze_ctx, seed, nonce, offset, buf, kShake256Rate);
        offset += static_cast<size_t>(kShake256Rate);
        ctr += rej_eta2(coeffs + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake256Rate);
    }
}

/** s1：L 个多项式，nonce = 0 .. L-1。 */
inline void expand_s1(int32_t s1[kL][kN], const uint8_t rhoprime[kCrhBytes], Shake256SqueezeFn squeeze,
                      void *squeeze_ctx)
{
    for (int i = 0; i < kL; ++i) {
        poly_uniform_eta2(s1[i], rhoprime, static_cast<uint16_t>(i), squeeze, squeeze_ctx);
    }
}

/** s2：K 个多项式，nonce = L .. L+K-1。 */
inline void expand_s2(int32_t s2[kK][kN], const uint8_t rhoprime[kCrhBytes], Shake256SqueezeFn squeeze,
                      void *squeeze_ctx)
{
    for (int i = 0; i < kK; ++i) {
        poly_uniform_eta2(s2[i], rhoprime, static_cast<uint16_t>(kL + i), squeeze, squeeze_ctx);
    }
}

/** 检查系数是否均在 [-η,η]。 */
inline bool coeffs_in_eta(const int32_t *coeffs, int n, int32_t eta)
{
    for (int i = 0; i < n; ++i) {
        if (coeffs[i] < -eta || coeffs[i] > eta) {
            return false;
        }
    }
    return true;
}

} // namespace f204_sample_keygen
