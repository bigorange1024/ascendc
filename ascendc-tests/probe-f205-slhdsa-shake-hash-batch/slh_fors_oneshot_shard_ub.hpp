/**
 * @file slh_fors_oneshot_shard_ub.hpp
 * @brief FORS 叶子同层：按树下标 stride 分给 N 个 AIV；ProcessInline 批 PRF+F。
 *
 * 对拍 kGoldenLeaves；无 SyncAll。路径对齐 fors_leaves / wots_leaf0_shard。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_fors_batch_ub.hpp"

#include "kernel_operator.h"

namespace SlhForsOneShotShard {

using SlhForsBatch::kN;
using SlhForsBatch::kMsgF;
using SlhForsBatch::kAdrsForsTree;
using SlhForsBatch::kAdrsForsPrf;
using SlhForsBatch::AdrsZero;
using SlhForsBatch::AdrsSetU32;
using SlhForsBatch::PackFRow;
using SlhForsBatch::RunBatchF;

__aicore__ inline uint32_t RunForsLeavesShard(uint32_t nCores, __gm__ uint8_t * /*tilingBase*/)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    const uint32_t kTrees = SlhForsActive::kTrees;
    const uint32_t a = SlhForsActive::kA;
    if (nCores == 0U) {
        return 0U;
    }
    if (bid >= nCores) {
        return 1U;
    }

    uint32_t localN = 0U;
    for (uint32_t t = bid; t < kTrees; t += nCores) {
        localN++;
    }
    if (localN == 0U) {
        return 1U;
    }

    uint8_t pk_seed[kN];
    uint8_t sk_seed[kN];
    for (uint32_t i = 0; i < kN; ++i) {
        sk_seed[i] = SlhForsActive::kSkSeed[i];
        pk_seed[i] = SlhForsActive::kPkSeed[i];
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> leafBuf;

    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(localN * kMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(localN * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(localN * kN));
    pipe.InitBuffer(leafBuf, ShakeXofUb::CeilAlign32(localN * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> leafUb = leafBuf.Get<uint8_t>();

    /* PRF batch for owned trees */
    {
        uint32_t row = 0U;
        for (uint32_t t = bid; t < kTrees; t += nCores) {
            uint8_t adrs[32];
            AdrsZero(adrs);
            AdrsSetU32(adrs, 5U, 0U);
            AdrsSetU32(adrs, 7U, t << a);
            AdrsSetU32(adrs, 4U, kAdrsForsPrf);
            AdrsSetU32(adrs, 6U, 0U);
            PackFRow(xUb, row, pk_seed, adrs, sk_seed);
            row++;
        }
        RunBatchF(xUb, lenUb, yUb, stagingUb, localN);
        for (uint32_t i = 0; i < localN * kN; ++i) {
            leafUb.SetValue(i, yUb.GetValue(i));
        }
    }

    /* F batch */
    {
        uint32_t row = 0U;
        for (uint32_t t = bid; t < kTrees; t += nCores) {
            uint8_t adrs[32];
            AdrsZero(adrs);
            AdrsSetU32(adrs, 5U, 0U);
            AdrsSetU32(adrs, 7U, t << a);
            AdrsSetU32(adrs, 4U, kAdrsForsTree);
            AdrsSetU32(adrs, 6U, 0U);
            uint8_t m1[kN];
            for (uint32_t i = 0; i < kN; ++i) {
                m1[i] = leafUb.GetValue(row * kN + i);
            }
            PackFRow(xUb, row, pk_seed, adrs, m1);
            row++;
        }
        RunBatchF(xUb, lenUb, yUb, stagingUb, localN);
        for (uint32_t i = 0; i < localN * kN; ++i) {
            leafUb.SetValue(i, yUb.GetValue(i));
        }
    }

    uint32_t row = 0U;
    for (uint32_t t = bid; t < kTrees; t += nCores) {
        for (uint32_t i = 0; i < kN; ++i) {
            if (leafUb.GetValue(row * kN + i) != SlhForsActive::kGoldenLeaves[t * kN + i]) {
                return 0U;
            }
        }
        row++;
    }
    return 1U;
}

}  // namespace SlhForsOneShotShard
