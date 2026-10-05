/**
 * @file main.cpp
 * @brief Host：ML-DSA-44 Sign_internal · 1-launch MIX fuse（cube-ntt；禁 aiv-ntt）。
 * INTT = 同 NTT 流水线换 inverse LUT。拒采环在设备内。
 */
#include "data_utils.h"
#include "host_cube_util.hpp"
#include "params.hpp"

#include <cstdio>
#include <cstring>
#include <vector>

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
                            GM_ADDR matrix_inv, GM_ADDR twiddle, GM_ADDR cube_workspace, GM_ADDR tiling);
#endif

namespace {

using namespace mldsa44_cube_sign;
constexpr size_t kMinGm = 1024;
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

    const size_t skBytes = kSecretKeyBytes;
    const size_t sigBytes = kSigBytes;
    const size_t rndBytes = kRndBytes;
    const size_t maxMsg = kMaxMsgBytes;
    const size_t sigWsBytes = kWorkspaceBytes;
    const size_t cubeXBytes = static_cast<size_t>(kCubeBatch) * kN * sizeof(int32_t);
    const size_t cubeZBytes = cubeXBytes;
    const size_t mBytes = matrixFwd.size() * sizeof(int8_t);
    const size_t twBytes = twiddle.size() * sizeof(int32_t);
    const size_t tilingBytes = sizeof(NttTilingData);
    // 每 Cube 墙独占一槽（承 KeyGen「用一次」）；槽数见 kUserWsSlots
    const size_t cubeWsBytes =
        kSystemWorkspaceBytes + static_cast<size_t>(kUserWsSlots) * layout.totalBytes;

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(std::max(skBytes, kMinGm));
    uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(std::max(maxMsg, kMinGm));
    uint8_t *rndBuf = (uint8_t *)AscendC::GmAlloc(std::max(rndBytes, kMinGm));
    uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(std::max(sigBytes, kMinGm));
    uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(kMinGm);
    uint8_t *sigWs = (uint8_t *)AscendC::GmAlloc(std::max(sigWsBytes, kMinGm));
    uint8_t *xBuf = (uint8_t *)AscendC::GmAlloc(std::max(cubeXBytes, kMinGm));
    uint8_t *zBuf = (uint8_t *)AscendC::GmAlloc(std::max(cubeZBytes, kMinGm));
    uint8_t *mFwdBuf = (uint8_t *)AscendC::GmAlloc(std::max(mBytes, kMinGm));
    uint8_t *mInvBuf = (uint8_t *)AscendC::GmAlloc(std::max(mBytes, kMinGm));
    uint8_t *twBuf = (uint8_t *)AscendC::GmAlloc(std::max(twBytes, kMinGm));
    uint8_t *cubeWs = (uint8_t *)AscendC::GmAlloc(std::max(cubeWsBytes, kMinGm));
    uint8_t *tilingBuf = (uint8_t *)AscendC::GmAlloc(std::max(tilingBytes, kMinGm));

    size_t rs = 0;
    if (!ReadFile("./input/sk.bin", rs, skBuf, skBytes) || rs != skBytes) {
        std::printf("FAIL: read sk.bin\n");
        return 10;
    }
    if (!ReadFile("./input/rnd.bin", rs, rndBuf, rndBytes) || rs != rndBytes) {
        std::printf("FAIL: read rnd.bin\n");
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

    std::memset(sigBuf, 0, sigBytes);
    std::memset(sigWs, 0, sigWsBytes);
    std::memset(cubeWs, 0, cubeWsBytes);
    std::memset(xBuf, 0, cubeXBytes);
    std::memset(zBuf, 0, cubeZBytes);
    // Optional Host Â（A_expand.bin）；缺文件则靠设备 SignExpandA
    {
        const size_t aBytes =
            static_cast<size_t>(mldsa44_cube_sign::kWsAWords) * sizeof(int32_t);
        const size_t aOff =
            static_cast<size_t>(mldsa44_cube_sign::kWsA) * sizeof(int32_t);
        if (aOff + aBytes <= sigWsBytes) {
            size_t ars = 0;
            if (ReadFile("./input/A_expand.bin", ars, sigWs + aOff, aBytes) && ars == aBytes) {
                std::printf("[info] host A_expand loaded %zuB into sig_ws\n", aBytes);
            }
        }
    }
    std::memcpy(tilingBuf, &tiling, tilingBytes);
    std::memcpy(twBuf, twiddle.data(), twBytes);
    std::memcpy(mFwdBuf, matrixFwd.data(), mBytes);
    std::memcpy(mInvBuf, matrixInv.data(), mBytes);

    ICPU_RUN_KF(sig_fused_1, launchBlockDim, skBuf, msgBuf, rndBuf, sigBuf, mlenBuf, sigWs, xBuf, zBuf,
                mFwdBuf, mInvBuf, twBuf, cubeWs, tilingBuf);

    // κ=ExpandMask 次数 = 拒采迭代数（诊断 SIM 预算）
    {
        const int32_t *wsI32 = reinterpret_cast<const int32_t *>(sigWs);
        std::printf("[diag] expand_mask_iters(kappa)=%d ctrl=%d\n",
                    static_cast<int>(wsI32[mldsa44_cube_sign::kWsNonce]),
                    static_cast<int>(wsI32[mldsa44_cube_sign::kWsCtrl]));
    }

    if (!WriteFile("./output/sig.bin", sigBuf, sigBytes)) {
        return 11;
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
    CHECK_ACL(aclrtMallocHost((void **)(&sigHost), sigBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mlenHost), 4));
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

    std::memset(sigWsHost, 0, sigWsBytes);
    std::memset(xHost, 0, cubeXBytes);
    std::memset(zHost, 0, cubeZBytes);
    {
        const size_t aBytes =
            static_cast<size_t>(mldsa44_cube_sign::kWsAWords) * sizeof(int32_t);
        const size_t aOff =
            static_cast<size_t>(mldsa44_cube_sign::kWsA) * sizeof(int32_t);
        if (aOff + aBytes <= sigWsBytes) {
            size_t ars = 0;
            if (ReadFile("./input/A_expand.bin", ars, sigWsHost + aOff, aBytes) && ars == aBytes) {
                std::printf("[info] host A_expand loaded %zuB into sig_ws\n", aBytes);
            }
        }
    }
    std::memcpy(mFwdHost, matrixFwd.data(), mBytes);
    std::memcpy(mInvHost, matrixInv.data(), mBytes);
    std::memcpy(twHost, twiddle.data(), twBytes);
    std::memcpy(tilingHost, &tiling, tilingBytes);

    CHECK_ACL(aclrtMalloc((void **)&skDev, skBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&msgDev, maxMsg, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rndDev, rndBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigDev, sigBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mlenDev, 4, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sigWsDev, sigWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&xDev, cubeXBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&zDev, cubeZBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mFwdDev, mBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mInvDev, mBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&twDev, twBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cubeWsDev, cubeWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tilingDev, tilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));

    CHECK_ACL(aclrtMemcpy(skDev, skBytes, skHost, skBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgDev, mlen, msgHost, mlen, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(rndDev, rndBytes, rndHost, rndBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenDev, 4, mlenHost, 4, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(sigWsDev, sigWsBytes, sigWsHost, sigWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(xDev, cubeXBytes, xHost, cubeXBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(zDev, cubeZBytes, zHost, cubeZBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mFwdDev, mBytes, mFwdHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mInvDev, mBytes, mInvHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(twDev, twBytes, twHost, twBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(tilingDev, tilingBytes, tilingHost, tilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(cubeWsDev, cubeWsBytes, 0, cubeWsBytes));
    CHECK_ACL(aclrtMemset(sigDev, sigBytes, 0, sigBytes));

    ACLRT_LAUNCH_KERNEL(sig_fused_1)
    (launchBlockDim, stream, skDev, msgDev, rndDev, sigDev, mlenDev, sigWsDev, xDev, zDev, mFwdDev, mInvDev,
     twDev, cubeWsDev, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(sigHost, sigBytes, sigDev, sigBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/sig.bin", sigHost, sigBytes)) {
        return 11;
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
    std::printf("[OK] cube-sign-44 1-launch MIX fuse finished\n");
    return 0;
}
