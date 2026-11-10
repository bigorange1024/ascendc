/**
 * T23 · cube-ntt 多实例 Encaps：blockDim=N → N 个 AIC 各跑 1 份完整 KEM.Encaps。
 * 与 probe-f203-cube-multi-inst-kem-keygen 同构；差异：Encaps I/O（ek|m→c|K）。
 * 禁在 SyncAll 前 return（否则空核早退 → 死锁）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "enc_fo_init_phase.hpp"
#include "enc_prep_phase.hpp"
#include "enc_compute_phase.hpp"

#ifndef C_E1024_H_DUAL_AIV_SAMPLE_NTT
#define C_E1024_H_DUAL_AIV_SAMPLE_NTT 1
#endif

namespace {
constexpr uint32_t kEkBytes = 1568U;
constexpr uint32_t kCipherBytes = 1568U;
constexpr uint32_t kSharedBytes = 32U;
constexpr uint32_t kMsgBytes = 32U;
constexpr uint32_t kRhoBytes = 32U;
constexpr uint32_t kRBytes = 32U;
constexpr uint32_t kAHatBytes = 16384U;
constexpr uint32_t kVecBytes = 4096U;   // y / e1 / t_pub
constexpr uint32_t kE2Bytes = 1024U;
constexpr uint32_t kScratchBytes = 18432U;
}  // namespace

/**
 * 多实例 MIX 融合入口（Encaps 全设备路径）。
 * @param nInst       实例数（与 Host blockDim 一致）
 * @param wsNttBytes  每实例 NTT/INTT workspace 字节（由 Host 按 tiling 解析）
 *
 * per-instance 步进：c/a_hat/y/e1/e2/ek/K/rho/r/t_pub/m/ws_ntt/ws_intt/scratch。
 * 共享：gammas、tiling 常量 k/n/q/nonce0。
 */
extern "C" __global__ __aicore__ void enc_fused_1(
    GM_ADDR c_out, GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR ek_kem,
    GM_ADDR K_out, GM_ADDR rho, GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR m,
    GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch, int32_t k, int32_t n, int32_t q,
    int32_t nonce0, TilingData tiling, uint32_t nInst, uint32_t wsNttBytes)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // MIX：AIC 的 GetBlockIdx()=AIC 号；AIV 的 GetBlockIdx()=全局 AIV 号（每 AIC 两个 → /2）
    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t rawIdx = static_cast<int32_t>(AscendC::GetBlockIdx());
    const int32_t aicIdx = AIC ? rawIdx : (rawIdx / 2);
    const bool active = (aicIdx >= 0 && static_cast<uint32_t>(aicIdx) < nInst);
    const uint32_t u = active ? static_cast<uint32_t>(aicIdx) : 0U;

    GM_ADDR cI = c_out + u * kCipherBytes;
    GM_ADDR aHatI = a_hat + u * kAHatBytes;
    GM_ADDR yI = y_out + u * kVecBytes;
    GM_ADDR e1I = e1_out + u * kVecBytes;
    GM_ADDR e2I = e2_out + u * kE2Bytes;
    GM_ADDR ekI = ek_kem + u * kEkBytes;
    GM_ADDR kI = K_out + u * kSharedBytes;
    GM_ADDR rhoI = rho + u * kRhoBytes;
    GM_ADDR rI = r + u * kRBytes;
    GM_ADDR tPubI = t_pub + u * kVecBytes;
    GM_ADDR mI = m + u * kMsgBytes;
    GM_ADDR wsNttI = ws_ntt + u * wsNttBytes;
    GM_ADDR wsInttI = ws_intt + u * wsNttBytes;
    GM_ADDR scratchI = scratch + u * kScratchBytes;

    const int32_t subBlockID = static_cast<int32_t>(AscendC::GetSubBlockIdx());

#if C_E1024_H_DUAL_AIV_SAMPLE_NTT == 1
    // k=4：AIV0 rows0..1 + CBD；AIV1 rows2..3
    if (active && !AIC && subBlockID == 0) {
        enc_fo_init::EncFoInitPhaseBody(ekI, mI, kI, rhoI, rI, tPubI);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();
    if (active && !AIC) {
        if (subBlockID == 0) {
            EncPrepSampleNttRows(aHatI, rhoI, k, n, q, 0U, 2U);
            EncPrepCbdOnly(yI, e1I, e2I, rI, k, n, q, nonce0);
            AscendC::PipeBarrier<PIPE_ALL>();
        } else if (subBlockID == 1) {
            EncPrepSampleNttRows(aHatI, rhoI, k, n, q, 2U, 4U);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }
    AscendC::SyncAll();
#else
    if (active && !AIC && subBlockID == 0) {
        enc_fo_init::EncFoInitPhaseBody(ekI, mI, kI, rhoI, rI, tPubI);
        AscendC::PipeBarrier<PIPE_ALL>();
        EncPrepPhaseBody(aHatI, yI, e1I, e2I, rhoI, rI, k, n, q, nonce0);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();
#endif

    if (active) {
        enc_compute_phase::EncComputePhaseBody(cI, yI, aHatI, tPubI, gammas, e1I, e2I, mI,
                                               wsNttI, wsInttI, scratchI, tiling);
    }
}
