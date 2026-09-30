/**
 * @file main.cpp
 * @brief Host：读 pk/sig/msg/mlen，1-launch GM Verify_internal，写 ok.bin。
 *
 * `VERIFY_NTT_AIV=1` 时把 fwd/INTT 表预填进 workspace 尾部（offsets ≡ params.hpp kWsAiv*）。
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
                                    GM_ADDR workspace, GM_ADDR mlen_buf);
#endif

namespace {
constexpr size_t kPkBytes = mldsa65_verify_device::kPublicKeyBytes;
constexpr size_t kSigBytes = mldsa65_verify_device::kSigBytes;
constexpr size_t kWsBytes = mldsa65_verify_device::kWorkspaceBytes;
constexpr size_t kMaxMsg = mldsa65_verify_device::kMaxMsgBytes;
constexpr size_t kOkBytes = mldsa65_verify_device::kOkBytes;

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
} // namespace

int32_t main()
{
    uint32_t blockDim = 1;

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes);
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(kSigBytes);
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(kMaxMsg);
    uint8_t *okBuf = (uint8_t *)AscendC::GmAlloc(kOkBytes);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes);
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(4);

    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkBuf, kPkBytes) || rs != kPkBytes) {
        std::fprintf(stderr, "FAIL: read pk.bin\n");
        return 1;
    }
    if (!ReadFile("./input/sig.bin", rs, sigBuf, kSigBytes) || rs != kSigBytes) {
        std::fprintf(stderr, "FAIL: read sig.bin\n");
        return 1;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenBuf, 4) || rs != 4) {
        std::fprintf(stderr, "FAIL: read mlen.bin\n");
        return 1;
    }
    const uint32_t mlen = static_cast<uint32_t>(mlenBuf[0]) | (static_cast<uint32_t>(mlenBuf[1]) << 8) |
                          (static_cast<uint32_t>(mlenBuf[2]) << 16) |
                          (static_cast<uint32_t>(mlenBuf[3]) << 24);
    if (mlen == 0 || mlen > kMaxMsg) {
        std::fprintf(stderr, "FAIL: mlen=%u out of range\n", mlen);
        return 1;
    }
    if (!ReadFile("./input/msg.bin", rs, msgBuf, kMaxMsg) || rs != mlen) {
        std::fprintf(stderr, "FAIL: read msg.bin want=%u got=%zu\n", mlen, rs);
        return 1;
    }

    std::memset(okBuf, 0xff, kOkBytes);
    std::memset(wsBuf, 0, kWsBytes);
    FillAivNttTables(wsBuf);
    ICPU_RUN_KF(aiv_mldsa_verify_gm, blockDim, pkBuf, sigBuf, msgBuf, okBuf, wsBuf, mlenBuf);

    if (!WriteFile("./output/ok.bin", okBuf, kOkBytes)) {
        return 2;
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

    uint8_t *pkHost = nullptr, *sigHost = nullptr, *msgHost = nullptr, *okHost = nullptr;
    uint8_t *mlenHost = nullptr, *wsHost = nullptr;
    uint8_t *pkDev = nullptr, *sigDev = nullptr, *msgDev = nullptr, *okDev = nullptr;
    uint8_t *wsDev = nullptr, *mlenDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&pkHost), kPkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&sigHost), kSigBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&msgHost), kMaxMsg));
    CHECK_ACL(aclrtMallocHost((void **)(&okHost), kOkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mlenHost), 4));
    CHECK_ACL(aclrtMallocHost((void **)(&wsHost), kWsBytes));

    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkHost, kPkBytes) || rs != kPkBytes) {
        return 1;
    }
    if (!ReadFile("./input/sig.bin", rs, sigHost, kSigBytes) || rs != kSigBytes) {
        return 1;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenHost, 4) || rs != 4) {
        return 1;
    }
    const uint32_t mlen = static_cast<uint32_t>(mlenHost[0]) | (static_cast<uint32_t>(mlenHost[1]) << 8) |
                          (static_cast<uint32_t>(mlenHost[2]) << 16) |
                          (static_cast<uint32_t>(mlenHost[3]) << 24);
    if (mlen == 0 || mlen > kMaxMsg) {
        return 1;
    }
    if (!ReadFile("./input/msg.bin", rs, msgHost, kMaxMsg) || rs != mlen) {
        return 1;
    }

    std::memset(wsHost, 0, kWsBytes);
    FillAivNttTables(wsHost);

    CHECK_ACL(aclrtMalloc((void **)&pkDev, kPkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigDev, kSigBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgDev, kMaxMsg, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&okDev, kOkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsDev, kWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenDev, 4, ACL_MEM_MALLOC_HUGE_FIRST));

    CHECK_ACL(aclrtMemcpy(pkDev, kPkBytes, pkHost, kPkBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(sigDev, kSigBytes, sigHost, kSigBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgDev, mlen, msgHost, mlen, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenDev, 4, mlenHost, 4, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsDev, kWsBytes, wsHost, kWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));

    ACLRT_LAUNCH_KERNEL(aiv_mldsa_verify_gm)
    (blockDim, stream, pkDev, sigDev, msgDev, okDev, wsDev, mlenDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(okHost, kOkBytes, okDev, kOkBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/ok.bin", okHost, kOkBytes)) {
        return 2;
    }

    CHECK_ACL(aclrtFree(pkDev));
    CHECK_ACL(aclrtFree(sigDev));
    CHECK_ACL(aclrtFree(msgDev));
    CHECK_ACL(aclrtFree(okDev));
    CHECK_ACL(aclrtFree(wsDev));
    CHECK_ACL(aclrtFree(mlenDev));
    CHECK_ACL(aclrtFreeHost(pkHost));
    CHECK_ACL(aclrtFreeHost(sigHost));
    CHECK_ACL(aclrtFreeHost(msgHost));
    CHECK_ACL(aclrtFreeHost(okHost));
    CHECK_ACL(aclrtFreeHost(mlenHost));
    CHECK_ACL(aclrtFreeHost(wsHost));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
