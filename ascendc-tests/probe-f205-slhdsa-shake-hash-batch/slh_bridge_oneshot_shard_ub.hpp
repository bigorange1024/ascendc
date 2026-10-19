/**
 * @file slh_bridge_oneshot_shard_ub.hpp
 * @brief P2a：同形短消息 × batch，按 AIV 下标 stride 分片，每核 OneShot。
 *
 * 分片：b = bid, bid+nCores, ...（WOTS 同一步 len 路独立 F 的模型）。
 * pass 落盘：入口 `WriteCorePassSlot32`（32B DataCopy）；禁标量写 corePass。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_oneshot_shake.hpp"

#include "kernel_operator.h"

namespace SlhBridgeOneShotShard {

__aicore__ inline uint32_t RunActiveCaseOneShotShard(uint32_t nCores)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (nCores == 0U) {
        return 0U;
    }
    if (bid >= nCores) {
        return 1U;
    }

    const uint32_t batch = SlhHashBatchActive::kBatch;
    const uint32_t maxMsg = SlhHashBatchActive::kMaxMsgLen;
    const uint32_t outLen = SlhHashBatchActive::kOutLen;
    if (outLen > 32U) {
        return 0U;
    }

    uint8_t dig[32];
    for (uint32_t b = bid; b < batch; b += nCores) {
        const uint32_t len = SlhHashBatchActive::kLengths[b];
        const uint8_t *msg = &SlhHashBatchActive::kX[b * maxMsg];
        SlhOneShot::Shake256(dig, outLen, msg, len);
        for (uint32_t i = 0; i < outLen; ++i) {
            if (dig[i] != SlhHashBatchActive::kGoldenY[b * outLen + i]) {
                return 0U;
            }
        }
    }
    return 1U;
}

}  // namespace SlhBridgeOneShotShard
