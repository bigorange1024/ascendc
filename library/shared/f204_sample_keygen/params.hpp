#pragma once

/**
 * @file params.hpp
 * @brief ML-DSA-87 KeyGen ExpandS 参数（FIPS 204 / Dilithium5）。
 *
 * 路线标注：T-MLDSA-87-KEYGEN · route=aiv-ntt。
 * 本库仅 Host 采样；与 NTT 设备核解耦，但探针目录名带 aiv-ntt 以锁实验路线。
 */

#include <cstdint>

namespace f204_sample_keygen {

constexpr int32_t kN = 256;
constexpr int32_t kQ = 8380417;
/** ML-DSA-87：η=2（秘密多项式系数 ∈ [-η,η]）。 */
constexpr int32_t kEta = 2;
constexpr int32_t kK = 8;
constexpr int32_t kL = 7;
/** ExpandS 种子长度：CRHBYTES（ρ'）。 */
constexpr int32_t kCrhBytes = 64;
/** SHAKE256 rate（字节）。 */
constexpr int32_t kShake256Rate = 136;
/**
 * 首轮 squeeze 块数：ceil(136 / rate)=1（与 pqcrystals η=2 一致）。
 * 不足再按单块继续。
 */
constexpr int32_t kPolyUniformEtaNBlocks = 1;

} // namespace f204_sample_keygen
