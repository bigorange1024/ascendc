/**
 * @file slh_hash_batch_entry.cpp
 * @brief Bridge / WOTS / FORS / sign_dispatch / OneShot / Process / OneShot-shard 核入口。
 */
#include "shake_general_tiling_data.h"

#if defined(SLH_PROBE_BRIDGE_ONESHOT)
#include "slh_bridge_oneshot_ub.hpp"
#elif defined(SLH_PROBE_BRIDGE_ONESHOT_MB)
#include "slh_bridge_oneshot_mb_ub.hpp"
#elif defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD)
#include "slh_bridge_multicore_layout.hpp"
#include "slh_bridge_oneshot_shard_ub.hpp"
#elif defined(SLH_PROBE_BRIDGE_PROCESS)
#include "slh_bridge_multicore_layout.hpp"
#include "slh_bridge_process_ub.hpp"
#elif defined(SLH_PROBE_FORS_ONESHOT)
#include "slh_fors_oneshot_ub.hpp"
#elif defined(SLH_PROBE_SIGN_DISPATCH)
#include "slh_sign_dispatch_ub.hpp"
#elif defined(SLH_PROBE_SIGN_DISPATCH_SHARD)
#include "slh_bridge_multicore_layout.hpp"
#include "slh_sign_dispatch_shard_ub.hpp"
#elif defined(SLH_PROBE_FORS) || defined(SLH_PROBE_FORS_SERIAL)
#include "slh_fors_batch_ub.hpp"
#elif defined(SLH_PROBE_WOTS_SHARD)
#include "slh_bridge_multicore_layout.hpp"
#include "slh_wots_oneshot_shard_ub.hpp"
#elif defined(SLH_PROBE_FORS_SHARD)
#include "slh_bridge_multicore_layout.hpp"
#include "slh_fors_oneshot_shard_ub.hpp"
#elif defined(SLH_PROBE_WOTS)
#include "slh_wots_batch_ub.hpp"
#else
#include "slh_hash_batch_ub.hpp"
#endif

#if defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || defined(SLH_PROBE_BRIDGE_PROCESS) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD)
/**
 * 写本核 32B pass 槽（UB→GM DataCopy）。
 * 禁标量 `__gm__ uint32` 写：NPU/SIM MULTI_INST 下仅 1/N 槽可见（见 qa P2a）。
 */
__aicore__ inline void WriteCorePassSlot32(__gm__ uint8_t *slotGm, uint32_t pass)
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, SlhBridgeMultiCore::kPassStrideBytes);
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    constexpr uint32_t kWords = SlhBridgeMultiCore::kPassStrideBytes / 4U;
    for (uint32_t i = 0; i < kWords; ++i) {
        ub.SetValue(static_cast<int32_t>(i), 0U);
    }
    ub.SetValue(0, pass);
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(slotGm), kWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, ub, static_cast<int32_t>(kWords));
    AscendC::PipeBarrier<PIPE_ALL>();
}
#endif

extern "C" __global__ __aicore__ void slh_hash_batch(GM_ADDR tiling)
{
#if defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || defined(SLH_PROBE_WOTS_SHARD) || \
    defined(SLH_PROBE_FORS_SHARD) || defined(SLH_PROBE_SIGN_DISPATCH_SHARD)
    /* P2a / WOTS / FORS / sign_dispatch shard：AIV_ONLY · 禁 GetSubBlockIdx 误杀；32B pass 槽 */
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (g_coreType == AscendC::AIC) {
        return;
    }
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    const uint32_t bd = tp[4]; /* tiling.blockDim */
    const uint32_t blockIdx = AscendC::GetBlockIdx();
    if (bd == 0U || blockIdx >= bd) {
        return;
    }
#if defined(SLH_PROBE_WOTS_SHARD)
    const uint32_t localPass =
        SlhWotsOneShotShard::RunLeaf0OneShotShard(bd, reinterpret_cast<__gm__ uint8_t *>(tiling));
#elif defined(SLH_PROBE_FORS_SHARD)
    const uint32_t localPass =
        SlhForsOneShotShard::RunForsLeavesShard(bd, reinterpret_cast<__gm__ uint8_t *>(tiling));
#elif defined(SLH_PROBE_SIGN_DISPATCH_SHARD)
    const uint32_t localPass =
        SpitSignDispatchShard::RunDispatchShard(bd, reinterpret_cast<__gm__ uint8_t *>(tiling));
#else
    const uint32_t localPass = SlhBridgeOneShotShard::RunActiveCaseOneShotShard(bd);
#endif
    if (blockIdx < SlhBridgeMultiCore::kMaxCores) {
        const uint32_t off = static_cast<uint32_t>(SlhBridgeMultiCore::kTilingHdrBytes) +
                             blockIdx * static_cast<uint32_t>(SlhBridgeMultiCore::kPassStrideBytes);
        __gm__ uint8_t *slot = reinterpret_cast<__gm__ uint8_t *>(tiling) + off;
        WriteCorePassSlot32(slot, localPass);
    }
#elif defined(SLH_PROBE_BRIDGE_PROCESS)
    /* 各核写 32B pass 槽；Host stream sync 后汇总（与 shard 同布局） */
    const uint32_t localPass = (SlhBridgeProcess::RunActiveCaseProcess());
    const uint32_t blockIdx = AscendC::GetBlockIdx();
    if (blockIdx < SlhBridgeMultiCore::kMaxCores) {
        const uint32_t off = static_cast<uint32_t>(SlhBridgeMultiCore::kTilingHdrBytes) +
                             blockIdx * static_cast<uint32_t>(SlhBridgeMultiCore::kPassStrideBytes);
        __gm__ uint8_t *slot = reinterpret_cast<__gm__ uint8_t *>(tiling) + off;
        WriteCorePassSlot32(slot, localPass);
    }
#else
    /* bridge_oneshot 等：MULTI_INST=N → 每 AIV 各跑完整 batch；仅 AIV0 写 pass */
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (g_coreType == AscendC::AIC) {
        return;
    }
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    const uint32_t bid = AscendC::GetBlockIdx();
    const uint32_t nInst = tp[4]; /* tiling.blockDim */
    if (nInst > 0U && bid >= nInst) {
        return;
    }
    uint32_t pass = 0U;
#if defined(SLH_PROBE_BRIDGE_ONESHOT)
    pass = SlhBridgeOneShot::RunActiveCaseOneShot();
#elif defined(SLH_PROBE_BRIDGE_ONESHOT_MB)
    pass = (SlhBridgeOneShotMb::RunActiveCaseOneShotMb());
#elif defined(SLH_PROBE_FORS_ONESHOT)
    if (bid != 0U) {
        return;
    }
    pass = SlhForsOneShot::RunForsLeavesOneShot();
#elif defined(SLH_PROBE_SIGN_DISPATCH)
    if (bid != 0U) {
        return;
    }
    pass = SpitSignDispatch::RunDispatchUb();
#elif defined(SLH_PROBE_FORS) || defined(SLH_PROBE_FORS_SERIAL)
    if (bid != 0U) {
        return;
    }
    pass = SlhForsBatch::RunForsLeavesUb();
#elif defined(SLH_PROBE_WOTS)
    if (bid != 0U) {
        return;
    }
    pass = SlhWotsBatch::RunLeaf0Ub();
#else
    if (bid != 0U) {
        return;
    }
    pass = SlhHashBatch::RunActiveCaseUb();
#endif
#if defined(SLH_PROBE_BRIDGE_ONESHOT) || defined(SLH_PROBE_BRIDGE_ONESHOT_MB)
    if (bid == 0U) {
        tp[8] = pass;
    }
#else
    tp[8] = pass;
#endif
#endif
}

#ifndef __CCE_KT_TEST__
extern "C" void slh_hash_batch_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *tiling)
{
    slh_hash_batch<<<blockDim, l2ctrl, stream>>>(tiling);
}
#endif
