/**
 * Cube small Host 运行时包装（AIC 小核 launch / 缓冲）。
 *
 * 可选路径：噪声或 Verify Cube bridge；由 PQC_CUBE_SMALL_AVAILABLE 等宏裁剪。
 */
#pragma once
#include "../../kernels/mlkem_device_core.hpp"
#include "aclrtlaunch_cube_small_ntt.h"
#include "mldsa_cube_tables.hpp"
#include "pqc/cube_small_tiling.hpp"
#include "pqc/mlkem_flow_tiling.hpp"
#include <acl/acl.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>
namespace pqc_cube_small {
inline uint16_t HalfInteger(int x) {
    float value = float(x);
    uint32_t raw;
    std::memcpy(&raw, &value, 4);
    if (!x)
        return 0;
    return uint16_t((raw >> 16 & 0x8000) | (((raw >> 23 & 255) - 112) << 10) | (raw >> 13 & 1023));
}
inline std::vector<uint16_t> Weights(int q, int n, bool inverse = false) {
    const int planes = q == 3329 ? 1 : 2;
    std::vector<uint16_t> out(size_t(planes) * n * n);
    for (int input = 0; input < n; ++input) {
        std::array<int32_t, 256> a{};
        a[q == 3329 && n == 128 ? 2 * input : input] = 1;
        if (q == 3329) {
            if (inverse)
                pqc_mlkem_device::intt(a.data());
            else
                pqc_mlkem_device::ntt(a.data());
        } else
            ascend_pqc::cube::Transform(a, inverse);
        for (int output = 0; output < n; ++output) {
            int v = a[q == 3329 && n == 128 ? 2 * output : output];
            if (v > q / 2)
                v -= q;
            if (planes == 1)
                out[input * n + output] = HalfInteger(v);
            else {
                int hi = (v + 2048) >> 12;
                int lo = v - hi * 4096;
                out[input * n + output] = HalfInteger(lo);
                out[size_t(n) * n + input * n + output] = HalfInteger(hi);
            }
        }
    }
    // Additional L0B-native Zn panels for the explicit on-chip backend:
    // [plane][N/64 panel][K/16][4 N blocks][16 N][16 K].
    const size_t denseSize = out.size();
    out.resize(2 * denseSize);
    for (int p = 0; p < planes; ++p)
        for (int panel = 0; panel < n / 64; ++panel)
            for (int kb = 0; kb < n / 16; ++kb)
                for (int nb = 0; nb < 4; ++nb)
                    for (int ni = 0; ni < 16; ++ni)
                        for (int ki = 0; ki < 16; ++ki) {
                            size_t dest =
                                ((((size_t(p) * (n / 64) + panel) * (n / 16) + kb) * 4 + nb) * 16 +
                                 ni) *
                                    16 +
                                ki;
                            out[denseSize + dest] = out[size_t(p) * n * n + (kb * 16 + ki) * n +
                                                        panel * 64 + nb * 16 + ni];
                        }
    return out;
}
struct Runtime {
    void *scratch = nullptr, *weights = nullptr;
    PqcCubeSmallTiling* tiling = nullptr;
    size_t scratchBytes = 0;
    int capacity = 0;
    void Free() {
        if (scratch)
            (void) aclrtMemset(scratch, scratchBytes, 0, scratchBytes);
        for (void* p : {scratch, weights})
            if (p)
                (void) aclrtFree(p);
        if (tiling)
            (void) aclrtFreeHost(tiling);
        *this = Runtime{};
    }
    aclError Init(int count, int groups, int tile, int q, int n = 256) {
        if (count < 1 || groups < 1 || (tile != 32 && tile != 64) || (q != 3329 && q != 8380417) ||
            (n != 256 && !(q == 3329 && n == 128)))
            return ACL_ERROR_INVALID_PARAM;
        capacity = count;
        groups = std::min(groups, (count + tile - 1) / tile);
        auto w = Weights(q, n);
        auto inv = Weights(q, n, true);
        w.insert(w.end(), inv.begin(), inv.end());
        aclError e;
#define SMALL_TRY(call)                                                                            \
    do {                                                                                           \
        e = (call);                                                                                \
        if (e != ACL_ERROR_NONE)                                                                   \
            return e;                                                                              \
    } while (0)
        SMALL_TRY(aclrtMallocHost((void**) &tiling, sizeof(*tiling)));
        *tiling = {uint32_t(count),
                   uint32_t(groups),
                   uint32_t(tile),
                   uint32_t(q),
                   uint32_t(n),
                   uint32_t(q == 3329 ? 1 : 2),
                   0,
                   0,
                   1,
                   0,
                   0,
                   0};
        // Only public peer addresses cross GM; operands and results stay on chip.
        scratchBytes = size_t(groups) * 256;
        SMALL_TRY(aclrtMalloc(&scratch, scratchBytes, ACL_MEM_MALLOC_NORMAL_ONLY));
        SMALL_TRY(aclrtMalloc(&weights, w.size() * 2, ACL_MEM_MALLOC_NORMAL_ONLY));
        SMALL_TRY(
            aclrtMemcpy(weights, w.size() * 2, w.data(), w.size() * 2, ACL_MEMCPY_HOST_TO_DEVICE));
        return ACL_ERROR_NONE;
#undef SMALL_TRY
    }
    aclError Transform(aclrtStream stream,
                       void* in,
                       void* out,
                       int count,
                       int layout = 0,
                       int columns = 0,
                       int digits = 1,
                       bool inverse = false,
                       int rows = 0,
                       bool compactRows = false) {
        if (!tiling || count < 1 || count > capacity || layout < 0 || layout > 3 ||
            (digits != 1 && digits != (tiling->q == 3329 ? 2 : 4)) ||
            ((layout == 1 || layout == 2) && !columns) || (layout == 2 && !rows) ||
            (compactRows && (layout != 2 || tiling->q != 8380417)) ||
            (layout == 3 && (tiling->q != 3329 || tiling->n != 128 || (count & 1))))
            return ACL_ERROR_INVALID_PARAM;
        tiling->count = count;
        tiling->layout = layout;
        tiling->columns = columns;
        tiling->digits = digits;
        tiling->inverse = inverse;
        tiling->rows = rows;
        const char* buffered = std::getenv("PQC_CUBE_NTT_BUFFER_DIGITS");
        tiling->bufferDigits = buffered && std::strcmp(buffered, "1") == 0;
        const char* fusedSum = std::getenv("PQC_CUBE_NTT_FUSED_SUM");
        if (fusedSum && std::strcmp(fusedSum, "1") == 0)
            tiling->bufferDigits |= 2;
        if (compactRows)
            tiling->bufferDigits |= 16;
        const char* fusedReconstruct = std::getenv("PQC_CUBE_NTT_FUSED_RECONSTRUCT");
        if (fusedReconstruct && std::strcmp(fusedReconstruct, "1") == 0)
            tiling->bufferDigits |= 4;
        const char* fusedRound = std::getenv("PQC_CUBE_NTT_FUSED_ROUND");
        if (fusedRound && std::strcmp(fusedRound, "1") == 0)
            tiling->bufferDigits |= 8;
        return ACLRT_LAUNCH_KERNEL(cube_small_ntt)(
            tiling->groups, stream, in, out, scratch, weights, tiling);
    }
    // The mixed kernel erases all secret on-chip buffers and its public GM
    // address exchange before completion; callers retain their ordered hook.
    aclError Erase(aclrtStream stream) {
        (void) stream;
        return ACL_ERROR_NONE;
    }
};
} // namespace pqc_cube_small
