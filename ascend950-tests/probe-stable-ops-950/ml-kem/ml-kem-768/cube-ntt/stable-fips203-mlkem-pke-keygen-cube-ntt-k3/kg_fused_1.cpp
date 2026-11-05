/**
 * KG16 · kg_fused_1：单 Host launch 融合核（Alg.13 K-PKE.KeyGen）
 *
 * 设备流（对齐 EN16；禁 GATE 4/8；禁 SoftSync；禁 Host mid-sync 中间态）：
 *   Phase0 AIV0: G(d)→ρ‖σ；SampleNTT Â；CBD ŝ/ê；AIC/AIV1 空转
 *   ALL: SyncAll()
 *   Phase1+: cube-ntt(ŝ)→cube-ntt(ê)→Â∘ŝ̂+ê̂→ByteEncode → ek_pke‖dk_pke
 *
 * Host 仅 H2D d[32]|LUT，D2H ek_pke|dk_pke；禁止导出 Â/ŝ/ê/t̂；禁设备 Derand SEED_D。
 */
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-keygen-cube-ntt-k3/kg_fused_1.cpp
 * 角色：ML-KEM-768 PKE KeyGen（FIPS 203 Alg.13） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "kg_prep_phase.hpp"
#include "kg_compute_phase.hpp"

/**
 * 单 MIX 融合入口（PKE.KeyGen 全设备路径）。
 * @param d      [in]  d[32]（FIPS 203 Alg.13 随机性；非 SEED_D uint32）
 * @param ek/dk  [out] ek_pke[1184] / dk_pke[1152]
 */
extern "C" __global__ __aicore__ void kg_fused_1(
    GM_ADDR ek_out, GM_ADDR dk_out, GM_ADDR a_hat, GM_ADDR s_in, GM_ADDR e_in, GM_ADDR rho,
    GM_ADDR s_ntt, GM_ADDR e_ntt, GM_ADDR t_hat, GM_ADDR gammas, GM_ADDR ws_ntt, GM_ADDR d,
    GM_ADDR prf_ws, GM_ADDR src_ws, GM_ADDR x_ws, GM_ADDR len_ws, GM_ADDR shake_tiling,
    TilingData tiling)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // 【注释补强 · 核入口分段】ML-KEM-768 PKE KeyGen（FIPS 203 Alg.13） · cube-ntt
    // 单 launch 全链；中间态仅 GM/UB；k=3 η1=2。
    // 分段见 *_phase.hpp / Run() 内「——」条；禁 GATE/SoftSync/Host mid-sync。

    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t subBlockID = static_cast<int32_t>(AscendC::GetSubBlockIdx());

    // -------- Phase0：AIV0 prep；AIC/AIV1 空转 --------
    if (!AIC && subBlockID == 0) {
        kg_prep_phase::KgPrepPhaseBody(d, a_hat, s_in, e_in, rho, prf_ws, src_ws, x_ws, len_ws,
                                       shake_tiling);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    // —— 全核 SyncAll：prep 与 compute / 双 AIV 汇合点 ——
    AscendC::SyncAll();

    kg_compute_phase::KgComputePhaseBody(ek_out, dk_out, a_hat, s_in, e_in, rho, s_ntt, e_ntt, t_hat,
                                         gammas, ws_ntt, tiling);
}
