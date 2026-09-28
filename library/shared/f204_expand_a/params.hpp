#pragma once

/** ExpandA / poly_uniform — ML-DSA-87. */
#include <cstdint>

namespace f204_expand_a {

constexpr int kN = 256;
constexpr int kK = 8;
constexpr int kL = 7;
constexpr int32_t kQ = 8380417;
constexpr int kSeedBytes = 32;
constexpr int kShake128Rate = 168;
/** ceil(768 / 168) = 5 */
constexpr int kPolyUniformNBlocks = (768 + kShake128Rate - 1) / kShake128Rate;

} // namespace f204_expand_a
