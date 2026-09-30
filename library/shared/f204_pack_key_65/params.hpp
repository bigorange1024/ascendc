#pragma once
#include <cstdint>
namespace f204_pack_key_65 {
constexpr int kN=256,kK=6,kL=5,kEta=4,kD=13,kSeedBytes=32,kTrBytes=64;
constexpr int kPolyEtaPackedBytes=128;
constexpr int kPolyT1PackedBytes=320;
constexpr int kPolyT0PackedBytes=416;
constexpr int kPublicKeyBytes=kSeedBytes+kK*kPolyT1PackedBytes; // 1952
constexpr int kSecretKeyBytes=2*kSeedBytes+kTrBytes+kL*kPolyEtaPackedBytes+kK*kPolyEtaPackedBytes+kK*kPolyT0PackedBytes; // 4032
}
