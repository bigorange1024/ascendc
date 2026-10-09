/**
 * @file slh_fors_batch_ub.hpp
 * @brief E4：FORS k 路叶子同层批 — PRF(batch=k) + F(batch=k)。
 *
 * 对标 ForsHash(...,1) 在 k 棵树上的叶子公开值；禁跨层伪批。
 * 定义 SLH_PROBE_FORS_SERIAL 时改为每轮 batch=1 循环（tick 对照）。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "shake_general.h"
#include "shake_general_tiling_data.h"
#include "shake_ub_helpers.hpp"

#include "kernel_operator.h"

namespace SlhForsBatch {

constexpr uint32_t kN = 16U;
constexpr uint32_t kMsgF = kN + 32U + kN;  // 64
constexpr uint32_t kAdrsForsTree = 3U;
constexpr uint32_t kAdrsForsPrf = 6U;

__aicore__ inline uint32_t Rev8Be32(uint32_t x)
{
    return ((x & 0xFF000000U) >> 24) | ((x & 0x00FF0000U) >> 8) |
           ((x & 0x0000FF00U) << 8) | ((x & 0x000000FFU) << 24);
}

__aicore__ inline void AdrsZero(uint8_t adrs[32])
{
    for (uint32_t i = 0; i < 32U; ++i) {
        adrs[i] = 0;
    }
}

__aicore__ inline void AdrsSetU32(uint8_t adrs[32], uint32_t word, uint32_t val)
{
    const uint32_t be = Rev8Be32(val);
    adrs[word * 4U + 0U] = static_cast<uint8_t>(be & 0xFFU);
    adrs[word * 4U + 1U] = static_cast<uint8_t>((be >> 8) & 0xFFU);
    adrs[word * 4U + 2U] = static_cast<uint8_t>((be >> 16) & 0xFFU);
    adrs[word * 4U + 3U] = static_cast<uint8_t>((be >> 24) & 0xFFU);
}

__aicore__ inline void PackFRow(AscendC::LocalTensor<uint8_t> &xUb, uint32_t row, const uint8_t pk_seed[kN],
                                const uint8_t adrs[32], const uint8_t m1[kN])
{
    const uint32_t base = row * kMsgF;
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + i, pk_seed[i]);
    }
    for (uint32_t i = 0; i < 32U; ++i) {
        xUb.SetValue(base + kN + i, adrs[i]);
    }
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + kN + 32U + i, m1[i]);
    }
}

__aicore__ inline void RunBatchF(AscendC::LocalTensor<uint8_t> &xUb, AscendC::LocalTensor<uint32_t> &lenUb,
                                 AscendC::LocalTensor<uint8_t> &yUb, AscendC::LocalTensor<uint8_t> &stagingUb,
                                 uint32_t batch)
{
    ShakeGeneralTilingData tiling{};
    ShakeXofUb::FillShakeTilingUb(tiling, batch, kMsgF, kN, SHAKE256_RATE_BYTES);
    tiling.blockDim = 1U;
    for (uint32_t b = 0; b < batch; ++b) {
        lenUb.SetValue(b, kMsgF);
    }
    ShakeXofUb::PipeAll();
    ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, stagingUb, &tiling);
    ShakeXofUb::PipeAll();
}

__aicore__ inline uint32_t RunForsLeavesUb()
{
    const uint32_t kTrees = SlhForsActive::kTrees;
    const uint32_t a = SlhForsActive::kA;
    uint8_t pk_seed[kN];
    uint8_t sk_seed[kN];
    for (uint32_t i = 0; i < kN; ++i) {
        sk_seed[i] = SlhForsActive::kSkSeed[i];
        pk_seed[i] = SlhForsActive::kPkSeed[i];
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> leafBuf;

#if defined(SLH_PROBE_FORS_SERIAL)
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(kMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kN));
#else
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(kTrees * kMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kTrees * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kTrees * kN));
#endif
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(leafBuf, ShakeXofUb::CeilAlign32(kTrees * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> leafUb = leafBuf.Get<uint8_t>();

#if defined(SLH_PROBE_FORS_SERIAL)
    for (uint32_t t = 0; t < kTrees; ++t) {
        uint8_t adrs[32];
        AdrsZero(adrs);
        AdrsSetU32(adrs, 5U, 0U);
        AdrsSetU32(adrs, 7U, t << a);
        AdrsSetU32(adrs, 4U, kAdrsForsPrf);
        AdrsSetU32(adrs, 6U, 0U);
        PackFRow(xUb, 0, pk_seed, adrs, sk_seed);
        RunBatchF(xUb, lenUb, yUb, stagingUb, 1U);
        uint8_t cur[kN];
        for (uint32_t i = 0; i < kN; ++i) {
            cur[i] = yUb.GetValue(i);
        }
        AdrsSetU32(adrs, 4U, kAdrsForsTree);
        PackFRow(xUb, 0, pk_seed, adrs, cur);
        RunBatchF(xUb, lenUb, yUb, stagingUb, 1U);
        for (uint32_t i = 0; i < kN; ++i) {
            leafUb.SetValue(t * kN + i, yUb.GetValue(i));
        }
    }
#else
    for (uint32_t t = 0; t < kTrees; ++t) {
        uint8_t adrs[32];
        AdrsZero(adrs);
        AdrsSetU32(adrs, 5U, 0U);
        AdrsSetU32(adrs, 7U, t << a);
        AdrsSetU32(adrs, 4U, kAdrsForsPrf);
        AdrsSetU32(adrs, 6U, 0U);
        PackFRow(xUb, t, pk_seed, adrs, sk_seed);
    }
    RunBatchF(xUb, lenUb, yUb, stagingUb, kTrees);
    for (uint32_t i = 0; i < kTrees * kN; ++i) {
        leafUb.SetValue(i, yUb.GetValue(i));
    }

    for (uint32_t t = 0; t < kTrees; ++t) {
        uint8_t adrs[32];
        AdrsZero(adrs);
        AdrsSetU32(adrs, 5U, 0U);
        AdrsSetU32(adrs, 7U, t << a);
        AdrsSetU32(adrs, 4U, kAdrsForsTree);
        AdrsSetU32(adrs, 6U, 0U);
        uint8_t m1[kN];
        for (uint32_t i = 0; i < kN; ++i) {
            m1[i] = leafUb.GetValue(t * kN + i);
        }
        PackFRow(xUb, t, pk_seed, adrs, m1);
    }
    RunBatchF(xUb, lenUb, yUb, stagingUb, kTrees);
    for (uint32_t i = 0; i < kTrees * kN; ++i) {
        leafUb.SetValue(i, yUb.GetValue(i));
    }
#endif

    for (uint32_t i = 0; i < kTrees * kN; ++i) {
        if (leafUb.GetValue(i) != SlhForsActive::kGoldenLeaves[i]) {
            return 0U;
        }
    }
    return 1U;
}

}  // namespace SlhForsBatch
