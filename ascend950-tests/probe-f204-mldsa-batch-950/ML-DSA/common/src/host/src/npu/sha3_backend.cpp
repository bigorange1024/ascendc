/**
 * SHA3 / Keccak Host 后端（对照源；批吞吐主路径旁路组件）。
 *
 * 职责：按 env 选择 baseline / cube / shared / tr4 等 launch 组合，
 * 为采样或独立 SHA3 基准提供 Host 包装。
 * 阅读 950 Sign/Verify 主路径时：优先 PqcMldsaBatchRuntime + independent_batch，
 * 勿把本文件每一段都当成现行批 KPI 路径。
 */
#include "pqc/sha3_batch.h"
#include "pqc/sha3_tiling.hpp"
#include "keccak_cube_tables.hpp"
#include "aclrtlaunch_keccak_cube.h"
#ifdef PQC_SHA3_TR4_KERNELS
#include "aclrtlaunch_keccak_cube_merged.h"
#include "aclrtlaunch_keccak_cube_tr4.h"
#endif
#ifdef PQC_SHA3_SHARED_KERNELS
#include "aclrtlaunch_keccak_shared48.h"
#include "aclrtlaunch_keccak_shared32.h"
#include "aclrtlaunch_keccak_shared48_fused.h"
#include "aclrtlaunch_keccak_shared32_fused.h"
#endif
#include "aclrtlaunch_keccak_sha3_baseline.h"
#include "tiling/platform/platform_ascendc.h"
#include <acl/acl.h>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>
#include <array>
#include <cstdio>
#include <cstdlib>

struct PqcSha3Context {
    PqcSha3Options options{};
    aclrtStream stream = nullptr;
    aclrtEvent begin = nullptr, end = nullptr;
    void *weights = nullptr, *input = nullptr, *output = nullptr, *scratch = nullptr,
         *dump = nullptr;
    size_t inputCapacity = 0, outputCapacity = 0, scratchCapacity = 0, dumpCapacity = 0,
           dumpBytes = 0;
    void *hostInput = nullptr, *hostOutput = nullptr;
    size_t hostInputCapacity = 0, hostOutputCapacity = 0;
    uint32_t maxGroups = 0;
    uint32_t maxAiv = 0;
    uint32_t cubeTileGroups = 0;
    uint32_t cubeResultLayout = 2;
    uint32_t cubeRoundStore = 1;
    uint32_t cubeThetaMode = 0;
    uint32_t cubeResultType = 0;
    uint32_t cubeByteNative = 2;
    uint32_t cubeBanks = 0, cubeSideNotify = 0, cubeUnitFlag = 0, cubeProfile = 0,
             cubeTranspose = 0, cubeMergeGather = 0;
    uint32_t cubeSharedN = 0, cubeSharedFused = 0, cubePipelineFlags = 0;
    std::string error;
};
namespace {
void Check(aclError e) {
    if (e != ACL_SUCCESS)
        throw std::runtime_error("ACL error " + std::to_string(e));
}
size_t Align(size_t n) {
    return (std::max<size_t>(n, 1) + 31) & ~size_t(31);
}
void Reserve(void** p, size_t& capacity, size_t bytes) {
    bytes = std::max<size_t>(bytes, 32);
    if (capacity >= bytes)
        return;
    if (*p) {
        Check(aclrtFree(*p));
        *p = nullptr;
        capacity = 0;
    }
    Check(aclrtMalloc(p, bytes, ACL_MEM_MALLOC_HUGE_FIRST));
    capacity = bytes;
}
void WipeHost(void* p, size_t bytes) {
    auto* words = static_cast<volatile uint64_t*>(p);
    for (size_t i = 0; i < bytes / 8; ++i)
        words[i] = 0;
}
void ReserveHost(void** p, size_t& capacity, size_t bytes) {
    bytes = Align(bytes);
    if (capacity >= bytes)
        return;
    if (*p) {
        WipeHost(*p, capacity);
        Check(aclrtFreeHost(*p));
        *p = nullptr;
        capacity = 0;
    }
    Check(aclrtMallocHost(p, bytes));
    capacity = bytes;
}
void Wipe(PqcSha3Context& c) {
    for (auto p : {std::pair<void*, size_t>{c.input, c.inputCapacity},
                   {c.output, c.outputCapacity},
                   {c.scratch, c.scratchCapacity},
                   {c.dump, c.dumpCapacity}})
        if (p.first)
            (void) aclrtMemset(p.first, p.second, 0, p.second);
}
} // namespace
extern "C" int pqc_sha3_create(PqcSha3Context** context, const PqcSha3Options* options) {
    if (!context || !options)
        return -1;
    *context = nullptr;
    auto* c = new PqcSha3Context;
    c->options = *options;
    try {
        if ((options->mapping != 2 && options->mapping != 3 && options->mapping != 4) ||
            options->local > 3 || options->pingpong > 1 || options->debug > 2 ||
            options->packedVector > 6)
            throw std::runtime_error("invalid SHA3 options");
        auto* platform = platform_ascendc::PlatformAscendCManager::GetInstance();
        if (!platform)
            throw std::runtime_error("cannot query installed platform");
        // Platform files describe the full SoC. A cloud instance may expose
        // fewer cores and reserve UB for the kernel stack. MIX handshakes
        // require all participating cores to be resident at the same time.
        int32_t device = 0;
        int64_t cubeCores = 0, vectorCores = 0, ubBytes = 0;
        Check(aclrtGetDevice(&device));
        Check(aclrtGetDeviceInfo(device, ACL_DEV_ATTR_CUBE_CORE_NUM, &cubeCores));
        Check(aclrtGetDeviceInfo(device, ACL_DEV_ATTR_VECTOR_CORE_NUM, &vectorCores));
        Check(aclrtGetDeviceInfo(device, ACL_DEV_ATTR_UBUF_PER_VECTOR_CORE, &ubBytes));
        c->maxGroups = std::min<int64_t>(cubeCores, vectorCores / 2);
        c->maxAiv = vectorCores;
        if (const char* tile = std::getenv("PQC_SHA3_TILE_GROUPS")) {
            c->cubeTileGroups = static_cast<uint32_t>(std::stoul(tile));
            if (c->cubeTileGroups != 1 && c->cubeTileGroups != 2 && c->cubeTileGroups != 4)
                throw std::runtime_error("PQC_SHA3_TILE_GROUPS must be 1, 2 or 4");
        }
        if (ubBytes < 200 * 1024)
            throw std::runtime_error("insufficient UB for Cube SHA3 buffers");
        if (const char* layout = std::getenv("PQC_SHA3_RESULT_LAYOUT")) {
            if (std::string(layout) == "column")
                c->cubeResultLayout = 1;
            else if (std::string(layout) == "column16")
                c->cubeResultLayout = 2;
            else if (std::string(layout) == "row")
                c->cubeResultLayout = 0;
            else
                throw std::runtime_error("PQC_SHA3_RESULT_LAYOUT must be row, column or column16");
        }
        if (const char* store = std::getenv("PQC_SHA3_ROUND_STORE")) {
            if (std::string(store) == "transpose")
                c->cubeRoundStore = 1;
            else if (std::string(store) == "scatter")
                c->cubeRoundStore = 0;
            else
                throw std::runtime_error("PQC_SHA3_ROUND_STORE must be scatter or transpose");
        }
        if (const char* theta = std::getenv("PQC_SHA3_THETA_MODE")) {
            if (std::string(theta) == "expanded")
                c->cubeThetaMode = 0;
            else if (std::string(theta) == "columns")
                c->cubeThetaMode = 1;
            else
                throw std::runtime_error("PQC_SHA3_THETA_MODE must be expanded or columns");
        }
        if (options->mapping == 4) {
            c->cubeResultType = 1;
            c->cubeByteNative = 1;
        }
        if (const char* type = std::getenv("PQC_SHA3_RESULT_TYPE")) {
            if (std::string(type) == "uint8")
                c->cubeResultType = 1;
            else if (std::string(type) != "int32")
                throw std::runtime_error("PQC_SHA3_RESULT_TYPE must be int32 or uint8");
        }
        if (const char* vf = std::getenv("PQC_SHA3_BYTE_VF")) {
            if (std::string(vf) == "u32")
                c->cubeByteNative = 0;
            else if (std::string(vf) == "native")
                c->cubeByteNative = 1;
            else if (std::string(vf) == "gather")
                c->cubeByteNative = 2;
            else
                throw std::runtime_error("PQC_SHA3_BYTE_VF must be native, gather or u32");
        }
        if (const char* banks = std::getenv("PQC_SHA3_BANKS")) {
            c->cubeBanks = static_cast<uint32_t>(std::stoul(banks));
            if (c->cubeBanks != 1 && c->cubeBanks != 2 && c->cubeBanks != 4)
                throw std::runtime_error("PQC_SHA3_BANKS must be 1, 2 or 4");
        }
        if (const char* profile = std::getenv("PQC_SHA3_PROFILE"))
            c->cubeProfile = std::stoul(profile);
        if (c->cubeProfile && !PQC_SHA3_ROUND_PROFILE)
            throw std::runtime_error("profile requires a SHA3_ROUND_PROFILE=ON diagnostic build");
        if (c->cubeProfile == 2 && !PQC_SHA3_DETAILED_PROFILE)
            throw std::runtime_error("profile 2 requires SHA3_DETAILED_PROFILE=ON");
        if (c->cubeProfile > 2)
            throw std::runtime_error("PQC_SHA3_PROFILE must be 0, 1 or 2");
        if (const char* v = std::getenv("PQC_SHA3_TRANSPOSE"))
            c->cubeTranspose = std::stoul(v);
        if (const char* v = std::getenv("PQC_SHA3_MERGE_GATHER"))
            c->cubeMergeGather = std::stoul(v);
        if (const char* v = std::getenv("PQC_SHA3_SHARED_N"))
            c->cubeSharedN = std::stoul(v);
        if (const char* v = std::getenv("PQC_SHA3_SHARED_FUSED"))
            c->cubeSharedFused = std::stoul(v);
        if (const char* v = std::getenv("PQC_SHA3_PIPELINE_FLAGS"))
            c->cubePipelineFlags = std::stoul(v);
        if (c->cubePipelineFlags > 3 ||
            (c->cubePipelineFlags && (!c->cubeSharedN || c->cubeUnitFlag)))
            throw std::runtime_error("pipeline flags 0..3 require shared theta and unitFlag=0");
        if ((c->cubeSharedN != 0 && c->cubeSharedN != 32 && c->cubeSharedN != 48) ||
            c->cubeSharedFused > 1)
            throw std::runtime_error("shared N must be 0/32/48 and fused 0/1");
        if (c->cubeSharedN && (options->mapping != 4 || options->packedVector || c->cubeTranspose ||
                               c->cubeThetaMode || !c->cubeResultLayout || !c->cubeResultType ||
                               c->cubeByteNative != 1))
            throw std::runtime_error("shared theta requires R4 expanded byte-native Cube, original "
                                     "direction and column output");
        if (c->cubeSharedN && c->cubeProfile == 2)
            throw std::runtime_error("shared theta supports ordinary profile 1 only");
#ifndef PQC_SHA3_SHARED_KERNELS
        if (c->cubeSharedN)
            throw std::runtime_error("shared kernels require standalone keccak_cube build");
#endif
        if (c->cubeTranspose > 1 || c->cubeMergeGather > 1)
            throw std::runtime_error("transpose/merge toggles must be 0 or 1");
        if (c->cubeTranspose && (options->mapping != 4 || options->packedVector ||
                                 c->cubeByteNative != 1 || !c->cubeResultType || c->cubeThetaMode))
            throw std::runtime_error("transpose requires R4 expanded byte-native Cube");
        if ((c->cubeMergeGather || c->cubeProfile == 2) &&
            (options->mapping != 4 || options->packedVector || c->cubeByteNative != 1))
            throw std::runtime_error("merge/detailed diagnostics require R4 byte-native Cube");
#ifndef PQC_SHA3_TR4_KERNELS
        if (c->cubeTranspose || c->cubeMergeGather)
            throw std::runtime_error(
                "experimental kernels require the standalone keccak_cube build");
#endif
        if (c->cubeTranspose)
            c->cubeResultLayout = 3;
        if (const char* side = std::getenv("PQC_SHA3_SIDE_NOTIFY"))
            c->cubeSideNotify = std::stoul(side);
        if (const char* unit = std::getenv("PQC_SHA3_UNIT_FLAG"))
            c->cubeUnitFlag = std::stoul(unit);
        if (c->cubeSideNotify > 1 || c->cubeUnitFlag > 1)
            throw std::runtime_error("side/unit toggles must be 0 or 1");
        if ((c->cubeBanks == 4 || c->cubeUnitFlag) && options->packedVector == 0 &&
            options->mapping != 4)
            throw std::runtime_error("four banks/unitFlag are restricted to R4 byte Cube");
        if (options->packedVector == 4)
            c->cubeThetaMode = 2;
        if (c->cubeResultType && options->packedVector != 2 && options->packedVector != 3 &&
            options->packedVector != 5 && options->packedVector != 6 &&
            (options->packedVector || (options->mapping != 2 && options->mapping != 4) ||
             c->cubeThetaMode || !c->cubeResultLayout || !c->cubeRoundStore))
            throw std::runtime_error("byte result requires Direct-2 expanded Cube with column "
                                     "layout and transpose stores");
        if (c->cubeResultType && c->cubeByteNative == 2 && c->cubeResultLayout != 2)
            throw std::runtime_error("byte gather VF requires column16 result layout");
        if (options->mapping == 4 && (options->packedVector || !c->cubeResultType ||
                                      c->cubeThetaMode || c->cubeByteNative == 2))
            throw std::runtime_error("R4 requires expanded byte Cube with native or u32 VF");
        if (c->cubeThetaMode && (!c->cubeResultLayout || !c->cubeRoundStore))
            throw std::runtime_error("column theta requires column layout and transpose stores");
        std::fprintf(stderr,
                     "sha3_device_limits cube=%u vector=%u ub_bytes=%lld\n",
                     c->maxGroups,
                     c->maxAiv,
                     static_cast<long long>(ubBytes));
        if (!c->maxGroups || (options->groups && options->groups > c->maxGroups))
            throw std::runtime_error("requested groups exceed actual AIC count");
        if (options->groups) {
            c->maxGroups = options->groups;
            c->maxAiv = std::min(c->maxAiv, 2 * options->groups);
        }
        if (!c->maxAiv)
            throw std::runtime_error("cannot query AIV count");
        Check(aclrtCreateStream(&c->stream));
        Check(aclrtCreateEvent(&c->begin));
        Check(aclrtCreateEvent(&c->end));
        const auto weights = ascend_pqc::sha3::ThetaKernelConstants(
            options->mapping, options->packedVector == 1, c->cubeThetaMode);
        Check(aclrtMalloc(&c->weights, weights.size(), ACL_MEM_MALLOC_HUGE_FIRST));
        Check(aclrtMemcpy(
            c->weights, weights.size(), weights.data(), weights.size(), ACL_MEMCPY_HOST_TO_DEVICE));
        *context = c;
        return 0;
    } catch (const std::exception& e) {
        c->error = e.what();
        *context = c;
        return -1; // caller can read error and destroy
    }
}
extern "C" void pqc_sha3_destroy(PqcSha3Context* c) {
    if (!c)
        return;
    if (c->stream)
        (void) aclrtSynchronizeStream(c->stream);
    Wipe(*c);
    for (void* p : {c->input, c->output, c->scratch, c->weights, c->dump})
        if (p)
            (void) aclrtFree(p);
    if (c->hostInput) {
        WipeHost(c->hostInput, c->hostInputCapacity);
        (void) aclrtFreeHost(c->hostInput);
    }
    if (c->hostOutput) {
        WipeHost(c->hostOutput, c->hostOutputCapacity);
        (void) aclrtFreeHost(c->hostOutput);
    }
    if (c->begin)
        (void) aclrtDestroyEvent(c->begin);
    if (c->end)
        (void) aclrtDestroyEvent(c->end);
    if (c->stream)
        (void) aclrtDestroyStream(c->stream);
    delete c;
}
extern "C" const char* pqc_sha3_error(const PqcSha3Context* c) {
    return c ? c->error.c_str() : "null SHA3 context";
}
extern "C" int pqc_sha3_debug_copy(PqcSha3Context* c, uint8_t* out, size_t bytes) {
    if (!c || !out || !c->dumpBytes || bytes != c->dumpBytes)
        return -1;
    try {
        Check(aclrtMemcpy(out, bytes, c->dump, bytes, ACL_MEMCPY_DEVICE_TO_HOST));
        return 0;
    } catch (const std::exception& e) {
        c->error = e.what();
        return -1;
    }
}
extern "C" int pqc_sha3_batch(PqcSha3Context* c,
                              PqcSha3Algorithm algorithm,
                              const uint8_t* in,
                              size_t inBytes,
                              uint8_t* out,
                              size_t outBytes,
                              size_t batch,
                              PqcSha3Timing* timing) {
    if (!c || !timing)
        return -1;
    *timing = {};
    const auto start = std::chrono::steady_clock::now();
    try {
        if (!c->stream || !c->weights || !batch || batch > UINT32_MAX / 200 ||
            inBytes > UINT32_MAX - 1024 || outBytes > UINT32_MAX - 1024 || (inBytes && !in) ||
            (outBytes && !out))
            throw std::runtime_error("invalid SHA3 buffers/lengths");
        const uint32_t rates[] = {168, 136, 144, 136, 104, 72};
        const uint32_t digests[] = {0, 0, 28, 32, 48, 64};
        const unsigned alg = static_cast<unsigned>(algorithm);
        if (c->options.mapping == 4 && alg >= 7)
            throw std::runtime_error(
                "R4 raw theta/MMAD probe uses the independent REQ8/mapping tests");
        if (alg > 8)
            throw std::runtime_error("invalid algorithm");
        if (c->options.local > 1 && alg != 8 && !(c->options.debug && alg == 6))
            throw std::runtime_error(
                "split transport is only allowed for raw MMAD or debug permutation diagnostics");
        if (alg >= 2 && alg <= 5 && outBytes != digests[alg])
            throw std::runtime_error("incorrect SHA3 digest length");
        if (alg >= 6 && (inBytes != 200 || (alg != 8 && outBytes != 200)))
            throw std::runtime_error("permutation requires 200 bytes/state");
        if (c->options.debug && alg != 6)
            throw std::runtime_error("debug only supported for full permutation");
        if (alg == 8 && c->options.packedVector)
            throw std::runtime_error("MMAD probe requires Cube");
        if (c->options.packedVector >= 2 && (alg > 6 || c->options.debug))
            throw std::runtime_error(
                "vector baseline supports hash/permutation without round dump");
        const uint32_t banks =
            !c->options.packedVector && c->cubeBanks ? c->cubeBanks : (c->options.pingpong ? 2 : 1);
        const size_t packed = (batch + c->options.mapping - 1) / c->options.mapping;
        uint32_t tileGroups = 1;
        if ((!c->options.packedVector || c->options.packedVector == 4) && !c->options.debug &&
            alg < 7) {
            if (c->cubeTileGroups)
                tileGroups = c->cubeTileGroups;
            else if (packed >= size_t(2 * banks * c->maxGroups) * 4)
                tileGroups = 4;
            else if (packed >= size_t(2 * banks * c->maxGroups) * 2)
                tileGroups = 2;
        }
        if (c->cubeTranspose || c->cubeSharedN)
            tileGroups = 4; // fixed M256 shared consumer, including debug
        const uint32_t groups =
            (c->options.packedVector == 2 || c->options.packedVector == 3 ||
             c->options.packedVector == 5 || c->options.packedVector == 6)
                ? std::min<size_t>(c->maxAiv,
                                   (batch + (c->options.packedVector == 2 ? 1 : 64) - 1) /
                                       (c->options.packedVector == 2 ? 1 : 64))
                : std::min<size_t>(c->maxGroups,
                                   (packed + 2 * banks * tileGroups - 1) /
                                       (2 * banks * tileGroups));
        const size_t inputStride = Align(inBytes), outputStride = Align(outBytes);
        const size_t inputSize = inputStride * batch;
        const size_t outputSize =
            alg == 8 ? packed * 64 * (c->options.mapping == 2 ? 32 : 64) * 4 : outputStride * batch;
        if (alg == 8 && outBytes != outputSize)
            throw std::runtime_error(
                "probe outputBytes must equal packedGroups*64*N*sizeof(INT32)");
        PqcSha3Tiling t{
            static_cast<uint32_t>(batch),
            static_cast<uint32_t>(inBytes),
            static_cast<uint32_t>(outBytes),
            static_cast<uint32_t>(inputStride),
            static_cast<uint32_t>(outputStride),
            groups,
            c->options.mapping,
            c->options.local,
            banks,
            alg < 6 ? rates[alg] : 200U,
            alg < 2 ? 31U : 6U,
            alg < 6 ? 0U : alg - 5,
            c->options.debug,
            c->options.packedVector,
            tileGroups,
            (!c->options.packedVector || c->options.packedVector == 4) && alg < 7
                ? (tileGroups == 1 && c->cubeResultLayout == 2 ? 1U : c->cubeResultLayout)
                : 0U,
            (!c->options.packedVector || c->options.packedVector == 4) ? c->cubeRoundStore : 0U,
            (!c->options.packedVector || c->options.packedVector == 4) && alg < 7 ? c->cubeThetaMode
                                                                                  : 0U,
            !c->options.packedVector ? c->cubeProfile : 0U,
            !c->options.packedVector ? c->cubeSideNotify : 0U,
            !c->options.packedVector ? c->cubeUnitFlag : 0U,
            c->cubeByteNative,
            !c->options.packedVector && alg < 7 ? c->cubeResultType : 0U};
        t.cubePipelineFlags = c->cubePipelineFlags;
        if (t.mapping == 4) {
            const size_t cubeUb =
                ascend_pqc::sha3::UbPrefix +
                banks * (64 * tileGroups * 32 +
                         64 * tileGroups * (c->cubeSharedN ? c->cubeSharedN : 128)) +
                2 * ascend_pqc::sha3::PackedBytes + 25 * 256 + 25 * 256 +
                ascend_pqc::sha3::CubeIndexBytes + 24 * 256 + 4 * 224 +
                ascend_pqc::sha3::CubeByteIndexBytes;
            int32_t device = 0;
            int64_t available = 0;
            Check(aclrtGetDevice(&device));
            Check(aclrtGetDeviceInfo(device, ACL_DEV_ATTR_UBUF_PER_VECTOR_CORE, &available));
            if (cubeUb > size_t(available))
                throw std::runtime_error("R4 bank configuration exceeds available UB");
        }
        Reserve(&c->input, c->inputCapacity, inputSize);
        Reserve(&c->output, c->outputCapacity, outputSize);
        const size_t cubeN = c->cubeSharedN ? c->cubeSharedN
                             : t.cubeThetaMode
                                 ? 16
                                 : (t.mapping == 4 ? 128 : (t.mapping == 2 ? 32 : 64));
        const size_t cubeK = t.cubeThetaMode ? 32 : (t.mapping == 2 ? 64 : 32);
        const size_t scratchStride =
            ascend_pqc::sha3::AddressExchangeBytes +
            2 * banks * tileGroups * (64 * cubeK + 64 * cubeN * (t.cubeResultType ? 1 : 4));
        Reserve(&c->scratch, c->scratchCapacity, groups * scratchStride);
        c->dumpBytes = c->options.debug ? packed * 24 * ascend_pqc::sha3::PackedBytes : 0;
        Reserve(&c->dump, c->dumpCapacity, c->dumpBytes);
        ReserveHost(&c->hostInput, c->hostInputCapacity, inputSize);
        ReserveHost(&c->hostOutput, c->hostOutputCapacity, outputSize);
        auto* paddedInput = static_cast<uint8_t*>(c->hostInput);
        auto* paddedOutput = static_cast<uint8_t*>(c->hostOutput);
        if (inBytes && inputStride == inBytes)
            std::memcpy(paddedInput, in, inputSize);
        else {
            std::memset(paddedInput, 0, inputSize);
            if (inBytes)
                for (size_t i = 0; i < batch; ++i)
                    std::memcpy(paddedInput + i * inputStride, in + i * inBytes, inBytes);
        }
        Check(aclrtMemcpyAsync(
            c->input, inputSize, paddedInput, inputSize, ACL_MEMCPY_HOST_TO_DEVICE, c->stream));
        // Complete hash/permutation kernels overwrite every requested byte.
        // Large aclrtMemsetAsync calls can dominate XOF API time; padding is
        // never returned to the caller. Diagnostic probes still start at zero.
        if (alg >= 7 || c->options.debug)
            Check(aclrtMemsetAsync(c->output, outputSize, 0, outputSize, c->stream));
        Check(aclrtRecordEvent(c->begin, c->stream));
        if (c->options.packedVector == 2 || c->options.packedVector == 3 ||
            c->options.packedVector == 5 || c->options.packedVector == 6)
            Check(ACLRT_LAUNCH_KERNEL(keccak_sha3_baseline)(
                groups, c->stream, c->input, c->output, &t));
#ifdef PQC_SHA3_TR4_KERNELS
        else if (c->cubeTranspose)
            Check(ACLRT_LAUNCH_KERNEL(keccak_cube_tr4)(
                groups, c->stream, c->input, c->output, c->weights, c->scratch, c->dump, &t));
        else if (c->cubeMergeGather && !c->cubeSharedN)
            Check(ACLRT_LAUNCH_KERNEL(keccak_cube_merged)(
                groups, c->stream, c->input, c->output, c->weights, c->scratch, c->dump, &t));
#endif
#ifdef PQC_SHA3_SHARED_KERNELS
        else if (c->cubeSharedN == 48 && c->cubeSharedFused)
            Check(ACLRT_LAUNCH_KERNEL(keccak_shared48_fused)(
                groups, c->stream, c->input, c->output, c->weights, c->scratch, c->dump, &t));
        else if (c->cubeSharedN == 32 && c->cubeSharedFused)
            Check(ACLRT_LAUNCH_KERNEL(keccak_shared32_fused)(
                groups, c->stream, c->input, c->output, c->weights, c->scratch, c->dump, &t));
        else if (c->cubeSharedN == 48)
            Check(ACLRT_LAUNCH_KERNEL(keccak_shared48)(
                groups, c->stream, c->input, c->output, c->weights, c->scratch, c->dump, &t));
        else if (c->cubeSharedN == 32)
            Check(ACLRT_LAUNCH_KERNEL(keccak_shared32)(
                groups, c->stream, c->input, c->output, c->weights, c->scratch, c->dump, &t));
#endif
        else
            Check(ACLRT_LAUNCH_KERNEL(keccak_cube)(
                groups, c->stream, c->input, c->output, c->weights, c->scratch, c->dump, &t));
        Check(aclrtRecordEvent(c->end, c->stream));
        Check(aclrtMemcpyAsync(
            paddedOutput, outputSize, c->output, outputSize, ACL_MEMCPY_DEVICE_TO_HOST, c->stream));
        Check(aclrtSynchronizeStream(c->stream));
        float elapsed = 0;
        Check(aclrtEventElapsedTime(&elapsed, c->begin, c->end));
        if (t.cubeProfile)
            for (uint32_t g = 0; g < groups; ++g)
                for (uint32_t slot = 0; slot < 3; ++slot) {
                    std::array<uint64_t, 13> counts{};
                    const size_t countBytes =
                        (PQC_SHA3_DETAILED_PROFILE ? 13 : 9) * sizeof(uint64_t);
                    Check(aclrtMemcpy(counts.data(),
                                      sizeof(counts),
                                      static_cast<uint8_t*>(c->scratch) + g * scratchStride +
                                          slot * ascend_pqc::sha3::AddressSlotBytes + 256,
                                      countBytes,
                                      ACL_MEMCPY_DEVICE_TO_HOST));
                    std::fprintf(
                        stderr,
                        "sha3_round_profile group=%u side=%d rounds=%llu ready_wait_ticks=%llu "
                        "intervals=%llu interval_ticks=%llu interval_max_ticks=%llu receives=%llu "
                        "result_wait_ticks=%llu vf_ticks=%llu publish_ticks=%llu qxor_ticks=%llu "
                        "rho_ticks=%llu chi_ticks=%llu transpose_ticks=%llu\n",
                        g,
                        int(slot) - 1,
                        static_cast<unsigned long long>(counts[0]),
                        static_cast<unsigned long long>(counts[1]),
                        static_cast<unsigned long long>(counts[2]),
                        static_cast<unsigned long long>(counts[3]),
                        static_cast<unsigned long long>(counts[4]),
                        static_cast<unsigned long long>(counts[5]),
                        static_cast<unsigned long long>(counts[6]),
                        static_cast<unsigned long long>(counts[7]),
                        static_cast<unsigned long long>(counts[8]),
                        static_cast<unsigned long long>(counts[9]),
                        static_cast<unsigned long long>(counts[10]),
                        static_cast<unsigned long long>(counts[11]),
                        static_cast<unsigned long long>(counts[12]));
                }
        if ((alg == 8 || c->options.debug) && c->options.local) {
            std::array<uint32_t, ascend_pqc::sha3::AddressExchangeBytes / 4> addresses{};
            Check(aclrtMemcpy(addresses.data(),
                              sizeof(addresses),
                              c->scratch,
                              sizeof(addresses),
                              ACL_MEMCPY_DEVICE_TO_HOST));
            constexpr size_t slot = ascend_pqc::sha3::AddressSlotBytes / 4;
            std::fprintf(stderr,
                         "probe_local_addresses group=0 l1=%u aic_ub_proxy=%u,%u aiv0_ub=%u,%u "
                         "aiv1_ub=%u,%u\n",
                         addresses[0],
                         addresses[1],
                         addresses[2],
                         addresses[slot],
                         addresses[slot + 1],
                         addresses[2 * slot],
                         addresses[2 * slot + 1]);
            std::fprintf(stderr,
                         "probe_aiv_buffers state=%u index=%u rc=%u input=%u\n",
                         addresses[slot + 2],
                         addresses[slot + 3],
                         addresses[slot + 4],
                         addresses[slot + 5]);
            std::fprintf(stderr,
                         "probe_consumed_addresses peer_ub=%u,%u,%u,%u peer_l1=%u,%u\n",
                         addresses[8],
                         addresses[9],
                         addresses[10],
                         addresses[11],
                         addresses[slot + 6],
                         addresses[2 * slot + 6]);
        }
        if (alg == 8 || (outBytes && outputStride == outBytes))
            std::memcpy(out, paddedOutput, outputSize);
        else if (outBytes)
            for (size_t i = 0; i < batch; ++i)
                std::memcpy(out + i * outBytes, paddedOutput + i * outputStride, outBytes);
        timing->deviceMs = elapsed;
        timing->groups = groups;
        timing->launches = 1;
        timing->permutations =
            alg >= 6 ? (alg == 6 ? batch : 0)
                     : batch * (inBytes / t.rate + 1 + (outBytes ? ((outBytes - 1) / t.rate) : 0));
        timing->workspaceBytes =
            c->scratchCapacity + c->inputCapacity + c->outputCapacity + c->dumpCapacity;
        timing->cubeM = c->options.packedVector ? 0U : c->cubeTranspose ? 128U : 64 * tileGroups;
        timing->transpose = c->cubeTranspose;
        timing->mergeGather = c->cubeMergeGather;
        timing->sharedN = c->cubeSharedN;
        timing->sharedFused = c->cubeSharedN ? c->cubeSharedFused : 0U;
        timing->pipelineFlags = c->cubePipelineFlags;
        timing->resultLayout = t.cubeResultLayout;
        timing->roundStore = t.cubeRoundStore;
        timing->banks = t.banks;
        timing->byteVf = t.cubeByteNative;
        timing->sideNotify = t.cubeSideNotify;
        timing->unitFlag = t.cubeUnitFlag;
        timing->resultType = t.cubeResultType;
        timing->thetaMode = t.cubeThetaMode;
        timing->cubeN = c->options.packedVector ? 0U
                        : c->cubeTranspose      ? 256U
                                                : static_cast<uint32_t>(cubeN);
        timing->hostMs =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                .count();
        c->error.clear();
        return 0;
    } catch (const std::exception& e) {
        if (c->stream)
            (void) aclrtSynchronizeStream(c->stream);
        c->error = e.what();
        return -1;
    }
}
