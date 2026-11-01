/**
 * @file main.cpp
 * @brief Host：KeyGen 基线 / 行分片 / Â-poly 分片 / PREP-S 分片（禁 SyncAll）。
 *
 * DSA_KEYGEN_ROW_SHARD=1  → PREP → 行SHARD → REDUCE
 * DSA_KEYGEN_POLY_SHARD=1 → PREP → Â-SHARD → 行matvec → REDUCE
 * DSA_KEYGEN_PREP_SHARD=1 → 与上叠加：PREP 拆成 seed + ExpandS/NTT 分片
 * MULTI_INST=N：分片核数（单槽）；基线时为实例数。
 */
#include "data_utils.h"
#include "params.hpp"
#include "vendor/aiv_ntt/generated/constants.hpp"
#include "vendor/aiv_ntt/generated/tables.hpp"
#include "vendor/aiv_ntt/generated/intt_tables.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_mldsa_keygen_gm.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR workspace,
                                   uint32_t nInst, uint32_t nIters, uint32_t phase);
#endif

namespace {
constexpr size_t kSeedBytes = mldsa44_device::kSeedBytes;
constexpr size_t kPkBytes = mldsa44_device::kPublicKeyBytes;
constexpr size_t kSkBytes = mldsa44_device::kSecretKeyBytes;
constexpr size_t kWsBytes = mldsa44_device::kWorkspaceBytes;

uint32_t ParseU32Env(const char *name, uint32_t def, uint32_t lo, uint32_t hi)
{
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') {
        return def;
    }
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || *end != '\0' || v < lo || v > hi) {
        std::printf("[FATAL] %s invalid: %s\n", name, e);
        std::exit(2);
    }
    return static_cast<uint32_t>(v);
}

bool EnvFlagOn(const char *name)
{
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') {
        return false;
    }
    return std::strcmp(e, "1") == 0 || std::strcmp(e, "true") == 0 || std::strcmp(e, "ON") == 0 ||
           std::strcmp(e, "on") == 0;
}

void FillAivNttTables(uint8_t *wsBytes)
{
    auto *ws = reinterpret_cast<int32_t *>(wsBytes);
    std::memcpy(ws + mldsa44_device::kWsAivRoots, single_ntt::kDsaRoots,
                sizeof(int32_t) * mldsa44_device::kAivRootWords);
    std::memcpy(ws + mldsa44_device::kWsAivMap, single_ntt::kDsaPermutations,
                sizeof(uint32_t) * mldsa44_device::kAivMapWords);
    std::memcpy(ws + mldsa44_device::kWsAivInttRoots, single_ntt::kInttRoots,
                sizeof(int32_t) * mldsa44_device::kAivRootWords);
    std::memcpy(ws + mldsa44_device::kWsAivInttScale, single_ntt::kInttScaleF,
                sizeof(int32_t) * mldsa44_device::kAivInttScaleWords);
    std::memcpy(ws + mldsa44_device::kWsAivInttMap, single_ntt::kInttPermutations,
                sizeof(uint32_t) * mldsa44_device::kAivMapWords);
}

#ifdef ASCENDC_CPU_DEBUG
void Launch(uint32_t blockDim, uint8_t *seed, uint8_t *pk, uint8_t *sk, uint8_t *ws, uint32_t nCores,
            uint32_t nItersHint, uint32_t phase)
{
    ICPU_RUN_KF(aiv_mldsa_keygen_gm, blockDim, seed, pk, sk, ws, nCores, nItersHint, phase);
}
#else
void Launch(uint32_t blockDim, uint8_t *seedD, uint8_t *pkD, uint8_t *skD, uint8_t *wsD,
            uint32_t nCores, uint32_t nItersHint, uint32_t phase, aclrtStream stream)
{
    ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)
    (blockDim, stream, seedD, pkD, skD, wsD, nCores, nItersHint, phase);
    CHECK_ACL(aclrtSynchronizeStream(stream));
}
#endif
}  // namespace

int32_t main()
{
    const char *mem = std::getenv("KEYGEN_MEM");
    if (mem != nullptr && (std::strcmp(mem, "ub") == 0 || std::strcmp(mem, "UB") == 0)) {
        std::printf("[FATAL] KEYGEN_MEM=ub 暂禁用\n");
        return 2;
    }
    const bool rowShard = EnvFlagOn("DSA_KEYGEN_ROW_SHARD");
    const bool polyShard = EnvFlagOn("DSA_KEYGEN_POLY_SHARD");
    const bool prepShard = EnvFlagOn("DSA_KEYGEN_PREP_SHARD");
    if (rowShard && polyShard) {
        std::printf("[FATAL] ROW_SHARD 与 POLY_SHARD 互斥\n");
        return 2;
    }
    if (prepShard && !(rowShard || polyShard)) {
        std::printf("[FATAL] PREP_SHARD 需配合 ROW_SHARD 或 POLY_SHARD\n");
        return 2;
    }
    const bool anyShard = rowShard || polyShard;
    const uint32_t nInst = ParseU32Env("MULTI_INST", 1u, 1u, 64u);
    uint32_t nIters = ParseU32Env("RUN_ITERS", 1u, 1u, 100000u);
    if (anyShard && nIters != 1u) {
        std::printf("[WARN] shard 模式强制 RUN_ITERS=1（was %u）\n", nIters);
        nIters = 1u;
    }
    const uint32_t nSlots = anyShard ? 1u : nInst;
    const uint32_t nCores = nInst;
    const size_t seedTotal = kSeedBytes * nSlots * nIters;

    std::printf("[KEYGEN_MEM] gm\n");
    std::printf("[DSA_KEYGEN_ROW_SHARD] %u\n", rowShard ? 1u : 0u);
    std::printf("[DSA_KEYGEN_POLY_SHARD] %u\n", polyShard ? 1u : 0u);
    std::printf("[DSA_KEYGEN_PREP_SHARD] %u\n", prepShard ? 1u : 0u);
    std::printf("[MULTI_INST] N=%u blockDim_shard=%u slots=%u\n", nInst, nCores, nSlots);
    std::printf("[RUN_ITERS] R=%u\n", nIters);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *seedBuf = (uint8_t *)AscendC::GmAlloc(seedTotal);
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes * nSlots);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes * nSlots);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nSlots);
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedBuf, seedTotal) || rs != seedTotal) {
        return 1;
    }
    std::memset(wsBuf, 0, kWsBytes * nSlots);
    for (uint32_t i = 0; i < nSlots; ++i) {
        FillAivNttTables(wsBuf + i * kWsBytes);
    }
    if (anyShard) {
        if (prepShard) {
            // nItersHint=2 → PrepSeed only
            Launch(1, seedBuf, pkBuf, skBuf, wsBuf, nCores, 2u, mldsa44_device::kPhasePrep);
            Launch(nCores, seedBuf, pkBuf, skBuf, wsBuf, nCores, 1u,
                   mldsa44_device::kPhasePrepSShard);
        } else {
            Launch(1, seedBuf, pkBuf, skBuf, wsBuf, nCores, 1u, mldsa44_device::kPhasePrep);
        }
        if (polyShard) {
            Launch(nCores, seedBuf, pkBuf, skBuf, wsBuf, nCores, 1u,
                   mldsa44_device::kPhaseAPolyShard);
            const uint32_t rowCores = nCores > static_cast<uint32_t>(mldsa44_device::kK)
                                          ? static_cast<uint32_t>(mldsa44_device::kK)
                                          : nCores;
            Launch(rowCores, seedBuf, pkBuf, skBuf, wsBuf, rowCores, 1u,
                   mldsa44_device::kPhaseRowMatvec);
        } else {
            Launch(nCores, seedBuf, pkBuf, skBuf, wsBuf, nCores, 1u, mldsa44_device::kPhaseShard);
        }
        Launch(1, seedBuf, pkBuf, skBuf, wsBuf, nCores, 1u, mldsa44_device::kPhaseReduce);
        std::printf("[main] shard multi-launch OK (cpu) nCores=%u poly=%u prep=%u\n", nCores,
                    polyShard ? 1u : 0u, prepShard ? 1u : 0u);
    } else {
        Launch(nCores, seedBuf, pkBuf, skBuf, wsBuf, nInst, nIters, mldsa44_device::kPhaseFull);
    }
    if (!WriteFile("./output/pk.bin", pkBuf, kPkBytes * nSlots)) {
        return 2;
    }
    if (!WriteFile("./output/sk.bin", skBuf, kSkBytes * nSlots)) {
        return 2;
    }
    AscendC::GmFree((void *)seedBuf);
    AscendC::GmFree((void *)pkBuf);
    AscendC::GmFree((void *)skBuf);
    AscendC::GmFree((void *)wsBuf);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));
    uint8_t *seedH = nullptr, *pkH = nullptr, *skH = nullptr, *wsH = nullptr;
    uint8_t *seedD = nullptr, *pkD = nullptr, *skD = nullptr, *wsD = nullptr;
    CHECK_ACL(aclrtMallocHost((void **)&seedH, seedTotal));
    CHECK_ACL(aclrtMallocHost((void **)&pkH, kPkBytes * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&skH, kSkBytes * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&wsH, kWsBytes * nSlots));
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedH, seedTotal) || rs != seedTotal) {
        return 1;
    }
    std::memset(wsH, 0, kWsBytes * nSlots);
    for (uint32_t i = 0; i < nSlots; ++i) {
        FillAivNttTables(wsH + i * kWsBytes);
    }
    CHECK_ACL(aclrtMalloc((void **)&seedD, seedTotal, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&pkD, kPkBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&skD, kSkBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsD, kWsBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(seedD, seedTotal, seedH, seedTotal, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsD, kWsBytes * nSlots, wsH, kWsBytes * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    uint32_t launches = 0u;
    uint32_t syncs = 0u;
    const auto tIo0 = std::chrono::steady_clock::now();
    if (anyShard) {
        if (prepShard) {
            Launch(1, seedD, pkD, skD, wsD, nCores, 2u, mldsa44_device::kPhasePrep, stream);
            launches++;
            syncs++;
            Launch(nCores, seedD, pkD, skD, wsD, nCores, 1u, mldsa44_device::kPhasePrepSShard,
                   stream);
            launches++;
            syncs++;
        } else {
            Launch(1, seedD, pkD, skD, wsD, nCores, 1u, mldsa44_device::kPhasePrep, stream);
            launches++;
            syncs++;
        }
        if (polyShard) {
            Launch(nCores, seedD, pkD, skD, wsD, nCores, 1u, mldsa44_device::kPhaseAPolyShard,
                   stream);
            launches++;
            syncs++;
            const uint32_t rowCores = nCores > static_cast<uint32_t>(mldsa44_device::kK)
                                          ? static_cast<uint32_t>(mldsa44_device::kK)
                                          : nCores;
            Launch(rowCores, seedD, pkD, skD, wsD, rowCores, 1u, mldsa44_device::kPhaseRowMatvec,
                   stream);
            launches++;
            syncs++;
        } else {
            Launch(nCores, seedD, pkD, skD, wsD, nCores, 1u, mldsa44_device::kPhaseShard, stream);
            launches++;
            syncs++;
        }
        Launch(1, seedD, pkD, skD, wsD, nCores, 1u, mldsa44_device::kPhaseReduce, stream);
        launches++;
        syncs++;
        std::printf("[main] shard multi-launch OK (sim/npu) nCores=%u poly=%u prep=%u\n", nCores,
                    polyShard ? 1u : 0u, prepShard ? 1u : 0u);
    } else {
        Launch(nCores, seedD, pkD, skD, wsD, nInst, nIters, mldsa44_device::kPhaseFull, stream);
        launches++;
        syncs++;
    }
    const auto tPipe1 = std::chrono::steady_clock::now();
    CHECK_ACL(aclrtMemcpy(pkH, kPkBytes * nSlots, pkD, kPkBytes * nSlots, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(skH, kSkBytes * nSlots, skD, kSkBytes * nSlots, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), launches, syncs, anyShard ? 1u : 0u, 0u, 0u, nCores);
    const auto tpipeUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tPipe1 - tIo0).count();
    std::printf("[T_pipe] us=%lld /* 首段编排→设备结果就绪；含中途调度；不含构图/最终D2H */\n",
                static_cast<long long>(tpipeUs));
    if (!WriteFile("./output/pk.bin", pkH, kPkBytes * nSlots)) {
        return 2;
    }
    if (!WriteFile("./output/sk.bin", skH, kSkBytes * nSlots)) {
        return 2;
    }
    CHECK_ACL(aclrtFree(seedD));
    CHECK_ACL(aclrtFree(pkD));
    CHECK_ACL(aclrtFree(skD));
    CHECK_ACL(aclrtFree(wsD));
    CHECK_ACL(aclrtFreeHost(seedH));
    CHECK_ACL(aclrtFreeHost(pkH));
    CHECK_ACL(aclrtFreeHost(skH));
    CHECK_ACL(aclrtFreeHost(wsH));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
