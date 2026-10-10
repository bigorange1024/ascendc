/**
 * @file slh_bridge_process_ub.hpp
 * @brief Bridge 多核批路径：独立 launch `KernelShakeGeneral::Process()`（按 GetBlockIdx 分片）。
 *
 * 与 `RunKernelShakeGeneralUb`（ProcessInline、强制单 AIV）对照：
 * - tiling.blockDim = FillShakeTiling 结果（batch=35/outLen=16 → groupSize=4 → **9 AIV**）
 * - 每核私有 UB 填满批消息，只算本核分片，只对分片对拍 golden
 * - pass：per-core GM 槽 + SyncAll 后 block0 汇总 reserved2
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "shake_general.h"
#include "shake_general_tiling_data.h"
#include "shake_ub_helpers.hpp"

#include "kernel_operator.h"

namespace SlhBridgeProcess {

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

/** 仅校验本核 Process() 分片写出的 y 行。 */
__aicore__ inline uint32_t CompareShardToGolden(const AscendC::LocalTensor<uint8_t> &yUb, uint32_t groupSize)
{
    const uint32_t batch = SlhHashBatchActive::kBatch;
    const uint32_t outLen = SlhHashBatchActive::kOutLen;
    const uint32_t blockIdx = AscendC::GetBlockIdx();
    const uint32_t blockNum = AscendC::GetBlockNum();
    const uint32_t groupCount = (batch + groupSize - 1U) / groupSize;

    for (uint32_t groupIdx = blockIdx; groupIdx < groupCount; groupIdx += blockNum) {
        const uint32_t begin = groupIdx * groupSize;
        uint32_t end = begin + groupSize;
        if (end > batch) {
            end = batch;
        }
        for (uint32_t msgIdx = begin; msgIdx < end; ++msgIdx) {
            const uint32_t row = msgIdx * outLen;
            for (uint32_t i = 0; i < outLen; ++i) {
                if (yUb.GetValue(row + i) != SlhHashBatchActive::kGoldenY[row + i]) {
                    return 0U;
                }
            }
        }
    }
    return 1U;
}

__aicore__ inline uint32_t RunActiveCaseProcess()
{
    ShakeGeneralTilingData tilingHost{};
    ShakeXofUb::FillShakeTilingUb(tilingHost, SlhHashBatchActive::kBatch, SlhHashBatchActive::kMaxMsgLen,
                                  SlhHashBatchActive::kOutLen, SHAKE256_RATE_BYTES);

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

    ShakeXofKernel::KernelShakeGeneral op;
    op.Init(xUb, lenUb, yUb, stagingUb, &tilingHost);
    op.Process();
    ShakeXofUb::PipeAll();
    return CompareShardToGolden(yUb, tilingHost.groupSize);
}

}  // namespace SlhBridgeProcess
