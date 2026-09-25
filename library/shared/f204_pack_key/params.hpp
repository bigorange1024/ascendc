#pragma once

/**
 * @file params.hpp
 * @brief ML-DSA-87 pk/sk 打包尺寸（FIPS 204 / Dilithium5）。
 * 路线：T-MLDSA-87-KEYGEN · route=aiv-ntt。
 */

#include <cstddef>
#include <cstdint>

namespace f204_pack_key {

constexpr int kN = 256;
constexpr int kK = 8;
constexpr int kL = 7;
constexpr int kEta = 2;
constexpr int kD = 13;
constexpr int kSeedBytes = 32;
constexpr int kTrBytes = 64;
constexpr int kPolyEtaPackedBytes = 96;   // η=2
constexpr int kPolyT1PackedBytes = 320;   // 10-bit
constexpr int kPolyT0PackedBytes = 416;   // D=13
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 2592
constexpr int kSecretKeyBytes =
    2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes + kK * kPolyEtaPackedBytes +
    kK * kPolyT0PackedBytes; // 4896

} // namespace f204_pack_key
