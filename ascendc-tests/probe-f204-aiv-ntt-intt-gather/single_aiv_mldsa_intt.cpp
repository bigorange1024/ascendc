/**
 * @file single_aiv_mldsa_intt.cpp
 * @brief ML-DSA Gather 风格 AIV INTT（q=8380417），末乘 f（mont^2/256）融进最后一层根表。
 *
 * 背景：经典 Dilithium invntt_tomont 在 GS 蝶形后另有 N 长 mont(f*a[j])。
 * 结论：末层 a'=mul(f,a+b)、b'=mul(f⊙zeta,a-b)（3-limb+Fold23），核内禁止独立 N-pass。
 * 未采用：事后标量 for-j mont(f*·)；与正向同序 CT。
 *
 * 结构镜像 probe-f204-aiv-ntt-author：8×Gather + MlDsaFold23；置换为正向 L7..L0 相对 Gather。
 */
#include "kernel_operator.h"
#include "generated/constants.hpp"
#include "modular.hpp"

using namespace AscendC;
using namespace single_ntt;

class SingleAivMlDsaInttGather {
public:
    /**
     * 单 poly INTT。
     * @param input   GM int32[256]
     * @param output  GM int32[256]
     * @param roots   GM kInttRoots[3072]（末层为 f⊙zeta）
     * @param scaleF  GM kInttScaleF[384]（末层低半 f 的 3-limb）
     * @param indices GM kInttPermutations[2048]（字节偏移）
     */
    __aicore__ inline void Run(GM_ADDR input, GM_ADDR output, GM_ADDR roots, GM_ADDR scaleF,
                               GM_ADDR indices)
    {
        constexpr int rootWords = kDsaRootWords;
        constexpr int mapWords = kDsaMapWords;
        constexpr int scaleWords = 384;
        pipe.InitBuffer(dataBuf, 1024);
        pipe.InitBuffer(packBuf, 1024);
        pipe.InitBuffer(tBuf, 512);
        pipe.InitBuffer(termBuf, 512);
        pipe.InitBuffer(sBuf, 512);
        pipe.InitBuffer(diffBuf, 512);
        pipe.InitBuffer(sumBuf, 512);
        pipe.InitBuffer(rootBuf, rootWords * 4);
        pipe.InitBuffer(scaleBuf, scaleWords * 4);
        pipe.InitBuffer(mapBuf, 16384);
        auto data = dataBuf.Get<int32_t>();
        auto spare = packBuf.Get<int32_t>();
        auto rt = rootBuf.Get<int32_t>();
        auto sf = scaleBuf.Get<int32_t>();
        auto map = mapBuf.Get<uint32_t>();
        GlobalTensor<int32_t> x, y, zeta, scaleGm;
        GlobalTensor<uint32_t> offsets;
        x.SetGlobalBuffer((__gm__ int32_t *)input, 256);
        y.SetGlobalBuffer((__gm__ int32_t *)output, 256);
        zeta.SetGlobalBuffer((__gm__ int32_t *)roots, rootWords);
        scaleGm.SetGlobalBuffer((__gm__ int32_t *)scaleF, scaleWords);
        offsets.SetGlobalBuffer((__gm__ uint32_t *)indices, mapWords);
        DataCopy(data, x, 256);
        DataCopy(rt, zeta, rootWords);
        DataCopy(sf, scaleGm, scaleWords);
        DataCopy(map, offsets, mapWords);
        PipeBarrier<PIPE_ALL>();

        // 每层：Gather → GS；stage7 融 f（无事后 N 循环）
        for (int stage = 0; stage < 8; ++stage) {
            Gather(spare, data, map[stage * 256], 0U, 256);
            auto previous = data;
            data = spare;
            spare = previous;
            if (stage == 7) {
                ButterflyFused(data, data[128], rt, sf, stage);
            } else {
                ButterflyGs(data, data[128], rt, stage);
            }
        }
        PipeBarrier<PIPE_ALL>();
        DataCopy(y, data, 256);
        PipeBarrier<PIPE_ALL>();
    }

private:
    /**
     * Gentleman–Sande：a ← canon(a+b)，b ← mul_fold3(a-b, zeta_limbs[stage])。
     */
    __aicore__ inline void ButterflyGs(LocalTensor<int32_t> a, LocalTensor<int32_t> b,
                                       LocalTensor<int32_t> rt, int stage)
    {
        auto tt = tBuf.Get<int32_t>();
        auto tr = termBuf.Get<int32_t>();
        auto ss = sBuf.Get<int32_t>();
        auto diff = diffBuf.Get<int32_t>();
        Sub(diff, a, b, 128);
        Add(a, a, b, 128);
        AddModulusIfNegative(a, ss, tt, 8380417, 128);
        SubtractModulusIfNeeded(a, ss, 8380417, tt, 128);
        Mul(tt, diff, rt[stage * 128], 128);
        MlDsaFold23(tt, ss, tr, 128);
        for (int digit = 1; digit < 3; ++digit) {
            Muls(tt, tt, 128, 128);
            Mul(tr, diff, rt[digit * kDsaPlaneWords + stage * 128], 128);
            Add(tt, tt, tr, 128);
            MlDsaFold23(tt, ss, tr, 128);
        }
        CanonicalizeSigned(tt, ss, tr, 8380417, 128);
        DataCopy(b, tt, 128);
    }

    /**
     * 末层融合 f：a ← mul_fold3(a+b, f)，b ← mul_fold3(a-b, f⊙zeta)。
     * 禁止随后再跑 for-j mont(f*a[j])。
     */
    __aicore__ inline void ButterflyFused(LocalTensor<int32_t> a, LocalTensor<int32_t> b,
                                          LocalTensor<int32_t> rt, LocalTensor<int32_t> sf,
                                          int stage)
    {
        auto tt = tBuf.Get<int32_t>();
        auto tr = termBuf.Get<int32_t>();
        auto ss = sBuf.Get<int32_t>();
        auto diff = diffBuf.Get<int32_t>();
        auto sum = sumBuf.Get<int32_t>();
        Add(sum, a, b, 128);
        Sub(diff, a, b, 128);
        // a = mul_fold(sum, f)；sf[digit*128]
        Mul(tt, sum, sf[0], 128);
        MlDsaFold23(tt, ss, tr, 128);
        for (int digit = 1; digit < 3; ++digit) {
            Muls(tt, tt, 128, 128);
            Mul(tr, sum, sf[digit * 128], 128);
            Add(tt, tt, tr, 128);
            MlDsaFold23(tt, ss, tr, 128);
        }
        CanonicalizeSigned(tt, ss, tr, 8380417, 128);
        DataCopy(a, tt, 128);
        // b = mul_fold(diff, f⊙zeta)
        Mul(tt, diff, rt[stage * 128], 128);
        MlDsaFold23(tt, ss, tr, 128);
        for (int digit = 1; digit < 3; ++digit) {
            Muls(tt, tt, 128, 128);
            Mul(tr, diff, rt[digit * kDsaPlaneWords + stage * 128], 128);
            Add(tt, tt, tr, 128);
            MlDsaFold23(tt, ss, tr, 128);
        }
        CanonicalizeSigned(tt, ss, tr, 8380417, 128);
        DataCopy(b, tt, 128);
    }

    TPipe pipe;
    TBuf<TPosition::VECCALC> dataBuf, packBuf, tBuf, termBuf, sBuf, diffBuf, sumBuf, rootBuf,
        scaleBuf, mapBuf;
};

extern "C" __global__ __aicore__ void single_aiv_mldsa_intt(GM_ADDR input, GM_ADDR output,
                                                            GM_ADDR roots, GM_ADDR scaleF,
                                                            GM_ADDR indices)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    SingleAivMlDsaInttGather kernel;
    kernel.Run(input, output, roots, scaleF, indices);
}
