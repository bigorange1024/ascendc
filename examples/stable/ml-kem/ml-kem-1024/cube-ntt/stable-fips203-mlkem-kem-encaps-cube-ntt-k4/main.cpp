/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/main.cpp
 * 角色：ML-KEM-1024 kem-encaps · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * EP07-encaps-1launch · Alg.16/20 Encaps × liboqs · Host launch = 1
 *
 * 允许读入：ek_kem、m + LUT（仅 Host I/O）
 * 禁止读入：ρ / t̂ / e1 / e2 / μ / r 等中间 .bin（r 由设备 FO 派生）
 * 设备 1× enc_fused_1：AscendC 完成 FO(H/G)+DecodeEk+Encrypt；仅 c/K 出
 *
 * 背景：曾误将 FO 放 Host；本刀纠正为全算法设备侧。
 * 结论：host_launch_count = 1；Host 不做 H/G/Decode。
 */

/**
 * 【注释补强 · 2026-09-17 · Host 分段】
 * 算子：KEM Encaps（FIPS 203 Alg.17） · cube-ntt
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
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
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
                            int32_t n, int32_t q, int32_t nonce0, TilingData tiling);
#endif

/** Host launch 审计：计设备融合核（ICPU_RUN_KF / ACLRT_LAUNCH_KERNEL）；FO 已在核内。 */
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

/** Host 仅 I/O：读 ek_kem|m|LUT。禁止 H/G/Decode（必须在 AscendC）。 */
static constexpr size_t kEkKemBytes = 1568;
static constexpr size_t kSharedBytes = 32;

static bool HostLoadIoOnly(uint8_t *ek, uint8_t *m, uint8_t *wsNtt, uint8_t *wsIntt,
                           uint8_t *gammas, size_t matMFileSize, size_t gammaBytes)
{
    size_t ekR = kEkKemBytes;
    size_t mR = 32, gR = gammaBytes, nttR = matMFileSize, inttR = matMFileSize;
    // —— Host 读入：生产输入 + 静态 LUT ——
    if (!ReadFile("./input/ek_kem.bin", ekR, ek, kEkKemBytes) || ekR != kEkKemBytes) {
        std::printf("[EP07] need input/ek_kem.bin\n");
        return false;
    }
    if (!ReadFile("./input/m.bin", mR, m, 32) || mR != 32) {
        std::printf("[EP07] need input/m.bin\n");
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
    constexpr size_t kMsgBytes = 32;
    constexpr size_t kC1PolyBytes = 352;
    constexpr size_t kC2Bytes = 160;
    constexpr size_t kCipherBytes = kMatvecK * kC1PolyBytes + kC2Bytes;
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
    bool ok;

#ifdef ASCENDC_CPU_DEBUG
    uint8_t *tiling_data = (uint8_t *)AscendC::GmAlloc(tilingSize);
    ReadFile("./input/tiling.bin", tilingSize, tiling_data, tilingSize);
    if (tilingSize != sizeof(TilingData)) {
        return 8;
    }
    TilingData *tiling = (TilingData *)tiling_data;

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != prepOutBytes) {
        std::printf("[EP07] FATAL size mismatch src=%zu prep=%zu\n", srcFileSize, prepOutBytes);
        return 7;
    }

    uint8_t *aHat = (uint8_t *)AscendC::GmAlloc(aHatBytes);
    uint8_t *y = (uint8_t *)AscendC::GmAlloc(prepOutBytes);
    uint8_t *e1 = (uint8_t *)AscendC::GmAlloc(packUBytes);
    uint8_t *e2 = (uint8_t *)AscendC::GmAlloc(packVBytes);
    uint8_t *cOut = (uint8_t *)AscendC::GmAlloc(kCipherBytes);
    uint8_t *wsNtt = (uint8_t *)AscendC::GmAlloc(wsFileSize);
    uint8_t *wsIntt = (uint8_t *)AscendC::GmAlloc(wsFileSize);
    uint8_t *scratch = (uint8_t *)AscendC::GmAlloc(scratchBytes);
    uint8_t *tPub = (uint8_t *)AscendC::GmAlloc(tHatBytes);
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(gammaBytes);
    uint8_t *r = (uint8_t *)AscendC::GmAlloc(kRBytes);
    uint8_t *rho = (uint8_t *)AscendC::GmAlloc(kRhoBytes);
    uint8_t *m = (uint8_t *)AscendC::GmAlloc(kMsgBytes);
    uint8_t *ek = (uint8_t *)AscendC::GmAlloc(kEkKemBytes);
    uint8_t *K = (uint8_t *)AscendC::GmAlloc(kSharedBytes);

    if (!HostLoadIoOnly(ek, m, wsNtt, wsIntt, gammas, matMFileSize, gammaBytes)) {
        return 11;
    }
    std::memset(rho, 0, kRhoBytes);
    std::memset(r, 0, kRBytes);
    std::memset(tPub, 0, tHatBytes);
    std::memset(K, 0, kSharedBytes);

    std::printf("[EP07] CPU fused enc_fused_1 begin (expect 1 launch; FO on device AscendC)\n");
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(enc_fused_1, mixBlockDim, cOut, aHat, y, e1, e2, ek, K, rho, r, tPub, gammas, m,
                wsNtt, wsIntt, scratch, kMatvecK, kMatvecN, kMatvecQ, kPrepNonce0, *tiling);
    ++g_hostLaunchCount;
    // —— 落盘生产输出，供 verify_result.py ——
    ok = WriteFile("./output/c.bin", cOut, kCipherBytes);
    if (!ok) {
        return 53;
    }
    ok = WriteFile("./output/K.bin", K, kSharedBytes);
    if (!ok) {
        return 54;
    }
    std::printf("[EP07] CPU fused done (device FO+Encrypt)\n");

    AscendC::GmFree((void *)aHat);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)cOut);
    AscendC::GmFree((void *)wsNtt);
    AscendC::GmFree((void *)wsIntt);
    AscendC::GmFree((void *)scratch);
    AscendC::GmFree((void *)tPub);
    AscendC::GmFree((void *)gammas);
    AscendC::GmFree((void *)r);
    AscendC::GmFree((void *)rho);
    AscendC::GmFree((void *)m);
    AscendC::GmFree((void *)ek);
    AscendC::GmFree((void *)K);
    AscendC::GmFree((void *)tiling_data);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    TilingData *tiling;
    CHECK_ACL(aclrtMallocHost((void **)(&tiling), tilingSize));
    ReadFile("./input/tiling.bin", tilingSize, tiling, tilingSize);

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != prepOutBytes) {
        std::printf("[EP07] FATAL size mismatch\n");
        return 7;
    }

    uint8_t *cHost, *kHost, *wsNttHost, *wsInttHost, *gammaHost, *mHost, *ekHost;
    uint8_t *aHatDev, *yDev, *e1Dev, *e2Dev, *cDev, *kDev, *wsNttDev, *wsInttDev, *scratchDev;
    uint8_t *tPubDev, *gammaDev, *rDev, *rhoDev, *mDev, *ekDev;

    CHECK_ACL(aclrtMallocHost((void **)(&cHost), kCipherBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&kHost), kSharedBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&ekHost), kEkKemBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&mHost), kMsgBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize));
    CHECK_ACL(aclrtMallocHost((void **)(&wsInttHost), wsFileSize));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), gammaBytes));

    CHECK_ACL(aclrtMalloc((void **)&cDev, kCipherBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&kDev, kSharedBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&ekDev, kEkKemBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mDev, kMsgBytes, ACL_MEM_MALLOC_HUGE_FIRST));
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

    if (!HostLoadIoOnly(ekHost, mHost, wsNttHost, wsInttHost, gammaHost, matMFileSize, gammaBytes)) {
        return 11;
    }

    // 开场一次 H2D：仅 ek|m|LUT；ρ/r/t̂/K 为设备 workspace（AscendC FO 写入）
    CHECK_ACL(aclrtMemcpy(ekDev, kEkKemBytes, ekHost, kEkKemBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mDev, kMsgBytes, mHost, kMsgBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, gammaBytes, gammaHost, gammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize, wsNttHost, wsFileSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsInttDev, wsFileSize, wsInttHost, wsFileSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes, 0, kRhoBytes));
    CHECK_ACL(aclrtMemset(rDev, kRBytes, 0, kRBytes));
    CHECK_ACL(aclrtMemset(tPubDev, tHatBytes, 0, tHatBytes));
    CHECK_ACL(aclrtMemset(kDev, kSharedBytes, 0, kSharedBytes));
    CHECK_ACL(aclrtMemset(e1Dev, packUBytes, 0, packUBytes));
    CHECK_ACL(aclrtMemset(e2Dev, packVBytes, 0, packVBytes));

    std::printf("[EP07] SIM fused enc_fused_1 begin (expect 1 launch; FO on device AscendC)\n");
    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(enc_fused_1)
    (mixBlockDim, stream, cDev, aHatDev, yDev, e1Dev, e2Dev, ekDev, kDev, rhoDev, rDev, tPubDev,
     gammaDev, mDev, wsNttDev, wsInttDev, scratchDev, kMatvecK, kMatvecN, kMatvecQ, kPrepNonce0,
     tiling);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(cHost, kCipherBytes, cDev, kCipherBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(kHost, kSharedBytes, kDev, kSharedBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */
",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, 1u);
    ok = WriteFile("./output/c.bin", cHost, kCipherBytes);
    if (!ok) {
        return 53;
    }
    ok = WriteFile("./output/K.bin", kHost, kSharedBytes);
    if (!ok) {
        return 54;
    }
    std::printf("[EP07] SIM fused done (device FO+Encrypt; no Host algo)\n");

    CHECK_ACL(aclrtFree(aHatDev));
    CHECK_ACL(aclrtFree(yDev));
    CHECK_ACL(aclrtFree(e1Dev));
    CHECK_ACL(aclrtFree(e2Dev));
    CHECK_ACL(aclrtFree(cDev));
    CHECK_ACL(aclrtFree(kDev));
    CHECK_ACL(aclrtFree(ekDev));
    CHECK_ACL(aclrtFree(mDev));
    CHECK_ACL(aclrtFree(wsNttDev));
    CHECK_ACL(aclrtFree(wsInttDev));
    CHECK_ACL(aclrtFree(scratchDev));
    CHECK_ACL(aclrtFree(tPubDev));
    CHECK_ACL(aclrtFree(gammaDev));
    CHECK_ACL(aclrtFree(rDev));
    CHECK_ACL(aclrtFree(rhoDev));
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
    std::printf("[EP07] host_launch_count=%d (expect 1)\n", g_hostLaunchCount);
    if (g_hostLaunchCount != 1) {
        std::printf("[EP07] FATAL launch audit failed\n");
        return 99;
    }
    std::printf("[EP07] segments finished OK (Encaps 1-launch full-device AscendC FO+Encrypt)\n");
    return 0;
}
