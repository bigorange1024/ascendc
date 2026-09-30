#pragma once

/** ML-DSA-44 Verify_internal Host I/O sizes (FIPS 204 Alg.8)。与 87/65 分立。 */
#include <cstdint>

namespace f204_verify_internal_44 {

constexpr int kN = 256;
constexpr int kK = 4;
constexpr int kL = 4;
constexpr int kPkBytes = 1312;
constexpr int kSigBytes = 2420;
constexpr int kCtildeBytes = 32;

} // namespace f204_verify_internal_44
