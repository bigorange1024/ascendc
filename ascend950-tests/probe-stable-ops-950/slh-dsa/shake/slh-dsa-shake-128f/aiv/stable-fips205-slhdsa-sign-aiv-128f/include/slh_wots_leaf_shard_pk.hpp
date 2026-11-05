/**
 * @file slh_wots_leaf_shard_pk.hpp
 * @brief Sign 树内 Wots leaf0 垂直切片：chain 分片 → Host sync → core0 HashT。
 *
 * 禁设备 SyncAll。phase 经 meta[3]；chain 槽落在 gSig+kChainBase（Wots 仅用前 n 字节作 PK）。
 * SHARD 阶段只算本核 owned chains（标量 WotsChain），避免与写槽 TPipe 嵌套。
 */
#pragma once

#include "kernel_operator.h"

namespace slh_shake {
namespace WotsLeafShardPk {

constexpr uint32_t kPhaseShard = 1U;
constexpr uint32_t kPhasePk = 2U;
constexpr uint32_t kChainBase = 64U;
constexpr uint32_t kChainStride = 32U;
constexpr uint32_t kLen128 = 35U;

__aicore__ inline uint32_t ChainOff(uint32_t chainIdx)
{
    return kChainBase + chainIdx * kChainStride;
}

/**
 * phase=SHARD：本核只跑 owned chains 并写入 gSig 槽；
 * phase=PK：core0 读齐 → HashT → gSig[0..n)。
 * ADRS 须已设好 layer/tree/keypair（与 WotsPkgenLeaf0 一致）。
 * @return 1=OK
 */
__aicore__ inline uint32_t RunWotsLeaf0ShardPk(Ctx &c, __gm__ uint8_t *gSig, uint32_t nCores,
                                               uint32_t phase)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    const uint32_t w1 = kW - 1U;
    if (nCores == 0U || n != kN || len != kLen128) {
        return 0U;
    }
    if (bid >= nCores) {
        return 1U;
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    pipe.InitBuffer(slotBuf, kChainStride);
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

    if (phase == kPhaseShard) {
        uint8_t row[kN];
        for (uint32_t k = bid; k < len; k += nCores) {
            AdrsSetChain(c, k);
            WotsChain(c, row, w1);
            for (uint32_t w = 0; w < kChainStride / 4U; ++w) {
                slotUb.SetValue(static_cast<int32_t>(w), 0U);
            }
            for (uint32_t i = 0; i < n; ++i) {
                const uint32_t ww = i / 4U;
                const uint32_t sh = (i % 4U) * 8U;
                uint32_t v = slotUb.GetValue(static_cast<int32_t>(ww));
                v |= static_cast<uint32_t>(row[i]) << sh;
                slotUb.SetValue(static_cast<int32_t>(ww), v);
            }
            AscendC::GlobalTensor<uint32_t> gt;
            gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(gSig + ChainOff(k)),
                               kChainStride / 4U);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(gt, slotUb, static_cast<int32_t>(kChainStride / 4U));
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        return 1U;
    }

    if (phase == kPhasePk) {
        if (bid != 0U) {
            return 1U;
        }
        uint8_t tmp[kMaxLen * kMaxN];
        for (uint32_t k = 0; k < len; ++k) {
            AscendC::GlobalTensor<uint32_t> gt;
            gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(gSig + ChainOff(k)),
                               kChainStride / 4U);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(slotUb, gt, static_cast<int32_t>(kChainStride / 4U));
            AscendC::PipeBarrier<PIPE_ALL>();
            for (uint32_t i = 0; i < n; ++i) {
                const uint32_t ww = i / 4U;
                const uint32_t sh = (i % 4U) * 8U;
                const uint32_t v = slotUb.GetValue(static_cast<int32_t>(ww));
                tmp[k * n + i] = static_cast<uint8_t>((v >> sh) & 0xffU);
            }
        }
        uint8_t pk[kMaxN];
        AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
        HashT(c, pk, tmp, len * n);
        for (uint32_t i = 0; i < n; ++i) {
            gSig[i] = pk[i];
        }
        return 1U;
    }
    return 0U;
}

}  // namespace WotsLeafShardPk
}  // namespace slh_shake
