/**
 * @file aiv_ntt_fwd.hpp
 * @brief 将 C-DSA-AIV-NTT（author Gather 正向）嵌进 Sign_internal 同 launch。
 *
 * 背景：`probe-f204-aiv-ntt-author` 仅提供独立核 `single_aiv_mldsa_ntt(GM…)`，
 * 自带 TPipe；Sign 标量核原先用栈上 int32[256] + pqcrystals `NttInPlace`。
 * 结论：抽出可复用引擎，GM 常驻 roots/indices，热 poly 经 GM scratch↔UB DataCopy。
 * 未采用：整核二次 launch；把 INTT 硬编进本头（author 无 INTT 表/核）。
 *
 * 数学：author Oracle ≡ pqcrystals NTT（mod q · caddq 后）；可与标量 InvNttToMont 混用。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"

#include "vendor/aiv_ntt/generated/constants.hpp"
#include "vendor/aiv_ntt/include/modular.hpp"

#include <cstdint>

namespace mldsa87_sign_device {

/**
 * Sign 内嵌正向 aiv-ntt 引擎（单 AIV · 与 author Butterfly 同构）。
 * 前置：调用方在 kernel 入口 Init 一次；roots/indices 已在 GM。
 */
class MlDsaAivNttFwd {
public:
    /**
     * 分配 UB 并载入 DSA roots / Gather 置换表。
     * @param rootsGm   int32[kDsaRootWords=3072]
     * @param indicesGm uint32[kDsaMapWords=2048]（字节偏移表）
     */
    __aicore__ inline void Init(GM_ADDR rootsGm, GM_ADDR indicesGm)
    {
        using namespace single_ntt;
        constexpr int rootWords = kDsaRootWords;
        constexpr int mapWords = kDsaMapWords;
        pipe.InitBuffer(dataBuf, 1024);
        pipe.InitBuffer(packBuf, 1024);
        pipe.InitBuffer(tBuf, 512);
        pipe.InitBuffer(termBuf, 512);
        pipe.InitBuffer(sBuf, 512);
        pipe.InitBuffer(rootBuf, rootWords * 4);
        pipe.InitBuffer(mapBuf, 16384);
        auto rt = rootBuf.Get<int32_t>();
        auto map = mapBuf.Get<uint32_t>();
        AscendC::GlobalTensor<int32_t> zeta;
        AscendC::GlobalTensor<uint32_t> offsets;
        zeta.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(rootsGm), rootWords);
        offsets.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(indicesGm), mapWords);
        AscendC::DataCopy(rt, zeta, rootWords);
        AscendC::DataCopy(map, offsets, mapWords);
        AscendC::PipeBarrier<PIPE_ALL>();
        ready_ = true;
    }

    /**
     * 原地正向 NTT：栈 poly ↔ UB（SetValue/GetValue），避免每 poly 一次 GM DataCopy。
     * 背景：S4 首版经 GM scratch 往返在 SIM 上墙钟远超标量（>3600s 超时）；
     * 结论：热路径只挪 256 系数进已驻留的 data/pack TBuf。
     * @param a 长度 256 本地系数（与标量 NttInPlace 同契约）
     */
    __aicore__ inline void NttPoly(int32_t a[kN], __gm__ int32_t * /*scratchGm*/)
    {
        using namespace single_ntt;
        using AscendC::Gather;
        using AscendC::LocalTensor;

        LocalTensor<int32_t> data = dataBuf.Get<int32_t>();
        LocalTensor<int32_t> spare = packBuf.Get<int32_t>();
        auto rt = rootBuf.Get<int32_t>();
        auto map = mapBuf.Get<uint32_t>();

        for (int i = 0; i < kN; ++i) {
            data.SetValue(i, a[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();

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
        AscendC::PipeBarrier<PIPE_ALL>();

        for (int i = 0; i < kN; ++i) {
            a[i] = data.GetValue(i);
        }
    }

    __aicore__ inline bool Ready() const { return ready_; }

private:
    __aicore__ inline void Butterfly(AscendC::LocalTensor<int32_t> a, AscendC::LocalTensor<int32_t> b,
                                     AscendC::LocalTensor<int32_t> rt, int stage)
    {
        using namespace single_ntt;
        auto t = tBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        auto s = sBuf.Get<int32_t>();
        AscendC::Mul(t, b, rt[stage * 128], 128);
        MlDsaFold23(t, s, term, 128);
        for (int digit = 1; digit < 3; ++digit) {
            AscendC::Muls(t, t, 128, 128);
            AscendC::Mul(term, b, rt[digit * kDsaPlaneWords + stage * 128], 128);
            AscendC::Add(t, t, term, 128);
            MlDsaFold23(t, s, term, 128);
        }
        CanonicalizeSigned(t, s, term, 8380417, 128);
        AscendC::Sub(b, a, t, 128);
        AddModulusIfNegative(b, s, term, 8380417, 128);
        AscendC::Add(a, a, t, 128);
        SubtractModulusIfNeeded(a, s, 8380417, term, 128);
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> dataBuf, packBuf, tBuf, termBuf, sBuf, rootBuf, mapBuf;
    bool ready_ = false;
};

/** 可选引擎句柄：scalar 后端为空操作。 */
struct SignNttOps {
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    MlDsaAivNttFwd *fwd = nullptr;
    __gm__ int32_t *scratch = nullptr;
#endif
};

} // namespace mldsa87_sign_device
