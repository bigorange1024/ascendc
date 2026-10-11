/**
 * @file sha2_bridge_oneshot_ub.hpp
 * @brief 单核最优：N× FIPS 205 HashF（SHA-256 + ADRSc + state_seeded）。
 *
 * 单用例：batch=1；Batch：统一 batch=35（对齐 SHAKE 矩阵宽度 = WOTS len@n=16）。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "fips205_device_sha2.hpp"

namespace Sha2BridgeOneShot {

__aicore__ inline uint32_t RunActiveCaseOneShot()
{
    const uint32_t batch = Sha2HashBatchActive::kBatch;
    const uint32_t maxMsg = Sha2HashBatchActive::kMaxMsgLen;
    const uint32_t n = Sha2HashBatchActive::kN;
    const uint32_t outLen = Sha2HashBatchActive::kOutLen;
    if (outLen != n || n > 32U) {
        return 0U;
    }
    /* 布局：pk_seed[n] ‖ ADRS[32] ‖ m1[n] */
    if (maxMsg < n + 32U + n) {
        return 0U;
    }

    uint8_t dig[32];
    for (uint32_t b = 0; b < batch; ++b) {
        const uint8_t *row = &Sha2HashBatchActive::kX[b * maxMsg];
        const uint8_t *pkSeed = row;
        const uint8_t *adrs = row + n;
        const uint8_t *m1 = row + n + 32U;

        Fips205Sha2::SeededSha2 seeded{};
        Fips205Sha2::InitSeeded(seeded, pkSeed, n);
        Fips205Sha2::HashF(dig, seeded, adrs, m1);

        for (uint32_t i = 0; i < outLen; ++i) {
            if (dig[i] != Sha2HashBatchActive::kGoldenY[b * outLen + i]) {
                return 0U;
            }
        }
    }
    return 1U;
}

}  // namespace Sha2BridgeOneShot
