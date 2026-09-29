/**
 * @file single_aiv_mldsa_arith.cpp
 * @brief 微探针：Reduce32 / Caddq / PointwiseMont · scalar|vector A/B。
 *
 * 向量 pointwise 默认 **V2-A hybrid**（2-limb 向量 Mul + lane int64 mont）；
 * 定义 ARITH_POINTWISE_V2B 可回退已 REJECT 的 GetValue mont（无 schoolbook）。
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
#if defined(ARITH_IMPL_VECTOR) && defined(ARITH_OP_POINTWISE) && !defined(ARITH_POINTWISE_V2B)
        pipe.InitBuffer(tAl, kN * 4);
        pipe.InitBuffer(tAh, kN * 4);
        pipe.InitBuffer(tBl, kN * 4);
        pipe.InitBuffer(tBh, kN * 4);
        pipe.InitBuffer(tLl, kN * 4);
        pipe.InitBuffer(tCross, kN * 4);
        pipe.InitBuffer(tHh, kN * 4);
        pipe.InitBuffer(t0, kN * 4);
#endif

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
#if defined(ARITH_POINTWISE_V2B)
            for (int i = 0; i < kN; ++i) {
                int32_t aa = x.GetValue(i);
                int32_t bb = xb.GetValue(i);
                x.SetValue(i, MontgomeryReduce(static_cast<int64_t>(aa) * static_cast<int64_t>(bb)));
            }
            PipeBarrier<PIPE_ALL>();
            Reduce32Vec(x, s, aux, kN);
#else
            PointwiseMontVecV2A(x, x, xb, tAl.Get<int32_t>(), tAh.Get<int32_t>(), tBl.Get<int32_t>(),
                                tBh.Get<int32_t>(), tLl.Get<int32_t>(), tCross.Get<int32_t>(),
                                tHh.Get<int32_t>(), t0.Get<int32_t>(), kN);
            PipeBarrier<PIPE_ALL>();
            Reduce32Vec(x, s, aux, kN);
#endif
#else
#error "ARITH_OP_* required"
#endif
        }
        PipeBarrier<PIPE_ALL>();
        DataCopy(gout, x, kN);
        PipeBarrier<PIPE_ALL>();
#else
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
#if defined(ARITH_IMPL_VECTOR) && defined(ARITH_OP_POINTWISE) && !defined(ARITH_POINTWISE_V2B)
    TBuf<TPosition::VECCALC> tAl, tAh, tBl, tBh, tLl, tCross, tHh, t0;
#endif
};

extern "C" __global__ __aicore__ void single_aiv_mldsa_arith(GM_ADDR input, GM_ADDR inputB,
                                                             GM_ADDR output)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    SingleAivMlDsaArith kernel;
    kernel.Run(input, inputB, output);
}
