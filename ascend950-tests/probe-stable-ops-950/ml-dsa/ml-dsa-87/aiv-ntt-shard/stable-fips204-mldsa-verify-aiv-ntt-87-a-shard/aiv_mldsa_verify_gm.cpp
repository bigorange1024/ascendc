/**
 * @file aiv_mldsa_verify_gm.cpp
 * @brief ML-DSA-87 Verify GM 入口：基线 / Â-poly 分片（F205 V2 Host multi-launch）。
 *
 * phase：见 params.hpp。禁设备 SyncAll；分片汇合靠 Host 段间 sync。
 * DSA_VERIFY_A_SHARD=1：Prep → Â-SHARD(N) → Body。
 */
#include "dsa_gm_verify.hpp"
#include "params.hpp"
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
#include "aiv_ntt_fwd.hpp"
#endif

extern "C" __global__ __aicore__ void aiv_mldsa_verify_gm(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg,
                                                          GM_ADDR ok, GM_ADDR workspace,
                                                          GM_ADDR mlen_buf, uint32_t nInst,
                                                          uint32_t nIters, uint32_t phase)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);

    const bool shardPhase = phase == mldsa87_verify_device::kPhasePrep ||
                            phase == mldsa87_verify_device::kPhaseAPolyShard ||
                            phase == mldsa87_verify_device::kPhaseVerifyBody;

    if (shardPhase) {
        if (u >= nInst) {
            return;
        }
        // 单槽分片：pk/sig/msg/ok/ws 不按 bid 步进
        GM_ADDR pkI = pk;
        GM_ADDR sigI = sig;
        GM_ADDR msgI = msg;
        GM_ADDR okI = ok;
        GM_ADDR wsI = workspace;
        GM_ADDR mlenI = mlen_buf;
        __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlenI);
        const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                              (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                              (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                              (static_cast<uint32_t>(mlenBytes[3]) << 24);

        mldsa87_verify_device::VerifyNttOps ops{};
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
        __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
        mldsa87_verify_device::MlDsaAivNttFwd fwd;
        fwd.Init(reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivRoots),
                 reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivMap),
                 reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttRoots),
                 reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttScale),
                 reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttMap));
        ops.fwd = &fwd;
        ops.scratch = ws + mldsa87_verify_device::kWsScratch;
#endif
        if (phase == mldsa87_verify_device::kPhasePrep) {
            if (u != 0U) {
                return;
            }
            mldsa87_verify_device::VerifyPrep(pkI, wsI, ops);
            return;
        }
        if (phase == mldsa87_verify_device::kPhaseAPolyShard) {
            mldsa87_verify_device::VerifyAPolyShard(wsI, nInst, ops);
            return;
        }
        // Body：仅 core0；shard 强制 RUN_ITERS=1
        if (u != 0U) {
            return;
        }
        mldsa87_verify_device::VerifyBodyFromAhat(pkI, sigI, msgI, okI, wsI, mlen, ops);
        (void)nIters;
        return;
    }

    if (u >= nInst || nIters == 0u) {
        return;
    }
    GM_ADDR pkI = pk + u * mldsa87_verify_device::kPublicKeyBytes;
    GM_ADDR sigI = sig + u * mldsa87_verify_device::kSigBytes;
    GM_ADDR msgI = msg + u * mldsa87_verify_device::kMaxMsgBytes;
    GM_ADDR okI = ok + u * mldsa87_verify_device::kOkStrideBytes;
    GM_ADDR wsI = workspace + u * mldsa87_verify_device::kWorkspaceBytes;
    GM_ADDR mlenI = mlen_buf + u * 4u;
    __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlenI);
    const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                          (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                          (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                          (static_cast<uint32_t>(mlenBytes[3]) << 24);
    mldsa87_verify_device::VerifyNttOps ops{};
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
    mldsa87_verify_device::MlDsaAivNttFwd fwd;
    fwd.Init(reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivMap),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttScale),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttMap));
    ops.fwd = &fwd;
    ops.scratch = ws + mldsa87_verify_device::kWsScratch;
#endif
    for (uint32_t r = 0; r < nIters; ++r) {
        mldsa87_verify_device::VerifyInternal(pkI, sigI, msgI, okI, wsI, mlen, ops);
    }
}
