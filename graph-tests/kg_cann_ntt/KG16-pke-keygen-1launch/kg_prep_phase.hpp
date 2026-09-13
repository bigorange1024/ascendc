/**
 * KG16 · Phase0 prep 体（Alg.13 行 1–15）
 *
 * 供 kg_fused_1 MIX 前缀：仅 AIV0 执行；AIC/AIV1 空转；外层 SyncAll。
 * 设备：G(d)→(ρ,σ)（积木内）→ SampleNTT Â、CBD ŝ/ê；写出 ρ 供 ByteEncode。
 * 禁 GATE 4/8；禁把 Â/ŝ/ê/ρ 经 Host mid-sync。
 *
 * 积木接线（只 -I，不抄探针核进本目录）：
 *   Â：pass-fix-f203-alg13-lines3-7-a-hat-k4 → BuildAHat16ShardFromSeedD
 *   ŝ/ê：pass-fix-f203-alg13-lines8-15-se-k4 → BuildSrcFromSeedD
 *   ρ：pass-fix-f203-alg7-sample-ntt-k4 → BuildRhoFromSeedD
 */
#ifndef KG_PREP_PHASE_HPP
#define KG_PREP_PHASE_HPP

#ifndef F203_AHAT16_BLOCK_DIM
#define F203_AHAT16_BLOCK_DIM 1
#endif
#ifndef F203_AHAT16_BATCH_SHAKE
#define F203_AHAT16_BATCH_SHAKE 0
#endif
#ifndef F203_ALG7_REJ_IMPL
#define F203_ALG7_REJ_IMPL 1
#endif
#ifndef F203_ALG7_D12_GATHER
#define F203_ALG7_D12_GATHER 0
#endif
#ifndef F203_ALG7_XOF_504
#define F203_ALG7_XOF_504 0
#endif
#ifndef F203_CBD_BLOCK_DIM
#define F203_CBD_BLOCK_DIM 1
#endif

#include "f203_a_hat16_ub.hpp"
#include "f203_alg7_g.hpp"
#include "f203_se_vector.hpp"
#include "kernel_operator.h"

#include <cstdint>

namespace kg_prep_phase {

constexpr uint32_t kK = 4U;
constexpr uint32_t kPolyN = 256U;
constexpr uint32_t kSrcRows = 2U * kK;
constexpr uint32_t kRhoBytes = 32U;

/**
 * Phase0：seed_d → Â / ŝ / ê / ρ（设备 GM）。
 * @param seedDGm  uint32 SEED_D（小端 4B）
 * @param aHatGm   int32[16,256] Â 行主序
 * @param sGm      int32[4,256] ŝ（时域，供后续 cann-ntt）
 * @param eGm      int32[4,256] ê（时域）
 * @param rhoGm    uint8[32] ρ（G 前半；供 ek 尾部）
 * @param prfWsGm / srcWsGm / xWsGm / lenWsGm / tilingGm  与 K01 同形工作区
 * 前置：仅 AIV0/subBlock0；无 CrossCore。
 */
__aicore__ inline void KgPrepPhaseBody(GM_ADDR seedDGm, GM_ADDR aHatGm, GM_ADDR sGm, GM_ADDR eGm,
                                       GM_ADDR rhoGm, GM_ADDR prfWsGm, GM_ADDR srcWsGm, GM_ADDR xWsGm,
                                       GM_ADDR lenWsGm, GM_ADDR tilingGm)
{
    const __gm__ uint32_t *seedPtr = reinterpret_cast<const __gm__ uint32_t *>(seedDGm);
    const uint32_t seed_d = seedPtr[0];
    AscendC::PipeBarrier<PIPE_ALL>();

    // ---------- ρ ← G(d) 前半（与 Â/ŝ 积木同源 Derand）----------
    {
        uint8_t rhoUb[kRhoBytes];
        F203Alg7::BuildRhoFromSeedD(seed_d, rhoUb);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::TPipe pipeRho;
        AscendC::TQue<AscendC::TPosition::VECOUT, 1> qRho;
        pipeRho.InitBuffer(qRho, 1, kRhoBytes);
        AscendC::LocalTensor<uint8_t> row = qRho.AllocTensor<uint8_t>();
        for (uint32_t i = 0U; i < kRhoBytes; ++i) {
            row.SetValue(i, rhoUb[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        qRho.EnQue(row);
        row = qRho.DeQue<uint8_t>();
        AscendC::GlobalTensor<uint8_t> gmRho;
        gmRho.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(rhoGm), kRhoBytes);
        AscendC::DataCopy(gmRho, row, kRhoBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
        qRho.FreeTensor(row);
    }

    // ---------- Â ← SampleNTT(ρ) ----------
    F203Ahat16::BuildAHat16ShardFromSeedD(seed_d, reinterpret_cast<__gm__ int32_t *>(aHatGm), 0U);
    AscendC::PipeBarrier<PIPE_ALL>();

    // ---------- src[8,256] ← PRF(σ)+CBD_η2 ----------
    F203SeVector::BuildSrcFromSeedD(seed_d, xWsGm, lenWsGm, prfWsGm, srcWsGm, tilingGm);
    AscendC::PipeBarrier<PIPE_ALL>();

    // ---------- 扁平 src → ŝ / ê ----------
    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> rowQue;
    pipe.InitBuffer(rowQue, 1, kPolyN * sizeof(int32_t));

    AscendC::GlobalTensor<int32_t> gmSrc;
    AscendC::GlobalTensor<int32_t> gmS;
    AscendC::GlobalTensor<int32_t> gmE;
    gmSrc.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(srcWsGm), kSrcRows * kPolyN);
    gmS.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(sGm), kK * kPolyN);
    gmE.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(eGm), kK * kPolyN);

    for (uint32_t r = 0U; r < kK; ++r) {
        AscendC::LocalTensor<int32_t> row = rowQue.AllocTensor<int32_t>();
        AscendC::DataCopy(row, gmSrc[r * kPolyN], kPolyN);
        AscendC::PipeBarrier<PIPE_ALL>();
        rowQue.EnQue(row);
        row = rowQue.DeQue<int32_t>();
        AscendC::DataCopy(gmS[r * kPolyN], row, kPolyN);
        AscendC::PipeBarrier<PIPE_ALL>();
        rowQue.FreeTensor(row);
    }
    for (uint32_t r = 0U; r < kK; ++r) {
        AscendC::LocalTensor<int32_t> row = rowQue.AllocTensor<int32_t>();
        AscendC::DataCopy(row, gmSrc[(kK + r) * kPolyN], kPolyN);
        AscendC::PipeBarrier<PIPE_ALL>();
        rowQue.EnQue(row);
        row = rowQue.DeQue<int32_t>();
        AscendC::DataCopy(gmE[r * kPolyN], row, kPolyN);
        AscendC::PipeBarrier<PIPE_ALL>();
        rowQue.FreeTensor(row);
    }
}

} // namespace kg_prep_phase

#endif
