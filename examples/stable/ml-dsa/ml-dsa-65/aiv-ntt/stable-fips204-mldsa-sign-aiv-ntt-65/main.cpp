/**
 * @file main.cpp
 * @brief Host：ML-DSA-65 Sign_internal · MULTI_INST · RUN_ITERS（1 launch × R）。
 * customspec：本目录 *-吞吐-customspec.md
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
#include <vector>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_mldsa_sign_gm.h"
#else
#include "tikicpulib.h"
#include <chrono>
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd, GM_ADDR sig,
                                  GM_ADDR workspace, GM_ADDR mlen_buf, uint32_t nInst,
                                  uint32_t nIters);
#endif

namespace {
constexpr size_t kSkBytes = mldsa65_sign_device::kSecretKeyBytes;
constexpr size_t kSigBytes = mldsa65_sign_device::kSigBytes;
constexpr size_t kSigBytesAligned = mldsa65_sign_device::kSigBytesAligned;
constexpr size_t kRndBytes = mldsa65_sign_device::kRndBytes;
constexpr size_t kWsBytes = mldsa65_sign_device::kWorkspaceBytes;
constexpr size_t kMaxMsg = mldsa65_sign_device::kMaxMsgBytes;

/** 设备槽为 32B 对齐步长；写出 golden 布局时压回 kSigBytes/槽。 */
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

void FillAivNttTables(uint8_t *wsBytes)
{
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    auto *ws = reinterpret_cast<int32_t *>(wsBytes);
    std::memcpy(ws + mldsa65_sign_device::kWsAivRoots, single_ntt::kDsaRoots,
                sizeof(int32_t) * mldsa65_sign_device::kAivRootWords);
    std::memcpy(ws + mldsa65_sign_device::kWsAivMap, single_ntt::kDsaPermutations,
                sizeof(uint32_t) * mldsa65_sign_device::kAivMapWords);
    std::memcpy(ws + mldsa65_sign_device::kWsAivInttRoots, single_ntt::kInttRoots,
                sizeof(int32_t) * mldsa65_sign_device::kAivRootWords);
    std::memcpy(ws + mldsa65_sign_device::kWsAivInttScale, single_ntt::kInttScaleF,
                sizeof(int32_t) * mldsa65_sign_device::kAivInttScaleWords);
    std::memcpy(ws + mldsa65_sign_device::kWsAivInttMap, single_ntt::kInttPermutations,
                sizeof(uint32_t) * mldsa65_sign_device::kAivMapWords);
#else
    (void)wsBytes;
#endif
}
} // namespace

int32_t main()
{
    const uint32_t nInst = ParseU32Env("MULTI_INST", 1u, 1u, 64u);
    const uint32_t nIters = ParseU32Env("RUN_ITERS", 1u, 1u, 100000u);
    const uint32_t blockDim = nInst;
    const size_t rndTotal = static_cast<size_t>(kRndBytes) * nInst * nIters;
    std::printf("[MULTI_INST] N=%u blockDim=%u\n", nInst, blockDim);
    std::printf("[RUN_ITERS] R=%u (1 launch × R Sign per AIV; rnd layout [inst][iter][32])\n",
                nIters);
    std::printf("[THROUGHPUT_SHAPE] total_signs=%llu\n",
                static_cast<unsigned long long>(nInst) * nIters);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes * nInst);
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(kMaxMsg * nInst);
    uint8_t *rndBuf = (uint8_t *)AscendC::GmAlloc(rndTotal);
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(kSigBytesAligned * nInst);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nInst);
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(4 * nInst);

    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skBuf, kSkBytes * nInst) || rs != kSkBytes * nInst) {
        std::fprintf(stderr, "FAIL: read sk.bin\n");
        return 1;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndBuf, rndTotal) || rs != rndTotal) {
        std::fprintf(stderr, "FAIL: read rnd.bin want=%zu got=%zu\n", rndTotal, rs);
        return 1;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenBuf, 4 * nInst) || rs != 4 * nInst) {
        std::fprintf(stderr, "FAIL: read mlen.bin\n");
        return 1;
    }
    const uint32_t mlen0 = static_cast<uint32_t>(mlenBuf[0]) | (static_cast<uint32_t>(mlenBuf[1]) << 8) |
                           (static_cast<uint32_t>(mlenBuf[2]) << 16) |
                           (static_cast<uint32_t>(mlenBuf[3]) << 24);
    if (mlen0 == 0 || mlen0 > kMaxMsg) {
        std::fprintf(stderr, "FAIL: mlen=%u out of range\n", mlen0);
        return 1;
    }
    std::memset(msgBuf, 0, kMaxMsg * nInst);
    if (!ReadFile("./input/msg.bin", rs, msgBuf, kMaxMsg * nInst) || rs != kMaxMsg * nInst) {
        if (!ReadFile("./input/msg.bin", rs, msgBuf, mlen0 * nInst) || rs != mlen0 * nInst) {
            std::fprintf(stderr, "FAIL: read msg.bin\n");
            return 1;
        }
        for (uint32_t i = nInst; i-- > 0;) {
            std::memmove(msgBuf + i * kMaxMsg, msgBuf + i * mlen0, mlen0);
        }
    }

    std::memset(sigBuf, 0, kSigBytesAligned * nInst);
    std::memset(wsBuf, 0, kWsBytes * nInst);
    for (uint32_t i = 0; i < nInst; ++i) {
        FillAivNttTables(wsBuf + i * kWsBytes);
    }
    ICPU_RUN_KF(aiv_mldsa_sign_gm, blockDim, skBuf, msgBuf, rndBuf, sigBuf, wsBuf, mlenBuf, nInst,
                nIters);
    {
        std::vector<uint8_t> compact(kSigBytes * nInst);
        CompactSigSlots(compact.data(), sigBuf, nInst);
        if (!WriteFile("./output/sig.bin", compact.data(), kSigBytes * nInst)) {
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
    CHECK_ACL(aclrtMallocHost((void **)&skH, kSkBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&msgH, kMaxMsg * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&rndH, rndTotal));
    CHECK_ACL(aclrtMallocHost((void **)&sigH, kSigBytesAligned * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&wsH, kWsBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&mlenH, 4 * nInst));
    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skH, kSkBytes * nInst) || rs != kSkBytes * nInst) {
        return 1;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndH, rndTotal) || rs != rndTotal) {
        return 1;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenH, 4 * nInst) || rs != 4 * nInst) {
        return 1;
    }
    const uint32_t mlen0 = static_cast<uint32_t>(mlenH[0]) | (static_cast<uint32_t>(mlenH[1]) << 8) |
                           (static_cast<uint32_t>(mlenH[2]) << 16) |
                           (static_cast<uint32_t>(mlenH[3]) << 24);
    std::memset(msgH, 0, kMaxMsg * nInst);
    if (!ReadFile("./input/msg.bin", rs, msgH, kMaxMsg * nInst) || rs != kMaxMsg * nInst) {
        if (!ReadFile("./input/msg.bin", rs, msgH, mlen0 * nInst) || rs != mlen0 * nInst) {
            return 1;
        }
        for (uint32_t i = nInst; i-- > 0;) {
            std::memmove(msgH + i * kMaxMsg, msgH + i * mlen0, mlen0);
        }
    }
    std::memset(sigH, 0, kSigBytesAligned * nInst);
    std::memset(wsH, 0, kWsBytes * nInst);
    for (uint32_t i = 0; i < nInst; ++i) {
        FillAivNttTables(wsH + i * kWsBytes);
    }
    CHECK_ACL(aclrtMalloc((void **)&skD, kSkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgD, kMaxMsg * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rndD, rndTotal, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigD, kSigBytesAligned * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsD, kWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenD, 4 * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(skD, kSkBytes * nInst, skH, kSkBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgD, kMaxMsg * nInst, msgH, kMaxMsg * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(rndD, rndTotal, rndH, rndTotal, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsD, kWsBytes * nInst, wsH, kWsBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenD, 4 * nInst, mlenH, 4 * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(aiv_mldsa_sign_gm)
    (blockDim, stream, skD, msgD, rndD, sigD, wsD, mlenD, nInst, nIters);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(sigH, kSigBytesAligned * nInst, sigD, kSigBytesAligned * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    {
        std::vector<uint8_t> compact(kSigBytes * nInst);
        CompactSigSlots(compact.data(), sigH, nInst);
        if (!WriteFile("./output/sig.bin", compact.data(), kSigBytes * nInst)) {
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
