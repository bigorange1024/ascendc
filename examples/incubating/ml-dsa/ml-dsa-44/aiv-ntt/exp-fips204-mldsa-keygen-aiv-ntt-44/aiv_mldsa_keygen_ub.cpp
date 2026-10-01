/**
 * @file aiv_mldsa_keygen_ub.cpp
 * @brief 历史 UB 入口名保留；NTT 主路径与 GM 同为 Gather aiv-ntt（需 workspace 表）。
 *
 * 说明：纯 UB 驻留 + Gather 表会逼近单核 UB 上限且需双 TPipe/合并 pipe；
 * route=aiv-ntt 下禁止再以标量 NTT 作为主实现。内存 A/B（真 UB 零 GM 计算）另开。
 */
#include "dsa_gm_keygen.hpp"
#include "aiv_ntt_engine.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen_ub(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,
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
