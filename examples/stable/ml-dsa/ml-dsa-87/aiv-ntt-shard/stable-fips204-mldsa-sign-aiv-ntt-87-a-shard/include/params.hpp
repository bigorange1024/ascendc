/**
 * @file params.hpp
 * @brief ML-DSA-87 Sign_internal 设备 GM 路径参数与 workspace 布局。
 *
 * 对齐 FIPS 204 / pqcrystals mldsa-87_ref；与 Host
 * `probe-f204-aiv-ntt-sign-host/vendor_signature_internal.c` 同参。
 */
#pragma once

#include <cstdint>

namespace mldsa87_sign_device {

constexpr int kN = 256;
constexpr int kQ = 8380417;
constexpr int kD = 13;
constexpr int kK = 8;
constexpr int kL = 7;
constexpr int kEta = 2;
constexpr int kTau = 60;
constexpr int kBeta = 120;
constexpr int32_t kGamma1 = 1 << 19;
constexpr int32_t kGamma2 = (kQ - 1) / 32; // 261888
constexpr int kOmega = 75;
constexpr int32_t kAlpha = 2 * kGamma2; // 523776

constexpr int kSeedBytes = 32;
constexpr int kRndBytes = 32;
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kCtildeBytes = 64;

constexpr int kPolyEtaPackedBytes = 96;
constexpr int kPolyT0PackedBytes = 416;
constexpr int kPolyZPackedBytes = 640;  // γ1=2^19
constexpr int kPolyW1PackedBytes = 128; // γ2=(q-1)/32
constexpr int kPolyHPackedBytes = kOmega + kK; // 83

constexpr int kSecretKeyBytes = 2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes +
                                kK * kPolyEtaPackedBytes + kK * kPolyT0PackedBytes; // 4896
constexpr int kSigBytes = kCtildeBytes + kL * kPolyZPackedBytes + kPolyHPackedBytes; // 4627
/** GM 写出步长：DataCopy 须 32B 对齐；禁 MULTI_INST 下标量尾丢失踩下一槽。 */
constexpr int kSigBytesAligned = (kSigBytes + 31) & ~31; // 4640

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
constexpr int kWsAMatWords = kK * kL * kN; // 14336（56KiB）
/** PROFILE 计数槽：紧接 Â（布局预留；本树 SignInternal 暂未写计数）。 */
constexpr int kWsProf = kWsAMat + kWsAMatWords;
constexpr int kProfRounds = 0;     // nonce 终值 = 尝试轮数
constexpr int kProfRejZ = 1;       // ‖z‖∞ 拒绝
constexpr int kProfRejW0 = 2;      // ‖r0‖∞ 拒绝
constexpr int kProfRejCt0 = 3;     // ‖c·t0‖∞ 拒绝
constexpr int kProfRejHint = 4;    // ω 超限拒绝
constexpr int kProfWords = 8;
constexpr int kWsInt32Words = kWsProf + kProfWords;
/**
 * (8,7) Â≈56KiB 使 int32 区≈160.5KiB，基线 160KiB 不够。
 * 背景：对齐 KeyGen-87-row-shard；抬到 256KiB，seed mat 紧挨 int32 之后。
 */
constexpr int kWorkspaceBytes = 256 * 1024;

/** ρ‖key‖tr：紧挨 int32 区之后（32B 对齐）。 */
constexpr int kWsSeedMatByteOff = ((kWsInt32Words * 4) + 31) & ~31;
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

} // namespace mldsa87_sign_device
