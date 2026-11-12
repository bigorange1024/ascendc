/**
 * 【stable · MULTI_INST + T_io · 2026-10-26】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k4
 * 自 history T23 探针迁入：blockDim=N 每核/每 AIV 一份完整算子；默认 MULTI_INST=1。
 * 主口径：[T_io]（input 已在 NPU → 标准输出 Host 可读）；与 F205/DSA 对齐。
 */
/**
 * T23 cube multi-inst Host：MULTI_INST=N → blockDim=N（AIC）；每 AIC 一份 KeyGen。
 */
#include "data_utils.h"
#include "shake_general_tiling_data.h"
#include "tiling_host.hpp"
#include "tiling.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_kk_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void kk_fused_1(GM_ADDR ek_out, GM_ADDR dk_out, GM_ADDR h_out, GM_ADDR z_out,
                           GM_ADDR dk_kem_out, GM_ADDR a_hat, GM_ADDR s_in, GM_ADDR e_in,
                           GM_ADDR rho, GM_ADDR s_ntt, GM_ADDR e_ntt, GM_ADDR t_hat,
                           GM_ADDR gammas, GM_ADDR ws_ntt, GM_ADDR dz, GM_ADDR prf_ws,
                           GM_ADDR src_ws, GM_ADDR x_ws, GM_ADDR len_ws, GM_ADDR shake_tiling,
                           TilingData tiling, uint32_t nInst, uint32_t wsNttBytes);
#endif

static int g_hostLaunchCount = 0;

static void ResolveNttSizes(const TilingData *tiling, size_t *srcFileSize, size_t *dstFileSize,
                            size_t *wsFileSize)
{
    const int32_t maxBenchTile = tiling->q == 3329 ? tiling_one::max_kernel_bench_tile_kyber
                                                   : tiling_one::max_kernel_bench_tile;
    const size_t wsBench =
        tiling->bench < maxBenchTile ? (size_t)tiling->bench : (size_t)maxBenchTile;
    *wsFileSize = tiling_one::WorkspaceSizeForBench(wsBench);
    *srcFileSize = tiling_one::n * sizeof(int32_t) * (size_t)tiling->bench;
    *dstFileSize = *srcFileSize;
}

namespace {
constexpr size_t kK = 4;
constexpr size_t kPolyN = 256;
constexpr size_t kDzBytes = 64;
constexpr size_t kRhoBytes = 32;
constexpr size_t kHashBytes = 32;
constexpr size_t kEkBytes = 1568;
constexpr size_t kDkPkeBytes = 1536;
constexpr size_t kDkKemBytes = 3168;
constexpr size_t kAHatBytes = kK * kK * kPolyN * sizeof(int32_t);
constexpr size_t kVecBytes = kK * kPolyN * sizeof(int32_t);
constexpr size_t kGammaBytes = (kPolyN / 2) * sizeof(int32_t);
constexpr size_t kPrfBytes = 8U * 128U;
constexpr size_t kSrcBytes = 8U * kPolyN * sizeof(int32_t);
constexpr uint32_t kPrfBatch = 8U;
constexpr uint32_t kPrfMaxMsgLen = 64U;
constexpr uint32_t kPrfOutLen = 128U;
constexpr size_t kXBytes = static_cast<size_t>(kPrfBatch) * kPrfMaxMsgLen;
constexpr size_t kLenBytes = static_cast<size_t>(kPrfBatch) * sizeof(uint32_t);
constexpr size_t kShakeTilingBytes = sizeof(ShakeGeneralTilingData);
#ifdef ASCENDC_CPU_DEBUG
constexpr size_t kMinAlloc = 1024;
#endif

uint32_t ParseMultiInst()
{
    const char *e = std::getenv("MULTI_INST");
    if (e == nullptr || e[0] == '\0') {
        return 1U;
    }
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || v == 0UL || v > 28UL) {
        std::printf("[FATAL] MULTI_INST invalid: %s (want 1..28; cube full-chip ≤28 on Ascend950PR)\n", e);
        std::exit(9);
    }
    return static_cast<uint32_t>(v);
}

#ifdef ASCENDC_CPU_DEBUG
size_t MaxAlloc(size_t n)
{
    return n > kMinAlloc ? n : kMinAlloc;
}
#endif
}  // namespace

static bool HostLoadPacked(uint8_t *dz, uint8_t *wsNtt, uint8_t *gammas, size_t matMFileSize,
                           size_t gammaBytes, size_t wsFileSize, uint32_t nInst)
{
    size_t dzNeed = kDzBytes * nInst;
    size_t dzR = dzNeed, nttR = matMFileSize, gR = gammaBytes;
    if (!ReadFile("./input/dz.bin", dzR, dz, dzNeed) || dzR != dzNeed) {
        std::printf("[cube-mi] need input/dz.bin (%zu B packed)\n", dzNeed);
        return false;
    }
    // 一份 M4_ntt 复制到每个实例的 ws 槽
    uint8_t *m4 = (uint8_t *)std::malloc(matMFileSize);
    if (m4 == nullptr) {
        return false;
    }
    if (!ReadFile("./input/M4_ntt.bin", nttR, m4, matMFileSize) || nttR != matMFileSize) {
        std::printf("[cube-mi] need input/M4_ntt.bin\n");
        std::free(m4);
        return false;
    }
    for (uint32_t i = 0; i < nInst; ++i) {
        std::memcpy(wsNtt + static_cast<size_t>(i) * wsFileSize, m4, matMFileSize);
        if (wsFileSize > matMFileSize) {
            std::memset(wsNtt + static_cast<size_t>(i) * wsFileSize + matMFileSize, 0,
                        wsFileSize - matMFileSize);
        }
    }
    std::free(m4);
    if (!ReadFile("./input/gammas.bin", gR, gammas, gammaBytes) || gR != gammaBytes) {
        std::printf("[cube-mi] need input/gammas.bin\n");
        return false;
    }
    return true;
}

static bool HostWritePacked(const uint8_t *ek, const uint8_t *dkKem, uint32_t nInst)
{
    if (!WriteFile("./output/ek_kem.bin", ek, kEkBytes * nInst)) {
        return false;
    }
    if (!WriteFile("./output/dk_kem.bin", dkKem, kDkKemBytes * nInst)) {
        return false;
    }
    return true;
}

int32_t main(int32_t argc, char *argv[])
{
    (void)argc;
    (void)argv;
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 KeyGen per AIC; cube-ntt)\n", nInst, blockDim);

    size_t tilingSize = 64;
    static_assert(sizeof(TilingData) <= 64, "");
    size_t matMFileSize = tiling_one::n * tiling_one::n * 4;

    ShakeGeneralTilingData shakeTiling{};
    FillShakeTiling(&shakeTiling, kPrfBatch, kPrfMaxMsgLen, kPrfOutLen, SHAKE256_RATE_BYTES);
    // SHAKE 内嵌 ProcessInline：tiling.blockDim 保持 1，勿跟外层多 AIC 混
    shakeTiling.blockDim = 1U;

#ifdef ASCENDC_CPU_DEBUG
    uint8_t *tiling_data = (uint8_t *)AscendC::GmAlloc(tilingSize);
    ReadFile("./input/tiling.bin", tilingSize, tiling_data, tilingSize);
    if (tilingSize != sizeof(TilingData)) {
        return 8;
    }
    TilingData *tiling = (TilingData *)tiling_data;

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != kVecBytes) {
        std::printf("[cube-mi] FATAL size mismatch src=%zu\n", srcFileSize);
        return 7;
    }
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    auto allocN = [](size_t per, uint32_t n) -> uint8_t * {
        return (uint8_t *)AscendC::GmAlloc(MaxAlloc(per * n));
    };
    uint8_t *ek = allocN(kEkBytes, nInst);
    uint8_t *dk = allocN(kDkPkeBytes, nInst);
    uint8_t *hOut = allocN(kHashBytes, nInst);
    uint8_t *zOut = allocN(kHashBytes, nInst);
    uint8_t *dkKem = allocN(kDkKemBytes, nInst);
    uint8_t *aHat = allocN(kAHatBytes, nInst);
    uint8_t *sIn = allocN(kVecBytes, nInst);
    uint8_t *eIn = allocN(kVecBytes, nInst);
    uint8_t *rho = allocN(kRhoBytes, nInst);
    uint8_t *sNtt = allocN(kVecBytes, nInst);
    uint8_t *eNtt = allocN(kVecBytes, nInst);
    uint8_t *tHat = allocN(kVecBytes, nInst);
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(MaxAlloc(kGammaBytes));
    uint8_t *wsNtt = allocN(wsFileSize, nInst);
    uint8_t *dz = allocN(kDzBytes, nInst);
    uint8_t *prfWs = allocN(kPrfBytes, nInst);
    uint8_t *srcWs = allocN(kSrcBytes, nInst);
    uint8_t *xWs = allocN(kXBytes, nInst);
    uint8_t *lenWs = allocN(kLenBytes, nInst);
    uint8_t *shakeTil = (uint8_t *)AscendC::GmAlloc(MaxAlloc(kShakeTilingBytes));

    std::memset(ek, 0, kEkBytes * nInst);
    std::memset(dk, 0, kDkPkeBytes * nInst);
    std::memset(hOut, 0, kHashBytes * nInst);
    std::memset(zOut, 0, kHashBytes * nInst);
    std::memset(dkKem, 0, kDkKemBytes * nInst);
    std::memset(aHat, 0, kAHatBytes * nInst);
    std::memset(sIn, 0, kVecBytes * nInst);
    std::memset(eIn, 0, kVecBytes * nInst);
    std::memset(rho, 0, kRhoBytes * nInst);
    std::memset(sNtt, 0, kVecBytes * nInst);
    std::memset(eNtt, 0, kVecBytes * nInst);
    std::memset(tHat, 0, kVecBytes * nInst);
    std::memset(prfWs, 0, kPrfBytes * nInst);
    std::memset(srcWs, 0, kSrcBytes * nInst);
    std::memset(xWs, 0, kXBytes * nInst);
    std::memset(lenWs, 0, kLenBytes * nInst);

    if (!HostLoadPacked(dz, wsNtt, gammas, matMFileSize, kGammaBytes, wsFileSize, nInst)) {
        return 11;
    }
    std::memcpy(shakeTil, &shakeTiling, kShakeTilingBytes);

    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(kk_fused_1, blockDim, ek, dk, hOut, zOut, dkKem, aHat, sIn, eIn, rho, sNtt, eNtt,
                tHat, gammas, wsNtt, dz, prfWs, srcWs, xWs, lenWs, shakeTil, *tiling, nInst,
                wsNttBytes);
    ++g_hostLaunchCount;

    if (!HostWritePacked(ek, dkKem, nInst)) {
        return 53;
    }

    AscendC::GmFree((void *)ek);
    AscendC::GmFree((void *)dk);
    AscendC::GmFree((void *)hOut);
    AscendC::GmFree((void *)zOut);
    AscendC::GmFree((void *)dkKem);
    AscendC::GmFree((void *)aHat);
    AscendC::GmFree((void *)sIn);
    AscendC::GmFree((void *)eIn);
    AscendC::GmFree((void *)rho);
    AscendC::GmFree((void *)sNtt);
    AscendC::GmFree((void *)eNtt);
    AscendC::GmFree((void *)tHat);
    AscendC::GmFree((void *)gammas);
    AscendC::GmFree((void *)wsNtt);
    AscendC::GmFree((void *)dz);
    AscendC::GmFree((void *)prfWs);
    AscendC::GmFree((void *)srcWs);
    AscendC::GmFree((void *)xWs);
    AscendC::GmFree((void *)lenWs);
    AscendC::GmFree((void *)shakeTil);
    AscendC::GmFree((void *)tiling_data);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    if (const char *envDev = std::getenv("ASCEND_DEVICE_ID")) {
        deviceId = static_cast<int32_t>(std::atoi(envDev));
    }
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    TilingData *tiling = nullptr;
    CHECK_ACL(aclrtMallocHost((void **)(&tiling), tilingSize));
    ReadFile("./input/tiling.bin", tilingSize, tiling, tilingSize);

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != kVecBytes) {
        return 7;
    }
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    uint8_t *ekHost = nullptr, *dkHost = nullptr, *hHost = nullptr, *zHost = nullptr;
    uint8_t *dkKemHost = nullptr, *wsNttHost = nullptr, *gammaHost = nullptr, *dzHost = nullptr;
    uint8_t *shakeHost = nullptr;
    uint8_t *ekDev = nullptr, *dkDev = nullptr, *hDev = nullptr, *zDev = nullptr, *dkKemDev = nullptr;
    uint8_t *aHatDev = nullptr, *sInDev = nullptr, *eInDev = nullptr, *rhoDev = nullptr;
    uint8_t *sNttDev = nullptr, *eNttDev = nullptr, *tHatDev = nullptr, *gammaDev = nullptr;
    uint8_t *wsNttDev = nullptr, *dzDev = nullptr, *prfDev = nullptr, *srcDev = nullptr;
    uint8_t *xDev = nullptr, *lenDev = nullptr, *shakeDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&ekHost), kEkBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&dkHost), kDkPkeBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&hHost), kHashBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&zHost), kHashBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&dkKemHost), kDkKemBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), kGammaBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&dzHost), kDzBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&shakeHost), kShakeTilingBytes));

    CHECK_ACL(aclrtMalloc((void **)&ekDev, kEkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dkDev, kDkPkeBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&hDev, kHashBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&zDev, kHashBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dkKemDev, kDkKemBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&aHatDev, kAHatBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sInDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&eInDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rhoDev, kRhoBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sNttDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&eNttDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tHatDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&gammaDev, kGammaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsNttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dzDev, kDzBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&prfDev, kPrfBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&srcDev, kSrcBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&xDev, kXBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&lenDev, kLenBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&shakeDev, kShakeTilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));

    if (!HostLoadPacked(dzHost, wsNttHost, gammaHost, matMFileSize, kGammaBytes, wsFileSize,
                        nInst)) {
        return 11;
    }
    std::memcpy(shakeHost, &shakeTiling, kShakeTilingBytes);

    CHECK_ACL(aclrtMemcpy(dzDev, kDzBytes * nInst, dzHost, kDzBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, kGammaBytes, gammaHost, kGammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize * nInst, wsNttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(shakeDev, kShakeTilingBytes, shakeHost, kShakeTilingBytes,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(ekDev, kEkBytes * nInst, 0, kEkBytes * nInst));
    CHECK_ACL(aclrtMemset(dkDev, kDkPkeBytes * nInst, 0, kDkPkeBytes * nInst));
    CHECK_ACL(aclrtMemset(hDev, kHashBytes * nInst, 0, kHashBytes * nInst));
    CHECK_ACL(aclrtMemset(zDev, kHashBytes * nInst, 0, kHashBytes * nInst));
    CHECK_ACL(aclrtMemset(dkKemDev, kDkKemBytes * nInst, 0, kDkKemBytes * nInst));
    CHECK_ACL(aclrtMemset(aHatDev, kAHatBytes * nInst, 0, kAHatBytes * nInst));
    CHECK_ACL(aclrtMemset(sInDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(eInDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes * nInst, 0, kRhoBytes * nInst));
    CHECK_ACL(aclrtMemset(sNttDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(eNttDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(tHatDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(prfDev, kPrfBytes * nInst, 0, kPrfBytes * nInst));
    CHECK_ACL(aclrtMemset(srcDev, kSrcBytes * nInst, 0, kSrcBytes * nInst));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(kk_fused_1)
    (blockDim, stream, ekDev, dkDev, hDev, zDev, dkKemDev, aHatDev, sInDev, eInDev, rhoDev,
     sNttDev, eNttDev, tHatDev, gammaDev, wsNttDev, dzDev, prfDev, srcDev, xDev, lenDev, shakeDev,
     tiling, nInst, wsNttBytes);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(ekHost, kEkBytes * nInst, ekDev, kEkBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(dkKemHost, kDkKemBytes * nInst, dkKemDev, kDkKemBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));

    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    if (!HostWritePacked(ekHost, dkKemHost, nInst)) {
        return 53;
    }

    CHECK_ACL(aclrtFree(ekDev));
    CHECK_ACL(aclrtFree(dkDev));
    CHECK_ACL(aclrtFree(hDev));
    CHECK_ACL(aclrtFree(zDev));
    CHECK_ACL(aclrtFree(dkKemDev));
    CHECK_ACL(aclrtFree(aHatDev));
    CHECK_ACL(aclrtFree(sInDev));
    CHECK_ACL(aclrtFree(eInDev));
    CHECK_ACL(aclrtFree(rhoDev));
    CHECK_ACL(aclrtFree(sNttDev));
    CHECK_ACL(aclrtFree(eNttDev));
    CHECK_ACL(aclrtFree(tHatDev));
    CHECK_ACL(aclrtFree(gammaDev));
    CHECK_ACL(aclrtFree(wsNttDev));
    CHECK_ACL(aclrtFree(dzDev));
    CHECK_ACL(aclrtFree(prfDev));
    CHECK_ACL(aclrtFree(srcDev));
    CHECK_ACL(aclrtFree(xDev));
    CHECK_ACL(aclrtFree(lenDev));
    CHECK_ACL(aclrtFree(shakeDev));
    CHECK_ACL(aclrtFreeHost(ekHost));
    CHECK_ACL(aclrtFreeHost(dkHost));
    CHECK_ACL(aclrtFreeHost(hHost));
    CHECK_ACL(aclrtFreeHost(zHost));
    CHECK_ACL(aclrtFreeHost(dkKemHost));
    CHECK_ACL(aclrtFreeHost(wsNttHost));
    CHECK_ACL(aclrtFreeHost(gammaHost));
    CHECK_ACL(aclrtFreeHost(dzHost));
    CHECK_ACL(aclrtFreeHost(shakeHost));
    CHECK_ACL(aclrtFreeHost(tiling));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    if (g_hostLaunchCount != 1) {
        std::printf("[cube-mi] FATAL launch_count=%d\n", g_hostLaunchCount);
        return 99;
    }
    std::printf("[cube-mi] OK launch=1 MULTI_INST=%u\n", nInst);
    return 0;
}
