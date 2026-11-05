/**
 * @file params.hpp
 * @brief ML-DSA-65 Verify_internal · cube-ntt 设备参数（禁 aiv-ntt）。
 *
 * 对齐 FIPS 204 Alg.8 / pqcrystals Dilithium3（MODE=3）与 aiv verify-device-65：
 * (k,ℓ)=(6,5) · τ=49 · β=196 · γ₁=2¹⁹ · γ₂=(q−1)/32 · ĉ=48 · pk=1952 · σ=3309。
 * Cube 批固定 pad16；业务 poly ≤6 < 16 → 单墙即可（无需 Sign-65 的 16+1 拆墙）。
 * 禁硬套 44 γ₂=/88 UseHint。
 */
#pragma once

#include <cstdint>

namespace mldsa65_cube_verify {

constexpr int kN = 256;
constexpr int kQ = 8380417;
constexpr int kD = 13;
constexpr int kK = 6;
constexpr int kL = 5;
constexpr int kEta = 4; // Verify 不消费 sk；仅与参数卡一致
constexpr int kTau = 49;
constexpr int kBeta = 196;
constexpr int32_t kGamma1 = 1 << 19;
constexpr int32_t kGamma2 = (kQ - 1) / 32; // 261888
constexpr int kOmega = 55;
constexpr int32_t kAlpha = 2 * kGamma2; // 523776
/** HighBits 上界：γ₂=/32 时 a1 ∈ {0..15}。 */
constexpr int32_t kHighBitsMax = 15;

constexpr int kSeedBytes = 32;
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kCtildeBytes = 48;

constexpr int kPolyT1PackedBytes = 320;
constexpr int kPolyZPackedBytes = 640;  // γ1=2^19 · 5B×128
constexpr int kPolyW1PackedBytes = 128; // γ2=(q-1)/32 · 4bit×2
constexpr int kPolyHPackedBytes = kOmega + kK; // 61

/** pk = ρ ‖ t1（K 个 polyt1） */
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 1952
constexpr int kSigBytes = kCtildeBytes + kL * kPolyZPackedBytes + kPolyHPackedBytes; // 3309

/** M' 上限（ACVP / 工程缓冲）；实际 mlen 由 host 传入。 */
constexpr int kMaxMsgBytes = 8192;

constexpr int32_t kQinv = 58728449;

/** Cube BAT 批宽（tiling.polyCount）；业务 poly 不足时 pad 零。 */
constexpr int kCubeBatch = 16;
/**
 * Cube userWs 槽数（Host 一次 memset；每墙取新槽）。
 * Verify 全量约 4 墙（z/c/t1 fwd + w inv）；2 槽环回即可。
 */
constexpr int kUserWsSlots = 2;

// —— GM int32 workspace（无 aiv-ntt 表）——
constexpr int kWsZ = 0;                // L*N：z 系数 → ẑ
constexpr int kWsT1 = kWsZ + kL * kN;  // K*N：t1<<D → t̂1
constexpr int kWsW = kWsT1 + kK * kN;  // K*N：Aẑ−ĉt̂1 → INTT → UseHint
constexpr int kWsH = kWsW + kK * kN;   // K*N：hint（0/1）
constexpr int kWsC = kWsH + kK * kN;   // N：c 系数 → ĉ
/**
 * 早拒 / 终态控制字：0=继续/accept 路径；1=reject（全核 SyncAll 后同退）。
 */
constexpr int kWsCtrl = kWsC + kN;
constexpr int kWsTmp0 = kWsCtrl + 1; // N
constexpr int kWsTmp1 = kWsTmp0 + kN; // N
constexpr int kWsTmp2 = kWsTmp1 + kN; // N
constexpr int kWsTmp3 = kWsTmp2 + kN; // N
/** ExpandA 矩阵 Â[k][ℓ]（Host 预填 A_expand.bin）。 */
constexpr int kWsA = kWsTmp3 + kN; // K*L*N
constexpr int kWsAWords = kK * kL * kN;
constexpr int kWsPolyEnd = kWsA + kWsAWords;

// 字节区：ρ / μ / c̃
constexpr int kWsRhoOff = kWsPolyEnd * 4;
constexpr int kWsMuOff = kWsRhoOff + kSeedBytes;
constexpr int kWsCtildeOff = kWsMuOff + kCrhBytes;
constexpr int kWorkspaceBytes = kWsCtildeOff + kCtildeBytes + 4096;

/** ok 逻辑值：uint32 LE；0=accept，1=reject。 */
constexpr int kOkBytes = 4;
/**
 * 设备 ok 槽步长（DataCopy 对齐 32B）；Host 落盘压成 kOkBytes/实例。
 * MULTI_INST 下禁标量 `__gm__ uint8` 写（NPU/SIM 会丢）。
 */
constexpr int kOkBytesAligned = 32;

} // namespace mldsa65_cube_verify
