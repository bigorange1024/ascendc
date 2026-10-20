/**
 * @file slh_wots_oneshot_shard_ub.hpp
 * @brief WOTS+ leaf0 多 AIV：按 chain stride 分片；ProcessInline 批 F（与 wots_leaf0 同路径，避 OneShot/bswap）。
 *
 * 每核只跑自己的 chain 子集，对拍 kGoldenChains；无 SyncAll / ShakeT。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_wots_batch_ub.hpp"

#include "kernel_operator.h"

namespace SlhWotsOneShotShard {

using SlhWotsBatch::kN;
using SlhWotsBatch::kLen;
using SlhWotsBatch::kW1;
using SlhWotsBatch::kMsgF;
using SlhWotsBatch::kAdrsWotsHash;
using SlhWotsBatch::kAdrsWotsPrf;
using SlhWotsBatch::AdrsZero;
using SlhWotsBatch::AdrsSetU32;
using SlhWotsBatch::PackFRow;
using SlhWotsBatch::RunBatchF;

__aicore__ inline uint32_t RunLeaf0OneShotShard(uint32_t nCores, __gm__ uint8_t * /*tilingBase*/)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (nCores == 0U) {
        return 0U;
    }
    if (bid >= nCores) {
        return 1U;
    }

    uint32_t localN = 0U;
    for (uint32_t k = bid; k < kLen; k += nCores) {
        localN++;
    }
    if (localN == 0U) {
        return 1U;
    }

    uint8_t pk_seed[kN];
    uint8_t sk_seed[kN];
    for (uint32_t i = 0; i < kN; ++i) {
        sk_seed[i] = SlhWotsActive::kSkSeed[i];
        pk_seed[i] = SlhWotsActive::kPkSeed[i];
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> chainBuf;

    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(localN * kMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(localN * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(localN * kN));
    pipe.InitBuffer(chainBuf, ShakeXofUb::CeilAlign32(localN * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> chainUb = chainBuf.Get<uint8_t>();

    uint8_t adrs[32];
    AdrsZero(adrs);
    AdrsSetU32(adrs, 0U, SlhWotsActive::kLayer);
    AdrsSetU32(adrs, 5U, 0U);

    /* PRF for owned chains */
    {
        uint32_t row = 0U;
        for (uint32_t k = bid; k < kLen; k += nCores) {
            AdrsSetU32(adrs, 4U, kAdrsWotsPrf);
            AdrsSetU32(adrs, 6U, k);
            AdrsSetU32(adrs, 7U, 0U);
            PackFRow(xUb, row, pk_seed, adrs, sk_seed);
            row++;
        }
        RunBatchF(xUb, lenUb, yUb, stagingUb, localN);
        for (uint32_t i = 0; i < localN * kN; ++i) {
            chainUb.SetValue(i, yUb.GetValue(i));
        }
    }

    for (uint32_t j = 0; j < kW1; ++j) {
        uint32_t row = 0U;
        for (uint32_t k = bid; k < kLen; k += nCores) {
            AdrsSetU32(adrs, 4U, kAdrsWotsHash);
            AdrsSetU32(adrs, 6U, k);
            AdrsSetU32(adrs, 7U, j);
            uint8_t m1[kN];
            for (uint32_t i = 0; i < kN; ++i) {
                m1[i] = chainUb.GetValue(row * kN + i);
            }
            PackFRow(xUb, row, pk_seed, adrs, m1);
            row++;
        }
        RunBatchF(xUb, lenUb, yUb, stagingUb, localN);
        for (uint32_t i = 0; i < localN * kN; ++i) {
            chainUb.SetValue(i, yUb.GetValue(i));
        }
    }

    uint32_t row = 0U;
    for (uint32_t k = bid; k < kLen; k += nCores) {
        for (uint32_t i = 0; i < kN; ++i) {
            if (chainUb.GetValue(row * kN + i) != SlhWotsActive::kGoldenChains[k * kN + i]) {
                return 0U;
            }
        }
        row++;
    }
    return 1U;
}

}  // namespace SlhWotsOneShotShard
