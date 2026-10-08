/**
 * @file slh_wots_batch_ub.hpp
 * @brief E2/E3：WOTS+ PKgen leaf0 — len 路同一步 PRF/F 收批经 C-SHAKE-XOF。
 *
 * 调度：1×PRF(batch=35) + 15×F(batch=35) + 1×T(batch=1)；禁跨 chain 深度批。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "shake_general.h"
#include "shake_general_tiling_data.h"
#include "shake_ub_helpers.hpp"

#include "kernel_operator.h"

namespace SlhWotsBatch {

constexpr uint32_t kN = 16U;
constexpr uint32_t kLen = 35U;
constexpr uint32_t kW1 = 15U;  // w-1
constexpr uint32_t kMsgF = kN + 32U + kN;         // 64
constexpr uint32_t kMsgT = kN + 32U + kLen * kN;  // 608
constexpr uint32_t kAdrsWotsHash = 0U;
constexpr uint32_t kAdrsWotsPk = 1U;
constexpr uint32_t kAdrsWotsPrf = 5U;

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

__aicore__ inline void RunShakeT(AscendC::LocalTensor<uint8_t> &xUb, AscendC::LocalTensor<uint32_t> &lenUb,
                                 AscendC::LocalTensor<uint8_t> &yUb, AscendC::LocalTensor<uint8_t> &stagingUb,
                                 const uint8_t pk_seed[kN], const uint8_t adrs[32],
                                 const AscendC::LocalTensor<uint8_t> &chainUb)
{
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(i, pk_seed[i]);
    }
    for (uint32_t i = 0; i < 32U; ++i) {
        xUb.SetValue(kN + i, adrs[i]);
    }
    for (uint32_t i = 0; i < kLen * kN; ++i) {
        xUb.SetValue(kN + 32U + i, chainUb.GetValue(i));
    }
    lenUb.SetValue(0, kMsgT);
    ShakeGeneralTilingData tiling{};
    ShakeXofUb::FillShakeTilingUb(tiling, 1U, kMsgT, kN, SHAKE256_RATE_BYTES);
    tiling.blockDim = 1U;
    ShakeXofUb::PipeAll();
    ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, stagingUb, &tiling);
    ShakeXofUb::PipeAll();
}

__aicore__ inline uint32_t RunLeaf0Ub()
{
    uint8_t pk_seed[kN];
    uint8_t sk_seed[kN];
    for (uint32_t i = 0; i < kN; ++i) {
        sk_seed[i] = SlhWotsActive::kSkSeed[i];
        pk_seed[i] = SlhWotsActive::kPkSeed[i];
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> chainBuf;

    const uint32_t xBytes = (kLen * kMsgF > kMsgT) ? (kLen * kMsgF) : kMsgT;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(xBytes));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kLen * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kLen * kN));
    pipe.InitBuffer(chainBuf, ShakeXofUb::CeilAlign32(kLen * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> chainUb = chainBuf.Get<uint8_t>();

    uint8_t adrs[32];
    AdrsZero(adrs);
    AdrsSetU32(adrs, 0U, SlhWotsActive::kLayer);  // layer = d-1
    AdrsSetU32(adrs, 5U, 0U);                      // keypair

    // --- PRF batch: type=WOTS_PRF, tree_index=0, m1=sk_seed ---
    for (uint32_t k = 0; k < kLen; ++k) {
        AdrsSetU32(adrs, 4U, kAdrsWotsPrf);
        AdrsSetU32(adrs, 6U, k);  // chain
        AdrsSetU32(adrs, 7U, 0U);
        PackFRow(xUb, k, pk_seed, adrs, sk_seed);
    }
    RunBatchF(xUb, lenUb, yUb, stagingUb, kLen);
    for (uint32_t i = 0; i < kLen * kN; ++i) {
        chainUb.SetValue(i, yUb.GetValue(i));
    }

    // --- 15× F batch (hash address j); m1 = current chain value ---
    for (uint32_t j = 0; j < kW1; ++j) {
        for (uint32_t k = 0; k < kLen; ++k) {
            AdrsSetU32(adrs, 4U, kAdrsWotsHash);
            AdrsSetU32(adrs, 6U, k);
            AdrsSetU32(adrs, 7U, j);
            uint8_t m1[kN];
            for (uint32_t i = 0; i < kN; ++i) {
                m1[i] = chainUb.GetValue(k * kN + i);
            }
            PackFRow(xUb, k, pk_seed, adrs, m1);
        }
        RunBatchF(xUb, lenUb, yUb, stagingUb, kLen);
        for (uint32_t i = 0; i < kLen * kN; ++i) {
            chainUb.SetValue(i, yUb.GetValue(i));
        }
    }

    // --- ShakeT: type=WOTS_PK, clear chain/hash ---
    AdrsSetU32(adrs, 4U, kAdrsWotsPk);
    AdrsSetU32(adrs, 6U, 0U);
    AdrsSetU32(adrs, 7U, 0U);
    RunShakeT(xUb, lenUb, yUb, stagingUb, pk_seed, adrs, chainUb);

    for (uint32_t i = 0; i < kN; ++i) {
        if (yUb.GetValue(i) != SlhWotsActive::kGoldenPk[i]) {
            return 0U;
        }
    }
    return 1U;
}

}  // namespace SlhWotsBatch
