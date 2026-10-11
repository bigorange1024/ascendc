/**
 * @file slh_fors_prf_batch.hpp
 * @brief E5b：ForsSign 的 k 路 FORS_PRF 收批经 C-SHAKE-XOF；auth path 仍走标量 ForsNode。
 */
#pragma once

#include "shake_general.h"
#include "shake_general_tiling_data.h"
#include "shake_ub_helpers.hpp"

#include "kernel_operator.h"

// 本头由 slh_shake_keygen.hpp 在 namespace slh_shake 内 #include，勿再包一层命名空间。

constexpr uint32_t kForsPrfMsgF = kN + 32U + kN;  // 64

__aicore__ inline void ForsPrfPackRow(AscendC::LocalTensor<uint8_t> &xUb, uint32_t row,
                                     const uint8_t pk_seed[kN], const uint8_t adrs[32],
                                     const uint8_t sk_seed[kN])
{
    const uint32_t base = row * kForsPrfMsgF;
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + i, pk_seed[i]);
    }
    for (uint32_t i = 0; i < 32U; ++i) {
        xUb.SetValue(base + kN + i, adrs[i]);
    }
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + kN + 32U + i, sk_seed[i]);
    }
}

__aicore__ inline void ForsPrfRunBatch(AscendC::LocalTensor<uint8_t> &xUb,
                                       AscendC::LocalTensor<uint32_t> &lenUb,
                                       AscendC::LocalTensor<uint8_t> &yUb,
                                       AscendC::LocalTensor<uint8_t> &stagingUb, uint32_t batch)
{
    ShakeGeneralTilingData tiling{};
    ShakeXofUb::FillShakeTilingUb(tiling, batch, kForsPrfMsgF, kN, SHAKE256_RATE_BYTES);
    tiling.blockDim = 1U;
    for (uint32_t b = 0; b < batch; ++b) {
        lenUb.SetValue(b, kForsPrfMsgF);
    }
    ShakeXofUb::PipeAll();
    ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, stagingUb, &tiling);
    ShakeXofUb::PipeAll();
}

/**
 * ForsSign：先 k 路 PRF 一批，再按树标量算 auth path（ForsNode）。
 * 签名字节布局与标量 ForsSign 一致。
 */
__aicore__ inline uint32_t ForsSignPrfBatch(Ctx &c, uint8_t *sf, const uint8_t *md)
{
    uint32_t vi[kMaxK];
    Base2b(vi, md, c.prm.a, c.prm.k);
    const uint32_t kTrees = c.prm.k;
    const uint32_t a = c.prm.a;

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(kMaxK * kForsPrfMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kMaxK * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kMaxK * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();

    for (uint32_t i = 0; i < kTrees; ++i) {
        AdrsSetTreeIndex(c, (i << a) + vi[i]);
        AdrsSetType(c, ADRS_FORS_PRF);
        AdrsSetTreeHeight(c, 0U);
        ForsPrfPackRow(xUb, i, c.pk_seed, c.adrs.u8, c.sk_seed);
    }
    ForsPrfRunBatch(xUb, lenUb, yUb, stagingUb, kTrees);

    uint8_t secrets[kMaxK * kN];
    for (uint32_t i = 0; i < kTrees * kN; ++i) {
        secrets[i] = yUb.GetValue(i);
    }
    // TPipe 在作用域结束时释放；后续 ForsNode 用标量 Shake256OneShotSafe

    for (uint32_t i = 0; i < kTrees; ++i) {
        MemCpy(sf, secrets + i * kN, kN);
        sf += kN;
        for (uint32_t j = 0; j < a; ++j) {
            const uint32_t s = (vi[i] >> j) ^ 1U;
            ForsNode(c, sf, (i << (a - j)) + s, j);
            sf += kN;
        }
    }
    return kN * kTrees * (1U + a);
}
