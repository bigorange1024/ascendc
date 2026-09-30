#pragma once
#include <cstdint>
namespace f204_expand_mask_65 {
constexpr int kN = 256;
constexpr int kL = 5;
constexpr int kCrhBytes = 64;
constexpr int32_t kGamma1 = 1 << 19;
constexpr int kPolyzPackedBytes = 640;
constexpr int kShake256Rate = 136;
constexpr int kPolyUniformGamma1NBlocks =
    (kPolyzPackedBytes + kShake256Rate - 1) / kShake256Rate; // 5
}
