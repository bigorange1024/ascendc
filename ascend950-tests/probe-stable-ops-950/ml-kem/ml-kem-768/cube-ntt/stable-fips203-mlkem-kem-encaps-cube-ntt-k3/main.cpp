/**
 * 【stable · MULTI_INST + T_io · 2026-10-26】
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3
 * 自 history T23 探针迁入：blockDim=N 每核/每 AIV 一份完整算子；默认 MULTI_INST=1。
 * 主口径：[T_io]（input 已在 NPU → 标准输出 Host 可读）；与 F205/DSA 对齐。
 */
/**
 * T23 cube multi-inst Host：MULTI_INST=N → blockDim=N（AIC）；每 AIC 一份 Encaps。
 * 探针：probe-f203-cube-multi-inst-kem-encaps-k3
 */
#include "data_utils.h"
#include "tiling.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_enc_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void enc_fused_1(GM_ADDR c_out, GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out,
                            GM_ADDR e2_out, GM_ADDR ek_kem, GM_ADDR K_out, GM_ADDR rho,
                            GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR m,
                            GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch, int32_t k,
                            int32_t n, int32_t q, int32_t nonce0, TilingData tiling,
                            uint32_t nInst, uint32_t wsNttBytes);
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
constexpr int32_t kMatvecK = 3;
constexpr int32_t kMatvecN = 256;
constexpr int32_t kMatvecQ = 3329;
constexpr int32_t kPrepNonce0 = 0;
constexpr size_t kEkKemBytes = 1184;
constexpr size_t kSharedBytes = 32;
constexpr size_t kMsgBytes = 32;
constexpr size_t kRBytes = 32;
constexpr size_t kRhoBytes = 32;
constexpr size_t kC1PolyBytes = 320;
constexpr size_t kC2Bytes = 128;
constexpr size_t kCipherBytes = kMatvecK * kC1PolyBytes + kC2Bytes;
constexpr size_t kPrepOutBytes =
    static_cast<size_t>(kMatvecK) * static_cast<size_t>(kMatvecN) * sizeof(int32_t);
constexpr size_t kAHatBytes = static_cast<size_t>(kMatvecK) * static_cast<size_t>(kMatvecK) *
                              static_cast<size_t>(kMatvecN) * sizeof(int32_t);
constexpr size_t kSHatBytes = kPrepOutBytes;
constexpr size_t kTHatBytes = kSHatBytes;
constexpr size_t kVHatBytes = static_cast<size_t>(kMatvecN) * sizeof(int32_t);
constexpr size_t kGammaBytes = (static_cast<size_t>(kMatvecN) / 2U) * sizeof(int32_t);
constexpr size_t kPackUBytes = kSHatBytes;
constexpr size_t kPackVBytes = kVHatBytes;
constexpr size_t kScratchBytes = 4 * kSHatBytes + 2 * kVHatBytes;
#ifdef ASCENDC_CPU_DEBUG
constexpr size_t kMinAlloc = 1024;
#endif

static_assert(kCipherBytes == 1088, "cipher size must match param");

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

/** 读 packed ek|m × nInst；共享 LUT ×1；将 M4 复制到每实例 ws 槽。 */
static bool HostLoadPacked(uint8_t *ek, uint8_t *m, uint8_t *wsNtt, uint8_t *wsIntt,
                           uint8_t *gammas, size_t matMFileSize, size_t gammaBytes,
                           size_t wsFileSize, uint32_t nInst)
{
    size_t ekNeed = kEkKemBytes * nInst;
    size_t mNeed = kMsgBytes * nInst;
    size_t ekR = ekNeed, mR = mNeed, gR = gammaBytes, nttR = matMFileSize, inttR = matMFileSize;
    if (!ReadFile("./input/ek_kem.bin", ekR, ek, ekNeed) || ekR != ekNeed) {
        std::printf("[cube-mi-enc] need input/ek_kem.bin (%zu B packed)\n", ekNeed);
        return false;
    }
    if (!ReadFile("./input/m.bin", mR, m, mNeed) || mR != mNeed) {
        std::printf("[cube-mi-enc] need input/m.bin (%zu B packed)\n", mNeed);
        return false;
    }
    uint8_t *m4n = (uint8_t *)std::malloc(matMFileSize);
    uint8_t *m4i = (uint8_t *)std::malloc(matMFileSize);
    if (m4n == nullptr || m4i == nullptr) {
        std::free(m4n);
        std::free(m4i);
        return false;
    }
    if (!ReadFile("./input/M4_ntt.bin", nttR, m4n, matMFileSize) || nttR != matMFileSize) {
        std::printf("[cube-mi-enc] need input/M4_ntt.bin\n");
        std::free(m4n);
        std::free(m4i);
        return false;
    }
    if (!ReadFile("./input/M4_intt.bin", inttR, m4i, matMFileSize) || inttR != matMFileSize) {
        std::printf("[cube-mi-enc] need input/M4_intt.bin\n");
        std::free(m4n);
        std::free(m4i);
        return false;
    }
    for (uint32_t i = 0; i < nInst; ++i) {
        std::memcpy(wsNtt + static_cast<size_t>(i) * wsFileSize, m4n, matMFileSize);
        std::memcpy(wsIntt + static_cast<size_t>(i) * wsFileSize, m4i, matMFileSize);
        if (wsFileSize > matMFileSize) {
            std::memset(wsNtt + static_cast<size_t>(i) * wsFileSize + matMFileSize, 0,
                        wsFileSize - matMFileSize);
            std::memset(wsIntt + static_cast<size_t>(i) * wsFileSize + matMFileSize, 0,
                        wsFileSize - matMFileSize);
        }
    }
    std::free(m4n);
    std::free(m4i);
    if (!ReadFile("./input/gammas.bin", gR, gammas, gammaBytes) || gR != gammaBytes) {
        std::printf("[cube-mi-enc] need input/gammas.bin\n");
        return false;
    }
    return true;
}

static bool HostWritePacked(const uint8_t *c, const uint8_t *K, uint32_t nInst)
{
    if (!WriteFile("./output/c.bin", c, kCipherBytes * nInst)) {
        return false;
    }
    if (!WriteFile("./output/K.bin", K, kSharedBytes * nInst)) {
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
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 Encaps per AIC; cube-ntt)\n", nInst, blockDim);

    size_t tilingSize = 64;
    static_assert(sizeof(TilingData) <= 64, "");
    size_t matMFileSize = tiling_one::n * tiling_one::n * 4;

#ifdef ASCENDC_CPU_DEBUG
    uint8_t *tiling_data = (uint8_t *)AscendC::GmAlloc(tilingSize);
    ReadFile("./input/tiling.bin", tilingSize, tiling_data, tilingSize);
    if (tilingSize != sizeof(TilingData)) {
        return 8;
    }
    TilingData *tiling = (TilingData *)tiling_data;

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != kPrepOutBytes) {
        std::printf("[cube-mi-enc] FATAL size mismatch src=%zu prep=%zu\n", srcFileSize,
                    kPrepOutBytes);
        return 7;
    }
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    auto allocN = [](size_t per, uint32_t n) -> uint8_t * {
        return (uint8_t *)AscendC::GmAlloc(MaxAlloc(per * n));
    };
    uint8_t *cOut = allocN(kCipherBytes, nInst);
    uint8_t *aHat = allocN(kAHatBytes, nInst);
    uint8_t *y = allocN(kPrepOutBytes, nInst);
    uint8_t *e1 = allocN(kPackUBytes, nInst);
    uint8_t *e2 = allocN(kPackVBytes, nInst);
    uint8_t *ek = allocN(kEkKemBytes, nInst);
    uint8_t *K = allocN(kSharedBytes, nInst);
    uint8_t *rho = allocN(kRhoBytes, nInst);
    uint8_t *r = allocN(kRBytes, nInst);
    uint8_t *tPub = allocN(kTHatBytes, nInst);
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(MaxAlloc(kGammaBytes));
    uint8_t *m = allocN(kMsgBytes, nInst);
    uint8_t *wsNtt = allocN(wsFileSize, nInst);
    uint8_t *wsIntt = allocN(wsFileSize, nInst);
    uint8_t *scratch = allocN(kScratchBytes, nInst);

    std::memset(cOut, 0, kCipherBytes * nInst);
    std::memset(aHat, 0, kAHatBytes * nInst);
    std::memset(y, 0, kPrepOutBytes * nInst);
    std::memset(e1, 0, kPackUBytes * nInst);
    std::memset(e2, 0, kPackVBytes * nInst);
    std::memset(K, 0, kSharedBytes * nInst);
    std::memset(rho, 0, kRhoBytes * nInst);
    std::memset(r, 0, kRBytes * nInst);
    std::memset(tPub, 0, kTHatBytes * nInst);
    std::memset(scratch, 0, kScratchBytes * nInst);

    if (!HostLoadPacked(ek, m, wsNtt, wsIntt, gammas, matMFileSize, kGammaBytes, wsFileSize,
                        nInst)) {
        return 11;
    }

    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(enc_fused_1, blockDim, cOut, aHat, y, e1, e2, ek, K, rho, r, tPub, gammas, m,
                wsNtt, wsIntt, scratch, kMatvecK, kMatvecN, kMatvecQ, kPrepNonce0, *tiling, nInst,
                wsNttBytes);
    ++g_hostLaunchCount;

    if (!HostWritePacked(cOut, K, nInst)) {
        return 53;
    }

    AscendC::GmFree((void *)cOut);
    AscendC::GmFree((void *)aHat);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)ek);
    AscendC::GmFree((void *)K);
    AscendC::GmFree((void *)rho);
    AscendC::GmFree((void *)r);
    AscendC::GmFree((void *)tPub);
    AscendC::GmFree((void *)gammas);
    AscendC::GmFree((void *)m);
    AscendC::GmFree((void *)wsNtt);
    AscendC::GmFree((void *)wsIntt);
    AscendC::GmFree((void *)scratch);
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
    if (srcFileSize != kPrepOutBytes) {
        return 7;
    }
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    uint8_t *cHost = nullptr, *kHost = nullptr, *ekHost = nullptr, *mHost = nullptr;
    uint8_t *wsNttHost = nullptr, *wsInttHost = nullptr, *gammaHost = nullptr;
    uint8_t *cDev = nullptr, *kDev = nullptr, *ekDev = nullptr, *mDev = nullptr;
    uint8_t *aHatDev = nullptr, *yDev = nullptr, *e1Dev = nullptr, *e2Dev = nullptr;
    uint8_t *rhoDev = nullptr, *rDev = nullptr, *tPubDev = nullptr, *gammaDev = nullptr;
    uint8_t *wsNttDev = nullptr, *wsInttDev = nullptr, *scratchDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&cHost), kCipherBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&kHost), kSharedBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&ekHost), kEkKemBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&mHost), kMsgBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsInttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), kGammaBytes));

    CHECK_ACL(aclrtMalloc((void **)&cDev, kCipherBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&kDev, kSharedBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&ekDev, kEkKemBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mDev, kMsgBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&aHatDev, kAHatBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&yDev, kPrepOutBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e1Dev, kPackUBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e2Dev, kPackVBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rhoDev, kRhoBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rDev, kRBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tPubDev, kTHatBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&gammaDev, kGammaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsNttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsInttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&scratchDev, kScratchBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));

    if (!HostLoadPacked(ekHost, mHost, wsNttHost, wsInttHost, gammaHost, matMFileSize, kGammaBytes,
                        wsFileSize, nInst)) {
        return 11;
    }

    CHECK_ACL(aclrtMemcpy(ekDev, kEkKemBytes * nInst, ekHost, kEkKemBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mDev, kMsgBytes * nInst, mHost, kMsgBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, kGammaBytes, gammaHost, kGammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize * nInst, wsNttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsInttDev, wsFileSize * nInst, wsInttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(cDev, kCipherBytes * nInst, 0, kCipherBytes * nInst));
    CHECK_ACL(aclrtMemset(kDev, kSharedBytes * nInst, 0, kSharedBytes * nInst));
    CHECK_ACL(aclrtMemset(aHatDev, kAHatBytes * nInst, 0, kAHatBytes * nInst));
    CHECK_ACL(aclrtMemset(yDev, kPrepOutBytes * nInst, 0, kPrepOutBytes * nInst));
    CHECK_ACL(aclrtMemset(e1Dev, kPackUBytes * nInst, 0, kPackUBytes * nInst));
    CHECK_ACL(aclrtMemset(e2Dev, kPackVBytes * nInst, 0, kPackVBytes * nInst));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes * nInst, 0, kRhoBytes * nInst));
    CHECK_ACL(aclrtMemset(rDev, kRBytes * nInst, 0, kRBytes * nInst));
    CHECK_ACL(aclrtMemset(tPubDev, kTHatBytes * nInst, 0, kTHatBytes * nInst));
    CHECK_ACL(aclrtMemset(scratchDev, kScratchBytes * nInst, 0, kScratchBytes * nInst));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(enc_fused_1)
    (blockDim, stream, cDev, aHatDev, yDev, e1Dev, e2Dev, ekDev, kDev, rhoDev, rDev, tPubDev,
     gammaDev, mDev, wsNttDev, wsInttDev, scratchDev, kMatvecK, kMatvecN, kMatvecQ, kPrepNonce0,
     tiling, nInst, wsNttBytes);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(cHost, kCipherBytes * nInst, cDev, kCipherBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(kHost, kSharedBytes * nInst, kDev, kSharedBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));

    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    if (!HostWritePacked(cHost, kHost, nInst)) {
        return 53;
    }

    CHECK_ACL(aclrtFree(cDev));
    CHECK_ACL(aclrtFree(kDev));
    CHECK_ACL(aclrtFree(ekDev));
    CHECK_ACL(aclrtFree(mDev));
    CHECK_ACL(aclrtFree(aHatDev));
    CHECK_ACL(aclrtFree(yDev));
    CHECK_ACL(aclrtFree(e1Dev));
    CHECK_ACL(aclrtFree(e2Dev));
    CHECK_ACL(aclrtFree(rhoDev));
    CHECK_ACL(aclrtFree(rDev));
    CHECK_ACL(aclrtFree(tPubDev));
    CHECK_ACL(aclrtFree(gammaDev));
    CHECK_ACL(aclrtFree(wsNttDev));
    CHECK_ACL(aclrtFree(wsInttDev));
    CHECK_ACL(aclrtFree(scratchDev));
    CHECK_ACL(aclrtFreeHost(cHost));
    CHECK_ACL(aclrtFreeHost(kHost));
    CHECK_ACL(aclrtFreeHost(ekHost));
    CHECK_ACL(aclrtFreeHost(mHost));
    CHECK_ACL(aclrtFreeHost(wsNttHost));
    CHECK_ACL(aclrtFreeHost(wsInttHost));
    CHECK_ACL(aclrtFreeHost(gammaHost));
    CHECK_ACL(aclrtFreeHost(tiling));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    if (g_hostLaunchCount != 1) {
        std::printf("[cube-mi-enc] FATAL launch_count=%d\n", g_hostLaunchCount);
        return 99;
    }
    std::printf("[cube-mi-enc] OK launch=1 MULTI_INST=%u\n", nInst);
    return 0;
}
