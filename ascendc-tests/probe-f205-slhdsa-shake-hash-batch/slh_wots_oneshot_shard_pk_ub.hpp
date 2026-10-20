/**
 * @file slh_wots_oneshot_shard_pk_ub.hpp
 * @brief WOTS leaf0：chain 分片 → GM 槽 → SyncAll<AIV> → core0 ShakeT 对拍 kGoldenPk。
 *
 * 这是签内接线的最小完整切面（有归约），相对仅对拍 chain 的 shard。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_bridge_multicore_layout.hpp"
#include "slh_wots_batch_ub.hpp"

#include "kernel_operator.h"

namespace SlhWotsOneShotShardPk {

using SlhWotsBatch::kN;
using SlhWotsBatch::kLen;
using SlhWotsBatch::kW1;
using SlhWotsBatch::kMsgF;
using SlhWotsBatch::kAdrsWotsHash;
using SlhWotsBatch::kAdrsWotsPrf;
using SlhWotsBatch::kAdrsWotsPk;
using SlhWotsBatch::AdrsZero;
using SlhWotsBatch::AdrsSetU32;
using SlhWotsBatch::PackFRow;
using SlhWotsBatch::RunBatchF;
using SlhWotsBatch::RunShakeT;

__aicore__ inline size_t ChainSlotOff(uint32_t chainIdx)
{
    return SlhBridgeMultiCore::kTilingBytes +
           static_cast<size_t>(chainIdx) * SlhBridgeMultiCore::kWotsChainStrideBytes;
}

/** 32B DataCopy 写一颗 chain 终值（前 16B 有效）。 */
__aicore__ inline void WriteChainSlot32(__gm__ uint8_t *slotGm, const uint8_t chain[kN])
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, SlhBridgeMultiCore::kWotsChainStrideBytes);
    AscendC::LocalTensor<uint8_t> ub = buf.Get<uint8_t>();
    for (uint32_t i = 0; i < SlhBridgeMultiCore::kWotsChainStrideBytes; ++i) {
        ub.SetValue(static_cast<int32_t>(i), 0);
    }
    for (uint32_t i = 0; i < kN; ++i) {
        ub.SetValue(static_cast<int32_t>(i), chain[i]);
    }
    AscendC::GlobalTensor<uint8_t> gt;
    gt.SetGlobalBuffer(slotGm, SlhBridgeMultiCore::kWotsChainStrideBytes);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, ub, static_cast<int32_t>(SlhBridgeMultiCore::kWotsChainStrideBytes));
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void ReadChainSlot32(__gm__ uint8_t *slotGm, uint8_t chain[kN])
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, SlhBridgeMultiCore::kWotsChainStrideBytes);
    AscendC::LocalTensor<uint8_t> ub = buf.Get<uint8_t>();
    AscendC::GlobalTensor<uint8_t> gt;
    gt.SetGlobalBuffer(slotGm, SlhBridgeMultiCore::kWotsChainStrideBytes);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(ub, gt, static_cast<int32_t>(SlhBridgeMultiCore::kWotsChainStrideBytes));
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < kN; ++i) {
        chain[i] = ub.GetValue(static_cast<int32_t>(i));
    }
}

/**
 * @return 本核 pass（1=OK）。空核/无工作核仍必须走到 SyncAll。
 */
__aicore__ inline uint32_t RunLeaf0ShardPk(uint32_t nCores, __gm__ uint8_t *tilingBase)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    uint32_t localPass = 1U;

    if (nCores == 0U) {
        return 0U;
    }

    /* 有工作的核：算 chain 子集 → 栈暂存 →（pipe 析构后）写 GM 槽 */
    if (bid < nCores) {
        uint32_t localN = 0U;
        for (uint32_t k = bid; k < kLen; k += nCores) {
            localN++;
        }
        if (localN > 0U) {
            uint8_t localChains[kLen * kN];
            uint32_t localIdxs[kLen];
            uint32_t localPassTmp = 1U;
            {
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
                    localIdxs[row] = k;
                    for (uint32_t i = 0; i < kN; ++i) {
                        localChains[row * kN + i] = chainUb.GetValue(row * kN + i);
                        if (localChains[row * kN + i] != SlhWotsActive::kGoldenChains[k * kN + i]) {
                            localPassTmp = 0U;
                        }
                    }
                    row++;
                }
            } /* 算链 TPipe 析构 */

            localPass = localPassTmp;
            for (uint32_t row = 0; row < localN; ++row) {
                WriteChainSlot32(tilingBase + ChainSlotOff(localIdxs[row]), &localChains[row * kN]);
            }
        }
    }

    /* 全核同进：禁部分核提前 return */
    AscendC::SyncAll</*isAIVOnly=*/true>();

    /* core0：先读槽到栈（独立短 TPipe），再开 ShakeT 大 pipe — 禁嵌套 */
    if (bid == 0U && localPass == 1U) {
        uint8_t pk_seed[kN];
        uint8_t chainsFlat[kLen * kN];
        for (uint32_t i = 0; i < kN; ++i) {
            pk_seed[i] = SlhWotsActive::kPkSeed[i];
        }
        for (uint32_t k = 0; k < kLen; ++k) {
            uint8_t c[kN];
            ReadChainSlot32(tilingBase + ChainSlotOff(k), c);
            for (uint32_t i = 0; i < kN; ++i) {
                chainsFlat[k * kN + i] = c[i];
            }
        }

        AscendC::TPipe pipe;
        AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
        AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
        AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
        AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
        AscendC::TBuf<AscendC::TPosition::VECCALC> chainBuf;
        const uint32_t xBytes =
            (kLen * kMsgF > SlhWotsBatch::kMsgT) ? (kLen * kMsgF) : SlhWotsBatch::kMsgT;
        pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(xBytes));
        pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kLen * static_cast<uint32_t>(sizeof(uint32_t))));
        pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
        pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kLen * kN));
        pipe.InitBuffer(chainBuf, ShakeXofUb::CeilAlign32(kLen * kN));
        AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
        AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
        AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
        AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
        AscendC::LocalTensor<uint8_t> chainUb = chainBuf.Get<uint8_t>();

        for (uint32_t i = 0; i < kLen * kN; ++i) {
            chainUb.SetValue(i, chainsFlat[i]);
        }

        uint8_t adrs[32];
        AdrsZero(adrs);
        AdrsSetU32(adrs, 0U, SlhWotsActive::kLayer);
        AdrsSetU32(adrs, 5U, 0U);
        AdrsSetU32(adrs, 4U, kAdrsWotsPk);
        AdrsSetU32(adrs, 6U, 0U);
        AdrsSetU32(adrs, 7U, 0U);
        RunShakeT(xUb, lenUb, yUb, stagingUb, pk_seed, adrs, chainUb);
        for (uint32_t i = 0; i < kN; ++i) {
            if (yUb.GetValue(i) != SlhWotsActive::kGoldenPk[i]) {
                localPass = 0U;
            }
        }
    }

    return localPass;
}

}  // namespace SlhWotsOneShotShardPk
