/**
 * @file sha2_hash_batch_entry.cpp
 * @brief SHA2 Bridge OneShot 核入口（1 AIV）。
 */
#include "sha2_bridge_oneshot_ub.hpp"
#include "sha2_tiling_data.h"

#include <cstdint>

extern "C" __global__ __aicore__ void sha2_hash_batch(GM_ADDR tiling)
{
    if (AscendC::GetBlockIdx() != 0U) {
        return;
    }
    const uint32_t pass = Sha2BridgeOneShot::RunActiveCaseOneShot();
    __gm__ uint32_t *tp = reinterpret_cast<__gm__ uint32_t *>(tiling);
    /* Sha2ToyTilingData.reserved2 @ word index 7 */
    tp[7] = pass;
}

#ifndef __CCE_KT_TEST__
extern "C" void sha2_hash_batch_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *tiling)
{
    sha2_hash_batch<<<blockDim, l2ctrl, stream>>>(tiling);
}
#endif
