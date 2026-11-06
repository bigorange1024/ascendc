/**
 * @file dsa_gm_verify.hpp
 * @brief ML-DSA-87 Verify_internal 设备 GM workspace（基线 1-launch / Â-shard multi-launch）。
 *
 * 算法对齐 `probe-f204-aiv-ntt-verify-host/vendor_verify_internal.c`（pqcrystals；(k,ℓ)=(8,7)）。
 * 热路径多项式在本地 int32[256]；z/t1/w/h 经 CopyGmToLocal / CopyLocalToGm
 * 进出 GM（SIM 禁 `__gm__` 原地 RMW）。
 *
 * Â-shard（DSA_VERIFY_A_SHARD，F205 V2 Host multi-launch，禁设备 SyncAll）：
 * Prep(UnpackPk+ρ) → Â-poly SHARD(N) → Body（matvec 读 kWsAhat）。
 *
 * NTT 后端（编译期 `VERIFY_NTT_AIV`）：
 * - 0：标量 Cooley–Tukey / GS（`VERIFY_NTT=scalar` A/B）
 * - 1：嵌 Gather 正向 + Gather-INTT；V3b 再融 INTT 出口 Caddq+UseHint
 *   （`InttPreReduce32CaddqUseHint`；对齐 Sign Wire V2；γ₂=/32，禁套用 44 的 /88）
 *
 * 里程碑：prelen=0（ACVP internal · H(tr‖M')）；ok 写 0=accept / 1=reject。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "shake_inc.hpp"
#include "verify_exp_config.hpp"
#include "zetas.hpp"

#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
#include "aiv_ntt_fwd.hpp"
#endif

#include <cstdint>

namespace mldsa87_verify_device {

#if !(defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV)
/** scalar 后端占位，避免调用点分叉。 */
struct VerifyNttOps {};
#endif

__aicore__ inline int32_t MontgomeryReduce(int64_t a)
{
    int32_t t = static_cast<int32_t>(static_cast<int64_t>(static_cast<int32_t>(a)) * static_cast<int64_t>(kQinv));
    t = static_cast<int32_t>((a - static_cast<int64_t>(t) * kQ) >> 32);
    return t;
}

__aicore__ inline int32_t Reduce32(int32_t a)
{
    int32_t t = (a + (1 << 22)) >> 23;
    return a - t * kQ;
}

__aicore__ inline int32_t Caddq(int32_t a)
{
    a += (a >> 31) & kQ;
    return a;
}

__aicore__ inline void CopyGmToLocal(int32_t dst[kN], const __gm__ int32_t *src)
{
    for (int i = 0; i < kN; ++i) {
        dst[i] = src[i];
    }
}

__aicore__ inline void CopyLocalToGm(__gm__ int32_t *dst, const int32_t src[kN])
{
    for (int i = 0; i < kN; ++i) {
        dst[i] = src[i];
    }
}

/**
 * 跨 Host launch 可见的 poly 写：经 TPipe DataCopy（CopyWordsToGm）。
 * 背景：950PR 上 Prep→Â-shard→Body 多 launch 时，标量 `__gm__ int32/uint8` 写
 * 对后续 kernel 不可见 → Body 读到空 Â/t1/ρ → verify 假拒。
 * 同 launch 内标量 CopyLocalToGm 仍可用于热路径；跨 launch 落盘必须走本函数。
 */
__aicore__ inline void StorePolyToGm(VerifyNttOps &ops, __gm__ int32_t *dst, const int32_t src[kN])
{
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    if (ops.fwd != nullptr) {
        ops.fwd->CopyWordsToGm(reinterpret_cast<GM_ADDR>(dst), src, kN);
        return;
    }
#endif
    CopyLocalToGm(dst, src);
    (void)ops;
}

/** 写 ok 状态：设备槽 32B（DataCopy 对齐）；Host 落盘仍压成 4B LE/实例。
 *  0=accept，1=reject。MULTI_INST 下禁标量 `__gm__ uint8` 写（SIM 会丢）。 */
__aicore__ inline void WriteOk(GM_ADDR okGm, uint32_t code, VerifyNttOps &ops)
{
    int32_t words[8] = {};
    words[0] = static_cast<int32_t>(code);
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    if (ops.fwd != nullptr) {
        ops.fwd->CopyWordsToGm(okGm, words, 8);
        return;
    }
#endif
    (void)ops;
    __gm__ uint8_t *p = reinterpret_cast<__gm__ uint8_t *>(okGm);
    p[0] = static_cast<uint8_t>(code & 0xffU);
    p[1] = static_cast<uint8_t>((code >> 8) & 0xffU);
    p[2] = static_cast<uint8_t>((code >> 16) & 0xffU);
    p[3] = static_cast<uint8_t>((code >> 24) & 0xffU);
}

/** 标量正向 NTT（`VERIFY_NTT=scalar`）。 */
__aicore__ inline void NttInPlaceScalar(int32_t a[kN])
{
    unsigned int len, start, j, k;
    int32_t zeta, t;
    k = 0;
    for (len = 128; len > 0; len >>= 1) {
        for (start = 0; start < static_cast<unsigned>(kN); start = j + len) {
            zeta = kZetas[++k];
            for (j = start; j < start + len; ++j) {
                t = MontgomeryReduce(static_cast<int64_t>(zeta) * static_cast<int64_t>(a[j + len]));
                a[j + len] = a[j] - t;
                a[j] = a[j] + t;
            }
        }
    }
}

__aicore__ inline void NttInPlace(VerifyNttOps &ops, int32_t a[kN])
{
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    ops.fwd->NttPoly(a, ops.scratch);
#else
    (void)ops;
    NttInPlaceScalar(a);
#endif
}

/** 标量 InvNTT + 末乘 f。 */
__aicore__ inline void InvNttToMontScalar(int32_t a[kN])
{
    unsigned int start, len, j, k;
    int32_t t, zeta;
    k = 256;
    for (len = 1; len < static_cast<unsigned>(kN); len <<= 1) {
        for (start = 0; start < static_cast<unsigned>(kN); start = j + len) {
            zeta = -kZetas[--k];
            for (j = start; j < start + len; ++j) {
                t = a[j];
                a[j] = t + a[j + len];
                a[j + len] = t - a[j + len];
                a[j + len] = MontgomeryReduce(static_cast<int64_t>(zeta) * static_cast<int64_t>(a[j + len]));
            }
        }
    }
    for (j = 0; j < static_cast<unsigned>(kN); ++j) {
        a[j] = MontgomeryReduce(static_cast<int64_t>(kInvNttF) * static_cast<int64_t>(a[j]));
    }
}

__aicore__ inline void InvNttToMont(VerifyNttOps &ops, int32_t a[kN])
{
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    ops.fwd->InttPoly(a, ops.scratch);
#else
    (void)ops;
    InvNttToMontScalar(a);
#endif
}

/** 矩阵累加后：Reduce32 ⊕ InvNTT。 */
__aicore__ inline void Reduce32ThenInvNtt(VerifyNttOps &ops, int32_t a[kN])
{
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    ops.fwd->InttPolyPreReduce32(a, ops.scratch);
#else
    for (int c = 0; c < kN; ++c) {
        a[c] = Reduce32(a[c]);
    }
    InvNttToMont(ops, a);
#endif
}

__aicore__ inline unsigned RejUniform(int32_t *a, unsigned len, const uint8_t *buf, unsigned buflen)
{
    unsigned ctr = 0, pos = 0;
    while (ctr < len && pos + 3 <= buflen) {
        uint32_t t = buf[pos] | (static_cast<uint32_t>(buf[pos + 1]) << 8) |
                     (static_cast<uint32_t>(buf[pos + 2]) << 16);
        pos += 3;
        t &= 0x7FFFFFu;
        if (t < static_cast<uint32_t>(kQ)) {
            a[ctr++] = static_cast<int32_t>(t);
        }
    }
    return ctr;
}

/** ExpandA 单列：SHAKE128(ρ‖nonce) → rej uniform。 */
__aicore__ inline void PolyUniform(int32_t a[kN], const uint8_t rho[32], uint16_t nonce)
{
    uint8_t ext[34];
    for (int i = 0; i < 32; ++i) {
        ext[i] = rho[i];
    }
    ext[32] = static_cast<uint8_t>(nonce & 0xffU);
    ext[33] = static_cast<uint8_t>(nonce >> 8);

    ShakeState st;
    Shake128InitAbsorb(st, ext, 34);

    uint8_t buf[kShake128Rate];
    unsigned ctr = 0;
    while (ctr < static_cast<unsigned>(kN)) {
        ShakeSqueeze(st, buf, kShake128Rate);
        ctr += RejUniform(a + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake128Rate);
    }
}

/** polyt1_unpack（10-bit 系数，对齐 f204_pack_key）。 */
__aicore__ inline void PolyT1Unpack(int32_t r[kN], const __gm__ uint8_t *a)
{
    for (int i = 0; i < kN / 4; ++i) {
        r[4 * i + 0] = ((a[5 * i + 0] >> 0) | (static_cast<uint32_t>(a[5 * i + 1]) << 8)) & 0x3FF;
        r[4 * i + 1] = ((a[5 * i + 1] >> 2) | (static_cast<uint32_t>(a[5 * i + 2]) << 6)) & 0x3FF;
        r[4 * i + 2] = ((a[5 * i + 2] >> 4) | (static_cast<uint32_t>(a[5 * i + 3]) << 4)) & 0x3FF;
        r[4 * i + 3] = ((a[5 * i + 3] >> 6) | (static_cast<uint32_t>(a[5 * i + 4]) << 2)) & 0x3FF;
    }
}

/** unpack_pk：ρ ‖ t1 → rho + t1Gm（系数域，未 NTT）。 */
__aicore__ inline void UnpackPk(VerifyNttOps &ops, uint8_t rho[32], __gm__ int32_t *t1Gm,
                               const __gm__ uint8_t *pk)
{
    for (int i = 0; i < kSeedBytes; ++i) {
        rho[i] = pk[i];
    }
    const __gm__ uint8_t *p = pk + kSeedBytes;
    int32_t poly[kN];
    for (int i = 0; i < kK; ++i) {
        PolyT1Unpack(poly, p + i * kPolyT1PackedBytes);
        // t1 供后续 Body launch 读：须 DataCopy（950PR 跨 launch 可见性）
        StorePolyToGm(ops, t1Gm + i * kN, poly);
    }
}

/** polyz_unpack：γ₁=2¹⁹（本地缓冲）。 */
__aicore__ inline void PolyZUnpack(int32_t r[kN], const uint8_t *a)
{
    for (int i = 0; i < kN / 2; ++i) {
        r[2 * i + 0] = a[5 * i + 0];
        r[2 * i + 0] |= static_cast<int32_t>(a[5 * i + 1]) << 8;
        r[2 * i + 0] |= static_cast<int32_t>(a[5 * i + 2]) << 16;
        r[2 * i + 0] &= 0xFFFFF;

        r[2 * i + 1] = a[5 * i + 2] >> 4;
        r[2 * i + 1] |= static_cast<int32_t>(a[5 * i + 3]) << 4;
        r[2 * i + 1] |= static_cast<int32_t>(a[5 * i + 4]) << 12;

        r[2 * i + 0] = kGamma1 - r[2 * i + 0];
        r[2 * i + 1] = kGamma1 - r[2 * i + 1];
    }
}

/**
 * unpack_sig：σ = c̃ ‖ z ‖ h。
 * @return 0=ok，1=malformed（强 EUF 检查失败 → reject）
 */
__aicore__ inline int UnpackSig(uint8_t ctilde[kCtildeBytes], __gm__ int32_t *zGm,
                                __gm__ int32_t *hGm, const __gm__ uint8_t *sig)
{
    for (int i = 0; i < kCtildeBytes; ++i) {
        ctilde[i] = sig[i];
    }
    const __gm__ uint8_t *p = sig + kCtildeBytes;

    // z：逐 poly 拷 640B 到本地再 unpack（禁 GM 原地）
    {
        uint8_t zbuf[kPolyZPackedBytes];
        int32_t poly[kN];
        for (int i = 0; i < kL; ++i) {
            for (int b = 0; b < kPolyZPackedBytes; ++b) {
                zbuf[b] = p[i * kPolyZPackedBytes + b];
            }
            PolyZUnpack(poly, zbuf);
            CopyLocalToGm(zGm + i * kN, poly);
        }
    }
    p += kL * kPolyZPackedBytes;

    // 稀疏 hint：对齐 pqcrystals unpack_sig 强检查
    {
        uint8_t hpacked[kPolyHPackedBytes];
        for (int i = 0; i < kPolyHPackedBytes; ++i) {
            hpacked[i] = p[i];
        }
        unsigned kHint = 0;
        int32_t hLocal[kN];
        for (int i = 0; i < kK; ++i) {
            for (int j = 0; j < kN; ++j) {
                hLocal[j] = 0;
            }
            if (hpacked[kOmega + i] < kHint ||
                hpacked[kOmega + i] > static_cast<unsigned>(kOmega)) {
                return 1;
            }
            for (unsigned j = kHint; j < hpacked[kOmega + i]; ++j) {
                if (j > kHint && hpacked[j] <= hpacked[j - 1]) {
                    return 1;
                }
                hLocal[hpacked[j]] = 1;
            }
            kHint = hpacked[kOmega + i];
            CopyLocalToGm(hGm + i * kN, hLocal);
        }
        for (unsigned j = kHint; j < static_cast<unsigned>(kOmega); ++j) {
            if (hpacked[j] != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/** SampleInBall / poly_challenge：τ=60。 */
__aicore__ inline void PolyChallenge(int32_t c[kN], const uint8_t seed[64])
{
    ShakeState st;
    Shake256InitAbsorb(st, seed, kCtildeBytes);

    uint8_t buf[kShake256Rate];
    ShakeSqueeze(st, buf, kShake256Rate);

    uint64_t signs = 0;
    for (int i = 0; i < 8; ++i) {
        signs |= static_cast<uint64_t>(buf[i]) << (8 * i);
    }
    unsigned pos = 8;

    for (int i = 0; i < kN; ++i) {
        c[i] = 0;
    }

    for (int i = kN - kTau; i < kN; ++i) {
        unsigned b = 0;
        for (;;) {
            if (pos >= kShake256Rate) {
                ShakeSqueeze(st, buf, kShake256Rate);
                pos = 0;
            }
            b = buf[pos++];
            if (b <= static_cast<unsigned>(i)) {
                break;
            }
        }
        c[i] = c[b];
        c[b] = 1 - 2 * static_cast<int32_t>(signs & 1u);
        signs >>= 1;
    }
}

/** Decompose：γ₂=(q−1)/32；返回 a1∈[0,15]。 */
__aicore__ inline int32_t Decompose(int32_t *a0, int32_t a)
{
    int32_t a1 = (a + 127) >> 7;
    a1 = (a1 * 1025 + (1 << 21)) >> 22;
    a1 &= 15;

    *a0 = a - a1 * kAlpha;
    *a0 -= (((kQ - 1) / 2 - *a0) >> 31) & kQ;
    return a1;
}

/** UseHint：按 hint 修正高位（对齐 f204_rounding / pqcrystals）。 */
__aicore__ inline int32_t UseHint(int32_t a, unsigned hint)
{
    int32_t a0;
    const int32_t a1 = Decompose(&a0, a);
    if (hint == 0u) {
        return a1;
    }
    if (a0 > 0) {
        return (a1 + 1) & 15;
    }
    return (a1 - 1) & 15;
}

/** 无穷范数检查；返回 1=超界。 */
__aicore__ inline int PolyChkNorm(const int32_t a[kN], int32_t B)
{
    if (B > (kQ - 1) / 8) {
        return 1;
    }
    for (int i = 0; i < kN; ++i) {
        int32_t t = a[i] >> 31;
        t = a[i] - (t & (2 * a[i]));
        if (t >= B) {
            return 1;
        }
    }
    return 0;
}

/** polyw1_pack → 本地缓冲（供 H(mu‖w1)）。 */
__aicore__ inline void PolyW1PackLocal(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 2; ++i) {
        r[i] = static_cast<uint8_t>(a[2 * i + 0] | (a[2 * i + 1] << 4));
    }
}

__aicore__ inline void PolyPointwiseMontgomery(int32_t c[kN], const int32_t a[kN],
                                                const int32_t b[kN])
{
    for (int i = 0; i < kN; ++i) {
        c[i] = MontgomeryReduce(static_cast<int64_t>(a[i]) * static_cast<int64_t>(b[i]));
    }
}

__aicore__ inline __gm__ int32_t *AhatSlot(__gm__ int32_t *ws, int i, int j)
{
    return ws + kWsAhat + (i * kL + j) * kN;
}

/**
 * 落盘 ρ（32B=8×int32）供后续 launch 读。
 * 950PR：禁止标量 `__gm__ uint8` 跨 launch 写；经 CopyWordsToGm。
 */
__aicore__ inline void StoreRhoSeedMat(VerifyNttOps &ops, GM_ADDR wsGm, const uint8_t rho[32])
{
    constexpr int kWords = kWsSeedMatBytes / 4; // 32/4=8
    int32_t words[kWords];
    for (int w = 0; w < kWords; ++w) {
        words[w] = 0;
    }
    for (int i = 0; i < kSeedBytes; ++i) {
        words[i / 4] |= static_cast<int32_t>(rho[i]) << (8 * (i % 4));
    }
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    if (ops.fwd != nullptr) {
        ops.fwd->CopyWordsToGm(wsGm + kWsRhoByteOff, words, kWords);
        return;
    }
#endif
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    for (int i = 0; i < kSeedBytes; ++i) {
        wsBytes[kWsRhoByteOff + i] = rho[i];
    }
    (void)ops;
}

__aicore__ inline void LoadRhoSeedMat(GM_ADDR wsGm, uint8_t rho[32])
{
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    for (int i = 0; i < kSeedBytes; ++i) {
        rho[i] = wsBytes[kWsRhoByteOff + i];
    }
}

/**
 * Prep：UnpackPk → t1 写 kWsT1 + 落盘 ρ（供 Â-shard）。仅 core0。
 * 背景：与 SignPrep / Verify-44-a-shard / 65-a-shard 同构；Verify 只需 ρ，无 key/tr。
 */
__aicore__ inline void VerifyPrep(GM_ADDR pkGm, GM_ADDR wsGm, VerifyNttOps &ops)
{
    __gm__ uint8_t *pk = reinterpret_cast<__gm__ uint8_t *>(pkGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    uint8_t rho[32];
    UnpackPk(ops, rho, ws + kWsT1, pk);
    StoreRhoSeedMat(ops, wsGm, rho);
}

/**
 * Â poly SHARD：平坦 p=0..K*L-1 → ExpandA 写 GM Â（kWsAhat）。
 * 禁 SyncAll；分片汇合靠 Host 段间 sync。
 */
__aicore__ inline void VerifyAPolyShard(GM_ADDR wsGm, uint32_t nCores, VerifyNttOps &ops)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores || nCores == 0U) {
        return;
    }
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    uint8_t rho[32];
    LoadRhoSeedMat(wsGm, rho);
    constexpr int kPolys = kK * kL;
    int32_t aPoly[kN];
    for (int p = static_cast<int>(bid); p < kPolys; p += static_cast<int>(nCores)) {
        const int i = p / kL;
        const int j = p % kL;
        const uint16_t nonce = static_cast<uint16_t>((i << 8) + j);
        PolyUniform(aPoly, rho, nonce);
        StorePolyToGm(ops, AhatSlot(ws, i, j), aPoly);
    }
}

/**
 * Verify_internal（Alg.8 / vendor_verify_internal）。
 * @param pkGm         公钥 2592B
 * @param sigGm        签名 4627B
 * @param msgGm        消息 M'（ACVP internal）
 * @param okGm         输出 4B LE：0=accept，1=reject
 * @param wsGm         int32 workspace（含可选 Â / aiv 表）
 * @param mlen         消息长度
 * @param ops          NTT 后端（scalar 默认可空）
 * @param skipUnpackPk true：ρ 自 seed mat；t1 已在 kWsT1（Prep 已写）
 * @param useAhat      true：矩阵积读 GM Â（不再现场 ExpandA；不依赖 VERIFY_EXP_EXPANDA_PRE）
 */
__aicore__ inline void VerifyInternalEx(GM_ADDR pkGm, GM_ADDR sigGm, GM_ADDR msgGm, GM_ADDR okGm,
                                        GM_ADDR wsGm, uint32_t mlen, VerifyNttOps &ops,
                                        bool skipUnpackPk, bool useAhat)
{
    __gm__ uint8_t *pk = reinterpret_cast<__gm__ uint8_t *>(pkGm);
    __gm__ uint8_t *sig = reinterpret_cast<__gm__ uint8_t *>(sigGm);
    __gm__ uint8_t *msg = reinterpret_cast<__gm__ uint8_t *>(msgGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);

    __gm__ int32_t *zGm = ws + kWsZ;
    __gm__ int32_t *t1Gm = ws + kWsT1;
    __gm__ int32_t *wGm = ws + kWsW;
    __gm__ int32_t *hGm = ws + kWsH;
    __gm__ int32_t *ahatGm = ws + kWsAhat;

    uint8_t rho[32];
    uint8_t ctilde[kCtildeBytes];
    int32_t poly[kN];
    int32_t cp[kN];

    // 1) unpack_pk（或自 Prep 复用 t1 + seed-mat ρ；pk 仍用于 H(pk)→tr）
    if (skipUnpackPk) {
        LoadRhoSeedMat(wsGm, rho);
    } else {
        UnpackPk(ops, rho, t1Gm, pk);
    }

    // 2) unpack_sig；malformed → reject
    if (UnpackSig(ctilde, zGm, hGm, sig) != 0) {
        WriteOk(okGm, 1, ops);
        return;
    }

    // 3) ‖z‖∞ < γ₁−β
    for (int i = 0; i < kL; ++i) {
        CopyGmToLocal(poly, zGm + i * kN);
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV && VERIFY_EXP_CHKNORM
        if (ops.fwd->PolyChkNormVec(poly, kGamma1 - kBeta)) {
#else
        if (PolyChkNorm(poly, kGamma1 - kBeta)) {
#endif
            WriteOk(okGm, 1, ops);
            return;
        }
    }

    // 4) tr = H(pk, 64)；mu = H(tr ‖ M', 64)；prelen=0
    uint8_t mu[kCrhBytes];
    {
        // tr 先挤进 mu 槽，再覆盖为 CRH
        ShakeState st;
        Shake256Init(st);
        ShakeAbsorbGm(st, pk, static_cast<uint32_t>(kPublicKeyBytes));
        ShakeFinalize(st);
        ShakeSqueeze(st, mu, kTrBytes);
    }
    {
        ShakeState st;
        Shake256Init(st);
        ShakeAbsorb(st, mu, kTrBytes);
        ShakeAbsorbGm(st, msg, mlen);
        ShakeFinalize(st);
        ShakeSqueeze(st, mu, kCrhBytes);
    }

    // 5) c ← SampleInBall(c̃)；NTT(c)
    PolyChallenge(cp, ctilde);
    NttInPlace(ops, cp);

    // NTT(z) → zGm
    for (int i = 0; i < kL; ++i) {
        CopyGmToLocal(poly, zGm + i * kN);
        NttInPlace(ops, poly);
        CopyLocalToGm(zGm + i * kN, poly);
    }

    // w = A·ẑ：useAhat 读 GM Â；否则 VERIFY_EXP_EXPANDA_PRE 同核预填，或 on-the-fly ExpandA
    // 背景：shard Body 须 runtime 读 Â，不得依赖编译期 VERIFY_EXP_EXPANDA_PRE。
    if (!useAhat) {
#if VERIFY_EXP_EXPANDA_PRE
        for (int row = 0; row < kK; ++row) {
            for (int jj = 0; jj < kL; ++jj) {
                int32_t aPoly[kN];
                const uint16_t aNonce = static_cast<uint16_t>((row << 8) + jj);
                PolyUniform(aPoly, rho, aNonce);
                CopyLocalToGm(AhatSlot(ws, row, jj), aPoly);
            }
        }
#else
        (void)ahatGm;
#endif
    }
    for (int row = 0; row < kK; ++row) {
        int32_t aPoly[kN];
        int32_t acc[kN];
        for (int c = 0; c < kN; ++c) {
            acc[c] = 0;
        }
        for (int jj = 0; jj < kL; ++jj) {
            int32_t zHat[kN];
            if (useAhat) {
                CopyGmToLocal(aPoly, AhatSlot(ws, row, jj));
            } else {
#if VERIFY_EXP_EXPANDA_PRE
                CopyGmToLocal(aPoly, AhatSlot(ws, row, jj));
#else
                const uint16_t aNonce = static_cast<uint16_t>((row << 8) + jj);
                PolyUniform(aPoly, rho, aNonce);
#endif
            }
            CopyGmToLocal(zHat, zGm + jj * kN);
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV && VERIFY_EXP_PW_V2A
            {
                int32_t prod[kN];
                ops.fwd->PointwiseMontV2A(prod, aPoly, zHat);
                for (int c = 0; c < kN; ++c) {
                    acc[c] = acc[c] + prod[c];
                }
            }
#elif defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV && VERIFY_EXP_PW_V2B
            {
                int32_t prod[kN];
                ops.fwd->PointwiseMontV2B(prod, aPoly, zHat);
                for (int c = 0; c < kN; ++c) {
                    acc[c] = acc[c] + prod[c];
                }
            }
#else
            for (int c = 0; c < kN; ++c) {
                int32_t prod =
                    MontgomeryReduce(static_cast<int64_t>(aPoly[c]) * static_cast<int64_t>(zHat[c]));
                acc[c] = acc[c] + prod;
            }
#endif
        }
        CopyLocalToGm(wGm + row * kN, acc);
    }

    // t1 <<= D；NTT(t1)；w -= c⊙t1（Montgomery 点积）
    for (int i = 0; i < kK; ++i) {
        int32_t t1Local[kN];
        int32_t wLocal[kN];
        int32_t ct[kN];
        CopyGmToLocal(t1Local, t1Gm + i * kN);
        for (int c = 0; c < kN; ++c) {
            t1Local[c] = t1Local[c] << kD;
        }
        NttInPlace(ops, t1Local);
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV && VERIFY_EXP_PW_V2A
        ops.fwd->PointwiseMontV2A(ct, cp, t1Local);
#elif defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV && VERIFY_EXP_PW_V2B
        ops.fwd->PointwiseMontV2B(ct, cp, t1Local);
#else
        PolyPointwiseMontgomery(ct, cp, t1Local);
#endif
        CopyGmToLocal(wLocal, wGm + i * kN);
        for (int c = 0; c < kN; ++c) {
            wLocal[c] = wLocal[c] - ct[c];
        }
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
        // V3b：INTT 出口 UB 驻留融 Caddq+UseHint（γ₂=/32；禁套用 44 /88）
        {
            int32_t hLocal[kN];
            CopyGmToLocal(hLocal, hGm + i * kN);
            // 950PR：与 Sign 同因，禁向量 Decompose fused（UseHint 内嵌 MlDsaDecompose）。
            // Gather-INTT 后标量 Caddq+UseHint（对齐 verify-44）。
            Reduce32ThenInvNtt(ops, wLocal);
            for (int c = 0; c < kN; ++c) {
                const int32_t a = Caddq(wLocal[c]);
                wLocal[c] = UseHint(a, static_cast<unsigned>(hLocal[c]));
            }
        }
#else
        // scalar：Reduce32 ⊕ InvNTT 后栈上 Caddq+UseHint（本文件 /32 Decompose）
        Reduce32ThenInvNtt(ops, wLocal);
        {
            int32_t hLocal[kN];
            CopyGmToLocal(hLocal, hGm + i * kN);
            for (int c = 0; c < kN; ++c) {
                const int32_t a = Caddq(wLocal[c]);
                wLocal[c] = UseHint(a, static_cast<unsigned>(hLocal[c]));
            }
        }
#endif
        CopyLocalToGm(wGm + i * kN, wLocal);
    }

    // pack_w1 → 本地；c2 = H(mu ‖ w1)；与 c̃ 比较
    uint8_t w1packed[kK * kPolyW1PackedBytes];
    for (int i = 0; i < kK; ++i) {
        CopyGmToLocal(poly, wGm + i * kN);
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV && VERIFY_EXP_PACK_W1
        ops.fwd->PolyW1PackVec(w1packed + i * kPolyW1PackedBytes, poly);
#else
        PolyW1PackLocal(w1packed + i * kPolyW1PackedBytes, poly);
#endif
    }
    uint8_t c2[kCtildeBytes];
    {
        ShakeState st;
        Shake256Init(st);
        ShakeAbsorb(st, mu, kCrhBytes);
        ShakeAbsorb(st, w1packed, static_cast<uint32_t>(kK * kPolyW1PackedBytes));
        ShakeFinalize(st);
        ShakeSqueeze(st, c2, kCtildeBytes);
    }
    for (int i = 0; i < kCtildeBytes; ++i) {
        if (ctilde[i] != c2[i]) {
            WriteOk(okGm, 1, ops);
            return;
        }
    }
    WriteOk(okGm, 0, ops);
}

/** 基线：现场 ExpandA（或 VERIFY_EXP_EXPANDA_PRE 同核预填）。 */
__aicore__ inline void VerifyInternal(GM_ADDR pkGm, GM_ADDR sigGm, GM_ADDR msgGm, GM_ADDR okGm,
                                      GM_ADDR wsGm, uint32_t mlen, VerifyNttOps &ops)
{
    VerifyInternalEx(pkGm, sigGm, msgGm, okGm, wsGm, mlen, ops, false, false);
}

/**
 * Body：Prep+Â-shard 之后；matvec 读 Â。
 * 简化：再 UnpackPk（覆盖 t1 无妨）；useAhat=true 不依赖 VERIFY_EXP 编译开关。
 */
__aicore__ inline void VerifyBodyFromAhat(GM_ADDR pkGm, GM_ADDR sigGm, GM_ADDR msgGm, GM_ADDR okGm,
                                          GM_ADDR wsGm, uint32_t mlen, VerifyNttOps &ops)
{
    VerifyInternalEx(pkGm, sigGm, msgGm, okGm, wsGm, mlen, ops, false, true);
}

} // namespace mldsa87_verify_device
