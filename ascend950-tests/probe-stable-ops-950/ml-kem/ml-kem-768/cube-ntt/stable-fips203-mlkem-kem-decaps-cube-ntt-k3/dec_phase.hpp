/**
 * @file dec_phase.hpp
 * @brief DP07 · Alg.15 Decrypt 段（DN16 反卡死拓扑）：Prep → SyncAll → NTT+dot → INTT→m'。
 *
 * 硬锁：flag∈{1,3}；禁 SoftSync；本段结束后由调用方 SyncAll，再进入 ReEnc CrossCore。
 * 输入 dk_pke=dk_kem[0:1152)、c；输出 m'[32]（UB+DataCopy）。
 */
#pragma once

/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k3/dec_phase.hpp
 * 角色：ML-KEM-768 KEM Decaps（FIPS 203 Alg.18） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "dec_inc/dec_tiling.h"
#include "dec_inc/light_cube.hpp"
#include "dec_inc/ntt_device_math.hpp"
#include "dec_inc/intt_device_math.hpp"
#include "dec_inc/prep_device_math.hpp"

namespace dp07_dec {

/** 单字 GM 写（950：禁止裸 `__gm__` 店）。 */
__aicore__ inline void GmStoreU32(GM_ADDR dst, uint32_t magic)
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> tbuf;
    pipe.InitBuffer(tbuf, 32);
    AscendC::LocalTensor<uint32_t> loc = tbuf.Get<uint32_t>();
    AscendC::Duplicate(loc, static_cast<uint32_t>(0), 8);
    loc.SetValue(0, magic);
    AscendC::GlobalTensor<uint32_t> gm;
    gm.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(dst), 8);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gm, loc, 8); // 目的缓冲 ≥32B（out/PREP_MARK 已满足）
    AscendC::PipeBarrier<PIPE_ALL>();
}

/** TRACE 槽写入：950 上裸 `__gm__` 标量店不可见 Host；经 UB DataCopy RMW 32B 对齐块。 */
__aicore__ inline void TraceMark(GM_ADDR traceGm, uint32_t slot, uint32_t magic)
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> tbuf;
    pipe.InitBuffer(tbuf, 32);
    AscendC::LocalTensor<uint32_t> loc = tbuf.Get<uint32_t>();
    const uint32_t base = slot & ~7u; // 8×u32 = 32B 对齐窗
    const uint32_t off = slot - base;
    AscendC::GlobalTensor<uint32_t> gm;
    gm.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(traceGm), 64);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(loc, gm[base], 8);
    AscendC::PipeBarrier<PIPE_ALL>();
    loc.SetValue(off, magic);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gm[base], loc, 8);
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void CrossWait(uint16_t flagId)
{
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::CrossCoreWaitFlag<0x2, PIPE_MTE2>(flagId);
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void CrossSet(uint16_t flagId)
{
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::CrossCoreSetFlag<0x2, PIPE_MTE2>(flagId);
    AscendC::PipeBarrier<PIPE_ALL>();
}

/**
 * Decrypt MIX 段（须 AIC + 双 AIV 同时进入）。
 * @param mPrimeOut [out] m'[32]
 * @param dkPke     [in]  dk_pke[1152]（通常 = dk_kem 头）
 * @param cIn       [in]  c[1088]
 * @param decWs     [in/out] d09 workspace（Host 预喂 ζ/γ/mat）
 */
__aicore__ inline void DecPhaseBody(GM_ADDR mPrimeOut, GM_ADDR dkPke, GM_ADDR cIn, GM_ADDR decWs, bool active)
{
    using namespace d09;
    GM_ADDR traceGm = decWs + OFF_TRACE;
    GM_ADDR matA = decWs + OFF_MAT_A;
    GM_ADDR matB = decWs + OFF_MAT_B;
    GM_ADDR matCNtt = decWs + OFF_MAT_C_NTT;
    GM_ADDR matCIntt = decWs + OFF_MAT_C_INTT;

    const bool isAic = (AscendC::GetSubBlockNum() == 1);
    const int32_t subIdx = static_cast<int32_t>(AscendC::GetSubBlockIdx());

    // Segment0: AIV0 prep（仅 active）；SyncAll 全体到达（含 inactive）
    if (active && !isAic && subIdx == 0) {
        rb_d09::PrepUnpackDecrypt(dkPke, cIn, decWs);
        AscendC::PipeBarrier<PIPE_ALL>();
        TraceMark(traceGm, SLOT_PREP_DONE, MAGIC_PREP_DONE);
        AscendC::PipeBarrier<PIPE_ALL>();
        GmStoreU32(decWs + OFF_PREP_MARK, MAGIC_PREP_MARK);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();

    // CrossCore NTT/INTT：仅 active AIC 组执行；inactive 跳过但仍已过 SyncAll
    if (active) {
        if (isAic) {
            rb_d09::LightCube cube;
            cube.Init();

            CrossWait(kFlagAivReady);
            TraceMark(traceGm, SLOT_AIC_POST_WAIT1_NTT, MAGIC_AIC_POST_WAIT1_NTT);
            cube.Process(matCNtt, matA, matB);
            AscendC::PipeBarrier<PIPE_ALL>();
            TraceMark(traceGm, SLOT_AIC_PRE_SET3_NTT, MAGIC_AIC_PRE_SET3_NTT);
            CrossSet(kFlagAicDone);

            CrossWait(kFlagAivReady);
            TraceMark(traceGm, SLOT_AIC_POST_WAIT1_INTT, MAGIC_AIC_POST_WAIT1_INTT);
            cube.Process(matCIntt, matA, matB);
            AscendC::PipeBarrier<PIPE_ALL>();
            TraceMark(traceGm, SLOT_AIC_PRE_SET3_INTT, MAGIC_AIC_PRE_SET3_INTT);
            CrossSet(kFlagAicDone);
        } else {
            if (subIdx == 0) {
                TraceMark(traceGm, SLOT_AIV0_PRE_SET1_NTT, MAGIC_AIV0_PRE_SET1_NTT);
            } else {
                TraceMark(traceGm, SLOT_AIV1_PRE_SET1_NTT, MAGIC_AIV1_PRE_SET1_NTT);
            }
            CrossSet(kFlagAivReady);

            CrossWait(kFlagAicDone);
            if (subIdx == 0) {
                TraceMark(traceGm, SLOT_AIV0_POST_WAIT3_NTT, MAGIC_AIV0_POST_WAIT3_NTT);
                rb_d09::ComputeNttAndSuDot(decWs);
                TraceMark(traceGm, SLOT_AIV0_NTT_DOT_DONE, MAGIC_AIV0_NTT_DOT_DONE);
            } else {
                TraceMark(traceGm, SLOT_AIV1_POST_WAIT3_NTT, MAGIC_AIV1_POST_WAIT3_NTT);
            }

            if (subIdx == 0) {
                TraceMark(traceGm, SLOT_AIV0_PRE_SET1_INTT, MAGIC_AIV0_PRE_SET1_INTT);
            } else {
                TraceMark(traceGm, SLOT_AIV1_PRE_SET1_INTT, MAGIC_AIV1_PRE_SET1_INTT);
            }
            CrossSet(kFlagAivReady);

            CrossWait(kFlagAicDone);
            if (subIdx == 0) {
                TraceMark(traceGm, SLOT_AIV0_POST_WAIT3_INTT, MAGIC_AIV0_POST_WAIT3_INTT);
                rb_d09::ComputeInttAndExtract(decWs, mPrimeOut);
                TraceMark(traceGm, SLOT_AIV0_EXTRACT_DONE, MAGIC_AIV0_EXTRACT_DONE);
            } else {
                TraceMark(traceGm, SLOT_AIV1_POST_WAIT3_INTT, MAGIC_AIV1_POST_WAIT3_INTT);
            }
        }
    }
}

} // namespace dp07_dec
