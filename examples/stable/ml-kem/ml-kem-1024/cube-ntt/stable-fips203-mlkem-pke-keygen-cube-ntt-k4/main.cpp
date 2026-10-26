/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/main.cpp
 * 角色：ML-KEM-1024 pke-keygen · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * KG16-pke-keygen-1launch · Alg.13 K-PKE.KeyGen × liboqs · Host launch = 1
 *
 * 允许读入：d[32] + LUT（M4_ntt / gammas / shake tiling）
 * 禁止读入：ρ / Â / ŝ / ê / t̂ / SEED_D uint32；禁止 Host mid-sync 当设备屏障
 * 设备 1× kg_fused_1：G→SampleNTT/CBD + cube-ntt + DotEncode；仅 ek_pke|dk_pke 出
 * I/O 与 aiv AK-G 密码学面一致（LUT 可不同）：in d[32]+LUT → out ek_pke[1568]|dk_pke[1536]
 */

/**
 * 【注释补强 · 2026-09-17 · Host 分段】
 * 算子：PKE KeyGen（FIPS 203 Alg.13） · cube-ntt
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
#include "shake_general_tiling_data.h"
#include "tiling_host.hpp"
#include "tiling.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <chrono>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_kg_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void kg_fused_1(GM_ADDR ek_out, GM_ADDR dk_out, GM_ADDR a_hat, GM_ADDR s_in, GM_ADDR e_in,
                           GM_ADDR rho, GM_ADDR s_ntt, GM_ADDR e_ntt, GM_ADDR t_hat, GM_ADDR gammas,
                           GM_ADDR ws_ntt, GM_ADDR d, GM_ADDR prf_ws, GM_ADDR src_ws,
                           GM_ADDR x_ws, GM_ADDR len_ws, GM_ADDR shake_tiling, TilingData tiling);
#endif

/** Host launch 审计：仅计设备核。 */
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
/** FIPS 203 Alg.13 输入 d[32]（非 SEED_D uint32） */
constexpr size_t kDBytes = 32;
constexpr size_t kRhoBytes = 32;
constexpr size_t kEkBytes = 1568;
constexpr size_t kDkBytes = 1536;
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
constexpr uint32_t kMixBlockDim = 1U;
} // namespace

/** Host 仅 I/O：读 d[32]|M4_ntt|gammas。禁止预填 ρ/Â/ŝ/ê。 */
static bool HostLoadIoOnly(uint8_t *dBuf, uint8_t *wsNtt, uint8_t *gammas, size_t matMFileSize,
                           size_t gammaBytes)
{
    size_t dR = kDBytes, nttR = matMFileSize, gR = gammaBytes;
    // —— Host 读入：生产输入 + 静态 LUT ——
    if (!ReadFile("./input/d.bin", dR, dBuf, kDBytes) || dR != kDBytes) {
        std::printf("[KG16] need input/d.bin (32B Alg.13 d)\n");
        return false;
    }
    if (!ReadFile("./input/M4_ntt.bin", nttR, wsNtt, matMFileSize)) {
        std::printf("[KG16] need input/M4_ntt.bin\n");
        return false;
    }
    if (!ReadFile("./input/gammas.bin", gR, gammas, gammaBytes)) {
        std::printf("[KG16] need input/gammas.bin\n");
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
    bool ok;

    ShakeGeneralTilingData shakeTiling{};
    FillShakeTiling(&shakeTiling, kPrfBatch, kPrfMaxMsgLen, kPrfOutLen, SHAKE256_RATE_BYTES);
    shakeTiling.blockDim = kMixBlockDim;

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
        std::printf("[KG16] FATAL size mismatch src=%zu vec=%zu (expect NTT_BENCH=4)\n", srcFileSize,
                    kVecBytes);
        return 7;
    }

    constexpr size_t kMinAlloc = 1024;
    uint8_t *ek = (uint8_t *)AscendC::GmAlloc(kEkBytes > kMinAlloc ? kEkBytes : kMinAlloc);
    uint8_t *dk = (uint8_t *)AscendC::GmAlloc(kDkBytes > kMinAlloc ? kDkBytes : kMinAlloc);
    uint8_t *aHat = (uint8_t *)AscendC::GmAlloc(kAHatBytes);
    uint8_t *sIn = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *eIn = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *rho = (uint8_t *)AscendC::GmAlloc(kRhoBytes > kMinAlloc ? kRhoBytes : kMinAlloc);
    uint8_t *sNtt = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *eNtt = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *tHat = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(kGammaBytes);
    uint8_t *wsNtt = (uint8_t *)AscendC::GmAlloc(wsFileSize);
    uint8_t *dBuf = (uint8_t *)AscendC::GmAlloc(kDBytes > kMinAlloc ? kDBytes : kMinAlloc);
    uint8_t *prfWs = (uint8_t *)AscendC::GmAlloc(kPrfBytes);
    uint8_t *srcWs = (uint8_t *)AscendC::GmAlloc(kSrcBytes);
    uint8_t *xWs = (uint8_t *)AscendC::GmAlloc(kXBytes > kMinAlloc ? kXBytes : kMinAlloc);
    uint8_t *lenWs = (uint8_t *)AscendC::GmAlloc(kLenBytes > kMinAlloc ? kLenBytes : kMinAlloc);
    uint8_t *shakeTil =
        (uint8_t *)AscendC::GmAlloc(kShakeTilingBytes > kMinAlloc ? kShakeTilingBytes : kMinAlloc);

    if (!HostLoadIoOnly(dBuf, wsNtt, gammas, matMFileSize, kGammaBytes)) {
        return 11;
    }
    std::memset(ek, 0, kEkBytes);
    std::memset(dk, 0, kDkBytes);
    std::memset(aHat, 0, kAHatBytes);
    std::memset(sIn, 0, kVecBytes);
    std::memset(eIn, 0, kVecBytes);
    std::memset(rho, 0, kRhoBytes);
    std::memset(sNtt, 0, kVecBytes);
    std::memset(eNtt, 0, kVecBytes);
    std::memset(tHat, 0, kVecBytes);
    std::memcpy(shakeTil, &shakeTiling, kShakeTilingBytes);

    std::printf("[KG16] CPU fused kg_fused_1 begin (expect 1 launch; full-device KeyGen)\n");
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(kg_fused_1, kMixBlockDim, ek, dk, aHat, sIn, eIn, rho, sNtt, eNtt, tHat, gammas,
                wsNtt, dBuf, prfWs, srcWs, xWs, lenWs, shakeTil, *tiling);
    ++g_hostLaunchCount;

    // —— 落盘生产输出，供 verify_result.py ——
    ok = WriteFile("./output/ek_pke.bin", ek, kEkBytes);
    if (!ok) {
        return 53;
    }
    ok = WriteFile("./output/dk_pke.bin", dk, kDkBytes);
    if (!ok) {
        return 54;
    }
    std::printf("[KG16] CPU fused done (device Alg.13 KeyGen)\n");

    AscendC::GmFree((void *)ek);
    AscendC::GmFree((void *)dk);
    AscendC::GmFree((void *)aHat);
    AscendC::GmFree((void *)sIn);
    AscendC::GmFree((void *)eIn);
    AscendC::GmFree((void *)rho);
    AscendC::GmFree((void *)sNtt);
    AscendC::GmFree((void *)eNtt);
    AscendC::GmFree((void *)tHat);
    AscendC::GmFree((void *)gammas);
    AscendC::GmFree((void *)wsNtt);
    AscendC::GmFree((void *)dBuf);
    AscendC::GmFree((void *)prfWs);
    AscendC::GmFree((void *)srcWs);
    AscendC::GmFree((void *)xWs);
    AscendC::GmFree((void *)lenWs);
    AscendC::GmFree((void *)shakeTil);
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
    if (srcFileSize != kVecBytes) {
        std::printf("[KG16] FATAL size mismatch\n");
        return 7;
    }

    uint8_t *ekHost, *dkHost, *wsNttHost, *gammaHost, *dHost, *shakeHost;
    uint8_t *ekDev, *dkDev, *aHatDev, *sInDev, *eInDev, *rhoDev, *sNttDev, *eNttDev, *tHatDev;
    uint8_t *gammaDev, *wsNttDev, *dDev, *prfDev, *srcDev, *xDev, *lenDev, *shakeDev;

    CHECK_ACL(aclrtMallocHost((void **)(&ekHost), kEkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&dkHost), kDkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), kGammaBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&dHost), kDBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&shakeHost), kShakeTilingBytes));

    CHECK_ACL(aclrtMalloc((void **)&ekDev, kEkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dkDev, kDkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&aHatDev, kAHatBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sInDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&eInDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rhoDev, kRhoBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sNttDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&eNttDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tHatDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&gammaDev, kGammaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsNttDev, wsFileSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dDev, kDBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&prfDev, kPrfBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&srcDev, kSrcBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&xDev, kXBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&lenDev, kLenBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&shakeDev, kShakeTilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));

    if (!HostLoadIoOnly(dHost, wsNttHost, gammaHost, matMFileSize, kGammaBytes)) {
        return 11;
    }
    std::memcpy(shakeHost, &shakeTiling, kShakeTilingBytes);

    CHECK_ACL(aclrtMemcpy(dDev, kDBytes, dHost, kDBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, kGammaBytes, gammaHost, kGammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize, wsNttHost, wsFileSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(shakeDev, kShakeTilingBytes, shakeHost, kShakeTilingBytes,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(ekDev, kEkBytes, 0, kEkBytes));
    CHECK_ACL(aclrtMemset(dkDev, kDkBytes, 0, kDkBytes));
    CHECK_ACL(aclrtMemset(aHatDev, kAHatBytes, 0, kAHatBytes));
    CHECK_ACL(aclrtMemset(sInDev, kVecBytes, 0, kVecBytes));
    CHECK_ACL(aclrtMemset(eInDev, kVecBytes, 0, kVecBytes));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes, 0, kRhoBytes));
    CHECK_ACL(aclrtMemset(sNttDev, kVecBytes, 0, kVecBytes));
    CHECK_ACL(aclrtMemset(eNttDev, kVecBytes, 0, kVecBytes));
    CHECK_ACL(aclrtMemset(tHatDev, kVecBytes, 0, kVecBytes));

    std::printf("[KG16] SIM fused kg_fused_1 begin (expect 1 launch; full-device KeyGen)\n");
    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(kg_fused_1)
    (kMixBlockDim, stream, ekDev, dkDev, aHatDev, sInDev, eInDev, rhoDev, sNttDev, eNttDev, tHatDev,
     gammaDev, wsNttDev, dDev, prfDev, srcDev, xDev, lenDev, shakeDev, tiling);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(ekHost, kEkBytes, ekDev, kEkBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(dkHost, kDkBytes, dkDev, kDkBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, 1u);
    ok = WriteFile("./output/ek_pke.bin", ekHost, kEkBytes);
    if (!ok) {
        return 53;
    }
    ok = WriteFile("./output/dk_pke.bin", dkHost, kDkBytes);
    if (!ok) {
        return 54;
    }
    std::printf("[KG16] SIM fused done (device Alg.13; no Host mid-sync)\n");

    CHECK_ACL(aclrtFree(ekDev));
    CHECK_ACL(aclrtFree(dkDev));
    CHECK_ACL(aclrtFree(aHatDev));
    CHECK_ACL(aclrtFree(sInDev));
    CHECK_ACL(aclrtFree(eInDev));
    CHECK_ACL(aclrtFree(rhoDev));
    CHECK_ACL(aclrtFree(sNttDev));
    CHECK_ACL(aclrtFree(eNttDev));
    CHECK_ACL(aclrtFree(tHatDev));
    CHECK_ACL(aclrtFree(gammaDev));
    CHECK_ACL(aclrtFree(wsNttDev));
    CHECK_ACL(aclrtFree(dDev));
    CHECK_ACL(aclrtFree(prfDev));
    CHECK_ACL(aclrtFree(srcDev));
    CHECK_ACL(aclrtFree(xDev));
    CHECK_ACL(aclrtFree(lenDev));
    CHECK_ACL(aclrtFree(shakeDev));
    CHECK_ACL(aclrtFreeHost(ekHost));
    CHECK_ACL(aclrtFreeHost(dkHost));
    CHECK_ACL(aclrtFreeHost(wsNttHost));
    CHECK_ACL(aclrtFreeHost(gammaHost));
    CHECK_ACL(aclrtFreeHost(dHost));
    CHECK_ACL(aclrtFreeHost(shakeHost));
    CHECK_ACL(aclrtFreeHost(tiling));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    std::printf("[KG16] host_launch_count=%d (expect 1)\n", g_hostLaunchCount);
    if (g_hostLaunchCount != 1) {
        std::printf("[KG16] FATAL launch audit failed\n");
        return 99;
    }
    std::printf("[KG16] segments finished OK (PKE.KeyGen 1-launch full-device AscendC)\n");
    return 0;
}
