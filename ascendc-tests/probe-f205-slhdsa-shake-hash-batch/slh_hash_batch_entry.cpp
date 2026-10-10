/**
 * @file slh_hash_batch_entry.cpp
 * @brief Bridge / WOTS / FORS / sign_dispatch / OneShot / Process 多核 核入口。
 */
#include "shake_general_tiling_data.h"

#if defined(SLH_PROBE_BRIDGE_ONESHOT)
#include "slh_bridge_oneshot_ub.hpp"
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

#if defined(SLH_PROBE_BRIDGE_PROCESS)
/* tiling 后紧跟 per-core pass[20]；host/核约定同一布局 */
constexpr uint32_t kBridgeProcessMaxCores = 20U;
#endif

extern "C" __global__ __aicore__ void slh_hash_batch(GM_ADDR tiling)
{
#if defined(SLH_PROBE_BRIDGE_PROCESS)
    const uint32_t localPass = SlhBridgeProcess::RunActiveCaseProcess();
    const uint32_t blockIdx = AscendC::GetBlockIdx();
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    __gm__ uint32_t *corePass = tp + (sizeof(ShakeGeneralTilingData) / sizeof(uint32_t));
    if (blockIdx < kBridgeProcessMaxCores) {
        corePass[blockIdx] = localPass;
    }
    AscendC::SyncAll();
    if (blockIdx == 0U) {
        const uint32_t bd = tp[4]; /* tiling.blockDim */
        uint32_t all = (bd > 0U) ? 1U : 0U;
        for (uint32_t i = 0; i < bd && i < kBridgeProcessMaxCores; ++i) {
            if (corePass[i] != 1U) {
                all = 0U;
            }
        }
        tp[8] = all;          /* reserved2 = 总 pass */
        tp[7] = corePass[0];  /* reserved1 = core0 localPass（诊断） */
        tp[6] = bd;           /* reserved0 = 参与核数（诊断） */
    }
#else
    if (AscendC::GetBlockIdx() != 0U) {
        return;
    }
    uint32_t pass = 0U;
#if defined(SLH_PROBE_BRIDGE_ONESHOT)
    pass = SlhBridgeOneShot::RunActiveCaseOneShot();
#elif defined(SLH_PROBE_FORS_ONESHOT)
    pass = SlhForsOneShot::RunForsLeavesOneShot();
#elif defined(SLH_PROBE_SIGN_DISPATCH)
    pass = SpitSignDispatch::RunDispatchUb();
#elif defined(SLH_PROBE_FORS) || defined(SLH_PROBE_FORS_SERIAL)
    pass = SlhForsBatch::RunForsLeavesUb();
#elif defined(SLH_PROBE_WOTS)
    pass = SlhWotsBatch::RunLeaf0Ub();
#else
    pass = SlhHashBatch::RunActiveCaseUb();
#endif
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    tp[8] = pass;
#endif
}

#ifndef __CCE_KT_TEST__
extern "C" void slh_hash_batch_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *tiling)
{
    slh_hash_batch<<<blockDim, l2ctrl, stream>>>(tiling);
}
#endif
