/**
 * @file aiv_mldsa_verify_gm.cpp
 * @brief ML-DSA-44 Verify_internal GM 路径核入口（AIV_ONLY · blockIdx==0）。
 *
 * 默认 `VERIFY_NTT_AIV=1`：同 launch Init Gather fwd+INTT（融 f）后跑 Verify_internal；
 * E2：Gather-INTT 后标量 Caddq+UseHint（γ₂=/88；禁硬套 65/87 Wire V2 /32 融合）。
 * `VERIFY_NTT=scalar` 时走标量 NTT/INTT + 栈 UseHint（A/B）。
 * mlen 经 GM 4 字节小端缓冲区传入（与 host main 写入的 mlen.bin 一致）。
 */
#include "dsa_gm_verify.hpp"

#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
#include "aiv_ntt_fwd.hpp"
#endif

extern "C" __global__ __aicore__ void aiv_mldsa_verify_gm(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg,
                                                          GM_ADDR ok, GM_ADDR workspace,
                                                          GM_ADDR mlen_buf)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (AscendC::GetBlockIdx() != 0) {
        return;
    }
    // mlen：host 写入的 uint32 little-endian（4B GM）
    __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlen_buf);
    const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                          (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                          (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                          (static_cast<uint32_t>(mlenBytes[3]) << 24);

    mldsa44_verify_device::VerifyNttOps ops{};
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(workspace);
    mldsa44_verify_device::MlDsaAivNttFwd fwd;
    fwd.Init(reinterpret_cast<GM_ADDR>(ws + mldsa44_verify_device::kWsAivRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_verify_device::kWsAivMap),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_verify_device::kWsAivInttRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_verify_device::kWsAivInttScale),
             reinterpret_cast<GM_ADDR>(ws + mldsa44_verify_device::kWsAivInttMap));
    ops.fwd = &fwd;
    ops.scratch = ws + mldsa44_verify_device::kWsScratch;
#endif
    mldsa44_verify_device::VerifyInternal(pk, sig, msg, ok, workspace, mlen, ops);
}
