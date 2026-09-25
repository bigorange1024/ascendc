/**
 * @file single_aiv_mldsa_ntt.cpp
 * @brief 本仓改造版：F203 aiv 壳思路 × Dilithium 原位 CT（对齐 f204_ntt / ntt_onnx）。
 *
 * 与 probe-f204-aiv-ntt-author（原作者 Gather+lazy）对照 SIM。
 * 本核用标量车道执行完整 CT（正确性优先；未做 Gather 向量蝶形）。
 */
#include "kernel_operator.h"
#include "f204_ntt/ntt_host.hpp"

using namespace AscendC;

class SingleAivMlDsaNttOurs {
public:
    __aicore__ inline void Run(GM_ADDR input, GM_ADDR output, GM_ADDR /*roots*/, GM_ADDR /*indices*/)
    {
        pipe.InitBuffer(dataBuf, 1024);
        auto data = dataBuf.Get<int32_t>();
        GlobalTensor<int32_t> x, y;
        x.SetGlobalBuffer((__gm__ int32_t *)input, 256);
        y.SetGlobalBuffer((__gm__ int32_t *)output, 256);
        DataCopy(data, x, 256);
        PipeBarrier<PIPE_ALL>();

        int32_t a[256];
        int32_t zetas[256];
        for (int i = 0; i < 256; ++i) {
            a[i] = data.GetValue(i);
        }
        f204_ntt::gen_zetas(zetas);
        f204_ntt::ntt(a, zetas);
        for (int i = 0; i < 256; ++i) {
            data.SetValue(i, a[i]);
        }
        PipeBarrier<PIPE_ALL>();
        DataCopy(y, data, 256);
        PipeBarrier<PIPE_ALL>();
    }

private:
    TPipe pipe;
    TBuf<TPosition::VECCALC> dataBuf;
};

extern "C" __global__ __aicore__ void single_aiv_mldsa_ntt(GM_ADDR input, GM_ADDR output,
                                                           GM_ADDR roots, GM_ADDR indices)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    SingleAivMlDsaNttOurs kernel;
    kernel.Run(input, output, roots, indices);
}
