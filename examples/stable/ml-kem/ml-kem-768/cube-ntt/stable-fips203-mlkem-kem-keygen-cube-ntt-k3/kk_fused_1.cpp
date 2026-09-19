/**
 * KK07 · kk_fused_1：单 Host launch 融合核（Alg.16 ML-KEM.KeyGen_internal）
 *
 * 本文件在流水线中的位置：唯一设备核；Host 仅一次 ACLRT_LAUNCH。
 *
 * 设备流（复用 KG16 积木；禁 GATE 4/8；禁 SoftSync；禁 Host mid-sync）：
 *   Phase0 AIV0: G(d)→ρ‖σ；SampleNTT Â；CBD ŝ/ê；AIC/AIV1 空转（d=dz[0:32]）
 *   ALL: SyncAll()  // CrossCore Wait 环外
 *   Phase1+: cube-ntt(ŝ)→cube-ntt(ê)→Â∘ŝ̂+ê̂→ByteEncode → ek_pke‖dk_pke
 *   Tail AIV0: H(ek)+z(from dz[32:64]) → 拼 dk_kem=dk_pke‖ek‖H(ek)‖z
 *
 * Host 仅 H2D dz[64]|LUT，D2H ek_kem|dk_kem；禁止导出 Â/ŝ/ê/t̂/ρ；禁设备 Derand。
 * 共享积木来源：同树 `KG16-pke-keygen-1launch`（prep/compute）；尾段见 kem_tail_device.hpp。
 */
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k3/kk_fused_1.cpp
 * 角色：ML-KEM-768 KEM KeyGen（FIPS 203 Alg.16） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "kg_prep_phase.hpp"
#include "kg_compute_phase.hpp"
#include "kem_tail_device.hpp"

/**
 * 单 MIX 融合入口（KeyGen_internal = PKE.KeyGen + FO 尾）。
 * @param ek_out / dk_out  [out] ek_pke[1184] / dk_pke[1152]（亦作 kem_tail 输入）
 * @param h_out / z_out    [out] H(ek)[32] / z[32]
 * @param dk_kem_out       [out] dk_kem[2400]
 * @param dz               [in]  d‖z[64]（prep 用前 32B；tail 用后 32B）
 */
extern "C" __global__ __aicore__ void kk_fused_1(
    GM_ADDR ek_out, GM_ADDR dk_out, GM_ADDR h_out, GM_ADDR z_out, GM_ADDR dk_kem_out, GM_ADDR a_hat,
    GM_ADDR s_in, GM_ADDR e_in, GM_ADDR rho, GM_ADDR s_ntt, GM_ADDR e_ntt, GM_ADDR t_hat,
    GM_ADDR gammas, GM_ADDR ws_ntt, GM_ADDR dz, GM_ADDR prf_ws, GM_ADDR src_ws, GM_ADDR x_ws,
    GM_ADDR len_ws, GM_ADDR shake_tiling, TilingData tiling)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // 【注释补强 · 核入口分段】ML-KEM-768 KEM KeyGen（FIPS 203 Alg.16） · cube-ntt
    // 单 launch 全链；中间态仅 GM/UB；k=3 η1=2。
    // 分段见 *_phase.hpp / Run() 内「——」条；禁 GATE/SoftSync/Host mid-sync。

    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t subBlockID = static_cast<int32_t>(AscendC::GetSubBlockIdx());

    // -------- Phase0：AIV0 prep（d=dz[0:32]）；AIC/AIV1 空转 --------
    if (!AIC && subBlockID == 0) {
        kg_prep_phase::KgPrepPhaseBody(dz, a_hat, s_in, e_in, rho, prf_ws, src_ws, x_ws, len_ws,
                                       shake_tiling);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    // —— 全核 SyncAll：prep 与 compute / 双 AIV 汇合点 ——
    AscendC::SyncAll();

    // -------- Phase1+：cube-ntt + DotEncode（写出 ek/dk_pke）--------
    kg_compute_phase::KgComputePhaseBody(ek_out, dk_out, a_hat, s_in, e_in, rho, s_ntt, e_ntt, t_hat,
                                         gammas, ws_ntt, tiling);

    // -------- Tail：H(ek)+z(from input)+拼 dk_kem --------
    if (!AIC && subBlockID == 0) {
        AscendC::PipeBarrier<PIPE_ALL>();
        kem_tail_device::KemTailRun(ek_out, dk_out, dz, h_out, z_out, dk_kem_out);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
}
