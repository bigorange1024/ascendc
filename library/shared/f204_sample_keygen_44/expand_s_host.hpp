#pragma once

/**
 * @file expand_s_host.hpp
 * @brief FIPS 204 ExpandS / poly_uniform_eta（η=2）Host · ML-DSA-44 (k,ℓ)=(4,4)。
 *
 * 算法与 87 同构（rej_eta2）；nonce 上界与矢量长按 (4,4)。
 * SHAKE 后端：调用方 squeeze 回调。无 AscendC。
 * 能力：C-DSA44-SAMPLE-KEYGEN。
 */

#include "f204_sample_keygen_44/params.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace f204_sample_keygen_44 {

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

using Shake256SqueezeFn = void (*)(void *ctx, const uint8_t seed[kCrhBytes], uint16_t nonce,
                                   size_t offset, uint8_t *out, size_t outlen);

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

inline void expand_s1(int32_t s1[kL][kN], const uint8_t rhoprime[kCrhBytes], Shake256SqueezeFn squeeze,
                      void *squeeze_ctx)
{
    for (int i = 0; i < kL; ++i) {
        poly_uniform_eta2(s1[i], rhoprime, static_cast<uint16_t>(i), squeeze, squeeze_ctx);
    }
}

inline void expand_s2(int32_t s2[kK][kN], const uint8_t rhoprime[kCrhBytes], Shake256SqueezeFn squeeze,
                      void *squeeze_ctx)
{
    for (int i = 0; i < kK; ++i) {
        poly_uniform_eta2(s2[i], rhoprime, static_cast<uint16_t>(kL + i), squeeze, squeeze_ctx);
    }
}

inline bool coeffs_in_eta(const int32_t *coeffs, int n, int32_t eta)
{
    for (int i = 0; i < n; ++i) {
        if (coeffs[i] < -eta || coeffs[i] > eta) {
            return false;
        }
    }
    return true;
}

} // namespace f204_sample_keygen_44
