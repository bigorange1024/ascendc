#pragma once

/**
 * @file params.hpp
 * @brief ML-DSA-44 pk/sk 打包尺寸（FIPS 204）。
 * 路线：T-MLDSA-44-KEYGEN · route=aiv-ntt。
 * 与 f204_pack_key（87）分立；禁止改 87 常量冒充 44。
 */

#include <cstddef>
#include <cstdint>

namespace f204_pack_key_44 {

constexpr int kN = 256;
constexpr int kK = 4;
constexpr int kL = 4;
constexpr int kEta = 2;
constexpr int kD = 13;
constexpr int kSeedBytes = 32;
constexpr int kTrBytes = 64;
constexpr int kPolyEtaPackedBytes = 96;   // η=2
constexpr int kPolyT1PackedBytes = 320;   // 10-bit
constexpr int kPolyT0PackedBytes = 416;   // D=13
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 1312
constexpr int kSecretKeyBytes =
    2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes + kK * kPolyEtaPackedBytes +
    kK * kPolyT0PackedBytes; // 2560

} // namespace f204_pack_key_44
