#pragma once

/**
 * @file rounding_host.hpp
 * @brief ML-DSA-44 Host rounding：γ₂=(q−1)/88 分支（对齐 Dilithium2 / MODE=2）。
 *
 * 禁止与 f204_rounding（γ₂=/32）混用。Header-only。
 */

#include "f204_rounding_44/params.hpp"

#include <cstdint>

namespace f204_rounding_44 {

inline int32_t power2round(int32_t *a0, int32_t a)
{
    const int32_t a1 = (a + (1 << (kD - 1)) - 1) >> kD;
    *a0 = a - (a1 << kD);
    return a1;
}

inline int32_t decompose(int32_t *a0, int32_t a)
{
    int32_t a1 = (a + 127) >> 7;
    a1 = (a1 * 11275 + (1 << 23)) >> 24;
    a1 ^= ((43 - a1) >> 31) & a1;

    *a0 = a - a1 * kAlpha;
    *a0 -= (((kQ - 1) / 2 - *a0) >> 31) & kQ;
    return a1;
}

inline int32_t high_bits(int32_t a)
{
    int32_t a0;
    return decompose(&a0, a);
}

inline int32_t low_bits(int32_t a)
{
    int32_t a0;
    (void)decompose(&a0, a);
    return a0;
}

inline unsigned make_hint(int32_t a0, int32_t a1)
{
    if (a0 > kGamma2 || a0 < -kGamma2 || (a0 == -kGamma2 && a1 != 0)) {
        return 1u;
    }
    return 0u;
}

inline int32_t use_hint(int32_t a, unsigned hint)
{
    int32_t a0;
    const int32_t a1 = decompose(&a0, a);
    if (hint == 0u) {
        return a1;
    }
    if (a0 > 0) {
        return (a1 == kHighBitsMax) ? 0 : a1 + 1;
    }
    return (a1 == 0) ? kHighBitsMax : a1 - 1;
}

} // namespace f204_rounding_44
