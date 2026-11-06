/**
 * @file main.cpp
 * @brief Host：ML-DSA-87 KeyGen · cube-ntt MIX fuse · MULTI_INST。
 * nInst==1：blockDim=16（BAT 跨 AIC）；nInst>1：blockDim=N（每 AIC 一份，串行 BAT）。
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
#include "aclrtlaunch_kg_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR uint8_t *
#endif
extern "C" void kg_fused_1(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR kg_ws, GM_ADDR cube_x, GM_ADDR cube_z,
                           GM_ADDR matrix_fwd, GM_ADDR matrix_inv, GM_ADDR twiddle, GM_ADDR cube_workspace,
                           GM_ADDR tiling, uint32_t nInst);
#endif

namespace {

using namespace mldsa87_cube;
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
        std::printf("FAIL: tiling mismatch\n");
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

    const size_t seedBytes = static_cast<size_t>(kSeedBytes) * nInst;
    const size_t pkBytes = static_cast<size_t>(kPublicKeyBytes) * nInst;
    const size_t skBytes = static_cast<size_t>(kSecretKeyBytes) * nInst;
    const size_t kgWsBytes = static_cast<size_t>(kWorkspaceBytes) * nInst;
    const size_t cubeXZOne = static_cast<size_t>(kCubeBatch) * kN * sizeof(int32_t);
    const size_t cubeXBytes = cubeXZOne * nInst;
    const size_t cubeZBytes = cubeXBytes;
    const size_t mBytes = matrixFwd.size() * sizeof(int8_t);
    const size_t twBytes = twiddle.size() * sizeof(int32_t);
    const size_t tilingBytes = sizeof(NttTilingData);
    const size_t cubeWsOne = kSystemWorkspaceBytes + 2UL * layout.totalBytes;
    const size_t cubeWsBytes = cubeWsOne * nInst;

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    uint8_t *seedBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(seedBytes));
    uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(pkBytes));
    uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(skBytes));
    uint8_t *kgWs = (uint8_t *)AscendC::GmAlloc(MaxAlloc(kgWsBytes));
    uint8_t *xBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeXBytes));
    uint8_t *zBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeZBytes));
    uint8_t *mFwdBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(mBytes));
    uint8_t *mInvBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(mBytes));
    uint8_t *twBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(twBytes));
    uint8_t *cubeWs = (uint8_t *)AscendC::GmAlloc(MaxAlloc(cubeWsBytes));
    uint8_t *tilingBuf = (uint8_t *)AscendC::GmAlloc(MaxAlloc(tilingBytes));
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedBuf, seedBytes) || rs != seedBytes) {
        std::printf("FAIL: seed.bin want %zu B\n", seedBytes);
        return 10;
    }
    std::memset(kgWs, 0, kgWsBytes);
    std::memset(cubeWs, 0, cubeWsBytes);
    std::memset(xBuf, 0, cubeXBytes);
    std::memset(zBuf, 0, cubeZBytes);
    std::memcpy(tilingBuf, &tiling, tilingBytes);
    std::memcpy(twBuf, twiddle.data(), twBytes);
    std::memcpy(mFwdBuf, matrixFwd.data(), mBytes);
    std::memcpy(mInvBuf, matrixInv.data(), mBytes);

    ICPU_RUN_KF(kg_fused_1, launchBlockDim, seedBuf, pkBuf, skBuf, kgWs, xBuf, zBuf, mFwdBuf, mInvBuf, twBuf, cubeWs,
                tilingBuf, nInst);

    if (!WriteFile("./output/pk.bin", pkBuf, pkBytes) || !WriteFile("./output/sk.bin", skBuf, skBytes)) {
        return 11;
    }
    AscendC::GmFree((void *)seedBuf);
    AscendC::GmFree((void *)pkBuf);
    AscendC::GmFree((void *)skBuf);
    AscendC::GmFree((void *)kgWs);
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

    uint8_t *seedHost = nullptr, *pkHost = nullptr, *skHost = nullptr, *kgHost = nullptr;
    uint8_t *seedDev = nullptr, *pkDev = nullptr, *skDev = nullptr, *kgDev = nullptr;
    uint8_t *xHost = nullptr, *zHost = nullptr, *mFwdHost = nullptr, *mInvHost = nullptr, *twHost = nullptr,
            *tilingHost = nullptr;
    uint8_t *xDev = nullptr, *zDev = nullptr, *mFwdDev = nullptr, *mInvDev = nullptr, *twDev = nullptr,
            *cubeWsDev = nullptr, *tilingDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&seedHost), seedBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&pkHost), pkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&skHost), skBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&kgHost), kgWsBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&xHost), cubeXBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&zHost), cubeZBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mFwdHost), mBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mInvHost), mBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&twHost), twBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&tilingHost), tilingBytes));
    size_t rs = 0;
    if (!ReadFile("./input/seed.bin", rs, seedHost, seedBytes) || rs != seedBytes) {
        std::printf("FAIL: seed.bin want %zu B\n", seedBytes);
        return 10;
    }
    std::memset(kgHost, 0, kgWsBytes);
    std::memset(xHost, 0, cubeXBytes);
    std::memset(zHost, 0, cubeZBytes);
    std::memcpy(mFwdHost, matrixFwd.data(), mBytes);
    std::memcpy(mInvHost, matrixInv.data(), mBytes);
    std::memcpy(twHost, twiddle.data(), twBytes);
    std::memcpy(tilingHost, &tiling, tilingBytes);

    CHECK_ACL(aclrtMalloc((void **)&seedDev, seedBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&pkDev, pkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&skDev, skBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&kgDev, kgWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&xDev, cubeXBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&zDev, cubeZBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mFwdDev, mBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mInvDev, mBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&twDev, twBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cubeWsDev, cubeWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tilingDev, tilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));

    CHECK_ACL(aclrtMemcpy(seedDev, seedBytes, seedHost, seedBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(kgDev, kgWsBytes, kgHost, kgWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(xDev, cubeXBytes, xHost, cubeXBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(zDev, cubeZBytes, zHost, cubeZBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mFwdDev, mBytes, mFwdHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mInvDev, mBytes, mInvHost, mBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(twDev, twBytes, twHost, twBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(tilingDev, tilingBytes, tilingHost, tilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(cubeWsDev, cubeWsBytes, 0, cubeWsBytes));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(kg_fused_1)
    (launchBlockDim, stream, seedDev, pkDev, skDev, kgDev, xDev, zDev, mFwdDev, mInvDev, twDev, cubeWsDev, tilingDev,
     nInst);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(pkHost, pkBytes, pkDev, pkBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(skHost, skBytes, skDev, skBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    if (!WriteFile("./output/pk.bin", pkHost, pkBytes) || !WriteFile("./output/sk.bin", skHost, skBytes)) {
        return 11;
    }

    CHECK_ACL(aclrtFree(seedDev));
    CHECK_ACL(aclrtFree(pkDev));
    CHECK_ACL(aclrtFree(skDev));
    CHECK_ACL(aclrtFree(kgDev));
    CHECK_ACL(aclrtFree(xDev));
    CHECK_ACL(aclrtFree(zDev));
    CHECK_ACL(aclrtFree(mFwdDev));
    CHECK_ACL(aclrtFree(mInvDev));
    CHECK_ACL(aclrtFree(twDev));
    CHECK_ACL(aclrtFree(cubeWsDev));
    CHECK_ACL(aclrtFree(tilingDev));
    CHECK_ACL(aclrtFreeHost(seedHost));
    CHECK_ACL(aclrtFreeHost(pkHost));
    CHECK_ACL(aclrtFreeHost(skHost));
    CHECK_ACL(aclrtFreeHost(kgHost));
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
    std::printf("[OK] cube-keygen-87 MULTI_INST=%u finished\n", nInst);
    return 0;
}
