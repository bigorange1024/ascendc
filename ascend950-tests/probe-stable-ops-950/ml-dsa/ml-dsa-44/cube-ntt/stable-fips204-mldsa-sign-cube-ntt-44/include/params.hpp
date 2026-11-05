/**
 * @file params.hpp
 * @brief ML-DSA-44 Sign_internal · cube-ntt 设备参数（禁 aiv-ntt）。
 *
 * 对齐 FIPS 204 / pqcrystals Dilithium2（MODE=2）与 aiv sign-device-44：
 * γ₁=2¹⁷（POLYZ=576）、γ₂=(q−1)/88、ĉ=32 · τ=39 · σ=2420。
 * Cube 批固定 pad16（与 KeyGen cube-44 同 tiling）。
 */
#pragma once

#include <cstdint>

namespace mldsa44_cube_sign {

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
/** MULTI_INST：σ 经 DataCopy 落盘须 32B 对齐（标量 __gm__ uint8 会丢颗粒）。 */
constexpr int kSigBytesAligned = (kSigBytes + 31) & ~31; // 2432

/** M' 上限（ACVP / 工程缓冲）；实际 mlen 由 host 传入。 */
constexpr int kMaxMsgBytes = 8192;

constexpr int32_t kQinv = 58728449;

/** Cube BAT 批宽（tiling.polyCount）；业务 poly 不足时 pad 零。 */
constexpr int kCubeBatch = 16;
/** UnpackSk 后一次 CubeNTT：s1‖s2‖t0 = L+K+K = 12。 */
constexpr int kSkPolyBatch = kL + kK + kK; // 12
/**
 * Cube userWs 槽数（Host 一次 memset；每墙取新槽，避免设备上清 10MiB）。
 * 先用 2（同 KeyGen fwd/inv）；SIM 上 24×10MiB 曾伴随首墙挂死。
 * kappa≤3 需 19 墙时再抬（或环回 + sync-only 清）。
 */
constexpr int kUserWsSlots = 2;

// —— GM int32 workspace（无 aiv-ntt 表）——
constexpr int kWsS1 = 0;                   // L*N：系数 → ŝ1
constexpr int kWsS2 = kWsS1 + kL * kN;     // K*N：系数 → ŝ2
constexpr int kWsT0 = kWsS2 + kK * kN;     // K*N：系数 → t̂0
constexpr int kWsY = kWsT0 + kK * kN;      // L*N：mask y
constexpr int kWsZ = kWsY + kL * kN;       // L*N：ẑ / z
constexpr int kWsW1 = kWsZ + kL * kN;      // K*N：w1 高位
constexpr int kWsW0 = kWsW1 + kK * kN;     // K*N：w0 低位
constexpr int kWsH = kWsW0 + kK * kN;      // K*N：hint
constexpr int kWsAcc = kWsH + kK * kN;     // K*N：A·ẑ 累加 / INTT 入
constexpr int kWsC = kWsAcc + kK * kN;     // N：c 系数 → ĉ
constexpr int kWsBuf = kWsC + kN;          // max(L,K)*N：ĉ⊙ŝ* 点乘缓冲
constexpr int kWsBufWords = kL * kN;
/** 拒采控制字：0=本步通过/继续后续相位；1=拒签（全核 continue）。 */
constexpr int kWsCtrl = kWsBuf + kWsBufWords;
/** ExpandMask 的 κ（nonce 计数，int32 存 uint16）。 */
constexpr int kWsNonce = kWsCtrl + 1;
/**
 * 热路径 poly 暂存（SIM bisheng 栈限 32KiB；禁在 sig_fused_1 内联叠多份 int32[256]）。
 * leadAiv 标量阶段复用：ExpandA / matvec / unpack 等。
 */
constexpr int kWsTmp0 = kWsNonce + 1; // N
constexpr int kWsTmp1 = kWsTmp0 + kN; // N
constexpr int kWsTmp2 = kWsTmp1 + kN; // N
constexpr int kWsTmp3 = kWsTmp2 + kN; // N
/** ExpandA 矩阵 Â[k][ℓ]（ρ 固定；拒采环外扩一次，禁每轮重 SHAKE）。 */
constexpr int kWsA = kWsTmp3 + kN; // K*L*N
constexpr int kWsAWords = kK * kL * kN;
constexpr int kWsPolyEnd = kWsA + kWsAWords;

// 字节区：ρ / key / tr / μ / ρ'
constexpr int kWsRhoOff = kWsPolyEnd * 4;
constexpr int kWsKeyOff = kWsRhoOff + kSeedBytes;
constexpr int kWsTrOff = kWsKeyOff + kSeedBytes;
constexpr int kWsMuOff = kWsTrOff + kTrBytes;
constexpr int kWsRhoPrimeOff = kWsMuOff + kCrhBytes;
constexpr int kWorkspaceBytes = kWsRhoPrimeOff + kCrhBytes + 4096;

} // namespace mldsa44_cube_sign
