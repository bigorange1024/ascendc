/**
 * Cube int8 Host 运行时包装（实验 / 可选路径）。
 *
 * 非 950 批吞吐 KPI 主路径；保留供条件编译实验。
 */
#pragma once
#include "pqc/cube_small_tiling.hpp"
#include "mldsa_cube_tables.hpp"
#include "aclrtlaunch_cube_int8_ntt.h"
#include <acl/acl.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace pqc_cube_int8 {
constexpr int kQ = 8380417;
constexpr int kN = 256;
constexpr int kK = 3 * kN;
constexpr size_t kPlaneBytes = size_t(kK) * kN;

inline std::array<int32_t, 3> Digits(int32_t value) {
    if (value > kQ / 2)
        value -= kQ;
    std::array<int32_t, 3> digits{};
    for (int digit = 0; digit < 2; ++digit) {
        digits[digit] = ((value + 128) % 256 + 256) % 256 - 128;
        value = (value - digits[digit]) / 256;
    }
    digits[2] = value;
    return digits;
}

// Public weights are constructed once per slot initialization, outside API
// timing. Layout matches cube_int8_ntt and the standalone integer probe:
// [inverse][output plane][N64 panel][K32][N16][16 N][32 K].
inline std::vector<int8_t> Weights() {
    std::vector<int8_t> weights(6 * kPlaneBytes);
    for (int inverse = 0; inverse < 2; ++inverse) {
        std::vector<int32_t> matrix(size_t(kN) * kN);
        for (int input = 0; input < kN; ++input) {
            std::array<int32_t, kN> basis{};
            basis[input] = 1;
            ascend_pqc::cube::Transform(basis, inverse != 0);
            for (int output = 0; output < kN; ++output)
                matrix[size_t(input) * kN + output] = basis[output];
        }
        for (int panel = 0; panel < kN / 64; ++panel)
            for (int kb = 0; kb < kK / 32; ++kb)
                for (int nb = 0; nb < 4; ++nb)
                    for (int ni = 0; ni < 16; ++ni)
                        for (int ki = 0; ki < 32; ++ki) {
                            const int concatenated = kb * 32 + ki;
                            const int input = concatenated % kN;
                            const int digit = concatenated / kN;
                            const int output = panel * 64 + nb * 16 + ni;
                            const int32_t scaled = ascend_pqc::cube::Canonical(
                                int64_t(matrix[size_t(input) * kN + output]) *
                                (int64_t(1) << (8 * digit)));
                            const auto digits = Digits(scaled);
                            const size_t offset =
                                ((((size_t(panel) * (kK / 32) + kb) * 4 + nb) * 16 + ni) * 32 + ki);
                            for (int plane = 0; plane < 3; ++plane)
                                weights[size_t(inverse * 3 + plane) * kPlaneBytes + offset] =
                                    static_cast<int8_t>(digits[plane]);
                        }
    }
    return weights;
}

struct Runtime {
    void *scratch = nullptr, *weights = nullptr;
    PqcCubeSmallTiling* tiling = nullptr;
    size_t scratchBytes = 0;
    int capacity = 0;

    void Free() {
        if (scratch)
            (void) aclrtMemset(scratch, scratchBytes, 0, scratchBytes);
        for (void* buffer : {scratch, weights})
            if (buffer)
                (void) aclrtFree(buffer);
        if (tiling)
            (void) aclrtFreeHost(tiling);
        *this = Runtime{};
    }

    aclError Init(int count, int groups, int tile) {
        if (count < 1 || groups < 1 || (tile != 32 && tile != 64) || scratch || weights || tiling)
            return ACL_ERROR_INVALID_PARAM;
        const auto publicWeights = Weights();
        groups = std::min(groups, (count + tile - 1) / tile);
        aclError error = aclrtMallocHost(reinterpret_cast<void**>(&tiling), sizeof(*tiling));
        if (error != ACL_ERROR_NONE) {
            Free();
            return error;
        }
        *tiling = {uint32_t(count), uint32_t(groups), uint32_t(tile), kQ, kN, 3, 2, 0, 4, 1, 0, 0};
        capacity = count;
        scratchBytes = size_t(groups) * 256;
        error = aclrtMalloc(&scratch, scratchBytes, ACL_MEM_MALLOC_NORMAL_ONLY);
        if (error != ACL_ERROR_NONE) {
            Free();
            return error;
        }
        error = aclrtMalloc(&weights, publicWeights.size(), ACL_MEM_MALLOC_NORMAL_ONLY);
        if (error != ACL_ERROR_NONE) {
            Free();
            return error;
        }
        error = aclrtMemcpy(weights,
                            publicWeights.size(),
                            publicWeights.data(),
                            publicWeights.size(),
                            ACL_MEMCPY_HOST_TO_DEVICE);
        if (error != ACL_ERROR_NONE) {
            Free();
            return error;
        }
        return ACL_ERROR_NONE;
    }

    // The KeyGen stage boundary holds ordinary canonical residues. The inverse
    // weights already include 1/256; the device also adds S2 and Power2Round.
    aclError Transform(aclrtStream stream,
                       void* input,
                       void* output,
                       int count,
                       int columns,
                       int rows,
                       bool compactRows) {
        if (!tiling || !scratch || !weights || !input || !output || count < 1 || count > capacity ||
            columns < 1 || columns > 7 || rows < 1 || rows > 8 || count % rows)
            return ACL_ERROR_INVALID_PARAM;
        tiling->count = uint32_t(count);
        tiling->layout = 2;
        tiling->columns = uint32_t(columns);
        tiling->digits = 4;
        tiling->inverse = 1;
        tiling->rows = uint32_t(rows);
        tiling->bufferDigits = compactRows ? 16U : 0U;
        return ACLRT_LAUNCH_KERNEL(cube_int8_ntt)(
            tiling->groups, stream, input, output, scratch, weights, tiling);
    }

    // The mixed kernel clears its secret UB/L1/L0A/L0C intermediates and its
    // public address exchange before completion, as in the small-Cube path.
    aclError Erase(aclrtStream stream) {
        (void) stream;
        return ACL_ERROR_NONE;
    }
};
} // namespace pqc_cube_int8
