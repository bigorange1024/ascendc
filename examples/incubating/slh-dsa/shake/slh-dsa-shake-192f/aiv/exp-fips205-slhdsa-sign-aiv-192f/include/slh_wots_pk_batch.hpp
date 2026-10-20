/**
 * @file slh_wots_pk_batch.hpp
 * @brief E5c：WOTS 全链 PK — len 路同一步 PRF/F 收批；供 XmssNode / WotsPkgenLeaf0。
 *
 * 调度：1×PRF(batch=kLen) + 15×F(batch=kLen)；禁跨 chain 深度假批。
 * 本头由 slh_shake_keygen.hpp 在 namespace slh_shake 内 include。
 * 本树 kN=24 → kLen=51（非 128 的 35）。
 */
#pragma once

#include "shake_general.h"
#include "shake_general_tiling_data.h"
#include "shake_ub_helpers.hpp"

#include "kernel_operator.h"

/** 192 宽 batch：n=kN=24 → len=51（须在 namespace slh_shake 内、见过 kN/kLgW/kLen2 后 include）。 */
constexpr uint32_t kLen = (8U * kN) / kLgW + kLen2;
constexpr uint32_t kWotsMsgF = kN + 32U + kN;         // 80
constexpr uint32_t kWotsMsgT = kN + 32U + kLen * kN;   // 1280
constexpr uint32_t kWotsW1 = kW - 1U;                  // 15

struct WotsPkBatchScratch {
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> chainBuf;
    AscendC::LocalTensor<uint8_t> xUb;
    AscendC::LocalTensor<uint32_t> lenUb;
    AscendC::LocalTensor<uint8_t> stagingUb;
    AscendC::LocalTensor<uint8_t> yUb;
    AscendC::LocalTensor<uint8_t> chainUb;
    uint32_t ready;
};

__aicore__ inline void WotsPkBatchPackF(AscendC::LocalTensor<uint8_t> &xUb, uint32_t row,
                                        const uint8_t pk_seed[kN], const uint8_t adrs[32],
                                        const uint8_t m1[kN])
{
    const uint32_t base = row * kWotsMsgF;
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

__aicore__ inline void WotsPkBatchRunF(WotsPkBatchScratch &s, uint32_t batch)
{
    ShakeGeneralTilingData tiling{};
    ShakeXofUb::FillShakeTilingUb(tiling, batch, kWotsMsgF, kN, SHAKE256_RATE_BYTES);
    tiling.blockDim = 1U;
    for (uint32_t b = 0; b < batch; ++b) {
        s.lenUb.SetValue(b, kWotsMsgF);
    }
    ShakeXofUb::PipeAll();
    ShakeXofUb::RunKernelShakeGeneralUb(s.xUb, s.lenUb, s.yUb, s.stagingUb, &tiling);
    ShakeXofUb::PipeAll();
}

__aicore__ inline void WotsPkBatchInit(WotsPkBatchScratch &s)
{
    const uint32_t xBytes = (kLen * kWotsMsgF > kWotsMsgT) ? (kLen * kWotsMsgF) : kWotsMsgT;
    s.pipe.InitBuffer(s.xBuf, ShakeXofUb::CeilAlign32(xBytes));
    s.pipe.InitBuffer(s.lenBuf, ShakeXofUb::CeilAlign32(kLen * static_cast<uint32_t>(sizeof(uint32_t))));
    s.pipe.InitBuffer(s.stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    s.pipe.InitBuffer(s.yBuf, ShakeXofUb::CeilAlign32(kLen * kN));
    s.pipe.InitBuffer(s.chainBuf, ShakeXofUb::CeilAlign32(kLen * kN));
    s.xUb = s.xBuf.Get<uint8_t>();
    s.lenUb = s.lenBuf.Get<uint32_t>();
    s.stagingUb = s.stagingBuf.Get<uint8_t>();
    s.yUb = s.yBuf.Get<uint8_t>();
    s.chainUb = s.chainBuf.Get<uint8_t>();
    s.ready = 1U;
}

/** 在当前 ADRS（layer/tree/keypair）下填满 tmp[len·n] = 全链终点（未 ShakeT）。 */
__aicore__ inline void WotsPkChainsFillBatch(Ctx &c, WotsPkBatchScratch &s, uint8_t *tmp)
{
    // --- PRF batch ---
    for (uint32_t k = 0; k < kLen; ++k) {
        AdrsSetType(c, ADRS_WOTS_PRF);
        AdrsSetChain(c, k);
        AdrsSetTreeIndex(c, 0U);
        WotsPkBatchPackF(s.xUb, k, c.pk_seed, c.adrs.u8, c.sk_seed);
    }
    WotsPkBatchRunF(s, kLen);
    for (uint32_t i = 0; i < kLen * kN; ++i) {
        s.chainUb.SetValue(i, s.yUb.GetValue(i));
    }

    // --- 15× F batch ---
    for (uint32_t j = 0; j < kWotsW1; ++j) {
        for (uint32_t k = 0; k < kLen; ++k) {
            AdrsSetType(c, ADRS_WOTS_HASH);
            AdrsSetChain(c, k);
            AdrsSetHashAddress(c, j);
            uint8_t m1[kN];
            for (uint32_t i = 0; i < kN; ++i) {
                m1[i] = s.chainUb.GetValue(k * kN + i);
            }
            WotsPkBatchPackF(s.xUb, k, c.pk_seed, c.adrs.u8, m1);
        }
        WotsPkBatchRunF(s, kLen);
        for (uint32_t i = 0; i < kLen * kN; ++i) {
            s.chainUb.SetValue(i, s.yUb.GetValue(i));
        }
    }
    for (uint32_t i = 0; i < kLen * kN; ++i) {
        tmp[i] = s.chainUb.GetValue(i);
    }
}

/** ShakeT(WOTS_PK) 经 ProcessInline（batch=1），对齐 hash-batch RunShakeT。 */
__aicore__ inline void WotsPkShakeTBatch(Ctx &c, WotsPkBatchScratch &s, uint8_t *out, const uint8_t *tmp)
{
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
    for (uint32_t i = 0; i < kN; ++i) {
        s.xUb.SetValue(i, c.pk_seed[i]);
    }
    for (uint32_t i = 0; i < 32U; ++i) {
        s.xUb.SetValue(kN + i, c.adrs.u8[i]);
    }
    for (uint32_t i = 0; i < kLen * kN; ++i) {
        s.xUb.SetValue(kN + 32U + i, tmp[i]);
    }
    s.lenUb.SetValue(0, kWotsMsgT);
    ShakeGeneralTilingData tiling{};
    ShakeXofUb::FillShakeTilingUb(tiling, 1U, kWotsMsgT, kN, SHAKE256_RATE_BYTES);
    tiling.blockDim = 1U;
    ShakeXofUb::PipeAll();
    ShakeXofUb::RunKernelShakeGeneralUb(s.xUb, s.lenUb, s.yUb, s.stagingUb, &tiling);
    ShakeXofUb::PipeAll();
    for (uint32_t i = 0; i < kN; ++i) {
        out[i] = s.yUb.GetValue(i);
    }
}
