/**
 * @file aiv_mldsa_sign_gm.cpp
 * @brief ML-DSA-44 Sign GM 入口：基线 / Â-poly 分片（F205 V2 Host multi-launch）。
 *
 * phase：见 params.hpp。禁设备 SyncAll；分片汇合靠 Host 段间 sync。
 * DSA_SIGN_A_SHARD=1：Prep → Â-SHARD(N) → Body。
 */
#include "dsa_gm_sign.hpp"
#include "params.hpp"

#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
#include "aiv_ntt_fwd.hpp"
#endif

extern "C" __global__ __aicore__ void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd,
                                                        GM_ADDR sig, GM_ADDR workspace,
                                                        GM_ADDR mlen_buf, uint32_t nInst,
                                                        uint32_t nIters, uint32_t phase)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);

    const bool shardPhase = phase == mldsa44_sign_device::kPhasePrep ||
                            phase == mldsa44_sign_device::kPhaseAPolyShard ||
                            phase == mldsa44_sign_device::kPhaseSignBody;

    if (shardPhase) {
        if (u >= nInst) {
            return;
        }
        // 单槽分片：sk/msg/sig/ws 不按 bid 步进
        GM_ADDR skI = sk;
        GM_ADDR msgI = msg;
        GM_ADDR sigI = sig;
        GM_ADDR wsI = workspace;
        GM_ADDR mlenI = mlen_buf;
        __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlenI);
        const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                              (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                              (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                              (static_cast<uint32_t>(mlenBytes[3]) << 24);

        mldsa44_sign_device::SignNttOps ops{};
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
        __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
        mldsa44_sign_device::MlDsaAivNttFwd fwd;
        fwd.Init(reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivRoots),
                 reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivMap),
                 reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivInttRoots),
                 reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivInttScale),
                 reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivInttMap));
        ops.fwd = &fwd;
        ops.scratch = ws + mldsa44_sign_device::kWsScratch;
#endif
        if (phase == mldsa44_sign_device::kPhasePrep) {
            if (u != 0U) {
                return;
            }
            mldsa44_sign_device::SignPrep(skI, wsI, ops);
            return;
        }
        if (phase == mldsa44_sign_device::kPhaseAPolyShard) {
            mldsa44_sign_device::SignAPolyShard(wsI, nInst, ops);
            return;
        }
        // Body：仅 core0；rnd 取第 0 轮（shard 强制 RUN_ITERS=1）
        if (u != 0U) {
            return;
        }
        GM_ADDR rndI = rnd;
        mldsa44_sign_device::SignBodyFromAMat(skI, msgI, rndI, sigI, wsI, mlen, ops);
        (void)nIters;
        return;
    }

    if (u >= nInst || nIters == 0u) {
        return;
    }
    GM_ADDR skI = sk + u * mldsa44_sign_device::kSecretKeyBytes;
    GM_ADDR msgI = msg + u * mldsa44_sign_device::kMaxMsgBytes;
    GM_ADDR sigI = sig + u * mldsa44_sign_device::kSigBytesAligned;
    GM_ADDR wsI = workspace + u * mldsa44_sign_device::kWorkspaceBytes;
    GM_ADDR mlenI = mlen_buf + u * 4u;

    __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlenI);
    const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                          (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                          (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                          (static_cast<uint32_t>(mlenBytes[3]) << 24);

    mldsa44_sign_device::SignNttOps ops{};
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
    mldsa44_sign_device::MlDsaAivNttFwd fwd;
    fwd.Init(reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivMap),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivInttRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivInttScale),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_sign_device::kWsAivInttMap));
    ops.fwd = &fwd;
    ops.scratch = ws + mldsa44_sign_device::kWsScratch;
#endif
    for (uint32_t r = 0; r < nIters; ++r) {
        GM_ADDR rndI = rnd + (static_cast<uint64_t>(u) * nIters + r) * mldsa44_sign_device::kRndBytes;
        mldsa44_sign_device::SignInternal(skI, msgI, rndI, sigI, wsI, mlen, ops);
    }
}
