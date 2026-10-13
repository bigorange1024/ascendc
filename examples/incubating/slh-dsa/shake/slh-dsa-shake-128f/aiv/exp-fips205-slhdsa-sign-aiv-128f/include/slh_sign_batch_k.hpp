/**
 * @file slh_sign_batch_k.hpp
 * @brief 端到端 K 签名：跨签名批 HashF/PRF（FORS_PRF）服务多份完整 σ。
 *
 * 阶段 1：对同一核上的 K 份 Sign，按 FORS 树索引横切，每次 ProcessInline batch=K
 * 计算 FORS_PRF；secrets 落本地缓冲后，逐签名拼 auth path / HT。
 *
 * 须在 namespace slh_shake 内、且已 include slh_fors_prf_batch.hpp 后引入。
 * 批路径按 kN=16（SHAKE-128*）尺寸；与 fors_prf_batch 一致。
 */
#pragma once

#include "kernel_operator.h"

#include <cstdint>

/** 单核端到端批签名上限（UB：K×kForsPrfMsgF）。 */
constexpr uint32_t kMaxBatchInst = 8U;

/**
 * 横切批算 K 份签名在全部 FORS 树上的 PRF。
 * secrets 布局：secrets[(j * kTrees + i) * n + t]，调用方保证容量 ≥ K·kTrees·n。
 */
__aicore__ inline void ForsPrfCrossBatchK(Ctx *ctxs, const uint8_t *digests, uint32_t digestStride,
                                          uint32_t K, uint8_t *secrets, uint32_t *viOut)
{
    const uint32_t n = ctxs[0].prm.n;
    const uint32_t a = ctxs[0].prm.a;
    const uint32_t kTrees = ctxs[0].prm.k;
    for (uint32_t j = 0; j < K; ++j) {
        Base2b(viOut + j * kMaxK, digests + j * digestStride, a, kTrees);
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * kForsPrfMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();

    for (uint32_t i = 0; i < kTrees; ++i) {
        for (uint32_t j = 0; j < K; ++j) {
            const uint32_t *vi = viOut + j * kMaxK;
            AdrsSetTreeIndex(ctxs[j], (i << a) + vi[i]);
            AdrsSetType(ctxs[j], ADRS_FORS_PRF);
            AdrsSetTreeHeight(ctxs[j], 0U);
            ForsPrfPackRow(xUb, j, ctxs[j].pk_seed, ctxs[j].adrs.u8, ctxs[j].sk_seed);
        }
        ForsPrfRunBatch(xUb, lenUb, yUb, stagingUb, K);
        for (uint32_t j = 0; j < K; ++j) {
            const uint32_t base = (j * kTrees + i) * n;
            for (uint32_t t = 0; t < n; ++t) {
                secrets[base + t] = yUb.GetValue(j * n + t);
            }
        }
    }
}

/** 用已批出的 secrets[j] 拼一份 FORS 签名（含 auth path）。 */
__aicore__ inline uint32_t ForsAssembleFromSecrets(Ctx &c, uint8_t *sf, const uint8_t *secretsRow,
                                                   const uint32_t *vi)
{
    const uint32_t n = c.prm.n;
    const uint32_t a = c.prm.a;
    const uint32_t kTrees = c.prm.k;
    for (uint32_t i = 0; i < kTrees; ++i) {
        MemCpy(sf, secretsRow + i * n, n);
        sf += n;
        for (uint32_t h = 0; h < a; ++h) {
            const uint32_t s = (vi[i] >> h) ^ 1U;
            ForsNode(c, sf, (i << (a - h)) + s, h);
            sf += n;
        }
    }
    return n * kTrees * (1U + a);
}
