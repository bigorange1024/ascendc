/**
 * @file slh_fors_oneshot_ub.hpp
 * @brief FORS 叶子公平基线：k 路 PRF+F 均用栈上 OneShot（非 ProcessInline）。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_oneshot_shake.hpp"

namespace SlhForsOneShot {

constexpr uint32_t kN = 16U;
constexpr uint32_t kAdrsForsTree = 3U;
constexpr uint32_t kAdrsForsPrf = 6U;

__aicore__ inline uint32_t Rev8Be32(uint32_t x)
{
    return ((x & 0xFF000000U) >> 24) | ((x & 0x00FF0000U) >> 8) |
           ((x & 0x0000FF00U) << 8) | ((x & 0x000000FFU) << 24);
}

__aicore__ inline void AdrsZero(uint8_t adrs[32])
{
    for (uint32_t i = 0; i < 32U; ++i) {
        adrs[i] = 0;
    }
}

__aicore__ inline void AdrsSetU32(uint8_t adrs[32], uint32_t word, uint32_t val)
{
    const uint32_t be = Rev8Be32(val);
    adrs[word * 4U + 0U] = static_cast<uint8_t>(be & 0xFFU);
    adrs[word * 4U + 1U] = static_cast<uint8_t>((be >> 8) & 0xFFU);
    adrs[word * 4U + 2U] = static_cast<uint8_t>((be >> 16) & 0xFFU);
    adrs[word * 4U + 3U] = static_cast<uint8_t>((be >> 24) & 0xFFU);
}

__aicore__ inline void ShakeF(uint8_t out[kN], const uint8_t pk_seed[kN], const uint8_t adrs[32],
                              const uint8_t m1[kN])
{
    uint8_t in[kN + 32U + kN];
    for (uint32_t i = 0; i < kN; ++i) {
        in[i] = pk_seed[i];
    }
    for (uint32_t i = 0; i < 32U; ++i) {
        in[kN + i] = adrs[i];
    }
    for (uint32_t i = 0; i < kN; ++i) {
        in[kN + 32U + i] = m1[i];
    }
    SlhOneShot::Shake256(out, kN, in, kN + 32U + kN);
}

__aicore__ inline uint32_t RunForsLeavesOneShot()
{
    const uint32_t kTrees = SlhForsActive::kTrees;
    const uint32_t a = SlhForsActive::kA;
    uint8_t pk_seed[kN];
    uint8_t sk_seed[kN];
    for (uint32_t i = 0; i < kN; ++i) {
        sk_seed[i] = SlhForsActive::kSkSeed[i];
        pk_seed[i] = SlhForsActive::kPkSeed[i];
    }
    for (uint32_t t = 0; t < kTrees; ++t) {
        uint8_t adrs[32];
        AdrsZero(adrs);
        AdrsSetU32(adrs, 5U, 0U);
        AdrsSetU32(adrs, 7U, t << a);
        AdrsSetU32(adrs, 4U, kAdrsForsPrf);
        AdrsSetU32(adrs, 6U, 0U);
        uint8_t cur[kN];
        ShakeF(cur, pk_seed, adrs, sk_seed);
        AdrsSetU32(adrs, 4U, kAdrsForsTree);
        ShakeF(cur, pk_seed, adrs, cur);
        for (uint32_t i = 0; i < kN; ++i) {
            if (cur[i] != SlhForsActive::kGoldenLeaves[t * kN + i]) {
                return 0U;
            }
        }
    }
    return 1U;
}

}  // namespace SlhForsOneShot
