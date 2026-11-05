/**
 * @file dn16_decrypt_fused_custom.cpp
 * @brief DN16：单 MIX 融合核 — PrepUnpack → SyncAll → NTT+su_dot → INTT+extract → m。
 *
 * 本文件在流水线中的位置：唯一设备核；Host 仅一次 ACLRT_LAUNCH。
 *
 * 设备流：
 *   AIV0: PrepUnpack(dk,c→ŝ/u/v) + TRACE PREP
 *   ALL:  SyncAll()  // CrossCore Wait 环外
 *   AIC:  Wait(1)→Cube NTT→Set(3)；Wait(1)→Cube INTT→Set(3)
 *   AIV:  Set(1)；Wait(3)；AIV0 ComputeNttAndSuDot；
 *         Set(1)；Wait(3)；AIV0 ComputeInttAndExtract→m；写 MAGIC
 *   AIV1: 仅握手（不等 AIV0 数学）
 *
 * 硬锁：flag∈{1,3}；禁 SoftSync；禁 Wait 环内 SyncAll；BLOCK_DIM=1。
 * 未采用：拆成 2/3 launch；flag 5/7。
 */
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-decrypt-cube-ntt-k3/dn16_decrypt_fused_custom.cpp
 * 角色：ML-KEM-768 PKE Decrypt（FIPS 203 Alg.15） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "light_cube.hpp"
#include "ntt_device_math.hpp"
#include "intt_device_math.hpp"
#include "prep_device_math.hpp"
#include "tiling.h"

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
 * 融合 MIX：prep → SyncAll → NTT+dot → INTT+extract。
 * @param out   [out] MAGIC_OUT_OK=0x44303931（"DN161"，AIV0 写）
 * @param mOut  [out] m[32]
 * @param dkIn  [in]  dk_pke[1152]（H2D）
 * @param cIn   [in]  c[1088]（H2D）
 * @param ws    [in/out] 统一 d09 workspace（Host 预喂 ζ/γ/mat）
 * @param tiling 占位
 */
extern "C" __global__ __aicore__ void dn16_decrypt_fused_custom(GM_ADDR out, GM_ADDR mOut,
                                                               GM_ADDR dkIn, GM_ADDR cIn,
                                                               GM_ADDR ws, D09TilingData tiling)
{
    (void)tiling;
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // 【注释补强 · 核入口分段】ML-KEM-768 PKE Decrypt（FIPS 203 Alg.15） · cube-ntt
    // 单 launch 全链；中间态仅 GM/UB；k=3 η1=2。
    // 分段见 *_phase.hpp / Run() 内「——」条；禁 GATE/SoftSync/Host mid-sync。

    using namespace d09;
    GM_ADDR traceGm = ws + OFF_TRACE;
    GM_ADDR matA = ws + OFF_MAT_A;
    GM_ADDR matB = ws + OFF_MAT_B;
    GM_ADDR matCNtt = ws + OFF_MAT_C_NTT;
    GM_ADDR matCIntt = ws + OFF_MAT_C_INTT;

    const bool isAic = (AscendC::GetSubBlockNum() == 1);
    const int32_t subIdx = static_cast<int32_t>(AscendC::GetSubBlockIdx());

    // Segment0: AIV0 prep；AIC/AIV1 空转；SyncAll 在 CrossCore Wait 环外
    if (!isAic && subIdx == 0) {
        rb_d09::PrepUnpackDecrypt(dkIn, cIn, ws);
        AscendC::PipeBarrier<PIPE_ALL>();
        TraceMark(traceGm, SLOT_PREP_DONE, MAGIC_PREP_DONE);
        AscendC::PipeBarrier<PIPE_ALL>();
        GmStoreU32(ws + OFF_PREP_MARK, MAGIC_PREP_MARK);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    // —— 全核 SyncAll：prep 与 compute / 双 AIV 汇合点 ——
    AscendC::SyncAll();

    if (isAic) {
        rb_d09::LightCube cube;
        cube.Init();

        // ---- 段1 NTT 握手（flag 1/3）----
        CrossWait(kFlagAivReady);
        TraceMark(traceGm, SLOT_AIC_POST_WAIT1_NTT, MAGIC_AIC_POST_WAIT1_NTT);
        cube.Process(matCNtt, matA, matB);
        AscendC::PipeBarrier<PIPE_ALL>();
        TraceMark(traceGm, SLOT_AIC_PRE_SET3_NTT, MAGIC_AIC_PRE_SET3_NTT);
        CrossSet(kFlagAicDone);

        // ---- 段2 INTT 握手（复用同组 flag；完整一轮后可复用）----
        CrossWait(kFlagAivReady);
        TraceMark(traceGm, SLOT_AIC_POST_WAIT1_INTT, MAGIC_AIC_POST_WAIT1_INTT);
        cube.Process(matCIntt, matA, matB);
        AscendC::PipeBarrier<PIPE_ALL>();
        TraceMark(traceGm, SLOT_AIC_PRE_SET3_INTT, MAGIC_AIC_PRE_SET3_INTT);
        CrossSet(kFlagAicDone);
    } else {
        // ---- 段1 AIV ----
        if (subIdx == 0) {
            TraceMark(traceGm, SLOT_AIV0_PRE_SET1_NTT, MAGIC_AIV0_PRE_SET1_NTT);
        } else {
            TraceMark(traceGm, SLOT_AIV1_PRE_SET1_NTT, MAGIC_AIV1_PRE_SET1_NTT);
        }
        CrossSet(kFlagAivReady);

        CrossWait(kFlagAicDone);
        if (subIdx == 0) {
            TraceMark(traceGm, SLOT_AIV0_POST_WAIT3_NTT, MAGIC_AIV0_POST_WAIT3_NTT);
            rb_d09::ComputeNttAndSuDot(ws);
            TraceMark(traceGm, SLOT_AIV0_NTT_DOT_DONE, MAGIC_AIV0_NTT_DOT_DONE);
        } else {
            TraceMark(traceGm, SLOT_AIV1_POST_WAIT3_NTT, MAGIC_AIV1_POST_WAIT3_NTT);
        }

        // ---- 段2 AIV（AIV1 不等 AIV0 数学）----
        if (subIdx == 0) {
            TraceMark(traceGm, SLOT_AIV0_PRE_SET1_INTT, MAGIC_AIV0_PRE_SET1_INTT);
        } else {
            TraceMark(traceGm, SLOT_AIV1_PRE_SET1_INTT, MAGIC_AIV1_PRE_SET1_INTT);
        }
        CrossSet(kFlagAivReady);

        CrossWait(kFlagAicDone);
        if (subIdx == 0) {
            TraceMark(traceGm, SLOT_AIV0_POST_WAIT3_INTT, MAGIC_AIV0_POST_WAIT3_INTT);
            rb_d09::ComputeInttAndExtract(ws, mOut);
            TraceMark(traceGm, SLOT_AIV0_EXTRACT_DONE, MAGIC_AIV0_EXTRACT_DONE);

            AscendC::PipeBarrier<PIPE_ALL>();
            GmStoreU32(out, MAGIC_OUT_OK);
            AscendC::PipeBarrier<PIPE_ALL>();
        } else {
            TraceMark(traceGm, SLOT_AIV1_POST_WAIT3_INTT, MAGIC_AIV1_POST_WAIT3_INTT);
        }
    }
}
