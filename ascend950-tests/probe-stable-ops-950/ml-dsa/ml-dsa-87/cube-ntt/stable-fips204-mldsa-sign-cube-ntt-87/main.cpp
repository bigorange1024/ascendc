/**
 * @file main.cpp
 * @brief Host：ML-DSA-87 Sign_internal · cube-ntt MIX fuse · MULTI_INST。
 * nInst==1：blockDim=16（BAT 跨 AIC）；nInst>1：blockDim=N（每 AIC 一份，串行 BAT）。
 * 拒采环在设备内；同种子×N 保证各实例拒采路径对齐 SyncAll。
 */
#include "data_utils.h"
#include "host_cube_util.hpp"
#include "params.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <chrono>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_sig_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR uint8_t *
#endif
extern "C" void sig_fused_1(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd, GM_ADDR sig, GM_ADDR mlen_gm,
                            GM_ADDR sig_ws, GM_ADDR cube_x, GM_ADDR cube_z, GM_ADDR matrix_fwd,
                            GM_ADDR matrix_inv, GM_ADDR twiddle, GM_ADDR cube_workspace, GM_ADDR tiling,
                            uint32_t nInst);
#endif

namespace {

using namespace mldsa87_cube_sign;
constexpr size_t kMinGm = 1024;
constexpr size_t kSystemWorkspaceBytes = 16UL * 1024UL * 1024UL;
constexpr int32_t kBatLaunchBlockDim = 16;
constexpr uint32_t kMaxMultiInst = 28U;  // Ascend950PR: 28 AIC

uint32_t ParseMultiInst()
{
    const char *e = std::getenv("MULTI_INST");
    if (e == nullptr || e[0] == '\0') {
        return 1U;
    }
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || v == 0UL || v > static_cast<unsigned long>(kMaxMultiInst)) {
        std::printf("[FATAL] MULTI_INST invalid: %s (want 1..%u; cube full-chip ≤28 on Ascend950PR)\n", e, kMaxMultiInst);
        std::exit(9);
    }
    return static_cast<uint32_t>(v);
}

size_t MaxAlloc(size_t n)
{
    return n > kMinGm ? n : kMinGm;
}

} // namespace

int32_t main()
{
    const uint32_t nInst = ParseMultiInst();
    std::vector<NttTilingData> tilingVector;
    std::vector<int8_t> matrixFwdRaw, matrixInvRaw;
    std::vector<int32_t> twiddle;
    if (!ReadBinary("input/input_tiling.bin", tilingVector) || tilingVector.size() != 1U ||
        !ReadBinary("input/M_mldsa_forward.bin", matrixFwdRaw) ||
        !ReadBinary("input/M_mldsa_inverse.bin", matrixInvRaw) ||
        !ReadBinary("input/twiddle_phase12.bin", twiddle)) {
        std::printf("FAIL: missing cube LUT/tiling\n");
        return 1;
    }
    NttTilingData tiling = tilingVector[0];
    if (tiling.q != kQ || tiling.n != kN || tiling.polyCount != kCubeBatch) {
        std::printf("FAIL: tiling mismatch n=%d q=%d polyCount=%d\n", tiling.n, tiling.q, tiling.polyCount);
        return 2;
    }
    const int32_t batDim = tiling_one::LaunchBlockDim(tiling);
    if (batDim != kBatLaunchBlockDim) {
        std::printf("FAIL: expected tiling launchDim=%d got %d\n", kBatLaunchBlockDim, batDim);
        return 3;
    }
    const int32_t launchBlockDim = (nInst == 1U) ? batDim : static_cast<int32_t>(nInst);
    std::printf("[MULTI_INST] N=%u blockDim=%d mode=%s\n", nInst, launchBlockDim,
                (nInst == 1U) ? "bat16-parallel" : "serial-bat-per-aic");

    std::vector<int8_t> matrixFwd =
        PrepackBatMatricesToB1Nz(matrixFwdRaw, static_cast<size_t>(tiling.phase1KernelN));
    std::vector<int8_t> matrixInv =
        PrepackBatMatricesToB1Nz(matrixInvRaw, static_cast<size_t>(tiling.phase1KernelN));
    const FourStepWorkspaceLayout layout = tiling_fourstep::MakeWorkspaceLayout(tiling);

    const size_t skBytes = static_cast<size_t>(kSecretKeyBytes) * nInst;
    const size_t sigDevBytes = static_cast<size_t>(kSigBytesAligned) * nInst;
    const size_t rndBytes = static_cast<size_t>(kRndBytes) * nInst;
    const size_t maxMsg = static_cast<size_t>(kMaxMsgBytes) * nInst;
    const size_t mlenBytes = 4UL * nInst;
    const size_t sigWsBytes = static_cast<size_t>(kWorkspaceBytes) * nInst;
    const size_t cubeXZOne = static_cast<size_t>(kCubeBatch) * kN * sizeof(int32_t);
    const size_t cubeXBytes = cubeXZOne * nInst;
    const size_t cubeZBytes = cubeXBytes;
    const size_t mBytes = matrixFwd.size() * sizeof(int8_t);
    const size_t twBytes = twiddle.size() * sizeof(int32_t);
    const size_t tilingBytes = sizeof(NttTilingData);
    const size_t cubeWsOne =
        kSystemWorkspaceBytes + static_cast<size_t>(kUserWsSlots) * layout.totalBytes;
    const size_t cubeWsBytes = cubeWsOne * nInst;
    const size_t aBytes = static_cast<size_t>(kWsAWords) * sizeof(int32_t);
    const size_t aOff = static_cast<size_t>(kWsA) * sizeof(int32_t);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(skBytes));
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(maxMsg));
    uint8_t *rndBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(rndBytes));
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(sigDevBytes));
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(mlenBytes));
    uint8_t *sigWs = (uint8_t *)AscendC::GmAlloc(MaxAlloc(sigWsBytes));
    uint8_t *xBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeXBytes));
    uint8_t *zBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeZBytes));
    uint8_t *mFwdBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(mBytes));
    uint8_t *mInvBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(mBytes));
    uint8_t *twBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(twBytes));
    uint8_t *cubeWs = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeWsBytes));
    uint8_t *tilingBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(tilingBytes));

    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skBuf, skBytes) || rs != skBytes) {
        std::printf("FAIL: read sk.bin want %zu B\n", skBytes);
        return 10;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndBuf, rndBytes) || rs != rndBytes) {
        std::printf("FAIL: read rnd.bin want %zu B\n", rndBytes);
        return 10;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenBuf, mlenBytes) || rs != mlenBytes) {
        std::printf("FAIL: read mlen.bin want %zu B\n", mlenBytes);
        return 10;
    }
    const uint32_t mlen0 = static_cast<uint32_t>(mlenBuf[0]) | (static_cast<uint32_t>(mlenBuf[1]) << 8) |
                           (static_cast<uint32_t>(mlenBuf[2]) << 16) |
                           (static_cast<uint32_t>(mlenBuf[3]) << 24);
    if (mlen0 == 0 || mlen0 > static_cast<uint32_t>(kMaxMsgBytes)) {
        std::printf("FAIL: mlen0=%u\n", mlen0);
        return 10;
    }
    std::memset(msgBuf, 0, maxMsg);
    if (!ReadFile("./input/msg.bin", rs, msgBuf, maxMsg) || rs != maxMsg) {
        const size_t tight = static_cast<size_t>(mlen0) * nInst;
        if (!ReadFile("./input/msg.bin", rs, msgBuf, tight) || rs != tight) {
            std::printf("FAIL: read msg.bin\n");
            return 10;
        }
        for (uint32_t i = nInst; i-- > 0;) {
            std::memmove(msgBuf + static_cast<size_t>(i) * kMaxMsgBytes,
                         msgBuf + static_cast<size_t>(i) * mlen0, mlen0);
        }
    }

    std::memset(sigBuf, 0, sigDevBytes);
    std::memset(sigWs, 0, sigWsBytes);
    std::memset(cubeWs, 0, cubeWsBytes);
    std::memset(xBuf, 0, cubeXBytes);
    std::memset(zBuf, 0, cubeZBytes);
    {
        std::vector<uint8_t> aOne(aBytes);
        size_t ars = 0;
        if (!(ReadFile("./input/A_expand.bin", ars, aOne.data(), aBytes) && ars == aBytes)) {
            std::printf("FAIL: missing/bad A_expand.bin\n");
            return 10;
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(sigWs + static_cast<size_t>(i) * kWorkspaceBytes + aOff, aOne.data(), aBytes);
        }
        std::printf("[info] host A_expand loaded %zuB ×%u into sig_ws\n", aBytes, nInst);
    }
    std::memcpy(tilingBuf, &tiling, tilingBytes);
    std::memcpy(twBuf, twiddle.data(), twBytes);
    std::memcpy(mFwdBuf, matrixFwd.data(), mBytes);
    std::memcpy(mInvBuf, matrixInv.data(), mBytes);

    ICPU_RUN_KF(sig_fused_1, launchBlockDim, skBuf, msgBuf, rndBuf, sigBuf, mlenBuf, sigWs, xBuf, zBuf,
                mFwdBuf, mInvBuf, twBuf, cubeWs, tilingBuf, nInst);

    {
        const int32_t *wsI32 = reinterpret_cast<const int32_t *>(sigWs);
        std::printf("[diag] expand_mask_iters(kappa)=%d ctrl=%d\n",
                    static_cast<int>(wsI32[kWsNonce]), static_cast<int>(wsI32[kWsCtrl]));
    }

    // 设备槽 kSigBytesAligned → 落盘紧凑 kSigBytes×N
    {
        std::vector<uint8_t> packed(static_cast<size_t>(kSigBytes) * nInst);
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(packed.data() + static_cast<size_t>(i) * kSigBytes,
                        sigBuf + static_cast<size_t>(i) * kSigBytesAligned, kSigBytes);
        }
        if (!WriteFile("./output/sig.bin", packed.data(), packed.size())) {
            return 11;
        }
    }
    AscendC::GmFree((void *)skBuf);
    AscendC::GmFree((void *)msgBuf);
    AscendC::GmFree((void *)rndBuf);
    AscendC::GmFree((void *)sigBuf);
    AscendC::GmFree((void *)mlenBuf);
    AscendC::GmFree((void *)sigWs);
    AscendC::GmFree((void *)xBuf);
    AscendC::GmFree((void *)zBuf);
    AscendC::GmFree((void *)mFwdBuf);
    AscendC::GmFree((void *)mInvBuf);
    AscendC::GmFree((void *)twBuf);
    AscendC::GmFree((void *)cubeWs);
    AscendC::GmFree((void *)tilingBuf);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    if (const char *envDev = std::getenv("ASCEND_DEVICE_ID")) {
        deviceId = static_cast<int32_t>(std::atoi(envDev));
    }
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    uint8_t *skHost = nullptr, *msgHost = nullptr, *rndHost = nullptr, *sigHost = nullptr;
    uint8_t *mlenHost = nullptr, *sigWsHost = nullptr;
    uint8_t *xHost = nullptr, *zHost = nullptr, *mFwdHost = nullptr, *mInvHost = nullptr, *twHost = nullptr,
            *tilingHost = nullptr;
    uint8_t *skDev = nullptr, *msgDev = nullptr, *rndDev = nullptr, *sigDev = nullptr, *mlenDev = nullptr;
    uint8_t *sigWsDev = nullptr, *xDev = nullptr, *zDev = nullptr, *mFwdDev = nullptr, *mInvDev = nullptr,
            *twDev = nullptr, *cubeWsDev = nullptr, *tilingDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&skHost), skBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&msgHost), maxMsg));
    CHECK_ACL(aclrtMallocHost((void **)(&rndHost), rndBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&sigHost), sigDevBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mlenHost), mlenBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&sigWsHost), sigWsBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&xHost), cubeXBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&zHost), cubeZBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mFwdHost), mBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mInvHost), mBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&twHost), twBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&tilingHost), tilingBytes));

    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skHost, skBytes) || rs != skBytes) {
        return 10;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndHost, rndBytes) || rs != rndBytes) {
        return 10;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenHost, mlenBytes) || rs != mlenBytes) {
        return 10;
    }
    const uint32_t mlen0 = static_cast<uint32_t>(mlenHost[0]) | (static_cast<uint32_t>(mlenHost[1]) << 8) |
                           (static_cast<uint32_t>(mlenHost[2]) << 16) |
                           (static_cast<uint32_t>(mlenHost[3]) << 24);
    if (mlen0 == 0 || mlen0 > static_cast<uint32_t>(kMaxMsgBytes)) {
        return 10;
    }
    std::memset(msgHost, 0, maxMsg);
    if (!ReadFile("./input/msg.bin", rs, msgHost, maxMsg) || rs != maxMsg) {
        const size_t tight = static_cast<size_t>(mlen0) * nInst;
        if (!ReadFile("./input/msg.bin", rs, msgHost, tight) || rs != tight) {
            return 10;
        }
        for (uint32_t i = nInst; i-- > 0;) {
            std::memmove(msgHost + static_cast<size_t>(i) * kMaxMsgBytes,
                         msgHost + static_cast<size_t>(i) * mlen0, mlen0);
        }
    }

    std::memset(sigWsHost, 0, sigWsBytes);
    std::memset(xHost, 0, cubeXBytes);
    std::memset(zHost, 0, cubeZBytes);
    {
        std::vector<uint8_t> aOne(aBytes);
        size_t ars = 0;
        if (!(ReadFile("./input/A_expand.bin", ars, aOne.data(), aBytes) && ars == aBytes)) {
            return 10;
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(sigWsHost + static_cast<size_t>(i) * kWorkspaceBytes + aOff, aOne.data(), aBytes);
        }
    }
    std::memcpy(mFwdHost, matrixFwd.data(), mBytes);
    std::memcpy(mInvHost, matrixInv.data(), mBytes);
    std::memcpy(twHost, twiddle.data(), twBytes);
    std::memcpy(tilingHost, &tiling, tilingBytes);

    CHECK_ACL(aclrtMalloc((void **)&skDev, skBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgDev, maxMsg, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rndDev, rndBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigDev, sigDevBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenDev, mlenBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigWsDev, sigWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&xDev, cubeXBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&zDev, cubeZBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mFwdDev, mBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mInvDev, mBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&twDev, twBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cubeWsDev, cubeWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tilingDev, tilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));

    CHECK_ACL(aclrtMemcpy(skDev, skBytes, skHost, skBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgDev, maxMsg, msgHost, maxMsg, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(rndDev, rndBytes, rndHost, rndBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenDev, mlenBytes, mlenHost, mlenBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(sigWsDev, sigWsBytes, sigWsHost, sigWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(xDev, cubeXBytes, xHost, cubeXBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(zDev, cubeZBytes, zHost, cubeZBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mFwdDev, mBytes, mFwdHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mInvDev, mBytes, mInvHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(twDev, twBytes, twHost, twBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(tilingDev, tilingBytes, tilingHost, tilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(cubeWsDev, cubeWsBytes, 0, cubeWsBytes));
    CHECK_ACL(aclrtMemset(sigDev, sigDevBytes, 0, sigDevBytes));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(sig_fused_1)
    (launchBlockDim, stream, skDev, msgDev, rndDev, sigDev, mlenDev, sigWsDev, xDev, zDev, mFwdDev, mInvDev,
     twDev, cubeWsDev, tilingDev, nInst);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(sigHost, sigDevBytes, sigDev, sigDevBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    {
        std::vector<uint8_t> packed(static_cast<size_t>(kSigBytes) * nInst);
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(packed.data() + static_cast<size_t>(i) * kSigBytes,
                        sigHost + static_cast<size_t>(i) * kSigBytesAligned, kSigBytes);
        }
        if (!WriteFile("./output/sig.bin", packed.data(), packed.size())) {
            return 11;
        }
    }

    CHECK_ACL(aclrtFree(skDev));
    CHECK_ACL(aclrtFree(msgDev));
    CHECK_ACL(aclrtFree(rndDev));
    CHECK_ACL(aclrtFree(sigDev));
    CHECK_ACL(aclrtFree(mlenDev));
    CHECK_ACL(aclrtFree(sigWsDev));
    CHECK_ACL(aclrtFree(xDev));
    CHECK_ACL(aclrtFree(zDev));
    CHECK_ACL(aclrtFree(mFwdDev));
    CHECK_ACL(aclrtFree(mInvDev));
    CHECK_ACL(aclrtFree(twDev));
    CHECK_ACL(aclrtFree(cubeWsDev));
    CHECK_ACL(aclrtFree(tilingDev));
    CHECK_ACL(aclrtFreeHost(skHost));
    CHECK_ACL(aclrtFreeHost(msgHost));
    CHECK_ACL(aclrtFreeHost(rndHost));
    CHECK_ACL(aclrtFreeHost(sigHost));
    CHECK_ACL(aclrtFreeHost(mlenHost));
    CHECK_ACL(aclrtFreeHost(sigWsHost));
    CHECK_ACL(aclrtFreeHost(xHost));
    CHECK_ACL(aclrtFreeHost(zHost));
    CHECK_ACL(aclrtFreeHost(mFwdHost));
    CHECK_ACL(aclrtFreeHost(mInvHost));
    CHECK_ACL(aclrtFreeHost(twHost));
    CHECK_ACL(aclrtFreeHost(tilingHost));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    std::printf("[OK] cube-sign-87 MULTI_INST=%u finished\n", nInst);
    return 0;
}
