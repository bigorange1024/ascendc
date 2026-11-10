/**
 * T23 · cube-ntt 多实例 Decaps：blockDim=N → N 个 AIC 各跑 1 份完整 KEM.Decaps。
 * ML-KEM-768（k=3）。与 KeyGen cube multi-inst 同构：
 *   MIX_AIC_1_2；aicIdx = AIC?raw:raw/2；active=aicIdx<nInst；
 *   禁在任一 SyncAll 前 return（Decaps 多段 SyncAll，全体核必须到达）。
 * SyncAll 笔记：DecPhaseBody / EncComputePhaseBody 内含 SyncAll → 全体进入；
 *   业务工作用 active 门控；阶段间 SyncAll 在 fused 入口无条件执行。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "dec_inc/dec_tiling.h"
#include "dec_phase.hpp"
#include "decaps_g_decode_phase.hpp"
#include "enc_prep_phase.hpp"
#include "enc_compute_phase.hpp"
#include "decaps_fo_tail_phase.hpp"

// C-D768-H01：G 后 SyncAll，双 AIV 分行 SampleNTT（同构 Encaps H02）
#ifndef C_D768_H_DUAL_AIV_SAMPLE_NTT
#define C_D768_H_DUAL_AIV_SAMPLE_NTT 1
#endif

namespace {
constexpr uint32_t kSharedBytes = 32U;
constexpr uint32_t kMsgBytes = 32U;
constexpr uint32_t kRBytes = 32U;
constexpr uint32_t kRhoBytes = 32U;
constexpr uint32_t kCipherBytes = 1088U;
constexpr uint32_t kDkKemBytes = 2400U;
constexpr uint32_t kAHatBytes = 9216U;
constexpr uint32_t kVecBytes = 3072U;
constexpr uint32_t kPolyBytes = 1024U;
constexpr uint32_t kDecWsBytes = static_cast<uint32_t>(d09::wssize);
constexpr uint32_t kScratchBytes = 4U * kVecBytes + 2U * kPolyBytes;
}  // namespace

extern "C" __global__ __aicore__ void dp07_decaps_fused_1(
    GM_ADDR K_out, GM_ADDR c_prime, GM_ADDR dk_kem, GM_ADDR c_in, GM_ADDR m_prime, GM_ADDR k_prime,
    GM_ADDR dec_ws, GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR rho,
    GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch,
    int32_t k, int32_t n, int32_t q, int32_t nonce0, TilingData tiling, uint32_t nInst,
    uint32_t wsNttBytes)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // MIX：AIC 的 GetBlockIdx()=AIC 号；AIV 的 GetBlockIdx()=全局 AIV 号（每 AIC 两个 → /2）
    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t rawIdx = static_cast<int32_t>(AscendC::GetBlockIdx());
    const int32_t aicIdx = AIC ? rawIdx : (rawIdx / 2);
    const bool active = (aicIdx >= 0 && static_cast<uint32_t>(aicIdx) < nInst);
    const uint32_t u = active ? static_cast<uint32_t>(aicIdx) : 0U;
    const int32_t subBlockID = static_cast<int32_t>(AscendC::GetSubBlockIdx());

    // 每实例步进；gammas/tiling 共享
    GM_ADDR kI = K_out + u * kSharedBytes;
    GM_ADDR cPrimeI = c_prime + u * kCipherBytes;
    GM_ADDR dkI = dk_kem + u * kDkKemBytes;
    GM_ADDR cI = c_in + u * kCipherBytes;
    GM_ADDR mPrimeI = m_prime + u * kMsgBytes;
    GM_ADDR kPrimeI = k_prime + u * kSharedBytes;
    GM_ADDR decWsI = dec_ws + u * kDecWsBytes;
    GM_ADDR aHatI = a_hat + u * kAHatBytes;
    GM_ADDR yI = y_out + u * kVecBytes;
    GM_ADDR e1I = e1_out + u * kVecBytes;
    GM_ADDR e2I = e2_out + u * kPolyBytes;
    GM_ADDR rhoI = rho + u * kRhoBytes;
    GM_ADDR rI = r + u * kRBytes;
    GM_ADDR tPubI = t_pub + u * kVecBytes;
    GM_ADDR wsNttI = ws_ntt + u * wsNttBytes;
    GM_ADDR wsInttI = ws_intt + u * wsNttBytes;
    GM_ADDR scratchI = scratch + u * kScratchBytes;

    // -------- PhaseD：Decrypt（全体进入；内部 SyncAll 无条件；工作 active 门控）--------
    dp07_dec::DecPhaseBody(mPrimeI, dkI, cI, decWsI, active);
    // Decrypt CrossCore 结束后全局屏障（全体核；含 inactive）
    AscendC::SyncAll();

    // -------- PhaseG：AIV0 G+Decode；再 Prep（H01 双 AIV SampleNTT）--------
#if C_D768_H_DUAL_AIV_SAMPLE_NTT == 1
    if (active && !AIC && subBlockID == 0) {
        decaps_g_decode::DecapsGDecodePhaseBody(dkI, mPrimeI, kPrimeI, rI, rhoI, tPubI);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();  // ρ/r 跨核可见
    if (active && !AIC) {
        if (subBlockID == 0) {
            EncPrepSampleNttRows(aHatI, rhoI, k, n, q, /*rowLo=*/0U, /*rowHi=*/1U);
            EncPrepCbdOnly(yI, e1I, e2I, rI, k, n, q, nonce0);
            AscendC::PipeBarrier<PIPE_ALL>();
        } else if (subBlockID == 1) {
            EncPrepSampleNttRows(aHatI, rhoI, k, n, q, /*rowLo=*/1U,
                                 /*rowHi=*/static_cast<uint32_t>(k));
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }
    AscendC::SyncAll();
#else
    if (active && !AIC && subBlockID == 0) {
        decaps_g_decode::DecapsGDecodePhaseBody(dkI, mPrimeI, kPrimeI, rI, rhoI, tPubI);
        AscendC::PipeBarrier<PIPE_ALL>();
        EncPrepPhaseBody(aHatI, yI, e1I, e2I, rhoI, rI, k, n, q, nonce0);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();
#endif

    // -------- PhaseE：Re-Encrypt（全体进入；内部 SyncAll 无条件）--------
    enc_compute_phase::EncComputePhaseBody(cPrimeI, yI, aHatI, tPubI, gammas, e1I, e2I, mPrimeI,
                                           wsNttI, wsInttI, scratchI, tiling, active);
    AscendC::SyncAll();

    // -------- PhaseFO：AIV0 选路写 K（仅 active）--------
    if (active && !AIC && subBlockID == 0) {
        decaps_fo_tail::DecapsFoTailPhaseBody(cI, cPrimeI, kPrimeI, dkI, kI);
    }
}
