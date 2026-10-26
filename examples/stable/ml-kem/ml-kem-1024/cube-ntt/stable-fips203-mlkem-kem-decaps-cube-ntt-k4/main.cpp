/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/main.cpp
 * 角色：ML-KEM-1024 kem-decaps · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * @file main.cpp
 * @brief DP07 Host：Alg.18 Decaps 单 launch（Decrypt+G+ReEnc+FO 全设备）。
 *
 * 允许读入：dk_kem、c + LUT（Decrypt ζ/γ/mat + Encrypt M4/gammas/tiling）
 * 禁止读入：m'/K'/r'/c'/ρ/t̂ 等中间 .bin；禁 Host H/G/FO 中途同步。
 * 设备 1× dp07_decaps_fused_1；仅 K 出（可选 dump c'）。
 */

/**
 * 【注释补强 · 2026-09-17 · Host 分段】
 * 算子：KEM Decaps（FIPS 203 Alg.18） · cube-ntt
 * Host 只做：读生产输入+静态 LUT → H2D → launch×1 → D2H 生产输出 → 落盘。
 * 禁止：Host 代算密码学写回 output/；中间态 bin 不作交付契约。
 * 对拍：run.sh → scripts/verify_result.py（vs liboqs）。
 *
 * 体内关键节点（请在阅读时对照）：
 *   1) ReadFile(input/…) 仅生产输入/LUT
 *   2) H2D / GmAlloc workspace（中间态由设备写）
 *   3) 单次内核 launch（CPU: ICPU_RUN_KF；SIM: aclrtlaunch_*）
 *   4) D2H + WriteFile(output/…) 仅生产输出
 */
#include "data_utils.h"
#include "tiling.h"
#include "dec_inc/dec_tiling.h"

#include <cstdio>
#include <cstdint>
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
                                    int32_t q, int32_t nonce0, TilingData tiling);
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

static constexpr size_t kDkKemBytes = 3168;
static constexpr size_t kCipherBytes = 1568;
static constexpr size_t kSharedBytes = 32;
static constexpr size_t kMsgBytes = 32;

/** 装填 Decrypt d09 workspace：ζ/γ/mat；清零业务区。 */
static bool LoadDecWorkspace(uint8_t *ws)
{
    using namespace d09;
    size_t got = 0;
    // —— Host 读入：生产输入 + 静态 LUT ——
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

static bool HostLoadIo(uint8_t *dk, uint8_t *c, uint8_t *wsNtt, uint8_t *wsIntt, uint8_t *gammas,
                       uint8_t *decWs, size_t matMFileSize, size_t gammaBytes)
{
    size_t dkR = kDkKemBytes, cR = kCipherBytes, gR = gammaBytes, nttR = matMFileSize,
           inttR = matMFileSize;
    if (!ReadFile("./input/dk_kem.bin", dkR, dk, kDkKemBytes) || dkR != kDkKemBytes) {
        std::printf("[DP07] need input/dk_kem.bin\n");
        return false;
    }
    if (!ReadFile("./input/c.bin", cR, c, kCipherBytes) || cR != kCipherBytes) {
        std::printf("[DP07] need input/c.bin\n");
        return false;
    }
    if (!ReadFile("./input/M4_ntt.bin", nttR, wsNtt, matMFileSize)) {
        return false;
    }
    if (!ReadFile("./input/M4_intt.bin", inttR, wsIntt, matMFileSize)) {
        return false;
    }
    if (!ReadFile("./input/gammas.bin", gR, gammas, gammaBytes)) {
        return false;
    }
    if (!LoadDecWorkspace(decWs)) {
        std::printf("[DP07] LoadDecWorkspace failed\n");
        return false;
    }
    return true;
}

int32_t main(int32_t argc, char *argv[])
{
    (void)argc;
    (void)argv;
    size_t tilingSize = 64;
    static_assert(sizeof(TilingData) <= 64, "");
    size_t matMFileSize = tiling_one::n * tiling_one::n * 4;
    uint32_t mixBlockDim = 1;

    constexpr int32_t kMatvecK = 4;
    constexpr int32_t kMatvecN = 256;
    constexpr int32_t kMatvecQ = 3329;
    constexpr int32_t kPrepNonce0 = 0;
    constexpr size_t kRBytes = 32;
    constexpr size_t kRhoBytes = 32;
    const size_t prepOutBytes =
        static_cast<size_t>(kMatvecK) * static_cast<size_t>(kMatvecN) * sizeof(int32_t);
    const size_t aHatBytes = static_cast<size_t>(kMatvecK) * static_cast<size_t>(kMatvecK) *
                             static_cast<size_t>(kMatvecN) * sizeof(int32_t);
    const size_t sHatBytes =
        static_cast<size_t>(kMatvecK) * static_cast<size_t>(kMatvecN) * sizeof(int32_t);
    const size_t tHatBytes = sHatBytes;
    const size_t vHatBytes = static_cast<size_t>(kMatvecN) * sizeof(int32_t);
    const size_t gammaBytes = (static_cast<size_t>(kMatvecN) / 2U) * sizeof(int32_t);
    const size_t packUBytes = sHatBytes;
    const size_t packVBytes = vHatBytes;
    const size_t scratchBytes = 4 * sHatBytes + 2 * vHatBytes;
    const size_t decWsBytes = d09::wssize;
    bool ok;

#ifdef ASCENDC_CPU_DEBUG
    constexpr size_t kMinAlloc = 1024;
    auto AllocSz = [](size_t n) -> size_t { return n > kMinAlloc ? n : kMinAlloc; };

    uint8_t *tiling_data = (uint8_t *)AscendC::GmAlloc(tilingSize);
    ReadFile("./input/tiling.bin", tilingSize, tiling_data, tilingSize);
    if (tilingSize != sizeof(TilingData)) {
        return 8;
    }
    TilingData *tiling = (TilingData *)tiling_data;

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != prepOutBytes) {
        std::printf("[DP07] FATAL size mismatch src=%zu prep=%zu\n", srcFileSize, prepOutBytes);
        return 7;
    }

    uint8_t *aHat = (uint8_t *)AscendC::GmAlloc(AllocSz(aHatBytes));
    uint8_t *y = (uint8_t *)AscendC::GmAlloc(AllocSz(prepOutBytes));
    uint8_t *e1 = (uint8_t *)AscendC::GmAlloc(AllocSz(packUBytes));
    uint8_t *e2 = (uint8_t *)AscendC::GmAlloc(AllocSz(packVBytes));
    uint8_t *cPrime = (uint8_t *)AscendC::GmAlloc(AllocSz(kCipherBytes));
    uint8_t *wsNtt = (uint8_t *)AscendC::GmAlloc(AllocSz(wsFileSize));
    uint8_t *wsIntt = (uint8_t *)AscendC::GmAlloc(AllocSz(wsFileSize));
    uint8_t *scratch = (uint8_t *)AscendC::GmAlloc(AllocSz(scratchBytes));
    uint8_t *tPub = (uint8_t *)AscendC::GmAlloc(AllocSz(tHatBytes));
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(AllocSz(gammaBytes));
    uint8_t *r = (uint8_t *)AscendC::GmAlloc(AllocSz(kRBytes));
    uint8_t *rho = (uint8_t *)AscendC::GmAlloc(AllocSz(kRhoBytes));
    uint8_t *mPrime = (uint8_t *)AscendC::GmAlloc(AllocSz(kMsgBytes));
    uint8_t *kPrime = (uint8_t *)AscendC::GmAlloc(AllocSz(kSharedBytes));
    uint8_t *dk = (uint8_t *)AscendC::GmAlloc(AllocSz(kDkKemBytes));
    uint8_t *cIn = (uint8_t *)AscendC::GmAlloc(AllocSz(kCipherBytes));
    uint8_t *K = (uint8_t *)AscendC::GmAlloc(AllocSz(kSharedBytes));
    uint8_t *decWs = (uint8_t *)AscendC::GmAlloc(AllocSz(decWsBytes));

    if (!HostLoadIo(dk, cIn, wsNtt, wsIntt, gammas, decWs, matMFileSize, gammaBytes)) {
        return 11;
    }
    std::memset(rho, 0, kRhoBytes);
    std::memset(r, 0, kRBytes);
    std::memset(tPub, 0, tHatBytes);
    std::memset(K, 0, kSharedBytes);
    std::memset(mPrime, 0, kMsgBytes);
    std::memset(kPrime, 0, kSharedBytes);
    std::memset(cPrime, 0, kCipherBytes);

    std::printf("[DP07] CPU fused dp07_decaps_fused_1 begin (expect 1 launch; device FO)\n");
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(dp07_decaps_fused_1, mixBlockDim, K, cPrime, dk, cIn, mPrime, kPrime, decWs, aHat,
                y, e1, e2, rho, r, tPub, gammas, wsNtt, wsIntt, scratch, kMatvecK, kMatvecN,
                kMatvecQ, kPrepNonce0, *tiling);
    ++g_hostLaunchCount;

    // —— 落盘生产输出，供 verify_result.py ——
    ok = WriteFile("./output/K.bin", K, kSharedBytes);
    if (!ok) {
        return 54;
    }
    (void)WriteFile("./output/c_prime.bin", cPrime, kCipherBytes);
    std::printf("[DP07] CPU fused done (device Decrypt+G+ReEnc+FO)\n");

    AscendC::GmFree((void *)aHat);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)cPrime);
    AscendC::GmFree((void *)wsNtt);
    AscendC::GmFree((void *)wsIntt);
    AscendC::GmFree((void *)scratch);
    AscendC::GmFree((void *)tPub);
    AscendC::GmFree((void *)gammas);
    AscendC::GmFree((void *)r);
    AscendC::GmFree((void *)rho);
    AscendC::GmFree((void *)mPrime);
    AscendC::GmFree((void *)kPrime);
    AscendC::GmFree((void *)dk);
    AscendC::GmFree((void *)cIn);
    AscendC::GmFree((void *)K);
    AscendC::GmFree((void *)decWs);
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
    if (srcFileSize != prepOutBytes) {
        std::printf("[DP07] FATAL size mismatch\n");
        return 7;
    }

    uint8_t *kHost = nullptr, *cPrimeHost = nullptr, *dkHost = nullptr, *cHost = nullptr;
    uint8_t *wsNttHost = nullptr, *wsInttHost = nullptr, *gammaHost = nullptr, *decWsHost = nullptr;
    uint8_t *kDev = nullptr, *cPrimeDev = nullptr, *dkDev = nullptr, *cDev = nullptr;
    uint8_t *mPrimeDev = nullptr, *kPrimeDev = nullptr, *decWsDev = nullptr;
    uint8_t *aHatDev = nullptr, *yDev = nullptr, *e1Dev = nullptr, *e2Dev = nullptr;
    uint8_t *wsNttDev = nullptr, *wsInttDev = nullptr, *scratchDev = nullptr;
    uint8_t *tPubDev = nullptr, *gammaDev = nullptr, *rDev = nullptr, *rhoDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&kHost), kSharedBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&cPrimeHost), kCipherBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&dkHost), kDkKemBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&cHost), kCipherBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize));
    CHECK_ACL(aclrtMallocHost((void **)(&wsInttHost), wsFileSize));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), gammaBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&decWsHost), decWsBytes));

    CHECK_ACL(aclrtMalloc((void **)&kDev, kSharedBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cPrimeDev, kCipherBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dkDev, kDkKemBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cDev, kCipherBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mPrimeDev, kMsgBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&kPrimeDev, kSharedBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&decWsDev, decWsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsNttDev, wsFileSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsInttDev, wsFileSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&gammaDev, gammaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tPubDev, tHatBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rDev, kRBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rhoDev, kRhoBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&aHatDev, aHatBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&yDev, prepOutBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e1Dev, packUBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e2Dev, packVBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&scratchDev, scratchBytes, ACL_MEM_MALLOC_HUGE_FIRST));

    if (!HostLoadIo(dkHost, cHost, wsNttHost, wsInttHost, gammaHost, decWsHost, matMFileSize,
                    gammaBytes)) {
        return 11;
    }

    CHECK_ACL(aclrtMemcpy(dkDev, kDkKemBytes, dkHost, kDkKemBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(cDev, kCipherBytes, cHost, kCipherBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, gammaBytes, gammaHost, gammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize, wsNttHost, wsFileSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsInttDev, wsFileSize, wsInttHost, wsFileSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(decWsDev, decWsBytes, decWsHost, decWsBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes, 0, kRhoBytes));
    CHECK_ACL(aclrtMemset(rDev, kRBytes, 0, kRBytes));
    CHECK_ACL(aclrtMemset(tPubDev, tHatBytes, 0, tHatBytes));
    CHECK_ACL(aclrtMemset(kDev, kSharedBytes, 0, kSharedBytes));
    CHECK_ACL(aclrtMemset(mPrimeDev, kMsgBytes, 0, kMsgBytes));
    CHECK_ACL(aclrtMemset(kPrimeDev, kSharedBytes, 0, kSharedBytes));
    CHECK_ACL(aclrtMemset(cPrimeDev, kCipherBytes, 0, kCipherBytes));
    CHECK_ACL(aclrtMemset(e1Dev, packUBytes, 0, packUBytes));
    CHECK_ACL(aclrtMemset(e2Dev, packVBytes, 0, packVBytes));

    std::printf("[DP07] SIM fused dp07_decaps_fused_1 begin (expect 1 launch; device FO)\n");
    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(dp07_decaps_fused_1)
    (mixBlockDim, stream, kDev, cPrimeDev, dkDev, cDev, mPrimeDev, kPrimeDev, decWsDev, aHatDev,
     yDev, e1Dev, e2Dev, rhoDev, rDev, tPubDev, gammaDev, wsNttDev, wsInttDev, scratchDev,
     kMatvecK, kMatvecN, kMatvecQ, kPrepNonce0, tiling);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(kHost, kSharedBytes, kDev, kSharedBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, 1u);
    CHECK_ACL(aclrtMemcpy(cPrimeHost, kCipherBytes, cPrimeDev, kCipherBytes,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    ok = WriteFile("./output/K.bin", kHost, kSharedBytes);
    if (!ok) {
        return 54;
    }
    (void)WriteFile("./output/c_prime.bin", cPrimeHost, kCipherBytes);
    std::printf("[DP07] SIM fused done (device Decrypt+G+ReEnc+FO)\n");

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
    std::printf("[DP07] host_launch_count=%d (expect 1)\n", g_hostLaunchCount);
    if (g_hostLaunchCount != 1) {
        std::printf("[DP07] FATAL launch audit failed\n");
        return 99;
    }
    std::printf("[DP07] segments finished OK (Decaps 1-launch full-device AscendC)\n");
    return 0;
}
