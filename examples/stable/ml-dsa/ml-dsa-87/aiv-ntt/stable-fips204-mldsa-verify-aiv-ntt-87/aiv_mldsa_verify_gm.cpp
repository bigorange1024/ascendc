/**
 * @file aiv_mldsa_verify_gm.cpp
 * @brief ML-DSA-87 Verify_internal GM 核入口（AIV_ONLY · MULTI_INST）。
 *
 * 默认 VERIFY_NTT_AIV=1 · E2 UseHint fuse（VERIFY_EXP=baseline）。
 * 业务核 VerifyInternal 不因 N 改写。
 */
#include "dsa_gm_verify.hpp"
#include "params.hpp"

#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
#include "aiv_ntt_fwd.hpp"
#endif

extern "C" __global__ __aicore__ void aiv_mldsa_verify_gm(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg,
                                                          GM_ADDR ok, GM_ADDR workspace,
                                                          GM_ADDR mlen_buf, uint32_t nInst)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);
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
    mldsa87_verify_device::VerifyInternal(pkI, sigI, msgI, okI, wsI, mlen, ops);
}
