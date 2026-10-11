/**
 * @file sha2_hash_batch_entry.cpp
 * @brief SHA2 Bridge OneShot 核入口。
 *
 * MULTI_INST=N → blockDim=N；每 AIV 各跑完整 batch（编译期常量用例，无 GM 竞态）。
 * 仅 AIV0 写 tiling.reserved2（device_pass）。
 */
#include "sha2_bridge_oneshot_ub.hpp"
#include "sha2_tiling_data.h"

#include <cstdint>

extern "C" __global__ __aicore__ void sha2_hash_batch(GM_ADDR tiling)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (g_coreType == AscendC::AIC) {
        return;
    }
    const uint32_t bid = AscendC::GetBlockIdx();
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    const uint32_t nInst = tp[3]; /* blockDim 字段复用为 nInst */
    if (bid >= nInst && nInst > 0U) {
        return;
    }
    const uint32_t pass = Sha2BridgeOneShot::RunActiveCaseOneShot();
    if (bid == 0U) {
        /* Sha2ToyTilingData.reserved2 @ word index 7 */
        tp[7] = pass;
    }
}

#ifndef __CCE_KT_TEST__
extern "C" void sha2_hash_batch_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *tiling)
{
    sha2_hash_batch<<<blockDim, l2ctrl, stream>>>(tiling);
}
#endif
