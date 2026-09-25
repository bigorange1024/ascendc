#pragma once

/**
 * @file ntt_host.hpp
 * @brief FIPS 204 / ML-DSA NTT·INTT（Host；Alg.41/42），语义对齐 thirdparty/ntt_onnx `MldsaNtt`/`MldsaIntt`。
 *
 * 与 F203 aiv-ntt（q=3329、7 层 Gather 二次因子）不同：本实现为 Dilithium 原位 CT，
 * q=8380417、8 层 len=128→1、Montgomery R=2^32。供 AIV 改造探针作 golden / CPU 孪生。
 */

#include <cstdint>

#ifndef __aicore__
#define __aicore__
#endif

namespace f204_ntt {

constexpr uint32_t kN = 256;
constexpr uint32_t kQ = 8380417u;
constexpr uint32_t kQInv = 58728449u;
constexpr uint32_t kInvN = 8347681u; // 256^{-1} mod q
constexpr uint32_t kZetaPrim = 1753u;
constexpr uint32_t kMontR = 4193792u; // 2^{32} mod q（生成 zetas 用）

__aicore__ inline int32_t montgomery_reduce(int64_t a)
{
    const int32_t t = static_cast<int32_t>(a * static_cast<int64_t>(kQInv));
    return static_cast<int32_t>((a - static_cast<int64_t>(t) * static_cast<int64_t>(kQ)) >> 32);
}

__aicore__ inline int32_t to_zq(int32_t x)
{
    int64_t r = static_cast<int64_t>(x) % static_cast<int64_t>(kQ);
    if (r < 0) {
        r += kQ;
    }
    return static_cast<int32_t>(r);
}

__aicore__ inline uint32_t bitrev8(uint32_t m)
{
    uint32_t r = 0;
    for (uint32_t i = 0; i < 8; ++i) {
        r = (r << 1) | (m & 1u);
        m >>= 1;
    }
    return r;
}

__aicore__ inline uint32_t pow_mod(uint32_t base, uint32_t exp)
{
    uint32_t r = 1;
    base %= kQ;
    while (exp) {
        if (exp & 1u) {
            r = static_cast<uint32_t>(static_cast<uint64_t>(r) * base % kQ);
        }
        base = static_cast<uint32_t>(static_cast<uint64_t>(base) * base % kQ);
        exp >>= 1;
    }
    return r;
}

/** 与 ntt_onnx `MldsaNttGenZetas` / liboqs 一致。 */
__aicore__ inline void gen_zetas(int32_t out[kN])
{
    out[0] = 0;
    for (uint32_t ki = 1; ki < kN; ++ki) {
        const uint32_t raw = pow_mod(kZetaPrim, bitrev8(ki));
        const uint32_t mont = static_cast<uint32_t>(static_cast<uint64_t>(raw) * kMontR % kQ);
        out[ki] = static_cast<int32_t>(mont > (kQ / 2u) ? static_cast<int64_t>(mont) - static_cast<int64_t>(kQ)
                                                          : static_cast<int64_t>(mont));
    }
}

/** FIPS 204 Alg.41：in-place NTT，输出位逆序，系数 ∈ [0,q)。 */
__aicore__ inline void ntt(int32_t a[kN], const int32_t zetas[kN])
{
    uint32_t len = 128;
    uint32_t k = 0;
    while (len >= 1) {
        for (uint32_t start = 0; start < kN; start += 2 * len) {
            ++k;
            const int32_t z = zetas[k];
            for (uint32_t j = start; j < start + len; ++j) {
                const int32_t t = montgomery_reduce(static_cast<int64_t>(z) * a[j + len]);
                a[j + len] = a[j] - t;
                a[j] = a[j] + t;
            }
        }
        len >>= 1;
    }
    for (uint32_t j = 0; j < kN; ++j) {
        a[j] = to_zq(a[j]);
    }
}

/** FIPS 204 Alg.42：in-place INTT。 */
__aicore__ inline void intt(int32_t a[kN], const int32_t zetas[kN])
{
    uint32_t k = 256;
    uint32_t len = 1;
    while (len < kN) {
        for (uint32_t start = 0; start < kN; start += 2 * len) {
            --k;
            const int32_t z = -zetas[k];
            for (uint32_t j = start; j < start + len; ++j) {
                const int32_t t = a[j];
                a[j] = t + a[j + len];
                a[j + len] = t - a[j + len];
                a[j + len] = montgomery_reduce(static_cast<int64_t>(z) * a[j + len]);
            }
        }
        len <<= 1;
    }
    for (uint32_t j = 0; j < kN; ++j) {
        int64_t x = static_cast<int64_t>(a[j]) * static_cast<int64_t>(kInvN);
        x %= static_cast<int64_t>(kQ);
        if (x < 0) {
            x += kQ;
        }
        a[j] = static_cast<int32_t>(x);
    }
}

__aicore__ inline void ntt(int32_t a[kN])
{
    int32_t z[kN];
    gen_zetas(z);
    ntt(a, z);
}

__aicore__ inline void intt(int32_t a[kN])
{
    int32_t z[kN];
    gen_zetas(z);
    intt(a, z);
}

} // namespace f204_ntt
