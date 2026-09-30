#pragma once

/**
 * @file params.hpp
 * @brief ML-DSA-44 KeyGen ExpandS 参数（FIPS 204 · Dilithium2）。
 *
 * 路线：T-MLDSA-44-KEYGEN · route=aiv-ntt。
 * 与 f204_sample_keygen（87·k=8,ℓ=7）分立；禁止改 87 常量冒充 44。
 */

#include <cstdint>

namespace f204_sample_keygen_44 {

constexpr int32_t kN = 256;
constexpr int32_t kQ = 8380417;
/** ML-DSA-44：η=2（与 87 同；≠ 65 的 η=4）。 */
constexpr int32_t kEta = 2;
constexpr int32_t kK = 4;
constexpr int32_t kL = 4;
constexpr int32_t kCrhBytes = 64;
constexpr int32_t kShake256Rate = 136;
constexpr int32_t kPolyUniformEtaNBlocks = 1;

} // namespace f204_sample_keygen_44
