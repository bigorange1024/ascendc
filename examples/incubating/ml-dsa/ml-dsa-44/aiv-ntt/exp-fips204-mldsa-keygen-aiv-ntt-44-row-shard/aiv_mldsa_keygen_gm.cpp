/**
 * @file aiv_mldsa_keygen_gm.cpp
 * @brief KeyGen GM 入口：基线整算子 / 行分片 PREP·SHARD·REDUCE。
 *
 * phase：0=Full（每核一份完整 KeyGen，MULTI_INST=实例数）
 *        1=PREP · 2=SHARD · 3=REDUCE（单槽；MULTI_INST=分片核数）
 * 禁设备 SyncAll；分片汇合靠 Host 段间 sync（对齐 F205 V2）。
 */
#include "dsa_gm_keygen.hpp"
#include "aiv_ntt_engine.hpp"
#include "params.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,
                                                          GM_ADDR workspace, uint32_t nInst,
                                                          uint32_t nIters, uint32_t phase)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);

    // 行分片：单槽 workspace/pk/sk；nInst = 分片核数
    if (phase == mldsa44_device::kPhasePrep || phase == mldsa44_device::kPhaseShard ||
        phase == mldsa44_device::kPhaseReduce) {
        if (u >= nInst) {
            return;
        }
        GM_ADDR pkI = pk;
        GM_ADDR skI = sk;
        GM_ADDR wsI = workspace;
        __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
        mldsa44_device::MlDsaAivNttEngine ntt;
        ntt.Init(reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivRoots),
                 reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivMap),
                 reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttRoots),
                 reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttScale),
                 reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttMap));
        mldsa44_device::KeygenNttOps ops{};
        ops.ntt = &ntt;
        ops.scratch = ws + mldsa44_device::kWsScratch;

        if (phase == mldsa44_device::kPhasePrep) {
            if (u != 0U) {
                return;
            }
            mldsa44_device::KeyGenPrep(seed, wsI, ops);
            return;
        }
        if (phase == mldsa44_device::kPhaseShard) {
            mldsa44_device::KeyGenRowShard(wsI, ops, nInst);
            return;
        }
        // REDUCE
        mldsa44_device::KeyGenReduce(pkI, skI, wsI, ops);
        return;
    }

    // —— 基线：每 AIV 一份完整实例 × RUN_ITERS ——
    if (u >= nInst || nIters == 0u) {
        return;
    }
    GM_ADDR pkI = pk + u * mldsa44_device::kPublicKeyBytes;
    GM_ADDR skI = sk + u * mldsa44_device::kSecretKeyBytes;
    GM_ADDR wsI = workspace + u * mldsa44_device::kWorkspaceBytes;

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
    mldsa44_device::MlDsaAivNttEngine ntt;
    ntt.Init(reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivMap),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttScale),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_device::kWsAivInttMap));
    mldsa44_device::KeygenNttOps ops{};
    ops.ntt = &ntt;
    ops.scratch = ws + mldsa44_device::kWsScratch;
    for (uint32_t r = 0; r < nIters; ++r) {
        GM_ADDR seedI = seed + (static_cast<uint64_t>(u) * nIters + r) * mldsa44_device::kSeedBytes;
        mldsa44_device::KeyGenInternal(seedI, pkI, skI, wsI, ops);
    }
}
