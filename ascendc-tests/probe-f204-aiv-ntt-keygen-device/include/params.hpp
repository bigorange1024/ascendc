/**
 * @file params.hpp
 * @brief ML-DSA-87 设备 KeyGen 公共参数 + UB / GM 两套布局。
 *
 * 两版算子并存，实机 A/B：
 *   - UB：`dsa_ub_keygen.hpp`（计算段零 GM）
 *   - GM：`dsa_gm_keygen.hpp`（中间态 spill 到 workspace GM）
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

constexpr int32_t kQinv = 58728449;
constexpr int32_t kInvNttF = 41978;

// —— GM workspace（gm 版）——
constexpr int kWsS1 = 0;
constexpr int kWsS2 = kWsS1 + kL * kN;
constexpr int kWsT = kWsS2 + kK * kN;
constexpr int kWsT0 = kWsT + kK * kN;
constexpr int kWsS1Hat = kWsT0 + kK * kN;
constexpr int kWsA = kWsS1Hat + kL * kN;
constexpr int kWsAcc = kWsA + kN;
constexpr int kWsInt32Words = kWsAcc + kN;
constexpr int kWorkspaceBytes = kWsInt32Words * 4;

// —— UB 布局（ub 版）——
constexpr uint32_t Align32(uint32_t x)
{
    return (x + 31U) & ~31U;
}

constexpr uint32_t kUbSeedOff = 0;
constexpr uint32_t kUbS1Off = Align32(kUbSeedOff + kSeedBytes);
constexpr uint32_t kUbS2Off = Align32(kUbS1Off + static_cast<uint32_t>(kL * kN * 4));
constexpr uint32_t kUbS1HatOff = Align32(kUbS2Off + static_cast<uint32_t>(kK * kN * 4));
constexpr uint32_t kUbT1Off = Align32(kUbS1HatOff + static_cast<uint32_t>(kL * kN * 4));
constexpr uint32_t kUbT0Off = Align32(kUbT1Off + static_cast<uint32_t>(kK * kN * 4));
constexpr uint32_t kUbAOff = Align32(kUbT0Off + static_cast<uint32_t>(kK * kN * 4));
constexpr uint32_t kUbAccOff = Align32(kUbAOff + static_cast<uint32_t>(kN * 4));
constexpr uint32_t kUbExpandOff = Align32(kUbAccOff + static_cast<uint32_t>(kN * 4));
constexpr uint32_t kUbPkOff = Align32(kUbExpandOff + 128U);
constexpr uint32_t kUbSkOff = Align32(kUbPkOff + static_cast<uint32_t>(kPublicKeyBytes));
constexpr uint32_t kUbShakeOff = Align32(kUbSkOff + static_cast<uint32_t>(kSecretKeyBytes));
constexpr uint32_t kUbShakeBytes = 2048U;
constexpr uint32_t kUbTotalBytes = Align32(kUbShakeOff + kUbShakeBytes);

} // namespace mldsa87_device
