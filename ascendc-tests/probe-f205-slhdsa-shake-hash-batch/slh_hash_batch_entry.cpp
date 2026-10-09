/**
 * @file slh_hash_batch_entry.cpp
 * @brief Bridge / WOTS / FORS / sign_dispatch / OneShot 公平基线 核入口。
 */
#include "shake_general_tiling_data.h"

#if defined(SLH_PROBE_BRIDGE_ONESHOT)
#include "slh_bridge_oneshot_ub.hpp"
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

extern "C" __global__ __aicore__ void slh_hash_batch(GM_ADDR tiling)
{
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
}

#ifndef __CCE_KT_TEST__
extern "C" void slh_hash_batch_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *tiling)
{
    slh_hash_batch<<<blockDim, l2ctrl, stream>>>(tiling);
}
#endif
