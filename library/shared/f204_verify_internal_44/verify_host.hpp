#pragma once

/**
 * @file verify_host.hpp
 * @brief FIPS 204 Verify_internal（Alg.8）Host 孪生 API · ML-DSA-44。
 *
 * **不含 Alg.3**：调用方传入已构造的 M'（prelen=0）与 pk/σ。
 * 返回 0=accept，非 0=reject（对齐 pqcrystals）。
 *
 * 参数挂靠 C-DSA44-*（γ₁=2¹⁷、γ₂=(q−1)/88、ω=80、ĉ=32）；
 * 禁改 f204_verify_internal / _65 冒充本参数组。
 */

#include "f204_verify_internal_44/params.hpp"

#include <cstddef>
#include <cstdint>

extern "C" int pqcrystals_ml_dsa_44_host_verify_internal(
    const uint8_t *sig, size_t siglen, const uint8_t *m, size_t mlen, const uint8_t *pre,
    size_t prelen, const uint8_t *pk);

namespace f204_verify_internal_44 {

inline int verify_internal(const uint8_t sig[kSigBytes], const uint8_t *mp, size_t mplen,
                           const uint8_t pk[kPkBytes])
{
    return pqcrystals_ml_dsa_44_host_verify_internal(sig, kSigBytes, mp, mplen, nullptr, 0, pk);
}

} // namespace f204_verify_internal_44
