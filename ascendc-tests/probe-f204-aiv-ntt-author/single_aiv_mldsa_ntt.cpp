/**
 * @file single_aiv_mldsa_ntt.cpp
 * @brief 从 thirdparty/aiv-ntt 抽离的 **ML-DSA only** 单 AIV 正向 NTT。
 *
 * 原包 `SingleNtt<false>` 分支（chained Gather + MlDsaFold23 lazy）；去掉 ML-KEM 模板。
 * 本仓原位 CT 对照已冻结：`frozen/frozen-probe-f204-aiv-ntt/`（不作为能力）。
 */
#include "kernel_operator.h"
#include "generated/constants.hpp"
#include "modular.hpp"

using namespace AscendC;
using namespace single_ntt;

class SingleAivMlDsaNttAuthor {
public:
    __aicore__ inline void Run(GM_ADDR input, GM_ADDR output, GM_ADDR roots, GM_ADDR indices)
    {
        constexpr int rootWords = kDsaRootWords;
        constexpr int mapWords = kDsaMapWords;
        pipe.InitBuffer(dataBuf, 1024);
        pipe.InitBuffer(packBuf, 1024);
        pipe.InitBuffer(tBuf, 512);
        pipe.InitBuffer(termBuf, 512);
        pipe.InitBuffer(sBuf, 512);
        pipe.InitBuffer(rootBuf, rootWords * 4);
        pipe.InitBuffer(mapBuf, 16384);
        auto data = dataBuf.Get<int32_t>();
        auto spare = packBuf.Get<int32_t>();
        auto rt = rootBuf.Get<int32_t>();
        auto map = mapBuf.Get<uint32_t>();
        GlobalTensor<int32_t> x, y, zeta;
        GlobalTensor<uint32_t> offsets;
        x.SetGlobalBuffer((__gm__ int32_t *)input, 256);
        y.SetGlobalBuffer((__gm__ int32_t *)output, 256);
        zeta.SetGlobalBuffer((__gm__ int32_t *)roots, rootWords);
        offsets.SetGlobalBuffer((__gm__ uint32_t *)indices, mapWords);
        DataCopy(data, x, 256);
        DataCopy(rt, zeta, rootWords);
        DataCopy(map, offsets, mapWords);
        PipeBarrier<PIPE_ALL>();
        for (int stage = 0; stage < 8; ++stage) {
            if (stage == 0) {
                Butterfly(data, data[128], rt, stage);
            } else {
                Gather(spare, data, map[(stage - 1) * 256], 0U, 256);
                Butterfly(spare, spare[128], rt, stage);
                auto previous = data;
                data = spare;
                spare = previous;
            }
        }
        Gather(spare, data, map[7 * 256], 0U, 256);
        data = spare;
        PipeBarrier<PIPE_ALL>();
        DataCopy(y, data, 256);
        PipeBarrier<PIPE_ALL>();
    }

private:
    __aicore__ inline void Butterfly(LocalTensor<int32_t> a, LocalTensor<int32_t> b,
                                     LocalTensor<int32_t> rt, int stage)
    {
        auto t = tBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        auto s = sBuf.Get<int32_t>();
        Mul(t, b, rt[stage * 128], 128);
        MlDsaFold23(t, s, term, 128);
        for (int digit = 1; digit < 3; ++digit) {
            Muls(t, t, 128, 128);
            Mul(term, b, rt[digit * kDsaPlaneWords + stage * 128], 128);
            Add(t, t, term, 128);
            MlDsaFold23(t, s, term, 128);
        }
        CanonicalizeSigned(t, s, term, 8380417, 128);
        Sub(b, a, t, 128);
        AddModulusIfNegative(b, s, term, 8380417, 128);
        Add(a, a, t, 128);
        SubtractModulusIfNeeded(a, s, 8380417, term, 128);
    }

    TPipe pipe;
    TBuf<TPosition::VECCALC> dataBuf, packBuf, tBuf, termBuf, sBuf, rootBuf, mapBuf;
};

extern "C" __global__ __aicore__ void single_aiv_mldsa_ntt(GM_ADDR input, GM_ADDR output,
                                                           GM_ADDR roots, GM_ADDR indices)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    SingleAivMlDsaNttAuthor kernel;
    kernel.Run(input, output, roots, indices);
}
