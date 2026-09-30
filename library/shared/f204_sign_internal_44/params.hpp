#pragma once
/** ML-DSA-44 Sign_internal Host I/O sizes（FIPS 204 Alg.7）。与 87/65 分立。 */
#include <cstdint>
namespace f204_sign_internal_44 {
constexpr int kN = 256;
constexpr int kK = 4;
constexpr int kL = 4;
constexpr int kSeedBytes = 32;
constexpr int kRndBytes = 32;
constexpr int kCtildeBytes = 32;
constexpr int kSkBytes = 2560;
constexpr int kPkBytes = 1312;
constexpr int kSigBytes = 2420;
} // namespace f204_sign_internal_44
