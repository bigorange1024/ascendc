/**
 * @file dsa_gm_stages.hpp
 * @brief KeyGen AIV 三阶段：Sample / Matvec+Reduce32 / Pack（无 NTT 引擎）。
 */
#pragma once
#include "dsa_gm_helpers.hpp"

namespace mldsa65_cube {

__aicore__ inline void KeyGenSample(GM_ADDR seedGm, GM_ADDR wsGm)
{
    __gm__ uint8_t *seedIn = reinterpret_cast<__gm__ uint8_t *>(seedGm);
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *s1 = ws + kWsS1;
    __gm__ int32_t *s2 = ws + kWsS2;

    uint8_t expandIn[34];
    for (int i = 0; i < kSeedBytes; ++i) {
        expandIn[i] = seedIn[i];
    }
    expandIn[kSeedBytes + 0] = static_cast<uint8_t>(kK);
    expandIn[kSeedBytes + 1] = static_cast<uint8_t>(kL);
    uint8_t expandOut[2 * kSeedBytes + kCrhBytes];
    Shake256OneShot(expandOut, static_cast<uint32_t>(sizeof(expandOut)), expandIn, 34);

    for (int i = 0; i < 32; ++i) {
        wsBytes[kWsRhoOff + i] = expandOut[i];
    }
    for (int i = 0; i < 64; ++i) {
        wsBytes[kWsRhoPrimeOff + i] = expandOut[32 + i];
    }
    for (int i = 0; i < 32; ++i) {
        wsBytes[kWsKeyOff + i] = expandOut[32 + 64 + i];
    }

    uint8_t rhoprime[64];
    for (int i = 0; i < 64; ++i) {
        rhoprime[i] = expandOut[32 + i];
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
}

/** 读 ŝ1 与 ρ，写 acc[k]（已 Reduce32，供 Cube INTT）。 */
__aicore__ inline void KeyGenMatvecReduce(GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *s1hat = ws + kWsS1Hat;
    __gm__ int32_t *accGm = ws + kWsAcc;
    uint8_t rho[32];
    for (int i = 0; i < 32; ++i) {
        rho[i] = wsBytes[kWsRhoOff + i];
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
        CopyLocalToGm(accGm + i * kN, acc);
    }
}

/** t 已在 kWsT（INTT 后）；做 Power2Round + pk/sk pack。 */
/**
 * Pack pk/sk：本地拼装 + DataCopy。
 * 背景：NPU MULTI_INST 下标量 `__gm__ uint8` 写 pk 可留在核内 DCache——
 * 同核读得到（tr 正确 → sk 绿）但 Host D2H 见 0（pk 槽空）。
 */
__aicore__ inline void KeyGenPack(GM_ADDR pkGm, GM_ADDR skGm, GM_ADDR wsGm)
{
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsGm);
    __gm__ uint8_t *wsBytes = reinterpret_cast<__gm__ uint8_t *>(wsGm);
    __gm__ int32_t *s1 = ws + kWsS1;
    __gm__ int32_t *s2 = ws + kWsS2;
    __gm__ int32_t *tGm = ws + kWsT;
    __gm__ int32_t *t0Gm = ws + kWsT0;

    uint8_t rho[32];
    uint8_t key[32];
    for (int i = 0; i < 32; ++i) {
        rho[i] = wsBytes[kWsRhoOff + i];
        key[i] = wsBytes[kWsKeyOff + i];
    }

    int32_t poly[kN];
    for (int i = 0; i < kK; ++i) {
        int32_t tLocal[kN];
        int32_t s2Local[kN];
        int32_t t0Local[kN];
        CopyGmToLocal(tLocal, tGm + i * kN);
        CopyGmToLocal(s2Local, s2 + i * kN);
        for (int c = 0; c < kN; ++c) {
            int32_t v = Caddq(tLocal[c] + s2Local[c]);
            int32_t a0;
            int32_t a1 = Power2Round(&a0, v);
            t0Local[c] = a0;
            tLocal[c] = a1;
        }
        CopyLocalToGm(tGm + i * kN, tLocal);
        CopyLocalToGm(t0Gm + i * kN, t0Local);
    }

    alignas(4) uint8_t pkLocal[kPublicKeyBytesAligned];
    for (int i = 0; i < kPublicKeyBytesAligned; ++i) {
        pkLocal[i] = 0;
    }
    for (int i = 0; i < kSeedBytes; ++i) {
        pkLocal[i] = rho[i];
    }
    for (int i = 0; i < kK; ++i) {
        CopyGmToLocal(poly, tGm + i * kN);
        PolyT1Pack(pkLocal + kSeedBytes + i * kPolyT1PackedBytes, poly);
    }

    ShakeState st;
    ShakeClear(st);
    st.rate = kShake256Rate;
    uint32_t off = 0;
    const uint32_t pkLen = static_cast<uint32_t>(kPublicKeyBytes);
    uint8_t block[kShake256Rate];
    while (off + kShake256Rate <= pkLen) {
        for (uint32_t bi = 0; bi < kShake256Rate; ++bi) {
            block[bi] = pkLocal[off + bi];
        }
        XorBytes(st.a, block, kShake256Rate);
        KeccakF1600Kernel::PermuteChain(st.a);
        off += kShake256Rate;
    }
    const uint32_t rem = pkLen - off;
    for (uint32_t bi = 0; bi < rem; ++bi) {
        block[bi] = pkLocal[off + bi];
    }
    XorBytes(st.a, block, rem);
    st.pos = rem;
    ShakeFinalize(st);
    uint8_t tr[64];
    ShakeSqueeze(st, tr, 64);

    alignas(4) uint8_t skLocal[kSecretKeyBytesAligned];
    for (int i = 0; i < kSecretKeyBytesAligned; ++i) {
        skLocal[i] = 0;
    }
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

    CopyAlignedBytesToGm(pkGm, pkLocal, kPublicKeyBytesAligned);
    CopyAlignedBytesToGm(skGm, skLocal, kSecretKeyBytesAligned);
}

} // namespace mldsa65_cube
