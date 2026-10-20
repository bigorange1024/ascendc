/**
 * @file slh_wots_oneshot_shard_ub.hpp
 * @brief WOTS+ leaf0：按 chain stride 分给 N 个 AIV；每核 OneShot PRF+15×F，对拍 kGoldenChains。
 *
 * 不做 SyncAll / ShakeT（长吸收在 ccec 上曾触发 bswap 不可选）；PK 由 golden 链终值蕴含。
 * pass 落盘仍用入口 WriteCorePassSlot32。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_oneshot_shake.hpp"

#include "kernel_operator.h"

namespace SlhWotsOneShotShard {

constexpr uint32_t kN = 16U;
constexpr uint32_t kLen = 35U;
constexpr uint32_t kW1 = 15U;
constexpr uint32_t kAdrsWotsHash = 0U;
constexpr uint32_t kAdrsWotsPrf = 5U;

__aicore__ inline void AdrsZero(uint8_t adrs[32])
{
    for (uint32_t i = 0; i < 32U; ++i) {
        adrs[i] = 0;
    }
}

/** 大端写入 ADRS word（禁 Rev8Be32 经典形，以免 ccec 降 bswap）。 */
__aicore__ inline void AdrsSetU32(uint8_t adrs[32], uint32_t word, uint32_t val)
{
    adrs[word * 4U + 0U] = static_cast<uint8_t>((val >> 24) & 0xFFU);
    adrs[word * 4U + 1U] = static_cast<uint8_t>((val >> 16) & 0xFFU);
    adrs[word * 4U + 2U] = static_cast<uint8_t>((val >> 8) & 0xFFU);
    adrs[word * 4U + 3U] = static_cast<uint8_t>(val & 0xFFU);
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

__aicore__ inline uint32_t RunLeaf0OneShotShard(uint32_t nCores, __gm__ uint8_t * /*tilingBase*/)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (nCores == 0U) {
        return 0U;
    }
    if (bid >= nCores) {
        return 1U;
    }

    uint8_t pk_seed[kN];
    uint8_t sk_seed[kN];
    for (uint32_t i = 0; i < kN; ++i) {
        sk_seed[i] = SlhWotsActive::kSkSeed[i];
        pk_seed[i] = SlhWotsActive::kPkSeed[i];
    }

    uint8_t adrs[32];
    AdrsZero(adrs);
    AdrsSetU32(adrs, 0U, SlhWotsActive::kLayer);
    AdrsSetU32(adrs, 5U, 0U);

    for (uint32_t k = bid; k < kLen; k += nCores) {
        uint8_t cur[kN];
        AdrsSetU32(adrs, 4U, kAdrsWotsPrf);
        AdrsSetU32(adrs, 6U, k);
        AdrsSetU32(adrs, 7U, 0U);
        ShakeF(cur, pk_seed, adrs, sk_seed);
        AdrsSetU32(adrs, 4U, kAdrsWotsHash);
        for (uint32_t j = 0; j < kW1; ++j) {
            AdrsSetU32(adrs, 7U, j);
            ShakeF(cur, pk_seed, adrs, cur);
        }
        for (uint32_t i = 0; i < kN; ++i) {
            if (cur[i] != SlhWotsActive::kGoldenChains[k * kN + i]) {
                return 0U;
            }
        }
    }
    return 1U;
}

}  // namespace SlhWotsOneShotShard
