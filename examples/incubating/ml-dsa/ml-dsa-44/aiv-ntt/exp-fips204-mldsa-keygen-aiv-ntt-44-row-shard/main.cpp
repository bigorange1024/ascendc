/**
 * @file main.cpp
 * @brief Host：KeyGen 基线（1 launch）或行分片 V2（PREP→SHARD→REDUCE，禁 SyncAll）。
 *
 * DSA_KEYGEN_ROW_SHARD=1：MULTI_INST=N 为分片核数；单槽 seed/pk/sk；RUN_ITERS 固定 1。
 */
#include "data_utils.h"
#include "params.hpp"
#include "vendor/aiv_ntt/generated/constants.hpp"
#include "vendor/aiv_ntt/generated/tables.hpp"
#include "vendor/aiv_ntt/generated/intt_tables.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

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
}  // namespace

int32_t main()
{
    const char *mem = std::getenv("KEYGEN_MEM");
    if (mem != nullptr && (std::strcmp(mem, "ub") == 0 || std::strcmp(mem, "UB") == 0)) {
        std::printf("[FATAL] KEYGEN_MEM=ub 暂禁用\n");
        return 2;
    }
    const bool rowShard = EnvFlagOn("DSA_KEYGEN_ROW_SHARD");
    const uint32_t nInst = ParseU32Env("MULTI_INST", 1u, 1u, 64u);
    uint32_t nIters = ParseU32Env("RUN_ITERS", 1u, 1u, 100000u);
    if (rowShard && nIters != 1u) {
        std::printf("[WARN] ROW_SHARD 强制 RUN_ITERS=1（was %u）\n", nIters);
        nIters = 1u;
    }
    // 行分片：单槽；MULTI_INST=核数。基线：MULTI_INST=实例数。
    const uint32_t nSlots = rowShard ? 1u : nInst;
    const uint32_t nCores = nInst;
    const size_t seedTotal = kSeedBytes * nSlots * nIters;

    std::printf("[KEYGEN_MEM] gm\n");
    std::printf("[DSA_KEYGEN_ROW_SHARD] %u\n", rowShard ? 1u : 0u);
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
    if (rowShard) {
        // Host 三段：PREP(1) → SHARD(N) → REDUCE(1)；无 SyncAll
        ICPU_RUN_KF(aiv_mldsa_keygen_gm, 1, seedBuf, pkBuf, skBuf, wsBuf, nCores, 1u,
                    mldsa44_device::kPhasePrep);
        ICPU_RUN_KF(aiv_mldsa_keygen_gm, nCores, seedBuf, pkBuf, skBuf, wsBuf, nCores, 1u,
                    mldsa44_device::kPhaseShard);
        ICPU_RUN_KF(aiv_mldsa_keygen_gm, 1, seedBuf, pkBuf, skBuf, wsBuf, nCores, 1u,
                    mldsa44_device::kPhaseReduce);
        std::printf("[main] row_shard three-launch OK (cpu twin) nCores=%u\n", nCores);
    } else {
        ICPU_RUN_KF(aiv_mldsa_keygen_gm, nCores, seedBuf, pkBuf, skBuf, wsBuf, nInst, nIters,
                    mldsa44_device::kPhaseFull);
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
    if (rowShard) {
        ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)
        (1, stream, seedD, pkD, skD, wsD, nCores, 1u, mldsa44_device::kPhasePrep);
        CHECK_ACL(aclrtSynchronizeStream(stream));
        ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)
        (nCores, stream, seedD, pkD, skD, wsD, nCores, 1u, mldsa44_device::kPhaseShard);
        CHECK_ACL(aclrtSynchronizeStream(stream));
        ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)
        (1, stream, seedD, pkD, skD, wsD, nCores, 1u, mldsa44_device::kPhaseReduce);
        CHECK_ACL(aclrtSynchronizeStream(stream));
        std::printf("[main] row_shard three-launch OK (sim/npu) nCores=%u\n", nCores);
    } else {
        ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)
        (nCores, stream, seedD, pkD, skD, wsD, nInst, nIters, mldsa44_device::kPhaseFull);
        CHECK_ACL(aclrtSynchronizeStream(stream));
    }
    CHECK_ACL(aclrtMemcpy(pkH, kPkBytes * nSlots, pkD, kPkBytes * nSlots, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(skH, kSkBytes * nSlots, skD, kSkBytes * nSlots, ACL_MEMCPY_DEVICE_TO_HOST));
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
