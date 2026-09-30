#pragma once

/**
 * @file expand_mask_host.hpp
 * @brief FIPS 204 ExpandMask / poly_uniform_gamma1（γ₁=2¹⁹）Host。
 *
 * 对齐 pqcrystals：SHAKE256(seed‖nonce_le16) → squeeze ≥640B → polyz_unpack。
 * 向量：y[i] ← gamma1(seed, L·κ + i)，κ 为 rejection 批号（polyvecl_uniform_gamma1）。
 */

#include "f204_expand_mask_65/params.hpp"
#include "f204_pack_sig_65/pack_host.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace f204_expand_mask_65 {

using Shake256SqueezeFn = void (*)(void *ctx, const uint8_t seed[kCrhBytes], uint16_t nonce,
                                   size_t offset, uint8_t *out, size_t outlen);

inline void poly_uniform_gamma1(int32_t coeffs[kN], const uint8_t seed[kCrhBytes], uint16_t nonce,
                                Shake256SqueezeFn squeeze, void *squeeze_ctx)
{
    uint8_t buf[kPolyUniformGamma1NBlocks * kShake256Rate];
    size_t offset = 0;
    for (int b = 0; b < kPolyUniformGamma1NBlocks; ++b) {
        squeeze(squeeze_ctx, seed, nonce, offset, buf + b * kShake256Rate, kShake256Rate);
        offset += static_cast<size_t>(kShake256Rate);
    }
    f204_pack_sig_65::polyz_unpack(coeffs, buf);
}

/** ExpandMask 一批：κ 为批号（0,1,2,…），内部 nonce = L·κ + i。 */
inline void expand_mask(int32_t y[kL][kN], const uint8_t rhopp[kCrhBytes], uint16_t kappa_batch,
                        Shake256SqueezeFn squeeze, void *squeeze_ctx)
{
    for (int i = 0; i < kL; ++i) {
        const uint16_t nonce = static_cast<uint16_t>(kL * kappa_batch + i);
        poly_uniform_gamma1(y[i], rhopp, nonce, squeeze, squeeze_ctx);
    }
}

inline bool coeffs_in_gamma1(const int32_t *a, int n)
{
    for (int i = 0; i < n; ++i) {
        if (a[i] < -(kGamma1 - 1) || a[i] > kGamma1) {
            return false;
        }
    }
    return true;
}

} // namespace f204_expand_mask_65
