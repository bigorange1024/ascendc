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
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-encrypt-cube-ntt-k3/enc_fused_1.cpp
 * 角色：ML-KEM-768 PKE Encrypt（FIPS 203 Alg.14） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "enc_ek_decode_phase.hpp"
#include "enc_prep_phase.hpp"
#include "enc_compute_phase.hpp"

/**
 * 单 MIX 融合入口（Encrypt 全设备路径）。
 * @param ek_pke [in] ek（1184B）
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

    // 【注释补强 · 核入口分段】ML-KEM-768 PKE Encrypt（FIPS 203 Alg.14） · cube-ntt
    // 单 launch 全链；中间态仅 GM/UB；k=3 η1=2。
    // 分段见 *_phase.hpp / Run() 内「——」条；禁 GATE/SoftSync/Host mid-sync。

    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t subBlockID = (int32_t)AscendC::GetSubBlockIdx();

    // -------- Phase0：AIV0 Decode+SampleNTT+CBD；AIC/AIV1 空转 --------
    if (!AIC && subBlockID == 0) {
        enc_ek_decode::EncEkDecodePhaseBody(ek_pke, rho, t_pub);
        AscendC::PipeBarrier<PIPE_ALL>();
        EncPrepPhaseBody(a_hat, y_out, e1_out, e2_out, rho, r, k, n, q, nonce0);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    // —— 全核 SyncAll：prep 与 compute / 双 AIV 汇合点 ——
    AscendC::SyncAll();

    enc_compute_phase::EncComputePhaseBody(c_out, y_out, a_hat, t_pub, gammas, e1_out, e2_out, m,
                                        ws_ntt, ws_intt, scratch, tiling);
}
