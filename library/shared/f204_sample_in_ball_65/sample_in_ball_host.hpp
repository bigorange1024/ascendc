#pragma once

/**
 * @file sample_in_ball_host.hpp
 * @brief FIPS 204 SampleInBall / poly_challenge（τ=49）Host。
 *
 * SHAKE256(c̃) → 8B signs + rejection sampling positions；τ 个 ±1，其余 0。
 * 对齐 pqcrystals poly_challenge（CTILDEBYTES=48）。
 */

#include "f204_sample_in_ball_65/params.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace f204_sample_in_ball_65 {

/** 一次性挤出：out = SHAKE256(seed)[0..outlen)。 */
using Shake256OnceFn = void (*)(void *ctx, const uint8_t seed[kCtildeBytes], uint8_t *out,
                                size_t outlen);

/**
 * 流式挤出：按 offset 取 SHAKE256(seed) 的续字节（探针用 tiny_sha3 全量再切片）。
 * 对 SampleInBall：需要 ≥1 block，可能续挤。
 */
using Shake256SqueezeSeedFn = void (*)(void *ctx, const uint8_t seed[kCtildeBytes], size_t offset,
                                       uint8_t *out, size_t outlen);

inline void sample_in_ball(int32_t c[kN], const uint8_t seed[kCtildeBytes],
                           Shake256SqueezeSeedFn squeeze, void *squeeze_ctx)
{
    uint8_t buf[kShake256Rate];
    size_t offset = 0;
    squeeze(squeeze_ctx, seed, offset, buf, kShake256Rate);
    offset += static_cast<size_t>(kShake256Rate);

    uint64_t signs = 0;
    for (int i = 0; i < 8; ++i) {
        signs |= static_cast<uint64_t>(buf[i]) << (8 * i);
    }
    unsigned pos = 8;

    for (int i = 0; i < kN; ++i) {
        c[i] = 0;
    }

    for (int i = kN - kTau; i < kN; ++i) {
        unsigned b = 0;
        for (;;) {
            if (pos >= static_cast<unsigned>(kShake256Rate)) {
                squeeze(squeeze_ctx, seed, offset, buf, kShake256Rate);
                offset += static_cast<size_t>(kShake256Rate);
                pos = 0;
            }
            b = buf[pos++];
            if (b <= static_cast<unsigned>(i)) {
                break;
            }
        }
        c[i] = c[b];
        c[b] = 1 - 2 * static_cast<int32_t>(signs & 1u);
        signs >>= 1;
    }
}

inline int count_nonzero(const int32_t *a, int n)
{
    int z = 0;
    for (int i = 0; i < n; ++i) {
        if (a[i] != 0) {
            ++z;
        }
    }
    return z;
}

inline bool is_valid_challenge(const int32_t *a, int n, int tau)
{
    int nz = 0;
    for (int i = 0; i < n; ++i) {
        if (a[i] == 0) {
            continue;
        }
        if (a[i] != 1 && a[i] != -1) {
            return false;
        }
        ++nz;
    }
    return nz == tau;
}

} // namespace f204_sample_in_ball_65
