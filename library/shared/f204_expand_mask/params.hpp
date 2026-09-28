#pragma once

/** ExpandMask / poly_uniform_gamma1 params — ML-DSA-87. */
#include <cstdint>

namespace f204_expand_mask {

constexpr int kN = 256;
constexpr int kL = 7;
constexpr int kCrhBytes = 64;
constexpr int32_t kGamma1 = 1 << 19;
constexpr int kPolyzPackedBytes = 640;
constexpr int kShake256Rate = 136;
/** ceil(POLYZ_PACKEDBYTES / SHAKE256_RATE) */
constexpr int kPolyUniformGamma1NBlocks =
    (kPolyzPackedBytes + kShake256Rate - 1) / kShake256Rate; // 5

} // namespace f204_expand_mask
