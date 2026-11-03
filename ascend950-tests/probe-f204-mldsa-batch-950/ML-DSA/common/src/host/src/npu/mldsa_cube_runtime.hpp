/**
 * ML-DSA 批处理设备/Host 组件（950）。
 * 隶属跨请求 batch 吞吐路线；勿与 910 aiv-ntt-shard 混读。
 */
#ifndef ASCEND_PQC_MLDSA_CUBE_RUNTIME_HPP
#define ASCEND_PQC_MLDSA_CUBE_RUNTIME_HPP

#include "../../examples/tiling.h"
#include "aclrtlaunch_mldsa_cube_bridge.h"
#include "aclrtlaunch_ntt.h"
#include "mldsa_cube_tables.hpp"
#include "pqc/tiling.hpp"
#include "tiling/platform/platform_ascendc.h"
#include "tiling/tiling_api.h"
#include <acl/acl.h>
#include <algorithm>
#include <string>

struct MldsaCubeRuntime {
    void *input = nullptr, *output = nullptr, *scratch = nullptr;
    void *forward = nullptr, *inverse = nullptr, *cubeTiling = nullptr;
    TilingData* nttTiling = nullptr;
    PqcMldsaCubeBridgeTiling* bridgeTiling = nullptr;
    size_t denseBytes = 0, scratchBytes = 0;
    int capacity = 0, groups = 0, tile = 32;

    void Free() {
        for (void* p : {input, output, scratch, forward, inverse, cubeTiling})
            if (p != nullptr)
                (void) aclrtFree(p);
        if (nttTiling != nullptr)
            (void) aclrtFreeHost(nttTiling);
        if (bridgeTiling != nullptr)
            (void) aclrtFreeHost(bridgeTiling);
        *this = MldsaCubeRuntime{};
    }

    aclError Init(int capacity, int maxGroups, int tileWidth) {
        this->capacity = capacity;
        groups = maxGroups;
        tile = tileWidth;
        denseBytes =
            static_cast<size_t>(capacity) * ascend_pqc::kMldsaMaximumK * 256 * sizeof(int32_t);
        TilingData shape{256,
                         8380417,
                         1753,
                         capacity * ascend_pqc::kMldsaMaximumK,
                         groups,
                         tile,
                         1,
                         256,
                         0,
                         256,
                         256};
        scratchBytes = tiling_fourstep::MakeWorkspaceLayout(shape).totalBytes;
        auto platform = platform_ascendc::PlatformAscendCManager::GetInstance();
        if (platform == nullptr)
            return ACL_ERROR_INVALID_PARAM;
        matmul_tiling::MultiCoreMatmulTiling api(*platform);
        api.SetDim(1);
        api.SetAType(matmul_tiling::TPosition::GM,
                     matmul_tiling::CubeFormat::ND,
                     matmul_tiling::DataType::DT_INT8,
                     false);
        api.SetBType(matmul_tiling::TPosition::GM,
                     matmul_tiling::CubeFormat::ND,
                     matmul_tiling::DataType::DT_INT8,
                     false);
        api.SetCType(matmul_tiling::TPosition::GM,
                     matmul_tiling::CubeFormat::ND,
                     matmul_tiling::DataType::DT_INT32);
        api.SetBias(false);
        api.SetOrgShape(tile, 256, 256);
        api.SetShape(tile, 256, 256);
        api.SetFixSplit(tile, 64, 64);
        api.SetBufferSpace(-1, -1, -1);
        optiling::TCubeTiling data;
        if (api.GetTiling(data) == -1)
            return ACL_ERROR_INVALID_PARAM;
        std::vector<uint8_t> raw(data.GetDataSize());
        data.SaveToBuffer(raw.data(), raw.size());
        const auto fw = ascend_pqc::cube::BuildMatrix(false);
        const auto inv = ascend_pqc::cube::BuildMatrix(true);
        aclError error;
#define PQC_CUBE_TRY(call)                                                                         \
    do {                                                                                           \
        error = (call);                                                                            \
        if (error != ACL_ERROR_NONE)                                                               \
            return error;                                                                          \
    } while (0)
        PQC_CUBE_TRY(aclrtMalloc(&input, denseBytes, ACL_MEM_MALLOC_HUGE_FIRST));
        PQC_CUBE_TRY(aclrtMalloc(&output, denseBytes, ACL_MEM_MALLOC_HUGE_FIRST));
        PQC_CUBE_TRY(aclrtMalloc(&scratch, scratchBytes, ACL_MEM_MALLOC_HUGE_FIRST));
        PQC_CUBE_TRY(aclrtMalloc(&forward, fw.size(), ACL_MEM_MALLOC_HUGE_FIRST));
        PQC_CUBE_TRY(aclrtMalloc(&inverse, inv.size(), ACL_MEM_MALLOC_HUGE_FIRST));
        PQC_CUBE_TRY(aclrtMalloc(&cubeTiling, raw.size(), ACL_MEM_MALLOC_HUGE_FIRST));
        PQC_CUBE_TRY(aclrtMallocHost(reinterpret_cast<void**>(&nttTiling), sizeof(TilingData) * 2));
        PQC_CUBE_TRY(aclrtMallocHost(reinterpret_cast<void**>(&bridgeTiling),
                                     sizeof(PqcMldsaCubeBridgeTiling) * 4));
        PQC_CUBE_TRY(
            aclrtMemcpy(forward, fw.size(), fw.data(), fw.size(), ACL_MEMCPY_HOST_TO_DEVICE));
        PQC_CUBE_TRY(
            aclrtMemcpy(inverse, inv.size(), inv.data(), inv.size(), ACL_MEMCPY_HOST_TO_DEVICE));
        PQC_CUBE_TRY(
            aclrtMemcpy(cubeTiling, raw.size(), raw.data(), raw.size(), ACL_MEMCPY_HOST_TO_DEVICE));
        return ACL_ERROR_NONE;
#undef PQC_CUBE_TRY
    }

    aclError Transform(
        aclrtStream stream, void* workspace, int batch, int k, int l, int aivWorkers, bool invert) {
        const int index = invert ? 1 : 0;
        const int vectorLength = invert ? k : l;
        const int polynomialCount = batch * vectorLength;
        const int usedGroups = std::min(groups, (polynomialCount + tile - 1) / tile);
        nttTiling[index] =
            TilingData{256, 8380417, 1753, polynomialCount, usedGroups, tile, 1, 256, 0, 256, 256};
        for (int op = index * 2; op < index * 2 + 2; ++op)
            bridgeTiling[op] = PqcMldsaCubeBridgeTiling{batch, aivWorkers, k, l, op};
        aclError error = ACLRT_LAUNCH_KERNEL(mldsa_cube_bridge)(
            aivWorkers, stream, workspace, input, &bridgeTiling[index * 2]);
        if (error != ACL_ERROR_NONE)
            return error;
#if defined(PQC_ASCEND_SIM)
        error = aclrtSynchronizeStream(stream);
        if (error != ACL_ERROR_NONE)
            return error;
#endif
        // Only phase1 is used in the dense transform. The remaining matrix
        // and twiddle pointers are valid but are never dereferenced.
        void* matrix = invert ? inverse : forward;
        error = ACLRT_LAUNCH_KERNEL(ntt)(usedGroups,
                                         stream,
                                         input,
                                         output,
                                         scratch,
                                         matrix,
                                         matrix,
                                         matrix,
                                         cubeTiling,
                                         &nttTiling[index]);
        if (error != ACL_ERROR_NONE)
            return error;
#if defined(PQC_ASCEND_SIM)
        error = aclrtSynchronizeStream(stream);
        if (error != ACL_ERROR_NONE)
            return error;
#endif
        return ACLRT_LAUNCH_KERNEL(mldsa_cube_bridge)(
            aivWorkers, stream, workspace, output, &bridgeTiling[index * 2 + 1]);
    }

    aclError Erase(aclrtStream stream, int vectorLength) {
        const size_t usedDenseBytes =
            static_cast<size_t>(capacity) * vectorLength * 256 * sizeof(int32_t);
        const TilingData shape{
            256, 8380417, 1753, capacity * vectorLength, groups, tile, 1, 256, 0, 256, 256};
        const size_t usedScratchBytes = tiling_fourstep::MakeWorkspaceLayout(shape).totalBytes;
        aclError error = aclrtMemsetAsync(input, denseBytes, 0, usedDenseBytes, stream);
        if (error != ACL_ERROR_NONE)
            return error;
        error = aclrtMemsetAsync(output, denseBytes, 0, usedDenseBytes, stream);
        if (error != ACL_ERROR_NONE)
            return error;
        return aclrtMemsetAsync(scratch, scratchBytes, 0, usedScratchBytes, stream);
    }
};
#endif
