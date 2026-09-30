#pragma once

/**
 * @file pack_host.hpp
 * @brief ML-DSA-65 Host sigEncode / w1Encode / hint pack (FIPS Alg.26–28).
 *
 * Locked to γ₁=2¹⁹, γ₂=(q−1)/32 (Dilithium3 / ML-DSA-65).
 */

#include "f204_pack_sig_65/params.hpp"

#include <cstdint>
#include <cstring>

namespace f204_pack_sig_65 {

/** polyz_pack: coeffs in [-(γ₁−1), γ₁] → 640B (γ₁=2¹⁹). */
inline void polyz_pack(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 2; ++i) {
        uint32_t t0 = static_cast<uint32_t>(kGamma1 - a[2 * i + 0]);
        uint32_t t1 = static_cast<uint32_t>(kGamma1 - a[2 * i + 1]);
        r[5 * i + 0] = static_cast<uint8_t>(t0);
        r[5 * i + 1] = static_cast<uint8_t>(t0 >> 8);
        r[5 * i + 2] = static_cast<uint8_t>((t0 >> 16) | (t1 << 4));
        r[5 * i + 3] = static_cast<uint8_t>(t1 >> 4);
        r[5 * i + 4] = static_cast<uint8_t>(t1 >> 12);
    }
}

inline void polyz_unpack(int32_t r[kN], const uint8_t *a)
{
    for (int i = 0; i < kN / 2; ++i) {
        r[2 * i + 0] = a[5 * i + 0];
        r[2 * i + 0] |= static_cast<int32_t>(a[5 * i + 1]) << 8;
        r[2 * i + 0] |= static_cast<int32_t>(a[5 * i + 2]) << 16;
        r[2 * i + 0] &= 0xFFFFF;

        r[2 * i + 1] = a[5 * i + 2] >> 4;
        r[2 * i + 1] |= static_cast<int32_t>(a[5 * i + 3]) << 4;
        r[2 * i + 1] |= static_cast<int32_t>(a[5 * i + 4]) << 12;

        r[2 * i + 0] = kGamma1 - r[2 * i + 0];
        r[2 * i + 1] = kGamma1 - r[2 * i + 1];
    }
}

/** w1Encode / polyw1_pack: coeffs in [0,15] → 128B. */
inline void polyw1_pack(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 2; ++i) {
        r[i] = static_cast<uint8_t>(a[2 * i + 0] | (a[2 * i + 1] << 4));
    }
}

/**
 * pack_sig: σ = c̃ ‖ z ‖ h. h is sparse hint (0/1 coeffs), weight ≤ ω.
 * Layout matches pqcrystals pack_sig.
 */
inline void pack_sig(uint8_t sig[kSigBytes], const uint8_t c[kCtildeBytes],
                     const int32_t z[kL][kN], const int32_t h[kK][kN])
{
    std::memcpy(sig, c, kCtildeBytes);
    uint8_t *p = sig + kCtildeBytes;
    for (int i = 0; i < kL; ++i) {
        polyz_pack(p + i * kPolyzPackedBytes, z[i]);
    }
    p += kL * kPolyzPackedBytes;

    std::memset(p, 0, kPolyhPackedBytes);
    unsigned k = 0;
    for (int i = 0; i < kK; ++i) {
        for (int j = 0; j < kN; ++j) {
            if (h[i][j] != 0) {
                p[k++] = static_cast<uint8_t>(j);
            }
        }
        p[kOmega + i] = static_cast<uint8_t>(k);
    }
}

/**
 * unpack_sig: returns false if malformed (FIPS strong-EUF checks).
 */
inline bool unpack_sig(uint8_t c[kCtildeBytes], int32_t z[kL][kN], int32_t h[kK][kN],
                       const uint8_t sig[kSigBytes])
{
    std::memcpy(c, sig, kCtildeBytes);
    const uint8_t *p = sig + kCtildeBytes;
    for (int i = 0; i < kL; ++i) {
        polyz_unpack(z[i], p + i * kPolyzPackedBytes);
    }
    p += kL * kPolyzPackedBytes;

    unsigned k = 0;
    for (int i = 0; i < kK; ++i) {
        for (int j = 0; j < kN; ++j) {
            h[i][j] = 0;
        }
        if (p[kOmega + i] < k || p[kOmega + i] > static_cast<unsigned>(kOmega)) {
            return false;
        }
        for (unsigned j = k; j < p[kOmega + i]; ++j) {
            if (j > k && p[j] <= p[j - 1]) {
                return false;
            }
            h[i][p[j]] = 1;
        }
        k = p[kOmega + i];
    }
    for (unsigned j = k; j < static_cast<unsigned>(kOmega); ++j) {
        if (p[j]) {
            return false;
        }
    }
    return true;
}

} // namespace f204_pack_sig_65
