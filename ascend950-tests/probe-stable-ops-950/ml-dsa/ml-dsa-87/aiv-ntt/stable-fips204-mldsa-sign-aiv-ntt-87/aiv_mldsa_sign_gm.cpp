/**
 * @file aiv_mldsa_sign_gm.cpp
 * @brief ML-DSA-87 Sign_internal GM 核入口（AIV_ONLY · MULTI_INST · RUN_ITERS）。
 *
 * Host：blockDim=N=nInst；一次 launch。
 * AIV[bid]：对第 bid 份实例串行 SignInternal 共 nIters 次（吞吐口径）。
 * rnd 布局：[inst][iter][32] = nInst * nIters * 32；每轮换 rnd 以平均 κ。
 * 业务核 SignInternal 不因 N/R 改写。
 */
#include "dsa_gm_sign.hpp"
#include "params.hpp"

#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
#include "aiv_ntt_fwd.hpp"
#endif

extern "C" __global__ __aicore__ void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd,
                                                        GM_ADDR sig, GM_ADDR workspace,
                                                        GM_ADDR mlen_buf, uint32_t nInst,
                                                        uint32_t nIters)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
        return;
    }
    if (nIters == 0u) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);
    GM_ADDR skI = sk + u * mldsa87_sign_device::kSecretKeyBytes;
    GM_ADDR msgI = msg + u * mldsa87_sign_device::kMaxMsgBytes;
    GM_ADDR sigI = sig + u * mldsa87_sign_device::kSigBytesAligned;
    GM_ADDR wsI = workspace + u * mldsa87_sign_device::kWorkspaceBytes;
    GM_ADDR mlenI = mlen_buf + u * 4u;

    __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlenI);
    const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                          (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                          (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                          (static_cast<uint32_t>(mlenBytes[3]) << 24);

    mldsa87_sign_device::SignNttOps ops{};
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
    mldsa87_sign_device::MlDsaAivNttFwd fwd;
    fwd.Init(reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivMap),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivInttRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivInttScale),
             reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivInttMap));
    ops.fwd = &fwd;
    ops.scratch = ws + mldsa87_sign_device::kWsScratch;
#endif
    // 一次 launch 内串行 R 次；末轮 sig 留在 sigI
    for (uint32_t r = 0; r < nIters; ++r) {
        GM_ADDR rndI = rnd + (static_cast<uint64_t>(u) * nIters + r) * mldsa87_sign_device::kRndBytes;
        mldsa87_sign_device::SignInternal(skI, msgI, rndI, sigI, wsI, mlen, ops);
    }
}
