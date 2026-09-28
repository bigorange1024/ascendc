#pragma once

/**
 * @file sign_host.hpp
 * @brief FIPS 204 Sign_internal（Alg.7）Host 孪生 API。
 *
 * S2 wave1：实现由探针 vendor `signature_internal` 提供（与 KeyGen Host 同模式）；
 * **不含 Alg.2**：调用方传入已构造的 M' 与 rnd[32]。
 */

#include "f204_sign_internal/params.hpp"

#include <cstddef>
#include <cstdint>

extern "C" int pqcrystals_ml_dsa_87_host_signature_internal(
    uint8_t *sig_out, size_t *siglen_out, const uint8_t *m, size_t mlen, const uint8_t *pre,
    size_t prelen, const uint8_t rnd_in[32], const uint8_t *sk_in);

namespace f204_sign_internal {

inline int sign_internal(uint8_t sig[kSigBytes], size_t *siglen, const uint8_t *mp, size_t mplen,
                         const uint8_t rnd[kRndBytes], const uint8_t sk[kSkBytes])
{
    return pqcrystals_ml_dsa_87_host_signature_internal(sig, siglen, mp, mplen, nullptr, 0, rnd, sk);
}

} // namespace f204_sign_internal
