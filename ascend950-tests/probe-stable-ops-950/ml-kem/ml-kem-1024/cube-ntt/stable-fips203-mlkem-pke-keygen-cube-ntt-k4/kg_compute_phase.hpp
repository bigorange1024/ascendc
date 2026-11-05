/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/kg_compute_phase.hpp
 * 角色：ML-KEM-1024 pke-keygen · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * KG16 · Phase1+ compute 体（NTT(ŝ/ê) → Â∘ŝ̂+ê̂ → ByteEncode）
 *
 * 设备内串级（禁 GATE 4/8；阶段间 SyncAll 在 Wait 环外）：
 *   cube-ntt(ŝ) → SyncAll → cube-ntt(ê) → SyncAll → DotEncode(AIV0)
 * CrossCore 仅 cube-ntt 复用 flag 1/2/3（与 EN16 同形）。
 */
#ifndef KG_COMPUTE_PHASE_HPP
#define KG_COMPUTE_PHASE_HPP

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
