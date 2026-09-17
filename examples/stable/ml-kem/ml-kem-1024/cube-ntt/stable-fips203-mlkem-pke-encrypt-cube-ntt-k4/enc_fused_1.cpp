/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/enc_fused_1.cpp
 * 角色：ML-KEM-1024 pke-encrypt · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * EN16 · enc_fused_1：单 Host launch 融合核（含设备 ek Decode）
 *
 * 设备流（对齐 RB-D09；禁 GATE 4/8）：
 *   Phase0 AIV0: DecodeEk(ek)→ρ/t̂；SampleNTT+CBD；AIC/AIV1 空转
 *   ALL: SyncAll()
 *   Phase1+: NTT→matvec→dot→INTT→μ←m→pack
 *
 * Host 仅 H2D ek_pke|m|r|LUT，D2H c；禁止 Host Decode。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "enc_ek_decode_phase.hpp"
#include "enc_prep_phase.hpp"
#include "enc_compute_phase.hpp"

/**
 * 单 MIX 融合入口（Encrypt 全设备路径）。
 * @param ek_pke [in] ek（1568B）
 * @param rho/t_pub 设备 workspace（由 Decode 前缀写入，禁止 Host 预填）
 * @param r [in] r（Encrypt API 输入，非 Host 派生）
 */
extern "C" __global__ __aicore__ void enc_fused_1(
    GM_ADDR c_out, GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR ek_pke,
    GM_ADDR rho, GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR m, GM_ADDR ws_ntt,
    GM_ADDR ws_intt, GM_ADDR scratch, int32_t k, int32_t n, int32_t q, int32_t nonce0,
    TilingData tiling)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // 【注释补强 · 核入口分段】PKE Encrypt（FIPS 203 Alg.14） · cube-ntt
    // 单 launch 全链；中间态仅 GM/UB。分段见 *_phase.hpp / Run() 内「——」条。

    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t subBlockID = (int32_t)AscendC::GetSubBlockIdx();

    // -------- Phase0：AIV0 Decode+SampleNTT+CBD；AIC/AIV1 空转 --------
    if (!AIC && subBlockID == 0) {
        enc_ek_decode::EncEkDecodePhaseBody(ek_pke, rho, t_pub);
        AscendC::PipeBarrier<PIPE_ALL>();
        EncPrepPhaseBody(a_hat, y_out, e1_out, e2_out, rho, r, k, n, q, nonce0);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();

    enc_compute_phase::EncComputePhaseBody(c_out, y_out, a_hat, t_pub, gammas, e1_out, e2_out, m,
                                        ws_ntt, ws_intt, scratch, tiling);
}
