/**
 * @file dsa_gm_verify.hpp
 * @brief ML-DSA-44 Verify_internal 设备 GM 标量阶段（cube-ntt 路线）。
 *
 * 逻辑对齐 aiv verify-device-44；NTT/INTT **不在此文件**，
 * 由 `ver_fused_1` 的 CubeNtt + fwd/inv LUT 批处理承担。
 * γ₂=/88 UseHint；POLYZ=576；禁 aiv-ntt。
 *
 * 栈约束（SIM bisheng AIV 限 32KiB）：相位入口一律 noinline，热 poly 走 GM
 * kWsTmp* / 既有向量槽，避免全部 inline 进 ver_fused_1 叠帧超限。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "shake_inc.hpp"

#include <cstdint>

namespace mldsa44_cube_verify {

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

/**
 * 写 ok 状态到 32B 对齐槽（UB→GM DataCopy）；Host 落盘压成 4B LE/实例。
 * 0=accept，1=reject。禁标量 `__gm__ uint8` 写（MULTI_INST/NPU 丢字节）。
 */
__aicore__ inline void WriteOk(__gm__ uint8_t *okGm, uint32_t code)
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kOkBytesAligned);
    AscendC::LocalTensor<int32_t> ub = buf.Get<int32_t>();
    constexpr int kWords = kOkBytesAligned / static_cast<int>(sizeof(int32_t)); // 8
    for (int i = 0; i < kWords; ++i) {
        ub.SetValue(i, 0);
    }
    ub.SetValue(0, static_cast<int32_t>(code));
    AscendC::GlobalTensor<int32_t> gt;
    gt.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(okGm), kWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, ub, kWords);
    AscendC::PipeBarrier<PIPE_ALL>();
}

/** polyt1_unpack（10-bit 系数）。 */
__aicore__ inline void PolyT1Unpack(int32_t r[kN], const __gm__ uint8_t *a)
{
    for (int i = 0; i < kN / 4; ++i) {
        r[4 * i + 0] = ((a[5 * i + 0] >> 0) | (static_cast<uint32_t>(a[5 * i + 1]) << 8)) & 0x3FF;
        r[4 * i + 1] = ((a[5 * i + 1] >> 2) | (static_cast<uint32_t>(a[5 * i + 2]) << 6)) & 0x3FF;
        r[4 * i + 2] = ((a[5 * i + 2] >> 4) | (static_cast<uint32_t>(a[5 * i + 3]) << 4)) & 0x3FF;
        r[4 * i + 3] = ((a[5 * i + 3] >> 6) | (static_cast<uint32_t>(a[5 * i + 4]) << 2)) & 0x3FF;
    }
}

/** polyz_unpack：γ₁=2¹⁷ · 9B×64（禁套用 5B×128 / γ₁=2¹⁹）。 */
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

/**
 * Decompose：γ₂=(q−1)/88；返回 a1∈[0,43]。
 * 禁硬套 /32 的 (a1*1025)>>22 &15。
 */
__aicore__ inline int32_t Decompose(int32_t *a0, int32_t a)
{
    int32_t a1 = (a + 127) >> 7;
    a1 = (a1 * 11275 + (1 << 23)) >> 24;
    a1 ^= ((43 - a1) >> 31) & a1;

    *a0 = a - a1 * kAlpha;
    *a0 -= (((kQ - 1) / 2 - *a0) >> 31) & kQ;
    return a1;
}

/**
 * UseHint：按 hint 修正高位（γ₂=/88 · a1∈[0,43]）。
 * 禁套用 /32 的 `(a1±1)&15`。
 */
__aicore__ inline int32_t UseHint(int32_t a, unsigned hint)
{
    int32_t a0;
    const int32_t a1 = Decompose(&a0, a);
    if (hint == 0u) {
        return a1;
    }
    if (a0 > 0) {
        return (a1 == kHighBitsMax) ? 0 : a1 + 1;
    }
    return (a1 == 0) ? kHighBitsMax : a1 - 1;
}

/** polyw1_pack：a1∈[0,43] → 192B（3B×64）。 */
__aicore__ inline void PolyW1PackLocal(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        r[3 * i + 0] = static_cast<uint8_t>(a[4 * i + 0] | (a[4 * i + 1] << 6));
        r[3 * i + 1] = static_cast<uint8_t>((a[4 * i + 1] >> 2) | (a[4 * i + 2] << 4));
        r[3 * i + 2] = static_cast<uint8_t>((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 2));
    }
}

/** SampleInBall / poly_challenge：τ=39 · ĉ=32；写 GM kWsC。 */
__aicore__ ASCENDC_NOINLINE void PolyChallengeGm(__gm__ int32_t *cGm, const uint8_t seed[kCtildeBytes])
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

    int32_t c[kN];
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
    for (int i = 0; i < kN; ++i) {
        cGm[i] = c[i];
    }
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

/** ExpandA 单列 → GM。 */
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

/**
 * 设备 ExpandA：Â[row][jj] → kWsA（ρ 来自 pk，VerPrep 已写入）。
 * 生产路径禁止 Host 灌 Â。
 */
__aicore__ ASCENDC_NOINLINE void VerExpandA(GM_ADDR wsGm)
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
 * Phase0 lead：UnpackPk / UnpackSig / ‖z‖∞ / μ / SampleInBall / t1<<=D。
 * @return 经 kWsCtrl：0=继续；1=早拒（malformed 或范数失败）。
 * 不写 ok.bin（由 fuse 在全核汇合后统一写）。
 */
__aicore__ ASCENDC_NOINLINE void VerPrep(GM_ADDR pkGm, GM_ADDR sigGm, GM_ADDR msgGm, GM_ADDR wsGm,
                                        uint32_t mlen)
{
    __gm__ uint8_t *pk = reinterpret_cast<__gm__ uint8_t *>(pkGm);
    __gm__ uint8_t *sig = reinterpret_cast<__gm__ uint8_t *>(sigGm);
    __gm__ uint8_t *msg = reinterpret_cast<__gm__ uint8_t *>(msgGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);

    __gm__ int32_t *zGm = ws + kWsZ;
    __gm__ int32_t *t1Gm = ws + kWsT1;
    __gm__ int32_t *hGm = ws + kWsH;
    __gm__ int32_t *cGm = ws + kWsC;
    __gm__ uint8_t *rho = wsBytes + kWsRhoOff;
    __gm__ uint8_t *mu = wsBytes + kWsMuOff;
    __gm__ uint8_t *ctilde = wsBytes + kWsCtildeOff;

    ws[kWsCtrl] = 0;

    // 1) unpack_pk → ρ + t1（系数域）
    for (int i = 0; i < kSeedBytes; ++i) {
        rho[i] = pk[i];
    }
    {
        const __gm__ uint8_t *p = pk + kSeedBytes;
        int32_t poly[kN];
        for (int i = 0; i < kK; ++i) {
            PolyT1Unpack(poly, p + i * kPolyT1PackedBytes);
            for (int c = 0; c < kN; ++c) {
                t1Gm[i * kN + c] = poly[c];
            }
        }
    }

    // 2) unpack_sig → c̃ ‖ z ‖ h；malformed → ctrl=1
    for (int i = 0; i < kCtildeBytes; ++i) {
        ctilde[i] = sig[i];
    }
    const __gm__ uint8_t *sp = sig + kCtildeBytes;
    {
        uint8_t zbuf[kPolyZPackedBytes];
        int32_t poly[kN];
        for (int i = 0; i < kL; ++i) {
            for (int b = 0; b < kPolyZPackedBytes; ++b) {
                zbuf[b] = sp[i * kPolyZPackedBytes + b];
            }
            PolyZUnpack(poly, zbuf);
            for (int c = 0; c < kN; ++c) {
                zGm[i * kN + c] = poly[c];
            }
        }
    }
    sp += kL * kPolyZPackedBytes;
    {
        uint8_t hpacked[kPolyHPackedBytes];
        for (int i = 0; i < kPolyHPackedBytes; ++i) {
            hpacked[i] = sp[i];
        }
        unsigned kHint = 0;
        int32_t hLocal[kN];
        for (int i = 0; i < kK; ++i) {
            for (int j = 0; j < kN; ++j) {
                hLocal[j] = 0;
            }
            if (hpacked[kOmega + i] < kHint ||
                hpacked[kOmega + i] > static_cast<unsigned>(kOmega)) {
                ws[kWsCtrl] = 1;
                return;
            }
            for (unsigned j = kHint; j < hpacked[kOmega + i]; ++j) {
                if (j > kHint && hpacked[j] <= hpacked[j - 1]) {
                    ws[kWsCtrl] = 1;
                    return;
                }
                hLocal[hpacked[j]] = 1;
            }
            kHint = hpacked[kOmega + i];
            for (int c = 0; c < kN; ++c) {
                hGm[i * kN + c] = hLocal[c];
            }
        }
        for (unsigned j = kHint; j < static_cast<unsigned>(kOmega); ++j) {
            if (hpacked[j] != 0) {
                ws[kWsCtrl] = 1;
                return;
            }
        }
    }

    // 3) ‖z‖∞ < γ₁−β
    {
        int32_t poly[kN];
        for (int i = 0; i < kL; ++i) {
            for (int c = 0; c < kN; ++c) {
                poly[c] = zGm[i * kN + c];
            }
            if (PolyChkNorm(poly, kGamma1 - kBeta)) {
                ws[kWsCtrl] = 1;
                return;
            }
        }
    }

    // 4) tr = H(pk, 64)；μ = H(tr ‖ M', 64)；prelen=0
    {
        uint8_t tr[kTrBytes];
        ShakeState st;
        Shake256Init(st);
        ShakeAbsorbGm(st, pk, static_cast<uint32_t>(kPublicKeyBytes));
        ShakeFinalize(st);
        ShakeSqueeze(st, tr, kTrBytes);

        Shake256Init(st);
        ShakeAbsorb(st, tr, kTrBytes);
        ShakeAbsorbGm(st, msg, mlen);
        ShakeFinalize(st);
        ShakeSqueeze(st, tr, kCrhBytes);
        for (int i = 0; i < kCrhBytes; ++i) {
            mu[i] = tr[i];
        }
    }

    // 5) c ← SampleInBall(c̃)（系数域；CubeNTT 在 fuse）
    {
        uint8_t seed[kCtildeBytes];
        for (int i = 0; i < kCtildeBytes; ++i) {
            seed[i] = ctilde[i];
        }
        PolyChallengeGm(cGm, seed);
    }

    // 6) t1 <<= D（系数域；CubeNTT 在 fuse）
    for (int i = 0; i < kK; ++i) {
        for (int c = 0; c < kN; ++c) {
            t1Gm[i * kN + c] = t1Gm[i * kN + c] << kD;
        }
    }
}

/**
 * lead：w ← Â·ẑ − ĉ⊙t̂1（Montgomery）；逐系数 Reduce32。
 * Â 由设备 VerExpandA 写入 kWsA；ẑ/ĉ/t̂1 已在 GM（CubeNTT 后）。
 */
__aicore__ ASCENDC_NOINLINE void VerMatvecAzMinusCt(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *zGm = ws + kWsZ;
    __gm__ int32_t *t1Gm = ws + kWsT1;
    __gm__ int32_t *wGm = ws + kWsW;
    __gm__ int32_t *cGm = ws + kWsC;
    __gm__ int32_t *aGm = ws + kWsA;
    __gm__ int32_t *tmp0 = ws + kWsTmp0;
    __gm__ int32_t *tmp1 = ws + kWsTmp1;

    int32_t cHat[kN];
    for (int c = 0; c < kN; ++c) {
        cHat[c] = cGm[c];
    }

    for (int row = 0; row < kK; ++row) {
        int32_t acc[kN];
        for (int c = 0; c < kN; ++c) {
            acc[c] = 0;
        }
        for (int jj = 0; jj < kL; ++jj) {
            for (int c = 0; c < kN; ++c) {
                tmp0[c] = aGm[(row * kL + jj) * kN + c];
                tmp1[c] = zGm[jj * kN + c];
            }
            for (int c = 0; c < kN; ++c) {
                const int32_t prod =
                    MontgomeryReduce(static_cast<int64_t>(tmp0[c]) * static_cast<int64_t>(tmp1[c]));
                acc[c] = acc[c] + prod;
            }
        }
        // − ĉ⊙t̂1
        for (int c = 0; c < kN; ++c) {
            tmp0[c] = t1Gm[row * kN + c];
        }
        for (int c = 0; c < kN; ++c) {
            const int32_t ct =
                MontgomeryReduce(static_cast<int64_t>(cHat[c]) * static_cast<int64_t>(tmp0[c]));
            acc[c] = Reduce32(acc[c] - ct);
        }
        for (int c = 0; c < kN; ++c) {
            wGm[row * kN + c] = acc[c];
        }
    }
}

/**
 * lead：INTT 后 UseHint/88 → w1；H(μ‖w1)≟c̃ → WriteOk。
 * @return 0=accept，1=reject（亦写 ok.bin）。
 */
__aicore__ ASCENDC_NOINLINE int VerFinishHintHash(GM_ADDR okGm, GM_ADDR wsGm)
{
    __gm__ uint8_t *ok = reinterpret_cast<__gm__ uint8_t *>(okGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *wGm = ws + kWsW;
    __gm__ int32_t *hGm = ws + kWsH;
    __gm__ uint8_t *mu = wsBytes + kWsMuOff;
    __gm__ uint8_t *ctilde = wsBytes + kWsCtildeOff;

    uint8_t w1packed[kK * kPolyW1PackedBytes];
    int32_t wLocal[kN];
    int32_t hLocal[kN];

    for (int i = 0; i < kK; ++i) {
        for (int c = 0; c < kN; ++c) {
            wLocal[c] = wGm[i * kN + c];
            hLocal[c] = hGm[i * kN + c];
        }
        for (int c = 0; c < kN; ++c) {
            const int32_t a = Caddq(wLocal[c]);
            wLocal[c] = UseHint(a, static_cast<unsigned>(hLocal[c]));
        }
        PolyW1PackLocal(w1packed + i * kPolyW1PackedBytes, wLocal);
    }

    uint8_t c2[kCtildeBytes];
    {
        uint8_t muLocal[kCrhBytes];
        for (int i = 0; i < kCrhBytes; ++i) {
            muLocal[i] = mu[i];
        }
        ShakeState st;
        Shake256Init(st);
        ShakeAbsorb(st, muLocal, kCrhBytes);
        ShakeAbsorb(st, w1packed, static_cast<uint32_t>(kK * kPolyW1PackedBytes));
        ShakeFinalize(st);
        ShakeSqueeze(st, c2, kCtildeBytes);
    }
    for (int i = 0; i < kCtildeBytes; ++i) {
        if (ctilde[i] != c2[i]) {
            WriteOk(ok, 1);
            return 1;
        }
    }
    WriteOk(ok, 0);
    return 0;
}

} // namespace mldsa44_cube_verify
