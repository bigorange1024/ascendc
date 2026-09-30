#pragma once
/** ExpandA / poly_uniform — ML-DSA-44 (k,ℓ)=(4,4)。与 87/65 分立。 */
#include <cstdint>
namespace f204_expand_a_44 {
constexpr int kN = 256;
constexpr int kK = 4;
constexpr int kL = 4;
constexpr int32_t kQ = 8380417;
constexpr int kSeedBytes = 32;
constexpr int kShake128Rate = 168;
constexpr int kPolyUniformNBlocks = (768 + kShake128Rate - 1) / kShake128Rate; // 5
} // namespace f204_expand_a_44
