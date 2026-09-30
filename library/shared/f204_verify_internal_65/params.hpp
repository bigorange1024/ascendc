#pragma once

/** ML-DSA-65 Verify_internal Host I/O sizes (FIPS 204 Alg.8). */
#include <cstdint>

namespace f204_verify_internal_65 {

constexpr int kN = 256;
constexpr int kK = 6;
constexpr int kL = 5;
constexpr int kPkBytes = 1952;
constexpr int kSigBytes = 3309;
constexpr int kCtildeBytes = 48;

} // namespace f204_verify_internal_65
