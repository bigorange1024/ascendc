/**
 * @file params.hpp
 * @brief ML-DSA-65 Sign_internal 设备 GM 路径参数与 workspace 布局。
 *
 * 对齐 FIPS 204 / pqcrystals mldsa-87_ref；与 Host
 * `probe-f204-aiv-ntt-sign-host/vendor_signature_internal.c` 同参。
 */
#pragma once

#include <cstdint>

namespace mldsa65_sign_device {

constexpr int kN = 256;
constexpr int kQ = 8380417;
constexpr int kD = 13;
constexpr int kK = 6;
constexpr int kL = 5;
constexpr int kEta = 4;
constexpr int kTau = 49;
constexpr int kBeta = 196;
constexpr int32_t kGamma1 = 1 << 19;
constexpr int32_t kGamma2 = (kQ - 1) / 32; // 261888
constexpr int kOmega = 55;
constexpr int32_t kAlpha = 2 * kGamma2; // 523776

constexpr int kSeedBytes = 32;
constexpr int kRndBytes = 32;
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kCtildeBytes = 48;

constexpr int kPolyEtaPackedBytes = 128;
constexpr int kPolyT0PackedBytes = 416;
constexpr int kPolyZPackedBytes = 640;  // γ1=2^19
constexpr int kPolyW1PackedBytes = 128; // γ2=(q-1)/32
constexpr int kPolyHPackedBytes = kOmega + kK; // 61

constexpr int kSecretKeyBytes = 2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes +
                                kK * kPolyEtaPackedBytes + kK * kPolyT0PackedBytes; // 4032
constexpr int kSigBytes = kCtildeBytes + kL * kPolyZPackedBytes + kPolyHPackedBytes; // 3309
/** GM 写出步长：DataCopy 须 32B 对齐；禁 MULTI_INST 下标量尾丢失踩下一槽。 */
constexpr int kSigBytesAligned = (kSigBytes + 31) & ~31; // 3328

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
// S65-B03：拒采环外缓存 Â（K×L×N）；省去每轮 ExpandA
constexpr int kWsA = kWsScratch + kWsScratchWords;
constexpr int kWsAWords = kK * kL * kN;
// S4+：C-DSA-AIV-NTT fwd 表 + C-DSA-AIV-INTT 表常驻 GM（host 预填）
constexpr int kAivRootWords = 3072;
constexpr int kAivMapWords = 2048; // uint32 字数；按 int32 槽计量
constexpr int kAivInttScaleWords = 384;
constexpr int kWsAivRoots = kWsA + kWsAWords;
constexpr int kWsAivMap = kWsAivRoots + kAivRootWords;
constexpr int kWsAivInttRoots = kWsAivMap + kAivMapWords;
constexpr int kWsAivInttScale = kWsAivInttRoots + kAivRootWords;
constexpr int kWsAivInttMap = kWsAivInttScale + kAivInttScaleWords;
constexpr int kWsInt32Words = kWsAivInttMap + kAivMapWords;
/** poly ~62KB + Â~30KB + fwd/intt 表 → 固定 160KiB（仍有余量）。 */
constexpr int kWorkspaceBytes = 160 * 1024;

} // namespace mldsa65_sign_device
