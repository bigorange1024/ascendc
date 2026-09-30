#pragma once

/**
 * @file expand_a_host.hpp
 * @brief FIPS 204 ExpandA / poly_uniform（SHAKE128 + rej_uniform）Host · ML-DSA-44。
 *
 * mat[i][j] ← poly_uniform(ρ, (i≪8)+j)；对齐 pqcrystals Dilithium2 polyvec_matrix_expand。
 */

#include "f204_expand_a_44/params.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace f204_expand_a_44 {

using Shake128SqueezeFn = void (*)(void *ctx, const uint8_t seed[kSeedBytes], uint16_t nonce,
                                   size_t offset, uint8_t *out, size_t outlen);

inline unsigned rej_uniform(int32_t *a, unsigned len, const uint8_t *buf, unsigned buflen)
{
    unsigned ctr = 0;
    unsigned pos = 0;
    while (ctr < len && pos + 3 <= buflen) {
        uint32_t t = buf[pos++];
        t |= static_cast<uint32_t>(buf[pos++]) << 8;
        t |= static_cast<uint32_t>(buf[pos++]) << 16;
        t &= 0x7FFFFFu;
        if (t < static_cast<uint32_t>(kQ)) {
            a[ctr++] = static_cast<int32_t>(t);
        }
    }
    return ctr;
}

inline void poly_uniform(int32_t coeffs[kN], const uint8_t seed[kSeedBytes], uint16_t nonce,
                         Shake128SqueezeFn squeeze, void *squeeze_ctx)
{
    unsigned buflen = static_cast<unsigned>(kPolyUniformNBlocks * kShake128Rate);
    uint8_t buf[kPolyUniformNBlocks * kShake128Rate + 2];
    size_t offset = 0;

    for (int b = 0; b < kPolyUniformNBlocks; ++b) {
        squeeze(squeeze_ctx, seed, nonce, offset, buf + b * kShake128Rate, kShake128Rate);
        offset += static_cast<size_t>(kShake128Rate);
    }

    unsigned ctr = rej_uniform(coeffs, static_cast<unsigned>(kN), buf, buflen);

    while (ctr < static_cast<unsigned>(kN)) {
        unsigned off = buflen % 3u;
        for (unsigned i = 0; i < off; ++i) {
            buf[i] = buf[buflen - off + i];
        }
        squeeze(squeeze_ctx, seed, nonce, offset, buf + off, kShake128Rate);
        offset += static_cast<size_t>(kShake128Rate);
        buflen = static_cast<unsigned>(kShake128Rate) + off;
        ctr += rej_uniform(coeffs + ctr, static_cast<unsigned>(kN) - ctr, buf, buflen);
    }
}

inline void expand_a(int32_t mat[kK][kL][kN], const uint8_t rho[kSeedBytes],
                     Shake128SqueezeFn squeeze, void *squeeze_ctx)
{
    for (int i = 0; i < kK; ++i) {
        for (int j = 0; j < kL; ++j) {
            const uint16_t nonce = static_cast<uint16_t>((i << 8) + j);
            poly_uniform(mat[i][j], rho, nonce, squeeze, squeeze_ctx);
        }
    }
}

inline bool coeffs_in_q(const int32_t *a, int n)
{
    for (int i = 0; i < n; ++i) {
        if (a[i] < 0 || a[i] >= kQ) {
            return false;
        }
    }
    return true;
}

} // namespace f204_expand_a_44
