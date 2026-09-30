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

    // 调试：MULTI_INST_DEBUG_BID=1 时只写 bid 标记后返回（定位核索引）
    if (nInst > 1U) {
        // 无 env on device；用 workspace 首字非 0xC0FFEE 作哨兵则正常跑。
        // Host 在 DEBUG 时把 ws[0]=0xC0FFEE。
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
    mldsa87_device::KeyGenInternal(seedI, pkI, skI, wsI, ops);
}
