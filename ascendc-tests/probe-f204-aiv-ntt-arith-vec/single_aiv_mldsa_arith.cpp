/**
 * @file single_aiv_mldsa_arith.cpp
 * @brief 微探针：Reduce32 / Caddq / PointwiseMont · scalar|vector A/B。
 *
 * CMake 宏：
 *   ARITH_OP_REDUCE32 | ARITH_OP_CADDQ | ARITH_OP_POINTWISE
 *   ARITH_IMPL_SCALAR | ARITH_IMPL_VECTOR
 *   ARITH_REPEATS（默认 64，放大 compute/copy）
 *
 * GM：input[0..255]（pointwise 时 a）；inputB[0..255] 仅 pointwise；output[0..255]。
 */
#include "kernel_operator.h"
#include "arith_config.hpp"
#include "arith_ops.hpp"

using namespace AscendC;
using namespace mldsa_arith;

#ifndef ARITH_REPEATS
#define ARITH_REPEATS 64
#endif

class SingleAivMlDsaArith {
public:
    __aicore__ inline void Run(GM_ADDR input, GM_ADDR inputB, GM_ADDR output)
    {
        pipe.InitBuffer(dataBuf, kN * sizeof(int32_t));
        pipe.InitBuffer(dataBBuf, kN * sizeof(int32_t));
        pipe.InitBuffer(scratchBuf, kN * sizeof(int32_t));
        pipe.InitBuffer(auxBuf, kN * sizeof(int32_t));

        GlobalTensor<int32_t> gin, ginB, gout;
        gin.SetGlobalBuffer((__gm__ int32_t *)input, kN);
        ginB.SetGlobalBuffer((__gm__ int32_t *)inputB, kN);
        gout.SetGlobalBuffer((__gm__ int32_t *)output, kN);

#if defined(ARITH_IMPL_VECTOR)
        auto x = dataBuf.Get<int32_t>();
        auto xb = dataBBuf.Get<int32_t>();
        auto s = scratchBuf.Get<int32_t>();
        auto aux = auxBuf.Get<int32_t>();
        DataCopy(x, gin, kN);
#if defined(ARITH_OP_POINTWISE)
        DataCopy(xb, ginB, kN);
#endif
        PipeBarrier<PIPE_ALL>();
        for (int r = 0; r < ARITH_REPEATS; ++r) {
#if defined(ARITH_OP_REDUCE32)
            Reduce32Vec(x, s, aux, kN);
#elif defined(ARITH_OP_CADDQ)
            CaddqVec(x, s, aux, kN);
#elif defined(ARITH_OP_POINTWISE)
            // V2-B：mont 仍标量（int64），仅对结果走向量 Reduce32（公平测 Reduce 热尾）。
            // 完整 3-limb 向量 mont 见后续 V2-A；禁止假 Mul(int32)。
            for (int i = 0; i < kN; ++i) {
                int32_t a = x.GetValue(i);
                int32_t b = xb.GetValue(i);
                x.SetValue(i, MontgomeryReduce(static_cast<int64_t>(a) * static_cast<int64_t>(b)));
            }
            PipeBarrier<PIPE_ALL>();
            Reduce32Vec(x, s, aux, kN);
#else
#error "ARITH_OP_* required"
#endif
        }
        PipeBarrier<PIPE_ALL>();
        DataCopy(gout, x, kN);
        PipeBarrier<PIPE_ALL>();
#else
        // scalar：栈上 poly，与 KeyGen/Sign 热路径同构（GM 按指针逐字读写）
        const __gm__ int32_t *src = (__gm__ int32_t *)input;
        const __gm__ int32_t *srcB = (__gm__ int32_t *)inputB;
        __gm__ int32_t *dst = (__gm__ int32_t *)output;
        int32_t a[kN];
        int32_t b[kN];
        for (int i = 0; i < kN; ++i) {
            a[i] = src[i];
        }
#if defined(ARITH_OP_POINTWISE)
        for (int i = 0; i < kN; ++i) {
            b[i] = srcB[i];
        }
#endif
        for (int r = 0; r < ARITH_REPEATS; ++r) {
#if defined(ARITH_OP_REDUCE32)
            for (int i = 0; i < kN; ++i) {
                a[i] = Reduce32(a[i]);
            }
#elif defined(ARITH_OP_CADDQ)
            for (int i = 0; i < kN; ++i) {
                a[i] = Caddq(a[i]);
            }
#elif defined(ARITH_OP_POINTWISE)
            for (int i = 0; i < kN; ++i) {
                a[i] = MontgomeryReduce(static_cast<int64_t>(a[i]) * static_cast<int64_t>(b[i]));
                a[i] = Reduce32(a[i]);
            }
#else
#error "ARITH_OP_* required"
#endif
        }
        for (int i = 0; i < kN; ++i) {
            dst[i] = a[i];
        }
        (void)gin;
        (void)ginB;
        (void)gout;
#endif
    }

private:
    TPipe pipe;
    TBuf<TPosition::VECCALC> dataBuf, dataBBuf, scratchBuf, auxBuf;
};

extern "C" __global__ __aicore__ void single_aiv_mldsa_arith(GM_ADDR input, GM_ADDR inputB,
                                                             GM_ADDR output)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    SingleAivMlDsaArith kernel;
    kernel.Run(input, inputB, output);
}
