/**
 * @file aiv_mldsa_keygen_ub.cpp
 * @brief UB 驻留版核入口。
 */
#include "dsa_ub_keygen.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen_ub(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (AscendC::GetBlockIdx() != 0) {
        return;
    }
    mldsa87_device::MlDsa87KeygenUb kernel;
    kernel.Run(seed, pk, sk);
}
