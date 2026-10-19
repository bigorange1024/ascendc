/**
 * @file slh_oneshot_shake_mb.hpp
 * @brief P2b：L 路短消息 SHAKE256 OneShot（栈上 SoA 置换）。
 *
 * 假设 inlen < rate（本探针 msg=64 < 136），每消息一次 pad+Permute。
 * 对照：L×SlhOneShot::Shake256 / L×PermuteFast。
 */
#pragma once

#include "keccak_f1600_mb.hpp"
#include "slh_oneshot_shake.hpp"

#include <cstdint>

namespace SlhOneShotMb {

constexpr uint32_t kRate = SlhOneShot::kRate;

template <uint32_t L>
__aicore__ inline void Shake256Mb(uint8_t out[L][32], uint32_t outlen, const uint8_t *const ins[L],
                                  const uint32_t inlens[L])
{
    uint64_t a[25][L];
    for (int i = 0; i < 25; ++i) {
        for (uint32_t lane = 0; lane < L; ++lane) {
            a[i][lane] = 0;
        }
    }
    for (uint32_t lane = 0; lane < L; ++lane) {
        const uint32_t inlen = inlens[lane];
        const uint8_t *in = ins[lane];
        /* 短消息：无满 rate 块 */
        uint64_t tmp[25];
        for (int i = 0; i < 25; ++i) {
            tmp[i] = 0;
        }
        SlhOneShot::XorBytes(tmp, in, inlen);
        tmp[inlen / 8U] ^= static_cast<uint64_t>(0x1fU) << ((inlen % 8U) * 8U);
        const uint32_t padPos = kRate - 1U;
        tmp[padPos / 8U] ^= static_cast<uint64_t>(0x80U) << ((padPos % 8U) * 8U);
        for (int i = 0; i < 25; ++i) {
            a[i][lane] = tmp[i];
        }
    }
    KeccakF1600Kernel::PermuteFastMb<L>(a);
    for (uint32_t lane = 0; lane < L; ++lane) {
        uint64_t tmp[25];
        for (int i = 0; i < 25; ++i) {
            tmp[i] = a[i][lane];
        }
        SlhOneShot::StoreOut(out[lane], tmp, 0, outlen);
    }
}

}  // namespace SlhOneShotMb
