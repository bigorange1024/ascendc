/**
 * @file keccak_f1600_mb.hpp
 * @brief Keccak-f[1600] multi-buffer（L 路独立状态同步置换；算法级 SoA）。
 *
 * 栈上 SoA：`a[25][L]`；每轮对 L 个 lane 同步 Theta/RhoPi/Chi/Iota。
 * 不依赖 AscendC 矢量 API，便于 SIM/NPU 公平对照「L×PermuteFast」。
 * P2b：若慢于串行 L×PermuteFast 则 kill（同 SHA2 MB 纪律）。
 */
#pragma once

#include "keccak_f1600.h"

namespace KeccakF1600Kernel {

template <uint32_t L>
__aicore__ inline void PermuteFastMb(uint64_t a[25][L])
{
    for (int round = 0; round < 24; ++round) {
        uint64_t c0[L], c1[L], c2[L], c3[L], c4[L];
        uint64_t d0[L], d1[L], d2[L], d3[L], d4[L];
        for (uint32_t lane = 0; lane < L; ++lane) {
            c0[lane] = a[0][lane] ^ a[5][lane] ^ a[10][lane] ^ a[15][lane] ^ a[20][lane];
            c1[lane] = a[1][lane] ^ a[6][lane] ^ a[11][lane] ^ a[16][lane] ^ a[21][lane];
            c2[lane] = a[2][lane] ^ a[7][lane] ^ a[12][lane] ^ a[17][lane] ^ a[22][lane];
            c3[lane] = a[3][lane] ^ a[8][lane] ^ a[13][lane] ^ a[18][lane] ^ a[23][lane];
            c4[lane] = a[4][lane] ^ a[9][lane] ^ a[14][lane] ^ a[19][lane] ^ a[24][lane];
            d0[lane] = c4[lane] ^ Rotl1(c1[lane]);
            d1[lane] = c0[lane] ^ Rotl1(c2[lane]);
            d2[lane] = c1[lane] ^ Rotl1(c3[lane]);
            d3[lane] = c2[lane] ^ Rotl1(c4[lane]);
            d4[lane] = c3[lane] ^ Rotl1(c0[lane]);
        }
        for (uint32_t lane = 0; lane < L; ++lane) {
            a[0][lane] ^= d0[lane];
            a[1][lane] ^= d1[lane];
            a[2][lane] ^= d2[lane];
            a[3][lane] ^= d3[lane];
            a[4][lane] ^= d4[lane];
            a[5][lane] ^= d0[lane];
            a[6][lane] ^= d1[lane];
            a[7][lane] ^= d2[lane];
            a[8][lane] ^= d3[lane];
            a[9][lane] ^= d4[lane];
            a[10][lane] ^= d0[lane];
            a[11][lane] ^= d1[lane];
            a[12][lane] ^= d2[lane];
            a[13][lane] ^= d3[lane];
            a[14][lane] ^= d4[lane];
            a[15][lane] ^= d0[lane];
            a[16][lane] ^= d1[lane];
            a[17][lane] ^= d2[lane];
            a[18][lane] ^= d3[lane];
            a[19][lane] ^= d4[lane];
            a[20][lane] ^= d0[lane];
            a[21][lane] ^= d1[lane];
            a[22][lane] ^= d2[lane];
            a[23][lane] ^= d3[lane];
            a[24][lane] ^= d4[lane];
        }

        uint64_t b0[L], b1[L], b2[L], b3[L], b4[L];
        uint64_t b5[L], b6[L], b7[L], b8[L], b9[L];
        uint64_t b10[L], b11[L], b12[L], b13[L], b14[L];
        uint64_t b15[L], b16[L], b17[L], b18[L], b19[L];
        uint64_t b20[L], b21[L], b22[L], b23[L], b24[L];
        for (uint32_t lane = 0; lane < L; ++lane) {
            b0[lane] = a[0][lane];
            b10[lane] = Rotl64(a[1][lane], 1);
            b20[lane] = Rotl64(a[2][lane], 62);
            b5[lane] = Rotl64(a[3][lane], 28);
            b15[lane] = Rotl64(a[4][lane], 27);
            b16[lane] = Rotl64(a[5][lane], 36);
            b1[lane] = Rotl64(a[6][lane], 44);
            b11[lane] = Rotl64(a[7][lane], 6);
            b21[lane] = Rotl64(a[8][lane], 55);
            b6[lane] = Rotl64(a[9][lane], 20);
            b7[lane] = Rotl64(a[10][lane], 3);
            b17[lane] = Rotl64(a[11][lane], 10);
            b2[lane] = Rotl64(a[12][lane], 43);
            b12[lane] = Rotl64(a[13][lane], 25);
            b22[lane] = Rotl64(a[14][lane], 39);
            b23[lane] = Rotl64(a[15][lane], 41);
            b8[lane] = Rotl64(a[16][lane], 45);
            b18[lane] = Rotl64(a[17][lane], 15);
            b3[lane] = Rotl64(a[18][lane], 21);
            b13[lane] = Rotl64(a[19][lane], 8);
            b14[lane] = Rotl64(a[20][lane], 18);
            b24[lane] = Rotl64(a[21][lane], 2);
            b9[lane] = Rotl64(a[22][lane], 61);
            b19[lane] = Rotl64(a[23][lane], 56);
            b4[lane] = Rotl64(a[24][lane], 14);
        }
        for (uint32_t lane = 0; lane < L; ++lane) {
            a[0][lane] = b0[lane] ^ b2[lane] ^ (b1[lane] & b2[lane]);
            a[1][lane] = b1[lane] ^ b3[lane] ^ (b2[lane] & b3[lane]);
            a[2][lane] = b2[lane] ^ b4[lane] ^ (b3[lane] & b4[lane]);
            a[3][lane] = b3[lane] ^ b0[lane] ^ (b4[lane] & b0[lane]);
            a[4][lane] = b4[lane] ^ b1[lane] ^ (b0[lane] & b1[lane]);
            a[5][lane] = b5[lane] ^ b7[lane] ^ (b6[lane] & b7[lane]);
            a[6][lane] = b6[lane] ^ b8[lane] ^ (b7[lane] & b8[lane]);
            a[7][lane] = b7[lane] ^ b9[lane] ^ (b8[lane] & b9[lane]);
            a[8][lane] = b8[lane] ^ b5[lane] ^ (b9[lane] & b5[lane]);
            a[9][lane] = b9[lane] ^ b6[lane] ^ (b5[lane] & b6[lane]);
            a[10][lane] = b10[lane] ^ b12[lane] ^ (b11[lane] & b12[lane]);
            a[11][lane] = b11[lane] ^ b13[lane] ^ (b12[lane] & b13[lane]);
            a[12][lane] = b12[lane] ^ b14[lane] ^ (b13[lane] & b14[lane]);
            a[13][lane] = b13[lane] ^ b10[lane] ^ (b14[lane] & b10[lane]);
            a[14][lane] = b14[lane] ^ b11[lane] ^ (b10[lane] & b11[lane]);
            a[15][lane] = b15[lane] ^ b17[lane] ^ (b16[lane] & b17[lane]);
            a[16][lane] = b16[lane] ^ b18[lane] ^ (b17[lane] & b18[lane]);
            a[17][lane] = b17[lane] ^ b19[lane] ^ (b18[lane] & b19[lane]);
            a[18][lane] = b18[lane] ^ b15[lane] ^ (b19[lane] & b15[lane]);
            a[19][lane] = b19[lane] ^ b16[lane] ^ (b15[lane] & b16[lane]);
            a[20][lane] = b20[lane] ^ b22[lane] ^ (b21[lane] & b22[lane]);
            a[21][lane] = b21[lane] ^ b23[lane] ^ (b22[lane] & b23[lane]);
            a[22][lane] = b22[lane] ^ b24[lane] ^ (b23[lane] & b24[lane]);
            a[23][lane] = b23[lane] ^ b20[lane] ^ (b24[lane] & b20[lane]);
            a[24][lane] = b24[lane] ^ b21[lane] ^ (b20[lane] & b21[lane]);
            a[0][lane] ^= RC[round];
        }
    }
}

}  // namespace KeccakF1600Kernel
