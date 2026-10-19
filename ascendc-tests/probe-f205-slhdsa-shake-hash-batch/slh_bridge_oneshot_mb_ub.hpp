/**
 * @file slh_bridge_oneshot_mb_ub.hpp
 * @brief P2b：batch 按 L 路 SoA OneShot 填满（余数串行 OneShot）。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_oneshot_shake.hpp"
#include "slh_oneshot_shake_mb.hpp"

#include "kernel_operator.h"

#ifndef SLH_MB_L
#define SLH_MB_L 2
#endif

namespace SlhBridgeOneShotMb {

__aicore__ inline uint32_t RunActiveCaseOneShotMb()
{
    constexpr uint32_t L = static_cast<uint32_t>(SLH_MB_L);
    const uint32_t batch = SlhHashBatchActive::kBatch;
    const uint32_t maxMsg = SlhHashBatchActive::kMaxMsgLen;
    const uint32_t outLen = SlhHashBatchActive::kOutLen;
    if (outLen > 32U || L == 0U) {
        return 0U;
    }

    uint32_t b = 0;
    while (b + L <= batch) {
        const uint8_t *ins[L];
        uint32_t lens[L];
        uint8_t dig[L][32];
        for (uint32_t lane = 0; lane < L; ++lane) {
            lens[lane] = SlhHashBatchActive::kLengths[b + lane];
            ins[lane] = &SlhHashBatchActive::kX[(b + lane) * maxMsg];
        }
        SlhOneShotMb::Shake256Mb<L>(dig, outLen, ins, lens);
        for (uint32_t lane = 0; lane < L; ++lane) {
            for (uint32_t i = 0; i < outLen; ++i) {
                if (dig[lane][i] !=
                    SlhHashBatchActive::kGoldenY[(b + lane) * outLen + i]) {
                    return 0U;
                }
            }
        }
        b += L;
    }
    uint8_t dig1[32];
    for (; b < batch; ++b) {
        const uint32_t len = SlhHashBatchActive::kLengths[b];
        const uint8_t *msg = &SlhHashBatchActive::kX[b * maxMsg];
        SlhOneShot::Shake256(dig1, outLen, msg, len);
        for (uint32_t i = 0; i < outLen; ++i) {
            if (dig1[i] !=
                SlhHashBatchActive::kGoldenY[b * outLen + i]) {
                return 0U;
            }
        }
    }
    return 1U;
}

}  // namespace SlhBridgeOneShotMb
