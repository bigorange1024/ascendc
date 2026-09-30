/**
 * @file aiv_mldsa_keygen_gm.cpp
 * @brief GM workspace · Gather aiv-ntt KeyGen 核入口（主路径）。
 *
 * MULTI_INST：Host blockDim=N / nInst=N；AIV[bid] 跑第 bid 份完整 KeyGen。
 * 业务核 KeyGenInternal 不因 N 改写——仅本入口按 bid 步进 I/O。
 */
#include "dsa_gm_keygen.hpp"
#include "aiv_ntt_engine.hpp"
#include "params.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk,
                                                          GM_ADDR sk, GM_ADDR workspace,
                                                          uint32_t nInst)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);
    // per-instance 步进（v1：workspace 含各自 NTT LUT）
    GM_ADDR seedI = seed + u * mldsa87_device::kSeedBytes;
    GM_ADDR pkI = pk + u * mldsa87_device::kPublicKeyBytes;
    GM_ADDR skI = sk + u * mldsa87_device::kSecretKeyBytes;
    GM_ADDR wsI = workspace + u * mldsa87_device::kWorkspaceBytes;

    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
    mldsa87_device::MlDsaAivNttEngine ntt;
    ntt.Init(reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivMap),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivInttRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivInttScale),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivInttMap));
    mldsa87_device::KeygenNttOps ops{};
    ops.ntt = &ntt;
    ops.scratch = ws + mldsa87_device::kWsScratch;
    mldsa87_device::KeyGenInternal(seedI, pkI, skI, wsI, ops);
}
