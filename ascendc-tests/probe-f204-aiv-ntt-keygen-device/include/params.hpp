/**
 * @file params.hpp
 * @brief ML-DSA-87 设备 KeyGen 参数 + UB 布局（FIPS 204 / Dilithium5）。
 *
 * 约束（用户）：计算完成前不对 GM 做中间同步；中间态驻 UB（DAV_2201 ≈192KB，本布局 ≈50KB）。
 * 依据：cannbot-skills npu-arch（UB=192KB）+ api-buffer（纯计算用 TBuf&lt;VECCALC&gt;）。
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
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 2592（32B 对齐）
constexpr int kSecretKeyBytes = 2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes +
                                kK * kPolyEtaPackedBytes + kK * kPolyT0PackedBytes; // 4896（32B 对齐）

constexpr int32_t kQinv = 58728449;
constexpr int32_t kInvNttF = 41978;

/** UB 字节布局（单 TBuf；GetWithOffset 用） */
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
constexpr uint32_t kUbExpandOff = Align32(kUbAccOff + static_cast<uint32_t>(kN * 4)); // ρ‖ρ'‖key
constexpr uint32_t kUbPkOff = Align32(kUbExpandOff + 128U);
constexpr uint32_t kUbSkOff = Align32(kUbPkOff + static_cast<uint32_t>(kPublicKeyBytes));
constexpr uint32_t kUbShakeOff = Align32(kUbSkOff + static_cast<uint32_t>(kSecretKeyBytes));
constexpr uint32_t kUbShakeBytes = 2048U;
constexpr uint32_t kUbTotalBytes = Align32(kUbShakeOff + kUbShakeBytes);

} // namespace mldsa87_device
