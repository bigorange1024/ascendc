/**
 * @file main.cpp
 * @brief Host：KeyGen Gather aiv-ntt。`KEYGEN_MEM=gm|ub`（默认 **gm**；二者均走 Gather）。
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
#include "aclrtlaunch_aiv_mldsa_keygen_ub.h"
#include "aclrtlaunch_aiv_mldsa_keygen_gm.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_keygen_ub(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR workspace);
extern "C" void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR workspace);
#endif

namespace {
constexpr size_t kSeedBytes = mldsa44_device::kSeedBytes;
constexpr size_t kPkBytes = mldsa44_device::kPublicKeyBytes;
constexpr size_t kSkBytes = mldsa44_device::kSecretKeyBytes;
constexpr size_t kWsBytes = mldsa44_device::kWorkspaceBytes;

enum class MemPath { Ub, Gm };

MemPath ParseMemPath()
{
    const char *e = std::getenv("KEYGEN_MEM");
    if (e != nullptr && (std::strcmp(e, "ub") == 0 || std::strcmp(e, "UB") == 0)) {
        return MemPath::Ub;
    }
    return MemPath::Gm; // 默认 gm · Gather aiv-ntt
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
} // namespace

int32_t main()
{
    const MemPath path = ParseMemPath();
    std::printf("[KEYGEN_MEM] %s (Gather aiv-ntt)\n", path == MemPath::Ub ? "ub" : "gm");
    uint32_t blockDim = 1;

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *seedBuf = (uint8_t *)AscendC::GmAlloc(kSeedBytes);
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes);
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedBuf, kSeedBytes) || rs != kSeedBytes) {
        return 1;
    }
    std::memset(wsBuf, 0, kWsBytes);
    FillAivNttTables(wsBuf);
    if (path == MemPath::Ub) {
        ICPU_RUN_KF(aiv_mldsa_keygen_ub, blockDim, seedBuf, pkBuf, skBuf, wsBuf);
    } else {
        ICPU_RUN_KF(aiv_mldsa_keygen_gm, blockDim, seedBuf, pkBuf, skBuf, wsBuf);
    }
    if (!WriteFile("./output/pk.bin", pkBuf, kPkBytes)) {
        return 2;
    }
    if (!WriteFile("./output/sk.bin", skBuf, kSkBytes)) {
        return 3;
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

    uint8_t *seedHost = nullptr, *pkHost = nullptr, *skHost = nullptr, *wsHost = nullptr;
    uint8_t *seedDev = nullptr, *pkDev = nullptr, *skDev = nullptr, *wsDev = nullptr;
    CHECK_ACL(aclrtMallocHost((void **)(&seedHost), kSeedBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&pkHost), kPkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&skHost), kSkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&wsHost), kWsBytes));
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedHost, kSeedBytes) || rs != kSeedBytes) {
        return 1;
    }
    std::memset(wsHost, 0, kWsBytes);
    FillAivNttTables(wsHost);
    CHECK_ACL(aclrtMalloc((void **)&seedDev, kSeedBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&pkDev, kPkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&skDev, kSkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsDev, kWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(seedDev, kSeedBytes, seedHost, kSeedBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsDev, kWsBytes, wsHost, kWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    if (path == MemPath::Ub) {
        ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_ub)(blockDim, stream, seedDev, pkDev, skDev, wsDev);
    } else {
        ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)(blockDim, stream, seedDev, pkDev, skDev, wsDev);
    }
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(pkHost, kPkBytes, pkDev, kPkBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(skHost, kSkBytes, skDev, kSkBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/pk.bin", pkHost, kPkBytes)) {
        return 2;
    }
    if (!WriteFile("./output/sk.bin", skHost, kSkBytes)) {
        return 3;
    }
    CHECK_ACL(aclrtFree(seedDev));
    CHECK_ACL(aclrtFree(pkDev));
    CHECK_ACL(aclrtFree(skDev));
    CHECK_ACL(aclrtFree(wsDev));
    CHECK_ACL(aclrtFreeHost(seedHost));
    CHECK_ACL(aclrtFreeHost(pkHost));
    CHECK_ACL(aclrtFreeHost(skHost));
    CHECK_ACL(aclrtFreeHost(wsHost));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
