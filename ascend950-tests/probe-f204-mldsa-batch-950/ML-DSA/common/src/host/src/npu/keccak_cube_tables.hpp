/**
 * Keccak/SHAKE 设备侧辅助（批处理路径复用）。
 *
 * 为矩阵采样、噪声 PRF、DSA 哈希等提供置换/海绵原语；可含单条、双掩码、向量流水实现。
 * 本文件是算子积木，不单独 launch；由 matrix_batch / noise / flow 等核调用。
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include "pqc/sha3_tiling.hpp"
namespace ascend_pqc {
namespace sha3 {
// Shared column sums retain dynamic A and the existing continuous publisher.
// N48 loads two complete N32 panels; columns 35..63 are zero.
template <unsigned N>
inline std::array<int8_t, 32 * N> ThetaWeightsSharedDense() {
    static_assert(N == 32 || N == 48 || N == 64, "shared theta shape");
    std::array<int8_t, 32 * N> w{};
    constexpr unsigned aBase = N == 32 ? 15 : 25, bBase = N == 32 ? 20 : 30;
    for (unsigned x = 0; x < 5; ++x) {
        for (unsigned y = 0; y < 2; ++y)
            w[(x + 5 * y) * N + aBase + x] = 1;
        for (unsigned y = 2; y < 5; ++y)
            w[(x + 5 * y) * N + bBase + x] = 1;
    }
    for (unsigned lane = 0; lane < 25; ++lane) {
        const unsigned x = lane % 5, y = lane / 5, dest = y + 5 * ((2 * x + 3 * y) % 5);
        if constexpr (N == 32) {
            const unsigned column = 3 * (dest / 5) + (dest % 5) / 2;
            w[lane * N + column] = 1U << ((dest % 5) % 2);
        } else {
            w[lane * N + dest] = 1;
            const unsigned left = (x + 4) % 5;
            w[left * N + dest] = 1;
            w[(left + 5) * N + dest] = 1;
        }
    }
    return w;
}
template <unsigned N>
inline std::array<int8_t, 32 * ((N + 31) / 32) * 32> ThetaWeightsSharedB1() {
    const auto dense = ThetaWeightsSharedDense<N>();
    std::array<int8_t, 32 * ((N + 31) / 32) * 32> panels{};
    for (unsigned k = 0; k < 32; ++k)
        for (unsigned col = 0; col < N; ++col)
            panels[(col / 32) * 1024 + k * 32 + col % 32] = dense[k * N + col];
    return panels;
}
// Four radix-4 state slots. Each of the four expanded planes adds at most
// three values in [0,85], so the exact accumulator fits unsigned byte output.
// Pi is part of the output-column numbering; rho and z-1 remain VF gathers.
inline std::array<int8_t, 4096> ThetaWeightsR4Expanded() {
    std::array<int8_t, 4096> w{};
    for (unsigned lane = 0; lane < 25; ++lane) {
        const unsigned x = lane % 5, y = lane / 5, dest = y + 5 * ((2 * x + 3 * y) % 5);
        const unsigned left = (x + 4) % 5, right = (x + 1) % 5;
        w[lane * 128 + dest] = 1;
        for (unsigned t = 0; t < 2; ++t)
            w[(left + 5 * t) * 128 + dest] = 1;
        for (unsigned t = 2; t < 5; ++t)
            w[(left + 5 * t) * 128 + 32 + dest] = 1;
        for (unsigned t = 0; t < 3; ++t)
            w[(right + 5 * t) * 128 + 64 + dest] = 1;
        for (unsigned t = 3; t < 5; ++t)
            w[(right + 5 * t) * 128 + 96 + dest] = 1;
    }
    return w;
}
inline std::array<int8_t, 4096> ThetaWeightsR4ExpandedB1() {
    const auto dense = ThetaWeightsR4Expanded();
    std::array<int8_t, 4096> native{};
    for (unsigned row = 0; row < 32; ++row)
        for (unsigned column = 0; column < 128; ++column)
            native[(column / 32) * 1024 + row * 32 + column % 32] = dense[row * 128 + column];
    return native;
}
inline std::array<int8_t, 2048> ThetaWeights(unsigned mapping) {
    std::array<int8_t, 2048> w{};
    const unsigned n = mapping == 2 ? 32 : 64;
    for (unsigned j = 0; j < 25; ++j) {
        w[j * n + j] = 1;
        for (unsigned t = 0; t < 5; ++t) {
            w[((j % 5 + 4) % 5 + 5 * t) * n + j] = 1;
            const unsigned row = (j % 5 + 1) % 5 + 5 * t;
            w[mapping == 2 ? (32 + row) * n + j : row * n + 32 + j] = 1;
        }
    }
    return w;
}
// B1 panels for LoadDataWithTranspose: each N=32 panel contains K rows.
inline std::array<int8_t, 2048> ThetaWeightsB1(unsigned mapping) {
    const auto nd = ThetaWeights(mapping);
    std::array<int8_t, 2048> native{};
    const unsigned k = mapping == 2 ? 64 : 32, n = mapping == 2 ? 32 : 64;
    for (unsigned i = 0; i < k; ++i)
        for (unsigned j = 0; j < n; ++j)
            native[(j / 32) * k * 32 + i * 32 + j % 32] = nd[i * n + j];
    return native;
}
// Immutable tables are uploaded once per context, then copied by DMA on each
// core. Thousands of scalar UB initialization stores are outside the hot path.
inline std::array<int8_t, CubeConstantsBytes>
ThetaKernelConstants(unsigned mapping, bool packedVector = false, unsigned thetaMode = 0) {
    std::array<int8_t, CubeConstantsBytes> bytes{};
    auto weights = ThetaWeightsB1(mapping);
    {
        std::array<int8_t, 2048> compact{};
        // Pad B to N32 for the INT8 transpose loader. MMAD consumes its first
        // N16 fractal; all five column sums fit and each digit is <=5.
        for (unsigned x = 0; x < 5; ++x)
            for (unsigned y = 0; y < 5; ++y)
                compact[(x + 5 * y) * 32 + x] = 1;
        std::memcpy(bytes.data() + CubeCompactWeightsOffset, compact.data(), compact.size());
    }
    std::memcpy(bytes.data(), weights.data(), weights.size());
    std::array<uint32_t, 52 * 64> indices{};
    const uint32_t n = mapping == 2 ? 32 : 64;
    for (uint32_t j = 0; j < 25; ++j)
        for (uint32_t z = 0; z < 64; ++z) {
            if (packedVector)
                indices[j * 64 + z] = (z + 64 - Rho[j]) % 64;
            else {
                const uint32_t dest = j / 5 + 5 * ((2 * (j % 5) + 3 * (j / 5)) % 5);
                indices[dest * 64 + z] = ((z + 64 - Rho[j]) % 64) * n + j;
                indices[(25 + dest) * 64 + z] = ((z + 63 - Rho[j]) % 64) * n + 32 + j;
            }
        }
    for (uint32_t z = 0; z < 64; ++z) {
        if (packedVector)
            indices[25 * 64 + z] = (z + 63) % 64;
        indices[50 * 64 + z] = z * 8;
        indices[51 * 64 + z] = ((z + 1) % 64) * 8;
    }
    std::memcpy(bytes.data() + 2048, indices.data(), sizeof(indices));
    std::array<uint32_t, 24 * 64> constants{};
    for (uint32_t r = 0; r < 24; ++r)
        for (uint32_t z = 0; z < 64; ++z)
            constants[r * 64 + z] = ((RoundConstants[r] >> z) & 1) ? 0x59U : 0;
    std::memcpy(bytes.data() + 15360, constants.data(), sizeof(constants));
    // Column-major Fixpipe leaves each lane's 64 z slices contiguous. Keep
    // tables for M64/M128/M256 so context reuse can change the tile size.
    for (uint32_t shape = 0; shape < 3; ++shape) {
        auto column = indices;
        const uint32_t m = 64U << shape;
        for (uint32_t j = 0; j < 50; ++j)
            for (uint32_t z = 0; z < 64; ++z) {
                const uint32_t index = indices[j * 64 + z];
                column[j * 64 + z] = (index % n) * m + index / n;
            }
        std::memcpy(bytes.data() + CubeColumnIndexOffset + shape * CubeIndexBytes,
                    column.data(),
                    sizeof(column));
        std::array<uint16_t, 52 * 128> half{};
        for (uint32_t j = 0; j < 50; ++j)
            for (uint32_t z = 0; z < 128; ++z) {
                // Load the low halfword of an exact INT32 result. The parity mask
                // uses bits <=6; no quantization, rounding or saturation occurs.
                half[j * 128 + z] = 2 * (column[j * 64 + z % 64] + (z / 64) * 64);
            }
        for (uint32_t z = 0; z < 128; ++z) {
            half[50 * 128 + z] = z * 16;
            half[51 * 128 + z] = ((z / 64) * 64 + (z + 1) % 64) * 16;
        }
        std::memcpy(
            bytes.data() + CubeHalfIndexOffset + shape * CubeIndexBytes, half.data(), sizeof(half));
    }
    std::array<uint16_t, 24 * 128> halfRc{};
    for (uint32_t r = 0; r < 24; ++r)
        for (uint32_t z = 0; z < 128; ++z)
            halfRc[r * 128 + z] = ((RoundConstants[r] >> (z % 64)) & 1) ? 0x59U : 0;
    std::memcpy(bytes.data() + CubeHalfRcOffset, halfRc.data(), sizeof(halfRc));
    for (uint32_t shape = 0; shape < 3; ++shape) {
        const uint32_t m = 64U << shape, vl = shape ? 128 : 64, wordBytes = shape ? 2 : 4;
        std::array<uint32_t, 76 * 64> full{};
        std::array<uint16_t, 76 * 128> half{};
        auto set = [&](uint32_t row, uint32_t z, uint32_t value) {
            if (shape)
                half[row * vl + z] = value;
            else
                full[row * vl + z] = value;
        };
        for (uint32_t z = 0; z < vl; ++z) {
            set(25, z, z * (32 / wordBytes));
            for (uint32_t lane = 0; lane < 25; ++lane) {
                const uint32_t dst = lane / 5 + 5 * ((2 * (lane % 5) + 3 * (lane / 5)) % 5);
                const uint32_t rz = (z / 64) * 64 + (z + 64 - Rho[lane]) % 64;
                set(dst, z, rz * (32 / wordBytes) + lane / wordBytes);
                const uint32_t cm = thetaMode == 2 ? vl : m,
                               scale = thetaMode == 2 ? 1 : (shape ? 2 : 1);
                set(26 + dst, z, (((lane % 5 + 4) % 5) * cm + rz) * scale);
                set(51 + dst,
                    z,
                    (((lane % 5 + 1) % 5) * cm + (rz / 64) * 64 + (rz + 63) % 64) * scale);
            }
        }
        std::memcpy(bytes.data() + CubeCompactIndexOffset + shape * CubeCompactIndexBytes,
                    shape ? static_cast<const void*>(half.data())
                          : static_cast<const void*>(full.data()),
                    CubeCompactIndexBytes);
    }
    std::array<uint8_t, CubeByteIndexBytes> byteIndices{};
    for (uint32_t j = 0; j < 25; ++j)
        for (uint32_t z = 0; z < 256; ++z) {
            const uint32_t dest = j / 5 + 5 * ((2 * (j % 5) + 3 * (j / 5)) % 5);
            byteIndices[dest * 256 + z] = (z / 64) * 64 + (z + 64 - Rho[j]) % 64;
            byteIndices[(25 + dest) * 256 + z] = (z / 64) * 64 + (z + 63 - Rho[j]) % 64;
        }
    for (uint32_t z = 0; z < 256; ++z)
        byteIndices[50 * 256 + z] = z;
    std::memcpy(bytes.data() + CubeByteIndexOffset, byteIndices.data(), byteIndices.size());
    std::array<uint8_t, 24 * 256> byteRc{};
    for (uint32_t r = 0; r < 24; ++r)
        for (uint32_t z = 0; z < 256; ++z)
            byteRc[r * 256 + z] = ((RoundConstants[r] >> (z % 64)) & 1) ? 0xff : 0;
    std::memcpy(bytes.data() + CubeByteRcOffset, byteRc.data(), byteRc.size());
    const auto r4Weights = ThetaWeightsR4ExpandedB1();
    std::memcpy(bytes.data() + CubeR4WeightsOffset, r4Weights.data(), r4Weights.size());
    // W^T in 3510 L0A NZ: K32 makes each 16-row block contiguous.
    std::array<int8_t, 4096> wt{};
    for (uint32_t panel = 0; panel < 4; ++panel)
        for (uint32_t k = 0; k < 32; ++k)
            for (uint32_t col = 0; col < 32; ++col)
                wt[(panel * 32 + col) * 32 + k] = r4Weights[panel * 1024 + k * 32 + col];
    std::memcpy(bytes.data() + CubeTR4WeightsOffset, wt.data(), wt.size());
    const auto shared48 = ThetaWeightsSharedB1<48>();
    const auto shared32 = ThetaWeightsSharedB1<32>();
    std::memcpy(bytes.data() + CubeShared48WeightsOffset, shared48.data(), shared48.size());
    std::memcpy(bytes.data() + CubeShared32WeightsOffset, shared32.data(), shared32.size());
    return bytes;
}
} // namespace sha3
} // namespace ascend_pqc
