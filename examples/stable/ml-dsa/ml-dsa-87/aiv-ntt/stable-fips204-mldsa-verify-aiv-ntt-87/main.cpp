/**
 * @file main.cpp
 * @brief Host：Verify_internal Gather aiv-ntt + MULTI_INST（E2 baseline）。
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

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_mldsa_verify_gm.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_verify_gm(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg, GM_ADDR ok,
                                    GM_ADDR workspace, GM_ADDR mlen_buf, uint32_t nInst);
#endif

namespace {
constexpr size_t kPkBytes = mldsa87_verify_device::kPublicKeyBytes;
constexpr size_t kSigBytes = mldsa87_verify_device::kSigBytes;
constexpr size_t kWsBytes = mldsa87_verify_device::kWorkspaceBytes;
constexpr size_t kMaxMsg = mldsa87_verify_device::kMaxMsgBytes;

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
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    auto *ws = reinterpret_cast<int32_t *>(wsBytes);
    std::memcpy(ws + mldsa87_verify_device::kWsAivRoots, single_ntt::kDsaRoots,
                sizeof(int32_t) * mldsa87_verify_device::kAivRootWords);
    std::memcpy(ws + mldsa87_verify_device::kWsAivMap, single_ntt::kDsaPermutations,
                sizeof(uint32_t) * mldsa87_verify_device::kAivMapWords);
    std::memcpy(ws + mldsa87_verify_device::kWsAivInttRoots, single_ntt::kInttRoots,
                sizeof(int32_t) * mldsa87_verify_device::kAivRootWords);
    std::memcpy(ws + mldsa87_verify_device::kWsAivInttScale, single_ntt::kInttScaleF,
                sizeof(int32_t) * mldsa87_verify_device::kAivInttScaleWords);
    std::memcpy(ws + mldsa87_verify_device::kWsAivInttMap, single_ntt::kInttPermutations,
                sizeof(uint32_t) * mldsa87_verify_device::kAivMapWords);
#else
    (void)wsBytes;
#endif
}
} // namespace

int32_t main()
{
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 Verify instance per AIV)\n", nInst, blockDim);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes * nInst);
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(kSigBytes * nInst);
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(kMaxMsg * nInst);
    uint8_t *okBuf = (uint8_t *)AscendC::GmAlloc(mldsa87_verify_device::kOkStrideBytes * nInst);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nInst);
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(4 * nInst);
    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkBuf, kPkBytes * nInst) || rs != kPkBytes * nInst) {
        return 1;
    }
    if (!ReadFile("./input/sig.bin", rs, sigBuf, kSigBytes * nInst) || rs != kSigBytes * nInst) {
        return 1;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenBuf, 4 * nInst) || rs != 4 * nInst) {
        return 1;
    }
    const uint32_t mlen0 = static_cast<uint32_t>(mlenBuf[0]) | (static_cast<uint32_t>(mlenBuf[1]) << 8) |
                           (static_cast<uint32_t>(mlenBuf[2]) << 16) |
                           (static_cast<uint32_t>(mlenBuf[3]) << 24);
    std::memset(msgBuf, 0, kMaxMsg * nInst);
    if (!ReadFile("./input/msg.bin", rs, msgBuf, kMaxMsg * nInst) || rs != kMaxMsg * nInst) {
        if (!ReadFile("./input/msg.bin", rs, msgBuf, mlen0 * nInst) || rs != mlen0 * nInst) {
            return 1;
        }
        for (uint32_t i = nInst; i-- > 0;) {
            std::memmove(msgBuf + i * kMaxMsg, msgBuf + i * mlen0, mlen0);
        }
    }
    std::memset(okBuf, 0xff, mldsa87_verify_device::kOkStrideBytes * nInst);
    std::memset(wsBuf, 0, kWsBytes * nInst);
    for (uint32_t i = 0; i < nInst; ++i) {
        FillAivNttTables(wsBuf + i * kWsBytes);
    }
    ICPU_RUN_KF(aiv_mldsa_verify_gm, blockDim, pkBuf, sigBuf, msgBuf, okBuf, wsBuf, mlenBuf, nInst);
    {
        uint8_t packed[4 * 64];
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(packed + i * 4, okBuf + i * mldsa87_verify_device::kOkStrideBytes, 4);
        }
        if (!WriteFile("./output/ok.bin", packed, 4 * nInst)) {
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
    CHECK_ACL(aclrtMallocHost((void **)&pkH, kPkBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&sigH, kSigBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&msgH, kMaxMsg * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&okH, mldsa87_verify_device::kOkStrideBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&wsH, kWsBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)&mlenH, 4 * nInst));
    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkH, kPkBytes * nInst) || rs != kPkBytes * nInst) {
        return 1;
    }
    if (!ReadFile("./input/sig.bin", rs, sigH, kSigBytes * nInst) || rs != kSigBytes * nInst) {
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
    std::memset(okH, 0xff, mldsa87_verify_device::kOkStrideBytes * nInst);
    std::memset(wsH, 0, kWsBytes * nInst);
    for (uint32_t i = 0; i < nInst; ++i) {
        FillAivNttTables(wsH + i * kWsBytes);
    }
    CHECK_ACL(aclrtMalloc((void **)&pkD, kPkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigD, kSigBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgD, kMaxMsg * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&okD, mldsa87_verify_device::kOkStrideBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsD, kWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenD, 4 * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(pkD, kPkBytes * nInst, pkH, kPkBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(sigD, kSigBytes * nInst, sigH, kSigBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgD, kMaxMsg * nInst, msgH, kMaxMsg * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsD, kWsBytes * nInst, wsH, kWsBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenD, 4 * nInst, mlenH, 4 * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    ACLRT_LAUNCH_KERNEL(aiv_mldsa_verify_gm)
    (blockDim, stream, pkD, sigD, msgD, okD, wsD, mlenD, nInst);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(okH, mldsa87_verify_device::kOkStrideBytes * nInst, okD,
                          mldsa87_verify_device::kOkStrideBytes * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
    {
        uint8_t packed[4 * 64];
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(packed + i * 4, okH + i * mldsa87_verify_device::kOkStrideBytes, 4);
        }
        if (!WriteFile("./output/ok.bin", packed, 4 * nInst)) {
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
