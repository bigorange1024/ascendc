/**
 * 【stable · MULTI_INST + T_io · 2026-10-26】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k4
 * 自 history T23 探针迁入：blockDim=N 每核/每 AIV 一份完整算子；默认 MULTI_INST=1。
 * 主口径：[T_io]（input 已在 NPU → 标准输出 Host 可读）；与 F205/DSA 对齐。
 */
/**
 * T23 cube multi-inst Host：MULTI_INST=N → blockDim=N（AIC）；每 AIC 一份 Decaps。
 * ML-KEM-1024 · cube-ntt · packed dk|c → packed K。
 */
#include "data_utils.h"
#include "tiling.h"
#include "dec_inc/dec_tiling.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_dp07_decaps_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void dp07_decaps_fused_1(GM_ADDR K_out, GM_ADDR c_prime, GM_ADDR dk_kem, GM_ADDR c_in,
                                    GM_ADDR m_prime, GM_ADDR k_prime, GM_ADDR dec_ws, GM_ADDR a_hat,
                                    GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR rho,
                                    GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR ws_ntt,
                                    GM_ADDR ws_intt, GM_ADDR scratch, int32_t k, int32_t n,
                                    int32_t q, int32_t nonce0, TilingData tiling, uint32_t nInst,
                                    uint32_t wsNttBytes);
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
constexpr size_t kDkKemBytes = 3168;
constexpr size_t kCipherBytes = 1568;
constexpr size_t kSharedBytes = 32;
constexpr size_t kMsgBytes = 32;
constexpr size_t kRBytes = 32;
constexpr size_t kRhoBytes = 32;
constexpr size_t kVecBytes = kK * kPolyN * sizeof(int32_t);
constexpr size_t kAHatBytes = kK * kK * kPolyN * sizeof(int32_t);
constexpr size_t kPolyBytes = kPolyN * sizeof(int32_t);
constexpr size_t kGammaBytes = (kPolyN / 2) * sizeof(int32_t);
constexpr size_t kScratchBytes = 4 * kVecBytes + 2 * kPolyBytes;
constexpr size_t kDecWsBytes = d09::wssize;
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

/** 装填 Decrypt d09 workspace：ζ/γ/mat；清零业务区（每实例一份）。 */
static bool LoadDecWorkspaceOne(uint8_t *ws)
{
    using namespace d09;
    size_t got = 0;
    if (!ReadFile("./input/dec_zetas.bin", got, ws + OFF_ZETAS, kZetasBytes) ||
        got != kZetasBytes) {
        return false;
    }
    if (!ReadFile("./input/dec_gammas.bin", got, ws + OFF_GAMMAS, kGammasBytes) ||
        got != kGammasBytes) {
        return false;
    }
    if (!ReadFile("./input/dec_mat_a.bin", got, ws + OFF_MAT_A, kMatABytes)) {
        return false;
    }
    if (!ReadFile("./input/dec_mat_b.bin", got, ws + OFF_MAT_B, kMatBBytes)) {
        return false;
    }
    std::memset(ws + OFF_S_HAT, 0, kSHatBytes);
    std::memset(ws + OFF_U, 0, kUBytes);
    std::memset(ws + OFF_V, 0, kVBytes);
    std::memset(ws + OFF_U_HAT, 0, kUHatBytes);
    std::memset(ws + OFF_W_HAT, 0, kWHatBytes);
    std::memset(ws + OFF_W, 0, kWBytes);
    std::memset(ws + OFF_M, 0, kMBytes);
    std::memset(ws + OFF_MAT_C_NTT, 0, kMatCBytes);
    std::memset(ws + OFF_MAT_C_INTT, 0, kMatCBytes);
    auto *tr = reinterpret_cast<uint32_t *>(ws + OFF_TRACE);
    std::memset(tr, 0, kTraceBytes);
    tr[SLOT_HOST_PRE] = MAGIC_HOST_PRE;
    return true;
}

static bool HostLoadPacked(uint8_t *dk, uint8_t *c, uint8_t *wsNtt, uint8_t *wsIntt,
                           uint8_t *gammas, uint8_t *decWs, size_t matMFileSize, size_t gammaBytes,
                           size_t wsFileSize, uint32_t nInst)
{
    size_t dkNeed = kDkKemBytes * nInst;
    size_t cNeed = kCipherBytes * nInst;
    size_t dkR = dkNeed, cR = cNeed, gR = gammaBytes;
    if (!ReadFile("./input/dk_kem.bin", dkR, dk, dkNeed) || dkR != dkNeed) {
        std::printf("[cube-mi-dec] need input/dk_kem.bin (%zu B packed)\n", dkNeed);
        return false;
    }
    if (!ReadFile("./input/c.bin", cR, c, cNeed) || cR != cNeed) {
        std::printf("[cube-mi-dec] need input/c.bin (%zu B packed)\n", cNeed);
        return false;
    }
    if (!ReadFile("./input/gammas.bin", gR, gammas, gammaBytes) || gR != gammaBytes) {
        std::printf("[cube-mi-dec] need input/gammas.bin\n");
        return false;
    }
    // 一份 M4 复制到每个实例的 NTT/INTT ws 槽
    uint8_t *m4 = (uint8_t *)std::malloc(matMFileSize);
    if (m4 == nullptr) {
        return false;
    }
    size_t nttR = matMFileSize, inttR = matMFileSize;
    if (!ReadFile("./input/M4_ntt.bin", nttR, m4, matMFileSize) || nttR != matMFileSize) {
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
    if (!ReadFile("./input/M4_intt.bin", inttR, m4, matMFileSize) || inttR != matMFileSize) {
        std::free(m4);
        return false;
    }
    for (uint32_t i = 0; i < nInst; ++i) {
        std::memcpy(wsIntt + static_cast<size_t>(i) * wsFileSize, m4, matMFileSize);
        if (wsFileSize > matMFileSize) {
            std::memset(wsIntt + static_cast<size_t>(i) * wsFileSize + matMFileSize, 0,
                        wsFileSize - matMFileSize);
        }
    }
    std::free(m4);
    for (uint32_t i = 0; i < nInst; ++i) {
        if (!LoadDecWorkspaceOne(decWs + static_cast<size_t>(i) * kDecWsBytes)) {
            std::printf("[cube-mi-dec] LoadDecWorkspace failed i=%u\n", i);
            return false;
        }
    }
    return true;
}

int32_t main(int32_t argc, char *argv[])
{
    (void)argc;
    (void)argv;
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 Decaps per AIC; cube-ntt)\n", nInst, blockDim);

    size_t tilingSize = 64;
    static_assert(sizeof(TilingData) <= 64, "");
    size_t matMFileSize = tiling_one::n * tiling_one::n * 4;

    constexpr int32_t kMatvecK = 4;
    constexpr int32_t kMatvecN = 256;
    constexpr int32_t kMatvecQ = 3329;
    constexpr int32_t kPrepNonce0 = 0;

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
        std::printf("[cube-mi-dec] FATAL size mismatch src=%zu want=%zu\n", srcFileSize, kVecBytes);
        return 7;
    }
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    auto allocN = [](size_t per, uint32_t n) -> uint8_t * {
        return (uint8_t *)AscendC::GmAlloc(MaxAlloc(per * n));
    };
    uint8_t *K = allocN(kSharedBytes, nInst);
    uint8_t *cPrime = allocN(kCipherBytes, nInst);
    uint8_t *dk = allocN(kDkKemBytes, nInst);
    uint8_t *cIn = allocN(kCipherBytes, nInst);
    uint8_t *mPrime = allocN(kMsgBytes, nInst);
    uint8_t *kPrime = allocN(kSharedBytes, nInst);
    uint8_t *decWs = allocN(kDecWsBytes, nInst);
    uint8_t *aHat = allocN(kAHatBytes, nInst);
    uint8_t *y = allocN(kVecBytes, nInst);
    uint8_t *e1 = allocN(kVecBytes, nInst);
    uint8_t *e2 = allocN(kPolyBytes, nInst);
    uint8_t *rho = allocN(kRhoBytes, nInst);
    uint8_t *r = allocN(kRBytes, nInst);
    uint8_t *tPub = allocN(kVecBytes, nInst);
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(MaxAlloc(kGammaBytes));
    uint8_t *wsNtt = allocN(wsFileSize, nInst);
    uint8_t *wsIntt = allocN(wsFileSize, nInst);
    uint8_t *scratch = allocN(kScratchBytes, nInst);

    std::memset(K, 0, kSharedBytes * nInst);
    std::memset(cPrime, 0, kCipherBytes * nInst);
    std::memset(mPrime, 0, kMsgBytes * nInst);
    std::memset(kPrime, 0, kSharedBytes * nInst);
    std::memset(aHat, 0, kAHatBytes * nInst);
    std::memset(y, 0, kVecBytes * nInst);
    std::memset(e1, 0, kVecBytes * nInst);
    std::memset(e2, 0, kPolyBytes * nInst);
    std::memset(rho, 0, kRhoBytes * nInst);
    std::memset(r, 0, kRBytes * nInst);
    std::memset(tPub, 0, kVecBytes * nInst);
    std::memset(scratch, 0, kScratchBytes * nInst);

    if (!HostLoadPacked(dk, cIn, wsNtt, wsIntt, gammas, decWs, matMFileSize, kGammaBytes, wsFileSize,
                        nInst)) {
        return 11;
    }

    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(dp07_decaps_fused_1, blockDim, K, cPrime, dk, cIn, mPrime, kPrime, decWs, aHat, y,
                e1, e2, rho, r, tPub, gammas, wsNtt, wsIntt, scratch, kMatvecK, kMatvecN, kMatvecQ,
                kPrepNonce0, *tiling, nInst, wsNttBytes);
    ++g_hostLaunchCount;

    if (!WriteFile("./output/K.bin", K, kSharedBytes * nInst)) {
        return 54;
    }
    (void)WriteFile("./output/c_prime.bin", cPrime, kCipherBytes * nInst);

    AscendC::GmFree((void *)K);
    AscendC::GmFree((void *)cPrime);
    AscendC::GmFree((void *)dk);
    AscendC::GmFree((void *)cIn);
    AscendC::GmFree((void *)mPrime);
    AscendC::GmFree((void *)kPrime);
    AscendC::GmFree((void *)decWs);
    AscendC::GmFree((void *)aHat);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)rho);
    AscendC::GmFree((void *)r);
    AscendC::GmFree((void *)tPub);
    AscendC::GmFree((void *)gammas);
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
    if (srcFileSize != kVecBytes) {
        return 7;
    }
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    uint8_t *kHost = nullptr, *cPrimeHost = nullptr, *dkHost = nullptr, *cHost = nullptr;
    uint8_t *wsNttHost = nullptr, *wsInttHost = nullptr, *gammaHost = nullptr, *decWsHost = nullptr;
    uint8_t *kDev = nullptr, *cPrimeDev = nullptr, *dkDev = nullptr, *cDev = nullptr;
    uint8_t *mPrimeDev = nullptr, *kPrimeDev = nullptr, *decWsDev = nullptr;
    uint8_t *aHatDev = nullptr, *yDev = nullptr, *e1Dev = nullptr, *e2Dev = nullptr;
    uint8_t *wsNttDev = nullptr, *wsInttDev = nullptr, *scratchDev = nullptr;
    uint8_t *tPubDev = nullptr, *gammaDev = nullptr, *rDev = nullptr, *rhoDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&kHost), kSharedBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&cPrimeHost), kCipherBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&dkHost), kDkKemBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&cHost), kCipherBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsInttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), kGammaBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&decWsHost), kDecWsBytes * nInst));

    CHECK_ACL(aclrtMalloc((void **)&kDev, kSharedBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cPrimeDev, kCipherBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dkDev, kDkKemBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cDev, kCipherBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mPrimeDev, kMsgBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&kPrimeDev, kSharedBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&decWsDev, kDecWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsNttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsInttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&gammaDev, kGammaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tPubDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rDev, kRBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rhoDev, kRhoBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&aHatDev, kAHatBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&yDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e1Dev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e2Dev, kPolyBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&scratchDev, kScratchBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));

    if (!HostLoadPacked(dkHost, cHost, wsNttHost, wsInttHost, gammaHost, decWsHost, matMFileSize,
                        kGammaBytes, wsFileSize, nInst)) {
        return 11;
    }

    CHECK_ACL(aclrtMemcpy(dkDev, kDkKemBytes * nInst, dkHost, kDkKemBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(cDev, kCipherBytes * nInst, cHost, kCipherBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, kGammaBytes, gammaHost, kGammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize * nInst, wsNttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsInttDev, wsFileSize * nInst, wsInttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(decWsDev, kDecWsBytes * nInst, decWsHost, kDecWsBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes * nInst, 0, kRhoBytes * nInst));
    CHECK_ACL(aclrtMemset(rDev, kRBytes * nInst, 0, kRBytes * nInst));
    CHECK_ACL(aclrtMemset(tPubDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(kDev, kSharedBytes * nInst, 0, kSharedBytes * nInst));
    CHECK_ACL(aclrtMemset(mPrimeDev, kMsgBytes * nInst, 0, kMsgBytes * nInst));
    CHECK_ACL(aclrtMemset(kPrimeDev, kSharedBytes * nInst, 0, kSharedBytes * nInst));
    CHECK_ACL(aclrtMemset(cPrimeDev, kCipherBytes * nInst, 0, kCipherBytes * nInst));
    CHECK_ACL(aclrtMemset(e1Dev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(e2Dev, kPolyBytes * nInst, 0, kPolyBytes * nInst));
    CHECK_ACL(aclrtMemset(aHatDev, kAHatBytes * nInst, 0, kAHatBytes * nInst));
    CHECK_ACL(aclrtMemset(yDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(scratchDev, kScratchBytes * nInst, 0, kScratchBytes * nInst));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(dp07_decaps_fused_1)
    (blockDim, stream, kDev, cPrimeDev, dkDev, cDev, mPrimeDev, kPrimeDev, decWsDev, aHatDev, yDev,
     e1Dev, e2Dev, rhoDev, rDev, tPubDev, gammaDev, wsNttDev, wsInttDev, scratchDev, kMatvecK,
     kMatvecN, kMatvecQ, kPrepNonce0, tiling, nInst, wsNttBytes);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(kHost, kSharedBytes * nInst, kDev, kSharedBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(cPrimeHost, kCipherBytes * nInst, cPrimeDev, kCipherBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    if (!WriteFile("./output/K.bin", kHost, kSharedBytes * nInst)) {
        return 54;
    }
    (void)WriteFile("./output/c_prime.bin", cPrimeHost, kCipherBytes * nInst);

    CHECK_ACL(aclrtFree(aHatDev));
    CHECK_ACL(aclrtFree(yDev));
    CHECK_ACL(aclrtFree(e1Dev));
    CHECK_ACL(aclrtFree(e2Dev));
    CHECK_ACL(aclrtFree(cPrimeDev));
    CHECK_ACL(aclrtFree(kDev));
    CHECK_ACL(aclrtFree(dkDev));
    CHECK_ACL(aclrtFree(cDev));
    CHECK_ACL(aclrtFree(mPrimeDev));
    CHECK_ACL(aclrtFree(kPrimeDev));
    CHECK_ACL(aclrtFree(decWsDev));
    CHECK_ACL(aclrtFree(wsNttDev));
    CHECK_ACL(aclrtFree(wsInttDev));
    CHECK_ACL(aclrtFree(scratchDev));
    CHECK_ACL(aclrtFree(tPubDev));
    CHECK_ACL(aclrtFree(gammaDev));
    CHECK_ACL(aclrtFree(rDev));
    CHECK_ACL(aclrtFree(rhoDev));
    CHECK_ACL(aclrtFreeHost(kHost));
    CHECK_ACL(aclrtFreeHost(cPrimeHost));
    CHECK_ACL(aclrtFreeHost(dkHost));
    CHECK_ACL(aclrtFreeHost(cHost));
    CHECK_ACL(aclrtFreeHost(wsNttHost));
    CHECK_ACL(aclrtFreeHost(wsInttHost));
    CHECK_ACL(aclrtFreeHost(gammaHost));
    CHECK_ACL(aclrtFreeHost(decWsHost));
    CHECK_ACL(aclrtFreeHost(tiling));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    if (g_hostLaunchCount != 1) {
        std::printf("[cube-mi-dec] FATAL launch_count=%d\n", g_hostLaunchCount);
        return 99;
    }
    std::printf("[cube-mi-dec] OK launch=1 MULTI_INST=%u\n", nInst);
    return 0;
}
