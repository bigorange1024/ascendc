/**
 * EN01-kem256-ntt-port · AIC Cube MMAD 封装
 * 迁入来源：thirdparty/cann-ntt-author-merged_dsa/aic_func.hpp
 * 背景：BAT 矩阵化 NTT 的右乘在 Cube 上完成；Kyber 仅用两路 digit 结果。
 */
#ifndef __AIC_FUNC_HPP__
#define __AIC_FUNC_HPP__
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-encrypt-cube-ntt-k3/aic_func.hpp
 * 角色：ML-KEM-768 PKE Encrypt（FIPS 203 Alg.14） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "basic.hpp"
#include <cstddef>
#include <cstdint>

template <typename T, typename U> 
__aicore__ inline static constexpr T max(T a, U b) {return (a > (T)b) ? a : (T)b;}

// int8_t type, cube block: [16, 32]
static constexpr uint32_t CUBE_BLOCK_SIZE = 16 * 32;
constexpr size_t matMFileSize = 256 * 256 * sizeof(int32_t);
static constexpr __aicore__ inline uint16_t ceil_div(uint16_t a, uint16_t mod) {
    return (a + mod - 1) / mod;
} 

class AicMmad {
public:
    __aicore__ inline AicMmad(uint16_t m, uint16_t k, uint16_t n) :
        m(m), k(k), n(n)
    {
        // k, n 需要是 32 的倍数
        aSize = max(16, m) * k;
        bSize = k * n;
        cSize = max(16, m) * n;
        // aSize = max(aSize, 1056);
        // bSize = max(bSize, 1056);
        // cSize = max(cSize, 1056);
    }
    __aicore__ inline void Init()
    {
        // KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AICORE);
        pipe.InitBuffer(inQueueA1, 1, aSize * sizeof(int8_t));
        pipe.InitBuffer(inQueueA2, 1, aSize * sizeof(int8_t));
        pipe.InitBuffer(inQueueB1, 1, bSize * sizeof(int8_t));
        pipe.InitBuffer(inQueueB2, 1, bSize * sizeof(int8_t));
        pipe.InitBuffer(outQueueCO1, 1, cSize * sizeof(int32_t));
    }
    template <bool keepA = false, bool useA = false, bool keepB = false, bool useB = false> 
    __aicore__ inline void Process(GM_ADDR dst, GM_ADDR a, GM_ADDR b)
    {
        if (!useA) aGM.SetGlobalBuffer((__gm__ int8_t *)a);
        if (!useB) bGM.SetGlobalBuffer((__gm__ int8_t *)b);
        cGM.SetGlobalBuffer((__gm__ int32_t *)dst);
        if (!useA) CopyInA();
        if (!useB) CopyInB();
        if (!useA) SplitA();
        if (!useB) SplitB();
        if (!useA) a2Local = inQueueA2.DeQue<int8_t>();
        if (!useB) b2Local = inQueueB2.DeQue<int8_t>();
        Compute();
        if (!keepA) inQueueA2.FreeTensor(a2Local);
        if (!keepB) inQueueB2.FreeTensor(b2Local);
        CopyOut();
    }
private:
    __aicore__ inline void CopyInA()
    {
        AscendC::LocalTensor<int8_t> a1Local = inQueueA1.AllocTensor<int8_t>();        
        AscendC::Nd2NzParams nd2nzA1Params;
        nd2nzA1Params.ndNum = 1;
        nd2nzA1Params.nValue = m;
        nd2nzA1Params.dValue = k;
        nd2nzA1Params.srcNdMatrixStride = 0;
        nd2nzA1Params.srcDValue = k;
        nd2nzA1Params.dstNzC0Stride = ceil_div(m, 16) * 16; //?
        nd2nzA1Params.dstNzNStride = 1;
        nd2nzA1Params.dstNzMatrixStride = 0;
        AscendC::// —— DataCopy：GM↔UB；随后须 Que/PipeBarrier，禁 MTE2 后立刻 Scalar GetValue ——
    DataCopy(a1Local, aGM, nd2nzA1Params);
        inQueueA1.EnQue(a1Local);
    }
    __aicore__ inline void CopyInB() 
    {
        AscendC::LocalTensor<int8_t> b1Local = inQueueB1.AllocTensor<int8_t>();
        AscendC::Nd2NzParams nd2nzB1Params;
        nd2nzB1Params.ndNum = 1;
        nd2nzB1Params.nValue = k;
        nd2nzB1Params.dValue = n;
        nd2nzB1Params.srcNdMatrixStride = 0;
        nd2nzB1Params.srcDValue = n;
        nd2nzB1Params.dstNzC0Stride = ceil_div(k, 16) * 16;
        nd2nzB1Params.dstNzNStride = 1;
        nd2nzB1Params.dstNzMatrixStride = 0;
        AscendC::DataCopy(b1Local, bGM, nd2nzB1Params);
        inQueueB1.EnQue(b1Local);
    }

    __aicore__ inline void SplitA() {
        LocalTensor<int8_t> a1Local = inQueueA1.DeQue<int8_t>();
        LocalTensor<int8_t> a2Local = inQueueA2.AllocTensor<int8_t>();
        
        uint32_t dstOffset = ceil_div(k, 32) * CUBE_BLOCK_SIZE;
        uint32_t srcOffset = CUBE_BLOCK_SIZE;

        #ifdef ASCENDC_CPU_DEBUG
        for(int i = 0; i < max(16, m) * k; i++)
            a2Local.SetValue(i, -1);
        #endif

        AscendC::LoadData2dParams loadDataParams;
        loadDataParams.repeatTimes = ceil_div(k, 32);
        loadDataParams.srcStride = ceil_div(m, 16);
        loadDataParams.dstGap = 0;
        loadDataParams.ifTranspose = false;
        for (int32_t i = 0; i < ceil_div(m, 16); i++) {
            // __assertion_info("i = %d, dstOffset = %d, srcOffset = %d", i, dstOffset, srcOffset);
            AscendC::LoadData(a2Local[i * dstOffset], a1Local[i * srcOffset], loadDataParams);
        }
        // __print_tensor_short(a1Local, 1 * 64, 64);
        // __print_tensor_short(a2Local[0], 32, 32);
        // __print_tensor_short(a2Local[32 * 16], 32, 32);
        inQueueA1.FreeTensor(a1Local);
        inQueueA2.EnQue<int8_t>(a2Local);
    }

    __aicore__ inline void SplitB() {
        LocalTensor<int8_t> b1Local = inQueueB1.DeQue<int8_t>();
        LocalTensor<int8_t> b2Local = inQueueB2.AllocTensor<int8_t>();

        uint32_t dstOffset = ceil_div(n, 32) * (2 * CUBE_BLOCK_SIZE);
        uint32_t srcOffset = 2 * CUBE_BLOCK_SIZE;

        AscendC::LoadData2dTransposeParams loadDataParams;
        loadDataParams.repeatTimes = ceil_div(n, 32);
        loadDataParams.srcStride = ceil_div(k, 32);
        loadDataParams.dstGap = 1;
        loadDataParams.dstFracGap = 0;

        #ifdef ASCENDC_CPU_DEBUG
            for(int i = 0; i < k * n; i++)
                b2Local.SetValue(i, -1);
        #endif

        for(int i = 0; i < ceil_div(k, 32); i++) {
            AscendC::LoadDataWithTranspose(b2Local[i * dstOffset], b1Local[i * srcOffset], loadDataParams);
        }
        // __print_tensor_short(b2Local, 64 * 64, 64);
        inQueueB1.FreeTensor(b1Local);
        inQueueB2.EnQue<int8_t>(b2Local);
    }

    __aicore__ inline void Compute()
    {
        AscendC::LocalTensor<int32_t> c1Local = outQueueCO1.AllocTensor<int32_t>();
        AscendC::MmadParams mmadParams;
        mmadParams.m = ceil_div(m, 16) * 16;
        mmadParams.k = k;
        mmadParams.n = n;
        mmadParams.cmatrixInitVal = true;
        AscendC::Mmad(c1Local, a2Local, b2Local, mmadParams);
        outQueueCO1.EnQue<int32_t>(c1Local);
    }

    __aicore__ inline void CopyOut()
    {
        AscendC::LocalTensor<int32_t> c1Local = outQueueCO1.DeQue<int32_t>();
        // __print_tensor_short(c1Local, max(16,m) * n, 32)
        // __assertion_info("m = %d, n = %d", m, n)
        AscendC::FixpipeParamsV220 fixpipeParams;
        fixpipeParams.nSize = n;
        fixpipeParams.mSize = m;
        // 源NZ矩阵中相邻Z排布的起始地址偏移，取值范围：srcStride∈[0, 65535]， 单位：C0_Size(16*sizeof(T)，T为srcLocal的数据类型)。
        // C0_Size(16*sizeof(T)，T为srcLocal的数据类型)。
        fixpipeParams.srcStride = ceil_div(m, 16) * 16;
        fixpipeParams.dstStride = n;
        fixpipeParams.ndNum = 1;
        fixpipeParams.srcNdStride = 0;
        fixpipeParams.dstNdStride = 0;

        AscendC::Fixpipe(cGM, c1Local, fixpipeParams);
        outQueueCO1.FreeTensor(c1Local);
    }

private:
    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::A1, 1> inQueueA1;
    AscendC::TQue<AscendC::TPosition::A2, 1> inQueueA2;
    AscendC::TQue<AscendC::TPosition::B1, 1> inQueueB1;
    AscendC::TQue<AscendC::TPosition::B2, 1> inQueueB2;
    AscendC::TQue<AscendC::TPosition::CO1, 1> outQueueCO1;
    AscendC::LocalTensor<int8_t> a2Local, b2Local;

    AscendC::GlobalTensor<int8_t> aGM;
    AscendC::GlobalTensor<int8_t> bGM;
    AscendC::GlobalTensor<int32_t> cGM;
    uint16_t m, k, n;
    size_t aSize, bSize, cSize;
};

#endif