/**
 * @file main.cpp
 * @brief Host：KeyGen · MULTI_INST · RUN_ITERS（1 launch × R）。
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
#include <chrono>
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR workspace,
                                   uint32_t nInst, uint32_t nIters);
#endif

namespace {
constexpr size_t kSeedBytes = mldsa87_device::kSeedBytes;
constexpr size_t kPkBytes = mldsa87_device::kPublicKeyBytes;
constexpr size_t kSkBytes = mldsa87_device::kSecretKeyBytes;
constexpr size_t kWsBytes = mldsa87_device::kWorkspaceBytes;

uint32_t ParseU32Env(const char *name, uint32_t def, uint32_t lo, uint32_t hi)
{
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') return def;
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || *end != '\0' || v < lo || v > hi) {
        std::printf("[FATAL] %s invalid: %s\n", name, e);
        std::exit(2);
    }
    return static_cast<uint32_t>(v);
}
void FillAivNttTables(uint8_t *wsBytes)
{
    auto *ws = reinterpret_cast<int32_t *>(wsBytes);
    std::memcpy(ws + mldsa87_device::kWsAivRoots, single_ntt::kDsaRoots, sizeof(int32_t) * mldsa87_device::kAivRootWords);
    std::memcpy(ws + mldsa87_device::kWsAivMap, single_ntt::kDsaPermutations, sizeof(uint32_t) * mldsa87_device::kAivMapWords);
    std::memcpy(ws + mldsa87_device::kWsAivInttRoots, single_ntt::kInttRoots, sizeof(int32_t) * mldsa87_device::kAivRootWords);
    std::memcpy(ws + mldsa87_device::kWsAivInttScale, single_ntt::kInttScaleF, sizeof(int32_t) * mldsa87_device::kAivInttScaleWords);
    std::memcpy(ws + mldsa87_device::kWsAivInttMap, single_ntt::kInttPermutations, sizeof(uint32_t) * mldsa87_device::kAivMapWords);
}
}

int32_t main()
{
    const char *mem = std::getenv("KEYGEN_MEM");
    if (mem != nullptr && (std::strcmp(mem, "ub") == 0 || std::strcmp(mem, "UB") == 0)) {
        std::printf("[FATAL] KEYGEN_MEM=ub 暂禁用\n");
        return 2;
    }
    const uint32_t nInst = ParseU32Env("MULTI_INST", 1u, 1u, 64u);
    const uint32_t nIters = ParseU32Env("RUN_ITERS", 1u, 1u, 100000u);
    const uint32_t blockDim = nInst;
    const size_t seedTotal = kSeedBytes * nInst * nIters;
    std::printf("[KEYGEN_MEM] gm\n");
    std::printf("[MULTI_INST] N=%u blockDim=%u\n", nInst, blockDim);
    std::printf("[RUN_ITERS] R=%u\n", nIters);
    std::printf("[THROUGHPUT_SHAPE] total_keygens=%llu\n", (unsigned long long)nInst * nIters);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *seedBuf = (uint8_t *)AscendC::GmAlloc(seedTotal);
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes * nInst);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes * nInst);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nInst);
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedBuf, seedTotal) || rs != seedTotal) return 1;
    std::memset(wsBuf, 0, kWsBytes * nInst);
    for (uint32_t i = 0; i < nInst; ++i) FillAivNttTables(wsBuf + i * kWsBytes);
    ICPU_RUN_KF(aiv_mldsa_keygen_gm, blockDim, seedBuf, pkBuf, skBuf, wsBuf, nInst, nIters);
    if (!WriteFile("./output/pk.bin", pkBuf, kPkBytes * nInst)) return 2;
    if (!WriteFile("./output/sk.bin", skBuf, kSkBytes * nInst)) return 2;
    AscendC::GmFree((void *)seedBuf); AscendC::GmFree((void *)pkBuf);
    AscendC::GmFree((void *)skBuf); AscendC::GmFree((void *)wsBuf);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0; CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr; CHECK_ACL(aclrtCreateStream(&stream));
    uint8_t *seedH=nullptr,*pkH=nullptr,*skH=nullptr,*wsH=nullptr;
    uint8_t *seedD=nullptr,*pkD=nullptr,*skD=nullptr,*wsD=nullptr;
    CHECK_ACL(aclrtMallocHost((void**)&seedH, seedTotal));
    CHECK_ACL(aclrtMallocHost((void**)&pkH, kPkBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void**)&skH, kSkBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void**)&wsH, kWsBytes * nInst));
    size_t rs=0;
    if (!ReadFile("./input/seed.bin", rs, seedH, seedTotal) || rs != seedTotal) return 1;
    std::memset(wsH, 0, kWsBytes * nInst);
    for (uint32_t i = 0; i < nInst; ++i) FillAivNttTables(wsH + i * kWsBytes);
    CHECK_ACL(aclrtMalloc((void**)&seedD, seedTotal, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void**)&pkD, kPkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void**)&skD, kSkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void**)&wsD, kWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(seedD, seedTotal, seedH, seedTotal, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsD, kWsBytes * nInst, wsH, kWsBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)(blockDim, stream, seedD, pkD, skD, wsD, nInst, nIters);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(pkH, kPkBytes * nInst, pkD, kPkBytes * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(skH, kSkBytes * nInst, skD, kSkBytes * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    if (!WriteFile("./output/pk.bin", pkH, kPkBytes * nInst)) return 2;
    if (!WriteFile("./output/sk.bin", skH, kSkBytes * nInst)) return 2;
    CHECK_ACL(aclrtFree(seedD)); CHECK_ACL(aclrtFree(pkD)); CHECK_ACL(aclrtFree(skD)); CHECK_ACL(aclrtFree(wsD));
    CHECK_ACL(aclrtFreeHost(seedH)); CHECK_ACL(aclrtFreeHost(pkH)); CHECK_ACL(aclrtFreeHost(skH)); CHECK_ACL(aclrtFreeHost(wsH));
    CHECK_ACL(aclrtDestroyStream(stream)); CHECK_ACL(aclrtResetDevice(deviceId)); CHECK_ACL(aclFinalize());
#endif
    return 0;
}
