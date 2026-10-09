/**
 * @file slh_bridge_oneshot_ub.hpp
 * @brief Bridge 公平基线：对 active case 逐条 Shake256 OneShot（非 ProcessInline）。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_oneshot_shake.hpp"

namespace SlhBridgeOneShot {

__aicore__ inline uint32_t RunActiveCaseOneShot()
{
    const uint32_t batch = SlhHashBatchActive::kBatch;
    const uint32_t maxMsg = SlhHashBatchActive::kMaxMsgLen;
    const uint32_t outLen = SlhHashBatchActive::kOutLen;
    for (uint32_t b = 0; b < batch; ++b) {
        const uint32_t len = SlhHashBatchActive::kLengths[b];
        uint8_t dig[16];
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

}  // namespace SlhBridgeOneShot
