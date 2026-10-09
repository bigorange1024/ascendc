/**
 * @file slh_oneshot_shake.hpp
 * @brief 栈上 SHAKE256 OneShot（对齐 device Shake256OneShotSafe），作 ProcessInline 公平基线。
 */
#pragma once

#include "keccak_f1600.h"

#include <cstdint>

namespace SlhOneShot {

constexpr uint32_t kRate = 136U;

__aicore__ inline uint64_t LoadPartial(const uint8_t *p, uint32_t n)
{
    uint64_t v = 0;
    for (uint32_t i = 0; i < n; ++i) {
        v |= static_cast<uint64_t>(p[i]) << (8U * i);
    }
    return v;
}

__aicore__ inline void XorBytes(uint64_t a[25], const uint8_t *p, uint32_t n)
{
    uint32_t lane = 0;
    while (n >= 8U) {
        a[lane] ^= LoadPartial(p, 8U);
        p += 8U;
        n -= 8U;
        ++lane;
    }
    if (n > 0U) {
        a[lane] ^= LoadPartial(p, n);
    }
}

__aicore__ inline void StoreOut(uint8_t *dst, const uint64_t a[25], uint32_t offset, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t pos = offset + i;
        dst[i] = static_cast<uint8_t>((a[pos / 8U] >> ((pos % 8U) * 8U)) & 0xffU);
    }
}

__aicore__ inline void Shake256(uint8_t *out, uint32_t outlen, const uint8_t *in, uint32_t inlen)
{
    uint64_t a[25];
    for (int i = 0; i < 25; ++i) {
        a[i] = 0;
    }
    uint32_t offset = 0;
    while (offset + kRate <= inlen) {
        XorBytes(a, in + offset, kRate);
        KeccakF1600Kernel::PermuteChain(a);
        offset += kRate;
    }
    const uint32_t rem = inlen - offset;
    XorBytes(a, in + offset, rem);
    a[rem / 8U] ^= static_cast<uint64_t>(0x1fU) << ((rem % 8U) * 8U);
    const uint32_t padPos = kRate - 1U;
    a[padPos / 8U] ^= static_cast<uint64_t>(0x80U) << ((padPos % 8U) * 8U);
    KeccakF1600Kernel::PermuteChain(a);
    uint32_t produced = 0;
    while (produced < outlen) {
        uint32_t chunk = outlen - produced;
        if (chunk > kRate) {
            chunk = kRate;
        }
        StoreOut(out + produced, a, 0, chunk);
        produced += chunk;
        if (produced < outlen) {
            KeccakF1600Kernel::PermuteChain(a);
        }
    }
}

}  // namespace SlhOneShot
