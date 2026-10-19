/**
 * @file slh_hash_batch_entry.cpp
 * @brief Bridge / WOTS / FORS / sign_dispatch / OneShot / Process / OneShot-shard 核入口。
 */
#include "shake_general_tiling_data.h"

#if defined(SLH_PROBE_BRIDGE_ONESHOT)
#include "slh_bridge_oneshot_ub.hpp"
#elif defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD)
#include "slh_bridge_oneshot_shard_ub.hpp"
#elif defined(SLH_PROBE_BRIDGE_PROCESS)
#include "slh_bridge_process_ub.hpp"
#elif defined(SLH_PROBE_FORS_ONESHOT)
#include "slh_fors_oneshot_ub.hpp"
#elif defined(SLH_PROBE_SIGN_DISPATCH)
#include "slh_sign_dispatch_ub.hpp"
#elif defined(SLH_PROBE_FORS) || defined(SLH_PROBE_FORS_SERIAL)
#include "slh_fors_batch_ub.hpp"
#elif defined(SLH_PROBE_WOTS)
#include "slh_wots_batch_ub.hpp"
#else
#include "slh_hash_batch_ub.hpp"
#endif

#if defined(SLH_PROBE_BRIDGE_PROCESS) || defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD)
/* tiling 后紧跟 per-core pass[20]；host/核约定同一布局 */
constexpr uint32_t kBridgeMultiCoreMaxCores = 20U;
#endif

extern "C" __global__ __aicore__ void slh_hash_batch(GM_ADDR tiling)
{
#if defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD)
    /* P2a：各 block 写 corePass[bid]；仅 subBlock0 干活（每 AIC 双 AIV 时避免互踩） */
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (g_coreType == AscendC::AIC) {
        return;
    }
    if (AscendC::GetSubBlockIdx() != 0) {
        return;
    }
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    const uint32_t bd = tp[4]; /* tiling.blockDim */
    const uint32_t blockIdx = AscendC::GetBlockIdx();
    if (bd == 0U || blockIdx >= bd) {
        return;
    }
    const uint32_t localPass = SlhBridgeOneShotShard::RunActiveCaseOneShotShard(bd);
    __gm__ uint32_t *corePass = tp + (sizeof(ShakeGeneralTilingData) / sizeof(uint32_t));
    if (blockIdx < kBridgeMultiCoreMaxCores) {
        corePass[blockIdx] = localPass;
    }
    if (blockIdx == 0U) {
        tp[6] = bd;
        tp[7] = localPass;
        tp[8] = localPass;
    }
#elif defined(SLH_PROBE_BRIDGE_PROCESS)
    const uint32_t localPass = (SlhBridgeProcess::RunActiveCaseProcess());
    const uint32_t blockIdx = AscendC::GetBlockIdx();
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    __gm__ uint32_t *corePass = tp + (sizeof(ShakeGeneralTilingData) / sizeof(uint32_t));
    if (blockIdx < kBridgeMultiCoreMaxCores) {
        corePass[blockIdx] = localPass;
    }
    AscendC::SyncAll();
    if (blockIdx == 0U) {
        const uint32_t bd = tp[4]; /* tiling.blockDim */
        uint32_t all = (bd > 0U) ? 1U : 0U;
        for (uint32_t i = 0; i < bd && i < kBridgeMultiCoreMaxCores; ++i) {
            if (corePass[i] != 1U) {
                all = 0U;
            }
        }
        tp[8] = all;
        tp[7] = corePass[0];
        tp[6] = bd;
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
#if defined(SLH_PROBE_BRIDGE_ONESHOT)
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
