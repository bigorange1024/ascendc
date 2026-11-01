/**
 * @file main.cpp
 * @brief Host：Sign 基线 / Â-poly 分片（禁 SyncAll）。
 *
 * DSA_SIGN_A_SHARD=1 → Prep → Â-SHARD → Body（单槽；MULTI_INST=N 为分片核数）
 * 基线 → 1 launch × MULTI_INST 实例 × RUN_ITERS
 */
#include "data_utils.h"
#include "params.hpp"

#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
#include "vendor/aiv_ntt/generated/constants.hpp"
#include "vendor/aiv_ntt/generated/tables.hpp"
#include "vendor/aiv_ntt/generated/intt_tables.hpp"
#endif

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <vector>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_mldsa_sign_gm.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd, GM_ADDR sig,
                                  GM_ADDR workspace, GM_ADDR mlen_buf, uint32_t nInst,
                                  uint32_t nIters, uint32_t phase);
#endif

namespace {
constexpr size_t kSkBytes = mldsa87_sign_device::kSecretKeyBytes;
constexpr size_t kSigBytes = mldsa87_sign_device::kSigBytes;
constexpr size_t kSigBytesAligned = mldsa87_sign_device::kSigBytesAligned;
constexpr size_t kRndBytes = mldsa87_sign_device::kRndBytes;
constexpr size_t kWsBytes = mldsa87_sign_device::kWorkspaceBytes;
constexpr size_t kMaxMsg = mldsa87_sign_device::kMaxMsgBytes;

void CompactSigSlots(uint8_t *dst, const uint8_t *srcAligned, uint32_t nInst)
{
    for (uint32_t i = 0; i < nInst; ++i) {
        std::memcpy(dst + static_cast<size_t>(i) * kSigBytes,
                    srcAligned + static_cast<size_t>(i) * kSigBytesAligned, kSigBytes);
    }
}

uint32_t ParseU32Env(const char *name, uint32_t def, uint32_t lo, uint32_t hi)
{
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') {
        return def;
    }
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || *end != '\0' || v < lo || v > hi) {
        std::printf("[FATAL] %s invalid: %s (want %u..%u)\n", name, e, lo, hi);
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
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    auto *ws = reinterpret_cast<int32_t *>(wsBytes);
    std::memcpy(ws + mldsa87_sign_device::kWsAivRoots, single_ntt::kDsaRoots,
                sizeof(int32_t) * mldsa87_sign_device::kAivRootWords);
    std::memcpy(ws + mldsa87_sign_device::kWsAivMap, single_ntt::kDsaPermutations,
                sizeof(uint32_t) * mldsa87_sign_device::kAivMapWords);
    std::memcpy(ws + mldsa87_sign_device::kWsAivInttRoots, single_ntt::kInttRoots,
                sizeof(int32_t) * mldsa87_sign_device::kAivRootWords);
    std::memcpy(ws + mldsa87_sign_device::kWsAivInttScale, single_ntt::kInttScaleF,
                sizeof(int32_t) * mldsa87_sign_device::kAivInttScaleWords);
    std::memcpy(ws + mldsa87_sign_device::kWsAivInttMap, single_ntt::kInttPermutations,
                sizeof(uint32_t) * mldsa87_sign_device::kAivMapWords);
#else
    (void)wsBytes;
#endif
}

#ifdef ASCENDC_CPU_DEBUG
void Launch(uint32_t blockDim, uint8_t *sk, uint8_t *msg, uint8_t *rnd, uint8_t *sig, uint8_t *ws,
            uint8_t *mlen, uint32_t nCores, uint32_t nItersHint, uint32_t phase)
{
    ICPU_RUN_KF(aiv_mldsa_sign_gm, blockDim, sk, msg, rnd, sig, ws, mlen, nCores, nItersHint,
                phase);
}
#else
void Launch(uint32_t blockDim, uint8_t *skD, uint8_t *msgD, uint8_t *rndD, uint8_t *sigD,
            uint8_t *wsD, uint8_t *mlenD, uint32_t nCores, uint32_t nItersHint, uint32_t phase,
            aclrtStream stream)
{
    ACLRT_LAUNCH_KERNEL(aiv_mldsa_sign_gm)
    (blockDim, stream, skD, msgD, rndD, sigD, wsD, mlenD, nCores, nItersHint, phase);
    CHECK_ACL(aclrtSynchronizeStream(stream));
}
#endif
} // namespace

int32_t main()
{
    const bool aShard = EnvFlagOn("DSA_SIGN_A_SHARD");
    const uint32_t nInst = ParseU32Env("MULTI_INST", 1u, 1u, 64u);
    uint32_t nIters = ParseU32Env("RUN_ITERS", 1u, 1u, 100000u);
    if (aShard && nIters != 1u) {
        std::printf("[WARN] A_SHARD 强制 RUN_ITERS=1（was %u）\n", nIters);
        nIters = 1u;
    }
    const uint32_t nSlots = aShard ? 1u : nInst;
    const uint32_t nCores = nInst;
    const size_t rndTotal = static_cast<size_t>(kRndBytes) * nSlots * nIters;

    std::printf("[DSA_SIGN_A_SHARD] %u\n", aShard ? 1u : 0u);
    std::printf("[MULTI_INST] N=%u blockDim_shard=%u slots=%u\n", nInst, nCores, nSlots);
    std::printf("[RUN_ITERS] R=%u\n", nIters);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes * nSlots);
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(kMaxMsg * nSlots);
    uint8_t *rndBuf = (uint8_t *)AscendC::GmAlloc(rndTotal);
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(kSigBytesAligned * nSlots);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nSlots);
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(4 * nSlots);

    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skBuf, kSkBytes * nSlots) || rs != kSkBytes * nSlots) {
        return 1;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndBuf, rndTotal) || rs != rndTotal) {
        return 1;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenBuf, 4 * nSlots) || rs != 4 * nSlots) {
        return 1;
    }
    const uint32_t mlen0 = static_cast<uint32_t>(mlenBuf[0]) | (static_cast<uint32_t>(mlenBuf[1]) << 8) |
                           (static_cast<uint32_t>(mlenBuf[2]) << 16) |
                           (static_cast<uint32_t>(mlenBuf[3]) << 24);
    std::memset(msgBuf, 0, kMaxMsg * nSlots);
    if (!ReadFile("./input/msg.bin", rs, msgBuf, kMaxMsg * nSlots) || rs != kMaxMsg * nSlots) {
        if (!ReadFile("./input/msg.bin", rs, msgBuf, mlen0 * nSlots) || rs != mlen0 * nSlots) {
            return 1;
        }
        for (uint32_t i = nSlots; i-- > 0;) {
            std::memmove(msgBuf + i * kMaxMsg, msgBuf + i * mlen0, mlen0);
        }
    }
    std::memset(sigBuf, 0, kSigBytesAligned * nSlots);
    std::memset(wsBuf, 0, kWsBytes * nSlots);
    for (uint32_t i = 0; i < nSlots; ++i) {
        FillAivNttTables(wsBuf + i * kWsBytes);
    }
    if (aShard) {
        Launch(1, skBuf, msgBuf, rndBuf, sigBuf, wsBuf, mlenBuf, nCores, 1u,
               mldsa87_sign_device::kPhasePrep);
        Launch(nCores, skBuf, msgBuf, rndBuf, sigBuf, wsBuf, mlenBuf, nCores, 1u,
               mldsa87_sign_device::kPhaseAPolyShard);
        Launch(1, skBuf, msgBuf, rndBuf, sigBuf, wsBuf, mlenBuf, nCores, 1u,
               mldsa87_sign_device::kPhaseSignBody);
        std::printf("[main] A_SHARD multi-launch OK (cpu) nCores=%u\n", nCores);
    } else {
        Launch(nCores, skBuf, msgBuf, rndBuf, sigBuf, wsBuf, mlenBuf, nInst, nIters,
               mldsa87_sign_device::kPhaseFull);
    }
    {
        std::vector<uint8_t> compact(kSigBytes * nSlots);
        CompactSigSlots(compact.data(), sigBuf, nSlots);
        if (!WriteFile("./output/sig.bin", compact.data(), kSigBytes * nSlots)) {
            return 2;
        }
    }
    AscendC::GmFree((void *)skBuf);
    AscendC::GmFree((void *)msgBuf);
    AscendC::GmFree((void *)rndBuf);
    AscendC::GmFree((void *)sigBuf);
    AscendC::GmFree((void *)wsBuf);
    AscendC::GmFree((void *)mlenBuf);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    uint8_t *skH = nullptr, *msgH = nullptr, *rndH = nullptr, *sigH = nullptr, *wsH = nullptr,
            *mlenH = nullptr;
    uint8_t *skD = nullptr, *msgD = nullptr, *rndD = nullptr, *sigD = nullptr, *wsD = nullptr,
            *mlenD = nullptr;
    CHECK_ACL(aclrtMallocHost((void **)&skH, kSkBytes * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&msgH, kMaxMsg * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&rndH, rndTotal));
    CHECK_ACL(aclrtMallocHost((void **)&sigH, kSigBytesAligned * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&wsH, kWsBytes * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&mlenH, 4 * nSlots));
    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skH, kSkBytes * nSlots) || rs != kSkBytes * nSlots) {
        return 1;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndH, rndTotal) || rs != rndTotal) {
        return 1;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenH, 4 * nSlots) || rs != 4 * nSlots) {
        return 1;
    }
    const uint32_t mlen0 = static_cast<uint32_t>(mlenH[0]) | (static_cast<uint32_t>(mlenH[1]) << 8) |
                           (static_cast<uint32_t>(mlenH[2]) << 16) |
                           (static_cast<uint32_t>(mlenH[3]) << 24);
    std::memset(msgH, 0, kMaxMsg * nSlots);
    if (!ReadFile("./input/msg.bin", rs, msgH, kMaxMsg * nSlots) || rs != kMaxMsg * nSlots) {
        if (!ReadFile("./input/msg.bin", rs, msgH, mlen0 * nSlots) || rs != mlen0 * nSlots) {
            return 1;
        }
        for (uint32_t i = nSlots; i-- > 0;) {
            std::memmove(msgH + i * kMaxMsg, msgH + i * mlen0, mlen0);
        }
    }
    std::memset(sigH, 0, kSigBytesAligned * nSlots);
    std::memset(wsH, 0, kWsBytes * nSlots);
    for (uint32_t i = 0; i < nSlots; ++i) {
        FillAivNttTables(wsH + i * kWsBytes);
    }
    CHECK_ACL(aclrtMalloc((void **)&skD, kSkBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgD, kMaxMsg * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rndD, rndTotal, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigD, kSigBytesAligned * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsD, kWsBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenD, 4 * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(skD, kSkBytes * nSlots, skH, kSkBytes * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgD, kMaxMsg * nSlots, msgH, kMaxMsg * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(rndD, rndTotal, rndH, rndTotal, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsD, kWsBytes * nSlots, wsH, kWsBytes * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenD, 4 * nSlots, mlenH, 4 * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    uint32_t launches = 0u;
    uint32_t syncs = 0u;
    const auto tIo0 = std::chrono::steady_clock::now();
    if (aShard) {
        Launch(1, skD, msgD, rndD, sigD, wsD, mlenD, nCores, 1u, mldsa87_sign_device::kPhasePrep,
               stream);
        launches++;
        syncs++;
        Launch(nCores, skD, msgD, rndD, sigD, wsD, mlenD, nCores, 1u,
               mldsa87_sign_device::kPhaseAPolyShard, stream);
        launches++;
        syncs++;
        Launch(1, skD, msgD, rndD, sigD, wsD, mlenD, nCores, 1u, mldsa87_sign_device::kPhaseSignBody,
               stream);
        launches++;
        syncs++;
        std::printf("[main] A_SHARD multi-launch OK (sim/npu) nCores=%u\n", nCores);
    } else {
        Launch(nCores, skD, msgD, rndD, sigD, wsD, mlenD, nInst, nIters,
               mldsa87_sign_device::kPhaseFull, stream);
        launches++;
        syncs++;
    }
    const auto tPipe1 = std::chrono::steady_clock::now();
    CHECK_ACL(aclrtMemcpy(sigH, kSigBytesAligned * nSlots, sigD, kSigBytesAligned * nSlots,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), launches, syncs, aShard ? 1u : 0u, 0u, 0u, nCores);
    const auto tpipeUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tPipe1 - tIo0).count();
    std::printf("[T_pipe] us=%lld /* 首段编排→设备结果就绪；含中途调度；不含构图/最终D2H */\n",
                static_cast<long long>(tpipeUs));
    {
        std::vector<uint8_t> compact(kSigBytes * nSlots);
        CompactSigSlots(compact.data(), sigH, nSlots);
        if (!WriteFile("./output/sig.bin", compact.data(), kSigBytes * nSlots)) {
            return 2;
        }
    }
    CHECK_ACL(aclrtFree(skD));
    CHECK_ACL(aclrtFree(msgD));
    CHECK_ACL(aclrtFree(rndD));
    CHECK_ACL(aclrtFree(sigD));
    CHECK_ACL(aclrtFree(wsD));
    CHECK_ACL(aclrtFree(mlenD));
    CHECK_ACL(aclrtFreeHost(skH));
    CHECK_ACL(aclrtFreeHost(msgH));
    CHECK_ACL(aclrtFreeHost(rndH));
    CHECK_ACL(aclrtFreeHost(sigH));
    CHECK_ACL(aclrtFreeHost(wsH));
    CHECK_ACL(aclrtFreeHost(mlenH));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
