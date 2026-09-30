#pragma once

/**
 * @file pack_host.hpp
 * @brief ML-DSA-44 Host sigEncode / w1Encode / hint pack。
 *
 * Locked to γ₁=2¹⁷, γ₂=(q−1)/88（Dilithium2 / ML-DSA-44）。
 */

#include "f204_pack_sig_44/params.hpp"

#include <cstdint>
#include <cstring>

namespace f204_pack_sig_44 {

/** polyz_pack: coeffs in [-(γ₁−1), γ₁] → 576B (γ₁=2¹⁷). */
inline void polyz_pack(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        uint32_t t0 = static_cast<uint32_t>(kGamma1 - a[4 * i + 0]);
        uint32_t t1 = static_cast<uint32_t>(kGamma1 - a[4 * i + 1]);
        uint32_t t2 = static_cast<uint32_t>(kGamma1 - a[4 * i + 2]);
        uint32_t t3 = static_cast<uint32_t>(kGamma1 - a[4 * i + 3]);

        r[9 * i + 0] = static_cast<uint8_t>(t0);
        r[9 * i + 1] = static_cast<uint8_t>(t0 >> 8);
        r[9 * i + 2] = static_cast<uint8_t>((t0 >> 16) | (t1 << 2));
        r[9 * i + 3] = static_cast<uint8_t>(t1 >> 6);
        r[9 * i + 4] = static_cast<uint8_t>((t1 >> 14) | (t2 << 4));
        r[9 * i + 5] = static_cast<uint8_t>(t2 >> 4);
        r[9 * i + 6] = static_cast<uint8_t>((t2 >> 12) | (t3 << 6));
        r[9 * i + 7] = static_cast<uint8_t>(t3 >> 2);
        r[9 * i + 8] = static_cast<uint8_t>(t3 >> 10);
    }
}

inline void polyz_unpack(int32_t r[kN], const uint8_t *a)
{
    for (int i = 0; i < kN / 4; ++i) {
        r[4 * i + 0] = a[9 * i + 0];
        r[4 * i + 0] |= static_cast<int32_t>(a[9 * i + 1]) << 8;
        r[4 * i + 0] |= static_cast<int32_t>(a[9 * i + 2]) << 16;
        r[4 * i + 0] &= 0x3FFFF;

        r[4 * i + 1] = a[9 * i + 2] >> 2;
        r[4 * i + 1] |= static_cast<int32_t>(a[9 * i + 3]) << 6;
        r[4 * i + 1] |= static_cast<int32_t>(a[9 * i + 4]) << 14;
        r[4 * i + 1] &= 0x3FFFF;

        r[4 * i + 2] = a[9 * i + 4] >> 4;
        r[4 * i + 2] |= static_cast<int32_t>(a[9 * i + 5]) << 4;
        r[4 * i + 2] |= static_cast<int32_t>(a[9 * i + 6]) << 12;
        r[4 * i + 2] &= 0x3FFFF;

        r[4 * i + 3] = a[9 * i + 6] >> 6;
        r[4 * i + 3] |= static_cast<int32_t>(a[9 * i + 7]) << 2;
        r[4 * i + 3] |= static_cast<int32_t>(a[9 * i + 8]) << 10;
        r[4 * i + 3] &= 0x3FFFF;

        r[4 * i + 0] = kGamma1 - r[4 * i + 0];
        r[4 * i + 1] = kGamma1 - r[4 * i + 1];
        r[4 * i + 2] = kGamma1 - r[4 * i + 2];
        r[4 * i + 3] = kGamma1 - r[4 * i + 3];
    }
}

/** w1Encode / polyw1_pack: coeffs in [0,43] → 192B. */
inline void polyw1_pack(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        r[3 * i + 0] = static_cast<uint8_t>(a[4 * i + 0] | (a[4 * i + 1] << 6));
        r[3 * i + 1] = static_cast<uint8_t>((a[4 * i + 1] >> 2) | (a[4 * i + 2] << 4));
        r[3 * i + 2] = static_cast<uint8_t>((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 2));
    }
}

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

} // namespace f204_pack_sig_44
