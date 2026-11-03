/**
 * ML-KEM Host 批处理运行时（对照源；正式 ELF 在 runtime.tar.gz）。
 *
 * 职责：ACL context/stream、按 batch 分配 HBM、填 PqcMlkemFlowTiling、
 *       按 env 选择 noise/matrix/fast_flow/decaps 等 launch 组合并同步。
 * 核数：VECTOR_CORE_NUM → AIV；launch blocks=min(batch,AIV)；Cube 组≈AIV/2。
 * 计时：aclrtEvent 可得 device_us；吞吐 KPI 仍以 benchmark Host 墙钟为准。
 * 构建：pqc.py build **不**编译本文件。
 */
#include "mlkem_flow_runtime.h"
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
#include "aclrtlaunch_mlkem_encaps_noise.h"
#include "aclrtlaunch_mlkem_encaps_noise_cube.h"
#include "aclrtlaunch_mlkem_encaps_noise_main.h"
#include "aclrtlaunch_mlkem_encaps_prepare.h"
#include "pqc/cube_small_tiling.hpp"
#include "pqc/mlkem_encaps_noise_tiling.hpp"
#include "pqc/mlkem_flow_tiling.hpp"
#endif
#include "aclrtlaunch_mlkem_decaps_decrypt.h"
#include "aclrtlaunch_mlkem_decaps_select.h"
#include "device_erase.hpp"
#include "host_erase.hpp"
#include "mlkem_encaps_route_guard.hpp"
#ifdef PQC_CUBE_SMALL_AVAILABLE
#include "aclrtlaunch_mlkem_noise_batch.h"
#include "cube_small_runtime.hpp"
#endif
#ifdef PQC_MLKEM_NOISE_CUBE_AVAILABLE
#include "aclrtlaunch_mlkem_noise_cube.h"
#endif
#include "aclrtlaunch_mlkem_flow.h"
#include "pqc/mlkem_coefficient_tables.hpp"
#include "pqc/mlkem_flow_tiling.hpp"
#include "pqc/mlkem_npu.h"
#ifdef PQC_MLKEM_FAST_FLOW_AVAILABLE
#include "aclrtlaunch_mlkem_fast_flow.h"
#ifdef PQC_MLKEM_BATCH_HASH_AVAILABLE
#include "aclrtlaunch_mlkem_hash_batch.h"
#if defined(PQC_MLKEM_SPECIALIZED_SCHEDULE_AVAILABLE) ||                                           \
    defined(PQC_MLKEM_SEPARATE_SCHEDULE_AVAILABLE)
#include "aclrtlaunch_mlkem_hash_batch_baseline.h"
#include "aclrtlaunch_mlkem_hash_batch_burst.h"
#include "aclrtlaunch_mlkem_matrix_batch_baseline.h"
#include "aclrtlaunch_mlkem_matrix_batch_reduced.h"
// Latency uses the frozen small-flow DSO, which has no bulk-only entries.
// Weak references keep eager binding valid. Strategy zero falls back to the
// original entry; nonzero strategies require the versioned bulk entries.
#pragma weak aclrtlaunch_mlkem_hash_batch_burst
#pragma weak aclrtlaunch_mlkem_matrix_batch_reduced
#pragma weak aclrtlaunch_mlkem_hash_batch_baseline
#pragma weak aclrtlaunch_mlkem_matrix_batch_baseline
#endif
#ifdef PQC_MLKEM_SEPARATE_SCHEDULE_AVAILABLE
#include "aclrtlaunch_mlkem_hash_batch_schedule.h"
#include "aclrtlaunch_mlkem_matrix_batch_schedule.h"
#pragma weak aclrtlaunch_mlkem_hash_batch_schedule
#pragma weak aclrtlaunch_mlkem_matrix_batch_schedule
#endif
#endif
#ifdef PQC_MLKEM_DISPATCH_BASE_AVAILABLE
#include "aclrtlaunch_mlkem_fast_flow_karatsuba.h"
#include "aclrtlaunch_mlkem_fast_flow_quotient.h"
#endif
#include "aclrtlaunch_mlkem_matrix_batch.h"
#include "aclrtlaunch_mlkem_matrix_seeds.h"
#endif
#include <acl/acl.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <utility>
#include <vector>
namespace {
using namespace pqc_mlkem_flow;
/** State：单 ACL context 下的流、事件、HBM、tiling 与路由开关。 */
struct State {
    std::mutex mutex;
    aclrtContext context = nullptr;
    aclrtStream stream = nullptr;
    void *input = nullptr, *output = nullptr, *status = nullptr;
    PqcMlkemFlowTiling* tiling = nullptr;
    std::string error;
    const char* fallbackError = nullptr;
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    bool decapsRoute = false;
    void* encNoiseCache = nullptr;
    size_t encNoiseBytes = 0, encNoiseUsedBytes = 0;
    bool encNoisePoisoned = false, encNoiseCubeReady = false;
    pqc_cube_small::Runtime encNoiseCube;
#endif
    std::array<int32_t, 8> profile{};
    void *batchInput = nullptr, *batchOutput = nullptr, *batchStatus = nullptr;
    void* matrix = nullptr;
    size_t matrixBytes = 0, matrixUsedBytes = 0;
#ifdef PQC_CUBE_SMALL_AVAILABLE
    pqc_cube_small::Runtime cube;
#endif
    uint8_t *hostInput = nullptr, *hostOutput = nullptr;
    int32_t* hostStatus = nullptr;
    size_t capacity = 0;
    int cores = 1, lastBlocks = 0;
    double deviceUs = 0;
    aclrtEvent begin = nullptr, end = nullptr;
    void* coefficientTables = nullptr;
};
State& state() {
    static State s;
    return s;
}
std::array<State, 2>& pipelineSlots() {
    static std::array<State, 2> slots;
    return slots;
}
void setError(State& s, const char* message) noexcept {
    // All callers pass stable string literals. A failed diagnostic allocation
    // must never interrupt secret cleanup or escape through the public C API.
    s.fallbackError = message;
    try {
        s.error = message;
        s.fallbackError = nullptr;
    } catch (...) {
    }
}
int check(State& s, aclError code, const char* op) noexcept {
    if (code == ACL_ERROR_NONE)
        return 0;
    s.fallbackError = op;
    try {
        s.error = std::string(op) + ": aclError=" + std::to_string(code);
        s.fallbackError = nullptr;
    } catch (...) {
    }
    return -1;
}
int fastFlags() {
#ifdef PQC_MLKEM_FAST_FLOW_AVAILABLE
    auto enabled = [](const char* key) {
        const char* p = std::getenv(key);
        return !p || std::strcmp(p, "0") != 0;
    };
    return (enabled("PQC_MLKEM_FUSED_HASH") ? 32768 : 0) |
           (enabled("PQC_MLKEM_VECTOR_CODEC") ? 65536 : 0) |
           (enabled("PQC_MLKEM_VECTOR_SAMPLE") ? 131072 : 0) |
           (enabled("PQC_MLKEM_NATURAL_BASE") ? 262144 : 0) |
           (enabled("PQC_MLKEM_CACHED_TABLES") ? 524288 : 0);
#else
    return 0;
#endif
}
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
/** prepareEncapsNoise：配置噪声采样 tiling（Cube/AIV 组合前）。 */
aclError prepareEncapsNoise(State& s, int blocks, int mode, PqcMlkemEncapsNoiseTiling& t) {
    if (s.encNoisePoisoned)
        return ACL_ERROR_INVALID_PARAM;
    if (!pqc_mlkem_encnoise::Make(uint32_t(s.tiling->parameterSet),
                                  uint32_t(s.tiling->batch),
                                  uint32_t(blocks),
                                  uint32_t(mode),
                                  t) ||
        t.totalBytes > SIZE_MAX)
        return ACL_ERROR_INVALID_PARAM;
    const size_t required =
        size_t(t.totalBytes) +
        (s.decapsRoute
             ? size_t(t.batch) * (InputStride(t.parameter, 1) + OutputStride(t.parameter, 1) + 32)
             : 0);
    if (required > s.encNoiseBytes) {
        if (s.encNoiseCache) {
            aclError e = aclrtMemset(s.encNoiseCache, s.encNoiseBytes, 0, s.encNoiseBytes);
            if (e != ACL_ERROR_NONE) {
                s.encNoisePoisoned = true;
                return e;
            }
            e = aclrtFree(s.encNoiseCache);
            if (e != ACL_ERROR_NONE) {
                s.encNoisePoisoned = true;
                return e;
            }
            s.encNoiseCache = nullptr;
            s.encNoiseBytes = 0;
        }
        aclError e = aclrtMalloc(&s.encNoiseCache, required, ACL_MEM_MALLOC_NORMAL_ONLY);
        if (e != ACL_ERROR_NONE)
            return e;
        s.encNoiseBytes = required;
    }
    if (mode == 2 || mode == 4) {
        const int count = int(uint64_t(t.batch) * t.k * 2);
        int tile = 64;
        if (const char* raw = std::getenv("PQC_MLKEM_CUBE_TILE")) {
            if (!std::strcmp(raw, "32"))
                tile = 32;
            else if (std::strcmp(raw, "64"))
                return ACL_ERROR_INVALID_PARAM;
        }
        const int groups = std::min(std::max(1, s.cores / 2),
                                    mode == 4 ? int((uint64_t(t.batch) * t.k + 127) / 128)
                                              : (count + tile - 1) / tile);
        if (!s.encNoiseCubeReady || !s.encNoiseCube.tiling || s.encNoiseCube.capacity < count ||
            int(s.encNoiseCube.tiling->tile) != tile ||
            int(s.encNoiseCube.tiling->groups) != groups) {
            // All weights/vector allocations occur before the first hash,
            // matrix, G, E or R producer. H2D may already be queued by the
            // caller, so exceptions are converted to an error, never escape.
            s.encNoiseCubeReady = false;
            try {
                s.encNoiseCube.Free();
                const aclError e = s.encNoiseCube.Init(count, groups, tile, 3329, 128);
                if (e != ACL_ERROR_NONE) {
                    s.encNoiseCube.Free();
                    return e;
                }
                s.encNoiseCubeReady = true;
            } catch (...) {
                s.encNoiseCube.Free();
                return ACL_ERROR_INVALID_PARAM;
            }
        }
    }
    return ACL_ERROR_NONE;
}
/** launchEncapsNoise：启动 encaps 噪声相关核（可含 Cube）。 */
aclError launchEncapsNoise(
    State& s, int blocks, void* input, void* output, void* status, PqcMlkemEncapsNoiseTiling& t) {
    // No C++ allocation/setup follows this ownership registration. A launcher
    // exception is still caught by safeLaunchFlow and reaches ordered cleanup.
    s.encNoiseUsedBytes = s.decapsRoute ? s.encNoiseBytes : size_t(t.totalBytes);
    aclError e = ACLRT_LAUNCH_KERNEL(mlkem_encaps_prepare)(
        blocks, s.stream, input, s.matrix, s.encNoiseCache, &t);
    if (e != ACL_ERROR_NONE)
        return e;
    e = ACLRT_LAUNCH_KERNEL(mlkem_encaps_noise)(blocks, s.stream, s.encNoiseCache, &t);
    if (e != ACL_ERROR_NONE)
        return e;
    if (t.mode == 2 || t.mode == 4) {
        const int count = int(uint64_t(t.batch) * t.k * 2);
        if (t.mode == 4) {
            s.encNoiseCube.tiling->count = count;
            s.encNoiseCube.tiling->inverse = 0;
            e = ACLRT_LAUNCH_KERNEL(mlkem_encaps_noise_cube)(s.encNoiseCube.tiling->groups,
                                                             s.stream,
                                                             s.encNoiseCache,
                                                             s.encNoiseCube.scratch,
                                                             s.encNoiseCube.weights,
                                                             s.tiling,
                                                             s.encNoiseCube.tiling,
                                                             &t);
        } else {
            auto* rhat = static_cast<uint8_t*>(s.encNoiseCache) + size_t(t.rhatOffset);
            e = s.encNoiseCube.Transform(s.stream, rhat, rhat, count, 3, 0, 1, false);
        }
        if (e != ACL_ERROR_NONE)
            return e;
    }
    return ACLRT_LAUNCH_KERNEL(mlkem_encaps_noise_main)(blocks,
                                                        s.stream,
                                                        input,
                                                        output,
                                                        s.coefficientTables,
                                                        status,
                                                        s.tiling,
                                                        s.matrix,
                                                        s.encNoiseCache,
                                                        &t);
}
#endif
aclError launchFlow(State& s, int blocks, void* input, void* output, void* status);
/** launchDecapsPipeline：Decaps 解密 + 选择 +（可选）重封装校验流水。 */
aclError launchDecapsPipeline(State& s, int blocks, void* input, void* output, void* status) {
    struct Restore {
        State& s;
        PqcMlkemFlowTiling shape;
        ~Restore() {
            *s.tiling = shape;
            s.tiling->operation |= 1048576;
            s.decapsRoute = false;
        }
    } restore{s, *s.tiling};
    s.decapsRoute = true;
    PqcMlkemEncapsNoiseTiling noise{};
    aclError e = prepareEncapsNoise(s, blocks, 4, noise);
    if (e != ACL_ERROR_NONE)
        return e;
    const size_t batch = size_t(s.tiling->batch),
                 bytes = batch * (MatrixStride(s.tiling->parameterSet) + 64);
    if (bytes > s.matrixBytes) {
        if (s.matrix) {
            e = aclrtMemset(s.matrix, s.matrixBytes, 0, s.matrixBytes);
            if (e != ACL_ERROR_NONE)
                return e;
            e = aclrtFree(s.matrix);
            if (e != ACL_ERROR_NONE)
                return e;
            s.matrix = nullptr;
            s.matrixBytes = 0;
        }
        e = aclrtMalloc(&s.matrix, bytes, ACL_MEM_MALLOC_NORMAL_ONLY);
        if (e != ACL_ERROR_NONE)
            return e;
        s.matrixBytes = bytes;
    }
    s.matrixUsedBytes = bytes;
    s.encNoiseUsedBytes = s.encNoiseBytes;
    auto* reformatted = static_cast<uint8_t*>(s.encNoiseCache) + size_t(noise.totalBytes);
    auto* reencrypted = reformatted + batch * InputStride(s.tiling->parameterSet, 1);
    auto* preStatus = reencrypted + batch * OutputStride(s.tiling->parameterSet, 1);
    s.tiling->operation |= 1048576 | 33554432 | 67108864;
    e = ACLRT_LAUNCH_KERNEL(mlkem_hash_batch)(blocks, s.stream, input, s.matrix, s.tiling);
    if (e != ACL_ERROR_NONE)
        return e;
    e = ACLRT_LAUNCH_KERNEL(mlkem_decaps_decrypt)(
        blocks, s.stream, input, reformatted, s.coefficientTables, preStatus, s.tiling, s.matrix);
    if (e != ACL_ERROR_NONE)
        return e;
    s.tiling->operation = (s.tiling->operation & ~255) | 1 | 1073741824;
    e = launchFlow(s, blocks, reformatted, reencrypted, status);
    if (e != ACL_ERROR_NONE)
        return e;
    *s.tiling = restore.shape;
    s.tiling->operation |= 1048576;
    return ACLRT_LAUNCH_KERNEL(mlkem_decaps_select)(
        blocks, s.stream, input, reencrypted, preStatus, status, output, s.matrix, s.tiling);
}
/** launchFlow：按 env/参数选择 KeyGen/Encaps/Decaps 的 launch 组合。 */
aclError launchFlow(State& s, int blocks, void* input, void* output, void* status) {
    if (pqc_mlkem_encnoise_host::singleDepth == 0 && !s.decapsRoute &&
        (s.tiling->operation & 1024) && (s.tiling->operation & 255) == 2) {
        const char* pipeline = std::getenv("PQC_MLKEM_DECAPS_PIPELINE");
        if (pipeline && std::strcmp(pipeline, "1") == 0)
            return launchDecapsPipeline(s, blocks, input, output, status);
        if (pipeline && std::strcmp(pipeline, "0"))
            return ACL_ERROR_INVALID_PARAM;
    }
    int encNoiseMode = 0;
    // This switch is OFF by default, read only for compact Encaps. It cannot
    // change single, KeyGen or Decaps dispatch, even when inherited by a process.
    if (pqc_mlkem_encnoise_host::BulkEncapsAllowed(s.tiling->operation)) {
        if (const char* raw = std::getenv("PQC_MLKEM_ENCAPS_NOISE")) {
            if ((raw[0] != '0' && raw[0] != '1' && raw[0] != '2' && raw[0] != '4') || raw[1])
                return ACL_ERROR_INVALID_PARAM;
            encNoiseMode = raw[0] - '0';
        }
    }
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    if (s.decapsRoute)
        encNoiseMode = 4;
    if (s.encNoisePoisoned)
        return ACL_ERROR_INVALID_PARAM;
    if (!s.decapsRoute) {
        s.encNoiseUsedBytes = 0;
    }
    PqcMlkemEncapsNoiseTiling encNoiseTiling{};
#else
    if (encNoiseMode)
        return ACL_ERROR_INVALID_PARAM;
#endif
    int hashStrategy = 0, matrixStrategy = 0;
    for (const auto& option :
         {std::pair<const char*, int*>("PQC_MLKEM_HASH_STRATEGY", &hashStrategy),
          std::pair<const char*, int*>("PQC_MLKEM_MATRIX_STRATEGY", &matrixStrategy)}) {
        if (const char* p = std::getenv(option.first)) {
            if (p[0] < '0' || p[0] > '7' || p[1])
                return ACL_ERROR_INVALID_PARAM;
            *option.second = p[0] - '0';
        }
    }
#if !defined(PQC_MLKEM_EXPERIMENTAL_SCHEDULE_AVAILABLE) &&                                         \
    !defined(PQC_MLKEM_SEPARATE_SCHEDULE_AVAILABLE)
    if (hashStrategy || matrixStrategy)
        return ACL_ERROR_INVALID_PARAM;
#endif
#ifdef PQC_MLKEM_SEPARATE_SCHEDULE_AVAILABLE
    if ((hashStrategy == 1 && !aclrtlaunch_mlkem_hash_batch_burst) ||
        (hashStrategy > 1 && !aclrtlaunch_mlkem_hash_batch_schedule) ||
        (matrixStrategy == 7 && !aclrtlaunch_mlkem_matrix_batch_reduced) ||
        (matrixStrategy && matrixStrategy != 7 && !aclrtlaunch_mlkem_matrix_batch_schedule))
        return ACL_ERROR_INVALID_PARAM;
#elif defined(PQC_MLKEM_SPECIALIZED_SCHEDULE_AVAILABLE)
    if ((hashStrategy || matrixStrategy) &&
        (!aclrtlaunch_mlkem_hash_batch_burst || !aclrtlaunch_mlkem_matrix_batch_reduced))
        return ACL_ERROR_INVALID_PARAM;
#endif
        // Only the versioned experimental matrix/hash kernels decode these bits.
        // Main, seed and Cube kernels always receive the original 16-byte tiling.
#ifdef PQC_MLKEM_FAST_FLOW_AVAILABLE
    auto scheduleTiling = [&](int strategy) {
        auto t = *s.tiling;
        t.blocks = blocks | (strategy << 16);
        return t;
    };
    PqcMlkemFlowTiling hashTiling{}, matrixTiling{};
#endif
    bool postHash = false, cachedSeeds = false;
    s.tiling->operation &= ~(134217728 | 268435456);
    if ((s.tiling->operation & 1024) && !(s.tiling->operation & 255)) {
        for (const auto& option :
             {std::pair<const char*, bool*>("PQC_MLKEM_KEYGEN_POST_HASH", &postHash),
              std::pair<const char*, bool*>("PQC_MLKEM_KEYGEN_CACHED_SEEDS", &cachedSeeds)}) {
            if (const char* p = std::getenv(option.first)) {
                if (!std::strcmp(p, "1"))
                    *option.second = true;
                else if (std::strcmp(p, "0"))
                    return ACL_ERROR_INVALID_PARAM;
            }
        }
    }
#if !defined(PQC_MLKEM_KEYGEN_HASH_PIPELINE_AVAILABLE) || !defined(PQC_MLKEM_BATCH_HASH_AVAILABLE)
    if (postHash || cachedSeeds)
        return ACL_ERROR_INVALID_PARAM;
#endif
#ifdef PQC_MLKEM_DYNAMIC_BASE_AVAILABLE
    int reduction = 0; // Formal per-operation tests retain the quotient entry by default.
    if (const char* p = std::getenv("PQC_MLKEM_BASE_REDUCTION")) {
        if (!std::strcmp(p, "0"))
            reduction = 0;
        else if (!std::strcmp(p, "1"))
            reduction = 1;
        else if (!std::strcmp(p, "2"))
            reduction = 2;
        else
            return ACL_ERROR_INVALID_PARAM;
    }
    s.tiling->operation = (s.tiling->operation & ~(3 << 23)) | (reduction << 23);
#endif
    const char* cubeRequest = std::getenv("PQC_MLKEM_KEYGEN_CUBE");
    const char* noiseRequest = std::getenv("PQC_MLKEM_BATCH_NOISE");
    const bool newKeygen = (s.tiling->operation & 1024) && !(s.tiling->operation & 255) &&
                           ((cubeRequest && std::strcmp(cubeRequest, "1") == 0) ||
                            (noiseRequest && std::strcmp(noiseRequest, "1") == 0));
#if !defined(PQC_MLKEM_FAST_FLOW_AVAILABLE) || !defined(PQC_CUBE_SMALL_AVAILABLE)
    if (newKeygen)
        return ACL_ERROR_INVALID_PARAM;
#else
    const char* requestedFast = std::getenv("PQC_MLKEM_FAST_FLOW");
    if (newKeygen && requestedFast && std::strcmp(requestedFast, "0") == 0)
        return ACL_ERROR_INVALID_PARAM;
#endif
#ifdef PQC_MLKEM_FAST_FLOW_AVAILABLE
    const char* fast = std::getenv("PQC_MLKEM_FAST_FLOW");
    if ((hashStrategy || matrixStrategy || encNoiseMode) && fast && !std::strcmp(fast, "0"))
        return ACL_ERROR_INVALID_PARAM;
    if ((postHash || cachedSeeds) && fast && !std::strcmp(fast, "0"))
        return ACL_ERROR_INVALID_PARAM;
    if (!fast || std::strcmp(fast, "0") != 0) {
        const char* raw = std::getenv("PQC_MLKEM_MATRIX_BATCH");
        bool matrix = (s.tiling->operation & 1024) &&
                      (raw ? std::strcmp(raw, "0") != 0 : s.tiling->batch >= 448);
        int batchHashes = 0;
        if (const char* h = std::getenv("PQC_MLKEM_BATCH_HASHES")) {
            if (!std::strcmp(h, "1"))
                batchHashes = 1;
            else if (!std::strcmp(h, "2"))
                batchHashes = 2;
            else if (std::strcmp(h, "0"))
                return ACL_ERROR_INVALID_PARAM;
        }
        if (!(s.tiling->operation & 1024) || !(s.tiling->operation & 255))
            batchHashes = 0;
#ifndef PQC_MLKEM_BATCH_HASH_AVAILABLE
        if (batchHashes)
            return ACL_ERROR_INVALID_PARAM;
#endif
        if (encNoiseMode) {
            if (batchHashes != 1 && batchHashes != 2)
                return ACL_ERROR_INVALID_PARAM;
            matrix = true;
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
            const aclError setup = prepareEncapsNoise(s, blocks, encNoiseMode, encNoiseTiling);
            if (setup != ACL_ERROR_NONE)
                return setup;
#endif
        }
        if (batchHashes)
            matrix = true;
        if (postHash)
            s.tiling->operation |= 134217728;
        if (cachedSeeds)
            s.tiling->operation |= 268435456;
        s.tiling->operation &= ~(33554432 | 67108864);
        bool noise = false, cube = false;
        const int k = s.tiling->parameterSet == 512 ? 2 : s.tiling->parameterSet == 768 ? 3 : 4;
        if ((s.tiling->operation & 1024) && !(s.tiling->operation & 255)) {
            const char* c = std::getenv("PQC_MLKEM_KEYGEN_CUBE");
            cube = c && std::strcmp(c, "1") == 0;
            const char* n = std::getenv("PQC_MLKEM_BATCH_NOISE");
            noise = cube || (n && std::strcmp(n, "1") == 0);
            if (noise)
                matrix = true;
        }
        if (cachedSeeds && !noise)
            return ACL_ERROR_INVALID_PARAM;
#ifndef PQC_CUBE_SMALL_AVAILABLE
        if (noise)
            return ACL_ERROR_INVALID_PARAM;
#endif
        if (matrix) {
            const size_t bytes =
                size_t(s.tiling->batch) * (MatrixStride(s.tiling->parameterSet) + 32 +
                                           (noise              ? 32 + k * 2048
                                            : batchHashes == 2 ? 32
                                                               : 0));
            s.matrixUsedBytes = s.decapsRoute ? std::max(s.matrixUsedBytes, bytes) : bytes;
            if (bytes > s.matrixBytes) {
                if (s.matrix) {
                    (void) aclrtMemset(s.matrix, s.matrixBytes, 0, s.matrixBytes);
                    (void) aclrtFree(s.matrix);
                    s.matrix = nullptr;
                    s.matrixBytes = 0;
                }
                const aclError e = aclrtMalloc(&s.matrix, bytes, ACL_MEM_MALLOC_NORMAL_ONLY);
                if (e != ACL_ERROR_NONE)
                    return e;
                s.matrixBytes = bytes;
            }
            s.tiling->operation |= 1048576;
            if (noise)
                s.tiling->operation |= 2097152;
#ifdef PQC_MLKEM_BATCH_HASH_AVAILABLE
            if (s.decapsRoute)
                s.tiling->operation |= 33554432;
            if (batchHashes && !s.decapsRoute) {
                s.tiling->operation |= 33554432;
                if (batchHashes == 2 && (s.tiling->operation & 255) == 2)
                    s.tiling->operation |= 67108864;
                hashTiling = scheduleTiling(hashStrategy);
                aclError e = ACL_ERROR_NONE;
#ifdef PQC_MLKEM_SEPARATE_SCHEDULE_AVAILABLE
                if (hashStrategy == 1) {
                    e = ACLRT_LAUNCH_KERNEL(mlkem_hash_batch_burst)(
                        blocks, s.stream, input, s.matrix, &hashTiling);
                } else if (hashStrategy) {
                    e = ACLRT_LAUNCH_KERNEL(mlkem_hash_batch_schedule)(
                        blocks, s.stream, input, s.matrix, &hashTiling);
                } else {
                    e = ACLRT_LAUNCH_KERNEL(mlkem_hash_batch)(
                        blocks, s.stream, input, s.matrix, s.tiling);
                }
#else
#ifdef PQC_MLKEM_SPECIALIZED_SCHEDULE_AVAILABLE
                if (hashStrategy == 0 && aclrtlaunch_mlkem_hash_batch_baseline) {
                    e = ACLRT_LAUNCH_KERNEL(mlkem_hash_batch_baseline)(
                        blocks, s.stream, input, s.matrix, &hashTiling);
                } else if (hashStrategy == 1) {
                    e = ACLRT_LAUNCH_KERNEL(mlkem_hash_batch_burst)(
                        blocks, s.stream, input, s.matrix, &hashTiling);
                } else
#endif
                {
                    e = ACLRT_LAUNCH_KERNEL(mlkem_hash_batch)(
                        blocks, s.stream, input, s.matrix, &hashTiling);
                }
#endif
                if (e != ACL_ERROR_NONE)
                    return e;
            }
#endif
            if ((s.tiling->operation & 255) == 0) {
                const aclError e = ACLRT_LAUNCH_KERNEL(mlkem_matrix_seeds)(
                    blocks, s.stream, input, s.matrix, s.coefficientTables, s.tiling);
                if (e != ACL_ERROR_NONE)
                    return e;
            }
            matrixTiling = scheduleTiling(matrixStrategy);
            aclError matrixError = ACL_ERROR_NONE;
#ifdef PQC_MLKEM_SEPARATE_SCHEDULE_AVAILABLE
            if (matrixStrategy == 7) {
                matrixError = ACLRT_LAUNCH_KERNEL(mlkem_matrix_batch_reduced)(
                    blocks, s.stream, input, s.matrix, s.coefficientTables, &matrixTiling);
            } else if (matrixStrategy) {
                matrixError = ACLRT_LAUNCH_KERNEL(mlkem_matrix_batch_schedule)(
                    blocks, s.stream, input, s.matrix, s.coefficientTables, &matrixTiling);
            } else {
                matrixError = ACLRT_LAUNCH_KERNEL(mlkem_matrix_batch)(
                    blocks, s.stream, input, s.matrix, s.coefficientTables, s.tiling);
            }
#else
#ifdef PQC_MLKEM_SPECIALIZED_SCHEDULE_AVAILABLE
            if (matrixStrategy == 0 && aclrtlaunch_mlkem_matrix_batch_baseline) {
                matrixError = ACLRT_LAUNCH_KERNEL(mlkem_matrix_batch_baseline)(
                    blocks, s.stream, input, s.matrix, s.coefficientTables, &matrixTiling);
            } else if (matrixStrategy == 7) {
                matrixError = ACLRT_LAUNCH_KERNEL(mlkem_matrix_batch_reduced)(
                    blocks, s.stream, input, s.matrix, s.coefficientTables, &matrixTiling);
            } else
#endif
            {
                matrixError = ACLRT_LAUNCH_KERNEL(mlkem_matrix_batch)(
                    blocks, s.stream, input, s.matrix, s.coefficientTables, &matrixTiling);
            }
#endif
            if (matrixError != ACL_ERROR_NONE)
                return matrixError;
#ifdef PQC_CUBE_SMALL_AVAILABLE
            if (noise) {
                bool fusedNoiseCube = false;
                if (const char* f = std::getenv("PQC_MLKEM_FUSED_NOISE_CUBE")) {
                    if (!std::strcmp(f, "1"))
                        fusedNoiseCube = true;
                    else if (std::strcmp(f, "0"))
                        return ACL_ERROR_INVALID_PARAM;
                }
#ifndef PQC_MLKEM_NOISE_CUBE_AVAILABLE
                if (fusedNoiseCube)
                    return ACL_ERROR_INVALID_PARAM;
#endif
                if (fusedNoiseCube && !cube)
                    return ACL_ERROR_INVALID_PARAM;
                aclError e = ACL_ERROR_NONE;
                if (!fusedNoiseCube) {
                    e = ACLRT_LAUNCH_KERNEL(mlkem_noise_batch)(
                        blocks, s.stream, s.matrix, s.tiling);
                    if (e != ACL_ERROR_NONE)
                        return e;
                }
                if (cube) {
                    const char* mode = std::getenv("PQC_MLKEM_CUBE_PARITY");
                    const bool parity = !mode || std::strcmp(mode, "0");
                    const int n = parity ? 128 : 256;
                    int count = s.tiling->batch * 2 * k * (parity ? 2 : 1);
                    int tile = 32;
                    if (const char* p = std::getenv("PQC_MLKEM_CUBE_TILE"))
                        tile = std::atoi(p);
                    if (tile != 32 && tile != 64)
                        return ACL_ERROR_INVALID_PARAM;
                    if (fusedNoiseCube && !parity)
                        return ACL_ERROR_INVALID_PARAM;
                    if (!s.cube.tiling || s.cube.capacity < count ||
                        s.cube.tiling->tile != uint32_t(tile) || s.cube.tiling->n != uint32_t(n)) {
                        s.cube.Free();
                        e = s.cube.Init(count, s.cores / 2, tile, 3329, n);
                        if (e != ACL_ERROR_NONE)
                            return e;
                    }
                    void* cache =
                        (uint8_t*) s.matrix +
                        size_t(s.tiling->batch) * (MatrixStride(s.tiling->parameterSet) + 64);
#ifdef PQC_MLKEM_NOISE_CUBE_AVAILABLE
                    if (fusedNoiseCube) {
                        s.cube.tiling->count = count;
                        s.cube.tiling->inverse = 0;
                        e = ACLRT_LAUNCH_KERNEL(mlkem_noise_cube)(s.cube.tiling->groups,
                                                                  s.stream,
                                                                  s.matrix,
                                                                  s.cube.scratch,
                                                                  s.cube.weights,
                                                                  s.tiling,
                                                                  s.cube.tiling);
                    } else
#endif
                    {
                        e = s.cube.Transform(s.stream, cache, cache, count, parity ? 3 : 0);
                    }
                    if (e != ACL_ERROR_NONE)
                        return e;
                    s.tiling->operation |= 4194304;
                }
            }
#endif
        }
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
        if (encNoiseMode)
            return launchEncapsNoise(s, blocks, input, output, status, encNoiseTiling);
#endif
#ifdef PQC_MLKEM_DISPATCH_BASE_AVAILABLE
        const int mode = (s.tiling->operation >> 23) & 3;
        aclError flowError = ACL_ERROR_NONE;
        if (mode == 0)
            flowError = ACLRT_LAUNCH_KERNEL(mlkem_fast_flow_quotient)(
                blocks, s.stream, input, output, s.coefficientTables, status, s.tiling, s.matrix);
        else if (mode == 2)
            flowError = ACLRT_LAUNCH_KERNEL(mlkem_fast_flow_karatsuba)(
                blocks, s.stream, input, output, s.coefficientTables, status, s.tiling, s.matrix);
        else
#else
        aclError flowError = ACL_ERROR_NONE;
#endif
            flowError = ACLRT_LAUNCH_KERNEL(mlkem_fast_flow)(
                blocks, s.stream, input, output, s.coefficientTables, status, s.tiling, s.matrix);
        if (flowError != ACL_ERROR_NONE)
            return flowError;
#ifdef PQC_MLKEM_BATCH_HASH_AVAILABLE
        if (postHash) {
            hashTiling = scheduleTiling(hashStrategy);
#ifdef PQC_MLKEM_SEPARATE_SCHEDULE_AVAILABLE
            if (hashStrategy == 1) {
                return ACLRT_LAUNCH_KERNEL(mlkem_hash_batch_burst)(
                    blocks, s.stream, output, output, &hashTiling);
            }
            if (hashStrategy) {
                return ACLRT_LAUNCH_KERNEL(mlkem_hash_batch_schedule)(
                    blocks, s.stream, output, output, &hashTiling);
            }
            return ACLRT_LAUNCH_KERNEL(mlkem_hash_batch)(
                blocks, s.stream, output, output, s.tiling);
#else
#ifdef PQC_MLKEM_SPECIALIZED_SCHEDULE_AVAILABLE
            if (hashStrategy == 0 && aclrtlaunch_mlkem_hash_batch_baseline) {
                return ACLRT_LAUNCH_KERNEL(mlkem_hash_batch_baseline)(
                    blocks, s.stream, output, output, &hashTiling);
            }
            if (hashStrategy == 1) {
                return ACLRT_LAUNCH_KERNEL(mlkem_hash_batch_burst)(
                    blocks, s.stream, output, output, &hashTiling);
            }
#endif
            return ACLRT_LAUNCH_KERNEL(mlkem_hash_batch)(
                blocks, s.stream, output, output, &hashTiling);
#endif
        }
#endif
        return ACL_ERROR_NONE;
    }
#endif
    return ACLRT_LAUNCH_KERNEL(mlkem_flow)(
        blocks, s.stream, input, output, s.coefficientTables, status, s.tiling);
}
/** safeLaunchFlow：launchFlow 的 noexcept 包装，统一错误写入 State。 */
aclError safeLaunchFlow(State& s, int blocks, void* input, void* output, void* status) noexcept {
    try {
        return launchFlow(s, blocks, input, output, status);
    } catch (...) {
        setError(s, "ML-KEM host setup/launcher exception");
        return ACL_ERROR_INVALID_PARAM;
    }
}
// Two independent stage chains allow Cube work from one chunk to overlap
// Vector work from the other. Requests and scratch storage never share a slot.
bool pipelineEnabled(const State& s) {
    const char* option = std::getenv("PQC_MLKEM_PIPELINE");
    return pqc_mlkem_encnoise_host::singleDepth == 0 && option && !std::strcmp(option, "1") &&
           (s.tiling->operation & 1024) && (s.tiling->operation & 255) != 0;
}
/** eraseFlowScratch：设备侧工作区擦除（敏感中间态）。 */
aclError eraseFlowScratch(State& s) {
    aclError error = ACL_ERROR_NONE;
    if (s.matrixUsedBytes) {
        auto* address = static_cast<uint8_t*>(s.matrix);
        size_t bytes = s.matrixUsedBytes;
        const char* consume = std::getenv("PQC_MLKEM_MATRIX_CONSUME");
        if (consume && !std::strcmp(consume, "1") && (s.tiling->operation & 255) != 0) {
            const size_t offset = size_t(s.tiling->batch) * MatrixStride(s.tiling->parameterSet);
            if (bytes >= offset) {
                address += offset;
                bytes -= offset;
            }
        }
        if (bytes)
            error = PqcEraseDevice(address, bytes, s.stream, s.cores);
    }
    if (s.encNoiseUsedBytes) {
        const aclError next =
            PqcEraseDevice(s.encNoiseCache, s.encNoiseUsedBytes, s.stream, s.cores);
        if (error == ACL_ERROR_NONE)
            error = next;
    }
    return error;
}
/** launchPipelinedBatch：大批次流水：按 blocks 切分并重叠提交。 */
aclError launchPipelinedBatch(State& parent, int blocks, void* input, void* output, void* status) {
    auto& slots = pipelineSlots();
    const int count = parent.tiling->batch, operation = parent.tiling->operation & 255;
    const int inStride = InputStride(parent.tiling->parameterSet, operation),
              outStride = OutputStride(parent.tiling->parameterSet, operation);
    int chunk = 896;
    if (const char* raw = std::getenv("PQC_MLKEM_PIPELINE_CHUNK")) {
        char* end = nullptr;
        const long value = std::strtol(raw, &end, 10);
        if (!*raw || *end || value < 1 || value > 65536)
            return ACL_ERROR_INVALID_PARAM;
        chunk = int(value);
    }
    aclError error = ACL_ERROR_NONE;
    bool used[2] = {false, false};
    for (int first = 0, index = 0; first < count; first += chunk, ++index) {
        State& slot = slots[index % 2];
        const int active = std::min(chunk, count - first);
        used[index % 2] = true;
        slot.context = parent.context;
        slot.cores = parent.cores;
        slot.coefficientTables = parent.coefficientTables;
        if (slot.encNoisePoisoned) {
            error = ACL_ERROR_INVALID_PARAM;
            break;
        }
        if (!slot.stream) {
            error = aclrtCreateStream(&slot.stream);
            if (error != ACL_ERROR_NONE)
                break;
        }
        if (!slot.tiling) {
            error = aclrtMallocHost(reinterpret_cast<void**>(&slot.tiling), sizeof(*slot.tiling));
            if (error != ACL_ERROR_NONE)
                break;
            *slot.tiling = {};
        }
        if (!slot.end) {
            error = aclrtCreateEvent(&slot.end);
            if (error != ACL_ERROR_NONE)
                break;
        }
        if (index < 2) {
            error = aclrtStreamWaitEvent(slot.stream, parent.begin);
            if (error != ACL_ERROR_NONE)
                break;
        }
        if (slot.tiling->batch && slot.tiling->batch != active) {
            error = aclrtSynchronizeStream(slot.stream);
            if (error != ACL_ERROR_NONE)
                break;
        }
        *slot.tiling = *parent.tiling;
        slot.tiling->batch = active;
        slot.tiling->blocks = std::min(blocks, active);
        auto* chunkInput = static_cast<uint8_t*>(input) + size_t(first) * inStride;
        auto* chunkOutput = static_cast<uint8_t*>(output) + size_t(first) * outStride;
        auto* chunkStatus = static_cast<uint8_t*>(status) + size_t(first) * 32;
        error = aclrtMemcpyAsync(chunkInput,
                                 size_t(active) * inStride,
                                 parent.hostInput + size_t(first) * inStride,
                                 size_t(active) * inStride,
                                 ACL_MEMCPY_HOST_TO_DEVICE,
                                 slot.stream);
        if (error != ACL_ERROR_NONE)
            break;
        error = safeLaunchFlow(slot, slot.tiling->blocks, chunkInput, chunkOutput, chunkStatus);
        if (error != ACL_ERROR_NONE)
            break;
        error = eraseFlowScratch(slot);
        if (error != ACL_ERROR_NONE)
            break;
    }
    if (error == ACL_ERROR_NONE) {
        for (int index = 0; index < 2; ++index)
            if (used[index]) {
                auto& slot = slots[index];
                error = aclrtRecordEvent(slot.end, slot.stream);
                if (error != ACL_ERROR_NONE)
                    break;
                error = aclrtStreamWaitEvent(parent.stream, slot.end);
                if (error != ACL_ERROR_NONE)
                    break;
                error = aclrtResetEvent(slot.end, parent.stream);
                if (error != ACL_ERROR_NONE)
                    break;
            }
    }
    if (error != ACL_ERROR_NONE) {
        // Return only after every launched chain has drained. A failed drain
        // quarantines its slot and the parent, preserving allocation ownership.
        for (int index = 0; index < 2; ++index)
            if (used[index]) {
                auto& slot = slots[index];
                if (slot.stream && aclrtSynchronizeStream(slot.stream) != ACL_ERROR_NONE) {
                    slot.encNoisePoisoned = true;
                    parent.encNoisePoisoned = true;
                    continue;
                }
                if (slot.encNoiseCache &&
                    aclrtMemset(slot.encNoiseCache, slot.encNoiseBytes, 0, slot.encNoiseBytes) !=
                        ACL_ERROR_NONE) {
                    slot.encNoisePoisoned = true;
                    parent.encNoisePoisoned = true;
                }
                if (slot.matrix &&
                    aclrtMemset(slot.matrix, slot.matrixBytes, 0, slot.matrixBytes) !=
                        ACL_ERROR_NONE) {
                    slot.encNoisePoisoned = true;
                    parent.encNoisePoisoned = true;
                }
            }
    }
    return error;
}
/** clear：释放 stream/event/HBM/host staging，并擦除残留。 */
void clear(State& s) {
    if (s.encNoisePoisoned) {
        setError(s, "ML-KEM state quarantined; new process required");
        return;
    }
    if (&s == &state()) {
        for (auto& slot : pipelineSlots())
            if (slot.stream) {
                slot.coefficientTables = nullptr;
                clear(slot);
            }
    }
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    // Poison is terminal, including after backend_finalize destroys context.
    // Never touch stale context/stream/allocation addresses in this process.
    if (s.encNoisePoisoned) {
        setError(s, "ML-KEM state quarantined; new process required");
        return;
    }
#endif
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    if ((s.context && aclrtSetCurrentContext(s.context) != ACL_ERROR_NONE) ||
        (s.stream && aclrtSynchronizeStream(s.stream) != ACL_ERROR_NONE)) {
        s.encNoisePoisoned = true;
        setError(s, "ML-KEM cleanup drain failed; state quarantined");
        return;
    }
#else
    if (s.context)
        (void) aclrtSetCurrentContext(s.context);
#endif
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    if (s.encNoiseCache) {
        // A failed drain or zeroization quarantines the initialized state;
        // never free/reuse cache storage while a submitted kernel may use it.
        if (aclrtMemset(s.encNoiseCache, s.encNoiseBytes, 0, s.encNoiseBytes) != ACL_ERROR_NONE) {
            s.encNoisePoisoned = true;
            setError(s, "Encaps noise cleanup failed; state quarantined");
            return;
        }
        (void) aclrtFree(s.encNoiseCache);
        s.encNoiseCache = nullptr;
        s.encNoiseBytes = s.encNoiseUsedBytes = 0;
        s.encNoiseCube.Free();
        s.encNoiseCubeReady = false;
    }
#endif
#ifndef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    if (s.stream)
        (void) aclrtSynchronizeStream(s.stream);
#endif
    for (void* p : {s.batchInput, s.batchOutput})
        if (p) {
            (void) aclrtMemset(p, s.capacity * kBufferBytes, 0, s.capacity * kBufferBytes);
            (void) aclrtFree(p);
        }
    if (s.batchStatus)
        (void) aclrtFree(s.batchStatus);
    if (s.hostInput) {
        std::memset(s.hostInput, 0, s.capacity * kBufferBytes);
        (void) aclrtFreeHost(s.hostInput);
    }
    if (s.hostOutput) {
        std::memset(s.hostOutput, 0, s.capacity * kBufferBytes);
        (void) aclrtFreeHost(s.hostOutput);
    }
    if (s.hostStatus)
        (void) aclrtFreeHost(s.hostStatus);
    if (s.begin)
        (void) aclrtDestroyEvent(s.begin);
    if (s.end)
        (void) aclrtDestroyEvent(s.end);
    if (s.coefficientTables)
        (void) aclrtFree(s.coefficientTables);
#ifdef PQC_CUBE_SMALL_AVAILABLE
    s.cube.Free();
#endif
    if (s.matrix) {
        (void) aclrtMemset(s.matrix, s.matrixBytes, 0, s.matrixBytes);
        (void) aclrtFree(s.matrix);
    }
    s.matrix = nullptr;
    s.matrixBytes = 0;
    s.coefficientTables = nullptr;
    s.batchInput = s.batchOutput = s.batchStatus = nullptr;
    s.hostInput = s.hostOutput = nullptr;
    s.hostStatus = nullptr;
    s.capacity = 0;
    s.begin = s.end = nullptr;
    for (void* p : {s.input, s.output})
        if (p) {
            (void) aclrtMemset(p, kBufferBytes, 0, kBufferBytes);
            (void) aclrtFree(p);
        }
    if (s.status)
        (void) aclrtFree(s.status);
    if (s.tiling)
        (void) aclrtFreeHost(s.tiling);
    if (s.stream)
        (void) aclrtDestroyStream(s.stream);
    s.input = s.output = s.status = nullptr;
    s.tiling = nullptr;
    s.stream = nullptr;
    s.context = nullptr;
}
template <size_t N>
struct Bytes {
    std::array<uint8_t, N> value{};
    ~Bytes() {
        volatile uint8_t* p = value.data();
        for (size_t i = 0; i < N; ++i)
            p[i] = 0;
    }
};
} // namespace
extern "C" int pqc_mlkem_device_flow_enabled(void) {
    const char* value = std::getenv("PQC_MLKEM_DEVICE_FLOW");
    return value && std::strcmp(value, "1") == 0;
}
extern "C" int pqc_mlkem_flow_initialize(void) {
    auto& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    if (s.encNoisePoisoned) {
        setError(s, "ML-KEM state quarantined; new process required");
        return -1;
    }
#endif
    if (s.stream)
        return 0;
    s.error.clear();
    s.fallbackError = nullptr;
    // The existing backend owns aclInit/device/context. Initialize on the
    // calling thread before submitting API calls from worker threads.
    if (check(s, aclrtGetCurrentContext(&s.context), "ML-KEM get context") ||
        check(s, aclrtCreateStream(&s.stream), "ML-KEM create flow stream") ||
        check(s,
              aclrtMalloc(&s.input, kBufferBytes, ACL_MEM_MALLOC_NORMAL_ONLY),
              "ML-KEM allocate input") ||
        check(s,
              aclrtMalloc(&s.output, kBufferBytes, ACL_MEM_MALLOC_NORMAL_ONLY),
              "ML-KEM allocate output") ||
        check(
            s, aclrtMalloc(&s.status, 32, ACL_MEM_MALLOC_NORMAL_ONLY), "ML-KEM allocate status") ||
        check(s,
              aclrtMallocHost(reinterpret_cast<void**>(&s.tiling), sizeof(*s.tiling)),
              "ML-KEM allocate tiling")) {
        clear(s);
        return -1;
    }
    // 探测物理 AIV 数；950PR 期望 56，与 28 AIC 成对（混合核 1AIC+2AIV）
    int64_t cores = 0;
    if (check(s,
              aclrtGetDeviceInfo(0, ACL_DEV_ATTR_VECTOR_CORE_NUM, &cores),
              "ML-KEM query AIV cores") ||
        cores < 1 || cores > 2048) {
        clear(s);
        return -1;
    }
    s.cores = int(cores);
    const auto tables = pqc_mlkem_coeff::tables();
    if (check(s,
              aclrtMalloc(&s.coefficientTables, sizeof(tables), ACL_MEM_MALLOC_NORMAL_ONLY),
              "allocate coefficient tables") ||
        check(s,
              aclrtMemcpy(s.coefficientTables,
                          sizeof(tables),
                          tables.data(),
                          sizeof(tables),
                          ACL_MEMCPY_HOST_TO_DEVICE),
              "upload coefficient tables")) {
        clear(s);
        return -1;
    }
    return 0;
}
extern "C" void pqc_mlkem_flow_finalize(void) {
    auto& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    clear(s);
}
extern "C" const char* pqc_mlkem_flow_last_error(void) {
    auto& s = state();
    return s.fallbackError ? s.fallbackError : s.error.c_str();
}
// Diagnostic counters from the most recent serialized request; not a public API.
extern "C" void pqc_mlkem_flow_get_profile(int32_t out[8]) {
    auto& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    std::memcpy(out, s.profile.data(), sizeof(int32_t) * 8);
}
extern "C" int pqc_mlkem_flow_run(int parameter,
                                  int operation,
                                  uint8_t* pk,
                                  uint8_t* sk,
                                  uint8_t* ct,
                                  uint8_t* ss,
                                  const uint8_t* inputKey,
                                  const uint8_t* inputCt,
                                  const uint8_t* coins) {
    pqc_mlkem_encnoise_host::SingleCallGuard encNoiseSingleGuard;
    const char* diagnostic = std::getenv("PQC_MLKEM_FLOW_PROFILE");
    if (!diagnostic || std::strcmp(diagnostic, "1") != 0) {
        // A one-item launch has no coalescing delay. Reuse the pinned, ordered
        // transport so the latency API needs only one stream synchronization.
        pqc_mlkem_sizes_t sz{};
        if (pqc_mlkem_npu_sizes(static_cast<pqc_mlkem_parameter_t>(parameter), &sz) !=
                PQC_SUCCESS ||
            operation < 0 || operation > 2)
            return -1;
        pqc_mlkem_npu_batch_item_t item{operation == 0 ? pk : const_cast<uint8_t*>(inputKey),
                                        sz.public_key,
                                        operation == 0 ? sk : const_cast<uint8_t*>(inputKey),
                                        sz.secret_key,
                                        operation == 1 ? ct : const_cast<uint8_t*>(inputCt),
                                        sz.ciphertext,
                                        ss,
                                        32,
                                        coins,
                                        operation == 0 ? size_t(64) : size_t(32),
                                        PQC_ERROR_CRYPTO};
        const int code =
            pqc_mlkem_npu_execute_batch(static_cast<pqc_mlkem_parameter_t>(parameter),
                                        static_cast<pqc_mlkem_batch_operation_t>(operation),
                                        &item,
                                        1);
        if (code != PQC_SUCCESS)
            return -1;
        if (item.status != PQC_SUCCESS) {
            auto& s = state();
            std::lock_guard<std::mutex> lock(s.mutex);
            setError(s, "ML-KEM device input validation failed");
            return -1;
        }
        return 0;
    }
    auto& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    if (s.encNoisePoisoned) {
        setError(s, "ML-KEM state quarantined; new process required");
        return -1;
    }
#endif
    if (!s.stream) {
        setError(s, "ML-KEM flow is not initialized");
        return -1;
    }
    if ((parameter != 512 && parameter != 768 && parameter != 1024) || operation < 0 ||
        operation > 2) {
        setError(s, "invalid ML-KEM flow shape");
        return -1;
    }
    s.error.clear();
    s.fallbackError = nullptr;
    const int k = parameter == 512 ? 2 : parameter == 768 ? 3 : 4;
    const size_t pkBytes = 384 * k + 32, skBytes = 768 * k + 96,
                 ctBytes = parameter == 1024  ? 1568
                           : parameter == 768 ? 1088
                                              : 768;
    const bool compact = true;
    const size_t inputBytes = InputStride(parameter, operation),
                 outputBytes = OutputStride(parameter, operation);
    Bytes<kBufferBytes> input, output;
    if (operation == 0)
        std::memcpy(input.value.data() + kInputCoins, coins, 64);
    if (operation == 1) {
        std::memcpy(input.value.data() + kInputCoins, coins, 32);
        std::memcpy(input.value.data() + kInputPk, inputKey, pkBytes);
    }
    if (operation == 2) {
        std::memcpy(input.value.data(), inputKey, skBytes);
        std::memcpy(input.value.data() + skBytes, inputCt, ctBytes);
    }
    if (check(s, aclrtSetCurrentContext(s.context), "ML-KEM set context"))
        return -1;
    int code = 0;
    int32_t status[8] = {-1};
    if (check(s,
              aclrtMemcpy(
                  s.input, kBufferBytes, input.value.data(), inputBytes, ACL_MEMCPY_HOST_TO_DEVICE),
              "ML-KEM upload input"))
        code = -1;
    if (!code) {
        const char* diagnostic = std::getenv("PQC_MLKEM_FLOW_PROFILE");
        const bool profile = diagnostic && std::strcmp(diagnostic, "1") == 0;
        const char* ntt = std::getenv("PQC_MLKEM_COEFFICIENT_NTT");
        const bool coefficient = !ntt || std::strcmp(ntt, "0") != 0;
        const char* copyNtt = std::getenv("PQC_MLKEM_NTT_COPY");
        const bool direct = !copyNtt || std::strcmp(copyNtt, "1") != 0;
        *s.tiling = {parameter,
                     operation | fastFlags() | (profile ? 256 : 0) | (coefficient ? 512 : 0) |
                         (compact ? 1024 : 0) | (direct ? 2048 : 0) |
                         ((!std::getenv("PQC_MLKEM_VECTOR_BASE") ||
                           std::strcmp(std::getenv("PQC_MLKEM_VECTOR_BASE"), "0") != 0)
                              ? 4096
                              : 0) |
                         ((!std::getenv("PQC_MLKEM_PACKED_SAMPLING") ||
                           std::strcmp(std::getenv("PQC_MLKEM_PACKED_SAMPLING"), "0") != 0)
                              ? 8192
                              : 0) |
                         ((!std::getenv("PQC_MLKEM_FUSED_NTT") ||
                           std::strcmp(std::getenv("PQC_MLKEM_FUSED_NTT"), "0") != 0)
                              ? 16384
                              : 0),
                     1,
                     1};
        if (check(s, safeLaunchFlow(s, 1, s.input, s.output, s.status), "ML-KEM flow launch") ||
            check(s, aclrtSynchronizeStream(s.stream), "ML-KEM flow synchronize") ||
            check(s,
                  aclrtMemcpy(
                      status, sizeof(status), s.status, sizeof(status), ACL_MEMCPY_DEVICE_TO_HOST),
                  "ML-KEM flow status"))
            code = -1;
    }
    std::memcpy(s.profile.data(), status, sizeof(status));
    if (!code && status[0]) {
        setError(s, "ML-KEM device input validation failed");
        code = -1;
    }
    if (!code &&
        check(
            s,
            aclrtMemcpy(
                output.value.data(), outputBytes, s.output, outputBytes, ACL_MEMCPY_DEVICE_TO_HOST),
            "ML-KEM download output"))
        code = -1;
    // Erasure belongs to API timing and completes before a new request reuses buffers.
    if (check(s, aclrtMemset(s.input, kBufferBytes, 0, kBufferBytes), "ML-KEM erase input"))
        code = -1;
    if (check(s, aclrtMemset(s.output, kBufferBytes, 0, kBufferBytes), "ML-KEM erase output"))
        code = -1;
    if (code)
        return -1;
    if (operation == 0) {
        std::memcpy(pk, output.value.data() + kOutputPk, pkBytes);
        std::memcpy(sk, output.value.data() + pkBytes, skBytes);
    }
    if (operation == 1) {
        std::memcpy(ct, output.value.data(), ctBytes);
        std::memcpy(ss, output.value.data() + (operation == 1 ? ctBytes : 0), 32);
    }
    if (operation == 2)
        std::memcpy(ss, output.value.data() + (operation == 1 ? ctBytes : 0), 32);
    return 0;
}

extern "C" int pqc_mlkem_npu_batch_metrics(double* device_us, int* blocks) {
    if (!device_us || !blocks)
        return PQC_ERROR_INVALID_ARGUMENT;
    auto& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    *device_us = s.deviceUs;
    *blocks = s.lastBlocks;
    return PQC_SUCCESS;
}

extern "C" int pqc_mlkem_npu_execute_batch(pqc_mlkem_parameter_t parameter,
                                           pqc_mlkem_batch_operation_t operation,
                                           pqc_mlkem_npu_batch_item_t* items,
                                           size_t count) {
    if (!items || count < 1 || count > 65536 || operation < 0 || operation > 2)
        return PQC_ERROR_INVALID_ARGUMENT;
    pqc_mlkem_sizes_t sz{};
    if (pqc_mlkem_npu_sizes(parameter, &sz) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    auto& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    if (s.encNoisePoisoned) {
        setError(s, "ML-KEM state quarantined; new process required");
        s.deviceUs = 0;
        s.lastBlocks = 0;
        for (size_t i = 0; i < count; ++i)
            items[i].status = PQC_ERROR_CRYPTO;
        return PQC_ERROR_CRYPTO;
    }
#endif
    s.error.clear();
    s.fallbackError = nullptr;
    s.deviceUs = 0;
    s.lastBlocks = 0;
    for (size_t i = 0; i < count; ++i)
        items[i].status = PQC_ERROR_CRYPTO;
    if (!s.stream) {
        setError(s, "complete-device flow must be initialized");
        return PQC_ERROR_CRYPTO;
    }
    for (size_t i = 0; i < count; ++i) {
        auto& q = items[i];
        if ((operation == 0 &&
             (!q.public_key || q.public_key_size < sz.public_key || !q.secret_key ||
              q.secret_key_size < sz.secret_key || !q.coins || q.coins_size < 64)) ||
            (operation == 1 &&
             (!q.public_key || q.public_key_size < sz.public_key || !q.ciphertext ||
              q.ciphertext_size < sz.ciphertext || !q.shared_secret || q.shared_secret_size < 32 ||
              !q.coins || q.coins_size < 32)) ||
            (operation == 2 && (!q.secret_key || q.secret_key_size < sz.secret_key ||
                                !q.ciphertext || q.ciphertext_size < sz.ciphertext ||
                                !q.shared_secret || q.shared_secret_size < 32))) {
            setError(s, "invalid batch item buffer");
            return PQC_ERROR_BUFFER_SIZE;
        }
    }
    // blockDim：默认吃满可用 AIV（≤batch）；可用 PQC_MLKEM_BATCH_CORES 压核做对照
    int blocks = std::min(int(count), s.cores);
    if (const char* raw = std::getenv("PQC_MLKEM_BATCH_CORES")) {
        char* end = nullptr;
        long value = std::strtol(raw, &end, 10);
        if (!*raw || *end || value < 1 || value > s.cores) {
            setError(s, "PQC_MLKEM_BATCH_CORES exceeds available AIV cores");
            return PQC_ERROR_INVALID_ARGUMENT;
        }
        blocks = std::min(int(count), int(value));
    }
    if (check(s, aclrtSetCurrentContext(s.context), "batch set context"))
        return PQC_ERROR_CRYPTO;
    const size_t inputStride = InputStride(int(parameter), int(operation)),
                 outputStride = OutputStride(int(parameter), int(operation));
    const size_t bytes = count * kBufferBytes, inputBytes = count * inputStride,
                 outputBytes = count * outputStride, statusBytes = count * 32;
    if (count > s.capacity) {
        // Grow only the throughput workspace; single-request buffers stay small.
        for (void* p : {s.batchInput, s.batchOutput})
            if (p) {
                (void) aclrtMemset(p, s.capacity * kBufferBytes, 0, s.capacity * kBufferBytes);
                (void) aclrtFree(p);
            }
        if (s.batchStatus)
            (void) aclrtFree(s.batchStatus);
        if (s.hostInput) {
            std::memset(s.hostInput, 0, s.capacity * kBufferBytes);
            (void) aclrtFreeHost(s.hostInput);
        }
        if (s.hostOutput) {
            std::memset(s.hostOutput, 0, s.capacity * kBufferBytes);
            (void) aclrtFreeHost(s.hostOutput);
        }
        if (s.hostStatus)
            (void) aclrtFreeHost(s.hostStatus);
        s.batchInput = s.batchOutput = s.batchStatus = nullptr;
        s.hostInput = s.hostOutput = nullptr;
        s.hostStatus = nullptr;
        s.capacity = count;
        if (check(s,
                  aclrtMalloc(&s.batchInput, bytes, ACL_MEM_MALLOC_NORMAL_ONLY),
                  "allocate batch input") ||
            check(s,
                  aclrtMalloc(&s.batchOutput, bytes, ACL_MEM_MALLOC_NORMAL_ONLY),
                  "allocate batch output") ||
            check(s,
                  aclrtMalloc(&s.batchStatus, statusBytes, ACL_MEM_MALLOC_NORMAL_ONLY),
                  "allocate batch statuses") ||
            check(s,
                  aclrtMallocHost(reinterpret_cast<void**>(&s.hostInput), bytes),
                  "allocate batch staging input") ||
            check(s,
                  aclrtMallocHost(reinterpret_cast<void**>(&s.hostOutput), bytes),
                  "allocate batch staging output") ||
            check(s,
                  aclrtMallocHost(reinterpret_cast<void**>(&s.hostStatus), statusBytes),
                  "allocate batch staging statuses")) {
            clear(s);
            return PQC_ERROR_CRYPTO;
        }
    }
    if (!s.begin && (check(s, aclrtCreateEvent(&s.begin), "create begin event") ||
                     check(s, aclrtCreateEvent(&s.end), "create end event"))) {
        clear(s);
        return PQC_ERROR_CRYPTO;
    }
    std::memset(s.hostInput, 0, inputBytes);
    for (size_t i = 0; i < count; ++i) {
        auto& q = items[i];
        auto* in = s.hostInput + i * inputStride;
        if (operation == 0)
            std::memcpy(in + kInputCoins, q.coins, 64);
        if (operation == 1) {
            std::memcpy(in + kInputCoins, q.coins, 32);
            std::memcpy(in + kInputPk, q.public_key, sz.public_key);
        }
        if (operation == 2) {
            std::memcpy(in, q.secret_key, sz.secret_key);
            std::memcpy(in + sz.secret_key, q.ciphertext, sz.ciphertext);
        }
    }
    const char* ntt = std::getenv("PQC_MLKEM_COEFFICIENT_NTT");
    const bool coefficient = !ntt || std::strcmp(ntt, "0") != 0;
    const char* copyNtt = std::getenv("PQC_MLKEM_NTT_COPY");
    const bool direct = !copyNtt || std::strcmp(copyNtt, "1") != 0;
    *s.tiling = {int(parameter),
                 int(operation) | fastFlags() | (coefficient ? 512 : 0) | 1024 |
                     (direct ? 2048 : 0) |
                     ((!std::getenv("PQC_MLKEM_VECTOR_BASE") ||
                       std::strcmp(std::getenv("PQC_MLKEM_VECTOR_BASE"), "0") != 0)
                          ? 4096
                          : 0) |
                     ((!std::getenv("PQC_MLKEM_PACKED_SAMPLING") ||
                       std::strcmp(std::getenv("PQC_MLKEM_PACKED_SAMPLING"), "0") != 0)
                          ? 8192
                          : 0) |
                     ((!std::getenv("PQC_MLKEM_FUSED_NTT") ||
                       std::strcmp(std::getenv("PQC_MLKEM_FUSED_NTT"), "0") != 0)
                          ? 16384
                          : 0),
                 int(count),
                 blocks};
    const bool pipeline = pipelineEnabled(s);
    int failed =
        (!pipeline && check(s,
                            aclrtMemcpyAsync(s.batchInput,
                                             inputBytes,
                                             s.hostInput,
                                             inputBytes,
                                             ACL_MEMCPY_HOST_TO_DEVICE,
                                             s.stream),
                            "upload batch")) ||
        check(s, aclrtRecordEvent(s.begin, s.stream), "record begin") ||
        check(s,
              pipeline ? launchPipelinedBatch(s, blocks, s.batchInput, s.batchOutput, s.batchStatus)
                       : safeLaunchFlow(s, blocks, s.batchInput, s.batchOutput, s.batchStatus),
              "launch batch") ||
        check(s, aclrtRecordEvent(s.end, s.stream), "record end") ||
        check(s,
              aclrtMemcpyAsync(s.hostStatus,
                               statusBytes,
                               s.batchStatus,
                               statusBytes,
                               ACL_MEMCPY_DEVICE_TO_HOST,
                               s.stream),
              "download statuses") ||
        check(s,
              aclrtMemcpyAsync(s.hostOutput,
                               outputBytes,
                               s.batchOutput,
                               outputBytes,
                               ACL_MEMCPY_DEVICE_TO_HOST,
                               s.stream),
              "download batch");
    if (pipeline && s.encNoisePoisoned)
        return PQC_ERROR_CRYPTO;
    // Queue erasure in the same stream, then synchronize once for the whole batch.
    if (check(s, PqcEraseDevice(s.batchInput, inputBytes, s.stream, s.cores), "erase batch input"))
        failed = 1;
    if (check(
            s, PqcEraseDevice(s.batchOutput, outputBytes, s.stream, s.cores), "erase batch output"))
        failed = 1;
    if (!pipeline && (s.tiling->operation & 1048576)) {
        auto* address = static_cast<uint8_t*>(s.matrix);
        size_t length = s.matrixUsedBytes;
        const char* consume = std::getenv("PQC_MLKEM_MATRIX_CONSUME");
        if (consume && !std::strcmp(consume, "1") && operation != 0) {
            const size_t offset = count * MatrixStride(parameter);
            if (length >= offset) {
                address += offset;
                length -= offset;
            }
        }
        if (length &&
            check(s, PqcEraseDevice(address, length, s.stream, s.cores), "erase batch matrix"))
            failed = 1;
    }
#ifdef PQC_CUBE_SMALL_AVAILABLE
    if ((s.tiling->operation & 4194304) && check(s, s.cube.Erase(s.stream), "erase Cube scratch"))
        failed = 1;
#endif
#ifdef PQC_MLKEM_ENCAPS_NOISE_AVAILABLE
    bool encEraseFailed = false;
    if (s.encNoiseUsedBytes &&
        check(s,
              PqcEraseDevice(s.encNoiseCache, s.encNoiseUsedBytes, s.stream, s.cores),
              "erase Encaps noise cache")) {
        encEraseFailed = true;
        failed = 1;
    }
    const aclError batchDrain = aclrtSynchronizeStream(s.stream);
    if (check(s, batchDrain, "synchronize batch")) {
        failed = 1;
        s.encNoisePoisoned = true;
    } else if (encEraseFailed) {
        // The stream is now proven drained. A synchronous fallback covers an
        // erase-kernel launch error without freeing a live allocation.
        if (check(s,
                  aclrtMemset(s.encNoiseCache, s.encNoiseUsedBytes, 0, s.encNoiseUsedBytes),
                  "fallback erase Encaps noise cache"))
            s.encNoisePoisoned = true;
        else
            s.encNoiseUsedBytes = 0;
    } else
        s.encNoiseUsedBytes = 0;
#else
    if (check(s, aclrtSynchronizeStream(s.stream), "synchronize batch"))
        failed = 1;
#endif
    float elapsed = 0;
    if (!failed &&
        check(s, aclrtEventElapsedTime(&elapsed, s.begin, s.end), "batch device elapsed time"))
        failed = 1;
    if (!failed) {
        s.deviceUs = elapsed * 1000.;
        s.lastBlocks = blocks;
        for (size_t i = 0; i < count; ++i) {
            auto& q = items[i];
            const auto* out = s.hostOutput + i * outputStride;
            if (s.hostStatus[i * 8])
                continue;
            q.status = PQC_SUCCESS;
            if (operation == 0) {
                std::memcpy(q.public_key, out + kOutputPk, sz.public_key);
                std::memcpy(q.secret_key, out + sz.public_key, sz.secret_key);
            }
            if (operation == 1) {
                std::memcpy(q.ciphertext, out, sz.ciphertext);
                std::memcpy(q.shared_secret, out + (operation == 1 ? sz.ciphertext : 0), 32);
            }
            if (operation == 2)
                std::memcpy(q.shared_secret, out + (operation == 1 ? sz.ciphertext : 0), 32);
        }
    }
    PqcEraseHost(s.hostInput, inputBytes);
    PqcEraseHost(s.hostOutput, outputBytes);
    return failed ? PQC_ERROR_CRYPTO : PQC_SUCCESS;
}
