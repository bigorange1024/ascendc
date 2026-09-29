/**
 * @file single_aiv_mldsa_arith.cpp
 * @brief 微探针：Reduce32/Caddq/Pointwise + W4 Decompose/MakeHint/ChkNorm + W5 PackW1。
 */
#include "kernel_operator.h"
#include "arith_config.hpp"
#include "arith_ops.hpp"

using namespace AscendC;
using namespace mldsa_arith;

#ifndef ARITH_REPEATS
#define ARITH_REPEATS 64
#endif

/** ChkNorm 默认界：对齐 Sign 常用量级的保守测试常数。 */
#ifndef ARITH_CHKNORM_B
#define ARITH_CHKNORM_B 1000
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
#if defined(ARITH_IMPL_VECTOR) && defined(ARITH_OP_PACK_W1)
        pipe.InitBuffer(tEven, kW1Packed * 4);
        pipe.InitBuffer(tOdd, kW1Packed * 4);
#endif
#if defined(ARITH_IMPL_VECTOR) && defined(ARITH_OP_DECOMPOSE)
        pipe.InitBuffer(tExtra, kN * 4);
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
#if defined(ARITH_OP_POINTWISE) || defined(ARITH_OP_MAKEHINT)
        DataCopy(xb, ginB, kN);
#endif
        PipeBarrier<PIPE_ALL>();
        for (int r = 0; r < ARITH_REPEATS; ++r) {
#if defined(ARITH_OP_MAKEHINT) || defined(ARITH_OP_CHKNORM) || defined(ARITH_OP_PACK_W1)
            // 非闭合算子：每轮从 GM 重载，放大同一输入上的计算
            DataCopy(x, gin, kN);
#if defined(ARITH_OP_MAKEHINT)
            DataCopy(xb, ginB, kN);
#endif
            PipeBarrier<PIPE_ALL>();
#endif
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
#elif defined(ARITH_OP_DECOMPOSE)
            // a 在 s；a1→x，a0→xb（禁 in-place 读写同一张量）
            DataCopy(s, x, kN);
            PipeBarrier<PIPE_ALL>();
            DecomposeVec(x, xb, s, aux, tExtra.Get<int32_t>(), kN);
#elif defined(ARITH_OP_MAKEHINT)
            MakeHintVec(x, x, xb, kN);
#elif defined(ARITH_OP_CHKNORM)
            ChkNormVec(x, x, s, ARITH_CHKNORM_B, kN);
#elif defined(ARITH_OP_PACK_W1)
            PackW1Vec(x, x, tEven.Get<int32_t>(), tOdd.Get<int32_t>(), kN);
#else
#error "ARITH_OP_* required"
#endif
        }
        PipeBarrier<PIPE_ALL>();
        DataCopy(gout, x, kN);
#if defined(ARITH_OP_DECOMPOSE)
        DataCopy(ginB, xb, kN); // a0 回写 inputB GM
#endif
        PipeBarrier<PIPE_ALL>();
#else
        const __gm__ int32_t *src = (__gm__ int32_t *)input;
        __gm__ int32_t *srcB = (__gm__ int32_t *)inputB;
        __gm__ int32_t *dst = (__gm__ int32_t *)output;
        int32_t a[kN];
        int32_t b[kN];
        for (int i = 0; i < kN; ++i) {
            a[i] = src[i];
        }
#if defined(ARITH_OP_POINTWISE) || defined(ARITH_OP_MAKEHINT)
        for (int i = 0; i < kN; ++i) {
            b[i] = srcB[i];
        }
#endif
        int32_t a_in[kN];
        int32_t b_in[kN];
#if defined(ARITH_OP_MAKEHINT) || defined(ARITH_OP_CHKNORM) || defined(ARITH_OP_PACK_W1)
        for (int i = 0; i < kN; ++i) {
            a_in[i] = a[i];
        }
#if defined(ARITH_OP_MAKEHINT)
        for (int i = 0; i < kN; ++i) {
            b_in[i] = b[i];
        }
#endif
#endif
        for (int r = 0; r < ARITH_REPEATS; ++r) {
#if defined(ARITH_OP_MAKEHINT) || defined(ARITH_OP_CHKNORM) || defined(ARITH_OP_PACK_W1)
            for (int i = 0; i < kN; ++i) {
                a[i] = a_in[i];
            }
#if defined(ARITH_OP_MAKEHINT)
            for (int i = 0; i < kN; ++i) {
                b[i] = b_in[i];
            }
#endif
#endif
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
#elif defined(ARITH_OP_DECOMPOSE)
            for (int i = 0; i < kN; ++i) {
                int32_t a0 = 0;
                int32_t a1 = Decompose(&a0, a[i]);
                b[i] = a0;
                a[i] = a1;
            }
#elif defined(ARITH_OP_MAKEHINT)
            for (int i = 0; i < kN; ++i) {
                a[i] = static_cast<int32_t>(MakeHint(a[i], b[i]));
            }
#elif defined(ARITH_OP_CHKNORM)
            {
                int hit = PolyChkNorm(a, ARITH_CHKNORM_B);
                for (int i = 0; i < kN; ++i) {
                    a[i] = 0;
                }
                a[0] = hit;
            }
#elif defined(ARITH_OP_PACK_W1)
            {
                uint8_t packed[kW1Packed];
                PolyW1Pack(packed, a);
                for (int i = 0; i < kN; ++i) {
                    a[i] = 0;
                }
                for (int i = 0; i < kW1Packed; ++i) {
                    a[i] = packed[i];
                }
            }
#else
#error "ARITH_OP_* required"
#endif
        }
        for (int i = 0; i < kN; ++i) {
            dst[i] = a[i];
        }
#if defined(ARITH_OP_DECOMPOSE)
        for (int i = 0; i < kN; ++i) {
            srcB[i] = b[i];
        }
#endif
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
#if defined(ARITH_IMPL_VECTOR) && defined(ARITH_OP_PACK_W1)
    TBuf<TPosition::VECCALC> tEven, tOdd;
#endif
#if defined(ARITH_IMPL_VECTOR) && defined(ARITH_OP_DECOMPOSE)
    TBuf<TPosition::VECCALC> tExtra;
#endif
};

extern "C" __global__ __aicore__ void single_aiv_mldsa_arith(GM_ADDR input, GM_ADDR inputB,
                                                             GM_ADDR output)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    SingleAivMlDsaArith kernel;
    kernel.Run(input, inputB, output);
}
