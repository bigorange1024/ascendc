#pragma once
#include <cstdint>
namespace f204_expand_a_65 {
constexpr int kN = 256;
constexpr int kK = 6;
constexpr int kL = 5;
constexpr int32_t kQ = 8380417;
constexpr int kSeedBytes = 32;
constexpr int kShake128Rate = 168;
constexpr int kPolyUniformNBlocks = (768 + kShake128Rate - 1) / kShake128Rate; // 5
}
