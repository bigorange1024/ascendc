/**
 * @file slh_wots_xmss_auth_shard_ub.hpp
 * @brief FIPS205 HT auth 量级：d=22 × (2^0+…+2^(hp-1)) 满长 WOTS leaf0 分片。
 *
 * 128f：hp=3 → 每层 XMSS auth 旁路节点合计 1+2+4=7 颗满链 WOTS（XmssNode）。
 * 先前 `wots_ht_d_shard` 只建模 22×WotsSign 上界（~9% Sign）；本探针覆盖 auth 大头。
 * 层内叶独立；本探针层间无真消息依赖（perf 上界）。无 SyncAll。
 */
#pragma once

#include "slh_wots_oneshot_shard_ub.hpp"

namespace SlhWotsXmssAuthShard {

constexpr uint32_t kHtD = 22U;
/** hp=3：Σ_{j=0}^{hp-1} 2^j */
constexpr uint32_t kAuthLeavesPerXmss = 7U;
constexpr uint32_t kTotalLeaf0 = kHtD * kAuthLeavesPerXmss; /* 154 */

__aicore__ inline uint32_t RunXmssAuthHtShard(uint32_t nCores, __gm__ uint8_t *tilingBase)
{
    for (uint32_t t = 0U; t < kTotalLeaf0; ++t) {
        (void)t;
        const uint32_t ok =
            SlhWotsOneShotShard::RunLeaf0OneShotShard(nCores, tilingBase);
        if (ok == 0U) {
            return 0U;
        }
    }
    return 1U;
}

}  // namespace SlhWotsXmssAuthShard
