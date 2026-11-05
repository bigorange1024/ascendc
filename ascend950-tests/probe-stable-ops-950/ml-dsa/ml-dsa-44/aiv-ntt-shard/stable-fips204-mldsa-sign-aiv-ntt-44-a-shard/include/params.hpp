/**
 * @file params.hpp
 * @brief ML-DSA-44 Sign_internal 设备 GM 路径参数与 workspace 布局。
 *
 * 对齐 FIPS 204 / pqcrystals Dilithium2（MODE=2）；与 Host
 * `probe-f204-aiv-ntt-sign-host-44` 同参。
 * 硬差相对 87/65：γ₁=2¹⁷（POLYZ=576）、γ₂=(q−1)/88（POLYW1=192）、ĉ=32。
 */
#pragma once

#include <cstdint>

namespace mldsa44_sign_device {

constexpr int kN = 256;
constexpr int kQ = 8380417;
constexpr int kD = 13;
constexpr int kK = 4;
constexpr int kL = 4;
constexpr int kEta = 2;
constexpr int kTau = 39;
constexpr int kBeta = 78;
constexpr int32_t kGamma1 = 1 << 17;
constexpr int32_t kGamma2 = (kQ - 1) / 88; // 95232
constexpr int kOmega = 80;
constexpr int32_t kAlpha = 2 * kGamma2; // 190464

constexpr int kSeedBytes = 32;
constexpr int kRndBytes = 32;
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kCtildeBytes = 32;

constexpr int kPolyEtaPackedBytes = 96;
constexpr int kPolyT0PackedBytes = 416;
constexpr int kPolyZPackedBytes = 576;  // γ1=2^17 · 9B×64
constexpr int kPolyW1PackedBytes = 192; // γ2=(q-1)/88 · 3B×64
constexpr int kPolyHPackedBytes = kOmega + kK; // 84

constexpr int kSecretKeyBytes = 2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes +
                                kK * kPolyEtaPackedBytes + kK * kPolyT0PackedBytes; // 2560
constexpr int kSigBytes = kCtildeBytes + kL * kPolyZPackedBytes + kPolyHPackedBytes; // 2420
/** GM 写出步长：DataCopy 须 32B 对齐；禁 MULTI_INST 下标量尾丢失踩下一槽。 */
constexpr int kSigBytesAligned = (kSigBytes + 31) & ~31; // 2432

/** M' 上限（ACVP / 工程缓冲）；实际 mlen 由 host 传入。 */
constexpr int kMaxMsgBytes = 8192;

constexpr int32_t kQinv = 58728449;
constexpr int32_t kInvNttF = 41978;

// —— GM workspace：持久 NTT(s1/s2/t0) + 拒绝采样热向量 ——
// 背景：SIM 禁 `__gm__` 原地 RMW；热 poly 在本地 int32[256]，持久态显式拷进出 GM。
constexpr int kWsS1 = 0;                         // L*N，NTT(s1)
constexpr int kWsS2 = kWsS1 + kL * kN;           // K*N，NTT(s2)
constexpr int kWsT0 = kWsS2 + kK * kN;           // K*N，NTT(t0)
constexpr int kWsY = kWsT0 + kK * kN;            // L*N，mask y
constexpr int kWsZ = kWsY + kL * kN;             // L*N，z / ẑ
constexpr int kWsW1 = kWsZ + kL * kN;            // K*N，w1（高位 / 矩阵积）
constexpr int kWsW0 = kWsW1 + kK * kN;           // K*N，w0（低位）
constexpr int kWsH = kWsW0 + kK * kN;            // K*N，hint / 中间
constexpr int kWsScratch = kWsH + kK * kN;       // 2*N：aiv-ntt poly 暂存（+余量）
constexpr int kWsScratchWords = 2 * kN;
// S4+：C-DSA-AIV-NTT fwd 表 + C-DSA-AIV-INTT 表常驻 GM（host 预填）
constexpr int kAivRootWords = 3072;
constexpr int kAivMapWords = 2048; // uint32 字数；按 int32 槽计量
constexpr int kAivInttScaleWords = 384;
constexpr int kWsAivRoots = kWsScratch + kWsScratchWords;
constexpr int kWsAivMap = kWsAivRoots + kAivRootWords;
constexpr int kWsAivInttRoots = kWsAivMap + kAivMapWords;
constexpr int kWsAivInttScale = kWsAivInttRoots + kAivRootWords;
constexpr int kWsAivInttMap = kWsAivInttScale + kAivInttScaleWords;
/** NTT 表区终点（不含 Â 矩阵）。 */
constexpr int kWsTablesEnd = kWsAivInttMap + kAivMapWords;
/** 满 Â 矩阵：K×L poly，供 Â-shard 写后由 SignBody 读（拒签环内不再 ExpandA）。 */
constexpr int kWsAMat = kWsTablesEnd;
constexpr int kWsAMatWords = kK * kL * kN; // 4096
/** PROFILE 计数槽：紧接 Â。 */
constexpr int kWsProf = kWsAMat + kWsAMatWords;
constexpr int kProfRounds = 0;     // nonce 终值 = 尝试轮数
constexpr int kProfRejZ = 1;       // ‖z‖∞ 拒绝
constexpr int kProfRejW0 = 2;      // ‖r0‖∞ 拒绝
constexpr int kProfRejCt0 = 3;     // ‖c·t0‖∞ 拒绝
constexpr int kProfRejHint = 4;    // ω 超限拒绝
constexpr int kProfWords = 8;
constexpr int kWsInt32Words = kWsProf + kProfWords;
/** (4,4) poly spill + Gather 表 + Â → 固定 128KiB。 */
constexpr int kWorkspaceBytes = 128 * 1024;

/** ρ‖key‖tr 字节区（120KiB 起，避开 int32 区；供 Prep→APoly→Body 跨 launch）。 */
constexpr int kWsSeedMatByteOff = 120 * 1024;
constexpr int kWsRhoByteOff = kWsSeedMatByteOff;
constexpr int kWsKeyByteOff = kWsRhoByteOff + kSeedBytes;
constexpr int kWsTrByteOff = kWsKeyByteOff + kSeedBytes;
constexpr int kWsSeedMatBytes = kSeedBytes + kSeedBytes + kTrBytes; // 128

/**
 * Host/kernel phase（DSA_SIGN_A_SHARD）：
 * 0=Full（基线 on-the-fly ExpandA）· 1=Prep(UnpackSk+ρ/key/tr) · 2=Â poly SHARD · 3=SignBody(读 Â)
 */
constexpr uint32_t kPhaseFull = 0U;
constexpr uint32_t kPhasePrep = 1U;
constexpr uint32_t kPhaseAPolyShard = 2U;
constexpr uint32_t kPhaseSignBody = 3U;

static_assert(kWsSeedMatByteOff + kWsSeedMatBytes <= kWorkspaceBytes, "seed mat OOB");
static_assert(kWsInt32Words * 4 <= kWsSeedMatByteOff, "int32 ws overlaps seed mat");

} // namespace mldsa44_sign_device
