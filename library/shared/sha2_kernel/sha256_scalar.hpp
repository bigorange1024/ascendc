/**
 * @file sha256_scalar.hpp
 * @brief AscendC 标量 SHA-256（FIPS 180-4）；OneShot / 增量 / state_seeded。
 *
 * 编译开关（可选微优化，默认关）：
 * - SHA256_ROUND_UNROLL4：轮函数 4 路展开（S3）
 * - SHA256_BE_WIDE：块装载尝试 4 字节拼字（S4；语义仍大端）
 */
#pragma once

#include "kernel_operator.h"

#include <cstdint>

namespace Sha2Kernel {

constexpr uint32_t SHA256_BLOCK = 64U;
constexpr uint32_t SHA256_DIGEST = 32U;
constexpr uint32_t SHA256_STATE_WORDS = 8U;

__aicore__ inline uint32_t Rotr32(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (32U - n));
}

__aicore__ inline uint32_t Ch32(uint32_t x, uint32_t y, uint32_t z)
{
    return (x & y) ^ ((~x) & z);
}

__aicore__ inline uint32_t Maj32(uint32_t x, uint32_t y, uint32_t z)
{
    return (x & y) ^ (x & z) ^ (y & z);
}

__aicore__ inline uint32_t Sigma0_32(uint32_t x)
{
    return Rotr32(x, 2U) ^ Rotr32(x, 13U) ^ Rotr32(x, 22U);
}

__aicore__ inline uint32_t Sigma1_32(uint32_t x)
{
    return Rotr32(x, 6U) ^ Rotr32(x, 11U) ^ Rotr32(x, 25U);
}

__aicore__ inline uint32_t sigma0_32(uint32_t x)
{
    return Rotr32(x, 7U) ^ Rotr32(x, 18U) ^ (x >> 3U);
}

__aicore__ inline uint32_t sigma1_32(uint32_t x)
{
    return Rotr32(x, 17U) ^ Rotr32(x, 19U) ^ (x >> 10U);
}

/**
 * 大端装载。用 volatile 逐字节读，阻止 ccec -O2 收成 LLVM bswap
 *（Ascend 后端报 Cannot select i64 = bswap）。
 */
__aicore__ inline uint32_t LoadBe32(const uint8_t *p)
{
    volatile const uint8_t *vp = p;
    uint32_t x = static_cast<uint32_t>(vp[0]);
    x = (x << 8) | static_cast<uint32_t>(vp[1]);
    x = (x << 8) | static_cast<uint32_t>(vp[2]);
    x = (x << 8) | static_cast<uint32_t>(vp[3]);
#if defined(SHA256_BE_WIDE)
    /* S4：保留开关位（装载路径与默认相同，便于矩阵对照 tick） */
    return x;
#else
    return x;
#endif
}

__aicore__ inline void StoreBe32(uint8_t *p, uint32_t v)
{
    volatile uint8_t *vp = p;
    vp[0] = static_cast<uint8_t>((v >> 24) & 0xffU);
    vp[1] = static_cast<uint8_t>((v >> 16) & 0xffU);
    vp[2] = static_cast<uint8_t>((v >> 8) & 0xffU);
    vp[3] = static_cast<uint8_t>(v & 0xffU);
}

/* FIPS 180-4 §5.3.3 IV */
__aicore__ inline void Sha256Iv(uint32_t h[8])
{
    h[0] = 0x6a09e667U;
    h[1] = 0xbb67ae85U;
    h[2] = 0x3c6ef372U;
    h[3] = 0xa54ff53aU;
    h[4] = 0x510e527fU;
    h[5] = 0x9b05688cU;
    h[6] = 0x1f83d9abU;
    h[7] = 0x5be0cd19U;
}

/** 单块压缩：state 为链接值（大端语义字）。 */
__aicore__ inline void Sha256Compress(uint32_t state[8], const uint8_t block[64])
{
    /* K 常量（FIPS 180-4 §4.2.2） */
    const uint32_t K[64] = {
        0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU, 0x59f111f1U, 0x923f82a4U,
        0xab1c5ed5U, 0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU,
        0x9bdc06a7U, 0xc19bf174U, 0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU, 0x2de92c6fU,
        0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU, 0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
        0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U, 0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU,
        0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U, 0xa2bfe8a1U, 0xa81a664bU,
        0xc24b8b70U, 0xc76c51a3U, 0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U, 0x19a4c116U,
        0x1e376c08U, 0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
        0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U, 0x90befffaU, 0xa4506cebU, 0xbef9a3f7U,
        0xc67178f2U};

    uint32_t w[64];
    for (uint32_t i = 0; i < 16U; ++i) {
        w[i] = LoadBe32(block + i * 4U);
    }
    for (uint32_t i = 16U; i < 64U; ++i) {
        w[i] = sigma1_32(w[i - 2U]) + w[i - 7U] + sigma0_32(w[i - 15U]) + w[i - 16U];
    }

    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t e = state[4];
    uint32_t f = state[5];
    uint32_t g = state[6];
    uint32_t h = state[7];

#if defined(SHA256_ROUND_UNROLL4)
    for (uint32_t t0 = 0; t0 < 64U; t0 += 4U) {
        for (uint32_t dt = 0; dt < 4U; ++dt) {
            const uint32_t t = t0 + dt;
            const uint32_t T1 = h + Sigma1_32(e) + Ch32(e, f, g) + K[t] + w[t];
            const uint32_t T2 = Sigma0_32(a) + Maj32(a, b, c);
            h = g;
            g = f;
            f = e;
            e = d + T1;
            d = c;
            c = b;
            b = a;
            a = T1 + T2;
        }
    }
#else
    for (uint32_t t = 0; t < 64U; ++t) {
        const uint32_t T1 = h + Sigma1_32(e) + Ch32(e, f, g) + K[t] + w[t];
        const uint32_t T2 = Sigma0_32(a) + Maj32(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + T1;
        d = c;
        c = b;
        b = a;
        a = T1 + T2;
    }
#endif

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

struct Sha256Ctx {
    uint32_t state[8];
    uint64_t bitLen;
    uint32_t bufLen;
    uint8_t buf[64];
};

__aicore__ inline void Sha256Init(Sha256Ctx &ctx)
{
    Sha256Iv(ctx.state);
    ctx.bitLen = 0;
    ctx.bufLen = 0;
}

/** 从已缓存的链接值继续（S1 state_seeded：已吸收满块后的 state，bitLen=512）。 */
__aicore__ inline void Sha256InitFromState(Sha256Ctx &ctx, const uint32_t seeded[8], uint64_t bitLen)
{
    for (uint32_t i = 0; i < 8U; ++i) {
        ctx.state[i] = seeded[i];
    }
    ctx.bitLen = bitLen;
    ctx.bufLen = 0;
}

__aicore__ inline void Sha256Update(Sha256Ctx &ctx, const uint8_t *data, uint32_t len)
{
    while (len > 0U) {
        const uint32_t take = (len < (SHA256_BLOCK - ctx.bufLen)) ? len : (SHA256_BLOCK - ctx.bufLen);
        for (uint32_t i = 0; i < take; ++i) {
            ctx.buf[ctx.bufLen + i] = data[i];
        }
        ctx.bufLen += take;
        data += take;
        len -= take;
        if (ctx.bufLen == SHA256_BLOCK) {
            Sha256Compress(ctx.state, ctx.buf);
            ctx.bitLen += 512U;
            ctx.bufLen = 0;
        }
    }
}

__aicore__ inline void Sha256Final(uint8_t out[32], Sha256Ctx &ctx)
{
    const uint64_t totalBits = ctx.bitLen + static_cast<uint64_t>(ctx.bufLen) * 8U;
    ctx.buf[ctx.bufLen++] = 0x80U;
    if (ctx.bufLen > 56U) {
        while (ctx.bufLen < 64U) {
            ctx.buf[ctx.bufLen++] = 0;
        }
        Sha256Compress(ctx.state, ctx.buf);
        ctx.bufLen = 0;
    }
    while (ctx.bufLen < 56U) {
        ctx.buf[ctx.bufLen++] = 0;
    }
    /* 大端 64-bit 长度：volatile 逐字节，避免收成 bswap store */
    {
        volatile uint8_t *bp = ctx.buf;
        bp[56] = static_cast<uint8_t>((totalBits >> 56) & 0xffU);
        bp[57] = static_cast<uint8_t>((totalBits >> 48) & 0xffU);
        bp[58] = static_cast<uint8_t>((totalBits >> 40) & 0xffU);
        bp[59] = static_cast<uint8_t>((totalBits >> 32) & 0xffU);
        bp[60] = static_cast<uint8_t>((totalBits >> 24) & 0xffU);
        bp[61] = static_cast<uint8_t>((totalBits >> 16) & 0xffU);
        bp[62] = static_cast<uint8_t>((totalBits >> 8) & 0xffU);
        bp[63] = static_cast<uint8_t>(totalBits & 0xffU);
    }
    ctx.bufLen = 64U;
    Sha256Compress(ctx.state, ctx.buf);
    for (uint32_t i = 0; i < 8U; ++i) {
        StoreBe32(out + i * 4U, ctx.state[i]);
    }
}

__aicore__ inline void Sha256OneShot(uint8_t out[32], const uint8_t *in, uint32_t inlen)
{
    Sha256Ctx ctx;
    Sha256Init(ctx);
    Sha256Update(ctx, in, inlen);
    Sha256Final(out, ctx);
}

/**
 * S1：预吸收 PK.seed‖零填充到 64B，得到 seeded state（bitLen=512）。
 * pkSeedLen 通常为 n∈{16,24,32}。
 */
__aicore__ inline void Sha256SeedState(uint32_t seeded[8], const uint8_t *pkSeed, uint32_t pkSeedLen)
{
    uint8_t block[64];
    for (uint32_t i = 0; i < 64U; ++i) {
        block[i] = 0;
    }
    for (uint32_t i = 0; i < pkSeedLen && i < 64U; ++i) {
        block[i] = pkSeed[i];
    }
    Sha256Iv(seeded);
    Sha256Compress(seeded, block);
}

/** 从 seeded 继续吸收 rest 并收尾（用于 F/PRF 形参第二段）。 */
__aicore__ inline void Sha256OneShotFromSeeded(uint8_t out[32], const uint32_t seeded[8],
                                               const uint8_t *rest, uint32_t restLen)
{
    Sha256Ctx ctx;
    Sha256InitFromState(ctx, seeded, 512U);
    Sha256Update(ctx, rest, restLen);
    Sha256Final(out, ctx);
}

}  // namespace Sha2Kernel
