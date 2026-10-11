/**
 * @file fips205_device_sha2.hpp
 * @brief FIPS 205 §11.2 SLH-DSA-SHA2 设备侧哈希实例（对齐 liboqs `slh_sha2.c`）。
 *
 * - ADRSc：32B ADRS → 22B 压缩地址
 * - state_seeded：预吸收 PK.seed‖0* 到一块（SHA-256: 64B；SHA-512: 128B）
 * - 128（n=16）：F/PRF/H/T/Hmsg/PRFmsg 均 SHA-256 族
 * - 192/256（n=24/32）：F/PRF → SHA-256；H/T/Hmsg/PRFmsg → SHA-512 族
 */
#pragma once

#include "mgf1.hpp"
#include "sha256_scalar.hpp"
#include "sha512_scalar.hpp"

#include <cstdint>

namespace Fips205Sha2 {

constexpr uint32_t kAdrsBytes = 32U;
constexpr uint32_t kAdrscBytes = 22U;
constexpr uint32_t kMaxN = 32U;

/** FIPS 205 / liboqs：ADRSc ← ADRS[3] ‖ ADRS[8..15] ‖ ADRS[19..31] */
__aicore__ inline void Adrsc22(uint8_t ac[22], const uint8_t adrs[32])
{
    ac[0] = adrs[3];
    for (uint32_t i = 0; i < 8U; ++i) {
        ac[i + 1U] = adrs[i + 8U];
    }
    for (uint32_t i = 0; i < 13U; ++i) {
        ac[i + 9U] = adrs[i + 19U];
    }
}

struct SeededSha2 {
    uint32_t n;
    uint32_t useSha512; /* n>16 → H/T 等走 512 */
    uint32_t sha256State[8];
    uint64_t sha512State[8];
    uint8_t pkSeed[kMaxN];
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

/** 预吸收 PK.seed‖zeros（64−n 或 128−n）。 */
__aicore__ inline void InitSeeded(SeededSha2 &st, const uint8_t *pkSeed, uint32_t n)
{
    st.n = n;
    st.useSha512 = (n > 16U) ? 1U : 0U;
    MemCpy(st.pkSeed, pkSeed, n);
    Sha2Kernel::Sha256SeedState(st.sha256State, pkSeed, n);
    if (st.useSha512 != 0U) {
        uint8_t block[128];
        MemSet0(block, 128U);
        MemCpy(block, pkSeed, n);
        Sha2Kernel::Sha512Iv(st.sha512State);
        Sha2Kernel::Sha512Compress(st.sha512State, block);
    }
}

__aicore__ inline void TruncCopy(uint8_t *out, const uint8_t *dig, uint32_t n)
{
    MemCpy(out, dig, n);
}

/** Trunc_n(SHA-256(seeded ‖ ADRSc ‖ M)) */
__aicore__ inline void Sha256FromSeeded(uint8_t *out, const SeededSha2 &st, const uint8_t adrs[32],
                                        const uint8_t *m, uint32_t mLen)
{
    uint8_t ac[22];
    Adrsc22(ac, adrs);
    Sha2Kernel::Sha256Ctx ctx;
    Sha2Kernel::Sha256InitFromState(ctx, st.sha256State, 512U);
    Sha2Kernel::Sha256Update(ctx, ac, 22U);
    Sha2Kernel::Sha256Update(ctx, m, mLen);
    uint8_t dig[32];
    Sha2Kernel::Sha256Final(dig, ctx);
    TruncCopy(out, dig, st.n);
}

/** Trunc_n(SHA-512(seeded ‖ ADRSc ‖ M))；bitLen 首块 = 1024 */
__aicore__ inline void Sha512FromSeeded(uint8_t *out, const SeededSha2 &st, const uint8_t adrs[32],
                                        const uint8_t *m, uint32_t mLen)
{
    uint8_t ac[22];
    Adrsc22(ac, adrs);
    Sha2Kernel::Sha512Ctx ctx;
    for (uint32_t i = 0; i < 8U; ++i) {
        ctx.state[i] = st.sha512State[i];
    }
    ctx.bitLenHi = 0;
    ctx.bitLenLo = 1024U;
    ctx.bufLen = 0;
    Sha2Kernel::Sha512Update(ctx, ac, 22U);
    Sha2Kernel::Sha512Update(ctx, m, mLen);
    uint8_t dig[64];
    Sha2Kernel::Sha512Final(dig, ctx);
    TruncCopy(out, dig, st.n);
}

/** F / PRF（全参数组：SHA-256） */
__aicore__ inline void HashF(uint8_t *out, const SeededSha2 &st, const uint8_t adrs[32],
                             const uint8_t *m1)
{
    Sha256FromSeeded(out, st, adrs, m1, st.n);
}

__aicore__ inline void HashPrf(uint8_t *out, const SeededSha2 &st, const uint8_t adrs[32],
                               const uint8_t *skSeed)
{
    Sha256FromSeeded(out, st, adrs, skSeed, st.n);
}

/** H：128→SHA-256；192/256→SHA-512 */
__aicore__ inline void HashH(uint8_t *out, const SeededSha2 &st, const uint8_t adrs[32],
                             const uint8_t *m1, const uint8_t *m2)
{
    uint8_t m[64];
    MemCpy(m, m1, st.n);
    MemCpy(m + st.n, m2, st.n);
    if (st.useSha512 != 0U) {
        Sha512FromSeeded(out, st, adrs, m, 2U * st.n);
    } else {
        Sha256FromSeeded(out, st, adrs, m, 2U * st.n);
    }
}

/** T_ℓ */
__aicore__ inline void HashT(uint8_t *out, const SeededSha2 &st, const uint8_t adrs[32],
                             const uint8_t *ml, uint32_t mlLen)
{
    if (st.useSha512 != 0U) {
        Sha512FromSeeded(out, st, adrs, ml, mlLen);
    } else {
        Sha256FromSeeded(out, st, adrs, ml, mlLen);
    }
}

/**
 * PRFmsg：HMAC-SHA-256（n=16）或 HMAC-SHA-512（n>16）。
 * _internal：无 context；消息 = opt_rand ‖ M。
 */
__aicore__ inline void HashPrfMsg(uint8_t *out, const uint8_t *skPrf, uint32_t n,
                                  const uint8_t *optRand, const uint8_t *m, uint32_t mLen)
{
    if (n <= 16U) {
        uint8_t pad[64];
        MemSet0(pad, 64U);
        MemCpy(pad, skPrf, n);
        for (uint32_t i = 0; i < 64U; ++i) {
            pad[i] ^= 0x36U;
        }
        Sha2Kernel::Sha256Ctx ctx;
        Sha2Kernel::Sha256Init(ctx);
        Sha2Kernel::Sha256Update(ctx, pad, 64U);
        Sha2Kernel::Sha256Update(ctx, optRand, n);
        Sha2Kernel::Sha256Update(ctx, m, mLen);
        uint8_t inner[32];
        Sha2Kernel::Sha256Final(inner, ctx);
        for (uint32_t i = 0; i < 64U; ++i) {
            pad[i] ^= 0x36U ^ 0x5cU;
        }
        Sha2Kernel::Sha256Init(ctx);
        Sha2Kernel::Sha256Update(ctx, pad, 64U);
        Sha2Kernel::Sha256Update(ctx, inner, 32U);
        uint8_t dig[32];
        Sha2Kernel::Sha256Final(dig, ctx);
        TruncCopy(out, dig, n);
    } else {
        uint8_t pad[128];
        MemSet0(pad, 128U);
        MemCpy(pad, skPrf, n);
        for (uint32_t i = 0; i < 128U; ++i) {
            pad[i] ^= 0x36U;
        }
        Sha2Kernel::Sha512Ctx ctx;
        Sha2Kernel::Sha512Init(ctx);
        Sha2Kernel::Sha512Update(ctx, pad, 128U);
        Sha2Kernel::Sha512Update(ctx, optRand, n);
        Sha2Kernel::Sha512Update(ctx, m, mLen);
        uint8_t inner[64];
        Sha2Kernel::Sha512Final(inner, ctx);
        for (uint32_t i = 0; i < 128U; ++i) {
            pad[i] ^= 0x36U ^ 0x5cU;
        }
        Sha2Kernel::Sha512Init(ctx);
        Sha2Kernel::Sha512Update(ctx, pad, 128U);
        Sha2Kernel::Sha512Update(ctx, inner, 64U);
        uint8_t dig[64];
        Sha2Kernel::Sha512Final(dig, ctx);
        TruncCopy(out, dig, n);
    }
}

/**
 * Hmsg：MGF1-SHA-256/512(R ‖ PK.seed ‖ SHA-X(R ‖ PK.seed ‖ PK.root ‖ M), m)
 * 输出 mLen 字节（参数组的 m）。
 *
 * 256/512 拆成独立函数：ccec -O2 若在同一函数内按运行时 n 双路径合流，
 * 会生成无法 lowering 的 `i64 = bswap`（SIM/NPU 后端）。
 */
__aicore__ inline void HashHMsg256(uint8_t *out, uint32_t mLen, const uint8_t *r,
                                   const uint8_t *pkSeed, const uint8_t *pkRoot, uint32_t n,
                                   const uint8_t *msg, uint32_t msgLen)
{
    uint8_t dig[32];
    Sha2Kernel::Sha256Ctx ctx;
    Sha2Kernel::Sha256Init(ctx);
    Sha2Kernel::Sha256Update(ctx, r, n);
    Sha2Kernel::Sha256Update(ctx, pkSeed, n);
    Sha2Kernel::Sha256Update(ctx, pkRoot, n);
    Sha2Kernel::Sha256Update(ctx, msg, msgLen);
    Sha2Kernel::Sha256Final(dig, ctx);
    /* seed = R || PK.seed || dig  （mgf 内再拼 counter） */
    uint8_t seed[16 + 16 + 32];
    MemCpy(seed, r, n);
    MemCpy(seed + n, pkSeed, n);
    MemCpy(seed + 2U * n, dig, 32U);
    Sha2Kernel::Mgf1Sha256(out, mLen, seed, 2U * n + 32U);
}

__aicore__ inline void HashHMsg512(uint8_t *out, uint32_t mLen, const uint8_t *r,
                                   const uint8_t *pkSeed, const uint8_t *pkRoot, uint32_t n,
                                   const uint8_t *msg, uint32_t msgLen)
{
    uint8_t dig[64];
    Sha2Kernel::Sha512Ctx ctx;
    Sha2Kernel::Sha512Init(ctx);
    Sha2Kernel::Sha512Update(ctx, r, n);
    Sha2Kernel::Sha512Update(ctx, pkSeed, n);
    Sha2Kernel::Sha512Update(ctx, pkRoot, n);
    Sha2Kernel::Sha512Update(ctx, msg, msgLen);
    Sha2Kernel::Sha512Final(dig, ctx);
    uint8_t seed[32 + 32 + 64];
    MemCpy(seed, r, n);
    MemCpy(seed + n, pkSeed, n);
    MemCpy(seed + 2U * n, dig, 64U);
    Sha2Kernel::Mgf1Sha512(out, mLen, seed, 2U * n + 64U);
}

__aicore__ inline void HashHMsg(uint8_t *out, uint32_t mLen, const uint8_t *r, const uint8_t *pkSeed,
                                const uint8_t *pkRoot, uint32_t n, const uint8_t *msg, uint32_t msgLen)
{
    if (n <= 16U) {
        HashHMsg256(out, mLen, r, pkSeed, pkRoot, n, msg, msgLen);
    } else {
        HashHMsg512(out, mLen, r, pkSeed, pkRoot, n, msg, msgLen);
    }
}

}  // namespace Fips205Sha2
