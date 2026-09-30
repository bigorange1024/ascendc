#pragma once
/**
 * ML-DSA-65 ExpandS 参数：η=4 · (k,ℓ)=(6,5)。与 η=2 库分立。
 */
#include <cstdint>
namespace f204_sample_keygen_65 {
constexpr int32_t kN = 256;
constexpr int32_t kQ = 8380417;
constexpr int32_t kEta = 4;
constexpr int32_t kK = 6;
constexpr int32_t kL = 5;
constexpr int32_t kCrhBytes = 64;
constexpr int32_t kShake256Rate = 136;
/** ceil((227)/136)=2 · pqcrystals Dilithium3 */
constexpr int32_t kPolyUniformEtaNBlocks = 2;
} // namespace f204_sample_keygen_65
