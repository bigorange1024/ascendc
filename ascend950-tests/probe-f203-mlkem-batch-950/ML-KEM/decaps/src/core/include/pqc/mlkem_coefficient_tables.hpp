/**
 * ML-KEM 系数表 / 常量（NTT 根、编解码表等）。
 */
#pragma once
#include "keccak_single_tables.hpp"
#include <array>
#include <cstdint>
namespace pqc_mlkem_coeff {
constexpr int kStageWords = 640; // 256 gather-in, 256 restore, 128 twiddles
constexpr int kNttWords = 14 * kStageWords;
constexpr int kBaseOffset = kNttWords;
constexpr int kKeccakOffset = kBaseOffset + 640;
constexpr int kWords = kKeccakOffset + 38 * 64;
inline std::array<int32_t, kWords> tables() {
    std::array<int32_t, kWords> out{};
    auto root = [](int n) {
        int reversed = 0;
        for (int bit = 0; bit < 7; ++bit) {
            reversed = (reversed << 1) | (n & 1);
            n >>= 1;
        }
        int value = 1;
        for (int i = 0; i < reversed; ++i)
            value = value * 17 % 3329;
        return value * 2285 % 3329;
    };
    for (int inverse = 0; inverse < 2; ++inverse) {
        int z = inverse ? 127 : 1;
        for (int stage = 0; stage < 7; ++stage) {
            const int len = inverse ? (2 << stage) : (128 >> stage);
            auto* p = out.data() + (inverse * 7 + stage) * kStageWords;
            int pair = 0;
            for (int start = 0; start < 256; start += 2 * len) {
                const int twiddle = root(z);
                z += inverse ? -1 : 1;
                for (int j = 0; j < len; ++j, ++pair) {
                    const int a = start + j, b = a + len;
                    p[pair] = a * 4;
                    p[128 + pair] = b * 4;
                    p[256 + a] = pair * 4;
                    p[256 + b] = (128 + pair) * 4;
                    p[512 + pair] = twiddle;
                }
            }
        }
    }
    for (int i = 0; i < 128; ++i) {
        out[kBaseOffset + i] = 8 * i;
        out[kBaseOffset + 128 + i] = 8 * i + 4;
        out[kBaseOffset + 256 + 2 * i] = 4 * i;
        out[kBaseOffset + 257 + 2 * i] = 4 * (128 + i);
        int reversed = 0, n = i / 2;
        for (int bit = 0; bit < 7; ++bit) {
            reversed = (reversed << 1) | (n & 1);
            n >>= 1;
        }
        int value = 1;
        for (int j = 0; j < reversed + 1; ++j)
            value = value * 17 % 3329;
        value = value * 2285 % 3329;
        out[kBaseOffset + 512 + i] = (i & 1) ? (3329 - value) % 3329 : value;
    }
    const auto keccak = pqc_keccak_tables::single();
    for (std::size_t i = 0; i < keccak.size(); ++i)
        out[kKeccakOffset + i] = keccak[i];
    return out;
}
} // namespace pqc_mlkem_coeff
