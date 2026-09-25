#pragma once

/**
 * @file mod_q_params.hpp
 * @brief FIPS 204 / ML-DSA（Dilithium）Z_q 公共常数。
 *
 * q = 8380417 = 2^23 − 2^13 + 1；**≠** FIPS 203 / Kyber q=3329。
 * 禁止把 `f203_mod_q` 的 Barrett(μ=314,k=20) 当本域实现。
 *
 * 常数与公开 Dilithium / FIPS 204 参考实现（reduce32 / montgomery）对齐。
 */

#include <cstdint>

namespace f204_mod_q {

/** 模数 q（ML-DSA 全参数组公共）。 */
constexpr int32_t kDsaQ = 8380417;

/** q^{-1} mod 2^{32}，Montgomery 约简用（QINV）。 */
constexpr int32_t kQInv = 58728449;

/** reduce32 用：t = (a + (1<<22)) >> 23。 */
constexpr int32_t kReduce32Bias = 1 << 22;
constexpr int32_t kReduce32Shift = 23;

/**
 * 可选「宽 Barrett」：μ = ⌊2^{46}/q⌋ = 8396807。
 * 本轮 Probe 证据以 reduce32 / montgomery / freeze 为准；
 * 设备向量 Barrett 另开 MicroFill，勿与 Kyber μ=314 混用。
 */
constexpr int32_t kBarrettMu46 = 8396807;
constexpr int32_t kBarrettK46 = 46;

} // namespace f204_mod_q
