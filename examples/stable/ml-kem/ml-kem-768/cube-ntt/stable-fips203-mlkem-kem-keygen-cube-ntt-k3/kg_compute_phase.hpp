/**
 * KG16 · Phase1+ compute 体（NTT(ŝ/ê) → Â∘ŝ̂+ê̂ → ByteEncode）
 *
 * 设备内串级（禁 GATE 4/8；阶段间 SyncAll 在 Wait 环外）：
 *   cube-ntt(ŝ) → SyncAll → cube-ntt(ê) → SyncAll → DotEncode(AIV0)
 * CrossCore 仅 cube-ntt 复用 flag 1/2/3（与 EN16 同形）。
 */
#ifndef KG_COMPUTE_PHASE_HPP
#define KG_COMPUTE_PHASE_HPP

/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k3/kg_compute_phase.hpp
 * 角色：ML-KEM-768 KEM KeyGen（FIPS 203 Alg.16） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "kg_mmad_phase.hpp"
#include "kg_aiv_bodies.hpp"

namespace kg_compute_phase {

/**
 * L2 体：须已由 Phase0+SyncAll 写好 Â/ŝ/ê/ρ；本函数内 AIC/双 AIV 均进入。
 * @param ekOut/dkOut 最终输出
 * @param aHat/sIn/eIn/rho 设备中间（ŝ/ê 时域）
 * @param sNtt/eNtt/tHat 设备 workspace
 * @param gammas/wsNtt Host 预喂 LUT/ws
 */
__aicore__ inline void KgComputePhaseBody(GM_ADDR ekOut, GM_ADDR dkOut, GM_ADDR aHat, GM_ADDR sIn,
                                          GM_ADDR eIn, GM_ADDR rho, GM_ADDR sNtt, GM_ADDR eNtt,
                                          GM_ADDR tHat, GM_ADDR gammas, GM_ADDR wsNtt,
                                          TilingData tiling)
{
    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t subBlockID = static_cast<int32_t>(AscendC::GetSubBlockIdx());

    // -------- Phase NTT(ŝ) --------
    kg_mmad_phase::RunCannNttPhase(sNtt, sIn, wsNtt, tiling);
    AscendC::SyncAll();

    // -------- Phase NTT(ê) --------
    kg_mmad_phase::RunCannNttPhase(eNtt, eIn, wsNtt, tiling);
    AscendC::SyncAll();

    // -------- Phase Â∘ŝ̂+ê̂ + ByteEncode（仅 AIV0）--------
    if (!AIC && subBlockID == 0) {
        kg_aiv_bodies::KgDotEncodeImpl(ekOut, dkOut, aHat, sNtt, eNtt, gammas, rho, tHat);
    }
}

} // namespace kg_compute_phase

#endif
