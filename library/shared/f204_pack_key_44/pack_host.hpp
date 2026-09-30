#pragma once

/**
 * @file pack_host.hpp
 * @brief ML-DSA-44 pk/sk bit-pack / unpack（Host）。
 * 对齐 pqcrystals-dilithium Dilithium2 packing.c / polyeta|t0|t1_pack。
 */

#include "f204_pack_key_44/params.hpp"

#include <cstdint>
#include <cstring>

namespace f204_pack_key_44 {

inline void polyeta_pack(uint8_t r[kPolyEtaPackedBytes], const int32_t a[kN])
{
    for (int i = 0; i < kN / 8; ++i) {
        uint8_t t[8];
        for (int j = 0; j < 8; ++j) {
            t[j] = static_cast<uint8_t>(kEta - a[8 * i + j]);
        }
        r[3 * i + 0] = static_cast<uint8_t>((t[0] >> 0) | (t[1] << 3) | (t[2] << 6));
        r[3 * i + 1] =
            static_cast<uint8_t>((t[2] >> 2) | (t[3] << 1) | (t[4] << 4) | (t[5] << 7));
        r[3 * i + 2] = static_cast<uint8_t>((t[5] >> 1) | (t[6] << 2) | (t[7] << 5));
    }
}

inline void polyeta_unpack(int32_t r[kN], const uint8_t a[kPolyEtaPackedBytes])
{
    for (int i = 0; i < kN / 8; ++i) {
        r[8 * i + 0] = (a[3 * i + 0] >> 0) & 7;
        r[8 * i + 1] = (a[3 * i + 0] >> 3) & 7;
        r[8 * i + 2] = ((a[3 * i + 0] >> 6) | (a[3 * i + 1] << 2)) & 7;
        r[8 * i + 3] = (a[3 * i + 1] >> 1) & 7;
        r[8 * i + 4] = (a[3 * i + 1] >> 4) & 7;
        r[8 * i + 5] = ((a[3 * i + 1] >> 7) | (a[3 * i + 2] << 1)) & 7;
        r[8 * i + 6] = (a[3 * i + 2] >> 2) & 7;
        r[8 * i + 7] = (a[3 * i + 2] >> 5) & 7;
        for (int j = 0; j < 8; ++j) {
            r[8 * i + j] = kEta - r[8 * i + j];
        }
    }
}

inline void polyt1_pack(uint8_t r[kPolyT1PackedBytes], const int32_t a[kN])
{
    for (int i = 0; i < kN / 4; ++i) {
        r[5 * i + 0] = static_cast<uint8_t>(a[4 * i + 0] >> 0);
        r[5 * i + 1] = static_cast<uint8_t>((a[4 * i + 0] >> 8) | (a[4 * i + 1] << 2));
        r[5 * i + 2] = static_cast<uint8_t>((a[4 * i + 1] >> 6) | (a[4 * i + 2] << 4));
        r[5 * i + 3] = static_cast<uint8_t>((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 6));
        r[5 * i + 4] = static_cast<uint8_t>(a[4 * i + 3] >> 2);
    }
}

inline void polyt1_unpack(int32_t r[kN], const uint8_t a[kPolyT1PackedBytes])
{
    for (int i = 0; i < kN / 4; ++i) {
        r[4 * i + 0] = ((a[5 * i + 0] >> 0) | (static_cast<uint32_t>(a[5 * i + 1]) << 8)) & 0x3FF;
        r[4 * i + 1] = ((a[5 * i + 1] >> 2) | (static_cast<uint32_t>(a[5 * i + 2]) << 6)) & 0x3FF;
        r[4 * i + 2] = ((a[5 * i + 2] >> 4) | (static_cast<uint32_t>(a[5 * i + 3]) << 4)) & 0x3FF;
        r[4 * i + 3] = ((a[5 * i + 3] >> 6) | (static_cast<uint32_t>(a[5 * i + 4]) << 2)) & 0x3FF;
    }
}

inline void polyt0_pack(uint8_t r[kPolyT0PackedBytes], const int32_t a[kN])
{
    const uint32_t half = 1u << (kD - 1);
    for (int i = 0; i < kN / 8; ++i) {
        uint32_t t[8];
        for (int j = 0; j < 8; ++j) {
            t[j] = half - static_cast<uint32_t>(a[8 * i + j]);
        }
        r[13 * i + 0] = static_cast<uint8_t>(t[0]);
        r[13 * i + 1] = static_cast<uint8_t>(t[0] >> 8);
        r[13 * i + 1] |= static_cast<uint8_t>(t[1] << 5);
        r[13 * i + 2] = static_cast<uint8_t>(t[1] >> 3);
        r[13 * i + 3] = static_cast<uint8_t>(t[1] >> 11);
        r[13 * i + 3] |= static_cast<uint8_t>(t[2] << 2);
        r[13 * i + 4] = static_cast<uint8_t>(t[2] >> 6);
        r[13 * i + 4] |= static_cast<uint8_t>(t[3] << 7);
        r[13 * i + 5] = static_cast<uint8_t>(t[3] >> 1);
        r[13 * i + 6] = static_cast<uint8_t>(t[3] >> 9);
        r[13 * i + 6] |= static_cast<uint8_t>(t[4] << 4);
        r[13 * i + 7] = static_cast<uint8_t>(t[4] >> 4);
        r[13 * i + 8] = static_cast<uint8_t>(t[4] >> 12);
        r[13 * i + 8] |= static_cast<uint8_t>(t[5] << 1);
        r[13 * i + 9] = static_cast<uint8_t>(t[5] >> 7);
        r[13 * i + 9] |= static_cast<uint8_t>(t[6] << 6);
        r[13 * i + 10] = static_cast<uint8_t>(t[6] >> 2);
        r[13 * i + 11] = static_cast<uint8_t>(t[6] >> 10);
        r[13 * i + 11] |= static_cast<uint8_t>(t[7] << 3);
        r[13 * i + 12] = static_cast<uint8_t>(t[7] >> 5);
    }
}

inline void polyt0_unpack(int32_t r[kN], const uint8_t a[kPolyT0PackedBytes])
{
    const int32_t half = 1 << (kD - 1);
    for (int i = 0; i < kN / 8; ++i) {
        r[8 * i + 0] = a[13 * i + 0];
        r[8 * i + 0] |= static_cast<int32_t>(a[13 * i + 1]) << 8;
        r[8 * i + 0] &= 0x1FFF;

        r[8 * i + 1] = a[13 * i + 1] >> 5;
        r[8 * i + 1] |= static_cast<int32_t>(a[13 * i + 2]) << 3;
        r[8 * i + 1] |= static_cast<int32_t>(a[13 * i + 3]) << 11;
        r[8 * i + 1] &= 0x1FFF;

        r[8 * i + 2] = a[13 * i + 3] >> 2;
        r[8 * i + 2] |= static_cast<int32_t>(a[13 * i + 4]) << 6;
        r[8 * i + 2] &= 0x1FFF;

        r[8 * i + 3] = a[13 * i + 4] >> 7;
        r[8 * i + 3] |= static_cast<int32_t>(a[13 * i + 5]) << 1;
        r[8 * i + 3] |= static_cast<int32_t>(a[13 * i + 6]) << 9;
        r[8 * i + 3] &= 0x1FFF;

        r[8 * i + 4] = a[13 * i + 6] >> 4;
        r[8 * i + 4] |= static_cast<int32_t>(a[13 * i + 7]) << 4;
        r[8 * i + 4] |= static_cast<int32_t>(a[13 * i + 8]) << 12;
        r[8 * i + 4] &= 0x1FFF;

        r[8 * i + 5] = a[13 * i + 8] >> 1;
        r[8 * i + 5] |= static_cast<int32_t>(a[13 * i + 9]) << 7;
        r[8 * i + 5] &= 0x1FFF;

        r[8 * i + 6] = a[13 * i + 9] >> 6;
        r[8 * i + 6] |= static_cast<int32_t>(a[13 * i + 10]) << 2;
        r[8 * i + 6] |= static_cast<int32_t>(a[13 * i + 11]) << 10;
        r[8 * i + 6] &= 0x1FFF;

        r[8 * i + 7] = a[13 * i + 11] >> 3;
        r[8 * i + 7] |= static_cast<int32_t>(a[13 * i + 12]) << 5;
        r[8 * i + 7] &= 0x1FFF;

        for (int j = 0; j < 8; ++j) {
            r[8 * i + j] = half - r[8 * i + j];
        }
    }
}

/** pk = (ρ ‖ t1_0 ‖ … ‖ t1_{k-1}) */
inline void pack_pk(uint8_t pk[kPublicKeyBytes], const uint8_t rho[kSeedBytes],
                    const int32_t t1[kK][kN])
{
    std::memcpy(pk, rho, kSeedBytes);
    uint8_t *p = pk + kSeedBytes;
    for (int i = 0; i < kK; ++i) {
        polyt1_pack(p + i * kPolyT1PackedBytes, t1[i]);
    }
}

inline void unpack_pk(uint8_t rho[kSeedBytes], int32_t t1[kK][kN], const uint8_t pk[kPublicKeyBytes])
{
    std::memcpy(rho, pk, kSeedBytes);
    const uint8_t *p = pk + kSeedBytes;
    for (int i = 0; i < kK; ++i) {
        polyt1_unpack(t1[i], p + i * kPolyT1PackedBytes);
    }
}

/** sk = (ρ ‖ key ‖ tr ‖ s1 ‖ s2 ‖ t0) — 与 pqcrystals pack_sk 字段序一致 */
inline void pack_sk(uint8_t sk[kSecretKeyBytes], const uint8_t rho[kSeedBytes],
                    const uint8_t key[kSeedBytes], const uint8_t tr[kTrBytes],
                    const int32_t s1[kL][kN], const int32_t s2[kK][kN], const int32_t t0[kK][kN])
{
    uint8_t *p = sk;
    std::memcpy(p, rho, kSeedBytes);
    p += kSeedBytes;
    std::memcpy(p, key, kSeedBytes);
    p += kSeedBytes;
    std::memcpy(p, tr, kTrBytes);
    p += kTrBytes;
    for (int i = 0; i < kL; ++i) {
        polyeta_pack(p + i * kPolyEtaPackedBytes, s1[i]);
    }
    p += kL * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        polyeta_pack(p + i * kPolyEtaPackedBytes, s2[i]);
    }
    p += kK * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        polyt0_pack(p + i * kPolyT0PackedBytes, t0[i]);
    }
}

inline void unpack_sk(uint8_t rho[kSeedBytes], uint8_t key[kSeedBytes], uint8_t tr[kTrBytes],
                      int32_t s1[kL][kN], int32_t s2[kK][kN], int32_t t0[kK][kN],
                      const uint8_t sk[kSecretKeyBytes])
{
    const uint8_t *p = sk;
    std::memcpy(rho, p, kSeedBytes);
    p += kSeedBytes;
    std::memcpy(key, p, kSeedBytes);
    p += kSeedBytes;
    std::memcpy(tr, p, kTrBytes);
    p += kTrBytes;
    for (int i = 0; i < kL; ++i) {
        polyeta_unpack(s1[i], p + i * kPolyEtaPackedBytes);
    }
    p += kL * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        polyeta_unpack(s2[i], p + i * kPolyEtaPackedBytes);
    }
    p += kK * kPolyEtaPackedBytes;
    for (int i = 0; i < kK; ++i) {
        polyt0_unpack(t0[i], p + i * kPolyT0PackedBytes);
    }
}

} // namespace f204_pack_key_44
