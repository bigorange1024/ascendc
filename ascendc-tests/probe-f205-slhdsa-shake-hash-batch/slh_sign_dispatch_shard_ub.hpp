/**
 * @file slh_sign_dispatch_shard_ub.hpp
 * @brief E5a 分片：同 launch 挂 WOTS leaf0 分片 + FORS 叶子分片（非完整 SignInternal）。
 *
 * 每 AIV 对 WOTS chain 与 FORS 树用同一 bid/stride；无 SyncAll。
 * 用于估 Sign 热路径砖块包在多核下的加速与相对整签稀释。
 */
#pragma once

#include "slh_fors_oneshot_shard_ub.hpp"
#include "slh_wots_oneshot_shard_ub.hpp"

namespace SpitSignDispatchShard {

__aicore__ inline uint32_t RunDispatchShard(uint32_t nCores, __gm__ uint8_t *tilingBase)
{
    const uint32_t wotsPass =
        SlhWotsOneShotShard::RunLeaf0OneShotShard(nCores, tilingBase);
    if (wotsPass == 0U) {
        return 0U;
    }
    return SlhForsOneShotShard::RunForsLeavesShard(nCores, tilingBase);
}

}  // namespace SpitSignDispatchShard
