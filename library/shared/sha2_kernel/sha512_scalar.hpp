/**
 * @file sha512_scalar.hpp
 * @brief AscendC 标量 SHA-512（FIPS 180-4）。
 */
#pragma once

#include "kernel_operator.h"

#include <cstdint>

namespace Sha2Kernel {

constexpr uint32_t SHA512_BLOCK = 128U;
constexpr uint32_t SHA512_DIGEST = 64U;

__aicore__ inline uint64_t Rotr64(uint64_t x, uint32_t n)
{
    return (x >> n) | (x << (64U - n));
}

__aicore__ inline uint64_t Ch64(uint64_t x, uint64_t y, uint64_t z)
{
    return (x & y) ^ ((~x) & z);
}

__aicore__ inline uint64_t Maj64(uint64_t x, uint64_t y, uint64_t z)
{
    return (x & y) ^ (x & z) ^ (y & z);
}

__aicore__ inline uint64_t Sigma0_64(uint64_t x)
{
    return Rotr64(x, 28U) ^ Rotr64(x, 34U) ^ Rotr64(x, 39U);
}

__aicore__ inline uint64_t Sigma1_64(uint64_t x)
{
    return Rotr64(x, 14U) ^ Rotr64(x, 18U) ^ Rotr64(x, 41U);
}

__aicore__ inline uint64_t sigma0_64(uint64_t x)
{
    return Rotr64(x, 1U) ^ Rotr64(x, 8U) ^ (x >> 7U);
}

__aicore__ inline uint64_t sigma1_64(uint64_t x)
{
    return Rotr64(x, 19U) ^ Rotr64(x, 61U) ^ (x >> 6U);
}

__aicore__ inline uint64_t LoadBe64(const uint8_t *p)
{
    volatile const uint8_t *vp = p;
    uint64_t x = static_cast<uint64_t>(vp[0]);
    x = (x << 8) | static_cast<uint64_t>(vp[1]);
    x = (x << 8) | static_cast<uint64_t>(vp[2]);
    x = (x << 8) | static_cast<uint64_t>(vp[3]);
    x = (x << 8) | static_cast<uint64_t>(vp[4]);
    x = (x << 8) | static_cast<uint64_t>(vp[5]);
    x = (x << 8) | static_cast<uint64_t>(vp[6]);
    x = (x << 8) | static_cast<uint64_t>(vp[7]);
    return x;
}

__aicore__ inline void StoreBe64(uint8_t *p, uint64_t v)
{
    volatile uint8_t *vp = p;
    vp[0] = static_cast<uint8_t>((v >> 56) & 0xffU);
    vp[1] = static_cast<uint8_t>((v >> 48) & 0xffU);
    vp[2] = static_cast<uint8_t>((v >> 40) & 0xffU);
    vp[3] = static_cast<uint8_t>((v >> 32) & 0xffU);
    vp[4] = static_cast<uint8_t>((v >> 24) & 0xffU);
    vp[5] = static_cast<uint8_t>((v >> 16) & 0xffU);
    vp[6] = static_cast<uint8_t>((v >> 8) & 0xffU);
    vp[7] = static_cast<uint8_t>(v & 0xffU);
}

__aicore__ inline void Sha512Iv(uint64_t h[8])
{
    h[0] = 0x6a09e667f3bcc908ULL;
    h[1] = 0xbb67ae8584caa73bULL;
    h[2] = 0x3c6ef372fe94f82bULL;
    h[3] = 0xa54ff53a5f1d36f1ULL;
    h[4] = 0x510e527fade682d1ULL;
    h[5] = 0x9b05688c2b3e6c1fULL;
    h[6] = 0x1f83d9abfb41bd6bULL;
    h[7] = 0x5be0cd19137e2179ULL;
}

__aicore__ inline void Sha512Compress(uint64_t state[8], const uint8_t block[128])
{
    const uint64_t K[80] = {
        0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL,
        0x3956c25bf348b538ULL, 0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL,
        0xd807aa98a3030242ULL, 0x12835b0145706fbeULL, 0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL,
        0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL, 0xc19bf174cf692694ULL,
        0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL,
        0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL,
        0x983e5152ee66dfabULL, 0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL,
        0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL, 0x06ca6351e003826fULL, 0x142929670a0e6e70ULL,
        0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL, 0x53380d139d95b3dfULL,
        0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL,
        0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL,
        0xd192e819d6ef5218ULL, 0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL,
        0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL, 0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL,
        0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL, 0x682e6ff3d6b2b8a3ULL,
        0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL,
        0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL,
        0xca273eceea26619cULL, 0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL,
        0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL, 0x113f9804bef90daeULL, 0x1b710b35131c471bULL,
        0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL, 0x431d67c49c100d4cULL,
        0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL};

    uint64_t w[80];
    for (uint32_t i = 0; i < 16U; ++i) {
        w[i] = LoadBe64(block + i * 8U);
    }
    for (uint32_t i = 16U; i < 80U; ++i) {
        w[i] = sigma1_64(w[i - 2U]) + w[i - 7U] + sigma0_64(w[i - 15U]) + w[i - 16U];
    }

    uint64_t a = state[0];
    uint64_t b = state[1];
    uint64_t c = state[2];
    uint64_t d = state[3];
    uint64_t e = state[4];
    uint64_t f = state[5];
    uint64_t g = state[6];
    uint64_t h = state[7];

    for (uint32_t t = 0; t < 80U; ++t) {
        const uint64_t T1 = h + Sigma1_64(e) + Ch64(e, f, g) + K[t] + w[t];
        const uint64_t T2 = Sigma0_64(a) + Maj64(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + T1;
        d = c;
        c = b;
        b = a;
        a = T1 + T2;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

struct Sha512Ctx {
    uint64_t state[8];
    uint64_t bitLenHi;
    uint64_t bitLenLo;
    uint32_t bufLen;
    uint8_t buf[128];
};

__aicore__ inline void Sha512Init(Sha512Ctx &ctx)
{
    Sha512Iv(ctx.state);
    ctx.bitLenHi = 0;
    ctx.bitLenLo = 0;
    ctx.bufLen = 0;
}

__aicore__ inline void Sha512AddBits(Sha512Ctx &ctx, uint64_t bits)
{
    const uint64_t lo = ctx.bitLenLo;
    ctx.bitLenLo += bits;
    if (ctx.bitLenLo < lo) {
        ctx.bitLenHi += 1U;
    }
}

__aicore__ inline void Sha512Update(Sha512Ctx &ctx, const uint8_t *data, uint32_t len)
{
    while (len > 0U) {
        const uint32_t take = (len < (SHA512_BLOCK - ctx.bufLen)) ? len : (SHA512_BLOCK - ctx.bufLen);
        for (uint32_t i = 0; i < take; ++i) {
            ctx.buf[ctx.bufLen + i] = data[i];
        }
        ctx.bufLen += take;
        data += take;
        len -= take;
        if (ctx.bufLen == SHA512_BLOCK) {
            Sha512Compress(ctx.state, ctx.buf);
            Sha512AddBits(ctx, 1024U);
            ctx.bufLen = 0;
        }
    }
}

__aicore__ inline void Sha512Final(uint8_t out[64], Sha512Ctx &ctx)
{
    Sha512AddBits(ctx, static_cast<uint64_t>(ctx.bufLen) * 8U);
    const uint64_t hi = ctx.bitLenHi;
    const uint64_t lo = ctx.bitLenLo;

    ctx.buf[ctx.bufLen++] = 0x80U;
    if (ctx.bufLen > 112U) {
        while (ctx.bufLen < 128U) {
            ctx.buf[ctx.bufLen++] = 0;
        }
        Sha512Compress(ctx.state, ctx.buf);
        ctx.bufLen = 0;
    }
    while (ctx.bufLen < 112U) {
        ctx.buf[ctx.bufLen++] = 0;
    }
    StoreBe64(ctx.buf + 112, hi);
    StoreBe64(ctx.buf + 120, lo);
    Sha512Compress(ctx.state, ctx.buf);
    for (uint32_t i = 0; i < 8U; ++i) {
        StoreBe64(out + i * 8U, ctx.state[i]);
    }
}

__aicore__ inline void Sha512OneShot(uint8_t out[64], const uint8_t *in, uint32_t inlen)
{
    Sha512Ctx ctx;
    Sha512Init(ctx);
    Sha512Update(ctx, in, inlen);
    Sha512Final(out, ctx);
}

}  // namespace Sha2Kernel
