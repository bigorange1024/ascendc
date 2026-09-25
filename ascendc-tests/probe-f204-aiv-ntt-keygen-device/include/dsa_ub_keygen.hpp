/**
 * @file dsa_ub_keygen.hpp
 * @brief ML-DSA-87 KeyGen_internal — 全程 UB 驻留（TBuf），仅首尾 DataCopy 碰 GM。
 *
 * cannbot-skills：
 *   - npu-arch：DAV_2201 AIV UB ≈ 192KB；本布局 kUbTotalBytes ≪ 192KB
 *   - api-buffer：纯计算 → TBuf&lt;VECCALC&gt;；中间量不进 GM
 *   - api-datacopy：书挡用 DataCopy + PipeBarrier；计算段禁止 GM Get/SetValue
 *
 * I/O：seed(GM)→UB → 全链（UB）→ pk/sk(UB)→GM。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "shake_inc.hpp"
#include "zetas.hpp"

#include <cstdint>

using namespace AscendC;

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

__aicore__ inline void NttFwd(LocalTensor<int32_t> vec, unsigned base)
{
    unsigned int len, start, j, kk = 0;
    for (len = 128; len > 0; len >>= 1) {
        for (start = 0; start < static_cast<unsigned>(kN); start = j + len) {
            const int32_t zeta = kZetas[++kk];
            for (j = start; j < start + len; ++j) {
                const int32_t t = MontgomeryReduce(
                    static_cast<int64_t>(zeta) * static_cast<int64_t>(vec.GetValue(base + j + len)));
                vec.SetValue(base + j + len, vec.GetValue(base + j) - t);
                vec.SetValue(base + j, vec.GetValue(base + j) + t);
            }
        }
    }
}

__aicore__ inline void NttInvTomont(LocalTensor<int32_t> vec, unsigned base)
{
    unsigned int start, len, j, kk = 256;
    for (len = 1; len < static_cast<unsigned>(kN); len <<= 1) {
        for (start = 0; start < static_cast<unsigned>(kN); start = j + len) {
            const int32_t zeta = -kZetas[--kk];
            for (j = start; j < start + len; ++j) {
                const int32_t t = vec.GetValue(base + j);
                vec.SetValue(base + j, t + vec.GetValue(base + j + len));
                vec.SetValue(base + j + len, t - vec.GetValue(base + j + len));
                vec.SetValue(base + j + len,
                             MontgomeryReduce(static_cast<int64_t>(zeta) *
                                              static_cast<int64_t>(vec.GetValue(base + j + len))));
            }
        }
    }
    for (j = 0; j < static_cast<unsigned>(kN); ++j) {
        vec.SetValue(base + j, MontgomeryReduce(static_cast<int64_t>(kInvNttF) *
                                                static_cast<int64_t>(vec.GetValue(base + j))));
    }
}

__aicore__ inline unsigned RejUniform(LocalTensor<int32_t> a, unsigned base, unsigned len,
                                      const uint8_t *buf, unsigned buflen)
{
    unsigned ctr = 0, pos = 0;
    while (ctr < len && pos + 3 <= buflen) {
        uint32_t t = buf[pos] | (static_cast<uint32_t>(buf[pos + 1]) << 8) |
                     (static_cast<uint32_t>(buf[pos + 2]) << 16);
        pos += 3;
        t &= 0x7FFFFFu;
        if (t < static_cast<uint32_t>(kQ)) {
            a.SetValue(base + ctr, static_cast<int32_t>(t));
            ++ctr;
        }
    }
    return ctr;
}

__aicore__ inline unsigned RejEta(LocalTensor<int32_t> a, unsigned base, unsigned len,
                                  const uint8_t *buf, unsigned buflen)
{
    unsigned ctr = 0, pos = 0;
    while (ctr < len && pos < buflen) {
        uint32_t t0 = buf[pos] & 0x0FU;
        uint32_t t1 = buf[pos++] >> 4;
        if (t0 < 15U) {
            t0 = t0 - ((205U * t0) >> 10) * 5U;
            a.SetValue(base + ctr, 2 - static_cast<int32_t>(t0));
            ++ctr;
        }
        if (t1 < 15U && ctr < len) {
            t1 = t1 - ((205U * t1) >> 10) * 5U;
            a.SetValue(base + ctr, 2 - static_cast<int32_t>(t1));
            ++ctr;
        }
    }
    return ctr;
}

__aicore__ inline void PolyUniform(LocalTensor<int32_t> a, unsigned base, const uint8_t rho[32],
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
    uint8_t buf[kShake128Rate + 2];
    unsigned ctr = 0;
    for (int blk = 0; blk < 5 && ctr < static_cast<unsigned>(kN); ++blk) {
        ShakeSqueeze(st, buf, kShake128Rate);
        ctr += RejUniform(a, base + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake128Rate);
    }
    while (ctr < static_cast<unsigned>(kN)) {
        ShakeSqueeze(st, buf, kShake128Rate);
        ctr += RejUniform(a, base + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake128Rate);
    }
}

__aicore__ inline void PolyUniformEta(LocalTensor<int32_t> a, unsigned base, const uint8_t rhoprime[64],
                                      uint16_t nonce)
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
    unsigned ctr = RejEta(a, base, kN, buf, kShake256Rate);
    while (ctr < static_cast<unsigned>(kN)) {
        ShakeSqueeze(st, buf, kShake256Rate);
        ctr += RejEta(a, base + ctr, static_cast<unsigned>(kN) - ctr, buf, kShake256Rate);
    }
}

__aicore__ inline void PolyEtaPack(LocalTensor<uint8_t> r, unsigned rOff, LocalTensor<int32_t> a,
                                   unsigned aBase)
{
    for (int i = 0; i < kN / 8; ++i) {
        uint8_t t[8];
        for (int j = 0; j < 8; ++j) {
            t[j] = static_cast<uint8_t>(kEta - a.GetValue(aBase + 8 * i + j));
        }
        r.SetValue(rOff + 3 * i + 0, static_cast<uint8_t>((t[0] >> 0) | (t[1] << 3) | (t[2] << 6)));
        r.SetValue(rOff + 3 * i + 1,
                   static_cast<uint8_t>((t[2] >> 2) | (t[3] << 1) | (t[4] << 4) | (t[5] << 7)));
        r.SetValue(rOff + 3 * i + 2, static_cast<uint8_t>((t[5] >> 1) | (t[6] << 2) | (t[7] << 5)));
    }
}

__aicore__ inline void PolyT1Pack(LocalTensor<uint8_t> r, unsigned rOff, LocalTensor<int32_t> a,
                                  unsigned aBase)
{
    for (int i = 0; i < kN / 4; ++i) {
        const int32_t a0 = a.GetValue(aBase + 4 * i + 0);
        const int32_t a1 = a.GetValue(aBase + 4 * i + 1);
        const int32_t a2 = a.GetValue(aBase + 4 * i + 2);
        const int32_t a3 = a.GetValue(aBase + 4 * i + 3);
        r.SetValue(rOff + 5 * i + 0, static_cast<uint8_t>(a0 >> 0));
        r.SetValue(rOff + 5 * i + 1, static_cast<uint8_t>((a0 >> 8) | (a1 << 2)));
        r.SetValue(rOff + 5 * i + 2, static_cast<uint8_t>((a1 >> 6) | (a2 << 4)));
        r.SetValue(rOff + 5 * i + 3, static_cast<uint8_t>((a2 >> 4) | (a3 << 6)));
        r.SetValue(rOff + 5 * i + 4, static_cast<uint8_t>(a3 >> 2));
    }
}

__aicore__ inline void PolyT0Pack(LocalTensor<uint8_t> r, unsigned rOff, LocalTensor<int32_t> a,
                                  unsigned aBase)
{
    const uint32_t half = 1u << (kD - 1);
    for (int i = 0; i < kN / 8; ++i) {
        uint32_t t[8];
        for (int j = 0; j < 8; ++j) {
            t[j] = half - static_cast<uint32_t>(a.GetValue(aBase + 8 * i + j));
        }
        r.SetValue(rOff + 13 * i + 0, static_cast<uint8_t>(t[0]));
        r.SetValue(rOff + 13 * i + 1, static_cast<uint8_t>((t[0] >> 8) | (t[1] << 5)));
        r.SetValue(rOff + 13 * i + 2, static_cast<uint8_t>(t[1] >> 3));
        r.SetValue(rOff + 13 * i + 3, static_cast<uint8_t>((t[1] >> 11) | (t[2] << 2)));
        r.SetValue(rOff + 13 * i + 4, static_cast<uint8_t>((t[2] >> 6) | (t[3] << 7)));
        r.SetValue(rOff + 13 * i + 5, static_cast<uint8_t>(t[3] >> 1));
        r.SetValue(rOff + 13 * i + 6, static_cast<uint8_t>((t[3] >> 9) | (t[4] << 4)));
        r.SetValue(rOff + 13 * i + 7, static_cast<uint8_t>(t[4] >> 4));
        r.SetValue(rOff + 13 * i + 8, static_cast<uint8_t>((t[4] >> 12) | (t[5] << 1)));
        r.SetValue(rOff + 13 * i + 9, static_cast<uint8_t>((t[5] >> 7) | (t[6] << 6)));
        r.SetValue(rOff + 13 * i + 10, static_cast<uint8_t>(t[6] >> 2));
        r.SetValue(rOff + 13 * i + 11, static_cast<uint8_t>((t[6] >> 10) | (t[7] << 3)));
        r.SetValue(rOff + 13 * i + 12, static_cast<uint8_t>(t[7] >> 5));
    }
}

class MlDsa87KeygenUb {
public:
    __aicore__ inline void Run(GM_ADDR seedGm, GM_ADDR pkGm, GM_ADDR skGm)
    {
        pipe.InitBuffer(calcBuf, kUbTotalBytes);

        LocalTensor<uint8_t> seedUb = calcBuf.GetWithOffset<uint8_t>(kSeedBytes, kUbSeedOff);
        LocalTensor<int32_t> s1 = calcBuf.GetWithOffset<int32_t>(kL * kN, kUbS1Off);
        LocalTensor<int32_t> s2 = calcBuf.GetWithOffset<int32_t>(kK * kN, kUbS2Off);
        LocalTensor<int32_t> s1hat = calcBuf.GetWithOffset<int32_t>(kL * kN, kUbS1HatOff);
        LocalTensor<int32_t> t1 = calcBuf.GetWithOffset<int32_t>(kK * kN, kUbT1Off);
        LocalTensor<int32_t> t0 = calcBuf.GetWithOffset<int32_t>(kK * kN, kUbT0Off);
        LocalTensor<int32_t> aPoly = calcBuf.GetWithOffset<int32_t>(kN, kUbAOff);
        LocalTensor<int32_t> acc = calcBuf.GetWithOffset<int32_t>(kN, kUbAccOff);
        LocalTensor<uint8_t> pkUb = calcBuf.GetWithOffset<uint8_t>(kPublicKeyBytes, kUbPkOff);
        LocalTensor<uint8_t> skUb = calcBuf.GetWithOffset<uint8_t>(kSecretKeyBytes, kUbSkOff);

        // 书挡 IN
        GlobalTensor<uint8_t> seedG;
        seedG.SetGlobalBuffer((__gm__ uint8_t *)seedGm, kSeedBytes);
        DataCopy(seedUb, seedG, kSeedBytes);
        PipeBarrier<PIPE_ALL>();

        // —— 计算段：零 GM ——
        uint8_t expandIn[34];
        for (int i = 0; i < kSeedBytes; ++i) {
            expandIn[i] = seedUb.GetValue(i);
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

        for (int i = 0; i < kL; ++i) {
            PolyUniformEta(s1, static_cast<unsigned>(i * kN), rhoprime, static_cast<uint16_t>(i));
        }
        for (int i = 0; i < kK; ++i) {
            PolyUniformEta(s2, static_cast<unsigned>(i * kN), rhoprime,
                           static_cast<uint16_t>(kL + i));
        }

        for (int i = 0; i < kL; ++i) {
            const unsigned base = static_cast<unsigned>(i * kN);
            for (int c = 0; c < kN; ++c) {
                s1hat.SetValue(base + c, s1.GetValue(base + c));
            }
            NttFwd(s1hat, base);
        }

        for (int i = 0; i < kK; ++i) {
            for (int c = 0; c < kN; ++c) {
                acc.SetValue(c, 0);
            }
            for (int jj = 0; jj < kL; ++jj) {
                PolyUniform(aPoly, 0, rho, static_cast<uint16_t>((i << 8) + jj));
                const unsigned sBase = static_cast<unsigned>(jj * kN);
                for (int c = 0; c < kN; ++c) {
                    const int32_t prod =
                        MontgomeryReduce(static_cast<int64_t>(aPoly.GetValue(c)) *
                                         static_cast<int64_t>(s1hat.GetValue(sBase + c)));
                    acc.SetValue(c, acc.GetValue(c) + prod);
                }
            }
            for (int c = 0; c < kN; ++c) {
                acc.SetValue(c, Reduce32(acc.GetValue(c)));
            }
            NttInvTomont(acc, 0);
            const unsigned tBase = static_cast<unsigned>(i * kN);
            for (int c = 0; c < kN; ++c) {
                const int32_t v = Caddq(acc.GetValue(c) + s2.GetValue(tBase + c));
                int32_t a0;
                const int32_t a1 = Power2Round(&a0, v);
                t0.SetValue(tBase + c, a0);
                t1.SetValue(tBase + c, a1);
            }
        }

        for (int i = 0; i < kSeedBytes; ++i) {
            pkUb.SetValue(i, rho[i]);
        }
        for (int i = 0; i < kK; ++i) {
            PolyT1Pack(pkUb, static_cast<unsigned>(kSeedBytes + i * kPolyT1PackedBytes), t1,
                       static_cast<unsigned>(i * kN));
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
                    block[bi] = pkUb.GetValue(off + bi);
                }
                XorBytes(st.a, block, kShake256Rate);
                KeccakF1600Kernel::PermuteChain(st.a);
                off += kShake256Rate;
            }
            const uint32_t rem = pkLen - off;
            for (uint32_t bi = 0; bi < rem; ++bi) {
                block[bi] = pkUb.GetValue(off + bi);
            }
            XorBytes(st.a, block, rem);
            st.pos = rem;
            ShakeFinalize(st);
            uint8_t tr[64];
            ShakeSqueeze(st, tr, 64);

            unsigned p = 0;
            for (int i = 0; i < kSeedBytes; ++i) {
                skUb.SetValue(p++, rho[i]);
            }
            for (int i = 0; i < kSeedBytes; ++i) {
                skUb.SetValue(p++, key[i]);
            }
            for (int i = 0; i < kTrBytes; ++i) {
                skUb.SetValue(p++, tr[i]);
            }
            for (int i = 0; i < kL; ++i) {
                PolyEtaPack(skUb, p + static_cast<unsigned>(i * kPolyEtaPackedBytes), s1,
                            static_cast<unsigned>(i * kN));
            }
            p += static_cast<unsigned>(kL * kPolyEtaPackedBytes);
            for (int i = 0; i < kK; ++i) {
                PolyEtaPack(skUb, p + static_cast<unsigned>(i * kPolyEtaPackedBytes), s2,
                            static_cast<unsigned>(i * kN));
            }
            p += static_cast<unsigned>(kK * kPolyEtaPackedBytes);
            for (int i = 0; i < kK; ++i) {
                PolyT0Pack(skUb, p + static_cast<unsigned>(i * kPolyT0PackedBytes), t0,
                           static_cast<unsigned>(i * kN));
            }
        }

        PipeBarrier<PIPE_ALL>();

        // 书挡 OUT
        GlobalTensor<uint8_t> pkG, skG;
        pkG.SetGlobalBuffer((__gm__ uint8_t *)pkGm, kPublicKeyBytes);
        skG.SetGlobalBuffer((__gm__ uint8_t *)skGm, kSecretKeyBytes);
        DataCopy(pkG, pkUb, kPublicKeyBytes);
        DataCopy(skG, skUb, kSecretKeyBytes);
        PipeBarrier<PIPE_ALL>();
    }

private:
    TPipe pipe;
    TBuf<TPosition::VECCALC> calcBuf;
};

} // namespace mldsa87_device
