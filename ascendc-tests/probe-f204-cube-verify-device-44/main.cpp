/**
 * @file main.cpp
 * @brief Host：ML-DSA-44 Verify_internal · 1-launch MIX fuse（cube-ntt；禁 aiv-ntt）。
 * INTT = 同 NTT 流水线换 inverse LUT。早拒经 SyncAll 后全核同退。
 */
#include "data_utils.h"
#include "host_cube_util.hpp"
#include "params.hpp"

#include <cstdio>
#include <cstring>
#include <vector>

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
                            GM_ADDR matrix_inv, GM_ADDR twiddle, GM_ADDR cube_workspace, GM_ADDR tiling);
#endif

namespace {

using namespace mldsa44_cube_verify;
#ifdef ASCENDC_CPU_DEBUG
constexpr size_t kMinGm = 1024;
#endif
constexpr size_t kSystemWorkspaceBytes = 16UL * 1024UL * 1024UL;
constexpr int32_t kMaxLaunchBlockDim = 16;

} // namespace

int32_t main()
{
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
    const int32_t launchBlockDim = tiling_one::LaunchBlockDim(tiling);
    if (launchBlockDim <= 0 || launchBlockDim > kMaxLaunchBlockDim) {
        return 3;
    }
    std::vector<int8_t> matrixFwd =
        PrepackBatMatricesToB1Nz(matrixFwdRaw, static_cast<size_t>(tiling.phase1KernelN));
    std::vector<int8_t> matrixInv =
        PrepackBatMatricesToB1Nz(matrixInvRaw, static_cast<size_t>(tiling.phase1KernelN));
    const FourStepWorkspaceLayout layout = tiling_fourstep::MakeWorkspaceLayout(tiling);

    const size_t pkBytes = kPublicKeyBytes;
    const size_t sigBytes = kSigBytes;
    const size_t okBytes = kOkBytes;
    const size_t maxMsg = kMaxMsgBytes;
    const size_t verWsBytes = kWorkspaceBytes;
    const size_t cubeXBytes = static_cast<size_t>(kCubeBatch) * kN * sizeof(int32_t);
    const size_t cubeZBytes = cubeXBytes;
    const size_t mBytes = matrixFwd.size() * sizeof(int8_t);
    const size_t twBytes = twiddle.size() * sizeof(int32_t);
    const size_t tilingBytes = sizeof(NttTilingData);
    const size_t cubeWsBytes =
        kSystemWorkspaceBytes + static_cast<size_t>(kUserWsSlots) * layout.totalBytes;

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(std::max(pkBytes, kMinGm));
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(std::max(sigBytes, kMinGm));
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(std::max(maxMsg, kMinGm));
    uint8_t *okBuf = (uint8_t *)AscendC::GmAlloc(std::max(okBytes, kMinGm));
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(kMinGm);
    uint8_t *verWs = (uint8_t *)AscendC::GmAlloc(std::max(verWsBytes, kMinGm));
    uint8_t *xBuf = (uint8_t *)AscendC::GmAlloc(std::max(cubeXBytes, kMinGm));
    uint8_t *zBuf = (uint8_t *)AscendC::GmAlloc(std::max(cubeZBytes, kMinGm));
    uint8_t *mFwdBuf = (uint8_t *)AscendC::GmAlloc(std::max(mBytes, kMinGm));
    uint8_t *mInvBuf = (uint8_t *)AscendC::GmAlloc(std::max(mBytes, kMinGm));
    uint8_t *twBuf = (uint8_t *)AscendC::GmAlloc(std::max(twBytes, kMinGm));
    uint8_t *cubeWs = (uint8_t *)AscendC::GmAlloc(std::max(cubeWsBytes, kMinGm));
    uint8_t *tilingBuf = (uint8_t *)AscendC::GmAlloc(std::max(tilingBytes, kMinGm));

    size_t rs = 0;
    if (!ReadFile("./input/pk.bin", rs, pkBuf, pkBytes) || rs != pkBytes) {
        std::printf("FAIL: read pk.bin\n");
        return 10;
    }
    if (!ReadFile("./input/sig.bin", rs, sigBuf, sigBytes) || rs != sigBytes) {
        std::printf("FAIL: read sig.bin\n");
        return 10;
    }
    if (!ReadFile("./input/mlen.bin", rs, mlenBuf, 4) || rs != 4) {
        std::printf("FAIL: read mlen.bin\n");
        return 10;
    }
    const uint32_t mlen = static_cast<uint32_t>(mlenBuf[0]) | (static_cast<uint32_t>(mlenBuf[1]) << 8) |
                          (static_cast<uint32_t>(mlenBuf[2]) << 16) |
                          (static_cast<uint32_t>(mlenBuf[3]) << 24);
    if (mlen == 0 || mlen > maxMsg) {
        std::printf("FAIL: mlen=%u\n", mlen);
        return 10;
    }
    if (!ReadFile("./input/msg.bin", rs, msgBuf, maxMsg) || rs != mlen) {
        std::printf("FAIL: read msg.bin want=%u got=%zu\n", mlen, rs);
        return 10;
    }

    std::memset(okBuf, 0xff, okBytes);
    std::memset(verWs, 0, verWsBytes);
    std::memset(cubeWs, 0, cubeWsBytes);
    std::memset(xBuf, 0, cubeXBytes);
    std::memset(zBuf, 0, cubeZBytes);
    // Host Â（A_expand.bin）→ ver_ws[kWsA]
    {
        const size_t aBytes = static_cast<size_t>(kWsAWords) * sizeof(int32_t);
        const size_t aOff = static_cast<size_t>(kWsA) * sizeof(int32_t);
        if (aOff + aBytes <= verWsBytes) {
            size_t ars = 0;
            if (ReadFile("./input/A_expand.bin", ars, verWs + aOff, aBytes) && ars == aBytes) {
                std::printf("[info] host A_expand loaded %zuB into ver_ws\n", aBytes);
            } else {
                std::printf("FAIL: missing/bad A_expand.bin\n");
                return 10;
            }
        }
    }
    std::memcpy(tilingBuf, &tiling, tilingBytes);
    std::memcpy(twBuf, twiddle.data(), twBytes);
    std::memcpy(mFwdBuf, matrixFwd.data(), mBytes);
    std::memcpy(mInvBuf, matrixInv.data(), mBytes);

    ICPU_RUN_KF(ver_fused_1, launchBlockDim, pkBuf, sigBuf, msgBuf, okBuf, mlenBuf, verWs, xBuf, zBuf,
                mFwdBuf, mInvBuf, twBuf, cubeWs, tilingBuf);

    {
        const int32_t *wsI32 = reinterpret_cast<const int32_t *>(verWs);
        std::printf("[diag] ctrl=%d\n", static_cast<int>(wsI32[kWsCtrl]));
    }

    if (!WriteFile("./output/ok.bin", okBuf, okBytes)) {
        return 11;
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
    CHECK_ACL(aclrtMallocHost((void **)(&okHost), okBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mlenHost), 4));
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
    if (!ReadFile("./input/mlen.bin", rs, mlenHost, 4) || rs != 4) {
        return 10;
    }
    const uint32_t mlen = static_cast<uint32_t>(mlenHost[0]) | (static_cast<uint32_t>(mlenHost[1]) << 8) |
                          (static_cast<uint32_t>(mlenHost[2]) << 16) |
                          (static_cast<uint32_t>(mlenHost[3]) << 24);
    if (mlen == 0 || mlen > maxMsg) {
        return 10;
    }
    if (!ReadFile("./input/msg.bin", rs, msgHost, maxMsg) || rs != mlen) {
        return 10;
    }

    std::memset(okHost, 0xff, okBytes);
    std::memset(verWsHost, 0, verWsBytes);
    std::memset(xHost, 0, cubeXBytes);
    std::memset(zHost, 0, cubeZBytes);
    {
        const size_t aBytes = static_cast<size_t>(kWsAWords) * sizeof(int32_t);
        const size_t aOff = static_cast<size_t>(kWsA) * sizeof(int32_t);
        size_t ars = 0;
        if (!(ReadFile("./input/A_expand.bin", ars, verWsHost + aOff, aBytes) && ars == aBytes)) {
            return 10;
        }
    }
    std::memcpy(tilingHost, &tiling, tilingBytes);
    std::memcpy(twHost, twiddle.data(), twBytes);
    std::memcpy(mFwdHost, matrixFwd.data(), mBytes);
    std::memcpy(mInvHost, matrixInv.data(), mBytes);

    CHECK_ACL(aclrtMalloc((void **)&pkDev, pkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigDev, sigBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgDev, maxMsg, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&okDev, okBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenDev, 4, ACL_MEM_MALLOC_HUGE_FIRST));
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
    CHECK_ACL(aclrtMemcpy(msgDev, mlen, msgHost, mlen, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(okDev, okBytes, okHost, okBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenDev, 4, mlenHost, 4, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(verWsDev, verWsBytes, verWsHost, verWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(xDev, cubeXBytes, xHost, cubeXBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(zDev, cubeZBytes, zHost, cubeZBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mFwdDev, mBytes, mFwdHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mInvDev, mBytes, mInvHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(twDev, twBytes, twHost, twBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(cubeWsDev, cubeWsBytes, 0, cubeWsBytes));
    CHECK_ACL(aclrtMemcpy(tilingDev, tilingBytes, tilingHost, tilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));

    ACLRT_LAUNCH_KERNEL(ver_fused_1)
    (launchBlockDim, stream, pkDev, sigDev, msgDev, okDev, mlenDev, verWsDev, xDev, zDev, mFwdDev, mInvDev,
     twDev, cubeWsDev, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(okHost, okBytes, okDev, okBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/ok.bin", okHost, okBytes)) {
        return 11;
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
    return 0;
}
