#pragma once

/**
 * @file params.hpp
 * @brief ML-DSA-87 rounding constants (FIPS 204 Table · Cat-5).
 *
 * GAMMA2 = (q-1)/32 — same branch as Dilithium mode-5 / ML-DSA-65&87.
 * Do not mix with ML-DSA-44 (GAMMA2=(q-1)/88).
 */

#include <cstdint>

namespace f204_rounding {

constexpr int32_t kQ = 8380417;
constexpr int32_t kD = 13;
/** α/2 in FIPS HighBits/LowBits; α = 2·γ₂. */
constexpr int32_t kGamma2 = (kQ - 1) / 32; // 261888
constexpr int32_t kAlpha = 2 * kGamma2;    // 523776

} // namespace f204_rounding
