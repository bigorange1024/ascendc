/**
 * ML-DSA 批处理设备/Host 组件（950）。
 * 隶属跨请求 batch 吞吐路线；勿与 910 aiv-ntt-shard 混读。
 */
#pragma once
#include "keccak_cube_tables.hpp"
#include "pqc/sha3_tiling.hpp"
#ifdef PQC_SHA3_SHARED_STANDALONE_LIBS
#include "aclrtlaunch_mldsa_cube_expand_a_merged.h"
#else
#include "aclrtlaunch_mldsa_cube_expand_a.h"
#endif
#ifdef PQC_SHA3_SHARED_KERNELS
#include "aclrtlaunch_mldsa_shared48_expand_a.h"
#include "aclrtlaunch_mldsa_shared32_expand_a.h"
#include "aclrtlaunch_mldsa_shared48_fused_expand_a.h"
#include "aclrtlaunch_mldsa_shared32_fused_expand_a.h"
#endif
#include <acl/acl.h>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

struct MldsaSha3Runtime {
    void *weights = nullptr, *saved = nullptr, *counts = nullptr, *scratch = nullptr;
    PqcSha3Tiling* tiling = nullptr;
    size_t savedBytes = 0, countBytes = 0, scratchBytes = 0;
    int mapping = 2, groups = 1, local = 1, banks = 1;
    uint32_t tileOverride = 0, layout = 2, roundStore = 1, mainBlocks = 5, thetaMode = 0;
    uint32_t resultType = 0, byteVf = 1, sideNotify = 0, unitFlag = 0;
    uint32_t sharedN = 0, sharedFused = 1, pipelineFlags = 0;
    uint64_t launches = 0;
    void Free() {
        for (void* p : {weights, saved, counts, scratch})
            if (p)
                (void) aclrtFree(p);
        if (tiling)
            (void) aclrtFreeHost(tiling);
        *this = MldsaSha3Runtime{};
    }
    aclError Init(int capacity, int coreGroups, int mode, int transfer, int pingpong) {
        try {
            mapping = mode;
            groups = coreGroups;
            local = transfer;
            banks = pingpong ? 2 : 1;
            resultType = mapping == 4 ? 1 : 0;
            if (const char* v = std::getenv("PQC_SHA3_BANKS"))
                banks = std::stoul(v);
            if (banks != 1 && banks != 2 && banks != 4)
                return ACL_ERROR_INVALID_PARAM;
            if (banks == 4 && mapping != 4)
                return ACL_ERROR_INVALID_PARAM;
            if (const char* v = std::getenv("PQC_SHA3_SIDE_NOTIFY"))
                sideNotify = std::stoul(v);
            if (const char* v = std::getenv("PQC_SHA3_UNIT_FLAG"))
                unitFlag = std::stoul(v);
            if (sideNotify > 1 || unitFlag > 1 || (unitFlag && mapping != 4))
                return ACL_ERROR_INVALID_PARAM;
            if (mapping == 4)
                if (const char* v = std::getenv("PQC_SHA3_BYTE_VF")) {
                    const std::string s(v);
                    if (s == "native")
                        byteVf = 1;
                    else if (s == "u32")
                        byteVf = 0;
                    else
                        return ACL_ERROR_INVALID_PARAM;
                }
            if (const char* v = std::getenv("PQC_SHA3_TILE_GROUPS"))
                tileOverride = std::stoul(v);
            if (tileOverride != 0 && tileOverride != 1 && tileOverride != 2 && tileOverride != 4)
                return ACL_ERROR_INVALID_PARAM;
            if (const char* v = std::getenv("PQC_SHA3_RESULT_LAYOUT")) {
                const std::string s(v);
                if (s == "row")
                    layout = 0;
                else if (s == "column")
                    layout = 1;
                else if (s == "column16")
                    layout = 2;
                else
                    return ACL_ERROR_INVALID_PARAM;
            }
            if (const char* v = std::getenv("PQC_SHA3_ROUND_STORE")) {
                const std::string s(v);
                if (s == "scatter")
                    roundStore = 0;
                else if (s == "transpose")
                    roundStore = 1;
                else
                    return ACL_ERROR_INVALID_PARAM;
            }
            if (const char* v = std::getenv("PQC_MLDSA_EXPANDA_BLOCKS"))
                mainBlocks = std::stoul(v);
            if (mainBlocks < 1 || mainBlocks > 5)
                return ACL_ERROR_INVALID_PARAM;
            if (const char* v = std::getenv("PQC_SHA3_THETA_MODE")) {
                const std::string s(v);
                if (s == "expanded")
                    thetaMode = 0;
                else if (s == "columns")
                    thetaMode = 1;
                else
                    return ACL_ERROR_INVALID_PARAM;
            }
            if (mapping == 4 && (thetaMode || !layout || !roundStore))
                return ACL_ERROR_INVALID_PARAM;
            if (const char* v = std::getenv("PQC_SHA3_SHARED_N"))
                sharedN = std::stoul(v);
            if (const char* v = std::getenv("PQC_SHA3_SHARED_FUSED"))
                sharedFused = std::stoul(v);
            if (const char* v = std::getenv("PQC_SHA3_PIPELINE_FLAGS"))
                pipelineFlags = std::stoul(v);
            if ((sharedN != 0 && sharedN != 32 && sharedN != 48) || sharedFused > 1 ||
                pipelineFlags > 3)
                return ACL_ERROR_INVALID_PARAM;
            if (sharedN && (mapping != 4 || thetaMode || !layout || !roundStore || byteVf != 1))
                return ACL_ERROR_INVALID_PARAM;
            if (pipelineFlags && (!sharedN || unitFlag))
                return ACL_ERROR_INVALID_PARAM;
#ifndef PQC_SHA3_SHARED_KERNELS
            if (sharedN)
                return ACL_ERROR_INVALID_PARAM;
#endif
            if (thetaMode && (!layout || !roundStore))
                return ACL_ERROR_INVALID_PARAM;
            // Canonical saved state has one 2 KiB slot per packed group. Round
            // capacity to M256, including padded groups in the final DMA tile.
            savedBytes = size_t(((capacity * 56 + mapping - 1) / mapping + 3) / 4) * 4 * 2048;
            countBytes = size_t(capacity) * 56 * 32;
            scratchBytes =
                size_t(groups) *
                (ascend_pqc::sha3::AddressExchangeBytes +
                 8 * banks *
                     (64 * (mapping == 2 ? 64 : 32) +
                      64 * (sharedN ? sharedN : (mapping == 4 ? 128 : (mapping == 2 ? 32 : 64))) *
                          (resultType ? 1 : 4)));
            if (mapping == 4) {
                int32_t device = 0;
                int64_t available = 0;
                if (aclrtGetDevice(&device) != ACL_SUCCESS ||
                    aclrtGetDeviceInfo(device, ACL_DEV_ATTR_UBUF_PER_VECTOR_CORE, &available) !=
                        ACL_SUCCESS)
                    return ACL_ERROR_INVALID_PARAM;
                const size_t cubeUb = ascend_pqc::sha3::UbPrefix +
                                      banks * (256 * 32 + 256 * (sharedN ? sharedN : 128)) +
                                      2 * ascend_pqc::sha3::PackedBytes + 25 * 256 + 25 * 256 +
                                      ascend_pqc::sha3::CubeIndexBytes + 24 * 256 + 4 * 224 +
                                      ascend_pqc::sha3::CubeByteIndexBytes;
                if (cubeUb > size_t(available))
                    return ACL_ERROR_INVALID_PARAM;
            }
            const auto w = ascend_pqc::sha3::ThetaKernelConstants(mapping, false, thetaMode);
            aclError e;
#define SHA3_TRY(call)                                                                             \
    do {                                                                                           \
        e = (call);                                                                                \
        if (e != ACL_SUCCESS)                                                                      \
            return e;                                                                              \
    } while (0)
            SHA3_TRY(aclrtMalloc(&weights, w.size(), ACL_MEM_MALLOC_HUGE_FIRST));
            SHA3_TRY(aclrtMalloc(&saved, savedBytes, ACL_MEM_MALLOC_HUGE_FIRST));
            SHA3_TRY(aclrtMalloc(&counts, countBytes, ACL_MEM_MALLOC_HUGE_FIRST));
            SHA3_TRY(aclrtMalloc(&scratch, scratchBytes, ACL_MEM_MALLOC_HUGE_FIRST));
            SHA3_TRY(aclrtMallocHost(reinterpret_cast<void**>(&tiling), sizeof(*tiling)));
            SHA3_TRY(aclrtMemcpy(weights, w.size(), w.data(), w.size(), ACL_MEMCPY_HOST_TO_DEVICE));
            return ACL_SUCCESS;
#undef SHA3_TRY
        } catch (const std::exception&) {
            return ACL_ERROR_INVALID_PARAM;
        }
    }
    aclError Expand(aclrtStream stream, void* workspace, int batch, int k, int l) {
        const uint32_t total = batch * k * l, packed = (total + mapping - 1) / mapping;
        const uint32_t tile = sharedN        ? 4U
                              : tileOverride ? tileOverride
                                             : (packed >= uint32_t(8 * banks * groups)   ? 4U
                                                : packed >= uint32_t(4 * banks * groups) ? 2U
                                                                                         : 1U);
        const uint32_t wave = 2 * banks * tile;
        const uint32_t used = std::min<uint32_t>(groups, (packed + wave - 1) / wave);
        *tiling = {total,
                   34,
                   0,
                   0,
                   0,
                   used,
                   static_cast<uint32_t>(mapping),
                   static_cast<uint32_t>(local),
                   static_cast<uint32_t>(banks),
                   168,
                   31,
                   1,
                   0,
                   0,
                   tile,
                   tile == 1 && layout == 2 ? 1U : layout,
                   roundStore,
                   thetaMode};
        tiling->cubeResultType = resultType;
        tiling->cubeByteNative = byteVf;
        tiling->cubeSideNotify = sideNotify;
        tiling->cubeUnitFlag = unitFlag;
        tiling->cubePipelineFlags = pipelineFlags;
        launches = 0;
        std::vector<uint32_t> hostCounts(size_t(total) * 8);
        aclError e;
#define SHA3_TRY(call)                                                                             \
    do {                                                                                           \
        e = (call);                                                                                \
        if (e != ACL_SUCCESS)                                                                      \
            return e;                                                                              \
    } while (0)
        SHA3_TRY(aclrtMemsetAsync(counts, countBytes, 0, size_t(total) * 32, stream));
        bool complete = false;
        do {
            SHA3_TRY(Launch(used,
                            stream,
                            workspace,
                            k,
                            l,
                            launches == 0 ? 1U : 0U,
                            launches == 0 ? mainBlocks : 1U));
            ++launches;
            SHA3_TRY(aclrtSynchronizeStream(stream));
            SHA3_TRY(aclrtMemcpy(hostCounts.data(),
                                 size_t(total) * 32,
                                 counts,
                                 size_t(total) * 32,
                                 ACL_MEMCPY_DEVICE_TO_HOST));
            complete = true;
            for (uint32_t i = 0; i < total; ++i)
                if (hostCounts[i * 8] != 256)
                    complete = false;
        } while (!complete); // no fixed truncation/rejection cutoff
        return ACL_SUCCESS;
#undef SHA3_TRY
    }
    aclError Launch(uint32_t used,
                    aclrtStream stream,
                    void* workspace,
                    uint32_t k,
                    uint32_t l,
                    uint32_t first,
                    uint32_t blocks) {
#ifdef PQC_SHA3_SHARED_KERNELS
        if (sharedN == 48 && sharedFused)
            return ACLRT_LAUNCH_KERNEL(mldsa_shared48_fused_expand_a)(used,
                                                                      stream,
                                                                      workspace,
                                                                      saved,
                                                                      counts,
                                                                      weights,
                                                                      scratch,
                                                                      tiling,
                                                                      k,
                                                                      l,
                                                                      first,
                                                                      blocks);
        if (sharedN == 32 && sharedFused)
            return ACLRT_LAUNCH_KERNEL(mldsa_shared32_fused_expand_a)(used,
                                                                      stream,
                                                                      workspace,
                                                                      saved,
                                                                      counts,
                                                                      weights,
                                                                      scratch,
                                                                      tiling,
                                                                      k,
                                                                      l,
                                                                      first,
                                                                      blocks);
        if (sharedN == 48)
            return ACLRT_LAUNCH_KERNEL(mldsa_shared48_expand_a)(used,
                                                                stream,
                                                                workspace,
                                                                saved,
                                                                counts,
                                                                weights,
                                                                scratch,
                                                                tiling,
                                                                k,
                                                                l,
                                                                first,
                                                                blocks);
        if (sharedN == 32)
            return ACLRT_LAUNCH_KERNEL(mldsa_shared32_expand_a)(used,
                                                                stream,
                                                                workspace,
                                                                saved,
                                                                counts,
                                                                weights,
                                                                scratch,
                                                                tiling,
                                                                k,
                                                                l,
                                                                first,
                                                                blocks);
#endif
#ifdef PQC_SHA3_SHARED_STANDALONE_LIBS
        return ACLRT_LAUNCH_KERNEL(mldsa_cube_expand_a_merged)(
            used, stream, workspace, saved, counts, weights, scratch, tiling, k, l, first, blocks);
#else
        return ACLRT_LAUNCH_KERNEL(mldsa_cube_expand_a)(
            used, stream, workspace, saved, counts, weights, scratch, tiling, k, l, first, blocks);
#endif
    }
    aclError Erase(aclrtStream stream) {
        aclError e = aclrtMemsetAsync(saved, savedBytes, 0, savedBytes, stream);
        if (e)
            return e;
        e = aclrtMemsetAsync(counts, countBytes, 0, countBytes, stream);
        if (e)
            return e;
        return aclrtMemsetAsync(scratch, scratchBytes, 0, scratchBytes, stream);
    }
};
