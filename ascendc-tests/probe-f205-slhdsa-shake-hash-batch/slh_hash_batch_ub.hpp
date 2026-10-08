/**
 * @file slh_hash_batch_ub.hpp
 * @brief E1 Bridge：SLH 形参短消息 batch → C-SHAKE-XOF ProcessInline → 对拍 golden。
 *
 * 同构于 pass-shake256-ascendc-toy/shake256_toy_ub.hpp；消息为 SLH ShakeF 形参
 *（pk_seed||ADRS||m1，64B → n=16），batch 由 SLH_BATCH 环境变量在 gen_data 时钉死。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "shake_general.h"
#include "shake_general_tiling_data.h"
#include "shake_ub_helpers.hpp"

#include "kernel_operator.h"

namespace SlhHashBatch {

__aicore__ inline void FillActiveCaseUb(AscendC::LocalTensor<uint8_t> &xUb,
                                        AscendC::LocalTensor<uint32_t> &lenUb)
{
    for (uint32_t i = 0; i < SlhHashBatchActive::kXBytes; ++i) {
        xUb.SetValue(i, SlhHashBatchActive::kX[i]);
    }
    for (uint32_t b = 0; b < SlhHashBatchActive::kBatch; ++b) {
        lenUb.SetValue(b, SlhHashBatchActive::kLengths[b]);
    }
}

__aicore__ inline uint32_t CompareYUbToGolden(const AscendC::LocalTensor<uint8_t> &yUb)
{
    for (uint32_t i = 0; i < SlhHashBatchActive::kYBytes; ++i) {
        if (yUb.GetValue(i) != SlhHashBatchActive::kGoldenY[i]) {
            return 0U;
        }
    }
    return 1U;
}

__aicore__ inline uint32_t RunActiveCaseUb()
{
    ShakeGeneralTilingData tilingHost{};
    ShakeXofUb::FillShakeTilingUb(tilingHost, SlhHashBatchActive::kBatch, SlhHashBatchActive::kMaxMsgLen,
                                  SlhHashBatchActive::kOutLen, SHAKE256_RATE_BYTES);
    tilingHost.blockDim = 1U;

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(SlhHashBatchActive::kXBytes > 0U ? SlhHashBatchActive::kXBytes : 1U));
    pipe.InitBuffer(lenBuf,
                    ShakeXofUb::CeilAlign32(SlhHashBatchActive::kBatch * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(SlhHashBatchActive::kYBytes > 0U ? SlhHashBatchActive::kYBytes : 1U));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();

    FillActiveCaseUb(xUb, lenUb);
    ShakeXofUb::PipeAll();
    ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, stagingUb, &tilingHost);
    ShakeXofUb::PipeAll();
    return CompareYUbToGolden(yUb);
}

}  // namespace SlhHashBatch
