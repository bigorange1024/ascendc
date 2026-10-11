/**
 * @file sha256_mb.hpp
 * @brief SHA-256 multi-buffer（L 路独立消息同步压缩；类 AVX2 lane 并行）。
 *
 * 实现为栈上 SoA：每轮对 L 个 lane 同步更新。不依赖 AscendC 矢量 API，
 * 以便在 SIM 上公平对照「算法级 multi-buffer」本身；若慢于 N×标量则 kill。
 */
#pragma once

#include "sha256_scalar.hpp"

namespace Sha2Kernel {

template <uint32_t L>
__aicore__ inline void Sha256MbCompress(uint32_t state[8][L], const uint8_t blocks[L][64])
{
    const uint32_t K[64] = {
        0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU, 0x59f111f1U, 0x923f82a4U,
        0xab1c5ed5U, 0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU,
        0x9bdc06a7U, 0xc19bf174U, 0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU, 0x2de92c6fU,
        0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU, 0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
        0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U, 0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU,
        0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U, 0xa2bfe8a1U, 0xa81a664bU,
        0xc24b8b70U, 0xc76c51a3U, 0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U, 0x19a4c116U,
        0x1e376c08U, 0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
        0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U, 0x90befffaU, 0xa4506cebU, 0xbef9a3f7U,
        0xc67178f2U};

    uint32_t w[64][L];
    for (uint32_t lane = 0; lane < L; ++lane) {
        for (uint32_t i = 0; i < 16U; ++i) {
            w[i][lane] = LoadBe32(blocks[lane] + i * 4U);
        }
    }
    for (uint32_t i = 16U; i < 64U; ++i) {
        for (uint32_t lane = 0; lane < L; ++lane) {
            w[i][lane] = sigma1_32(w[i - 2U][lane]) + w[i - 7U][lane] + sigma0_32(w[i - 15U][lane]) +
                         w[i - 16U][lane];
        }
    }

    uint32_t a[L], b[L], c[L], d[L], e[L], f[L], g[L], h[L];
    for (uint32_t lane = 0; lane < L; ++lane) {
        a[lane] = state[0][lane];
        b[lane] = state[1][lane];
        c[lane] = state[2][lane];
        d[lane] = state[3][lane];
        e[lane] = state[4][lane];
        f[lane] = state[5][lane];
        g[lane] = state[6][lane];
        h[lane] = state[7][lane];
    }

    for (uint32_t t = 0; t < 64U; ++t) {
        for (uint32_t lane = 0; lane < L; ++lane) {
            const uint32_t T1 =
                h[lane] + Sigma1_32(e[lane]) + Ch32(e[lane], f[lane], g[lane]) + K[t] + w[t][lane];
            const uint32_t T2 = Sigma0_32(a[lane]) + Maj32(a[lane], b[lane], c[lane]);
            h[lane] = g[lane];
            g[lane] = f[lane];
            f[lane] = e[lane];
            e[lane] = d[lane] + T1;
            d[lane] = c[lane];
            c[lane] = b[lane];
            b[lane] = a[lane];
            a[lane] = T1 + T2;
        }
    }

    for (uint32_t lane = 0; lane < L; ++lane) {
        state[0][lane] += a[lane];
        state[1][lane] += b[lane];
        state[2][lane] += c[lane];
        state[3][lane] += d[lane];
        state[4][lane] += e[lane];
        state[5][lane] += f[lane];
        state[6][lane] += g[lane];
        state[7][lane] += h[lane];
    }
}

/**
 * 批 OneShot：要求每条消息长度相同（短消息，填充后块数相同）。
 * 仅支持「填充后恰好 1 块」的短消息（len < 56），以便 L 路同步单次 Compress。
 */
template <uint32_t L>
__aicore__ inline uint32_t Sha256MbOneShotShort(uint8_t out[L][32], const uint8_t *const msgs[L],
                                                uint32_t msgLen)
{
    if (msgLen >= 56U) {
        return 0U;
    }
    uint32_t state[8][L];
    uint8_t blocks[L][64];
    for (uint32_t lane = 0; lane < L; ++lane) {
        uint32_t iv[8];
        Sha256Iv(iv);
        for (uint32_t i = 0; i < 8U; ++i) {
            state[i][lane] = iv[i];
        }
        for (uint32_t i = 0; i < 64U; ++i) {
            blocks[lane][i] = 0;
        }
        for (uint32_t i = 0; i < msgLen; ++i) {
            blocks[lane][i] = msgs[lane][i];
        }
        blocks[lane][msgLen] = 0x80U;
        const uint64_t bits = static_cast<uint64_t>(msgLen) * 8U;
        blocks[lane][56] = static_cast<uint8_t>((bits >> 56) & 0xffU);
        blocks[lane][57] = static_cast<uint8_t>((bits >> 48) & 0xffU);
        blocks[lane][58] = static_cast<uint8_t>((bits >> 40) & 0xffU);
        blocks[lane][59] = static_cast<uint8_t>((bits >> 32) & 0xffU);
        blocks[lane][60] = static_cast<uint8_t>((bits >> 24) & 0xffU);
        blocks[lane][61] = static_cast<uint8_t>((bits >> 16) & 0xffU);
        blocks[lane][62] = static_cast<uint8_t>((bits >> 8) & 0xffU);
        blocks[lane][63] = static_cast<uint8_t>(bits & 0xffU);
    }
    Sha256MbCompress<L>(state, blocks);
    for (uint32_t lane = 0; lane < L; ++lane) {
        for (uint32_t i = 0; i < 8U; ++i) {
            StoreBe32(out[lane] + i * 4U, state[i][lane]);
        }
    }
    return 1U;
}

}  // namespace Sha2Kernel
