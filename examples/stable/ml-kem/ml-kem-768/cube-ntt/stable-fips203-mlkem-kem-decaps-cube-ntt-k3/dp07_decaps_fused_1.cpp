/**
 * @file dp07_decaps_fused_1.cpp
 * @brief DP07 · Alg.18 Decaps 单 Host launch 融合核（cube-ntt）。
 *
 * 设备流（反卡死：SyncAll 仅在 CrossCore Wait 环外；flag∈{1,3}；禁 SoftSync）：
 *   PhaseD: Decrypt(prep→SyncAll→NTT/INTT) → m'
 *   SyncAll（Decrypt CrossCore 与 ReEnc 之间）
 *   PhaseG: AIV0 G(m'‖h)+DecodeEk+SampleNTT+CBD；AIC/AIV1 空转
 *   SyncAll
 *   PhaseE: Encrypt compute → c'
 *   SyncAll
 *   PhaseFO: AIV0 FO(c,c',K',z)→K
 *
 * Host 仅 H2D dk_kem|c|+LUT，D2H K；禁 Host 中途 H/G/FO。
 */
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k3/dp07_decaps_fused_1.cpp
 * 角色：ML-KEM-768 KEM Decaps（FIPS 203 Alg.18） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "dec_phase.hpp"
#include "decaps_g_decode_phase.hpp"
#include "enc_prep_phase.hpp"
#include "enc_compute_phase.hpp"
#include "decaps_fo_tail_phase.hpp"

/**
 * 单 MIX 融合入口（Decaps 全设备路径）。
 * @param K_out     [out] 最终共享秘密 K[32]
 * @param c_prime   [out] 重加密 c'[1088]（诊断可 D2H；非验收必需）
 * @param dk_kem    [in]  dk_kem[2400]
 * @param c_in      [in]  c[1088]
 * @param m_prime   [out/ws] Decrypt→G 中间 m'[32]
 * @param k_prime   [out/ws] G 前半 K'[32]
 * @param dec_ws    Decrypt d09 workspace
 * 其余同 EP07 encrypt 缓冲（rho/r/t_hat/a_hat/y/e1/e2/LUT/scratch）。
 */
extern "C" __global__ __aicore__ void dp07_decaps_fused_1(
    GM_ADDR K_out, GM_ADDR c_prime, GM_ADDR dk_kem, GM_ADDR c_in, GM_ADDR m_prime, GM_ADDR k_prime,
    GM_ADDR dec_ws, GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR rho,
    GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch,
    int32_t k, int32_t n, int32_t q, int32_t nonce0, TilingData tiling)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // 【注释补强 · 核入口分段】ML-KEM-768 KEM Decaps（FIPS 203 Alg.18） · cube-ntt
    // 单 launch 全链；中间态仅 GM/UB；k=3 η1=2。
    // 分段见 *_phase.hpp / Run() 内「——」条；禁 GATE/SoftSync/Host mid-sync。

    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t subBlockID = (int32_t)AscendC::GetSubBlockIdx();

    // -------- PhaseD：Decrypt（AIC+双 AIV）--------
    dp07_dec::DecPhaseBody(m_prime, dk_kem, c_in, dec_ws);
    // Decrypt CrossCore 结束后全局屏障，再开 ReEnc CrossCore（复用 flag 1/3）
    // —— 全核 SyncAll：prep 与 compute / 双 AIV 汇合点 ——
    AscendC::SyncAll();

    // -------- PhaseG：AIV0 G+Decode+Prep；AIC/AIV1 空转 --------
    if (!AIC && subBlockID == 0) {
        decaps_g_decode::DecapsGDecodePhaseBody(dk_kem, m_prime, k_prime, r, rho, t_pub);
        AscendC::PipeBarrier<PIPE_ALL>();
        EncPrepPhaseBody(a_hat, y_out, e1_out, e2_out, rho, r, k, n, q, nonce0);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::SyncAll();

    // -------- PhaseE：Re-Encrypt compute → c'（μ←m'）--------
    enc_compute_phase::EncComputePhaseBody(c_prime, y_out, a_hat, t_pub, gammas, e1_out, e2_out,
                                           m_prime, ws_ntt, ws_intt, scratch, tiling);
    AscendC::SyncAll();

    // -------- PhaseFO：AIV0 选路写 K --------
    if (!AIC && subBlockID == 0) {
        decaps_fo_tail::DecapsFoTailPhaseBody(c_in, c_prime, k_prime, dk_kem, K_out);
    }
}
