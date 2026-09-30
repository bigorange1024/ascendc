#pragma once
/** ML-DSA-65 signature packing（FIPS 204）。与 f204_pack_sig（87）分立。 */
#include <cstdint>
namespace f204_pack_sig_65 {
constexpr int kN = 256;
constexpr int kK = 6;
constexpr int kL = 5;
constexpr int32_t kQ = 8380417;
constexpr int32_t kGamma1 = 1 << 19;
constexpr int32_t kGamma2 = (kQ - 1) / 32;
constexpr int kOmega = 55;
constexpr int kCtildeBytes = 48;
constexpr int kPolyzPackedBytes = 640;
constexpr int kPolyw1PackedBytes = 128;
constexpr int kPolyhPackedBytes = kOmega + kK; // 61
constexpr int kSigBytes = kCtildeBytes + kL * kPolyzPackedBytes + kPolyhPackedBytes; // 3309
} // namespace f204_pack_sig_65
