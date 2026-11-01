/**
 * @file params.hpp
 * @brief ML-DSA-44 设备 KeyGen 公共参数 + GM workspace（含 Gather aiv-ntt 表）。
 *
 * 主路径：`dsa_gm_keygen.hpp` + `aiv_ntt_engine`（Gather）。
 * 分片实验：行 / Â-poly / PREP-S；ρ‖ρ'‖key 在 seed 材料区；满 Â 矩阵在表尾。
 * `KEYGEN_MEM=ub` 入口兼容名，实现同 gm。
 */
#pragma once

#include <cstdint>

namespace mldsa44_device {

constexpr int kN = 256;
constexpr int kQ = 8380417;
constexpr int kD = 13;
constexpr int kK = 4;
constexpr int kL = 4;
constexpr int kEta = 2;
constexpr int kSeedBytes = 32;
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kPolyEtaPackedBytes = 96;
constexpr int kPolyT1PackedBytes = 320;
constexpr int kPolyT0PackedBytes = 416;
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 1312
constexpr int kSecretKeyBytes = 2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes +
                                kK * kPolyEtaPackedBytes + kK * kPolyT0PackedBytes; // 2560

constexpr int32_t kQinv = 58728449;
constexpr int32_t kInvNttF = 41978; // Host/legacy；Gather-INTT 已融进末层 LUT

// —— GM workspace（gm 版 + aiv-ntt 表）——
constexpr int kWsS1 = 0;
constexpr int kWsS2 = kWsS1 + kL * kN;
constexpr int kWsT = kWsS2 + kK * kN;
constexpr int kWsT0 = kWsT + kK * kN;
constexpr int kWsS1Hat = kWsT0 + kK * kN;
constexpr int kWsA = kWsS1Hat + kL * kN;
constexpr int kWsAcc = kWsA + kN;
constexpr int kWsScratch = kWsAcc + kN;
constexpr int kWsScratchWords = 2 * kN;
constexpr int kAivRootWords = 3072;
constexpr int kAivMapWords = 2048;
constexpr int kAivInttScaleWords = 384;
constexpr int kWsAivRoots = kWsScratch + kWsScratchWords;
constexpr int kWsAivMap = kWsAivRoots + kAivRootWords;
constexpr int kWsAivInttRoots = kWsAivMap + kAivMapWords;
constexpr int kWsAivInttScale = kWsAivInttRoots + kAivRootWords;
constexpr int kWsAivInttMap = kWsAivInttScale + kAivInttScaleWords;
/** NTT 表区终点（不含 Â 矩阵）。 */
constexpr int kWsTablesEnd = kWsAivInttMap + kAivMapWords;
/** 满 Â 矩阵：K×L 个 poly，供 poly 分片写后由行 matvec 读。 */
constexpr int kWsAMat = kWsTablesEnd;
constexpr int kWsAMatWords = kK * kL * kN; // 4096
constexpr int kWsInt32Words = kWsAMat + kWsAMatWords;
/** poly spill + Gather 表 + Â → 固定 128KiB。 */
constexpr int kWorkspaceBytes = 128 * 1024;

/** ρ(32)‖ρ'(64)‖key(32) 字节区（120KiB 起，避开 int32 区）。 */
constexpr int kWsSeedMatByteOff = 120 * 1024;
constexpr int kWsRhoByteOff = kWsSeedMatByteOff;
constexpr int kWsRhoprimeByteOff = kWsRhoByteOff + kSeedBytes;
constexpr int kWsKeyByteOff = kWsRhoprimeByteOff + kCrhBytes;
constexpr int kWsSeedMatBytes = kSeedBytes + kCrhBytes + kSeedBytes; // 128

/**
 * Host/kernel phase：
 * 0=Full · 1=PREP(整段或仅 seed) · 2=行 SHARD(边扩边乘)
 * 3=REDUCE · 4=Â poly SHARD · 5=行 matvec(读 GM Â) · 6=PREP ExpandS+NTT 分片
 */
constexpr uint32_t kPhaseFull = 0U;
constexpr uint32_t kPhasePrep = 1U;
constexpr uint32_t kPhaseShard = 2U;
constexpr uint32_t kPhaseReduce = 3U;
constexpr uint32_t kPhaseAPolyShard = 4U;
constexpr uint32_t kPhaseRowMatvec = 5U;
constexpr uint32_t kPhasePrepSShard = 6U;

static_assert(kWsSeedMatByteOff + kWsSeedMatBytes <= kWorkspaceBytes, "seed mat OOB");
static_assert(kWsInt32Words * 4 <= kWsSeedMatByteOff, "int32 ws overlaps seed mat");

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

} // namespace mldsa44_device
