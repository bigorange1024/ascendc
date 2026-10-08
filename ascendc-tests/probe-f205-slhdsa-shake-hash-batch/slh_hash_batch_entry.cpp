/**
 * @file slh_hash_batch_entry.cpp
 * @brief E1 Bridge 核入口：SLH 形参短消息 batch SHAKE256 UB 自检。
 */
#include "slh_hash_batch_ub.hpp"
#include "shake_general_tiling_data.h"

extern "C" __global__ __aicore__ void slh_hash_batch(GM_ADDR tiling)
{
    if (AscendC::GetBlockIdx() != 0U) {
        return;
    }
    const uint32_t pass = SlhHashBatch::RunActiveCaseUb();
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    tp[8] = pass;
}

#ifndef __CCE_KT_TEST__
extern "C" void slh_hash_batch_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *tiling)
{
    slh_hash_batch<<<blockDim, l2ctrl, stream>>>(tiling);
}
#endif
