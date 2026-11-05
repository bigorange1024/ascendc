/**
 * @file slh_shake_keygen.hpp
 * @brief AscendC：FIPS 205 SLH-DSA-SHAKE 六参数 KeyGen / WOTS / Sign / Verify（实验）。
 *
 * 树逻辑对齐 `probe-f205-slhdsa-shake-device`；哈希走 `library/shared/sha2_kernel/fips205_device_sha2.hpp`
 *（ADRSc、state_seeded、128=全 SHA-256、192/256 的 H/T/Hmsg/PRFmsg=SHA-512）。
 * 对照 liboqs `slh_shake.c`。
 */
#pragma once

#include "keccak_f1600.h"
#include "slh_params.hpp"

#include <cstdint>

namespace slh_shake {

constexpr uint32_t kShake256Rate = 136U;

constexpr uint32_t ADRS_WOTS_HASH = 0U;
constexpr uint32_t ADRS_WOTS_PK = 1U;
constexpr uint32_t ADRS_TREE = 2U;
constexpr uint32_t ADRS_FORS_TREE = 3U;
constexpr uint32_t ADRS_FORS_ROOTS = 4U;
constexpr uint32_t ADRS_WOTS_PRF = 5U;
constexpr uint32_t ADRS_FORS_PRF = 6U;

union Adrs {
    uint8_t u8[32];
    uint32_t u32[8];
};

struct Ctx {
    Params prm;
    uint8_t sk_seed[kMaxN];
    uint8_t sk_prf[kMaxN];
    uint8_t pk_seed[kMaxN];
    uint8_t pk_root[kMaxN];
    Adrs adrs;
};

__aicore__ inline void MemCpy(uint8_t *d, const uint8_t *s, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        d[i] = s[i];
    }
}
__aicore__ inline void MemSet0(uint8_t *d, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        d[i] = 0;
    }
}
__aicore__ inline int MemCmp(const uint8_t *a, const uint8_t *b, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        if (a[i] != b[i]) {
            return 1;
        }
    }
    return 0;
}


__aicore__ inline uint64_t LoadPartialLane(const uint8_t *p, uint32_t n)
{
    uint64_t v = 0;
    for (uint32_t i = 0; i < n; ++i) {
        v |= static_cast<uint64_t>(p[i]) << (8U * i);
    }
    return v;
}
__aicore__ inline void XorBytesSafe(uint64_t a[25], const uint8_t *p, uint32_t n)
{
    uint32_t lane = 0;
    while (n >= 8U) {
        a[lane] ^= LoadPartialLane(p, 8U);
        p += 8U;
        n -= 8U;
        ++lane;
    }
    if (n > 0U) {
        a[lane] ^= LoadPartialLane(p, n);
    }
}
__aicore__ inline void StoreOutBytes(uint8_t *dst, const uint64_t a[25], uint32_t offset, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t pos = offset + i;
        dst[i] = static_cast<uint8_t>((a[pos / 8U] >> ((pos % 8U) * 8U)) & 0xffU);
    }
}
__aicore__ inline void Shake256OneShotSafe(uint8_t *out, uint32_t outlen, const uint8_t *in, uint32_t inlen)
{
    uint64_t a[25];
    for (uint32_t i = 0; i < 25U; ++i) {
        a[i] = 0;
    }
    uint32_t offset = 0;
    while (offset + kShake256Rate <= inlen) {
        XorBytesSafe(a, in + offset, kShake256Rate);
        KeccakF1600Kernel::PermuteFast(a);
        offset += kShake256Rate;
    }
    const uint32_t rem = inlen - offset;
    uint8_t last[kShake256Rate];
    for (uint32_t i = 0; i < kShake256Rate; ++i) {
        last[i] = 0;
    }
    for (uint32_t i = 0; i < rem; ++i) {
        last[i] = in[offset + i];
    }
    last[rem] ^= 0x1FU;
    last[kShake256Rate - 1U] ^= 0x80U;
    XorBytesSafe(a, last, kShake256Rate);
    KeccakF1600Kernel::PermuteFast(a);
    uint32_t produced = 0;
    while (produced < outlen) {
        uint32_t chunk = outlen - produced;
        if (chunk > kShake256Rate) {
            chunk = kShake256Rate;
        }
        StoreOutBytes(out + produced, a, 0, chunk);
        produced += chunk;
        if (produced < outlen) {
            KeccakF1600Kernel::PermuteFast(a);
        }
    }
}

/** 大端 4 字节写入 ADRS（逐字节，禁 bswap idiom）。 */
__aicore__ inline void StoreBe32Adrs(uint8_t *p, uint32_t x)
{
    volatile uint8_t *vp = p;
    vp[0] = static_cast<uint8_t>((x >> 24) & 0xffU);
    vp[1] = static_cast<uint8_t>((x >> 16) & 0xffU);
    vp[2] = static_cast<uint8_t>((x >> 8) & 0xffU);
    vp[3] = static_cast<uint8_t>(x & 0xffU);
}

__aicore__ inline void AdrsZero(Ctx &c)
{
    for (uint32_t i = 0; i < 32U; ++i) {
        c.adrs.u8[i] = 0;
    }
}
__aicore__ inline void AdrsSetLayer(Ctx &c, uint32_t x) { StoreBe32Adrs(c.adrs.u8 + 0, x); }
__aicore__ inline void AdrsSetTreeAddress(Ctx &c, uint64_t x)
{
    StoreBe32Adrs(c.adrs.u8 + 8, static_cast<uint32_t>(x >> 32));
    StoreBe32Adrs(c.adrs.u8 + 12, static_cast<uint32_t>(x & 0xFFFFFFFFu));
}
__aicore__ inline void AdrsSetType(Ctx &c, uint32_t y) { StoreBe32Adrs(c.adrs.u8 + 16, y); }
__aicore__ inline void AdrsSetTypeClear(Ctx &c, uint32_t y)
{
    StoreBe32Adrs(c.adrs.u8 + 16, y);
    StoreBe32Adrs(c.adrs.u8 + 20, 0U);
    StoreBe32Adrs(c.adrs.u8 + 24, 0U);
    StoreBe32Adrs(c.adrs.u8 + 28, 0U);
}
__aicore__ inline void AdrsSetTypeClearNotKp(Ctx &c, uint32_t y)
{
    StoreBe32Adrs(c.adrs.u8 + 16, y);
    StoreBe32Adrs(c.adrs.u8 + 24, 0U);
    StoreBe32Adrs(c.adrs.u8 + 28, 0U);
}
__aicore__ inline void AdrsSetKeyPair(Ctx &c, uint32_t x) { StoreBe32Adrs(c.adrs.u8 + 20, x); }
__aicore__ inline void AdrsSetChain(Ctx &c, uint32_t x) { StoreBe32Adrs(c.adrs.u8 + 24, x); }
__aicore__ inline void AdrsSetTreeHeight(Ctx &c, uint32_t x) { StoreBe32Adrs(c.adrs.u8 + 24, x); }
__aicore__ inline void AdrsSetTreeIndex(Ctx &c, uint32_t x) { StoreBe32Adrs(c.adrs.u8 + 28, x); }
__aicore__ inline void AdrsSetHashAddress(Ctx &c, uint32_t x) { StoreBe32Adrs(c.adrs.u8 + 28, x); }

__attribute__((noinline)) __aicore__ void HashF(Ctx &c, uint8_t *out, const uint8_t *m1)
{
    const uint32_t n = c.prm.n;
    uint8_t in[kMaxN + 32U + kMaxN];
    MemCpy(in, c.pk_seed, n);
    MemCpy(in + n, c.adrs.u8, 32U);
    MemCpy(in + n + 32U, m1, n);
    Shake256OneShotSafe(out, n, in, n + 32U + n);
}
__aicore__ inline void HashPrf(Ctx &c, uint8_t *out) { HashF(c, out, c.sk_seed); }
__attribute__((noinline)) __aicore__ void HashH(Ctx &c, uint8_t *out, const uint8_t *m1, const uint8_t *m2)
{
    const uint32_t n = c.prm.n;
    uint8_t in[kMaxN + 32U + 2U * kMaxN];
    MemCpy(in, c.pk_seed, n);
    MemCpy(in + n, c.adrs.u8, 32U);
    MemCpy(in + n + 32U, m1, n);
    MemCpy(in + n + 32U + n, m2, n);
    Shake256OneShotSafe(out, n, in, n + 32U + 2U * n);
}
__attribute__((noinline)) __aicore__ void HashT(Ctx &c, uint8_t *out, const uint8_t *m, uint32_t mSz)
{
    const uint32_t n = c.prm.n;
    uint8_t in[kMaxN + 32U + kMaxLen * kMaxN];
    MemCpy(in, c.pk_seed, n);
    MemCpy(in + n, c.adrs.u8, 32U);
    MemCpy(in + n + 32U, m, mSz);
    Shake256OneShotSafe(out, n, in, n + 32U + mSz);
}
__attribute__((noinline)) __aicore__ void HashPrfMsg(Ctx &c, uint8_t *out, const uint8_t *opt_rand, const uint8_t *m,
                                  uint32_t mSz)
{
    const uint32_t n = c.prm.n;
    uint8_t in[kMaxN + kMaxN + kMaxMsg];
    MemCpy(in, c.sk_prf, n);
    MemCpy(in + n, opt_rand, n);
    MemCpy(in + 2U * n, m, mSz);
    Shake256OneShotSafe(out, n, in, 2U * n + mSz);
}
__attribute__((noinline)) __aicore__ void HashHMsg(Ctx &c, uint8_t *out, const uint8_t *r, const uint8_t *m, uint32_t mSz)
{
    const uint32_t n = c.prm.n;
    uint8_t in[kMaxN + kMaxN + kMaxN + kMaxMsg];
    MemCpy(in, r, n);
    MemCpy(in + n, c.pk_seed, n);
    MemCpy(in + 2U * n, c.pk_root, n);
    MemCpy(in + 3U * n, m, mSz);
    Shake256OneShotSafe(out, c.prm.m, in, 3U * n + mSz);
}

__aicore__ inline void Chain(Ctx &c, uint8_t *tmp, const uint8_t *x, uint32_t i, uint32_t s)
{
    const uint32_t n = c.prm.n;
    if (s == 0U) {
        MemCpy(tmp, x, n);
        return;
    }
    uint8_t cur[kMaxN];
    MemCpy(cur, x, n);
    for (uint32_t j = 0; j < s; ++j) {
        AdrsSetHashAddress(c, i + j);
        HashF(c, tmp, cur);
        MemCpy(cur, tmp, n);
    }
}
__aicore__ inline void WotsChain(Ctx &c, uint8_t *tmp, uint32_t s)
{
    AdrsSetType(c, ADRS_WOTS_PRF);
    AdrsSetTreeIndex(c, 0U);
    HashPrf(c, tmp);
    AdrsSetType(c, ADRS_WOTS_HASH);
    Chain(c, tmp, tmp, 0U, s);
}
__attribute__((noinline)) __aicore__ void ForsHash(Ctx &c, uint8_t *tmp, uint32_t s)
{
    AdrsSetType(c, ADRS_FORS_PRF);
    AdrsSetTreeHeight(c, 0U);
    HashPrf(c, tmp);
    if (s == 1U) {
        AdrsSetType(c, ADRS_FORS_TREE);
        HashF(c, tmp, tmp);
    }
}

/** 大端字节→整数：volatile 读，避免 n=8 时被收成 i64 bswap。 */
__aicore__ inline uint64_t ToInt(const uint8_t *x, uint32_t n)
{
    if (n == 0U) {
        return 0;
    }
    volatile const uint8_t *vx = x;
    uint64_t t = vx[0];
    for (uint32_t i = 1; i < n; ++i) {
        t = (t << 8) + static_cast<uint64_t>(vx[i]);
    }
    return t;
}
__aicore__ inline void ToByte(uint8_t *x, uint64_t t, uint32_t n)
{
    if (n == 0U) {
        return;
    }
    volatile uint8_t *vx = x;
    for (uint32_t i = n - 1U; i > 0U; --i) {
        vx[i] = static_cast<uint8_t>(t & 0xFFU);
        t >>= 8;
    }
    vx[0] = static_cast<uint8_t>(t);
}

__aicore__ inline void Base2b(uint32_t *v, const uint8_t *x, uint32_t b, uint32_t vLen)
{
    uint32_t j = 0;
    uint32_t l = 0;
    uint32_t t = 0;
    const uint32_t m = (1U << b) - 1U;
    for (uint32_t i = 0; i < vLen; ++i) {
        while (l < b) {
            t = (t << 8) + x[j++];
            l += 8U;
        }
        l -= b;
        v[i] = (t >> l) & m;
    }
}

__aicore__ inline void WotsCsum(Ctx &c, uint32_t *vm, const uint8_t *m)
{
    const uint32_t len1 = Len1(c.prm.n);
    Base2b(vm, m, kLgW, len1);
    uint32_t csum = 0;
    const uint32_t t = kW - 1U;
    for (uint32_t i = 0; i < len1; ++i) {
        csum += t - vm[i];
    }
    csum <<= (8U - ((kLen2 * kLgW) & 7U)) & 7U;
    const uint32_t nbytes = (kLen2 * kLgW + 7U) / 8U;
    uint8_t buf[4] = {0, 0, 0, 0};
    ToByte(buf, csum, nbytes);
    Base2b(&vm[len1], buf, kLgW, kLen2);
}

__attribute__((noinline)) __aicore__ void WotsSign(Ctx &c, uint8_t *sig, const uint8_t *m)
{
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    uint32_t vm[kMaxLen];
    WotsCsum(c, vm, m);
    for (uint32_t i = 0; i < len; ++i) {
        AdrsSetChain(c, i);
        WotsChain(c, sig, vm[i]);
        sig += n;
    }
}

__attribute__((noinline)) __aicore__ void WotsPkFromSig(Ctx &c, uint8_t *pk, const uint8_t *sig, const uint8_t *m)
{
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    uint32_t vm[kMaxLen];
    uint8_t tmp[kMaxLen * kMaxN];
    WotsCsum(c, vm, m);
    const uint32_t t = kW - 1U;
    for (uint32_t i = 0; i < len; ++i) {
        AdrsSetChain(c, i);
        Chain(c, tmp + i * n, sig + i * n, vm[i], t - vm[i]);
    }
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
    HashT(c, pk, tmp, len * n);
}

#if defined(SLH_WOTS_PK_BATCH)
/* 须在 AdrsSet* 之后 include；单叶 35 链 ProcessInline（PRF+15×F） */
#include "slh_wots_pk_batch.hpp"
#endif

/**
 * 当前 ADRS keypair 下填满 tmp[len·n] = 全链终点（未 HashT）。
 * ON：128f 走 WotsPkChainsFillBatch；OFF / 其它 n：标量 WotsChain。
 */
__aicore__ inline void WotsPkChainsFill(Ctx &c, uint8_t *tmp
#if defined(SLH_WOTS_PK_BATCH)
                                        ,
                                        WotsPkBatchScratch *batchScratch
#endif
)
{
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    const uint32_t w1 = kW - 1U;
#if defined(SLH_WOTS_PK_BATCH)
    if (batchScratch != nullptr && n == kN && len == kLen) {
        WotsPkChainsFillBatch(c, *batchScratch, tmp);
        return;
    }
#endif
    uint8_t *skp = tmp;
    for (uint32_t k = 0; k < len; ++k) {
        AdrsSetChain(c, k);
        WotsChain(c, skp, w1);
        skp += n;
    }
}

__attribute__((noinline)) __aicore__ void XmssNode(Ctx &c, uint8_t *node, uint32_t i, uint32_t z)
{
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    uint8_t h[kMaxHp][kMaxN];
    uint8_t tmp[kMaxLen * kMaxN];
    int p = -1;
    i <<= z;
    const uint32_t leaves = 1U << z;
#if defined(SLH_WOTS_PK_BATCH)
    /* 128f n=16：单叶 35 链 ProcessInline；scratch 跨叶复用 */
    WotsPkBatchScratch wotsPkScratch{};
    WotsPkBatchScratch *batchPtr = nullptr;
    if (n == kN && len == kLen) {
        WotsPkBatchInit(wotsPkScratch);
        batchPtr = &wotsPkScratch;
    }
#endif
    for (uint32_t j = 0; j < leaves; ++j) {
        AdrsSetKeyPair(c, i);
#if defined(SLH_WOTS_PK_BATCH)
        WotsPkChainsFill(c, tmp, batchPtr);
#else
        WotsPkChainsFill(c, tmp);
#endif
        AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
        uint8_t *h0 = (p >= 0) ? h[p] : node;
        p++;
        HashT(c, h0, tmp, len * n);
        for (uint32_t kk = 0; (j >> kk) & 1U; ++kk) {
            AdrsSetTypeClear(c, ADRS_TREE);
            AdrsSetTreeHeight(c, kk + 1U);
            AdrsSetTreeIndex(c, i >> (kk + 1U));
            p--;
            h0 = (p >= 1) ? h[p - 1] : node;
            HashH(c, h0, h0, h[p]);
        }
        i++;
    }
}

__attribute__((noinline)) __aicore__ uint32_t XmssSign(Ctx &c, uint8_t *sx, const uint8_t *m, uint32_t idx)
{
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    uint32_t sxSz = len * n;
    uint8_t *auth = sx + sxSz;
    for (uint32_t j = 0; j < c.prm.hp; ++j) {
        const uint32_t k = (idx >> j) ^ 1U;
        XmssNode(c, auth, k, j);
        auth += n;
    }
    sxSz += c.prm.hp * n;
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_HASH);
    AdrsSetKeyPair(c, idx);
    WotsSign(c, sx, m);
    return sxSz;
}

__attribute__((noinline)) __aicore__ void XmssPkFromSig(Ctx &c, uint8_t *root, uint32_t idx, const uint8_t *sig,
                                     const uint8_t *m)
{
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_HASH);
    AdrsSetKeyPair(c, idx);
    WotsPkFromSig(c, root, sig, m);
    AdrsSetTypeClear(c, ADRS_TREE);
    const uint8_t *auth = sig + len * n;
    for (uint32_t k = 0; k < c.prm.hp; ++k) {
        AdrsSetTreeHeight(c, k + 1U);
        AdrsSetTreeIndex(c, idx >> (k + 1U));
        if (((idx >> k) & 1U) == 0U) {
            HashH(c, root, root, auth);
        } else {
            HashH(c, root, auth, root);
        }
        auth += n;
    }
}

__aicore__ inline uint32_t HtSign(Ctx &c, uint8_t *sh, uint8_t *m, uint64_t iTree, uint32_t iLeaf)
{
    AdrsZero(c);
    AdrsSetTreeAddress(c, iTree);
    const uint32_t sxSz = XmssSign(c, sh, m, iLeaf);
    for (uint32_t j = 1; j < c.prm.d; ++j) {
        XmssPkFromSig(c, m, iLeaf, sh, m);
        sh += sxSz;
        iLeaf = static_cast<uint32_t>(iTree & ((1U << c.prm.hp) - 1U));
        iTree >>= c.prm.hp;
        AdrsSetLayer(c, j);
        AdrsSetTreeAddress(c, iTree);
        XmssSign(c, sh, m, iLeaf);
    }
    return sxSz * c.prm.d;
}

__aicore__ inline int HtVerify(Ctx &c, const uint8_t *m, const uint8_t *sigHt, uint64_t iTree,
                               uint32_t iLeaf)
{
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    uint8_t node[kMaxN];
    AdrsZero(c);
    AdrsSetTreeAddress(c, iTree);
    XmssPkFromSig(c, node, iLeaf, sigHt, m);
    const uint32_t stSz = (c.prm.hp + len) * n;
    for (uint32_t j = 1; j < c.prm.d; ++j) {
        iLeaf = static_cast<uint32_t>(iTree & ((1U << c.prm.hp) - 1U));
        iTree >>= c.prm.hp;
        AdrsSetLayer(c, j);
        AdrsSetTreeAddress(c, iTree);
        sigHt += stSz;
        XmssPkFromSig(c, node, iLeaf, sigHt, node);
    }
    return MemCmp(node, c.pk_root, n) == 0 ? 1 : 0;
}

__attribute__((noinline)) __aicore__ void ForsNode(Ctx &c, uint8_t *node, uint32_t i, uint32_t z)
{
    const uint32_t n = c.prm.n;
    uint8_t h[kMaxA][kMaxN];
    int p = -1;
    i <<= z;
    const uint32_t leaves = 1U << z;
    for (uint32_t j = 0; j < leaves; ++j) {
        AdrsSetTreeIndex(c, i);
        uint8_t *h0 = (p >= 0) ? h[p] : node;
        p++;
        ForsHash(c, h0, 1U);
        for (uint32_t kk = 0; (j >> kk) & 1U; ++kk) {
            AdrsSetTreeHeight(c, kk + 1U);
            AdrsSetTreeIndex(c, i >> (kk + 1U));
            p--;
            h0 = (p > 0) ? h[p - 1] : node;
            HashH(c, h0, h0, h[p]);
        }
        i++;
    }
}

/**
 * 单棵 FORS 树签名 → sf[(1+a)·n]。
 * 950PR：禁止与全量 forsBuf 同帧调用 ForsNode（10560+节点栈会炸）；按树流式写 GM。
 */
__attribute__((noinline)) __aicore__ void ForsSignOneTree(Ctx &c, uint8_t *sf, uint32_t treeIdx, uint32_t vi)
{
    const uint32_t n = c.prm.n;
    const uint32_t a = c.prm.a;
    AdrsSetTreeIndex(c, (treeIdx << a) + vi);
    ForsHash(c, sf, 0U);
    sf += n;
    for (uint32_t j = 0; j < a; ++j) {
        const uint32_t s = (vi >> j) ^ 1U;
        ForsNode(c, sf, (treeIdx << (a - j)) + s, j);
        sf += n;
    }
}

/** 单棵 FORS 树 pk 根 → root[n]（输入 sf[(1+a)·n]）。 */
__attribute__((noinline)) __aicore__ void ForsPkOneTree(Ctx &c, uint8_t *root, const uint8_t *sf, uint32_t treeIdx,
                                                         uint32_t vi)
{
    const uint32_t n = c.prm.n;
    const uint32_t a = c.prm.a;
    AdrsSetTreeHeight(c, 0U);
    uint32_t idx = (treeIdx << a) + vi;
    AdrsSetTreeIndex(c, idx);
    HashF(c, root, sf);
    sf += n;
    for (uint32_t j = 0; j < a; ++j) {
        AdrsSetTreeHeight(c, j + 1U);
        AdrsSetTreeIndex(c, idx >> (j + 1U));
        if (((vi >> j) & 1U) == 0U) {
            HashH(c, root, root, sf);
        } else {
            HashH(c, root, sf, root);
        }
        sf += n;
    }
}

__attribute__((noinline)) __aicore__ uint32_t ForsSign(Ctx &c, uint8_t *sf, const uint8_t *md)
{
    const uint32_t n = c.prm.n;
    const uint32_t treeBytes = n * (1U + c.prm.a);
    uint32_t vi[kMaxK];
    Base2b(vi, md, c.prm.a, c.prm.k);
    for (uint32_t i = 0; i < c.prm.k; ++i) {
        ForsSignOneTree(c, sf, i, vi[i]);
        sf += treeBytes;
    }
    return n * c.prm.k * (1U + c.prm.a);
}

__attribute__((noinline)) __aicore__ void ForsPkFromSig(Ctx &c, uint8_t *pk, const uint8_t *sf, const uint8_t *md)
{
    const uint32_t n = c.prm.n;
    const uint32_t treeBytes = n * (1U + c.prm.a);
    uint32_t vi[kMaxK];
    uint8_t root[kMaxK * kMaxN];
    Base2b(vi, md, c.prm.a, c.prm.k);
    for (uint32_t i = 0; i < c.prm.k; ++i) {
        ForsPkOneTree(c, root + i * n, sf, i, vi[i]);
        sf += treeBytes;
    }
    AdrsSetTypeClearNotKp(c, ADRS_FORS_ROOTS);
    HashT(c, pk, root, c.prm.k * n);
}

__aicore__ inline void SplitDigest(Ctx &c, uint64_t *iTree, uint32_t *iLeaf, const uint8_t *digest)
{
    const uint32_t mdSz = (c.prm.k * c.prm.a + 7U) / 8U;
    const uint8_t *piTree = digest + mdSz;
    const uint32_t iTreeSz = (c.prm.h - c.prm.hp + 7U) / 8U;
    const uint32_t iLeafSz = (c.prm.hp + 7U) / 8U;
    const uint8_t *piLeaf = piTree + iTreeSz;
    *iTree = ToInt(piTree, iTreeSz);
    *iLeaf = static_cast<uint32_t>(ToInt(piLeaf, iLeafSz));
    if ((c.prm.h - c.prm.hp) != 64U) {
        *iTree &= (UINT64_C(1) << (c.prm.h - c.prm.hp)) - UINT64_C(1);
    }
    *iLeaf &= (1U << c.prm.hp) - 1U;
}

__aicore__ inline void InitFromSk(Ctx &c, ParamId id, const uint8_t *sk)
{
    c.prm = GetParams(id);
    const uint32_t n = c.prm.n;
    MemCpy(c.sk_seed, sk, n);
    MemCpy(c.sk_prf, sk + n, n);
    MemCpy(c.pk_seed, sk + 2U * n, n);
    MemCpy(c.pk_root, sk + 3U * n, n);
}
__aicore__ inline void InitFromPk(Ctx &c, ParamId id, const uint8_t *pk)
{
    c.prm = GetParams(id);
    const uint32_t n = c.prm.n;
    MemSet0(c.sk_seed, n);
    MemSet0(c.sk_prf, n);
    MemCpy(c.pk_seed, pk, n);
    MemCpy(c.pk_root, pk + n, n);
}

__attribute__((noinline)) __aicore__ void KeygenInternal(ParamId id, const uint8_t *seed3, uint8_t *pk, uint8_t *sk)
{
    Ctx c{};
    c.prm = GetParams(id);
    const uint32_t n = c.prm.n;
    MemCpy(c.sk_seed, seed3, n);
    MemCpy(c.pk_seed, seed3 + 2U * n, n);
    MemCpy(sk, seed3, n);
    MemCpy(sk + n, seed3 + n, n);
    MemCpy(sk + 2U * n, seed3 + 2U * n, n);
    MemSet0(sk + 3U * n, n);
    AdrsZero(c);
    AdrsSetLayer(c, c.prm.d - 1U);
    MemCpy(pk, c.pk_seed, n);
    XmssNode(c, pk + n, 0U, c.prm.hp);
    MemCpy(sk + 3U * n, pk + n, n);
}

__aicore__ inline void WotsPkgenLeaf0(ParamId id, const uint8_t *seed3, uint8_t *out)
{
    Ctx c{};
    c.prm = GetParams(id);
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    MemCpy(c.sk_seed, seed3, n);
    MemCpy(c.pk_seed, seed3 + 2U * n, n);
    uint8_t tmp[kMaxLen * kMaxN];
    AdrsZero(c);
    AdrsSetLayer(c, c.prm.d - 1U);
    AdrsSetKeyPair(c, 0U);
    const uint32_t w1 = kW - 1U;
    uint8_t *skp = tmp;
    for (uint32_t k = 0; k < len; ++k) {
        AdrsSetChain(c, k);
        WotsChain(c, skp, w1);
        skp += n;
    }
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
    HashT(c, out, tmp, len * n);
}

/** 单层 XMSS 签名字节数 (len+hp)·n */
__aicore__ inline uint32_t XmssSigBytes(const Params &p)
{
    return (Len(p.n) + p.hp) * p.n;
}

/**
 * Sign（低栈）：R + FORS 写入调用方缓冲；HT 逐层写入 htOut 并在每层后调用方落盘。
 * 返回值 = n + forsSz；HT 总长 = d·XmssSigBytes。调用方负责拼接完整 σ。
 */
__attribute__((noinline)) __aicore__ uint32_t SignForsPart(ParamId id, const uint8_t *sk, const uint8_t *msg,
                                        uint32_t mSz, const uint8_t *addrnd, uint8_t *outR,
                                        uint8_t *outFors, uint8_t *pkFors, uint64_t *iTree,
                                        uint32_t *iLeaf)
{
    /* 按树写入 outFors；ForsPk 用 tree 局部缓冲，避免 ForsNode 与全量 fors 同帧。 */
    Ctx c{};
    InitFromSk(c, id, sk);
    const uint32_t n = c.prm.n;
    const uint8_t *opt = (addrnd != nullptr) ? addrnd : c.pk_seed;
    HashPrfMsg(c, outR, opt, msg, mSz);
    uint8_t digest[kMaxM];
    HashHMsg(c, digest, outR, msg, mSz);
    SplitDigest(c, iTree, iLeaf, digest);
    AdrsZero(c);
    AdrsSetTreeAddress(c, *iTree);
    AdrsSetTypeClearNotKp(c, ADRS_FORS_TREE);
    AdrsSetKeyPair(c, *iLeaf);
    const uint32_t a = c.prm.a;
    const uint32_t kTrees = c.prm.k;
    const uint32_t treeBytes = n * (1U + a);
    uint32_t vi[kMaxK];
    uint8_t roots[kMaxK * kMaxN];
    uint8_t treeBuf[(1U + kMaxA) * kMaxN];
    Base2b(vi, digest, a, kTrees);
    for (uint32_t i = 0; i < kTrees; ++i) {
        AdrsSetTypeClearNotKp(c, ADRS_FORS_TREE);
        AdrsSetKeyPair(c, *iLeaf);
        ForsSignOneTree(c, treeBuf, i, vi[i]);
        MemCpy(outFors + i * treeBytes, treeBuf, treeBytes);
        AdrsSetTypeClearNotKp(c, ADRS_FORS_TREE);
        AdrsSetKeyPair(c, *iLeaf);
        ForsPkOneTree(c, roots + i * n, treeBuf, i, vi[i]);
    }
    AdrsSetTypeClearNotKp(c, ADRS_FORS_ROOTS);
    HashT(c, pkFors, roots, kTrees * n);
    return n + kTrees * treeBytes;
}

/** 签一层 HT（layer 0..d-1）；更新 iTree/iLeaf/pkFors 供下一层。 */
__attribute__((noinline)) __aicore__ void SignHtLayer(ParamId id, const uint8_t *sk, uint8_t *pkFors, uint64_t *iTree,
                                   uint32_t *iLeaf, uint32_t layer, uint8_t *sxOut)
{
    Ctx c{};
    InitFromSk(c, id, sk);
    AdrsZero(c);
    AdrsSetLayer(c, layer);
    AdrsSetTreeAddress(c, *iTree);
    XmssSign(c, sxOut, pkFors, *iLeaf);
    if (layer + 1U < c.prm.d) {
        XmssPkFromSig(c, pkFors, *iLeaf, sxOut, pkFors);
        *iLeaf = static_cast<uint32_t>((*iTree) & ((1U << c.prm.hp) - 1U));
        *iTree >>= c.prm.hp;
    }
}

__attribute__((noinline)) __aicore__ uint32_t SignInternal(ParamId id, const uint8_t *sk, const uint8_t *msg,
                                        uint32_t mSz, const uint8_t *addrnd, uint8_t *sig)
{
    const Params prm = GetParams(id);
    const uint32_t n = prm.n;
    uint8_t forsBuf[kMaxK * (1U + kMaxA) * kMaxN];
    uint8_t pkFors[kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0;
    const uint32_t head = SignForsPart(id, sk, msg, mSz, addrnd, sig, forsBuf, pkFors, &iTree, &iLeaf);
    const uint32_t forsSz = head - n;
    MemCpy(sig + n, forsBuf, forsSz);
    const uint32_t sxSz = XmssSigBytes(prm);
    uint8_t sx[kMaxLen * kMaxN + kMaxHp * kMaxN];
    uint32_t off = head;
    for (uint32_t j = 0; j < prm.d; ++j) {
        SignHtLayer(id, sk, pkFors, &iTree, &iLeaf, j, sx);
        MemCpy(sig + off, sx, sxSz);
        off += sxSz;
    }
    return off;
}

__attribute__((noinline)) __aicore__ int VerifyForsPart(ParamId id, const uint8_t *pk, const uint8_t *msg, uint32_t mSz,
                                     const uint8_t *r, const uint8_t *forsBuf, uint8_t *pkFors,
                                     uint64_t *iTree, uint32_t *iLeaf)
{
    Ctx c{};
    InitFromPk(c, id, pk);
    const uint32_t n = c.prm.n;
    uint8_t digest[kMaxM];
    HashHMsg(c, digest, r, msg, mSz);
    SplitDigest(c, iTree, iLeaf, digest);
    AdrsZero(c);
    AdrsSetTreeAddress(c, *iTree);
    AdrsSetTypeClearNotKp(c, ADRS_FORS_TREE);
    AdrsSetKeyPair(c, *iLeaf);
    ForsPkFromSig(c, pkFors, forsBuf, digest);
    return 1;
}

/** 验一层 HT；node 既是输入（下层 pk）也是输出（本层 root）。 */
__attribute__((noinline)) __aicore__ void VerifyHtLayer(ParamId id, const uint8_t *pk, uint8_t *node, uint64_t *iTree,
                                     uint32_t *iLeaf, uint32_t layer, const uint8_t *sx)
{
    Ctx c{};
    InitFromPk(c, id, pk);
    if (layer > 0U) {
        *iLeaf = static_cast<uint32_t>((*iTree) & ((1U << c.prm.hp) - 1U));
        *iTree >>= c.prm.hp;
    }
    AdrsZero(c);
    AdrsSetLayer(c, layer);
    AdrsSetTreeAddress(c, *iTree);
    XmssPkFromSig(c, node, *iLeaf, sx, node);
}

__attribute__((noinline)) __aicore__ int VerifyInternal(ParamId id, const uint8_t *pk, const uint8_t *msg,
                                     uint32_t mSz, const uint8_t *sig, uint32_t sigSz)
{
    const Params prm = GetParams(id);
    const uint32_t n = prm.n;
    if (sigSz != SigBytesFromParams(prm)) {
        return 0;
    }
    const uint32_t forsSz = n * prm.k * (1U + prm.a);
    uint8_t pkFors[kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0;
    VerifyForsPart(id, pk, msg, mSz, sig, sig + n, pkFors, &iTree, &iLeaf);
    const uint32_t sxSz = XmssSigBytes(prm);
    uint8_t node[kMaxN];
    MemCpy(node, pkFors, n);
    uint32_t off = n + forsSz;
    for (uint32_t j = 0; j < prm.d; ++j) {
        VerifyHtLayer(id, pk, node, &iTree, &iLeaf, j, sig + off);
        off += sxSz;
    }
    Ctx c{};
    InitFromPk(c, id, pk);
    return MemCmp(node, c.pk_root, n) == 0 ? 1 : 0;
}

#include "slh_fors_prf_batch.hpp"
#include "slh_sign_batch_k.hpp"

}  // namespace slh_shake
