/**
 * @file params.hpp
 * @brief ML-DSA-87 设备 KeyGen 参数（FIPS 204 / Dilithium5）。
 * 路线：T-MLDSA-87-KEYGEN · route=aiv-ntt · 1-launch AIV_ONLY 标量 bring-up。
 */
#pragma once

#include <cstdint>

namespace mldsa87_device {

constexpr int kN = 256;
constexpr int kQ = 8380417;
constexpr int kD = 13;
constexpr int kK = 8;
constexpr int kL = 7;
constexpr int kEta = 2;
constexpr int kSeedBytes = 32;
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kPolyEtaPackedBytes = 96;
constexpr int kPolyT1PackedBytes = 320;
constexpr int kPolyT0PackedBytes = 416;
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 2592
constexpr int kSecretKeyBytes = 2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes +
                                kK * kPolyEtaPackedBytes + kK * kPolyT0PackedBytes; // 4896

/** Q^{-1} mod 2^{32}（montgomery） */
constexpr int32_t kQinv = 58728449;
/** mont^2 / 256，用于 invNTT 尾乘 */
constexpr int32_t kInvNttF = 41978;

/** GM workspace（int32）：s1|s2|t|t0|s1hat|a|acc */
constexpr int kWsS1 = 0;
constexpr int kWsS2 = kWsS1 + kL * kN;           // 7*256
constexpr int kWsT = kWsS2 + kK * kN;            // +8*256
constexpr int kWsT0 = kWsT + kK * kN;            // +8*256
constexpr int kWsS1Hat = kWsT0 + kK * kN;        // +8*256
constexpr int kWsA = kWsS1Hat + kL * kN;         // +7*256
constexpr int kWsAcc = kWsA + kN;                // +256
constexpr int kWsInt32Words = kWsAcc + kN;       // +256 → 40*256 = 10240
constexpr int kWorkspaceBytes = kWsInt32Words * 4;

} // namespace mldsa87_device
