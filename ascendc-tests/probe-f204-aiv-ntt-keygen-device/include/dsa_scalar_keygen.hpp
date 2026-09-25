/**
 * @file dsa_scalar_keygen.hpp
 * @brief ML-DSA-87 KeyGen_internal 设备标量实现（1-launch AIV_ONLY bring-up）。
 *
 * 对齐 pqcrystals mldsa-87_ref。热路径多项式在 **本地 int32[256]** 上算，
 * 仅持久向量（s1/s2/t/t0/s1hat）经显式拷进出 GM——避免 SIM 上 `__gm__` 原地 RMW 错结果。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "shake_inc.hpp"
#include "zetas.hpp"

#include <cstdint>

namespace mldsa87_device {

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

__aicore__ inline int32_t Power2Round(int32_t *a0, int32_t a)
{
    int32_t a1 = (a + (1 << (kD - 1)) - 1) >> kD;
    *a0 = a - (a1 << kD);
    return a1;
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

__aicore__ inline void NttInPlace(int32_t a[kN])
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

__aicore__ inline void InvNttToMont(int32_t a[kN])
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

__aicore__ inline unsigned RejEta(int32_t *a, unsigned len, const uint8_t *buf, unsigned buflen)
{
    unsigned ctr = 0, pos = 0;
    while (ctr < len && pos < buflen) {
        uint32_t t0 = buf[pos] & 0x0FU;
        uint32_t t1 = buf[pos++] >> 4;
        if (t0 < 15U) {
            t0 = t0 - ((205U * t0) >> 10) * 5U;
            a[ctr++] = 2 - static_cast<int32_t>(t0);
        }
        if (t1 < 15U && ctr < len) {
            t1 = t1 - ((205U * t1) >> 10) * 5U;
            a[ctr++] = 2 - static_cast<int32_t>(t1);
        }
    }
    return ctr;
}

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

    uint8_t buf[kShake128Rate + 2];
    unsigned ctr = 0;
    for (int blk = 0; blk < 5 && ctr < static_cast<unsigned>(kN); ++blk) {
        ShakeSqueeze(st, buf, kShake128Rate);
        ctr += RejUniform(a + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake128Rate);
    }
    while (ctr < static_cast<unsigned>(kN)) {
        ShakeSqueeze(st, buf, kShake128Rate);
        ctr += RejUniform(a + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake128Rate);
    }
}

__aicore__ inline void PolyUniformEta(int32_t a[kN], const uint8_t rhoprime[64], uint16_t nonce)
{
    uint8_t ext[66];
    for (int i = 0; i < 64; ++i) {
        ext[i] = rhoprime[i];
    }
    ext[64] = static_cast<uint8_t>(nonce & 0xffU);
    ext[65] = static_cast<uint8_t>(nonce >> 8);

    ShakeState st;
    Shake256InitAbsorb(st, ext, 66);

    uint8_t buf[kShake256Rate];
    ShakeSqueeze(st, buf, kShake256Rate);
    unsigned ctr = RejEta(a, kN, buf, kShake256Rate);
    while (ctr < static_cast<unsigned>(kN)) {
        ShakeSqueeze(st, buf, kShake256Rate);
        ctr += RejEta(a + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake256Rate);
    }
}

__aicore__ inline void PolyEtaPack(__gm__ uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 8; ++i) {
        uint8_t t[8];
        for (int j = 0; j < 8; ++j) {
            t[j] = static_cast<uint8_t>(kEta - a[8 * i + j]);
        }
        r[3 * i + 0] = static_cast<uint8_t>((t[0] >> 0) | (t[1] << 3) | (t[2] << 6));
        r[3 * i + 1] =
            static_cast<uint8_t>((t[2] >> 2) | (t[3] << 1) | (t[4] << 4) | (t[5] << 7));
        r[3 * i + 2] = static_cast<uint8_t>((t[5] >> 1) | (t[6] << 2) | (t[7] << 5));
    }
}

__aicore__ inline void PolyT1Pack(__gm__ uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        r[5 * i + 0] = static_cast<uint8_t>(a[4 * i + 0] >> 0);
        r[5 * i + 1] = static_cast<uint8_t>((a[4 * i + 0] >> 8) | (a[4 * i + 1] << 2));
        r[5 * i + 2] = static_cast<uint8_t>((a[4 * i + 1] >> 6) | (a[4 * i + 2] << 4));
        r[5 * i + 3] = static_cast<uint8_t>((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 6));
        r[5 * i + 4] = static_cast<uint8_t>(a[4 * i + 3] >> 2);
    }
}

__aicore__ inline void PolyT0Pack(__gm__ uint8_t *r, const int32_t a[kN])
{
    const uint32_t half = 1u << (kD - 1);
    for (int i = 0; i < kN / 8; ++i) {
        uint32_t t[8];
        for (int j = 0; j < 8; ++j) {
            t[j] = half - static_cast<uint32_t>(a[8 * i + j]);
        }
        r[13 * i + 0] = static_cast<uint8_t>(t[0]);
        r[13 * i + 1] = static_cast<uint8_t>(t[0] >> 8);
        r[13 * i + 1] |= static_cast<uint8_t>(t[1] << 5);
        r[13 * i + 2] = static_cast<uint8_t>(t[1] >> 3);
        r[13 * i + 3] = static_cast<uint8_t>(t[1] >> 11);
        r[13 * i + 3] |= static_cast<uint8_t>(t[2] << 2);
        r[13 * i + 4] = static_cast<uint8_t>(t[2] >> 6);
        r[13 * i + 4] |= static_cast<uint8_t>(t[3] << 7);
        r[13 * i + 5] = static_cast<uint8_t>(t[3] >> 1);
        r[13 * i + 6] = static_cast<uint8_t>(t[3] >> 9);
        r[13 * i + 6] |= static_cast<uint8_t>(t[4] << 4);
        r[13 * i + 7] = static_cast<uint8_t>(t[4] >> 4);
        r[13 * i + 8] = static_cast<uint8_t>(t[4] >> 12);
        r[13 * i + 8] |= static_cast<uint8_t>(t[5] << 1);
        r[13 * i + 9] = static_cast<uint8_t>(t[5] >> 7);
        r[13 * i + 9] |= static_cast<uint8_t>(t[6] << 6);
        r[13 * i + 10] = static_cast<uint8_t>(t[6] >> 2);
        r[13 * i + 11] = static_cast<uint8_t>(t[6] >> 10);
        r[13 * i + 11] |= static_cast<uint8_t>(t[7] << 3);
        r[13 * i + 12] = static_cast<uint8_t>(t[7] >> 5);
    }
}

__aicore__ inline void KeyGenInternal(GM_ADDR seedGm, GM_ADDR pkGm, GM_ADDR skGm, GM_ADDR wsGm)
{
    __gm__ uint8_t *seedIn = reinterpret_cast<__gm__ uint8_t *>(seedGm);
    __gm__ uint8_t *pk = reinterpret_cast<__gm__ uint8_t *>(pkGm);
    __gm__ uint8_t *sk = reinterpret_cast<__gm__ uint8_t *>(skGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);

    __gm__ int32_t *s1 = ws + kWsS1;
    __gm__ int32_t *s2 = ws + kWsS2;
    __gm__ int32_t *tGm = ws + kWsT;
    __gm__ int32_t *t0Gm = ws + kWsT0;
    __gm__ int32_t *s1hat = ws + kWsS1Hat;

    uint8_t expandIn[34];
    for (int i = 0; i < kSeedBytes; ++i) {
        expandIn[i] = seedIn[i];
    }
    expandIn[kSeedBytes + 0] = static_cast<uint8_t>(kK);
    expandIn[kSeedBytes + 1] = static_cast<uint8_t>(kL);
    uint8_t expandOut[2 * kSeedBytes + kCrhBytes];
    Shake256OneShot(expandOut, static_cast<uint32_t>(sizeof(expandOut)), expandIn, 34);

    uint8_t rho[32];
    uint8_t rhoprime[64];
    uint8_t key[32];
    for (int i = 0; i < 32; ++i) {
        rho[i] = expandOut[i];
    }
    for (int i = 0; i < 64; ++i) {
        rhoprime[i] = expandOut[32 + i];
    }
    for (int i = 0; i < 32; ++i) {
        key[i] = expandOut[32 + 64 + i];
    }

    int32_t poly[kN];

    for (int i = 0; i < kL; ++i) {
        PolyUniformEta(poly, rhoprime, static_cast<uint16_t>(i));
        CopyLocalToGm(s1 + i * kN, poly);
    }
    for (int i = 0; i < kK; ++i) {
        PolyUniformEta(poly, rhoprime, static_cast<uint16_t>(kL + i));
        CopyLocalToGm(s2 + i * kN, poly);
    }

    for (int i = 0; i < kL; ++i) {
        CopyGmToLocal(poly, s1 + i * kN);
        NttInPlace(poly);
        CopyLocalToGm(s1hat + i * kN, poly);
    }

    for (int i = 0; i < kK; ++i) {
        int32_t aPoly[kN];
        int32_t acc[kN];
        for (int c = 0; c < kN; ++c) {
            acc[c] = 0;
        }
        for (int jj = 0; jj < kL; ++jj) {
            int32_t sHat[kN];
            const uint16_t nonce = static_cast<uint16_t>((i << 8) + jj);
            PolyUniform(aPoly, rho, nonce);
            CopyGmToLocal(sHat, s1hat + jj * kN);
            for (int c = 0; c < kN; ++c) {
                int32_t prod =
                    MontgomeryReduce(static_cast<int64_t>(aPoly[c]) * static_cast<int64_t>(sHat[c]));
                acc[c] = acc[c] + prod;
            }
        }
        for (int c = 0; c < kN; ++c) {
            acc[c] = Reduce32(acc[c]);
        }
        InvNttToMont(acc);
        {
            int32_t s2Local[kN];
            int32_t t0Local[kN];
            CopyGmToLocal(s2Local, s2 + i * kN);
            for (int c = 0; c < kN; ++c) {
                int32_t v = Caddq(acc[c] + s2Local[c]);
                int32_t a0;
                int32_t a1 = Power2Round(&a0, v);
                t0Local[c] = a0;
                acc[c] = a1; // reuse acc as t1
            }
            CopyLocalToGm(tGm + i * kN, acc);
            CopyLocalToGm(t0Gm + i * kN, t0Local);
        }
    }

    for (int i = 0; i < kSeedBytes; ++i) {
        pk[i] = rho[i];
    }
    for (int i = 0; i < kK; ++i) {
        CopyGmToLocal(poly, tGm + i * kN);
        PolyT1Pack(pk + kSeedBytes + i * kPolyT1PackedBytes, poly);
    }

    {
        ShakeState st;
        ShakeClear(st);
        st.rate = kShake256Rate;
        uint32_t off = 0;
        const uint32_t pkLen = static_cast<uint32_t>(kPublicKeyBytes);
        uint8_t block[kShake256Rate];
        while (off + kShake256Rate <= pkLen) {
            for (uint32_t bi = 0; bi < kShake256Rate; ++bi) {
                block[bi] = pk[off + bi];
            }
            XorBytes(st.a, block, kShake256Rate);
            KeccakF1600Kernel::PermuteChain(st.a);
            off += kShake256Rate;
        }
        const uint32_t rem = pkLen - off;
        for (uint32_t bi = 0; bi < rem; ++bi) {
            block[bi] = pk[off + bi];
        }
        XorBytes(st.a, block, rem);
        st.pos = rem;
        ShakeFinalize(st);
        uint8_t tr[64];
        ShakeSqueeze(st, tr, 64);

        __gm__ uint8_t *p = sk;
        for (int i = 0; i < kSeedBytes; ++i) {
            p[i] = rho[i];
        }
        p += kSeedBytes;
        for (int i = 0; i < kSeedBytes; ++i) {
            p[i] = key[i];
        }
        p += kSeedBytes;
        for (int i = 0; i < kTrBytes; ++i) {
            p[i] = tr[i];
        }
        p += kTrBytes;
        for (int i = 0; i < kL; ++i) {
            CopyGmToLocal(poly, s1 + i * kN);
            PolyEtaPack(p + i * kPolyEtaPackedBytes, poly);
        }
        p += kL * kPolyEtaPackedBytes;
        for (int i = 0; i < kK; ++i) {
            CopyGmToLocal(poly, s2 + i * kN);
            PolyEtaPack(p + i * kPolyEtaPackedBytes, poly);
        }
        p += kK * kPolyEtaPackedBytes;
        for (int i = 0; i < kK; ++i) {
            CopyGmToLocal(poly, t0Gm + i * kN);
            PolyT0Pack(p + i * kPolyT0PackedBytes, poly);
        }
    }
}

} // namespace mldsa87_device
