/**
 * @file aiv_mldsa_keygen_gm.cpp
 * @brief GM workspace spill 版核入口。
 */
#include "dsa_gm_keygen.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,
                                                          GM_ADDR workspace)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (AscendC::GetBlockIdx() != 0) {
        return;
    }
    mldsa87_device::KeyGenInternal(seed, pk, sk, workspace);
}
