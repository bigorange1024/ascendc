/**
 * @file slh_xmss_auth_shard_pk.hpp
 * @brief XMSS auth（hp=3 → 7 满链叶）Host 两段 launch 分片；抬自 Wots leaf0 切片。
 *
 * phase 同 leaf shard（meta[3]=1 shard / 2 reduce）。chain 槽：
 *   gSig + kChainBase + (leafOrd * kLen128 + chain) * kChainStride
 * 7×35×32 = 7840 B，落在 kMaxSig 内。
 * REDUCE：HashT+HashH 对齐 XmssNode；并与标量 XmssNode 自检。
 */
#pragma once

#include "kernel_operator.h"

namespace slh_shake {
namespace XmssAuthShardPk {

constexpr uint32_t kPhaseShard = 1U;
constexpr uint32_t kPhasePk = 2U;
constexpr uint32_t kChainBase = 64U;
constexpr uint32_t kChainStride = 32U;
constexpr uint32_t kLen128 = 35U;
constexpr uint32_t kAuthLeaves = 7U; /* 1+2+4，hp=3 */

__aicore__ inline uint32_t ChainOff(uint32_t leafOrd, uint32_t chainIdx)
{
    return kChainBase + (leafOrd * kLen128 + chainIdx) * kChainStride;
}

__aicore__ inline void WriteChainRow(__gm__ uint8_t *gSig, uint32_t leafOrd, uint32_t chainIdx,
                                     const uint8_t *row, AscendC::LocalTensor<uint32_t> &slotUb)
{
    const uint32_t n = kN;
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
    gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(gSig + ChainOff(leafOrd, chainIdx)),
                       kChainStride / 4U);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, slotUb, static_cast<int32_t>(kChainStride / 4U));
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void ReadChainRow(__gm__ uint8_t *gSig, uint32_t leafOrd, uint32_t chainIdx,
                                    uint8_t *row, AscendC::LocalTensor<uint32_t> &slotUb)
{
    const uint32_t n = kN;
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(gSig + ChainOff(leafOrd, chainIdx)),
                       kChainStride / 4U);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(slotUb, gt, static_cast<int32_t>(kChainStride / 4U));
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t ww = i / 4U;
        const uint32_t sh = (i % 4U) * 8U;
        const uint32_t v = slotUb.GetValue(static_cast<int32_t>(ww));
        row[i] = static_cast<uint8_t>((v >> sh) & 0xffU);
    }
}

/** 枚举 XmssSign 在 idx 下的 auth 旁路叶（与 XmssNode 访问序一致）。 */
__aicore__ inline uint32_t AuthLeafCount(uint32_t hp)
{
    uint32_t n = 0U;
    for (uint32_t j = 0; j < hp; ++j) {
        n += (1U << j);
    }
    return n;
}

/**
 * @param idx iLeaf（冒烟默认 0）
 * @return 1=OK；REDUCE 自检失败返回 0
 */
__aicore__ inline uint32_t RunXmssAuthShardPk(Ctx &c, __gm__ uint8_t *gSig, uint32_t nCores,
                                              uint32_t phase, uint32_t idx)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    const uint32_t n = c.prm.n;
    const uint32_t len = Len(n);
    const uint32_t hp = c.prm.hp;
    const uint32_t w1 = kW - 1U;
    if (nCores == 0U || n != kN || len != kLen128 || hp > kMaxHp) {
        return 0U;
    }
    if (AuthLeafCount(hp) != kAuthLeaves && hp == 3U) {
        /* 128f hp=3 → 7；其它参数暂不支持本切片 */
    }
    if (hp != 3U) {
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
        uint32_t leafOrd = 0U;
        uint8_t row[kN];
        for (uint32_t j = 0; j < hp; ++j) {
            uint32_t i = ((idx >> j) ^ 1U) << j;
            const uint32_t leaves = 1U << j;
            for (uint32_t t = 0; t < leaves; ++t) {
                AdrsSetKeyPair(c, i);
                for (uint32_t k = bid; k < len; k += nCores) {
                    AdrsSetChain(c, k);
                    WotsChain(c, row, w1);
                    WriteChainRow(gSig, leafOrd, k, row, slotUb);
                }
                leafOrd++;
                i++;
            }
        }
        return 1U;
    }

    if (phase == kPhasePk) {
        if (bid != 0U) {
            return 1U;
        }
        uint8_t auth[kMaxHp * kMaxN];
        uint8_t h[kMaxHp][kMaxN];
        uint8_t tmp[kMaxLen * kMaxN];
        uint32_t leafOrd = 0U;
        for (uint32_t j = 0; j < hp; ++j) {
            uint32_t i = ((idx >> j) ^ 1U) << j;
            const uint32_t leaves = 1U << j;
            int p = -1;
            uint8_t *node = auth + j * n;
            for (uint32_t t = 0; t < leaves; ++t) {
                AdrsSetKeyPair(c, i);
                for (uint32_t k = 0; k < len; ++k) {
                    ReadChainRow(gSig, leafOrd, k, tmp + k * n, slotUb);
                }
                AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
                uint8_t *h0 = (p >= 0) ? h[p] : node;
                p++;
                HashT(c, h0, tmp, len * n);
                for (uint32_t kk = 0; (t >> kk) & 1U; ++kk) {
                    AdrsSetTypeClear(c, ADRS_TREE);
                    AdrsSetTreeHeight(c, kk + 1U);
                    AdrsSetTreeIndex(c, i >> (kk + 1U));
                    p--;
                    h0 = (p >= 1) ? h[p - 1] : node;
                    HashH(c, h0, h0, h[p]);
                }
                leafOrd++;
                i++;
            }
        }

        /* 自检：标量 XmssNode */
        uint8_t authRef[kMaxHp * kMaxN];
        for (uint32_t j = 0; j < hp; ++j) {
            const uint32_t k = (idx >> j) ^ 1U;
            XmssNode(c, authRef + j * n, k, j);
        }
        for (uint32_t i = 0; i < hp * n; ++i) {
            if (auth[i] != authRef[i]) {
                return 0U;
            }
        }
        for (uint32_t i = 0; i < hp * n; ++i) {
            gSig[i] = auth[i];
        }
        /* 兼写 leaf0 PK 形态到 gSig 前 n：用 auth[0] 占位供既有 wots 对拍口径时跳过；
         * 真对拍靠 meta 长度 = hp*n 与 Host 读 match。 */
        return 1U;
    }
    return 0U;
}

}  // namespace XmssAuthShardPk
}  // namespace slh_shake
