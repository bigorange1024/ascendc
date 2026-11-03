/**
 * SHA3 Cube 布局常量（lane / tile 映射）。
 */
#pragma once
#include <cstdint>
#if defined(__NPU_ARCH__)
#define PQC_SHA3_LAYOUT_AICORE __aicore__
#else
#define PQC_SHA3_LAYOUT_AICORE
#endif
namespace ascend_pqc {
namespace sha3 {
// 3510: A is Nz [K/32][M/16][16][32]; B is Zn [K/32][N/16][16][32].
struct CubeLoadPlan {
    uint32_t mBlocks, kBlocks, nBlocks;
    PQC_SHA3_LAYOUT_AICORE constexpr explicit CubeLoadPlan(uint32_t mapping,
                                                           uint32_t tileGroups = 1)
        : mBlocks(4 * tileGroups), kBlocks(mapping == 2 ? 2 : 1), nBlocks(mapping == 2 ? 2 : 4) {}
    PQC_SHA3_LAYOUT_AICORE constexpr CubeLoadPlan(uint32_t m, uint32_t k, uint32_t n)
        : mBlocks(m / 16), kBlocks(k / 32), nBlocks(n / 16) {}
    // One 32x32 INT8 square per instruction. Explicit byte offsets avoid
    // architecture-dependent inter-repeat srcStride units (512 vs 1024 B).
    PQC_SHA3_LAYOUT_AICORE constexpr uint32_t BSourceOffset(uint32_t panel, uint32_t kb) const {
        return (panel * kBlocks + kb) * 1024;
    }
    PQC_SHA3_LAYOUT_AICORE constexpr uint32_t BDestinationOffset(uint32_t panel,
                                                                 uint32_t kb) const {
        return kb * nBlocks * 512 + panel * 1024;
    }
};
} // namespace sha3
} // namespace ascend_pqc
#undef PQC_SHA3_LAYOUT_AICORE
