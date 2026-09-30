/**
 * @file aiv_mldsa_keygen_gm.cpp
 * @brief GM workspace · Gather aiv-ntt KeyGen 核入口（主路径）。
 */
#include "dsa_gm_keygen.hpp"
#include "aiv_ntt_engine.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,
                                                          GM_ADDR workspace)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (AscendC::GetBlockIdx() != 0) {
        return;
    }
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(workspace);
    mldsa44_device::MlDsaAivNttEngine ntt;
    ntt.Init(reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivMap),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttScale),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttMap));
    mldsa44_device::KeygenNttOps ops{};
    ops.ntt = &ntt;
    ops.scratch = ws + mldsa44_device::kWsScratch;
    mldsa44_device::KeyGenInternal(seed, pk, sk, workspace, ops);
}
