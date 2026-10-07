/**
 * @file dsa_gm_helpers.hpp
 * @brief ML-DSA-44 KeyGen_internal 设备 GM workspace（cube-ntt 多 launch AIV 阶段）。
 *
 * 对齐 pqcrystals mldsa-87_ref。热路径多项式在本地 int32[256]；
 * 持久向量经显式拷进出 GM。NTT/INTT 由 Host Cube 换 LUT；本头文件无 aiv-ntt。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "shake_inc.hpp"

#include <cstdint>

namespace mldsa44_cube {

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



/** 矩阵累加后：向量 Reduce32 ⊕ Gather-INTT（融 f）。 */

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

__aicore__ inline void PolyEtaPack(uint8_t *r, const int32_t a[kN])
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

__aicore__ inline void PolyT1Pack(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        r[5 * i + 0] = static_cast<uint8_t>(a[4 * i + 0] >> 0);
        r[5 * i + 1] = static_cast<uint8_t>((a[4 * i + 0] >> 8) | (a[4 * i + 1] << 2));
        r[5 * i + 2] = static_cast<uint8_t>((a[4 * i + 1] >> 6) | (a[4 * i + 2] << 4));
        r[5 * i + 3] = static_cast<uint8_t>((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 6));
        r[5 * i + 4] = static_cast<uint8_t>(a[4 * i + 3] >> 2);
    }
}

__aicore__ inline void PolyT0Pack(uint8_t *r, const int32_t a[kN])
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

/** 本地对齐字节块 → GM（UB DataCopy；禁依赖标量 __gm__ uint8 可见性）。 */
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

} // namespace mldsa44_cube
