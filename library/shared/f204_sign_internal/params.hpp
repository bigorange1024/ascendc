#pragma once

/** ML-DSA-87 Sign_internal Host I/O sizes (FIPS 204 Alg.7). */
#include <cstdint>

namespace f204_sign_internal {

constexpr int kN = 256;
constexpr int kK = 8;
constexpr int kL = 7;
constexpr int kSeedBytes = 32;
constexpr int kRndBytes = 32;
constexpr int kCtildeBytes = 64;
constexpr int kSkBytes = 4896;
constexpr int kPkBytes = 2592;
constexpr int kSigBytes = 4627; // CTILDE + L*640 + hint

} // namespace f204_sign_internal
