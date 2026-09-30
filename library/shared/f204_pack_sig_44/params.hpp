#pragma once
/** ML-DSA-44 signature packing（FIPS 204）。与 f204_pack_sig（87）/ _65 分立。 */
#include <cstdint>
namespace f204_pack_sig_44 {
constexpr int kN = 256;
constexpr int kK = 4;
constexpr int kL = 4;
constexpr int32_t kQ = 8380417;
constexpr int32_t kGamma1 = 1 << 17;
constexpr int32_t kGamma2 = (kQ - 1) / 88; // 95232
constexpr int kOmega = 80;
constexpr int kCtildeBytes = 32;
constexpr int kPolyzPackedBytes = 576;
constexpr int kPolyw1PackedBytes = 192;
constexpr int kPolyhPackedBytes = kOmega + kK; // 84
constexpr int kSigBytes = kCtildeBytes + kL * kPolyzPackedBytes + kPolyhPackedBytes; // 2420
constexpr int kW1Max = 43;
} // namespace f204_pack_sig_44
