/**
 * @file mgf1.hpp
 * @brief MGF1（PKCS#1 / FIPS 205 H_msg 用）：基于 SHA-256 或 SHA-512。
 */
#pragma once

#include "sha256_scalar.hpp"
#include "sha512_scalar.hpp"

namespace Sha2Kernel {

/**
 * MGF1-SHA-256：输出 maskLen 字节到 out。
 * seed 长度为 seedLen；内部计数器大端 4 字节。
 */
/** 大端 4B 计数器：volatile 逐字节，避免 ccec 收成 bswap。 */
__aicore__ inline void StoreBe32Ctr(uint8_t ctr[4], uint32_t counter)
{
    volatile uint8_t *vp = ctr;
    vp[0] = static_cast<uint8_t>((counter >> 24) & 0xffU);
    vp[1] = static_cast<uint8_t>((counter >> 16) & 0xffU);
    vp[2] = static_cast<uint8_t>((counter >> 8) & 0xffU);
    vp[3] = static_cast<uint8_t>(counter & 0xffU);
}

__aicore__ inline void Mgf1Sha256(uint8_t *out, uint32_t maskLen, const uint8_t *seed,
                                  uint32_t seedLen)
{
    uint32_t offset = 0;
    uint32_t counter = 0;
    while (offset < maskLen) {
        uint8_t block[32];
        Sha256Ctx ctx;
        Sha256Init(ctx);
        Sha256Update(ctx, seed, seedLen);
        uint8_t ctr[4];
        StoreBe32Ctr(ctr, counter);
        Sha256Update(ctx, ctr, 4U);
        Sha256Final(block, ctx);
        const uint32_t take = (maskLen - offset >= 32U) ? 32U : (maskLen - offset);
        for (uint32_t i = 0; i < take; ++i) {
            out[offset + i] = block[i];
        }
        offset += take;
        ++counter;
    }
}

__aicore__ inline void Mgf1Sha512(uint8_t *out, uint32_t maskLen, const uint8_t *seed,
                                  uint32_t seedLen)
{
    uint32_t offset = 0;
    uint32_t counter = 0;
    while (offset < maskLen) {
        uint8_t block[64];
        Sha512Ctx ctx;
        Sha512Init(ctx);
        Sha512Update(ctx, seed, seedLen);
        uint8_t ctr[4];
        StoreBe32Ctr(ctr, counter);
        Sha512Update(ctx, ctr, 4U);
        Sha512Final(block, ctx);
        const uint32_t take = (maskLen - offset >= 64U) ? 64U : (maskLen - offset);
        for (uint32_t i = 0; i < take; ++i) {
            out[offset + i] = block[i];
        }
        offset += take;
        ++counter;
    }
}

}  // namespace Sha2Kernel
