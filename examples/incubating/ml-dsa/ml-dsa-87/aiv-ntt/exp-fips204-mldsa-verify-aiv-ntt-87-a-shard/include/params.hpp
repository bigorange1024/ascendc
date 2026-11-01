/**
 * @file params.hpp
 * @brief ML-DSA-87 Verify_internal 设备 GM 路径参数与 workspace 布局。
 *
 * 对齐 FIPS 204 Alg.8 / pqcrystals mldsa-87_ref；与 Host
 * `probe-f204-aiv-ntt-verify-host/vendor_verify_internal.c` 同参。
 *
 * 相对 Sign：无 s1/s2/t0/y/w0 持久态；仅需 z / t1 / w / h + scratch。
 */
#pragma once

#include <cstdint>

namespace mldsa87_verify_device {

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
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kCtildeBytes = 64;

constexpr int kPolyT1PackedBytes = 320;
constexpr int kPolyZPackedBytes = 640;  // γ1=2^19
constexpr int kPolyW1PackedBytes = 128; // γ2=(q-1)/32
constexpr int kPolyHPackedBytes = kOmega + kK; // 83

/** pk = ρ ‖ t1（K 个 polyt1） */
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 2592
constexpr int kSigBytes = kCtildeBytes + kL * kPolyZPackedBytes + kPolyHPackedBytes; // 4627

/** M' 上限（ACVP / 工程缓冲）；实际 mlen 由 host 传入。 */
constexpr int kMaxMsgBytes = 8192;

constexpr int32_t kQinv = 58728449;
constexpr int32_t kInvNttF = 41978;

// —— GM workspace：z / t1 / w / h + scratch（SIM 禁 `__gm__` 原地 RMW）——
constexpr int kWsZ = 0;                         // L*N，z / ẑ
constexpr int kWsT1 = kWsZ + kL * kN;            // K*N，t1 / t̂1
constexpr int kWsW = kWsT1 + kK * kN;            // K*N，w ← Aẑ−ĉt̂1 → use_hint
constexpr int kWsH = kWsW + kK * kN;             // K*N，hint（0/1）
constexpr int kWsScratch = kWsH + kK * kN;       // 2*N：aiv-ntt poly 暂存（预留）
constexpr int kWsScratchWords = 2 * kN;
// 预留 aiv 表槽（VERIFY_NTT=aiv 时 host 预填；scalar 默认不写）
constexpr int kAivRootWords = 3072;
constexpr int kAivMapWords = 2048;
constexpr int kAivInttScaleWords = 384;
constexpr int kWsAivRoots = kWsScratch + kWsScratchWords;
constexpr int kWsAivMap = kWsAivRoots + kAivRootWords;
constexpr int kWsAivInttRoots = kWsAivMap + kAivMapWords;
constexpr int kWsAivInttScale = kWsAivInttRoots + kAivRootWords;
constexpr int kWsAivInttMap = kWsAivInttScale + kAivInttScaleWords;
/** ExpandA 预计算槽（E7 / Â-shard）；on-the-fly 基线路径可不写。K×L×N int32 ≈ 56KiB（87）。 */
constexpr int kWsAhat = kWsAivInttMap + kAivMapWords;
constexpr int kWsAhatWords = kK * kL * kN;
constexpr int kWsInt32Words = kWsAhat + kWsAhatWords;
/**
 * poly+aiv+Â ≈ 130.5KiB；ρ seed-mat 须紧随 int32 区（禁固定 120KiB，会与 Â 重叠）。
 * 背景：同 Sign-87-a-shard 动态 seed 偏移；结论：160KiB 仍够用，不必抬到 256KiB。
 */
constexpr int kWorkspaceBytes = 160 * 1024;

/** ρ 字节区（int32 尾对齐后；供 Prep→APoly→Body 跨 launch）。 */
constexpr int kWsSeedMatByteOff = ((kWsInt32Words * 4) + 31) & ~31;
constexpr int kWsRhoByteOff = kWsSeedMatByteOff;
constexpr int kWsSeedMatBytes = kSeedBytes; // 仅 ρ（Verify 无 key/tr 跨段需求）

/**
 * Host/kernel phase（DSA_VERIFY_A_SHARD）：
 * 0=Full（基线 on-the-fly / VERIFY_EXP ExpandA）· 1=Prep(UnpackPk+ρ) · 2=Â poly SHARD · 3=VerifyBody(读 Â)
 */
constexpr uint32_t kPhaseFull = 0U;
constexpr uint32_t kPhasePrep = 1U;
constexpr uint32_t kPhaseAPolyShard = 2U;
constexpr uint32_t kPhaseVerifyBody = 3U;

static_assert(kWsSeedMatByteOff + kWsSeedMatBytes <= kWorkspaceBytes, "seed mat OOB");
static_assert(kWsInt32Words * 4 <= kWsSeedMatByteOff, "int32 ws overlaps seed mat");

/** ok.bin：uint32 LE；0=accept，1=reject（对齐任务 I/O 约定）。 */
/** 设备侧 ok 槽步长（32B DataCopy 对齐）；Host 压成 4B/实例写 ok.bin。 */
constexpr uint32_t kOkStrideBytes = 32u;
constexpr int kOkBytes = 4;

} // namespace mldsa87_verify_device
