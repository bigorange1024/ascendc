/**
 * @file params.hpp
 * @brief ML-DSA-44 Verify_internal · cube-ntt 设备参数（禁 aiv-ntt）。
 *
 * 对齐 FIPS 204 Alg.8 / pqcrystals Dilithium2（MODE=2）与 aiv verify-device-44：
 * (k,ℓ)=(4,4) · τ=39 · β=78 · γ₁=2¹⁷ · γ₂=(q−1)/88 · ĉ=32 · pk=1312 · σ=2420。
 * Cube 批固定 pad16（与 KeyGen/Sign cube-44 同 tiling）。
 * 禁硬套 65/87 γ₂=/32 UseHint。
 */
#pragma once

#include <cstdint>

namespace mldsa44_cube_verify {

constexpr int kN = 256;
constexpr int kQ = 8380417;
constexpr int kD = 13;
constexpr int kK = 4;
constexpr int kL = 4;
constexpr int kEta = 2; // Verify 不消费 sk；仅与参数卡一致
constexpr int kTau = 39;
constexpr int kBeta = 78;
constexpr int32_t kGamma1 = 1 << 17;
constexpr int32_t kGamma2 = (kQ - 1) / 88; // 95232
constexpr int kOmega = 80;
constexpr int32_t kAlpha = 2 * kGamma2; // 190464
/** HighBits 上界：γ₂=/88 时 a1 ∈ {0..43}（禁套用 /32 的 15）。 */
constexpr int32_t kHighBitsMax = 43;

constexpr int kSeedBytes = 32;
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kCtildeBytes = 32;

constexpr int kPolyT1PackedBytes = 320;
constexpr int kPolyZPackedBytes = 576;  // γ1=2^17 · 9B×64
constexpr int kPolyW1PackedBytes = 192; // γ2=(q-1)/88 · 3B×64
constexpr int kPolyHPackedBytes = kOmega + kK; // 84

/** pk = ρ ‖ t1（K 个 polyt1） */
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 1312
constexpr int kSigBytes = kCtildeBytes + kL * kPolyZPackedBytes + kPolyHPackedBytes; // 2420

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
 * lead 写；BroadcastReadCtrl 广播。
 */
constexpr int kWsCtrl = kWsC + kN;
/**
 * 热路径 poly 暂存（SIM bisheng 栈限 32KiB；禁在 ver_fused_1 内联叠多份 int32[256]）。
 */
constexpr int kWsTmp0 = kWsCtrl + 1; // N
constexpr int kWsTmp1 = kWsTmp0 + kN; // N
constexpr int kWsTmp2 = kWsTmp1 + kN; // N
constexpr int kWsTmp3 = kWsTmp2 + kN; // N
/** ExpandA 矩阵 Â[k][ℓ]（Host 预填 A_expand.bin；设备禁每轮 SHAKE ExpandA）。 */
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

} // namespace mldsa44_cube_verify
