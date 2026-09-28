#pragma once

/** ML-DSA-87 signature packing sizes (FIPS 204). */
#include <cstdint>

namespace f204_pack_sig {

constexpr int kN = 256;
constexpr int kK = 8;
constexpr int kL = 7;
constexpr int32_t kQ = 8380417;
constexpr int32_t kGamma1 = 1 << 19;
constexpr int32_t kGamma2 = (kQ - 1) / 32;
constexpr int kOmega = 75;
constexpr int kCtildeBytes = 64;
constexpr int kPolyzPackedBytes = 640;   // γ1=2^19
constexpr int kPolyw1PackedBytes = 128;  // γ2=(q-1)/32
constexpr int kPolyhPackedBytes = kOmega + kK; // 83
constexpr int kSigBytes = kCtildeBytes + kL * kPolyzPackedBytes + kPolyhPackedBytes; // 4627

} // namespace f204_pack_sig
