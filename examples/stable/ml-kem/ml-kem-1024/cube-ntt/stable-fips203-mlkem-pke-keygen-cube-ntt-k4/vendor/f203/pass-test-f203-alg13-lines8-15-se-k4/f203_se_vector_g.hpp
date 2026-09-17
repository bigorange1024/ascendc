/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/vendor/f203/pass-test-f203-alg13-lines8-15-se-k4/f203_se_vector_g.hpp
 * 角色：ML-KEM-1024 pke-keygen · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * @file f203_se_vector_g.hpp
 * @brief Phase G：SEED_D → σ（与 Alg.7 / KeyGen 同式，一次 G 派生 ρ‖σ）。
 */
#pragma once

#include "f203_alg7_g.hpp"

#include <cstdint>

namespace F203SeVector {

constexpr uint32_t K = 4U;

/** SEED_D → σ；内部与 Â 路径共用 F203Alg7::BuildRhoSigmaFromSeedD（一次 Derand + SHA3-512）。 */
__aicore__ inline void BuildSigmaFromSeedD(uint32_t seed_d, uint8_t sigma[32])
{
    uint8_t rho_unused[32];
    F203Alg7::BuildRhoSigmaFromSeedD(seed_d, rho_unused, sigma);
}

}  // namespace F203SeVector
