/**
 * KG16 · Phase0 prep 体（Alg.13 行 1–15）
 *
 * 供 kg_fused_1 MIX 前缀：仅 AIV0 执行；AIC/AIV1 空转；外层 SyncAll。
 * 设备：读入真实 d[32] → G(d)→(ρ,σ) → SampleNTT Â、CBD ŝ/ê；写出 ρ 供 ByteEncode。
 *
 * 背景（2026-09-14）：算子 I/O 对齐 FIPS 203 Alg.13 / aiv AK-G — 输入为 d[32]，
 * 禁止设备内 SEED_D uint32 Derand。Host 夹具可离线 SEED_D→d 写 d.bin。
 * 未采用：Build*FromSeedD（设备 Derand）路径。
 *
 * 积木接线（只 -I，不抄探针核进本目录）：
 *   Â：pass-test-f203-alg13-lines3-7-a-hat-k4 → BuildAHat16ShardWithUb(ρ)
 *   ŝ/ê：pass-test-f203-alg13-lines8-15-se-k4 → PRF(σ)+CBD
 *   ρ/σ：pass-test-f203-alg7-sample-ntt-k4 → HashGFull(d)
 * 本文件隶属 ML-KEM-768（k=3）。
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

/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-keygen-cube-ntt-k3/kg_prep_phase.hpp
 * 角色：ML-KEM-768 PKE KeyGen（FIPS 203 Alg.13） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "f203_a_hat16_ub.hpp"
#include "f203_alg7_g.hpp"
#include "f203_se_vector.hpp"
#include "kernel_operator.h"

#include <cstdint>

namespace kg_prep_phase {

constexpr uint32_t kK = 3U;
constexpr uint32_t kPolyN = 256U;
constexpr uint32_t kSrcRows = 2U * kK;
constexpr uint32_t kRhoBytes = 32U;
constexpr uint32_t kDBytes = 32U;

/**
 * Â ← SampleNTT(ρ)：单 TPipe + BuildAHat16ShardWithUb（无 SEED_D Derand）。
 * @param rho     已由 G(d) 得到的 ρ[32]
 * @param a_hat_gm int32[9,256] 行主序
 */
__aicore__ inline void BuildAHat16FromRho(const uint8_t rho[F203Alg7::kRhoBytes],
                                          __gm__ int32_t *a_hat_gm)
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> shakeXBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> shakeLenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> shakeStagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xofBuf;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> d1Que;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> d2Que;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> aHatQue;
    AscendC::TBuf<AscendC::TPosition::VECCALC> scratchBuf;

    constexpr uint32_t kShakeXUbBytes = 64U;
    constexpr uint32_t kShakeLenUbBytes = 32U;
    pipe.InitBuffer(shakeXBuf, kShakeXUbBytes);
    pipe.InitBuffer(shakeLenBuf, kShakeLenUbBytes);
    pipe.InitBuffer(shakeStagingBuf, F203Alg7::kShakeStagingUbBytes);
    pipe.InitBuffer(xofBuf, F203Alg7::kXofUbBytes);
    pipe.InitBuffer(d1Que, 1, F203Ahat16::kD12Bytes);
    pipe.InitBuffer(d2Que, 1, F203Ahat16::kD12Bytes);
    pipe.InitBuffer(aHatQue, 1, F203Ahat16::kPolyAHatBytes);
    pipe.InitBuffer(scratchBuf, F203Alg7::kScratchInt32ElemsActive * sizeof(int32_t));

    F203Ahat16::BuildAHat16ShardWithUb(rho, a_hat_gm, 0U, shakeXBuf, shakeLenBuf, shakeStagingBuf,
                                       xofBuf, d1Que, d2Que, aHatQue, scratchBuf);
}

/**
 * src[6,256] ← PRF(σ,N)+CBD（无 SEED_D Derand）。
 * @param sigma     G(d) 后半 σ[32]
 * @param prf_out_gm / src_gm / tiling_gm  与 K01 同形工作区
 */
__aicore__ inline void BuildSrcFromSigma(const uint8_t sigma[32], GM_ADDR prf_out_gm, GM_ADDR src_gm,
                                         GM_ADDR tiling_gm)
{
    ShakeGeneralTilingData tilingLocal{};
    F203SeVector::LoadTilingFromGm(tiling_gm, tilingLocal);
    F203SeVector::RunShakePrfBatchUb(sigma, reinterpret_cast<__gm__ uint8_t *>(prf_out_gm), tilingLocal);
    AscendC::PipeBarrier<PIPE_ALL>();
#if defined(F203_SE_VECTOR_V25)
    F203SeVector::BuildSrcFromPrfGmUb(reinterpret_cast<const __gm__ uint8_t *>(prf_out_gm),
                                     reinterpret_cast<__gm__ int32_t *>(src_gm));
#else
    F203CbdEta2::SamplePolyCbd2Batch8(reinterpret_cast<const __gm__ uint8_t *>(prf_out_gm),
                                      reinterpret_cast<__gm__ int32_t *>(src_gm));
#endif
}

/**
 * Phase0：d[32] → Â / ŝ / ê / ρ（设备 GM）。
 * @param dGm      uint8[32] 随机性 d（FIPS 203 Alg.13 输入；非 SEED_D）
 * @param aHatGm   int32[9,256] Â 行主序
 * @param sGm      int32[4,256] ŝ（时域，供后续 cube-ntt）
 * @param eGm      int32[4,256] ê（时域）
 * @param rhoGm    uint8[32] ρ（G 前半；供 ek 尾部）
 * @param prfWsGm / srcWsGm / xWsGm / lenWsGm / tilingGm  与 K01 同形工作区
 * 前置：仅 AIV0/subBlock0；无 CrossCore。
 */
__aicore__ inline void KgPrepPhaseBody(GM_ADDR dGm, GM_ADDR aHatGm, GM_ADDR sGm, GM_ADDR eGm,
                                       GM_ADDR rhoGm, GM_ADDR prfWsGm, GM_ADDR srcWsGm, GM_ADDR xWsGm,
                                       GM_ADDR lenWsGm, GM_ADDR tilingGm)
{
    (void)xWsGm;
    (void)lenWsGm;

    // ---------- 读入真实 d[32]（禁设备 Derand SEED_D）----------
    uint8_t d[kDBytes];
    {
        AscendC::TPipe pipeD;
        AscendC::TQue<AscendC::TPosition::VECIN, 1> qD;
        pipeD.InitBuffer(qD, 1, kDBytes);
        AscendC::LocalTensor<uint8_t> dLocal = qD.AllocTensor<uint8_t>();
        AscendC::GlobalTensor<uint8_t> gmD;
        gmD.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(dGm), kDBytes);
        AscendC::// —— DataCopy：GM↔UB；随后须 Que/PipeBarrier，禁 MTE2 后立刻 Scalar GetValue ——
    DataCopy(dLocal, gmD, kDBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (uint32_t i = 0U; i < kDBytes; ++i) {
            d[i] = dLocal.GetValue(i);
        }
        qD.FreeTensor(dLocal);
    }
    AscendC::PipeBarrier<PIPE_ALL>();

    // ---------- ρ‖σ ← G(d‖byte(k)) ----------
    uint8_t rhoUb[kRhoBytes];
    uint8_t sigmaUb[kRhoBytes];
    {
        uint8_t gout[64];
        F203Alg7::HashGFull(d, gout);
        for (uint32_t i = 0U; i < kRhoBytes; ++i) {
            rhoUb[i] = gout[i];
            sigmaUb[i] = gout[32U + i];
        }
    }
    AscendC::PipeBarrier<PIPE_ALL>();

    // ---------- ρ → GM（供 DotEncode 拼 ek）----------
    {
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
    BuildAHat16FromRho(rhoUb, reinterpret_cast<__gm__ int32_t *>(aHatGm));
    AscendC::PipeBarrier<PIPE_ALL>();

    // ---------- src[6,256] ← PRF(σ)+CBD_η1(=2 for 768) ----------
    BuildSrcFromSigma(sigmaUb, prfWsGm, srcWsGm, tilingGm);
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
