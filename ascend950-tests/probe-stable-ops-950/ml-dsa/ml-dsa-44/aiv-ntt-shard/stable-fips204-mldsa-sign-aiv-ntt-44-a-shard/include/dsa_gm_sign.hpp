/**
 * @file dsa_gm_sign.hpp
 * @brief ML-DSA-44 Sign_internal 设备 GM workspace（1-launch AIV_ONLY）。
 *
 * 算法对齐 `probe-f204-aiv-ntt-sign-host-44` / pqcrystals Dilithium2。
 * 热路径多项式在本地 int32[256]；持久 NTT(s1/s2/t0) 与拒绝采样向量经
 * CopyGmToLocal / CopyLocalToGm 进出 GM（SIM 禁 `__gm__` 原地 RMW）。
 *
 * NTT 后端（编译期 `SIGN_NTT_AIV`）：
 * - 0/未定义：标量 Cooley–Tukey / GS（S3）；Decompose 亦标量
 * - 1：嵌 Gather 正向 + Gather-INTT；Wire V2 INTT 出口融 Caddq+Decompose（γ₂=/88）
 *
 * 相对 87/65 硬差：γ₁=2¹⁷（9B×64 polyz）、γ₂=/88（192B w1 + Decompose）、ĉ=32 · τ=39。
 * 本里程碑：prelen=0（ACVP internal · H(tr‖msg)）；deterministic rnd=0。
 * PERF：Gather-INTT + Wire V2 InttAdd/Sub/Post 仍启用；950PR 禁向量 Decompose fused 出口。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "shake_inc.hpp"
#include "zetas.hpp"

#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
#include "aiv_ntt_fwd.hpp"
#endif

#include <cstdint>

namespace mldsa44_sign_device {

#if !(defined(SIGN_NTT_AIV) && SIGN_NTT_AIV)
/** scalar 后端占位，避免调用点分叉。 */
struct SignNttOps {};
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
 * 对后续 kernel 不可见 → Body 读到空 Â/ŝ → 拒签环永续 → SynchronizeStream 挂死。
 * 同 launch 内标量 CopyLocalToGm 仍可用于热路径；跨 launch 落盘必须走本函数。
 */
__aicore__ inline void StorePolyToGm(SignNttOps &ops, __gm__ int32_t *dst, const int32_t src[kN])
{
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    if (ops.fwd != nullptr) {
        ops.fwd->CopyWordsToGm(reinterpret_cast<GM_ADDR>(dst), src, kN);
        return;
    }
#endif
    CopyLocalToGm(dst, src);
    (void)ops;
}

/** 标量正向 NTT（S3 / `SIGN_NTT=scalar` / INTT 对照）。 */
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

/**
 * 正向 NTT 分发：aiv 后端走 Gather；否则标量。
 * @param ops  aiv 时须已 Init；scalar 时可默认构造
 */
__aicore__ inline void NttInPlace(SignNttOps &ops, int32_t a[kN])
{
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    ops.fwd->NttPoly(a, ops.scratch);
#else
    (void)ops;
    NttInPlaceScalar(a);
#endif
}

/** 标量 InvNTT + 末乘 f（S3 / `SIGN_NTT=scalar`）。 */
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

/**
 * InvNTT 分发：aiv 走 Gather-INTT（融 f → [0,q)）；否则标量。
 * 输出契约：与 Host 一样，调用方在需要时再 Reduce32/Caddq。
 */
__aicore__ inline void InvNttToMont(SignNttOps &ops, int32_t a[kN])
{
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    ops.fwd->InttPoly(a, ops.scratch);
#else
    (void)ops;
    InvNttToMontScalar(a);
#endif
}

/** 矩阵累加后：向量 Reduce32 ⊕ Gather-INTT。 */
__aicore__ inline void Reduce32ThenInvNtt(SignNttOps &ops, int32_t a[kN])
{
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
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

/** η=2 polyeta_unpack（对齐 f204_pack_key / pqcrystals）。 */
__aicore__ inline void PolyEtaUnpack(int32_t r[kN], const __gm__ uint8_t *a)
{
    for (int i = 0; i < kN / 8; ++i) {
        uint8_t b0 = a[3 * i + 0];
        uint8_t b1 = a[3 * i + 1];
        uint8_t b2 = a[3 * i + 2];
        r[8 * i + 0] = (b0 >> 0) & 7;
        r[8 * i + 1] = (b0 >> 3) & 7;
        r[8 * i + 2] = ((b0 >> 6) | (b1 << 2)) & 7;
        r[8 * i + 3] = (b1 >> 1) & 7;
        r[8 * i + 4] = (b1 >> 4) & 7;
        r[8 * i + 5] = ((b1 >> 7) | (b2 << 1)) & 7;
        r[8 * i + 6] = (b2 >> 2) & 7;
        r[8 * i + 7] = (b2 >> 5) & 7;
        for (int j = 0; j < 8; ++j) {
            r[8 * i + j] = kEta - r[8 * i + j];
        }
    }
}

/** polyt0_unpack（D=13）。 */
__aicore__ inline void PolyT0Unpack(int32_t r[kN], const __gm__ uint8_t *a)
{
    const int32_t half = 1 << (kD - 1);
    for (int i = 0; i < kN / 8; ++i) {
        r[8 * i + 0] = a[13 * i + 0];
        r[8 * i + 0] |= static_cast<int32_t>(a[13 * i + 1]) << 8;
        r[8 * i + 0] &= 0x1FFF;

        r[8 * i + 1] = a[13 * i + 1] >> 5;
        r[8 * i + 1] |= static_cast<int32_t>(a[13 * i + 2]) << 3;
        r[8 * i + 1] |= static_cast<int32_t>(a[13 * i + 3]) << 11;
        r[8 * i + 1] &= 0x1FFF;

        r[8 * i + 2] = a[13 * i + 3] >> 2;
        r[8 * i + 2] |= static_cast<int32_t>(a[13 * i + 4]) << 6;
        r[8 * i + 2] &= 0x1FFF;

        r[8 * i + 3] = a[13 * i + 4] >> 7;
        r[8 * i + 3] |= static_cast<int32_t>(a[13 * i + 5]) << 1;
        r[8 * i + 3] |= static_cast<int32_t>(a[13 * i + 6]) << 9;
        r[8 * i + 3] &= 0x1FFF;

        r[8 * i + 4] = a[13 * i + 6] >> 4;
        r[8 * i + 4] |= static_cast<int32_t>(a[13 * i + 7]) << 4;
        r[8 * i + 4] |= static_cast<int32_t>(a[13 * i + 8]) << 12;
        r[8 * i + 4] &= 0x1FFF;

        r[8 * i + 5] = a[13 * i + 8] >> 1;
        r[8 * i + 5] |= static_cast<int32_t>(a[13 * i + 9]) << 7;
        r[8 * i + 5] &= 0x1FFF;

        r[8 * i + 6] = a[13 * i + 9] >> 6;
        r[8 * i + 6] |= static_cast<int32_t>(a[13 * i + 10]) << 2;
        r[8 * i + 6] |= static_cast<int32_t>(a[13 * i + 11]) << 10;
        r[8 * i + 6] &= 0x1FFF;

        r[8 * i + 7] = a[13 * i + 11] >> 3;
        r[8 * i + 7] |= static_cast<int32_t>(a[13 * i + 12]) << 5;
        r[8 * i + 7] &= 0x1FFF;

        for (int j = 0; j < 8; ++j) {
            r[8 * i + j] = half - r[8 * i + j];
        }
    }
}

/**
 * UnpackSk：字节序 sk = ρ ‖ key ‖ tr ‖ s1 ‖ s2 ‖ t0（与 packing.c 一致）。
 * 解包后对 s1/s2/t0 做 NTT 写入 GM。
 */
__aicore__ inline void UnpackSkNttToGm(SignNttOps &ops, uint8_t rho[32], uint8_t key[32],
                                       uint8_t tr[64], const __gm__ uint8_t *sk,
                                       __gm__ int32_t *s1Gm, __gm__ int32_t *s2Gm,
                                       __gm__ int32_t *t0Gm)
{
    for (int i = 0; i < kSeedBytes; ++i) {
        rho[i] = sk[i];
    }
    sk += kSeedBytes;
    for (int i = 0; i < kSeedBytes; ++i) {
        key[i] = sk[i];
    }
    sk += kSeedBytes;
    for (int i = 0; i < kTrBytes; ++i) {
        tr[i] = sk[i];
    }
    sk += kTrBytes;

    int32_t poly[kN];
    for (int i = 0; i < kL; ++i) {
        PolyEtaUnpack(poly, sk + i * kPolyEtaPackedBytes);
        NttInPlace(ops, poly);
        StorePolyToGm(ops, s1Gm + i * kN, poly);
    }
    sk += kL * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        PolyEtaUnpack(poly, sk + i * kPolyEtaPackedBytes);
        NttInPlace(ops, poly);
        StorePolyToGm(ops, s2Gm + i * kN, poly);
    }
    sk += kK * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        PolyT0Unpack(poly, sk + i * kPolyT0PackedBytes);
        NttInPlace(ops, poly);
        StorePolyToGm(ops, t0Gm + i * kN, poly);
    }
}

/** polyz_unpack：γ₁=2¹⁷ · 9B×64（对齐 f204_pack_sig_44；禁套用 5B×128/γ₁=2¹⁹）。 */
__aicore__ inline void PolyZUnpack(int32_t r[kN], const uint8_t *a)
{
    for (int i = 0; i < kN / 4; ++i) {
        r[4 * i + 0] = a[9 * i + 0];
        r[4 * i + 0] |= static_cast<int32_t>(a[9 * i + 1]) << 8;
        r[4 * i + 0] |= static_cast<int32_t>(a[9 * i + 2]) << 16;
        r[4 * i + 0] &= 0x3FFFF;

        r[4 * i + 1] = a[9 * i + 2] >> 2;
        r[4 * i + 1] |= static_cast<int32_t>(a[9 * i + 3]) << 6;
        r[4 * i + 1] |= static_cast<int32_t>(a[9 * i + 4]) << 14;
        r[4 * i + 1] &= 0x3FFFF;

        r[4 * i + 2] = a[9 * i + 4] >> 4;
        r[4 * i + 2] |= static_cast<int32_t>(a[9 * i + 5]) << 4;
        r[4 * i + 2] |= static_cast<int32_t>(a[9 * i + 6]) << 12;
        r[4 * i + 2] &= 0x3FFFF;

        r[4 * i + 3] = a[9 * i + 6] >> 6;
        r[4 * i + 3] |= static_cast<int32_t>(a[9 * i + 7]) << 2;
        r[4 * i + 3] |= static_cast<int32_t>(a[9 * i + 8]) << 10;
        r[4 * i + 3] &= 0x3FFFF;

        r[4 * i + 0] = kGamma1 - r[4 * i + 0];
        r[4 * i + 1] = kGamma1 - r[4 * i + 1];
        r[4 * i + 2] = kGamma1 - r[4 * i + 2];
        r[4 * i + 3] = kGamma1 - r[4 * i + 3];
    }
}

/** ExpandMask 单 poly：SHAKE256(seed‖nonce) squeeze ceil(576/136)=5×136 → polyz_unpack。 */
__aicore__ inline void PolyUniformGamma1(int32_t a[kN], const uint8_t seed[64], uint16_t nonce)
{
    uint8_t ext[66];
    for (int i = 0; i < 64; ++i) {
        ext[i] = seed[i];
    }
    ext[64] = static_cast<uint8_t>(nonce & 0xffU);
    ext[65] = static_cast<uint8_t>(nonce >> 8);

    ShakeState st;
    Shake256InitAbsorb(st, ext, 66);

    // POLY_UNIFORM_GAMMA1_NBLOCKS = ceil(576/136) = 5（与 2¹⁹ 的 640 同为 5，但 unpack 不同）
    uint8_t buf[5 * kShake256Rate];
    for (int b = 0; b < 5; ++b) {
        ShakeSqueeze(st, buf + b * kShake256Rate, kShake256Rate);
    }
    PolyZUnpack(a, buf);
}

/** SampleInBall / poly_challenge：τ=39 · ĉ=32。 */
__aicore__ inline void PolyChallenge(int32_t c[kN], const uint8_t seed[/*kCtildeBytes*/])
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

/** Decompose：γ₂=(q−1)/88 路径；返回 a1∈[0,43]，写 a0（对齐 f204_rounding_44）。 */
__aicore__ inline int32_t Decompose(int32_t *a0, int32_t a)
{
    int32_t a1 = (a + 127) >> 7;
    a1 = (a1 * 11275 + (1 << 23)) >> 24;
    a1 ^= ((43 - a1) >> 31) & a1;

    *a0 = a - a1 * kAlpha;
    *a0 -= (((kQ - 1) / 2 - *a0) >> 31) & kQ;
    return a1;
}

__aicore__ inline unsigned MakeHint(int32_t a0, int32_t a1)
{
    if (a0 > kGamma2 || a0 < -kGamma2 || (a0 == -kGamma2 && a1 != 0)) {
        return 1u;
    }
    return 0u;
}

/** 无穷范数检查；返回 1=超界（拒签）。 */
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

/** polyw1_pack：a1∈[0,43] → 192B（3B×64；禁套用 4-bit×2 / 128B）。本地缓冲。 */
__aicore__ inline void PolyW1Pack(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        r[3 * i + 0] = static_cast<uint8_t>(a[4 * i + 0] | (a[4 * i + 1] << 6));
        r[3 * i + 1] = static_cast<uint8_t>((a[4 * i + 1] >> 2) | (a[4 * i + 2] << 4));
        r[3 * i + 2] = static_cast<uint8_t>((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 2));
    }
}

/** polyz_pack：γ₁=2¹⁷ · 9B×64。本地缓冲。 */
__aicore__ inline void PolyZPack(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        uint32_t t0 = static_cast<uint32_t>(kGamma1 - a[4 * i + 0]);
        uint32_t t1 = static_cast<uint32_t>(kGamma1 - a[4 * i + 1]);
        uint32_t t2 = static_cast<uint32_t>(kGamma1 - a[4 * i + 2]);
        uint32_t t3 = static_cast<uint32_t>(kGamma1 - a[4 * i + 3]);
        r[9 * i + 0] = static_cast<uint8_t>(t0);
        r[9 * i + 1] = static_cast<uint8_t>(t0 >> 8);
        r[9 * i + 2] = static_cast<uint8_t>((t0 >> 16) | (t1 << 2));
        r[9 * i + 3] = static_cast<uint8_t>(t1 >> 6);
        r[9 * i + 4] = static_cast<uint8_t>((t1 >> 14) | (t2 << 4));
        r[9 * i + 5] = static_cast<uint8_t>(t2 >> 4);
        r[9 * i + 6] = static_cast<uint8_t>((t2 >> 12) | (t3 << 6));
        r[9 * i + 7] = static_cast<uint8_t>(t3 >> 2);
        r[9 * i + 8] = static_cast<uint8_t>(t3 >> 10);
    }
}

/**
 * PackSig：σ = c̃ ‖ z ‖ h。c̃ 已在 sigLocal[0..31]；写 z 与稀疏 hint（本地）。
 * hGm 为 0/1 系数（K 个 poly）。落盘由调用方 DataCopy。
 */
__aicore__ inline void PackSig(uint8_t *sigLocal, __gm__ int32_t *zGm, __gm__ int32_t *hGm)
{
    uint8_t *p = sigLocal + kCtildeBytes;
    int32_t poly[kN];
    for (int i = 0; i < kL; ++i) {
        CopyGmToLocal(poly, zGm + i * kN);
        PolyZPack(p + i * kPolyZPackedBytes, poly);
    }
    p += kL * kPolyZPackedBytes;

    for (int i = 0; i < kPolyHPackedBytes; ++i) {
        p[i] = 0;
    }
    unsigned kHint = 0;
    for (int i = 0; i < kK; ++i) {
        CopyGmToLocal(poly, hGm + i * kN);
        for (int j = 0; j < kN; ++j) {
            if (poly[j] != 0) {
                p[kHint++] = static_cast<uint8_t>(j);
            }
        }
        p[kOmega + i] = static_cast<uint8_t>(kHint);
    }
}

__aicore__ inline void PolyPointwiseMontgomery(int32_t c[kN], const int32_t a[kN],
                                                const int32_t b[kN])
{
    for (int i = 0; i < kN; ++i) {
        c[i] = MontgomeryReduce(static_cast<int64_t>(a[i]) * static_cast<int64_t>(b[i]));
    }
}

__aicore__ inline __gm__ int32_t *AMatSlot(__gm__ int32_t *ws, int i, int j)
{
    return ws + kWsAMat + (i * kL + j) * kN;
}

/**
 * 落盘 ρ‖key‖tr（128B=32×int32）供后续 launch 读。
 * 950PR：禁止标量 `__gm__ uint8` 跨 launch 写（与 PackSig/pk 同病）；经 CopyWordsToGm。
 */
__aicore__ inline void StoreSeedMat(SignNttOps &ops, GM_ADDR wsGm, const uint8_t rho[32],
                                    const uint8_t key[32], const uint8_t tr[64])
{
    constexpr int kWords = kWsSeedMatBytes / 4; // 128/4=32
    int32_t words[kWords];
    for (int w = 0; w < kWords; ++w) {
        words[w] = 0;
    }
    for (int i = 0; i < kSeedBytes; ++i) {
        const int o = i;
        words[o / 4] |= static_cast<int32_t>(rho[i]) << (8 * (o % 4));
    }
    for (int i = 0; i < kSeedBytes; ++i) {
        const int o = kSeedBytes + i;
        words[o / 4] |= static_cast<int32_t>(key[i]) << (8 * (o % 4));
    }
    for (int i = 0; i < kTrBytes; ++i) {
        const int o = kSeedBytes + kSeedBytes + i;
        words[o / 4] |= static_cast<int32_t>(tr[i]) << (8 * (o % 4));
    }
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    if (ops.fwd != nullptr) {
        ops.fwd->CopyWordsToGm(wsGm + kWsSeedMatByteOff, words, kWords);
        return;
    }
#endif
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    for (int i = 0; i < kSeedBytes; ++i) {
        wsBytes[kWsRhoByteOff + i] = rho[i];
        wsBytes[kWsKeyByteOff + i] = key[i];
    }
    for (int i = 0; i < kTrBytes; ++i) {
        wsBytes[kWsTrByteOff + i] = tr[i];
    }
    (void)ops;
}

__aicore__ inline void LoadSeedMat(GM_ADDR wsGm, uint8_t rho[32], uint8_t key[32], uint8_t tr[64])
{
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    for (int i = 0; i < kSeedBytes; ++i) {
        rho[i] = wsBytes[kWsRhoByteOff + i];
        key[i] = wsBytes[kWsKeyByteOff + i];
    }
    for (int i = 0; i < kTrBytes; ++i) {
        tr[i] = wsBytes[kWsTrByteOff + i];
    }
}

/** Prep：UnpackSk→GM + 落盘 ρ‖key‖tr（供 Â-shard / Body）。仅 core0。 */
__aicore__ inline void SignPrep(GM_ADDR skGm, GM_ADDR wsGm, SignNttOps &ops)
{
    __gm__ uint8_t *sk = reinterpret_cast<__gm__ uint8_t *>(skGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    uint8_t rho[32];
    uint8_t key[32];
    uint8_t tr[64];
    UnpackSkNttToGm(ops, rho, key, tr, sk, ws + kWsS1, ws + kWsS2, ws + kWsT0);
    StoreSeedMat(ops, wsGm, rho, key, tr);
}

/**
 * Â poly SHARD：平坦 p=0..K*L-1 → ExpandA 写 GM Â。禁 SyncAll；汇合靠 Host。
 */
__aicore__ inline void SignAPolyShard(GM_ADDR wsGm, uint32_t nCores, SignNttOps &ops)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores || nCores == 0U) {
        return;
    }
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    uint8_t rho[32];
    uint8_t key[32];
    uint8_t tr[64];
    LoadSeedMat(wsGm, rho, key, tr);
    (void)key;
    (void)tr;
    constexpr int kPolys = kK * kL;
    int32_t aPoly[kN];
    for (int p = static_cast<int>(bid); p < kPolys; p += static_cast<int>(nCores)) {
        const int i = p / kL;
        const int j = p % kL;
        const uint16_t nonce = static_cast<uint16_t>((i << 8) + j);
        PolyUniform(aPoly, rho, nonce);
        StorePolyToGm(ops, AMatSlot(ws, i, j), aPoly);
    }
}

/**
 * Sign_internal（Alg.7 / vendor signature_internal）。
 * @param skGm  秘密钥 2560B
 * @param msgGm 消息（ACVP internal 的 M' 字节）
 * @param rndGm 32B 随机（deterministic 全 0）
 * @param sigGm 输出签名 2420B
 * @param wsGm  int32 workspace（含可选 aiv roots/map）
 * @param mlen  消息长度（字节）
 * @param ops   NTT 后端句柄（aiv 须已 Init）
 * @param skipUnpack  true：ρ/key/tr 与 NTT(s*) 已由 Prep 写入 GM
 * @param useAMat     true：矩阵积读 GM Â（不再现场 ExpandA）
 */
__aicore__ inline void SignInternalEx(GM_ADDR skGm, GM_ADDR msgGm, GM_ADDR rndGm, GM_ADDR sigGm,
                                      GM_ADDR wsGm, uint32_t mlen, SignNttOps &ops, bool skipUnpack,
                                      bool useAMat)
{
    __gm__ uint8_t *sk = reinterpret_cast<__gm__ uint8_t *>(skGm);
    __gm__ uint8_t *msg = reinterpret_cast<__gm__ uint8_t *>(msgGm);
    __gm__ uint8_t *rnd = reinterpret_cast<__gm__ uint8_t *>(rndGm);
    __gm__ uint8_t *sig = reinterpret_cast<__gm__ uint8_t *>(sigGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);

    __gm__ int32_t *s1Gm = ws + kWsS1;
    __gm__ int32_t *s2Gm = ws + kWsS2;
    __gm__ int32_t *t0Gm = ws + kWsT0;
    __gm__ int32_t *yGm = ws + kWsY;
    __gm__ int32_t *zGm = ws + kWsZ;
    __gm__ int32_t *w1Gm = ws + kWsW1;
    __gm__ int32_t *w0Gm = ws + kWsW0;
    __gm__ int32_t *hGm = ws + kWsH;
    __gm__ int32_t *prof = ws + kWsProf;
    prof[kProfRounds] = 0;
    prof[kProfRejZ] = 0;
    prof[kProfRejW0] = 0;
    prof[kProfRejCt0] = 0;
    prof[kProfRejHint] = 0;

    uint8_t rho[32];
    uint8_t key[32];
    uint8_t tr[64];
    if (skipUnpack) {
        LoadSeedMat(wsGm, rho, key, tr);
        (void)sk;
    } else {
        UnpackSkNttToGm(ops, rho, key, tr, sk, s1Gm, s2Gm, t0Gm);
    }

    // mu = CRH(tr ‖ msg)；prelen=0
    uint8_t mu[kCrhBytes];
    {
        ShakeState st;
        Shake256Init(st);
        ShakeAbsorb(st, tr, kTrBytes);
        ShakeAbsorbGm(st, msg, mlen);
        ShakeFinalize(st);
        ShakeSqueeze(st, mu, kCrhBytes);
    }

    // rhoprime = CRH(key ‖ rnd ‖ mu)
    uint8_t rhoprime[kCrhBytes];
    {
        uint8_t buf[kSeedBytes + kRndBytes + kCrhBytes];
        for (int i = 0; i < kSeedBytes; ++i) {
            buf[i] = key[i];
        }
        for (int i = 0; i < kRndBytes; ++i) {
            buf[kSeedBytes + i] = rnd[i];
        }
        for (int i = 0; i < kCrhBytes; ++i) {
            buf[kSeedBytes + kRndBytes + i] = mu[i];
        }
        Shake256OneShot(rhoprime, kCrhBytes, buf, static_cast<uint32_t>(sizeof(buf)));
    }

    uint16_t nonce = 0;
    uint32_t attempts = 0;
    int32_t poly[kN];
    int32_t cp[kN];
    // 防挂死：跨 launch Â/ŝ 损坏时拒签环会永续；上限后直接返回（σ 保持 0）
    constexpr uint32_t kMaxSignAttempts = 100000U;

rej:
    if (++attempts > kMaxSignAttempts) {
        return;
    }
    // Sample y：polyvecl_uniform_gamma1(rhoprime, nonce++)；内部 nonce_i = L*κ+i
    {
        const uint16_t kappa = nonce++;
        for (int i = 0; i < kL; ++i) {
            PolyUniformGamma1(poly, rhoprime, static_cast<uint16_t>(kL * kappa + i));
            CopyLocalToGm(yGm + i * kN, poly);
        }
    }

    // z = NTT(y)；矩阵积 w1 = A·ẑ（按行 ExpandA on-the-fly）
    for (int i = 0; i < kL; ++i) {
        CopyGmToLocal(poly, yGm + i * kN);
        NttInPlace(ops, poly);
        CopyLocalToGm(zGm + i * kN, poly);
    }

    for (int row = 0; row < kK; ++row) {
        int32_t aPoly[kN];
        int32_t acc[kN];
        for (int c = 0; c < kN; ++c) {
            acc[c] = 0;
        }
        for (int jj = 0; jj < kL; ++jj) {
            int32_t zHat[kN];
            if (useAMat) {
                CopyGmToLocal(aPoly, AMatSlot(ws, row, jj));
            } else {
                const uint16_t aNonce = static_cast<uint16_t>((row << 8) + jj);
                PolyUniform(aPoly, rho, aNonce);
            }
            CopyGmToLocal(zHat, zGm + jj * kN);
            for (int c = 0; c < kN; ++c) {
                int32_t prod =
                    MontgomeryReduce(static_cast<int64_t>(aPoly[c]) * static_cast<int64_t>(zHat[c]));
                acc[c] = acc[c] + prod;
            }
        }
        {
            int32_t w0Local[kN];
            // 950PR：向量 MlDsaDecompose（Wire V2 InttPreReduce32CaddqDecompose）系统性错；
            // 非 KEM Fix-D1 冷路径（warm-up / RUN_ITERS=2 仍 FAIL；仅换本出口→标量即 PASS）。
            // Gather-INTT（Reduce32ThenInvNtt）保留；Caddq+Decompose 走标量。
            // InttAddReduce32 / InttSubFromReduce32 / InttPostReduce32 已证实可保留。
            Reduce32ThenInvNtt(ops, acc);
            for (int c = 0; c < kN; ++c) {
                int32_t a0;
                int32_t a1 = Decompose(&a0, Caddq(acc[c]));
                acc[c] = a1;
                w0Local[c] = a0;
            }
            CopyLocalToGm(w1Gm + row * kN, acc);
            CopyLocalToGm(w0Gm + row * kN, w0Local);
        }
    }

    // Pack w1 → 本地；H(mu‖w1packed) → c̃。禁把 sig GM 当 w1 临时区（MULTI_INST 标量写会丢）。
    uint8_t w1packed[kK * kPolyW1PackedBytes];
    for (int i = 0; i < kK; ++i) {
        CopyGmToLocal(poly, w1Gm + i * kN);
        PolyW1Pack(w1packed + i * kPolyW1PackedBytes, poly);
    }
    alignas(4) uint8_t sigLocal[kSigBytesAligned];
    for (int i = 0; i < kSigBytesAligned; ++i) {
        sigLocal[i] = 0;
    }
    {
        ShakeState st;
        Shake256Init(st);
        ShakeAbsorb(st, mu, kCrhBytes);
        ShakeAbsorb(st, w1packed, static_cast<uint32_t>(kK * kPolyW1PackedBytes));
        ShakeFinalize(st);
        uint8_t ctilde[kCtildeBytes];
        ShakeSqueeze(st, ctilde, kCtildeBytes);
        for (int i = 0; i < kCtildeBytes; ++i) {
            sigLocal[i] = ctilde[i];
        }
        PolyChallenge(cp, ctilde);
        NttInPlace(ops, cp);
    }

    // z = y + InvNTT(ĉ ⊙ ŝ1)；范数检查
    for (int i = 0; i < kL; ++i) {
        int32_t s1Hat[kN];
        int32_t yLocal[kN];
        CopyGmToLocal(s1Hat, s1Gm + i * kN);
        PolyPointwiseMontgomery(poly, cp, s1Hat);
        CopyGmToLocal(yLocal, yGm + i * kN);
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
        ops.fwd->InttAddReduce32(poly, poly, yLocal);
#else
        InvNttToMont(ops, poly);
        for (int c = 0; c < kN; ++c) {
            poly[c] = Reduce32(poly[c] + yLocal[c]);
        }
#endif
        if (PolyChkNorm(poly, kGamma1 - kBeta)) {
            prof[kProfRejZ] = prof[kProfRejZ] + 1;
            goto rej;
        }
        CopyLocalToGm(zGm + i * kN, poly);
    }

    // w0 ← w0 − InvNTT(ĉ ⊙ ŝ2)；范数检查
    for (int i = 0; i < kK; ++i) {
        int32_t s2Hat[kN];
        int32_t w0Local[kN];
        CopyGmToLocal(s2Hat, s2Gm + i * kN);
        PolyPointwiseMontgomery(poly, cp, s2Hat);
        CopyGmToLocal(w0Local, w0Gm + i * kN);
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
        ops.fwd->InttSubFromReduce32(w0Local, w0Local, poly);
#else
        InvNttToMont(ops, poly);
        for (int c = 0; c < kN; ++c) {
            w0Local[c] = Reduce32(w0Local[c] - poly[c]);
        }
#endif
        if (PolyChkNorm(w0Local, kGamma2 - kBeta)) {
            prof[kProfRejW0] = prof[kProfRejW0] + 1;
            goto rej;
        }
        CopyLocalToGm(w0Gm + i * kN, w0Local);
    }

    // h ← InvNTT(ĉ ⊙ t̂0)；范数 ≤ γ₂；再 w0+=h；MakeHint
    {
        unsigned nHints = 0;
        for (int i = 0; i < kK; ++i) {
            int32_t t0Hat[kN];
            int32_t w0Local[kN];
            int32_t w1Local[kN];
            int32_t hLocal[kN];
            CopyGmToLocal(t0Hat, t0Gm + i * kN);
            PolyPointwiseMontgomery(poly, cp, t0Hat);
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
            ops.fwd->InttPostReduce32(poly);
#else
            InvNttToMont(ops, poly);
            for (int c = 0; c < kN; ++c) {
                poly[c] = Reduce32(poly[c]);
            }
#endif
            if (PolyChkNorm(poly, kGamma2)) {
                prof[kProfRejCt0] = prof[kProfRejCt0] + 1;
                goto rej;
            }
            CopyGmToLocal(w0Local, w0Gm + i * kN);
            CopyGmToLocal(w1Local, w1Gm + i * kN);
            for (int c = 0; c < kN; ++c) {
                w0Local[c] = w0Local[c] + poly[c];
                unsigned hint = MakeHint(w0Local[c], w1Local[c]);
                hLocal[c] = static_cast<int32_t>(hint);
                nHints += hint;
            }
            CopyLocalToGm(hGm + i * kN, hLocal);
        }
        if (nHints > static_cast<unsigned>(kOmega)) {
            prof[kProfRejHint] = prof[kProfRejHint] + 1;
            goto rej;
        }
    }

    PackSig(sigLocal, zGm, hGm);
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    ops.fwd->CopyWordsToGm(sigGm, reinterpret_cast<const int32_t *>(sigLocal),
                           kSigBytesAligned / 4);
#else
    for (int i = 0; i < kSigBytes; ++i) {
        sig[i] = sigLocal[i];
    }
#endif
    prof[kProfRounds] = static_cast<int32_t>(nonce);
}

/** 基线：现场 ExpandA。 */
__aicore__ inline void SignInternal(GM_ADDR skGm, GM_ADDR msgGm, GM_ADDR rndGm, GM_ADDR sigGm,
                                    GM_ADDR wsGm, uint32_t mlen, SignNttOps &ops)
{
    SignInternalEx(skGm, msgGm, rndGm, sigGm, wsGm, mlen, ops, false, false);
}

/** Body：读 Prep/Â-shard 结果，拒签环内用 GM Â。 */
__aicore__ inline void SignBodyFromAMat(GM_ADDR skGm, GM_ADDR msgGm, GM_ADDR rndGm, GM_ADDR sigGm,
                                        GM_ADDR wsGm, uint32_t mlen, SignNttOps &ops)
{
    SignInternalEx(skGm, msgGm, rndGm, sigGm, wsGm, mlen, ops, true, true);
}

} // namespace mldsa44_sign_device
