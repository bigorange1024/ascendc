/**
 * @file slh_wots_ht_d_shard_ub.hpp
 * @brief FIPS205 HT 量级：d=22 次 WOTS leaf0 chain 分片（128f hypertree 层数）。
 *
 * 每层复用 wots_leaf0_shard（PRF+15×F）；层间无依赖（perf 探针，非真 HT 消息链）。
 * 用于估「若 Sign 内各层 WOTS 均可切」的占比与 η。无 SyncAll。
 */
#pragma once

#include "slh_wots_oneshot_shard_ub.hpp"

namespace SlhWotsHtDShard {

/** SLH-DSA-SHAKE-128f：d=22 */
constexpr uint32_t kHtD = 22U;

__aicore__ inline uint32_t RunHtDShard(uint32_t nCores, __gm__ uint8_t *tilingBase)
{
    for (uint32_t d = 0U; d < kHtD; ++d) {
        (void)d;
        const uint32_t ok =
            SlhWotsOneShotShard::RunLeaf0OneShotShard(nCores, tilingBase);
        if (ok == 0U) {
            return 0U;
        }
    }
    return 1U;
}

}  // namespace SlhWotsHtDShard
