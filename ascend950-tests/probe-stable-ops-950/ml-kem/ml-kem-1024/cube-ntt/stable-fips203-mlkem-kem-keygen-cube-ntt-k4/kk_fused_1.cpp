/**
 * T23 · cube-ntt 多实例：blockDim=N → N 个 AIC 各跑 1 份完整 KEM.KeyGen。
 * 与 Ops12 KK07 同构；差异：GetBlockIdx 步进 per-instance I/O；满卡 N≤28（Ascend950PR AIC）。
 * 禁在 SyncAll 前 return（否则空核早退 → 死锁）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "kg_prep_phase.hpp"
#include "kg_compute_phase.hpp"
#include "kem_tail_device.hpp"

#ifndef C_K1024_H_DUAL_AIV_SAMPLE_NTT
#define C_K1024_H_DUAL_AIV_SAMPLE_NTT 1
#endif

namespace {
constexpr uint32_t kDzBytes = 64U;
constexpr uint32_t kEkBytes = 1568U;
constexpr uint32_t kDkPkeBytes = 1536U;
constexpr uint32_t kDkKemBytes = 3168U;
constexpr uint32_t kHashBytes = 32U;
constexpr uint32_t kRhoBytes = 32U;
constexpr uint32_t kAHatBytes = 4U * 4U * 256U * 4U;
constexpr uint32_t kVecBytes = 4U * 256U * 4U;
constexpr uint32_t kPrfBytes = 8U * 128U;
constexpr uint32_t kSrcBytes = 8U * 256U * 4U;
constexpr uint32_t kXBytes = 8U * 64U;
constexpr uint32_t kLenBytes = 8U * 4U;
}  // namespace

extern "C" __global__ __aicore__ void kk_fused_1(
    GM_ADDR ek_out, GM_ADDR dk_out, GM_ADDR h_out, GM_ADDR z_out, GM_ADDR dk_kem_out, GM_ADDR a_hat,
    GM_ADDR s_in, GM_ADDR e_in, GM_ADDR rho, GM_ADDR s_ntt, GM_ADDR e_ntt, GM_ADDR t_hat,
    GM_ADDR gammas, GM_ADDR ws_ntt, GM_ADDR dz, GM_ADDR prf_ws, GM_ADDR src_ws, GM_ADDR x_ws,
    GM_ADDR len_ws, GM_ADDR shake_tiling, TilingData tiling, uint32_t nInst, uint32_t wsNttBytes)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // MIX：AIC 的 GetBlockIdx()=AIC 号；AIV 的 GetBlockIdx()=全局 AIV 号（每 AIC 两个 → /2）
    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t rawIdx = static_cast<int32_t>(AscendC::GetBlockIdx());
    const int32_t aicIdx = AIC ? rawIdx : (rawIdx / 2);
    const bool active = (aicIdx >= 0 && static_cast<uint32_t>(aicIdx) < nInst);
    const uint32_t u = active ? static_cast<uint32_t>(aicIdx) : 0U;

    GM_ADDR ekI = ek_out + u * kEkBytes;
    GM_ADDR dkI = dk_out + u * kDkPkeBytes;
    GM_ADDR hI = h_out + u * kHashBytes;
    GM_ADDR zI = z_out + u * kHashBytes;
    GM_ADDR dkKemI = dk_kem_out + u * kDkKemBytes;
    GM_ADDR aHatI = a_hat + u * kAHatBytes;
    GM_ADDR sI = s_in + u * kVecBytes;
    GM_ADDR eI = e_in + u * kVecBytes;
    GM_ADDR rhoI = rho + u * kRhoBytes;
    GM_ADDR sNttI = s_ntt + u * kVecBytes;
    GM_ADDR eNttI = e_ntt + u * kVecBytes;
    GM_ADDR tHatI = t_hat + u * kVecBytes;
    GM_ADDR wsI = ws_ntt + u * wsNttBytes;
    GM_ADDR dzI = dz + u * kDzBytes;
    GM_ADDR prfI = prf_ws + u * kPrfBytes;
    GM_ADDR srcI = src_ws + u * kSrcBytes;
    GM_ADDR xI = x_ws + u * kXBytes;
    GM_ADDR lenI = len_ws + u * kLenBytes;

    const int32_t subBlockID = static_cast<int32_t>(AscendC::GetSubBlockIdx());

#if C_K1024_H_DUAL_AIV_SAMPLE_NTT == 1
    // 16 poly：AIV0 [0,8)+CBD；AIV1 [8,16)
    uint8_t rhoStack[kg_prep_phase::kRhoBytes];
    uint8_t sigmaStack[kg_prep_phase::kRhoBytes];
    if (active && !AIC && subBlockID == 0) {
        kg_prep_phase::KgHashGWriteRho(dzI, rhoI, rhoStack, sigmaStack);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();
    if (active && !AIC) {
        if (subBlockID == 0) {
            kg_prep_phase::BuildAHatFromRhoPolyRange(
                rhoStack, reinterpret_cast<__gm__ int32_t *>(aHatI), 0U, 8U);
            kg_prep_phase::KgCbdScatterFromSigma(sigmaStack, sI, eI, prfI, srcI, shake_tiling);
            AscendC::PipeBarrier<PIPE_ALL>();
        } else if (subBlockID == 1) {
            uint8_t rhoAiv1[kg_prep_phase::kRhoBytes];
            kg_prep_phase::KgLoadRhoFromGm(rhoI, rhoAiv1);
            kg_prep_phase::BuildAHatFromRhoPolyRange(
                rhoAiv1, reinterpret_cast<__gm__ int32_t *>(aHatI), 8U, 16U);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }
    AscendC::SyncAll();
#else
    if (active && !AIC && subBlockID == 0) {
        kg_prep_phase::KgPrepPhaseBody(dzI, aHatI, sI, eI, rhoI, prfI, srcI, xI, lenI,
                                       shake_tiling);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();
#endif

    if (active) {
        kg_compute_phase::KgComputePhaseBody(ekI, dkI, aHatI, sI, eI, rhoI, sNttI, eNttI, tHatI,
                                             gammas, wsI, tiling);
    }
    AscendC::SyncAll();
    if (active && !AIC && subBlockID == 0) {
        AscendC::PipeBarrier<PIPE_ALL>();
        kem_tail_device::KemTailRun(ekI, dkI, dzI, hI, zI, dkKemI);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
}
