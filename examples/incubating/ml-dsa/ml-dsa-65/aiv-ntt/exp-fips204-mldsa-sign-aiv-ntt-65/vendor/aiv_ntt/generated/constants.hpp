// ML-DSA-only constants extracted from thirdparty/aiv-ntt.
#pragma once
#include <cstdint>
namespace single_ntt {
inline constexpr int kDsaPlaneWords = 1024;
inline constexpr int kDsaMapWords = 8 * 256; // 2048
inline constexpr int kDsaRootWords = 3 * kDsaPlaneWords; // 3072
}
