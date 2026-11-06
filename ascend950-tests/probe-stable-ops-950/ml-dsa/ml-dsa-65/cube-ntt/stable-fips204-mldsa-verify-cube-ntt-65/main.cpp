/**
 * @file main.cpp
 * @brief Host：ML-DSA-65 Verify_internal · cube-ntt MIX fuse · MULTI_INST。
 * nInst==1：blockDim=16（BAT 跨 AIC）；nInst>1：blockDim=N（每 AIC 一份，串行 BAT）。
 * INTT = 同 NTT 流水线换 inverse LUT。早拒经 SyncAll 后全核同退（禁部分核先 return）。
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
#include "aclrtlaunch_ver_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR uint8_t *
#endif
extern "C" void ver_fused_1(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg, GM_ADDR ok, GM_ADDR mlen_gm,
                            GM_ADDR ver_ws, GM_ADDR cube_x, GM_ADDR cube_z, GM_ADDR matrix_fwd,
                            GM_ADDR matrix_inv, GM_ADDR twiddle, GM_ADDR cube_workspace, GM_ADDR tiling,
                            uint32_t nInst);
#endif

namespace {

using namespace mldsa65_cube_verify;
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
    // N=1：保留 16-AIC BAT 并行；N>1：blockDim=N，每 AIC 串行 BAT
    const int32_t launchBlockDim = (nInst == 1U) ? batDim : static_cast<int32_t>(nInst);
    std::printf("[MULTI_INST] N=%u blockDim=%d mode=%s\n", nInst, launchBlockDim,
                (nInst == 1U) ? "bat16-parallel" : "serial-bat-per-aic");

    std::vector<int8_t> matrixFwd =
        PrepackBatMatricesToB1Nz(matrixFwdRaw, static_cast<size_t>(tiling.phase1KernelN));
    std::vector<int8_t> matrixInv =
        PrepackBatMatricesToB1Nz(matrixInvRaw, static_cast<size_t>(tiling.phase1KernelN));
    const FourStepWorkspaceLayout layout = tiling_fourstep::MakeWorkspaceLayout(tiling);

    const size_t pkBytes = static_cast<size_t>(kPublicKeyBytes) * nInst;
    const size_t sigBytes = static_cast<size_t>(kSigBytes) * nInst;
    const size_t okDevBytes = static_cast<size_t>(kOkBytesAligned) * nInst;
    const size_t maxMsg = static_cast<size_t>(kMaxMsgBytes) * nInst;
    const size_t mlenBytes = 4UL * nInst;
    const size_t verWsBytes = static_cast<size_t>(kWorkspaceBytes) * nInst;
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
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(pkBytes));
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(sigBytes));
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(maxMsg));
    uint8_t *okBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(okDevBytes));
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(mlenBytes));
    uint8_t *verWs = (uint8_t *)AscendC::GmAlloc(MaxAlloc(verWsBytes));
    uint8_t *xBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeXBytes));
    uint8_t *zBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeZBytes));
    uint8_t *mFwdBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(mBytes));
    uint8_t *mInvBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(mBytes));
    uint8_t *twBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(twBytes));
    uint8_t *cubeWs = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeWsBytes));
    uint8_t *tilingBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(tilingBytes));

    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkBuf, pkBytes) || rs != pkBytes) {
        std::printf("FAIL: read pk.bin want %zu B\n", pkBytes);
        return 10;
    }
    if (!ReadFile("./input/sig.bin", rs, sigBuf, sigBytes) || rs != sigBytes) {
        std::printf("FAIL: read sig.bin want %zu B\n", sigBytes);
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
    // gen_data：msg×N 紧凑；Host 扩到 kMaxMsgBytes 步长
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

    std::memset(okBuf, 0xff, okDevBytes);
    std::memset(verWs, 0, verWsBytes);
    std::memset(cubeWs, 0, cubeWsBytes);
    std::memset(xBuf, 0, cubeXBytes);
    std::memset(zBuf, 0, cubeZBytes);
    // Host Â（A_expand.bin）→ 每实例 ver_ws[kWsA]；文件可为 1 份或 ×N
    {
        std::vector<uint8_t> aOne(aBytes);
        size_t ars = 0;
        if (!(ReadFile("./input/A_expand.bin", ars, aOne.data(), aBytes) && ars == aBytes)) {
            // 尝试 ×N 整文件中的首槽
            std::vector<uint8_t> aAll(aBytes * nInst);
            if (!(ReadFile("./input/A_expand.bin", ars, aAll.data(), aBytes * nInst) &&
                  ars == aBytes * nInst)) {
                std::printf("FAIL: missing/bad A_expand.bin\n");
                return 10;
            }
            std::memcpy(aOne.data(), aAll.data(), aBytes);
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(verWs + static_cast<size_t>(i) * kWorkspaceBytes + aOff, aOne.data(), aBytes);
        }
        std::printf("[info] host A_expand loaded %zuB ×%u into ver_ws\n", aBytes, nInst);
    }
    std::memcpy(tilingBuf, &tiling, tilingBytes);
    std::memcpy(twBuf, twiddle.data(), twBytes);
    std::memcpy(mFwdBuf, matrixFwd.data(), mBytes);
    std::memcpy(mInvBuf, matrixInv.data(), mBytes);

    ICPU_RUN_KF(ver_fused_1, launchBlockDim, pkBuf, sigBuf, msgBuf, okBuf, mlenBuf, verWs, xBuf, zBuf,
                mFwdBuf, mInvBuf, twBuf, cubeWs, tilingBuf, nInst);

    {
        const int32_t *wsI32 = reinterpret_cast<const int32_t *>(verWs);
        std::printf("[diag] ctrl0=%d\n", static_cast<int>(wsI32[kWsCtrl]));
    }

    // 设备 ok 槽 32B/实例 → 落盘 4B LE/实例
    {
        std::vector<uint8_t> packed(static_cast<size_t>(kOkBytes) * nInst);
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(packed.data() + static_cast<size_t>(i) * kOkBytes,
                        okBuf + static_cast<size_t>(i) * kOkBytesAligned, kOkBytes);
        }
        if (!WriteFile("./output/ok.bin", packed.data(), packed.size())) {
            return 11;
        }
    }
    AscendC::GmFree((void *)pkBuf);
    AscendC::GmFree((void *)sigBuf);
    AscendC::GmFree((void *)msgBuf);
    AscendC::GmFree((void *)okBuf);
    AscendC::GmFree((void *)mlenBuf);
    AscendC::GmFree((void *)verWs);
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

    uint8_t *pkHost = nullptr, *sigHost = nullptr, *msgHost = nullptr, *okHost = nullptr;
    uint8_t *mlenHost = nullptr, *verWsHost = nullptr;
    uint8_t *xHost = nullptr, *zHost = nullptr, *mFwdHost = nullptr, *mInvHost = nullptr, *twHost = nullptr,
            *tilingHost = nullptr;
    uint8_t *pkDev = nullptr, *sigDev = nullptr, *msgDev = nullptr, *okDev = nullptr, *mlenDev = nullptr;
    uint8_t *verWsDev = nullptr, *xDev = nullptr, *zDev = nullptr, *mFwdDev = nullptr, *mInvDev = nullptr,
            *twDev = nullptr, *cubeWsDev = nullptr, *tilingDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&pkHost), pkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&sigHost), sigBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&msgHost), maxMsg));
    CHECK_ACL(aclrtMallocHost((void **)(&okHost), okDevBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mlenHost), mlenBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&verWsHost), verWsBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&xHost), cubeXBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&zHost), cubeZBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mFwdHost), mBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mInvHost), mBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&twHost), twBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&tilingHost), tilingBytes));

    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkHost, pkBytes) || rs != pkBytes) {
        return 10;
    }
    if (!ReadFile("./input/sig.bin", rs, sigHost, sigBytes) || rs != sigBytes) {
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

    std::memset(okHost, 0xff, okDevBytes);
    std::memset(verWsHost, 0, verWsBytes);
    std::memset(xHost, 0, cubeXBytes);
    std::memset(zHost, 0, cubeZBytes);
    {
        std::vector<uint8_t> aOne(aBytes);
        size_t ars = 0;
        if (!(ReadFile("./input/A_expand.bin", ars, aOne.data(), aBytes) && ars == aBytes)) {
            return 10;
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(verWsHost + static_cast<size_t>(i) * kWorkspaceBytes + aOff, aOne.data(), aBytes);
        }
    }
    std::memcpy(tilingHost, &tiling, tilingBytes);
    std::memcpy(twHost, twiddle.data(), twBytes);
    std::memcpy(mFwdHost, matrixFwd.data(), mBytes);
    std::memcpy(mInvHost, matrixInv.data(), mBytes);

    CHECK_ACL(aclrtMalloc((void **)&pkDev, pkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigDev, sigBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgDev, maxMsg, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&okDev, okDevBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenDev, mlenBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&verWsDev, verWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&xDev, cubeXBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&zDev, cubeZBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mFwdDev, mBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mInvDev, mBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&twDev, twBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cubeWsDev, cubeWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tilingDev, tilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));

    CHECK_ACL(aclrtMemcpy(pkDev, pkBytes, pkHost, pkBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(sigDev, sigBytes, sigHost, sigBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgDev, maxMsg, msgHost, maxMsg, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(okDev, okDevBytes, okHost, okDevBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenDev, mlenBytes, mlenHost, mlenBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(verWsDev, verWsBytes, verWsHost, verWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(xDev, cubeXBytes, xHost, cubeXBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(zDev, cubeZBytes, zHost, cubeZBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mFwdDev, mBytes, mFwdHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mInvDev, mBytes, mInvHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(twDev, twBytes, twHost, twBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(cubeWsDev, cubeWsBytes, 0, cubeWsBytes));
    CHECK_ACL(aclrtMemcpy(tilingDev, tilingBytes, tilingHost, tilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(ver_fused_1)
    (launchBlockDim, stream, pkDev, sigDev, msgDev, okDev, mlenDev, verWsDev, xDev, zDev, mFwdDev, mInvDev,
     twDev, cubeWsDev, tilingDev, nInst);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(okHost, okDevBytes, okDev, okDevBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    {
        std::vector<uint8_t> packed(static_cast<size_t>(kOkBytes) * nInst);
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(packed.data() + static_cast<size_t>(i) * kOkBytes,
                        okHost + static_cast<size_t>(i) * kOkBytesAligned, kOkBytes);
        }
        if (!WriteFile("./output/ok.bin", packed.data(), packed.size())) {
            return 11;
        }
    }

    CHECK_ACL(aclrtFree(pkDev));
    CHECK_ACL(aclrtFree(sigDev));
    CHECK_ACL(aclrtFree(msgDev));
    CHECK_ACL(aclrtFree(okDev));
    CHECK_ACL(aclrtFree(mlenDev));
    CHECK_ACL(aclrtFree(verWsDev));
    CHECK_ACL(aclrtFree(xDev));
    CHECK_ACL(aclrtFree(zDev));
    CHECK_ACL(aclrtFree(mFwdDev));
    CHECK_ACL(aclrtFree(mInvDev));
    CHECK_ACL(aclrtFree(twDev));
    CHECK_ACL(aclrtFree(cubeWsDev));
    CHECK_ACL(aclrtFree(tilingDev));
    CHECK_ACL(aclrtFreeHost(pkHost));
    CHECK_ACL(aclrtFreeHost(sigHost));
    CHECK_ACL(aclrtFreeHost(msgHost));
    CHECK_ACL(aclrtFreeHost(okHost));
    CHECK_ACL(aclrtFreeHost(mlenHost));
    CHECK_ACL(aclrtFreeHost(verWsHost));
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
    std::printf("[OK] cube-verify-65 MULTI_INST=%u finished\n", nInst);
    return 0;
}
