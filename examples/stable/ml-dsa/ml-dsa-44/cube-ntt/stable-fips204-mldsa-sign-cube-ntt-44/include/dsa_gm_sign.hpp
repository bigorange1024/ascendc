/**
 * @file dsa_gm_sign.hpp
 * @brief ML-DSA-44 Sign_internal 设备 GM 标量阶段（cube-ntt 路线）。
 *
 * 逻辑对齐 aiv sign-device-44 的标量路径；NTT/INTT **不在此文件**，
 * 由 `sig_fused_1` 的 CubeNtt + fwd/inv LUT 批处理承担。
 * γ₂=/88 Decompose；POLYZ=576；禁 aiv-ntt / SIGN_NTT_AIV。
 *
 * 栈约束（SIM bisheng AIV 限 32KiB）：相位入口一律 noinline，热 poly 走 GM
 * kWsTmp* / 既有向量槽，避免全部 inline 进 sig_fused_1 叠帧超限。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "shake_inc.hpp"

#include <cstdint>

namespace mldsa44_cube_sign {

/* inline = ODR/弱符号（AIC+AIV device.o 合并不撞）；noinline = 禁实际内联叠帧 */
#ifndef ASCENDC_NOINLINE
#define ASCENDC_NOINLINE inline __attribute__((noinline))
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

/** ExpandA 单列 → GM（内部仅小栈；输出写 dstGm）。 */
__aicore__ ASCENDC_NOINLINE void PolyUniformGm(__gm__ int32_t *dstGm, const uint8_t rho[32],
                                               uint16_t nonce)
{
    uint8_t ext[34];
    for (int i = 0; i < 32; ++i) {
        ext[i] = rho[i];
    }
    ext[32] = static_cast<uint8_t>(nonce & 0xffU);
    ext[33] = static_cast<uint8_t>(nonce >> 8);

    ShakeState st;
    Shake128InitAbsorb(st, ext, 34);

    // 分块 rej：每次最多填满剩余；用小栈缓冲再落 GM
    int32_t chunk[64];
    unsigned ctr = 0;
    uint8_t buf[kShake128Rate];
    while (ctr < static_cast<unsigned>(kN)) {
        ShakeSqueeze(st, buf, kShake128Rate);
        const unsigned want = static_cast<unsigned>(kN) - ctr;
        const unsigned nTake = want < 64U ? want : 64U;
        const unsigned got = RejUniform(chunk, nTake, buf, kShake128Rate);
        for (unsigned i = 0; i < got; ++i) {
            dstGm[ctr + i] = chunk[i];
        }
        ctr += got;
    }
}

/** η=2 polyeta_unpack → 直接写 GM。 */
__aicore__ inline void PolyEtaUnpackGm(__gm__ int32_t *r, const __gm__ uint8_t *a)
{
    for (int i = 0; i < kN / 8; ++i) {
        uint8_t b0 = a[3 * i + 0];
        uint8_t b1 = a[3 * i + 1];
        uint8_t b2 = a[3 * i + 2];
        int32_t t0 = (b0 >> 0) & 7;
        int32_t t1 = (b0 >> 3) & 7;
        int32_t t2 = ((b0 >> 6) | (b1 << 2)) & 7;
        int32_t t3 = (b1 >> 1) & 7;
        int32_t t4 = (b1 >> 4) & 7;
        int32_t t5 = ((b1 >> 7) | (b2 << 1)) & 7;
        int32_t t6 = (b2 >> 2) & 7;
        int32_t t7 = (b2 >> 5) & 7;
        r[8 * i + 0] = kEta - t0;
        r[8 * i + 1] = kEta - t1;
        r[8 * i + 2] = kEta - t2;
        r[8 * i + 3] = kEta - t3;
        r[8 * i + 4] = kEta - t4;
        r[8 * i + 5] = kEta - t5;
        r[8 * i + 6] = kEta - t6;
        r[8 * i + 7] = kEta - t7;
    }
}

/** polyt0_unpack（D=13）→ GM。 */
__aicore__ inline void PolyT0UnpackGm(__gm__ int32_t *r, const __gm__ uint8_t *a)
{
    const int32_t half = 1 << (kD - 1);
    for (int i = 0; i < kN / 8; ++i) {
        int32_t v0 = a[13 * i + 0];
        v0 |= static_cast<int32_t>(a[13 * i + 1]) << 8;
        v0 &= 0x1FFF;

        int32_t v1 = a[13 * i + 1] >> 5;
        v1 |= static_cast<int32_t>(a[13 * i + 2]) << 3;
        v1 |= static_cast<int32_t>(a[13 * i + 3]) << 11;
        v1 &= 0x1FFF;

        int32_t v2 = a[13 * i + 3] >> 2;
        v2 |= static_cast<int32_t>(a[13 * i + 4]) << 6;
        v2 &= 0x1FFF;

        int32_t v3 = a[13 * i + 4] >> 7;
        v3 |= static_cast<int32_t>(a[13 * i + 5]) << 1;
        v3 |= static_cast<int32_t>(a[13 * i + 6]) << 9;
        v3 &= 0x1FFF;

        int32_t v4 = a[13 * i + 6] >> 4;
        v4 |= static_cast<int32_t>(a[13 * i + 7]) << 4;
        v4 |= static_cast<int32_t>(a[13 * i + 8]) << 12;
        v4 &= 0x1FFF;

        int32_t v5 = a[13 * i + 8] >> 1;
        v5 |= static_cast<int32_t>(a[13 * i + 9]) << 7;
        v5 &= 0x1FFF;

        int32_t v6 = a[13 * i + 9] >> 6;
        v6 |= static_cast<int32_t>(a[13 * i + 10]) << 2;
        v6 |= static_cast<int32_t>(a[13 * i + 11]) << 10;
        v6 &= 0x1FFF;

        int32_t v7 = a[13 * i + 11] >> 3;
        v7 |= static_cast<int32_t>(a[13 * i + 12]) << 5;
        v7 &= 0x1FFF;

        r[8 * i + 0] = half - v0;
        r[8 * i + 1] = half - v1;
        r[8 * i + 2] = half - v2;
        r[8 * i + 3] = half - v3;
        r[8 * i + 4] = half - v4;
        r[8 * i + 5] = half - v5;
        r[8 * i + 6] = half - v6;
        r[8 * i + 7] = half - v7;
    }
}

/** UnpackSk → 系数域 + μ/ρ'（noinline；无大栈 poly）。 */
__aicore__ ASCENDC_NOINLINE void SignUnpackSkAndMu(GM_ADDR skGm, GM_ADDR msgGm, GM_ADDR rndGm,
                                                   GM_ADDR wsGm, uint32_t mlen)
{
    __gm__ uint8_t *sk = reinterpret_cast<__gm__ uint8_t *>(skGm);
    __gm__ uint8_t *msg = reinterpret_cast<__gm__ uint8_t *>(msgGm);
    __gm__ uint8_t *rnd = reinterpret_cast<__gm__ uint8_t *>(rndGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);

    __gm__ int32_t *s1Gm = ws + kWsS1;
    __gm__ int32_t *s2Gm = ws + kWsS2;
    __gm__ int32_t *t0Gm = ws + kWsT0;

    for (int i = 0; i < kSeedBytes; ++i) {
        wsBytes[kWsRhoOff + i] = sk[i];
    }
    sk += kSeedBytes;
    for (int i = 0; i < kSeedBytes; ++i) {
        wsBytes[kWsKeyOff + i] = sk[i];
    }
    sk += kSeedBytes;
    for (int i = 0; i < kTrBytes; ++i) {
        wsBytes[kWsTrOff + i] = sk[i];
    }
    sk += kTrBytes;

    for (int i = 0; i < kL; ++i) {
        PolyEtaUnpackGm(s1Gm + i * kN, sk + i * kPolyEtaPackedBytes);
    }
    sk += kL * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        PolyEtaUnpackGm(s2Gm + i * kN, sk + i * kPolyEtaPackedBytes);
    }
    sk += kK * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        PolyT0UnpackGm(t0Gm + i * kN, sk + i * kPolyT0PackedBytes);
    }

    uint8_t tr[kTrBytes];
    for (int i = 0; i < kTrBytes; ++i) {
        tr[i] = wsBytes[kWsTrOff + i];
    }
    uint8_t mu[kCrhBytes];
    {
        ShakeState st;
        Shake256Init(st);
        ShakeAbsorb(st, tr, kTrBytes);
        ShakeAbsorbGm(st, msg, mlen);
        ShakeFinalize(st);
        ShakeSqueeze(st, mu, kCrhBytes);
    }
    for (int i = 0; i < kCrhBytes; ++i) {
        wsBytes[kWsMuOff + i] = mu[i];
    }

    uint8_t key[kSeedBytes];
    for (int i = 0; i < kSeedBytes; ++i) {
        key[i] = wsBytes[kWsKeyOff + i];
    }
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
    for (int i = 0; i < kCrhBytes; ++i) {
        wsBytes[kWsRhoPrimeOff + i] = rhoprime[i];
    }
    ws[kWsNonce] = 0;
    ws[kWsCtrl] = 0;
}

/** polyz_unpack：γ₁=2¹⁷ · 9B×64 → GM。 */
__aicore__ inline void PolyZUnpackGm(__gm__ int32_t *r, const uint8_t *a)
{
    for (int i = 0; i < kN / 4; ++i) {
        int32_t r0 = a[9 * i + 0];
        r0 |= static_cast<int32_t>(a[9 * i + 1]) << 8;
        r0 |= static_cast<int32_t>(a[9 * i + 2]) << 16;
        r0 &= 0x3FFFF;

        int32_t r1 = a[9 * i + 2] >> 2;
        r1 |= static_cast<int32_t>(a[9 * i + 3]) << 6;
        r1 |= static_cast<int32_t>(a[9 * i + 4]) << 14;
        r1 &= 0x3FFFF;

        int32_t r2 = a[9 * i + 4] >> 4;
        r2 |= static_cast<int32_t>(a[9 * i + 5]) << 4;
        r2 |= static_cast<int32_t>(a[9 * i + 6]) << 12;
        r2 &= 0x3FFFF;

        int32_t r3 = a[9 * i + 6] >> 6;
        r3 |= static_cast<int32_t>(a[9 * i + 7]) << 2;
        r3 |= static_cast<int32_t>(a[9 * i + 8]) << 10;
        r3 &= 0x3FFFF;

        r[4 * i + 0] = kGamma1 - r0;
        r[4 * i + 1] = kGamma1 - r1;
        r[4 * i + 2] = kGamma1 - r2;
        r[4 * i + 3] = kGamma1 - r3;
    }
}

/** ExpandMask 单 poly → GM。 */
__aicore__ ASCENDC_NOINLINE void PolyUniformGamma1Gm(__gm__ int32_t *dstGm, const uint8_t seed[64],
                                                     uint16_t nonce)
{
    uint8_t ext[66];
    for (int i = 0; i < 64; ++i) {
        ext[i] = seed[i];
    }
    ext[64] = static_cast<uint8_t>(nonce & 0xffU);
    ext[65] = static_cast<uint8_t>(nonce >> 8);

    ShakeState st;
    Shake256InitAbsorb(st, ext, 66);

    // POLYZ packed = 576B；noinline 本函数自持小帧，不叠进 sig_fused_1。
    uint8_t packed[kPolyZPackedBytes];
    unsigned out = 0;
    uint8_t block[kShake256Rate];
    while (out < static_cast<unsigned>(kPolyZPackedBytes)) {
        ShakeSqueeze(st, block, kShake256Rate);
        unsigned take = static_cast<unsigned>(kPolyZPackedBytes) - out;
        if (take > kShake256Rate) {
            take = kShake256Rate;
        }
        for (unsigned i = 0; i < take; ++i) {
            packed[out + i] = block[i];
        }
        out += take;
    }
    PolyZUnpackGm(dstGm, packed);
}

__aicore__ ASCENDC_NOINLINE void SignExpandMaskY(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *yGm = ws + kWsY;

    uint8_t rhoprime[kCrhBytes];
    for (int i = 0; i < kCrhBytes; ++i) {
        rhoprime[i] = wsBytes[kWsRhoPrimeOff + i];
    }
    const uint16_t kappa = static_cast<uint16_t>(ws[kWsNonce]);
    ws[kWsNonce] = static_cast<int32_t>(kappa + 1);

    for (int i = 0; i < kL; ++i) {
        PolyUniformGamma1Gm(yGm + i * kN, rhoprime, static_cast<uint16_t>(kL * kappa + i));
    }
}

/**
 * 拒采环外 ExpandA：Â[row][jj] → kWsA（行主序 poly）。
 * ρ 来自 sk，全程不变；SIM 上每轮重 SHAKE 会把 3600s 预算打爆。
 * 现行 fuse：Host 预填 A_expand.bin，设备侧不再调用本函数（见 ntt.cpp）。
 */
__aicore__ ASCENDC_NOINLINE void SignExpandA(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *aGm = ws + kWsA;
    uint8_t rho[32];
    for (int i = 0; i < 32; ++i) {
        rho[i] = wsBytes[kWsRhoOff + i];
    }
    for (int row = 0; row < kK; ++row) {
        for (int jj = 0; jj < kL; ++jj) {
            const uint16_t aNonce = static_cast<uint16_t>((row << 8) + jj);
            PolyUniformGm(aGm + (row * kL + jj) * kN, rho, aNonce);
        }
    }
}

/**
 * A·ẑ → acc（Reduce32）；读已缓存 kWsA，累加写 kWsAcc。
 * 无 int32[256]×3 栈叠放。
 */
__aicore__ ASCENDC_NOINLINE void SignMatvecReduce(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *zHatGm = ws + kWsZ;
    __gm__ int32_t *accGm = ws + kWsAcc;
    __gm__ int32_t *aGm = ws + kWsA;

    for (int row = 0; row < kK; ++row) {
        __gm__ int32_t *accRow = accGm + row * kN;
        for (int c = 0; c < kN; ++c) {
            accRow[c] = 0;
        }
        for (int jj = 0; jj < kL; ++jj) {
            __gm__ int32_t *aPoly = aGm + (row * kL + jj) * kN;
            __gm__ int32_t *zHat = zHatGm + jj * kN;
            for (int c = 0; c < kN; ++c) {
                int32_t prod = MontgomeryReduce(static_cast<int64_t>(aPoly[c]) *
                                               static_cast<int64_t>(zHat[c]));
                accRow[c] = accRow[c] + prod;
            }
        }
        for (int c = 0; c < kN; ++c) {
            accRow[c] = Reduce32(accRow[c]);
        }
    }
}

/** SampleInBall → GM（c 写 dstGm）。 */
__aicore__ ASCENDC_NOINLINE void PolyChallengeGm(__gm__ int32_t *cGm, const uint8_t seed[/*kCtildeBytes*/])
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
        cGm[i] = 0;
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
        cGm[i] = cGm[b];
        cGm[b] = 1 - 2 * static_cast<int32_t>(signs & 1u);
        signs >>= 1;
    }
}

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

__aicore__ inline int PolyChkNormGm(const __gm__ int32_t *a, int32_t B)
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

/** polyw1_pack：从 GM a1 打包到本地。 */
__aicore__ inline void PolyW1PackLocal(uint8_t *r, const __gm__ int32_t *a)
{
    for (int i = 0; i < kN / 4; ++i) {
        r[3 * i + 0] = static_cast<uint8_t>(a[4 * i + 0] | (a[4 * i + 1] << 6));
        r[3 * i + 1] = static_cast<uint8_t>((a[4 * i + 1] >> 2) | (a[4 * i + 2] << 4));
        r[3 * i + 2] = static_cast<uint8_t>((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 2));
    }
}

/** polyz_pack：从 GM 打包到本地。 */
__aicore__ inline void PolyZPackLocal(uint8_t *r, const __gm__ int32_t *a)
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

/** 本地字节块 → GM（32B 对齐 DataCopy；禁标量 __gm__ uint8）。 */
__aicore__ inline void CopyAlignedBytesToGm(GM_ADDR dstGm, const uint8_t *src, int nBytesAligned)
{
    const int nWords = nBytesAligned / static_cast<int>(sizeof(int32_t));
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    constexpr int kCapBytes = 1024;
    pipe.InitBuffer(buf, kCapBytes);
    AscendC::LocalTensor<int32_t> ub = buf.Get<int32_t>();
    constexpr int kCapWords = kCapBytes / static_cast<int>(sizeof(int32_t));
    int off = 0;
    while (off < nWords) {
        int n = nWords - off;
        if (n > kCapWords) {
            n = kCapWords;
        }
        const int32_t *srcW = reinterpret_cast<const int32_t *>(src) + off;
        for (int i = 0; i < n; ++i) {
            ub.SetValue(i, srcW[i]);
        }
        AscendC::GlobalTensor<int32_t> gt;
        gt.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(dstGm) + off, n);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(gt, ub, n);
        AscendC::PipeBarrier<PIPE_ALL>();
        off += n;
    }
}

/**
 * PackSig：σ = c̃ ‖ z ‖ h 装本地再 DataCopy。
 * c̃ 已在 sigLocal[0..31]；禁把 sig GM 当 w1 临时区。
 */
__aicore__ ASCENDC_NOINLINE void PackSigLocal(uint8_t *sigLocal, GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *zGm = ws + kWsZ;
    __gm__ int32_t *hGm = ws + kWsH;

    uint8_t *p = sigLocal + kCtildeBytes;
    for (int i = 0; i < kL; ++i) {
        PolyZPackLocal(p + i * kPolyZPackedBytes, zGm + i * kN);
    }
    p += kL * kPolyZPackedBytes;

    for (int i = 0; i < kPolyHPackedBytes; ++i) {
        p[i] = 0;
    }
    unsigned kHint = 0;
    for (int i = 0; i < kK; ++i) {
        __gm__ int32_t *hPoly = hGm + i * kN;
        for (int j = 0; j < kN; ++j) {
            if (hPoly[j] != 0) {
                p[kHint++] = static_cast<uint8_t>(j);
            }
        }
        p[kOmega + i] = static_cast<uint8_t>(kHint);
    }
}

__aicore__ inline void PolyPointwiseMontgomeryGm(__gm__ int32_t *c, const __gm__ int32_t *a,
                                                 const __gm__ int32_t *b)
{
    for (int i = 0; i < kN; ++i) {
        c[i] = MontgomeryReduce(static_cast<int64_t>(a[i]) * static_cast<int64_t>(b[i]));
    }
}

/**
 * Decompose/88 + H + SampleInBall。
 * w1packed / c̃ 走本地；c̃ 暂存 sigLocal[0..31]，最终 Pack 后 DataCopy 落盘。
 */
__aicore__ ASCENDC_NOINLINE void SignDecomposeChallenge(uint8_t *sigLocal, GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *accGm = ws + kWsAcc;
    __gm__ int32_t *w1Gm = ws + kWsW1;
    __gm__ int32_t *w0Gm = ws + kWsW0;
    __gm__ int32_t *cGm = ws + kWsC;

    for (int row = 0; row < kK; ++row) {
        __gm__ int32_t *acc = accGm + row * kN;
        __gm__ int32_t *w1 = w1Gm + row * kN;
        __gm__ int32_t *w0 = w0Gm + row * kN;
        for (int c = 0; c < kN; ++c) {
            int32_t a0;
            int32_t a1 = Decompose(&a0, Caddq(acc[c]));
            w1[c] = a1;
            w0[c] = a0;
        }
    }

    uint8_t w1packed[kK * kPolyW1PackedBytes];
    for (int i = 0; i < kK; ++i) {
        PolyW1PackLocal(w1packed + i * kPolyW1PackedBytes, w1Gm + i * kN);
    }

    uint8_t mu[kCrhBytes];
    for (int i = 0; i < kCrhBytes; ++i) {
        mu[i] = wsBytes[kWsMuOff + i];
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
        PolyChallengeGm(cGm, ctilde);
    }
}

__aicore__ ASCENDC_NOINLINE void SignPointwiseCs1(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *cGm = ws + kWsC;
    __gm__ int32_t *s1Gm = ws + kWsS1;
    __gm__ int32_t *bufGm = ws + kWsBuf;
    for (int i = 0; i < kL; ++i) {
        PolyPointwiseMontgomeryGm(bufGm + i * kN, cGm, s1Gm + i * kN);
    }
}

__aicore__ ASCENDC_NOINLINE int SignFinishZ(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *bufGm = ws + kWsBuf;
    __gm__ int32_t *yGm = ws + kWsY;
    __gm__ int32_t *zGm = ws + kWsZ;
    for (int i = 0; i < kL; ++i) {
        __gm__ int32_t *poly = bufGm + i * kN;
        __gm__ int32_t *y = yGm + i * kN;
        __gm__ int32_t *z = zGm + i * kN;
        for (int c = 0; c < kN; ++c) {
            z[c] = Reduce32(poly[c] + y[c]);
        }
        if (PolyChkNormGm(z, kGamma1 - kBeta)) {
            ws[kWsCtrl] = 1;
            return 1;
        }
    }
    ws[kWsCtrl] = 0;
    return 0;
}

__aicore__ ASCENDC_NOINLINE void SignPointwiseCs2(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *cGm = ws + kWsC;
    __gm__ int32_t *s2Gm = ws + kWsS2;
    __gm__ int32_t *bufGm = ws + kWsBuf;
    for (int i = 0; i < kK; ++i) {
        PolyPointwiseMontgomeryGm(bufGm + i * kN, cGm, s2Gm + i * kN);
    }
}

__aicore__ ASCENDC_NOINLINE int SignFinishW0(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *bufGm = ws + kWsBuf;
    __gm__ int32_t *w0Gm = ws + kWsW0;
    for (int i = 0; i < kK; ++i) {
        __gm__ int32_t *poly = bufGm + i * kN;
        __gm__ int32_t *w0 = w0Gm + i * kN;
        for (int c = 0; c < kN; ++c) {
            w0[c] = Reduce32(w0[c] - poly[c]);
        }
        if (PolyChkNormGm(w0, kGamma2 - kBeta)) {
            ws[kWsCtrl] = 1;
            return 1;
        }
    }
    ws[kWsCtrl] = 0;
    return 0;
}

__aicore__ ASCENDC_NOINLINE void SignPointwiseCt0(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *cGm = ws + kWsC;
    __gm__ int32_t *t0Gm = ws + kWsT0;
    __gm__ int32_t *bufGm = ws + kWsBuf;
    for (int i = 0; i < kK; ++i) {
        PolyPointwiseMontgomeryGm(bufGm + i * kN, cGm, t0Gm + i * kN);
    }
}

__aicore__ ASCENDC_NOINLINE int SignFinishHintPack(GM_ADDR sigGm, uint8_t *sigLocal, GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *bufGm = ws + kWsBuf;
    __gm__ int32_t *w0Gm = ws + kWsW0;
    __gm__ int32_t *w1Gm = ws + kWsW1;
    __gm__ int32_t *hGm = ws + kWsH;

    unsigned nHints = 0;
    for (int i = 0; i < kK; ++i) {
        __gm__ int32_t *poly = bufGm + i * kN;
        __gm__ int32_t *w0 = w0Gm + i * kN;
        __gm__ int32_t *w1 = w1Gm + i * kN;
        __gm__ int32_t *h = hGm + i * kN;
        for (int c = 0; c < kN; ++c) {
            poly[c] = Reduce32(poly[c]);
        }
        if (PolyChkNormGm(poly, kGamma2)) {
            ws[kWsCtrl] = 1;
            return 1;
        }
        for (int c = 0; c < kN; ++c) {
            const int32_t a0 = w0[c] + poly[c];
            unsigned hint = MakeHint(a0, w1[c]);
            h[c] = static_cast<int32_t>(hint);
            nHints += hint;
        }
    }
    if (nHints > static_cast<unsigned>(kOmega)) {
        ws[kWsCtrl] = 1;
        return 1;
    }
    for (int i = kCtildeBytes; i < kSigBytesAligned; ++i) {
        sigLocal[i] = 0;
    }
    PackSigLocal(sigLocal, wsGm);
    CopyAlignedBytesToGm(sigGm, sigLocal, kSigBytesAligned);
    ws[kWsCtrl] = 0;
    return 0;
}

} // namespace mldsa44_cube_sign
