/**
 * @file params.hpp
 * @brief ML-DSA-65 cube-ntt KeyGen 设备参数（无 aiv-ntt 表；η=4）。
 */
#pragma once
#include <cstdint>
namespace mldsa65_cube {
constexpr int kN = 256;
constexpr int kQ = 8380417;
constexpr int kD = 13;
constexpr int kK = 6;
constexpr int kL = 5;
constexpr int kEta = 4;
constexpr int kSeedBytes = 32;
constexpr int kCrhBytes = 64;
constexpr int kTrBytes = 64;
constexpr int kPolyEtaPackedBytes = 128;
constexpr int kPolyT1PackedBytes = 320;
constexpr int kPolyT0PackedBytes = 416;
constexpr int kPublicKeyBytes = kSeedBytes + kK * kPolyT1PackedBytes; // 1952
constexpr int kSecretKeyBytes = 2 * kSeedBytes + kTrBytes + kL * kPolyEtaPackedBytes +
                                kK * kPolyEtaPackedBytes + kK * kPolyT0PackedBytes; // 4032
/** MULTI_INST：pk/sk DataCopy 落盘对齐（标量 __gm__ uint8 写后 Host 可能读到 0）。 */
constexpr int kPublicKeyBytesAligned = (kPublicKeyBytes + 31) & ~31; // 1952
constexpr int kSecretKeyBytesAligned = (kSecretKeyBytes + 31) & ~31; // 4032
constexpr int32_t kQinv = 58728449;
constexpr int kCubeBatch = 16;

constexpr int kWsS1 = 0;
constexpr int kWsS2 = kWsS1 + kL * kN;
constexpr int kWsT = kWsS2 + kK * kN;
constexpr int kWsT0 = kWsT + kK * kN;
constexpr int kWsS1Hat = kWsT0 + kK * kN;
constexpr int kWsAcc = kWsS1Hat + kL * kN;
constexpr int kWsPolyWords = kWsAcc + kK * kN;
constexpr int kWsRhoOff = kWsPolyWords * 4;
constexpr int kWsRhoPrimeOff = kWsRhoOff + 32;
constexpr int kWsKeyOff = kWsRhoPrimeOff + 64;
constexpr int kWorkspaceBytes = kWsKeyOff + 32 + 8192;
} // namespace mldsa65_cube
