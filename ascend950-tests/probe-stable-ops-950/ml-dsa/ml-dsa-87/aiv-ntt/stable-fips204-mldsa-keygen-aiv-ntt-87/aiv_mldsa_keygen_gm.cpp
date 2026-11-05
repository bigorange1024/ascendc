/**
 * @file aiv_mldsa_keygen_gm.cpp
 * @brief KeyGen GM 入口（MULTI_INST · RUN_ITERS）。
 * seed 布局 [inst][iter][32]；一次 launch 内每 AIV 串行 KeyGen R 次。
 */
#include "dsa_gm_keygen.hpp"
#include "aiv_ntt_engine.hpp"
#include "params.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,
                                                          GM_ADDR workspace, uint32_t nInst,
                                                          uint32_t nIters)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0 || static_cast<uint32_t>(bid) >= nInst || nIters == 0u) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);
    GM_ADDR pkI = pk + u * mldsa87_device::kPublicKeyBytes;
    GM_ADDR skI = sk + u * mldsa87_device::kSecretKeyBytes;
    GM_ADDR wsI = workspace + u * mldsa87_device::kWorkspaceBytes;

    if (nInst > 1U) {
        __gm__ uint32_t *wsTag = reinterpret_cast<__gm__ uint32_t *>(wsI);
        if (wsTag[0] == 0xC0FFEEu) {
            __gm__ uint8_t *p = reinterpret_cast<__gm__ uint8_t *>(pkI);
            p[0] = static_cast<uint8_t>(bid & 0xff);
            p[1] = static_cast<uint8_t>((bid >> 8) & 0xff);
            p[2] = static_cast<uint8_t>(nInst & 0xff);
            p[3] = 0x5A;
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
    }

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
    for (uint32_t r = 0; r < nIters; ++r) {
        GM_ADDR seedI = seed + (static_cast<uint64_t>(u) * nIters + r) * mldsa87_device::kSeedBytes;
        mldsa87_device::KeyGenInternal(seedI, pkI, skI, wsI, ops);
    }
}
