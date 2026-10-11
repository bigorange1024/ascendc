/**
 * @file slh_shake_keygen.hpp
 * @brief AscendC：FIPS 205 SLH-DSA-SHAKE-128s/f KeyGen / Sign / Verify（实验 · 非交付）。
 *
 * 对齐 liboqs slh_dsa_c + slh_shake；SHAKE256 字节安全吸收（SIM 忌未对齐 u64）。
 */
#pragma once

#include "keccak_f1600.h"
#include "slh_params.hpp"

#include <cstdint>

namespace slh128 {

constexpr uint32_t ADRS_WOTS_HASH = 0U;
constexpr uint32_t ADRS_WOTS_PK = 1U;
constexpr uint32_t ADRS_TREE = 2U;
constexpr uint32_t ADRS_FORS_TREE = 3U;
constexpr uint32_t ADRS_FORS_ROOTS = 4U;
constexpr uint32_t ADRS_WOTS_PRF = 5U;
constexpr uint32_t ADRS_FORS_PRF = 6U;
constexpr uint32_t kShake256Rate = 136U;

union Adrs {
    uint8_t u8[32];
    uint32_t u32[8];
};

struct Ctx {
    Params prm;
    uint8_t sk_seed[kN];
    uint8_t sk_prf[kN];
    uint8_t pk_seed[kN];
    uint8_t pk_root[kN];
    Adrs adrs;
};

__aicore__ inline uint32_t Rev8Be32(uint32_t x)
{
    return ((x & 0xFF000000U) >> 24) | ((x & 0x00FF0000U) >> 8) |
           ((x & 0x0000FF00U) << 8) | ((x & 0x000000FFU) << 24);
}

__aicore__ inline void MemCpy(uint8_t *dst, const uint8_t *src, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        dst[i] = src[i];
    }
}

__aicore__ inline void MemSet0(uint8_t *dst, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        dst[i] = 0;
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

__aicore__ inline void StoreOutBytes(uint8_t *dst, const uint64_t a[25], uint32_t offset,
                                     uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t pos = offset + i;
        dst[i] = static_cast<uint8_t>((a[pos / 8U] >> ((pos % 8U) * 8U)) & 0xffU);
    }
}

__aicore__ inline void Shake256OneShotSafe(uint8_t *out, uint32_t outlen, const uint8_t *in,
                                           uint32_t inlen)
{
    uint64_t a[25];
    for (int i = 0; i < 25; ++i) {
        a[i] = 0;
    }
    uint32_t offset = 0;
    while (offset + kShake256Rate <= inlen) {
        XorBytesSafe(a, in + offset, kShake256Rate);
        // PermuteFast：与 C-SHAKE-XOF ProcessInline / FIPS203 Sha3OneShot 对齐（SIM 更轻）
        KeccakF1600Kernel::PermuteFast(a);
        offset += kShake256Rate;
    }
    const uint32_t rem = inlen - offset;
    XorBytesSafe(a, in + offset, rem);
    a[rem / 8U] ^= static_cast<uint64_t>(0x1fU) << ((rem % 8U) * 8U);
    const uint32_t padPos = kShake256Rate - 1U;
    a[padPos / 8U] ^= static_cast<uint64_t>(0x80U) << ((padPos % 8U) * 8U);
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

__aicore__ inline void AdrsZero(Ctx &c)
{
    for (uint32_t i = 0; i < 8U; ++i) {
        c.adrs.u32[i] = 0;
    }
}
__aicore__ inline void AdrsSetLayer(Ctx &c, uint32_t x) { c.adrs.u32[0] = Rev8Be32(x); }
__aicore__ inline void AdrsSetTreeAddress(Ctx &c, uint64_t x)
{
    c.adrs.u32[2] = Rev8Be32(static_cast<uint32_t>(x >> 32));
    c.adrs.u32[3] = Rev8Be32(static_cast<uint32_t>(x & 0xFFFFFFFFu));
}
__aicore__ inline void AdrsSetType(Ctx &c, uint32_t y) { c.adrs.u32[4] = Rev8Be32(y); }
__aicore__ inline void AdrsSetTypeClear(Ctx &c, uint32_t y)
{
    c.adrs.u32[4] = Rev8Be32(y);
    c.adrs.u32[5] = 0;
    c.adrs.u32[6] = 0;
    c.adrs.u32[7] = 0;
}
__aicore__ inline void AdrsSetTypeClearNotKp(Ctx &c, uint32_t y)
{
    c.adrs.u32[4] = Rev8Be32(y);
    c.adrs.u32[6] = 0;
    c.adrs.u32[7] = 0;
}
__aicore__ inline void AdrsSetKeyPair(Ctx &c, uint32_t x) { c.adrs.u32[5] = Rev8Be32(x); }
__aicore__ inline void AdrsSetChain(Ctx &c, uint32_t x) { c.adrs.u32[6] = Rev8Be32(x); }
__aicore__ inline void AdrsSetTreeHeight(Ctx &c, uint32_t x) { c.adrs.u32[6] = Rev8Be32(x); }
__aicore__ inline void AdrsSetTreeIndex(Ctx &c, uint32_t x) { c.adrs.u32[7] = Rev8Be32(x); }
__aicore__ inline void AdrsSetHashAddress(Ctx &c, uint32_t x) { c.adrs.u32[7] = Rev8Be32(x); }

__aicore__ inline void ShakeF(Ctx &c, uint8_t *out, const uint8_t *m1)
{
    uint8_t in[kN + 32U + kN];
    MemCpy(in, c.pk_seed, kN);
    MemCpy(in + kN, c.adrs.u8, 32U);
    MemCpy(in + kN + 32U, m1, kN);
    Shake256OneShotSafe(out, kN, in, kN + 32U + kN);
}
__aicore__ inline void ShakePrf(Ctx &c, uint8_t *out) { ShakeF(c, out, c.sk_seed); }
__aicore__ inline void ShakeH(Ctx &c, uint8_t *out, const uint8_t *m1, const uint8_t *m2)
{
    uint8_t in[kN + 32U + 2U * kN];
    MemCpy(in, c.pk_seed, kN);
    MemCpy(in + kN, c.adrs.u8, 32U);
    MemCpy(in + kN + 32U, m1, kN);
    MemCpy(in + kN + 32U + kN, m2, kN);
    Shake256OneShotSafe(out, kN, in, kN + 32U + 2U * kN);
}
__aicore__ inline void ShakeT(Ctx &c, uint8_t *out, const uint8_t *m, uint32_t m_sz)
{
    // WOTS_PK：len·n=560；FORS_ROOTS：k·n≤528 — 按 WOTS 上限开缓冲，禁溢栈
    uint8_t in[kN + 32U + kLen * kN];
    MemCpy(in, c.pk_seed, kN);
    MemCpy(in + kN, c.adrs.u8, 32U);
    MemCpy(in + kN + 32U, m, m_sz);
    Shake256OneShotSafe(out, kN, in, kN + 32U + m_sz);
}

/** PRFmsg / Hmsg（_internal：无 ctx） */
__aicore__ inline void ShakePrfMsg(Ctx &c, uint8_t *out, const uint8_t *opt_rand,
                                   const uint8_t *m, uint32_t m_sz)
{
    uint8_t in[kN + kN + kMaxMsg];
    MemCpy(in, c.sk_prf, kN);
    MemCpy(in + kN, opt_rand, kN);
    MemCpy(in + 2U * kN, m, m_sz);
    Shake256OneShotSafe(out, kN, in, 2U * kN + m_sz);
}
__aicore__ inline void ShakeHMsg(Ctx &c, uint8_t *out, const uint8_t *r, const uint8_t *m,
                                 uint32_t m_sz)
{
    uint8_t in[kN + kN + kN + kMaxMsg];
    MemCpy(in, r, kN);
    MemCpy(in + kN, c.pk_seed, kN);
    MemCpy(in + 2U * kN, c.pk_root, kN);
    MemCpy(in + 3U * kN, m, m_sz);
    Shake256OneShotSafe(out, c.prm.m, in, 3U * kN + m_sz);
}

__aicore__ inline void Chain(Ctx &c, uint8_t *tmp, const uint8_t *x, uint32_t i, uint32_t s)
{
    if (s == 0U) {
        MemCpy(tmp, x, kN);
        return;
    }
    uint8_t cur[kN];
    MemCpy(cur, x, kN);
    for (uint32_t j = 0; j < s; ++j) {
        AdrsSetHashAddress(c, i + j);
        ShakeF(c, tmp, cur);
        MemCpy(cur, tmp, kN);
    }
}
__aicore__ inline void WotsChain(Ctx &c, uint8_t *tmp, uint32_t s)
{
    AdrsSetType(c, ADRS_WOTS_PRF);
    AdrsSetTreeIndex(c, 0U);
    ShakePrf(c, tmp);
    AdrsSetType(c, ADRS_WOTS_HASH);
    Chain(c, tmp, tmp, 0U, s);
}
__aicore__ inline void ForsHash(Ctx &c, uint8_t *tmp, uint32_t s)
{
    AdrsSetType(c, ADRS_FORS_PRF);
    AdrsSetTreeHeight(c, 0U);
    ShakePrf(c, tmp);
    if (s == 1U) {
        AdrsSetType(c, ADRS_FORS_TREE);
        ShakeF(c, tmp, tmp);
    }
}

__aicore__ inline uint64_t ToInt(const uint8_t *x, uint32_t n)
{
    if (n == 0U) {
        return 0;
    }
    uint64_t t = x[0];
    for (uint32_t i = 1; i < n; ++i) {
        t = (t << 8) + x[i];
    }
    return t;
}
__aicore__ inline void ToByte(uint8_t *x, uint64_t t, uint32_t n)
{
    if (n == 0U) {
        return;
    }
    for (uint32_t i = n - 1U; i > 0U; --i) {
        x[i] = static_cast<uint8_t>(t & 0xFFU);
        t >>= 8;
    }
    x[0] = static_cast<uint8_t>(t);
}

__aicore__ inline void Base2b(uint32_t *v, const uint8_t *x, uint32_t b, uint32_t v_len)
{
    uint32_t j = 0;
    uint32_t l = 0;
    uint32_t t = 0;
    const uint32_t m = (1U << b) - 1U;
    for (uint32_t i = 0; i < v_len; ++i) {
        while (l < b) {
            t = (t << 8) + x[j++];
            l += 8U;
        }
        l -= b;
        v[i] = (t >> l) & m;
    }
}

__aicore__ inline void WotsCsum(uint32_t *vm, const uint8_t *m)
{
    Base2b(vm, m, kLgW, kLen1);
    uint32_t csum = 0;
    const uint32_t t = kW - 1U;
    for (uint32_t i = 0; i < kLen1; ++i) {
        csum += t - vm[i];
    }
    csum <<= (8U - ((kLen2 * kLgW) & 7U)) & 7U;
    const uint32_t nbytes = (kLen2 * kLgW + 7U) / 8U;
    uint8_t buf[4] = {0, 0, 0, 0};
    ToByte(buf, csum, nbytes);
    Base2b(&vm[kLen1], buf, kLgW, kLen2);
}

__aicore__ inline void WotsSign(Ctx &c, uint8_t *sig, const uint8_t *m)
{
    uint32_t vm[kLen];
    WotsCsum(vm, m);
    for (uint32_t i = 0; i < kLen; ++i) {
        AdrsSetChain(c, i);
        WotsChain(c, sig, vm[i]);
        sig += kN;
    }
}

__aicore__ inline void WotsPkFromSig(Ctx &c, uint8_t *pk, const uint8_t *sig, const uint8_t *m)
{
    uint32_t vm[kLen];
    uint8_t tmp[kLen * kN];
    WotsCsum(vm, m);
    const uint32_t t = kW - 1U;
    for (uint32_t i = 0; i < kLen; ++i) {
        AdrsSetChain(c, i);
        Chain(c, tmp + i * kN, sig + i * kN, vm[i], t - vm[i]);
    }
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
    ShakeT(c, pk, tmp, kLen * kN);
}

#if defined(SLH_WOTS_PK_BATCH)
#include "slh_wots_pk_batch.hpp"
#endif

__aicore__ inline void XmssNode(Ctx &c, uint8_t *node, uint32_t i, uint32_t z)
{
    uint8_t h[kMaxHp][kN];
    uint8_t tmp[kLen * kN];
    int p = -1;
    i <<= z;
    const uint32_t w1 = kW - 1U;
    const uint32_t leaves = 1U << z;
#if defined(SLH_WOTS_PK_BATCH)
    WotsPkBatchScratch wotsUb{};
    WotsPkBatchInit(wotsUb);
#endif
    for (uint32_t j = 0; j < leaves; ++j) {
        AdrsSetKeyPair(c, i);
#if defined(SLH_WOTS_PK_BATCH)
        WotsPkChainsFillBatch(c, wotsUb, tmp);
        (void)w1;
#else
        uint8_t *skp = tmp;
        for (uint32_t k = 0; k < kLen; ++k) {
            AdrsSetChain(c, k);
            WotsChain(c, skp, w1);
            skp += kN;
        }
#endif
        AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
        uint8_t *h0 = (p >= 0) ? h[p] : node;
        p++;
        ShakeT(c, h0, tmp, kLen * kN);
        for (uint32_t kk = 0; (j >> kk) & 1U; ++kk) {
            AdrsSetTypeClear(c, ADRS_TREE);
            AdrsSetTreeHeight(c, kk + 1U);
            AdrsSetTreeIndex(c, i >> (kk + 1U));
            p--;
            h0 = (p >= 1) ? h[p - 1] : node;
            ShakeH(c, h0, h0, h[p]);
        }
        i++;
    }
}

__aicore__ inline uint32_t XmssSign(Ctx &c, uint8_t *sx, const uint8_t *m, uint32_t idx)
{
    uint32_t sx_sz = kLen * kN;
    uint8_t *auth = sx + sx_sz;
    for (uint32_t j = 0; j < c.prm.hp; ++j) {
        const uint32_t k = (idx >> j) ^ 1U;
        XmssNode(c, auth, k, j);
        auth += kN;
    }
    sx_sz += c.prm.hp * kN;
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_HASH);
    AdrsSetKeyPair(c, idx);
    WotsSign(c, sx, m);
    return sx_sz;
}

__aicore__ inline void XmssPkFromSig(Ctx &c, uint8_t *root, uint32_t idx, const uint8_t *sig,
                                     const uint8_t *m)
{
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_HASH);
    AdrsSetKeyPair(c, idx);
    WotsPkFromSig(c, root, sig, m);
    AdrsSetTypeClear(c, ADRS_TREE);
    const uint8_t *auth = sig + kLen * kN;
    for (uint32_t k = 0; k < c.prm.hp; ++k) {
        AdrsSetTreeHeight(c, k + 1U);
        AdrsSetTreeIndex(c, idx >> (k + 1U));
        if (((idx >> k) & 1U) == 0U) {
            ShakeH(c, root, root, auth);
        } else {
            ShakeH(c, root, auth, root);
        }
        auth += kN;
    }
}

__aicore__ inline uint32_t HtSign(Ctx &c, uint8_t *sh, uint8_t *m, uint64_t i_tree, uint32_t i_leaf)
{
    AdrsZero(c);
    AdrsSetTreeAddress(c, i_tree);
    const uint32_t sx_sz = XmssSign(c, sh, m, i_leaf);
    for (uint32_t j = 1; j < c.prm.d; ++j) {
        XmssPkFromSig(c, m, i_leaf, sh, m);
        sh += sx_sz;
        i_leaf = static_cast<uint32_t>(i_tree & ((1U << c.prm.hp) - 1U));
        i_tree >>= c.prm.hp;
        AdrsSetLayer(c, j);
        AdrsSetTreeAddress(c, i_tree);
        XmssSign(c, sh, m, i_leaf);
    }
    return sx_sz * c.prm.d;
}

__aicore__ inline int HtVerify(Ctx &c, const uint8_t *m, const uint8_t *sig_ht, uint64_t i_tree,
                               uint32_t i_leaf)
{
    uint8_t node[kN];
    AdrsZero(c);
    AdrsSetTreeAddress(c, i_tree);
    XmssPkFromSig(c, node, i_leaf, sig_ht, m);
    const uint32_t st_sz = (c.prm.hp + kLen) * kN;
    for (uint32_t j = 1; j < c.prm.d; ++j) {
        i_leaf = static_cast<uint32_t>(i_tree & ((1U << c.prm.hp) - 1U));
        i_tree >>= c.prm.hp;
        AdrsSetLayer(c, j);
        AdrsSetTreeAddress(c, i_tree);
        sig_ht += st_sz;
        XmssPkFromSig(c, node, i_leaf, sig_ht, node);
    }
    return MemCmp(node, c.pk_root, kN) == 0 ? 1 : 0;
}

__aicore__ inline void ForsNode(Ctx &c, uint8_t *node, uint32_t i, uint32_t z)
{
    uint8_t h[kMaxA][kN];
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
            ShakeH(c, h0, h0, h[p]);
        }
        i++;
    }
}

__aicore__ inline uint32_t ForsSignScalar(Ctx &c, uint8_t *sf, const uint8_t *md)
{
    uint32_t vi[kMaxK];
    Base2b(vi, md, c.prm.a, c.prm.k);
    for (uint32_t i = 0; i < c.prm.k; ++i) {
        AdrsSetTreeIndex(c, (i << c.prm.a) + vi[i]);
        ForsHash(c, sf, 0U);
        sf += kN;
        for (uint32_t j = 0; j < c.prm.a; ++j) {
            const uint32_t s = (vi[i] >> j) ^ 1U;
            ForsNode(c, sf, (i << (c.prm.a - j)) + s, j);
            sf += kN;
        }
    }
    return kN * c.prm.k * (1U + c.prm.a);
}

#if defined(SLH_FORS_PRF_BATCH)
#include "slh_fors_prf_batch.hpp"
__aicore__ inline uint32_t ForsSign(Ctx &c, uint8_t *sf, const uint8_t *md)
{
    return ForsSignPrfBatch(c, sf, md);
}
#else
__aicore__ inline uint32_t ForsSign(Ctx &c, uint8_t *sf, const uint8_t *md)
{
    return ForsSignScalar(c, sf, md);
}
#endif

__aicore__ inline void ForsPkFromSig(Ctx &c, uint8_t *pk, const uint8_t *sf, const uint8_t *md)
{
    uint32_t vi[kMaxK];
    uint8_t root[kMaxK * kN];
    Base2b(vi, md, c.prm.a, c.prm.k);
    uint8_t *node = root;
    for (uint32_t i = 0; i < c.prm.k; ++i) {
        AdrsSetTreeHeight(c, 0U);
        uint32_t idx = (i << c.prm.a) + vi[i];
        AdrsSetTreeIndex(c, idx);
        ShakeF(c, node, sf);
        sf += kN;
        for (uint32_t j = 0; j < c.prm.a; ++j) {
            AdrsSetTreeHeight(c, j + 1U);
            AdrsSetTreeIndex(c, idx >> (j + 1U));
            if (((vi[i] >> j) & 1U) == 0U) {
                ShakeH(c, node, node, sf);
            } else {
                ShakeH(c, node, sf, node);
            }
            sf += kN;
        }
        node += kN;
    }
    AdrsSetTypeClearNotKp(c, ADRS_FORS_ROOTS);
    ShakeT(c, pk, root, c.prm.k * kN);
}

__aicore__ inline void SplitDigest(Ctx &c, uint64_t *i_tree, uint32_t *i_leaf, const uint8_t *digest)
{
    const uint32_t md_sz = (c.prm.k * c.prm.a + 7U) / 8U;
    const uint8_t *pi_tree = digest + md_sz;
    const uint32_t i_tree_sz = (c.prm.h - c.prm.hp + 7U) / 8U;
    const uint32_t i_leaf_sz = (c.prm.hp + 7U) / 8U;
    const uint8_t *pi_leaf = pi_tree + i_tree_sz;
    *i_tree = ToInt(pi_tree, i_tree_sz);
    *i_leaf = static_cast<uint32_t>(ToInt(pi_leaf, i_leaf_sz));
    if ((c.prm.h - c.prm.hp) != 64U) {
        *i_tree &= (UINT64_C(1) << (c.prm.h - c.prm.hp)) - UINT64_C(1);
    }
    *i_leaf &= (1U << c.prm.hp) - 1U;
}

__aicore__ inline void InitFromSk(Ctx &c, ParamId id, const uint8_t *sk)
{
    c.prm = GetParams(id);
    MemCpy(c.sk_seed, sk, kN);
    MemCpy(c.sk_prf, sk + kN, kN);
    MemCpy(c.pk_seed, sk + 2U * kN, kN);
    MemCpy(c.pk_root, sk + 3U * kN, kN);
}
__aicore__ inline void InitFromPk(Ctx &c, ParamId id, const uint8_t *pk)
{
    c.prm = GetParams(id);
    MemSet0(c.sk_seed, kN);
    MemSet0(c.sk_prf, kN);
    MemCpy(c.pk_seed, pk, kN);
    MemCpy(c.pk_root, pk + kN, kN);
}

__aicore__ inline void KeygenInternal(ParamId id, const uint8_t *seed3, uint8_t *pk, uint8_t *sk)
{
    Ctx c{};
    c.prm = GetParams(id);
    MemCpy(c.sk_seed, seed3, kN);
    MemCpy(c.pk_seed, seed3 + 2U * kN, kN);
    MemCpy(sk, seed3, kN);
    MemCpy(sk + kN, seed3 + kN, kN);
    MemCpy(sk + 2U * kN, seed3 + 2U * kN, kN);
    MemSet0(sk + 3U * kN, kN);
    AdrsZero(c);
    AdrsSetLayer(c, c.prm.d - 1U);
    MemCpy(pk, c.pk_seed, kN);
    XmssNode(c, pk + kN, 0U, c.prm.hp);
    MemCpy(sk + 3U * kN, pk + kN, kN);
}

__aicore__ inline void WotsPkgenLeaf0(ParamId id, const uint8_t *seed3, uint8_t *out)
{
    Ctx c{};
    c.prm = GetParams(id);
    MemCpy(c.sk_seed, seed3, kN);
    MemCpy(c.pk_seed, seed3 + 2U * kN, kN);
    uint8_t tmp[kLen * kN];
    AdrsZero(c);
    AdrsSetLayer(c, c.prm.d - 1U);
    AdrsSetKeyPair(c, 0U);
#if defined(SLH_WOTS_PK_BATCH)
    WotsPkBatchScratch wotsUb{};
    WotsPkBatchInit(wotsUb);
    WotsPkChainsFillBatch(c, wotsUb, tmp);
    // T 默认仍 OneShot：ProcessInline T（WotsPkShakeTBatch）在 SIM 上更慢
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
    ShakeT(c, out, tmp, kLen * kN);
#else
    const uint32_t w1 = kW - 1U;
    uint8_t *skp = tmp;
    for (uint32_t k = 0; k < kLen; ++k) {
        AdrsSetChain(c, k);
        WotsChain(c, skp, w1);
        skp += kN;
    }
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
    ShakeT(c, out, tmp, kLen * kN);
#endif
}

/** Alg.19 slh_sign_internal；返回签名字节数 */
__aicore__ inline uint32_t SignInternal(ParamId id, const uint8_t *sk, const uint8_t *msg,
                                        uint32_t m_sz, const uint8_t *addrnd, uint8_t *sig)
{
    Ctx c{};
    InitFromSk(c, id, sk);
    const uint8_t *opt = (addrnd != nullptr) ? addrnd : c.pk_seed;
    ShakePrfMsg(c, sig, opt, msg, m_sz);
    uint8_t digest[kMaxM];
    ShakeHMsg(c, digest, sig, msg, m_sz);

    uint64_t i_tree = 0;
    uint32_t i_leaf = 0;
    SplitDigest(c, &i_tree, &i_leaf, digest);
    AdrsZero(c);
    AdrsSetTreeAddress(c, i_tree);
    AdrsSetTypeClearNotKp(c, ADRS_FORS_TREE);
    AdrsSetKeyPair(c, i_leaf);

    uint8_t *sig_body = sig + kN;
    const uint32_t fors_sz = ForsSign(c, sig_body, digest);
    uint8_t pk_fors[kN];
    ForsPkFromSig(c, pk_fors, sig_body, digest);
    const uint32_t ht_sz = HtSign(c, sig_body + fors_sz, pk_fors, i_tree, i_leaf);
    return kN + fors_sz + ht_sz;
}

/** Alg.20 slh_verify_internal；返回 1=accept / 0=reject */
__aicore__ inline int VerifyInternal(ParamId id, const uint8_t *pk, const uint8_t *msg,
                                     uint32_t m_sz, const uint8_t *sig, uint32_t sig_sz)
{
    Ctx c{};
    InitFromPk(c, id, pk);
    if (sig_sz != SigBytesFromParams(c.prm)) {
        return 0;
    }
    uint8_t digest[kMaxM];
    ShakeHMsg(c, digest, sig, msg, m_sz);
    uint64_t i_tree = 0;
    uint32_t i_leaf = 0;
    SplitDigest(c, &i_tree, &i_leaf, digest);
    const uint8_t *sig_fors = sig + kN;
    const uint8_t *sig_ht = sig + (1U + c.prm.k * (1U + c.prm.a)) * kN;
    AdrsZero(c);
    AdrsSetTreeAddress(c, i_tree);
    AdrsSetTypeClearNotKp(c, ADRS_FORS_TREE);
    AdrsSetKeyPair(c, i_leaf);
    uint8_t pk_fors[kN];
    ForsPkFromSig(c, pk_fors, sig_fors, digest);
    return HtVerify(c, pk_fors, sig_ht, i_tree, i_leaf);
}

} // namespace slh128
