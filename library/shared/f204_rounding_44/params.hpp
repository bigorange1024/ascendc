#pragma once

/**
 * @file params.hpp
 * @brief ML-DSA-44 rounding constants (FIPS 204 · γ₂=(q−1)/88).
 *
 * Independent of f204_rounding (87/65 · γ₂=/32). Do not hard-fit.
 */

#include <cstdint>

namespace f204_rounding_44 {

constexpr int32_t kQ = 8380417;
constexpr int32_t kD = 13;
constexpr int32_t kGamma2 = (kQ - 1) / 88; // 95232
constexpr int32_t kAlpha = 2 * kGamma2;    // 190464
/** HighBits range for γ₂=/88 path: a1 ∈ {0..43}. */
constexpr int32_t kHighBitsMax = 43;

} // namespace f204_rounding_44
