#pragma once
#include "f204_sign_internal_44/params.hpp"
#include <cstddef>
#include <cstdint>
extern "C" int pqcrystals_ml_dsa_44_host_signature_internal(
    uint8_t *sig_out, size_t *siglen_out, const uint8_t *m, size_t mlen, const uint8_t *pre,
    size_t prelen, const uint8_t rnd_in[32], const uint8_t *sk_in);
namespace f204_sign_internal_44 {
inline int sign_internal(uint8_t sig[kSigBytes], size_t *siglen, const uint8_t *mp, size_t mplen,
                         const uint8_t rnd[kRndBytes], const uint8_t sk[kSkBytes])
{
    return pqcrystals_ml_dsa_44_host_signature_internal(sig, siglen, mp, mplen, nullptr, 0, rnd, sk);
}
} // namespace f204_sign_internal_44
