/**
 * @file main.cpp
 * @brief Host：读 sk/msg/rnd/mlen，1-launch GM Sign_internal，写 sig.bin。
 *
 * `SIGN_NTT_AIV=1` 时把 fwd roots/map + INTT roots/scale/map 预填进 workspace 尾部。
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

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_mldsa_sign_gm.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd, GM_ADDR sig,
                                  GM_ADDR workspace, GM_ADDR mlen_buf);
#endif

namespace {
constexpr size_t kSkBytes = mldsa65_sign_device::kSecretKeyBytes;
constexpr size_t kSigBytes = mldsa65_sign_device::kSigBytes;
constexpr size_t kRndBytes = mldsa65_sign_device::kRndBytes;
constexpr size_t kWsBytes = mldsa65_sign_device::kWorkspaceBytes;
constexpr size_t kMaxMsg = mldsa65_sign_device::kMaxMsgBytes;

/** 将 aiv-ntt fwd+intt 表写入 workspace 约定偏移（与设备 Init 一致）。 */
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
    uint32_t blockDim = 1;

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes);
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(kMaxMsg);
    uint8_t *rndBuf = (uint8_t *)AscendC::GmAlloc(kRndBytes);
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(kSigBytes);
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes);
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(4);

    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skBuf, kSkBytes) || rs != kSkBytes) {
        std::fprintf(stderr, "FAIL: read sk.bin\n");
        return 1;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndBuf, kRndBytes) || rs != kRndBytes) {
        std::fprintf(stderr, "FAIL: read rnd.bin\n");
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

    std::memset(sigBuf, 0, kSigBytes);
    std::memset(wsBuf, 0, kWsBytes);
    FillAivNttTables(wsBuf);
    ICPU_RUN_KF(aiv_mldsa_sign_gm, blockDim, skBuf, msgBuf, rndBuf, sigBuf, wsBuf, mlenBuf);

    if (!WriteFile("./output/sig.bin", sigBuf, kSigBytes)) {
        return 2;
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

    uint8_t *skHost = nullptr, *msgHost = nullptr, *rndHost = nullptr, *sigHost = nullptr;
    uint8_t *mlenHost = nullptr, *wsHost = nullptr;
    uint8_t *skDev = nullptr, *msgDev = nullptr, *rndDev = nullptr, *sigDev = nullptr;
    uint8_t *wsDev = nullptr, *mlenDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&skHost), kSkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&msgHost), kMaxMsg));
    CHECK_ACL(aclrtMallocHost((void **)(&rndHost), kRndBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&sigHost), kSigBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mlenHost), 4));
    CHECK_ACL(aclrtMallocHost((void **)(&wsHost), kWsBytes));

    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skHost, kSkBytes) || rs != kSkBytes) {
        return 1;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndHost, kRndBytes) || rs != kRndBytes) {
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

    CHECK_ACL(aclrtMalloc((void **)&skDev, kSkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgDev, kMaxMsg, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rndDev, kRndBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigDev, kSigBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsDev, kWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenDev, 4, ACL_MEM_MALLOC_HUGE_FIRST));

    CHECK_ACL(aclrtMemcpy(skDev, kSkBytes, skHost, kSkBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgDev, mlen, msgHost, mlen, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(rndDev, kRndBytes, rndHost, kRndBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenDev, 4, mlenHost, 4, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsDev, kWsBytes, wsHost, kWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));

    ACLRT_LAUNCH_KERNEL(aiv_mldsa_sign_gm)
    (blockDim, stream, skDev, msgDev, rndDev, sigDev, wsDev, mlenDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(sigHost, kSigBytes, sigDev, kSigBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/sig.bin", sigHost, kSigBytes)) {
        return 2;
    }

    CHECK_ACL(aclrtFree(skDev));
    CHECK_ACL(aclrtFree(msgDev));
    CHECK_ACL(aclrtFree(rndDev));
    CHECK_ACL(aclrtFree(sigDev));
    CHECK_ACL(aclrtFree(wsDev));
    CHECK_ACL(aclrtFree(mlenDev));
    CHECK_ACL(aclrtFreeHost(skHost));
    CHECK_ACL(aclrtFreeHost(msgHost));
    CHECK_ACL(aclrtFreeHost(rndHost));
    CHECK_ACL(aclrtFreeHost(sigHost));
    CHECK_ACL(aclrtFreeHost(mlenHost));
    CHECK_ACL(aclrtFreeHost(wsHost));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
