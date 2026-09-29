#pragma once

/** ML-DSA-87 Verify_internal Host I/O sizes (FIPS 204 Alg.8). */
#include <cstdint>

namespace f204_verify_internal {

constexpr int kN = 256;
constexpr int kK = 8;
constexpr int kL = 7;
constexpr int kPkBytes = 2592;
constexpr int kSigBytes = 4627;
constexpr int kCtildeBytes = 64;

} // namespace f204_verify_internal
