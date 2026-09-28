#pragma once

/**
 * @file rounding_host.hpp
 * @brief ML-DSA Host rounding: Power2Round / Decompose / HighBits / LowBits /
 *        MakeHint / UseHint (FIPS 204 Alg.35–38 + hint helpers).
 *
 * Locked to ML-DSA-87 / γ₂=(q-1)/32 path (same as pqcrystals Dilithium5).
 * Header-only; no AscendC. Device vector path is a later MicroFill.
 */

#include "f204_rounding/params.hpp"

#include <cstdint>

namespace f204_rounding {

/**
 * Power2Round: a = a1·2^D + a0 with -2^{D-1} < a0 ≤ 2^{D-1}.
 * Returns a1; writes a0.
 */
inline int32_t power2round(int32_t *a0, int32_t a)
{
    const int32_t a1 = (a + (1 << (kD - 1)) - 1) >> kD;
    *a0 = a - (a1 << kD);
    return a1;
}

/**
 * Decompose: a = a1·α + a0 with bounds per FIPS / Dilithium5.
 * Returns a1 ∈ {0..15}; writes a0.
 */
inline int32_t decompose(int32_t *a0, int32_t a)
{
    int32_t a1 = (a + 127) >> 7;
    a1 = (a1 * 1025 + (1 << 21)) >> 22;
    a1 &= 15;

    *a0 = a - a1 * kAlpha;
    *a0 -= (((kQ - 1) / 2 - *a0) >> 31) & kQ;
    return a1;
}

/** HighBits(a) = a1 from Decompose. */
inline int32_t high_bits(int32_t a)
{
    int32_t a0;
    return decompose(&a0, a);
}

/** LowBits(a) = a0 from Decompose. */
inline int32_t low_bits(int32_t a)
{
    int32_t a0;
    (void)decompose(&a0, a);
    return a0;
}

/**
 * MakeHint: 1 iff low bits overflow into high bits
 * (Dilithium reference: a0 outside (-γ₂, γ₂] with corner case).
 */
inline unsigned make_hint(int32_t a0, int32_t a1)
{
    if (a0 > kGamma2 || a0 < -kGamma2 || (a0 == -kGamma2 && a1 != 0)) {
        return 1u;
    }
    return 0u;
}

/** UseHint: correct high bits given hint bit (γ₂=(q-1)/32 path). */
inline int32_t use_hint(int32_t a, unsigned hint)
{
    int32_t a0;
    const int32_t a1 = decompose(&a0, a);
    if (hint == 0u) {
        return a1;
    }
    if (a0 > 0) {
        return (a1 + 1) & 15;
    }
    return (a1 - 1) & 15;
}

} // namespace f204_rounding
