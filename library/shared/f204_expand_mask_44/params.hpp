#pragma once
/** ExpandMask / poly_uniform_gamma1 — ML-DSA-44（γ₁=2¹⁷ · ℓ=4）。与 87/65 分立。 */
#include <cstdint>

namespace f204_expand_mask_44 {

constexpr int kN = 256;
constexpr int kL = 4;
constexpr int kCrhBytes = 64;
constexpr int32_t kGamma1 = 1 << 17;
constexpr int kPolyzPackedBytes = 576;
constexpr int kShake256Rate = 136;
/** ceil(POLYZ_PACKEDBYTES / SHAKE256_RATE) */
constexpr int kPolyUniformGamma1NBlocks =
    (kPolyzPackedBytes + kShake256Rate - 1) / kShake256Rate; // 5

} // namespace f204_expand_mask_44
