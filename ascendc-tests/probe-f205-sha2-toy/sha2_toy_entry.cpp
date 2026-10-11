/**
 * @file sha2_toy_entry.cpp
 * @brief SHA2 toy 核入口：跑内嵌用例并回写 tiling.reserved2。
 */
#include "sha2_tiling_data.h"
#include "sha2_toy_ub.hpp"

extern "C" __global__ __aicore__ void sha2_toy(GM_ADDR tiling)
{
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    /* layout: batch,maxMsgLen,outLen,blockDim,modeTag,r0,r1,reserved2 */
    const uint32_t blockDim = tp[3];
#if defined(SHA2_MODE_AIV)
    const uint32_t pass = Sha2Toy::RunActiveCase(blockDim);
    /* Host 预置 reserved2=1；任一核失败写 0 */
    if (pass == 0U) {
        tp[7] = 0U;
    }
#else
    if (AscendC::GetBlockIdx() != 0U) {
        return;
    }
    const uint32_t pass = Sha2Toy::RunActiveCase(blockDim > 0U ? blockDim : 1U);
    tp[7] = pass;
#endif
}

#ifndef __CCE_KT_TEST__
extern "C" void sha2_toy_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *tiling)
{
    sha2_toy<<<blockDim, l2ctrl, stream>>>(tiling);
}
#endif
