/**
 * @file aiv_mldsa_keygen.cpp
 * @brief ML-DSA-87 KeyGen_internal · 1-launch AIV_ONLY 设备核（标量 bring-up）。
 */
#include "dsa_scalar_keygen.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,
                                                       GM_ADDR workspace)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (AscendC::GetBlockIdx() != 0) {
        return;
    }
    mldsa87_device::KeyGenInternal(seed, pk, sk, workspace);
}
