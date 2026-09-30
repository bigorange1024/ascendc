/**
 * @file main.cpp
 * @brief Host：KeyGen Gather aiv-ntt + MULTI_INST。
 *
 * `MULTI_INST=N`（默认 1）→ blockDim=N；每 AIV 一份完整 KeyGen。
 * `KEYGEN_MEM=gm|ub`（默认 gm）。业务核不因 N 改写。
 * customspec：本目录 *-实现方案-customspec.tex §MULTI_INST。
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
extern "C" void aiv_mldsa_keygen_ub(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR workspace,
                                   uint32_t nInst);
extern "C" void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR workspace,
                                   uint32_t nInst);
#endif

namespace {
constexpr size_t kSeedBytes = mldsa87_device::kSeedBytes;
constexpr size_t kPkBytes = mldsa87_device::kPublicKeyBytes;
constexpr size_t kSkBytes = mldsa87_device::kSecretKeyBytes;
constexpr size_t kWsBytes = mldsa87_device::kWorkspaceBytes;

enum class MemPath { Ub, Gm };

MemPath ParseMemPath()
{
    const char *e = std::getenv("KEYGEN_MEM");
    if (e != nullptr && (std::strcmp(e, "ub") == 0 || std::strcmp(e, "UB") == 0)) {
        return MemPath::Ub;
    }
    return MemPath::Gm;
}

/** 解析 MULTI_INST∈[1,64]；非法则 FATAL。 */
uint32_t ParseMultiInst()
{
    const char *e = std::getenv("MULTI_INST");
    if (e == nullptr || e[0] == '\0') {
        return 1u;
    }
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || *end != '\0' || v < 1ul || v > 64ul) {
        std::printf("[FATAL] MULTI_INST invalid: %s (want 1..64)\n", e);
        std::exit(2);
    }
    return static_cast<uint32_t>(v);
}

void FillAivNttTables(uint8_t *wsBytes)
{
    auto *ws = reinterpret_cast<int32_t *>(wsBytes);
    std::memcpy(ws + mldsa87_device::kWsAivRoots, single_ntt::kDsaRoots,
                sizeof(int32_t) * mldsa87_device::kAivRootWords);
    std::memcpy(ws + mldsa87_device::kWsAivMap, single_ntt::kDsaPermutations,
                sizeof(uint32_t) * mldsa87_device::kAivMapWords);
    std::memcpy(ws + mldsa87_device::kWsAivInttRoots, single_ntt::kInttRoots,
                sizeof(int32_t) * mldsa87_device::kAivRootWords);
    std::memcpy(ws + mldsa87_device::kWsAivInttScale, single_ntt::kInttScaleF,
                sizeof(int32_t) * mldsa87_device::kAivInttScaleWords);
    std::memcpy(ws + mldsa87_device::kWsAivInttMap, single_ntt::kInttPermutations,
                sizeof(uint32_t) * mldsa87_device::kAivMapWords);
}
} // namespace

int32_t main()
{
    const MemPath path = ParseMemPath();
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;
    std::printf("[KEYGEN_MEM] %s (Gather aiv-ntt)\n", path == MemPath::Ub ? "ub" : "gm");
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 KeyGen instance per AIV)\n", nInst,
                blockDim);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    // ...
    uint8_t *seedBuf = (uint8_t *)AscendC::GmAlloc(kSeedBytes * nInst);
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes * nInst);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes * nInst);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nInst);
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedBuf, kSeedBytes * nInst) ||
        rs != kSeedBytes * nInst) {
        return 1;
    }
    std::memset(wsBuf, 0, kWsBytes * nInst);
    for (uint32_t i = 0; i < nInst; ++i) {
        FillAivNttTables(wsBuf + i * kWsBytes);
    }
    if (path == MemPath::Ub) {
        ICPU_RUN_KF(aiv_mldsa_keygen_ub, blockDim, seedBuf, pkBuf, skBuf, wsBuf, nInst);
    } else {
        ICPU_RUN_KF(aiv_mldsa_keygen_gm, blockDim, seedBuf, pkBuf, skBuf, wsBuf, nInst);
    }
    if (!WriteFile("./output/pk.bin", pkBuf, kPkBytes * nInst)) {
        return 2;
    }
    if (!WriteFile("./output/sk.bin", skBuf, kSkBytes * nInst)) {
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
    CHECK_ACL(aclrtMallocHost((void **)(&seedHost), kSeedBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&pkHost), kPkBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&skHost), kSkBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsHost), kWsBytes * nInst));
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedHost, kSeedBytes * nInst) ||
        rs != kSeedBytes * nInst) {
        return 1;
    }
    std::memset(wsHost, 0, kWsBytes * nInst);
    const char *dbg = std::getenv("KEYGEN_DEBUG_BID");
    const bool debugBid = (dbg != nullptr && dbg[0] == '1');
    for (uint32_t i = 0; i < nInst; ++i) {
        if (debugBid) {
            // 哨兵：核入口见 0xC0FFEE 则只写 bid 到 pk 后返回
            std::memset(wsHost + i * kWsBytes, 0, kWsBytes);
            *reinterpret_cast<uint32_t *>(wsHost + i * kWsBytes) = 0xC0FFEEu;
        } else {
            FillAivNttTables(wsHost + i * kWsBytes);
        }
    }
    CHECK_ACL(aclrtMalloc((void **)&seedDev, kSeedBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&pkDev, kPkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&skDev, kSkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsDev, kWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(seedDev, kSeedBytes * nInst, seedHost, kSeedBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsDev, kWsBytes * nInst, wsHost, kWsBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    // 多实例时先清输出，避免未写核的残留干扰核对
    CHECK_ACL(aclrtMemset(pkDev, kPkBytes * nInst, 0, kPkBytes * nInst));
    CHECK_ACL(aclrtMemset(skDev, kSkBytes * nInst, 0, kSkBytes * nInst));
    if (path == MemPath::Ub) {
        ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_ub)
        (blockDim, stream, seedDev, pkDev, skDev, wsDev, nInst);
    } else {
        ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)
        (blockDim, stream, seedDev, pkDev, skDev, wsDev, nInst);
    }
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(pkHost, kPkBytes * nInst, pkDev, kPkBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(skHost, kSkBytes * nInst, skDev, kSkBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/pk.bin", pkHost, kPkBytes * nInst)) {
        return 2;
    }
    if (!WriteFile("./output/sk.bin", skHost, kSkBytes * nInst)) {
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
