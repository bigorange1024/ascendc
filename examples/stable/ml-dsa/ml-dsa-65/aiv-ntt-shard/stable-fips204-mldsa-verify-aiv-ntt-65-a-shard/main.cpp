/**
 * @file main.cpp
 * @brief Host：Verify 基线 / Â-poly 分片（禁 SyncAll）。
 *
 * DSA_VERIFY_A_SHARD=1 → Prep → Â-SHARD → Body（单槽；MULTI_INST=N 为分片核数）
 * 基线 → 1 launch × MULTI_INST 实例 × RUN_ITERS
 */
#include "data_utils.h"
#include "params.hpp"
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
#include "vendor/aiv_ntt/generated/constants.hpp"
#include "vendor/aiv_ntt/generated/tables.hpp"
#include "vendor/aiv_ntt/generated/intt_tables.hpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_mldsa_verify_gm.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_verify_gm(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg, GM_ADDR ok,
                                    GM_ADDR workspace, GM_ADDR mlen_buf, uint32_t nInst,
                                    uint32_t nIters, uint32_t phase);
#endif

namespace {
constexpr size_t kPkBytes = mldsa65_verify_device::kPublicKeyBytes;
constexpr size_t kSigBytes = mldsa65_verify_device::kSigBytes;
constexpr size_t kWsBytes = mldsa65_verify_device::kWorkspaceBytes;
constexpr size_t kMaxMsg = mldsa65_verify_device::kMaxMsgBytes;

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
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    auto *ws = reinterpret_cast<int32_t *>(wsBytes);
    std::memcpy(ws + mldsa65_verify_device::kWsAivRoots, single_ntt::kDsaRoots,
                sizeof(int32_t) * mldsa65_verify_device::kAivRootWords);
    std::memcpy(ws + mldsa65_verify_device::kWsAivMap, single_ntt::kDsaPermutations,
                sizeof(uint32_t) * mldsa65_verify_device::kAivMapWords);
    std::memcpy(ws + mldsa65_verify_device::kWsAivInttRoots, single_ntt::kInttRoots,
                sizeof(int32_t) * mldsa65_verify_device::kAivRootWords);
    std::memcpy(ws + mldsa65_verify_device::kWsAivInttScale, single_ntt::kInttScaleF,
                sizeof(int32_t) * mldsa65_verify_device::kAivInttScaleWords);
    std::memcpy(ws + mldsa65_verify_device::kWsAivInttMap, single_ntt::kInttPermutations,
                sizeof(uint32_t) * mldsa65_verify_device::kAivMapWords);
#else
    (void)wsBytes;
#endif
}

#ifdef ASCENDC_CPU_DEBUG
void Launch(uint32_t blockDim, uint8_t *pk, uint8_t *sig, uint8_t *msg, uint8_t *ok, uint8_t *ws,
            uint8_t *mlen, uint32_t nCores, uint32_t nItersHint, uint32_t phase)
{
    ICPU_RUN_KF(aiv_mldsa_verify_gm, blockDim, pk, sig, msg, ok, ws, mlen, nCores, nItersHint,
                phase);
}
#else
void Launch(uint32_t blockDim, uint8_t *pkD, uint8_t *sigD, uint8_t *msgD, uint8_t *okD,
            uint8_t *wsD, uint8_t *mlenD, uint32_t nCores, uint32_t nItersHint, uint32_t phase,
            aclrtStream stream)
{
    ACLRT_LAUNCH_KERNEL(aiv_mldsa_verify_gm)
    (blockDim, stream, pkD, sigD, msgD, okD, wsD, mlenD, nCores, nItersHint, phase);
    CHECK_ACL(aclrtSynchronizeStream(stream));
}
#endif
} // namespace

int32_t main()
{
    const bool aShard = EnvFlagOn("DSA_VERIFY_A_SHARD");
    const uint32_t nInst = ParseU32Env("MULTI_INST", 1u, 1u, 64u);
    uint32_t nIters = ParseU32Env("RUN_ITERS", 1u, 1u, 100000u);
    if (aShard && nIters != 1u) {
        std::printf("[WARN] A_SHARD 强制 RUN_ITERS=1（was %u）\n", nIters);
        nIters = 1u;
    }
    const uint32_t nSlots = aShard ? 1u : nInst;
    const uint32_t nCores = nInst;

    std::printf("[DSA_VERIFY_A_SHARD] %u\n", aShard ? 1u : 0u);
    std::printf("[MULTI_INST] N=%u blockDim_shard=%u slots=%u\n", nInst, nCores, nSlots);
    std::printf("[RUN_ITERS] R=%u\n", nIters);
    std::printf("[THROUGHPUT_SHAPE] total_verifies=%llu\n",
                (unsigned long long)nSlots * nIters);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes * nSlots);
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(kSigBytes * nSlots);
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(kMaxMsg * nSlots);
    uint8_t *okBuf = (uint8_t *)AscendC::GmAlloc(mldsa65_verify_device::kOkStrideBytes * nSlots);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nSlots);
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(4 * nSlots);
    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkBuf, kPkBytes * nSlots) || rs != kPkBytes * nSlots) {
        return 1;
    }
    if (!ReadFile("./input/sig.bin", rs, sigBuf, kSigBytes * nSlots) || rs != kSigBytes * nSlots) {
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
    std::memset(okBuf, 0, mldsa65_verify_device::kOkStrideBytes * nSlots);
    std::memset(wsBuf, 0, kWsBytes * nSlots);
    for (uint32_t i = 0; i < nSlots; ++i) {
        FillAivNttTables(wsBuf + i * kWsBytes);
    }
    if (aShard) {
        Launch(1, pkBuf, sigBuf, msgBuf, okBuf, wsBuf, mlenBuf, nCores, 1u,
               mldsa65_verify_device::kPhasePrep);
        Launch(nCores, pkBuf, sigBuf, msgBuf, okBuf, wsBuf, mlenBuf, nCores, 1u,
               mldsa65_verify_device::kPhaseAPolyShard);
        Launch(1, pkBuf, sigBuf, msgBuf, okBuf, wsBuf, mlenBuf, nCores, 1u,
               mldsa65_verify_device::kPhaseVerifyBody);
        std::printf("[main] A_SHARD multi-launch OK (cpu) nCores=%u\n", nCores);
    } else {
        Launch(nCores, pkBuf, sigBuf, msgBuf, okBuf, wsBuf, mlenBuf, nInst, nIters,
               mldsa65_verify_device::kPhaseFull);
    }
    {
        // 设备 ok 槽 32B/实例 → 落盘 4B LE/实例
        uint8_t packed[4 * 64];
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(packed + i * 4, okBuf + i * mldsa65_verify_device::kOkStrideBytes, 4);
        }
        if (!WriteFile("./output/ok.bin", packed, 4 * nSlots)) {
            return 2;
        }
    }
    AscendC::GmFree((void *)pkBuf);
    AscendC::GmFree((void *)sigBuf);
    AscendC::GmFree((void *)msgBuf);
    AscendC::GmFree((void *)okBuf);
    AscendC::GmFree((void *)wsBuf);
    AscendC::GmFree((void *)mlenBuf);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    uint8_t *pkH = nullptr, *sigH = nullptr, *msgH = nullptr, *okH = nullptr, *wsH = nullptr,
            *mlenH = nullptr;
    uint8_t *pkD = nullptr, *sigD = nullptr, *msgD = nullptr, *okD = nullptr, *wsD = nullptr,
            *mlenD = nullptr;
    CHECK_ACL(aclrtMallocHost((void **)&pkH, kPkBytes * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&sigH, kSigBytes * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&msgH, kMaxMsg * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&okH, mldsa65_verify_device::kOkStrideBytes * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&wsH, kWsBytes * nSlots));
    CHECK_ACL(aclrtMallocHost((void **)&mlenH, 4 * nSlots));
    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkH, kPkBytes * nSlots) || rs != kPkBytes * nSlots) {
        return 1;
    }
    if (!ReadFile("./input/sig.bin", rs, sigH, kSigBytes * nSlots) || rs != kSigBytes * nSlots) {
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
    std::memset(okH, 0, mldsa65_verify_device::kOkStrideBytes * nSlots);
    std::memset(wsH, 0, kWsBytes * nSlots);
    for (uint32_t i = 0; i < nSlots; ++i) {
        FillAivNttTables(wsH + i * kWsBytes);
    }
    CHECK_ACL(aclrtMalloc((void **)&pkD, kPkBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigD, kSigBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgD, kMaxMsg * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&okD, mldsa65_verify_device::kOkStrideBytes * nSlots,
                          ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsD, kWsBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenD, 4 * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(pkD, kPkBytes * nSlots, pkH, kPkBytes * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(sigD, kSigBytes * nSlots, sigH, kSigBytes * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgD, kMaxMsg * nSlots, msgH, kMaxMsg * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsD, kWsBytes * nSlots, wsH, kWsBytes * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenD, 4 * nSlots, mlenH, 4 * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    uint32_t launches = 0u;
    uint32_t syncs = 0u;
    const auto tIo0 = std::chrono::steady_clock::now();
    if (aShard) {
        Launch(1, pkD, sigD, msgD, okD, wsD, mlenD, nCores, 1u, mldsa65_verify_device::kPhasePrep,
               stream);
        launches++;
        syncs++;
        Launch(nCores, pkD, sigD, msgD, okD, wsD, mlenD, nCores, 1u,
               mldsa65_verify_device::kPhaseAPolyShard, stream);
        launches++;
        syncs++;
        Launch(1, pkD, sigD, msgD, okD, wsD, mlenD, nCores, 1u,
               mldsa65_verify_device::kPhaseVerifyBody, stream);
        launches++;
        syncs++;
        std::printf("[main] A_SHARD multi-launch OK (sim/npu) nCores=%u\n", nCores);
    } else {
        Launch(nCores, pkD, sigD, msgD, okD, wsD, mlenD, nInst, nIters,
               mldsa65_verify_device::kPhaseFull, stream);
        launches++;
        syncs++;
    }
    const auto tPipe1 = std::chrono::steady_clock::now();
    CHECK_ACL(aclrtMemcpy(okH, mldsa65_verify_device::kOkStrideBytes * nSlots, okD,
                          mldsa65_verify_device::kOkStrideBytes * nSlots, ACL_MEMCPY_DEVICE_TO_HOST));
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
        uint8_t packed[4 * 64];
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(packed + i * 4, okH + i * mldsa65_verify_device::kOkStrideBytes, 4);
        }
        if (!WriteFile("./output/ok.bin", packed, 4 * nSlots)) {
            return 2;
        }
    }
    CHECK_ACL(aclrtFree(pkD));
    CHECK_ACL(aclrtFree(sigD));
    CHECK_ACL(aclrtFree(msgD));
    CHECK_ACL(aclrtFree(okD));
    CHECK_ACL(aclrtFree(wsD));
    CHECK_ACL(aclrtFree(mlenD));
    CHECK_ACL(aclrtFreeHost(pkH));
    CHECK_ACL(aclrtFreeHost(sigH));
    CHECK_ACL(aclrtFreeHost(msgH));
    CHECK_ACL(aclrtFreeHost(okH));
    CHECK_ACL(aclrtFreeHost(wsH));
    CHECK_ACL(aclrtFreeHost(mlenH));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
