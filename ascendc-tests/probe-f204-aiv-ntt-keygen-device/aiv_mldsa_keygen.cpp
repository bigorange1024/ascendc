/**
 * @file aiv_mldsa_keygen.cpp
 * @brief ML-DSA-87 KeyGen · 1-launch AIV_ONLY · UB 驻留（无中间 GM）。
 */
#include "dsa_ub_keygen.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (AscendC::GetBlockIdx() != 0) {
        return;
    }
    mldsa87_device::MlDsa87KeygenUb kernel;
    kernel.Run(seed, pk, sk);
}
