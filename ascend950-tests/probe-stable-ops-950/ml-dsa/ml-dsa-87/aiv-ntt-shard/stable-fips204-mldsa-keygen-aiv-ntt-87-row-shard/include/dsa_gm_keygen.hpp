/**
 * @file dsa_gm_keygen.hpp
 * @brief ML-DSA-87 KeyGen_internal 设备 GM workspace（Gather aiv-ntt 主路径）。
 *
 * 对齐 pqcrystals mldsa-87_ref。热路径多项式在本地 int32[256]；
 * 持久向量经显式拷进出 GM。NTT/INTT 走 C-DSA-AIV-NTT / C-DSA-AIV-INTT。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "shake_inc.hpp"
#include "aiv_ntt_engine.hpp"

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

/**
 * 跨 Host launch 可见的 poly 写：经 TPipe DataCopy（CopyWordsToGm）。
 * 背景：950PR 上 Prep→Â-shard/Row→Reduce 多 launch 时，标量 `__gm__` 写
 * 对后续 kernel 不可见 → pk/sk 与 golden 错位。
 * 同 launch 内标量 CopyLocalToGm 仍可用于热路径；跨 launch 落盘必须走本函数。
 */
__aicore__ inline void StorePolyToGm(KeygenNttOps &ops, __gm__ int32_t *dst, const int32_t src[kN])
{
    if (ops.ntt != nullptr) {
        ops.ntt->CopyWordsToGm(reinterpret_cast<GM_ADDR>(dst), src, kN);
        return;
    }
    CopyLocalToGm(dst, src);
}

__aicore__ inline void NttInPlace(KeygenNttOps &ops, int32_t a[kN])
{
    ops.ntt->NttPoly(a, ops.scratch);
}

__aicore__ inline void InvNttToMont(KeygenNttOps &ops, int32_t a[kN])
{
    ops.ntt->InttPoly(a, ops.scratch);
}

/** 矩阵累加后：向量 Reduce32 ⊕ Gather-INTT（融 f）。 */
__aicore__ inline void Reduce32ThenInvNtt(KeygenNttOps &ops, int32_t a[kN])
{
    ops.ntt->InttPolyPreReduce32(a, ops.scratch);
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

__aicore__ inline void PolyEtaPackLocal(uint8_t *r, const int32_t a[kN])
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

__aicore__ inline void PolyEtaPack(__gm__ uint8_t *r, const int32_t a[kN])
{
    uint8_t tmp[kPolyEtaPackedBytes];
    PolyEtaPackLocal(tmp, a);
    for (int i = 0; i < kPolyEtaPackedBytes; ++i) {
        r[i] = tmp[i];
    }
}

__aicore__ inline void PolyT1PackLocal(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        r[5 * i + 0] = static_cast<uint8_t>(a[4 * i + 0] >> 0);
        r[5 * i + 1] = static_cast<uint8_t>((a[4 * i + 0] >> 8) | (a[4 * i + 1] << 2));
        r[5 * i + 2] = static_cast<uint8_t>((a[4 * i + 1] >> 6) | (a[4 * i + 2] << 4));
        r[5 * i + 3] = static_cast<uint8_t>((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 6));
        r[5 * i + 4] = static_cast<uint8_t>(a[4 * i + 3] >> 2);
    }
}

__aicore__ inline void PolyT1Pack(__gm__ uint8_t *r, const int32_t a[kN])
{
    uint8_t tmp[kPolyT1PackedBytes];
    PolyT1PackLocal(tmp, a);
    for (int i = 0; i < kPolyT1PackedBytes; ++i) {
        r[i] = tmp[i];
    }
}

__aicore__ inline void PolyT0PackLocal(uint8_t *r, const int32_t a[kN])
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

__aicore__ inline void PolyT0Pack(__gm__ uint8_t *r, const int32_t a[kN])
{
    uint8_t tmp[kPolyT0PackedBytes];
    PolyT0PackLocal(tmp, a);
    for (int i = 0; i < kPolyT0PackedBytes; ++i) {
        r[i] = tmp[i];
    }
}

__aicore__ inline void ShakeAbsorbByte(ShakeState &st, uint8_t *block, uint32_t &blkPos, uint8_t b)
{
    block[blkPos++] = b;
    if (blkPos == kShake256Rate) {
        XorBytes(st.a, block, kShake256Rate);
        KeccakF1600Kernel::PermuteFast(st.a);
        blkPos = 0;
    }
}

/**
 * 落盘 ρ‖ρ'‖key（128B=32×int32）供后续 launch 读。
 * 950PR：禁止标量 `__gm__ uint8` 跨 launch 写；经 CopyWordsToGm。
 */
__aicore__ inline void StoreSeedMaterial(KeygenNttOps &ops, GM_ADDR wsGm, const uint8_t rho[32],
                                         const uint8_t rhoprime[64], const uint8_t key[32])
{
    constexpr int kWords = kWsSeedMatBytes / 4; // 128/4=32
    int32_t words[kWords];
    for (int w = 0; w < kWords; ++w) {
        words[w] = 0;
    }
    for (int i = 0; i < 32; ++i) {
        const int o = i;
        words[o / 4] |= static_cast<int32_t>(rho[i]) << (8 * (o % 4));
    }
    for (int i = 0; i < 64; ++i) {
        const int o = 32 + i;
        words[o / 4] |= static_cast<int32_t>(rhoprime[i]) << (8 * (o % 4));
    }
    for (int i = 0; i < 32; ++i) {
        const int o = 32 + 64 + i;
        words[o / 4] |= static_cast<int32_t>(key[i]) << (8 * (o % 4));
    }
    if (ops.ntt != nullptr) {
        ops.ntt->CopyWordsToGm(wsGm + kWsSeedMatByteOff, words, kWords);
        return;
    }
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ uint8_t *dst = wsBytes + kWsRhoByteOff;
    for (int i = 0; i < 32; ++i) {
        dst[i] = rho[i];
    }
    dst = wsBytes + kWsRhoprimeByteOff;
    for (int i = 0; i < 64; ++i) {
        dst[i] = rhoprime[i];
    }
    dst = wsBytes + kWsKeyByteOff;
    for (int i = 0; i < 32; ++i) {
        dst[i] = key[i];
    }
}

__aicore__ inline void LoadSeedMaterial(const __gm__ uint8_t *wsBytes, uint8_t rho[32],
                                        uint8_t rhoprime[64], uint8_t key[32])
{
    const __gm__ uint8_t *src = wsBytes + kWsRhoByteOff;
    for (int i = 0; i < 32; ++i) {
        rho[i] = src[i];
    }
    src = wsBytes + kWsRhoprimeByteOff;
    for (int i = 0; i < 64; ++i) {
        rhoprime[i] = src[i];
    }
    src = wsBytes + kWsKeyByteOff;
    for (int i = 0; i < 32; ++i) {
        key[i] = src[i];
    }
}

/** Â 矩阵槽：行 i、列 j → workspace 字偏移。 */
__aicore__ inline __gm__ int32_t *AMatSlot(__gm__ int32_t *ws, int i, int j)
{
    return ws + kWsAMat + (i * kL + j) * kN;
}

/**
 * 计算第 i 行：ExpandA 行 × ŝ1 + s2 → Power2Round → t[i]/t0[i]。
 * 行分片 SHARD 与整算子循环共用。
 */
__aicore__ inline void KeyGenComputeRow(KeygenNttOps &ops, const uint8_t rho[32],
                                        __gm__ int32_t *s2, __gm__ int32_t *s1hat,
                                        __gm__ int32_t *tGm, __gm__ int32_t *t0Gm, int i)
{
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
    Reduce32ThenInvNtt(ops, acc);
    int32_t s2Local[kN];
    int32_t t0Local[kN];
    CopyGmToLocal(s2Local, s2 + i * kN);
    // Power2Round：保持标量（与基线同；勿整包融 INTT）
    for (int c = 0; c < kN; ++c) {
        int32_t v = Caddq(acc[c] + s2Local[c]);
        int32_t a0;
        int32_t a1 = Power2Round(&a0, v);
        t0Local[c] = a0;
        acc[c] = a1;
    }
    // t/t0 供后续 Reduce launch 读：须 DataCopy
    StorePolyToGm(ops, tGm + i * kN, acc);
    StorePolyToGm(ops, t0Gm + i * kN, t0Local);
}

/** 第 i 行：从 GM Â 矩阵读 poly（不再 ExpandA）× ŝ1 + s2 → t/t0。 */
__aicore__ inline void KeyGenComputeRowFromAMat(KeygenNttOps &ops, __gm__ int32_t *ws,
                                                __gm__ int32_t *s2, __gm__ int32_t *s1hat,
                                                __gm__ int32_t *tGm, __gm__ int32_t *t0Gm, int i)
{
    int32_t aPoly[kN];
    int32_t acc[kN];
    for (int c = 0; c < kN; ++c) {
        acc[c] = 0;
    }
    for (int jj = 0; jj < kL; ++jj) {
        int32_t sHat[kN];
        CopyGmToLocal(aPoly, AMatSlot(ws, i, jj));
        CopyGmToLocal(sHat, s1hat + jj * kN);
        for (int c = 0; c < kN; ++c) {
            int32_t prod =
                MontgomeryReduce(static_cast<int64_t>(aPoly[c]) * static_cast<int64_t>(sHat[c]));
            acc[c] = acc[c] + prod;
        }
    }
    Reduce32ThenInvNtt(ops, acc);
    int32_t s2Local[kN];
    int32_t t0Local[kN];
    CopyGmToLocal(s2Local, s2 + i * kN);
    for (int c = 0; c < kN; ++c) {
        int32_t v = Caddq(acc[c] + s2Local[c]);
        int32_t a0;
        int32_t a1 = Power2Round(&a0, v);
        t0Local[c] = a0;
        acc[c] = a1;
    }
    // t/t0 供后续 Reduce launch 读：须 DataCopy
    StorePolyToGm(ops, tGm + i * kN, acc);
    StorePolyToGm(ops, t0Gm + i * kN, t0Local);
}

/** PREP seed：ξ→ρ/ρ'/key 写 GM。仅 core0。 */
__aicore__ inline void KeyGenPrepSeed(GM_ADDR seedGm, GM_ADDR wsGm, KeygenNttOps &ops)
{
    __gm__ uint8_t *seedIn = reinterpret_cast<__gm__ uint8_t *>(seedGm);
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
    StoreSeedMaterial(ops, wsGm, rho, rhoprime, key);
}

/**
 * PREP-S 分片：任务 t=0..L+K-1；t<L → ExpandS(s1)+NTT→ŝ1；否则 ExpandS(s2)。
 * 同核内先扩再 NTT，无需设备栅栏。
 */
__aicore__ inline void KeyGenPrepSShard(GM_ADDR wsGm, KeygenNttOps &ops, uint32_t nCores)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores || nCores == 0U) {
        return;
    }
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *s1 = ws + kWsS1;
    __gm__ int32_t *s2 = ws + kWsS2;
    __gm__ int32_t *s1hat = ws + kWsS1Hat;
    uint8_t rho[32];
    uint8_t rhoprime[64];
    uint8_t key[32];
    LoadSeedMaterial(wsBytes, rho, rhoprime, key);
    (void)rho;
    (void)key;
    constexpr int kTasks = kL + kK;
    int32_t poly[kN];
    for (int t = static_cast<int>(bid); t < kTasks; t += static_cast<int>(nCores)) {
        if (t < kL) {
            PolyUniformEta(poly, rhoprime, static_cast<uint16_t>(t));
            StorePolyToGm(ops, s1 + t * kN, poly);
            NttInPlace(ops, poly);
            StorePolyToGm(ops, s1hat + t * kN, poly);
        } else {
            const int si = t - kL;
            PolyUniformEta(poly, rhoprime, static_cast<uint16_t>(kL + si));
            StorePolyToGm(ops, s2 + si * kN, poly);
        }
    }
}

/** PREP 整段（单核）：seed + ExpandS + NTT。 */
__aicore__ inline void KeyGenPrep(GM_ADDR seedGm, GM_ADDR wsGm, KeygenNttOps &ops)
{
    KeyGenPrepSeed(seedGm, wsGm, ops);
    KeyGenPrepSShard(wsGm, ops, 1U);
}

/**
 * 行 SHARD：核 bid 处理行 i=bid, bid+nCores, …；边 ExpandA 边 matvec。
 * 禁 SyncAll；汇合靠 Host 段间 sync。
 */
__aicore__ inline void KeyGenRowShard(GM_ADDR wsGm, KeygenNttOps &ops, uint32_t nCores)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores || nCores == 0U) {
        return;
    }
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *s2 = ws + kWsS2;
    __gm__ int32_t *tGm = ws + kWsT;
    __gm__ int32_t *t0Gm = ws + kWsT0;
    __gm__ int32_t *s1hat = ws + kWsS1Hat;

    uint8_t rho[32];
    uint8_t rhoprime[64];
    uint8_t key[32];
    LoadSeedMaterial(wsBytes, rho, rhoprime, key);
    (void)rhoprime;
    (void)key;

    for (int i = static_cast<int>(bid); i < kK; i += static_cast<int>(nCores)) {
        KeyGenComputeRow(ops, rho, s2, s1hat, tGm, t0Gm, i);
    }
}

/**
 * Â poly SHARD：平坦下标 p=0..K*L-1 → (i,j)；ExpandA 写入 GM 矩阵槽。
 * 任务数 16（44）；N 可至 16。
 */
__aicore__ inline void KeyGenAPolyShard(GM_ADDR wsGm, uint32_t nCores, KeygenNttOps &ops)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores || nCores == 0U) {
        return;
    }
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    uint8_t rho[32];
    uint8_t rhoprime[64];
    uint8_t key[32];
    LoadSeedMaterial(wsBytes, rho, rhoprime, key);
    (void)rhoprime;
    (void)key;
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

/** 行 matvec SHARD：读 GM Â，不算 ExpandA；写 t/t0。 */
__aicore__ inline void KeyGenRowMatvecShard(GM_ADDR wsGm, KeygenNttOps &ops, uint32_t nCores)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores || nCores == 0U) {
        return;
    }
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *s2 = ws + kWsS2;
    __gm__ int32_t *tGm = ws + kWsT;
    __gm__ int32_t *t0Gm = ws + kWsT0;
    __gm__ int32_t *s1hat = ws + kWsS1Hat;
    for (int i = static_cast<int>(bid); i < kK; i += static_cast<int>(nCores)) {
        KeyGenComputeRowFromAMat(ops, ws, s2, s1hat, tGm, t0Gm, i);
    }
}

/** REDUCE：读 GM 上 t/t0/s· 与 ρ/key，拼 pk/sk。仅 core0。 */
__aicore__ inline void KeyGenReduce(GM_ADDR pkGm, GM_ADDR skGm, GM_ADDR wsGm, KeygenNttOps &ops)
{
    if (AscendC::GetBlockIdx() != 0U) {
        return;
    }
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *s1 = ws + kWsS1;
    __gm__ int32_t *s2 = ws + kWsS2;
    __gm__ int32_t *tGm = ws + kWsT;
    __gm__ int32_t *t0Gm = ws + kWsT0;

    uint8_t rho[32];
    uint8_t rhoprime[64];
    uint8_t key[32];
    LoadSeedMaterial(wsBytes, rho, rhoprime, key);
    (void)rhoprime;

    int32_t poly[kN];
    // tr=H(pk)：本地拼完整 pk，吸收后经 UB→GM DataCopy 落盘。
    ShakeState st;
    ShakeClear(st);
    st.rate = kShake256Rate;
    uint8_t block[kShake256Rate];
    uint32_t blkPos = 0;
    uint8_t pkLocal[kPublicKeyBytes];

    for (int i = 0; i < kSeedBytes; ++i) {
        pkLocal[i] = rho[i];
        ShakeAbsorbByte(st, block, blkPos, rho[i]);
    }
    for (int i = 0; i < kK; ++i) {
        CopyGmToLocal(poly, tGm + i * kN);
        uint8_t t1packed[kPolyT1PackedBytes];
        PolyT1PackLocal(t1packed, poly);
        uint8_t *dst = pkLocal + kSeedBytes + i * kPolyT1PackedBytes;
        for (int j = 0; j < kPolyT1PackedBytes; ++j) {
            dst[j] = t1packed[j];
            ShakeAbsorbByte(st, block, blkPos, t1packed[j]);
        }
    }
    {
        const int32_t *words = reinterpret_cast<const int32_t *>(pkLocal);
        constexpr int kPkWords = kPublicKeyBytes / 4;
        ops.ntt->CopyWordsToGm(pkGm, words, kPkWords);
    }

    if (blkPos > 0U) {
        XorBytes(st.a, block, blkPos);
    }
    st.pos = blkPos;
    ShakeFinalize(st);
    uint8_t tr[64];
    ShakeSqueeze(st, tr, 64);

    uint8_t skLocal[kSecretKeyBytes];
    uint8_t *p = skLocal;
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
        PolyEtaPackLocal(p + i * kPolyEtaPackedBytes, poly);
    }
    p += kL * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        CopyGmToLocal(poly, s2 + i * kN);
        PolyEtaPackLocal(p + i * kPolyEtaPackedBytes, poly);
    }
    p += kK * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        CopyGmToLocal(poly, t0Gm + i * kN);
        PolyT0PackLocal(p + i * kPolyT0PackedBytes, poly);
    }
    {
        const int32_t *words = reinterpret_cast<const int32_t *>(skLocal);
        constexpr int kSkWords = kSecretKeyBytes / 4;
        ops.ntt->CopyWordsToGm(skGm, words, kSkWords);
    }
}

/** 基线：单 AIV 完整 KeyGen_internal（与原 incubating 同构）。 */
__aicore__ inline void KeyGenInternal(GM_ADDR seedGm, GM_ADDR pkGm, GM_ADDR skGm, GM_ADDR wsGm,
                                       KeygenNttOps &ops)
{
    KeyGenPrep(seedGm, wsGm, ops);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ int32_t *s2 = ws + kWsS2;
    __gm__ int32_t *tGm = ws + kWsT;
    __gm__ int32_t *t0Gm = ws + kWsT0;
    __gm__ int32_t *s1hat = ws + kWsS1Hat;
    uint8_t rho[32];
    uint8_t rhoprime[64];
    uint8_t key[32];
    LoadSeedMaterial(wsBytes, rho, rhoprime, key);
    (void)rhoprime;
    (void)key;
    for (int i = 0; i < kK; ++i) {
        KeyGenComputeRow(ops, rho, s2, s1hat, tGm, t0Gm, i);
    }
    KeyGenReduce(pkGm, skGm, wsGm, ops);
}


} // namespace mldsa87_device
