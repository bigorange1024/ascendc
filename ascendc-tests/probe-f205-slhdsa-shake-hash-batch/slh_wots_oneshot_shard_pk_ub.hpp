/**
 * @file slh_wots_oneshot_shard_pk_ub.hpp
 * @brief WOTS leaf0：chain 分片 → GM 槽 →（可选 SyncAll / Host 两段）→ core0 ShakeT。
 *
 * SLH_WOTS_PK_BARRIER（编译期，默认 host）：
 * - host：两段 Host launch（phase=1/2）；禁设备 SyncAll（生产默认）。
 * - none：单 launch 融合，无 SyncAll（MI=1 可对拍；多核竞态，仅作开销基线）。
 * - soft：单 launch + 软 SyncAll(gm,ub,usedCores)（cannbot「轻量」路径；量 SyncAll 开销）。
 * - hard：单 launch + SyncAll<true>()（本栈 AIV_ONLY/MIX 曾 507015）。
 *
 * NPU 既有证据：硬 SyncAll→507015；软 SyncAll MI=1 PASS / MI>1 挂死；host 两段 PASS。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_bridge_multicore_layout.hpp"
#include "slh_wots_batch_ub.hpp"

#include "kernel_operator.h"

namespace SlhWotsOneShotShardPk {

constexpr uint32_t kPhaseFused = SlhBridgeMultiCore::kWotsPkPhaseFused;
constexpr uint32_t kPhaseShard = SlhBridgeMultiCore::kWotsPkPhaseShard;
constexpr uint32_t kPhasePk = SlhBridgeMultiCore::kWotsPkPhasePk;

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

__aicore__ inline uint32_t ChainSlotOff(uint32_t chainIdx)
{
    return static_cast<uint32_t>(SlhBridgeMultiCore::kTilingBytes) +
           chainIdx * SlhBridgeMultiCore::kWotsChainStrideBytes;
}

__aicore__ inline uint32_t SoftSyncOff()
{
    return static_cast<uint32_t>(SlhBridgeMultiCore::kWotsSoftSyncOff);
}

__aicore__ inline void WriteChainRowFromUb(__gm__ uint8_t *tilingBase, uint32_t chainIdx,
                                           AscendC::LocalTensor<uint8_t> &chainUb, uint32_t row,
                                           AscendC::LocalTensor<uint32_t> &slotUb)
{
    constexpr uint32_t kWords = SlhBridgeMultiCore::kWotsChainStrideBytes / 4U;
    for (uint32_t w = 0; w < kWords; ++w) {
        slotUb.SetValue(static_cast<int32_t>(w), 0U);
    }
    for (uint32_t i = 0; i < kN; ++i) {
        const uint32_t w = i / 4U;
        const uint32_t sh = (i % 4U) * 8U;
        uint32_t v = slotUb.GetValue(static_cast<int32_t>(w));
        v |= static_cast<uint32_t>(chainUb.GetValue(static_cast<int32_t>(row * kN + i))) << sh;
        slotUb.SetValue(static_cast<int32_t>(w), v);
    }
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(tilingBase + ChainSlotOff(chainIdx)), kWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, slotUb, static_cast<int32_t>(kWords));
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void ReadChainRowToUb(__gm__ uint8_t *tilingBase, uint32_t chainIdx,
                                        AscendC::LocalTensor<uint8_t> &chainUb, uint32_t row,
                                        AscendC::LocalTensor<uint32_t> &slotUb)
{
    constexpr uint32_t kWords = SlhBridgeMultiCore::kWotsChainStrideBytes / 4U;
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(tilingBase + ChainSlotOff(chainIdx)), kWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(slotUb, gt, static_cast<int32_t>(kWords));
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < kN; ++i) {
        const uint32_t w = i / 4U;
        const uint32_t sh = (i % 4U) * 8U;
        const uint32_t v = slotUb.GetValue(static_cast<int32_t>(w));
        chainUb.SetValue(static_cast<int32_t>(row * kN + i),
                         static_cast<uint8_t>((v >> sh) & 0xffU));
    }
}

__aicore__ inline uint32_t RunPkFromGmSlots(__gm__ uint8_t *tilingBase)
{
    uint32_t localPass = 1U;
    uint8_t pk_seed[kN];
    for (uint32_t i = 0; i < kN; ++i) {
        pk_seed[i] = SlhWotsActive::kPkSeed[i];
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> chainBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    const uint32_t xBytes =
        (kLen * kMsgF > SlhWotsBatch::kMsgT) ? (kLen * kMsgF) : SlhWotsBatch::kMsgT;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(xBytes));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kLen * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kLen * kN));
    pipe.InitBuffer(chainBuf, ShakeXofUb::CeilAlign32(kLen * kN));
    pipe.InitBuffer(slotBuf, SlhBridgeMultiCore::kWotsChainStrideBytes);
    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> chainUb = chainBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

    for (uint32_t k = 0; k < kLen; ++k) {
        ReadChainRowToUb(tilingBase, k, chainUb, k, slotUb);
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
        if (yUb.GetValue(static_cast<int32_t>(i)) != SlhWotsActive::kGoldenPk[i]) {
            localPass = 0U;
        }
    }
    return localPass;
}

__aicore__ inline uint32_t RunShardWriteChains(uint32_t nCores, __gm__ uint8_t *tilingBase)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    uint32_t localPass = 1U;

    if (bid >= nCores) {
        return 0U;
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
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(localN * kMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(localN * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(localN * kN));
    pipe.InitBuffer(chainBuf, ShakeXofUb::CeilAlign32(localN * kN));
    pipe.InitBuffer(slotBuf, SlhBridgeMultiCore::kWotsChainStrideBytes);
    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> chainUb = chainBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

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
            chainUb.SetValue(static_cast<int32_t>(i), yUb.GetValue(static_cast<int32_t>(i)));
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
                m1[i] = chainUb.GetValue(static_cast<int32_t>(row * kN + i));
            }
            PackFRow(xUb, row, pk_seed, adrs, m1);
            row++;
        }
        RunBatchF(xUb, lenUb, yUb, stagingUb, localN);
        for (uint32_t i = 0; i < localN * kN; ++i) {
            chainUb.SetValue(static_cast<int32_t>(i), yUb.GetValue(static_cast<int32_t>(i)));
        }
    }

    {
        uint32_t row = 0U;
        for (uint32_t k = bid; k < kLen; k += nCores) {
            for (uint32_t i = 0; i < kN; ++i) {
                const uint8_t b = chainUb.GetValue(static_cast<int32_t>(row * kN + i));
                if (b != SlhWotsActive::kGoldenChains[k * kN + i]) {
                    localPass = 0U;
                }
            }
            WriteChainRowFromUb(tilingBase, k, chainUb, row, slotUb);
            row++;
        }
    }
    return localPass;
}

/** 设备侧屏障：none=空；soft=GM 轮询；hard=硬件 SyncAll。 */
__aicore__ inline void RunBarrier(uint32_t nCores, __gm__ uint8_t *tilingBase)
{
#if defined(SLH_WOTS_PK_BARRIER_SOFT)
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> syncBuf;
    const uint32_t syncWords =
        (nCores * (SlhBridgeMultiCore::kPassStrideBytes / 4U) > 8U)
            ? (nCores * (SlhBridgeMultiCore::kPassStrideBytes / 4U))
            : 8U;
    pipe.InitBuffer(syncBuf, ShakeXofUb::CeilAlign32(syncWords * static_cast<uint32_t>(sizeof(int32_t))));
    AscendC::LocalTensor<int32_t> syncUb = syncBuf.Get<int32_t>();
    AscendC::GlobalTensor<int32_t> syncGm;
    syncGm.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(tilingBase + SoftSyncOff()),
                           static_cast<int32_t>(nCores * (SlhBridgeMultiCore::kPassStrideBytes / 4U)));
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::SyncAll(syncGm, syncUb, static_cast<int32_t>(nCores));
    AscendC::PipeBarrier<PIPE_ALL>();
#elif defined(SLH_WOTS_PK_BARRIER_HARD)
    (void)nCores;
    (void)tilingBase;
    AscendC::SyncAll</*isAIVOnly=*/true>();
#else
    /* BARRIER_NONE 或 host 两段路径不在此调用 */
    (void)nCores;
    (void)tilingBase;
#endif
}

/**
 * @param phase kPhaseFused | kPhaseShard | kPhasePk
 * @return 本核 pass（1=OK）
 */
__aicore__ inline uint32_t RunLeaf0ShardPk(uint32_t nCores, __gm__ uint8_t *tilingBase, uint32_t phase)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    uint32_t localPass = 1U;

    if (nCores == 0U) {
        return 0U;
    }

    if (phase == kPhasePk) {
        if (bid != 0U) {
            return 1U;
        }
        return RunPkFromGmSlots(tilingBase);
    }

    if (phase == kPhaseShard) {
        return RunShardWriteChains(nCores, tilingBase);
    }

    /* fused：shard → barrier → core0 pk */
    localPass = RunShardWriteChains(nCores, tilingBase);
#if defined(SLH_WOTS_PK_BARRIER_SOFT) || defined(SLH_WOTS_PK_BARRIER_HARD) || \
    defined(SLH_WOTS_PK_BARRIER_NONE)
    RunBarrier(nCores, tilingBase);
    if (bid == 0U && localPass == 1U) {
        localPass = RunPkFromGmSlots(tilingBase);
    }
#else
    /* host 默认不应以 fused phase 进核；兜底按 shard-only */
    (void)bid;
#endif
    return localPass;
}

}  // namespace SlhWotsOneShotShardPk
