/**
 * @file params.hpp
 * @brief ML-DSA-87 Sign_internal · cube-ntt 设备参数（禁 aiv-ntt）。
 *
 * 对齐 FIPS 204 / pqcrystals Dilithium5（MODE=5）与 aiv sign-device：
 * γ₁=2¹⁹（POLYZ=640）、γ₂=(q−1)/32、ĉ=64 · τ=60 · σ=4627 · η=2。
 * Cube 批固定 pad16；sk 用 s1/s2/t0 三堵独立墙（7/8/8 ≤16）。
 */
#pragma once

#include <cstdint>

namespace mldsa87_cube_sign {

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
/** MULTI_INST：σ 经 DataCopy 落盘须 32B 对齐（标量 __gm__ uint8 会丢颗粒）。 */
constexpr int kSigBytesAligned = (kSigBytes + 31) & ~31; // 4640

constexpr int kMaxMsgBytes = 8192;
constexpr int32_t kQinv = 58728449;

constexpr int kCubeBatch = 16;
constexpr int kSkPolyBatch = kL + kK + kK; // 23（仅文档；实际分 s1/s2/t0 三墙）
constexpr int kUserWsSlots = 2;

constexpr int kWsS1 = 0;
constexpr int kWsS2 = kWsS1 + kL * kN;
constexpr int kWsT0 = kWsS2 + kK * kN;
constexpr int kWsY = kWsT0 + kK * kN;
constexpr int kWsZ = kWsY + kL * kN;
constexpr int kWsW1 = kWsZ + kL * kN;
constexpr int kWsW0 = kWsW1 + kK * kN;
constexpr int kWsH = kWsW0 + kK * kN;
constexpr int kWsAcc = kWsH + kK * kN;
constexpr int kWsC = kWsAcc + kK * kN;
constexpr int kWsBuf = kWsC + kN;
constexpr int kWsBufWords = kK * kN; // K≥L
constexpr int kWsCtrl = kWsBuf + kWsBufWords;
constexpr int kWsNonce = kWsCtrl + 1;
constexpr int kWsTmp0 = kWsNonce + 1;
constexpr int kWsTmp1 = kWsTmp0 + kN;
constexpr int kWsTmp2 = kWsTmp1 + kN;
constexpr int kWsTmp3 = kWsTmp2 + kN;
constexpr int kWsA = kWsTmp3 + kN;
constexpr int kWsAWords = kK * kL * kN;
constexpr int kWsPolyEnd = kWsA + kWsAWords;

constexpr int kWsRhoOff = kWsPolyEnd * 4;
constexpr int kWsKeyOff = kWsRhoOff + kSeedBytes;
constexpr int kWsTrOff = kWsKeyOff + kSeedBytes;
constexpr int kWsMuOff = kWsTrOff + kTrBytes;
constexpr int kWsRhoPrimeOff = kWsMuOff + kCrhBytes;
constexpr int kWorkspaceBytes = kWsRhoPrimeOff + kCrhBytes + 4096;

} // namespace mldsa87_cube_sign
