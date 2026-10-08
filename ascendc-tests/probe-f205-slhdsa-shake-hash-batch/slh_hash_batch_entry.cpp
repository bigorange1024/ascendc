/**
 * @file slh_hash_batch_entry.cpp
 * @brief E1 Bridge / E2–E3 WOTS leaf0 核入口（编译期 SLH_PROBE_WOTS 切换）。
 */
#include "shake_general_tiling_data.h"

#if defined(SLH_PROBE_WOTS)
#include "slh_wots_batch_ub.hpp"
#else
#include "slh_hash_batch_ub.hpp"
#endif

extern "C" __global__ __aicore__ void slh_hash_batch(GM_ADDR tiling)
{
    if (AscendC::GetBlockIdx() != 0U) {
        return;
    }
#if defined(SLH_PROBE_WOTS)
    const uint32_t pass = SlhWotsBatch::RunLeaf0Ub();
#else
    const uint32_t pass = SlhHashBatch::RunActiveCaseUb();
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
