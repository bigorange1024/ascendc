/**
 * KK07-kem-keygen-1launch · Alg.19 KEM.KeyGen × liboqs · Host launch = 1
 *
 * 允许读入：seed_d（d 的 Derand 入口）+ LUT（M4_ntt / gammas / shake tiling）
 * 禁止读入：ρ / Â / ŝ / ê / t̂ / z 等中间 .bin；禁止 Host mid-sync 当设备屏障
 * 设备 1× kk_fused_1：KG16 PKE.KeyGen + 设备 H(ek)+z 拼 dk_kem
 * 输出：ek_kem[1568]（=ek_pke）、dk_kem[3168]=dk_pke‖ek‖H(ek)‖z
 *
 * 共享积木：同树 KG16（prep/compute）；尾段 kem_tail_device（对齐 RB-K09 设备语义）。
 */
#include "data_utils.h"
#include "shake_general_tiling_data.h"
#include "tiling_host.hpp"
#include "tiling.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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
                                      GM_ADDR gammas, GM_ADDR ws_ntt, GM_ADDR seed_d, GM_ADDR prf_ws,
                                      GM_ADDR src_ws, GM_ADDR x_ws, GM_ADDR len_ws,
                                      GM_ADDR shake_tiling, TilingData tiling);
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
/** seed_d.bin：32B 垫（前 4B=SEED_D）；kem_tail DataCopy 按 32B 对齐读。 */
constexpr size_t kSeedPadBytes = 32;
constexpr size_t kSeedRawBytes = sizeof(uint32_t);
constexpr size_t kRhoBytes = 32;
constexpr size_t kHashBytes = 32;
constexpr size_t kEkBytes = 1568;
constexpr size_t kDkPkeBytes = 1536;
constexpr size_t kDkKemBytes = 3168; // dk_pke‖ek‖H‖z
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
constexpr uint32_t kMixBlockDim = 1U;
} // namespace

/**
 * Host 仅 I/O：读 seed_d（4B）落 32B 垫 + M4_ntt + gammas。
 * 禁止预填 ρ/Â/ŝ/ê/z。
 */
static bool HostLoadIoOnly(uint8_t *seedPad, uint8_t *wsNtt, uint8_t *gammas, size_t matMFileSize,
                           size_t gammaBytes)
{
    size_t sR = kSeedRawBytes, nttR = matMFileSize, gR = gammaBytes;
    uint8_t raw[4] = {0, 0, 0, 0};
    if (!ReadFile("./input/seed_d.bin", sR, raw, kSeedRawBytes) || sR != kSeedRawBytes) {
        std::printf("[KK07] need input/seed_d.bin (4B SEED_D LE)\n");
        return false;
    }
    std::memset(seedPad, 0, kSeedPadBytes);
    std::memcpy(seedPad, raw, kSeedRawBytes);
    if (!ReadFile("./input/M4_ntt.bin", nttR, wsNtt, matMFileSize)) {
        std::printf("[KK07] need input/M4_ntt.bin\n");
        return false;
    }
    if (!ReadFile("./input/gammas.bin", gR, gammas, gammaBytes)) {
        std::printf("[KK07] need input/gammas.bin\n");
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
        std::printf("[KK07] FATAL size mismatch src=%zu vec=%zu (expect NTT_BENCH=4)\n", srcFileSize,
                    kVecBytes);
        return 7;
    }

    uint8_t *ek = (uint8_t *)AscendC::GmAlloc(kEkBytes > kMinAlloc ? kEkBytes : kMinAlloc);
    uint8_t *dk = (uint8_t *)AscendC::GmAlloc(kDkPkeBytes > kMinAlloc ? kDkPkeBytes : kMinAlloc);
    uint8_t *hOut = (uint8_t *)AscendC::GmAlloc(kHashBytes > kMinAlloc ? kHashBytes : kMinAlloc);
    uint8_t *zOut = (uint8_t *)AscendC::GmAlloc(kHashBytes > kMinAlloc ? kHashBytes : kMinAlloc);
    uint8_t *dkKem = (uint8_t *)AscendC::GmAlloc(kDkKemBytes);
    uint8_t *aHat = (uint8_t *)AscendC::GmAlloc(kAHatBytes);
    uint8_t *sIn = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *eIn = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *rho = (uint8_t *)AscendC::GmAlloc(kRhoBytes > kMinAlloc ? kRhoBytes : kMinAlloc);
    uint8_t *sNtt = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *eNtt = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *tHat = (uint8_t *)AscendC::GmAlloc(kVecBytes);
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(kGammaBytes);
    uint8_t *wsNtt = (uint8_t *)AscendC::GmAlloc(wsFileSize);
    uint8_t *seedD =
        (uint8_t *)AscendC::GmAlloc(kSeedPadBytes > kMinAlloc ? kSeedPadBytes : kMinAlloc);
    uint8_t *prfWs = (uint8_t *)AscendC::GmAlloc(kPrfBytes);
    uint8_t *srcWs = (uint8_t *)AscendC::GmAlloc(kSrcBytes);
    uint8_t *xWs = (uint8_t *)AscendC::GmAlloc(kXBytes > kMinAlloc ? kXBytes : kMinAlloc);
    uint8_t *lenWs = (uint8_t *)AscendC::GmAlloc(kLenBytes > kMinAlloc ? kLenBytes : kMinAlloc);
    uint8_t *shakeTil =
        (uint8_t *)AscendC::GmAlloc(kShakeTilingBytes > kMinAlloc ? kShakeTilingBytes : kMinAlloc);

    if (!HostLoadIoOnly(seedD, wsNtt, gammas, matMFileSize, kGammaBytes)) {
        return 11;
    }
    std::memset(ek, 0, kEkBytes);
    std::memset(dk, 0, kDkPkeBytes);
    std::memset(hOut, 0, kHashBytes);
    std::memset(zOut, 0, kHashBytes);
    std::memset(dkKem, 0, kDkKemBytes);
    std::memset(aHat, 0, kAHatBytes);
    std::memset(sIn, 0, kVecBytes);
    std::memset(eIn, 0, kVecBytes);
    std::memset(rho, 0, kRhoBytes);
    std::memset(sNtt, 0, kVecBytes);
    std::memset(eNtt, 0, kVecBytes);
    std::memset(tHat, 0, kVecBytes);
    std::memcpy(shakeTil, &shakeTiling, kShakeTilingBytes);

    std::printf("[KK07] CPU fused kk_fused_1 begin (expect 1 launch; Alg.19)\n");
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(kk_fused_1, kMixBlockDim, ek, dk, hOut, zOut, dkKem, aHat, sIn, eIn, rho,
                sNtt, eNtt, tHat, gammas, wsNtt, seedD, prfWs, srcWs, xWs, lenWs, shakeTil, *tiling);
    ++g_hostLaunchCount;

    // ek_kem ≡ ek_pke；落盘双名便于对拍与下游
    ok = WriteFile("./output/ek_pke.bin", ek, kEkBytes);
    if (!ok) {
        return 53;
    }
    ok = WriteFile("./output/ek.bin", ek, kEkBytes);
    if (!ok) {
        return 54;
    }
    ok = WriteFile("./output/dk_pke.bin", dk, kDkPkeBytes);
    if (!ok) {
        return 55;
    }
    ok = WriteFile("./output/dk_kem.bin", dkKem, kDkKemBytes);
    if (!ok) {
        return 56;
    }
    ok = WriteFile("./output/h.bin", hOut, kHashBytes);
    if (!ok) {
        return 57;
    }
    ok = WriteFile("./output/z.bin", zOut, kHashBytes);
    if (!ok) {
        return 58;
    }
    std::printf("[KK07] CPU fused done (device Alg.19 KEM.KeyGen)\n");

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
    AscendC::GmFree((void *)seedD);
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

    TilingData *tiling;
    CHECK_ACL(aclrtMallocHost((void **)(&tiling), tilingSize));
    ReadFile("./input/tiling.bin", tilingSize, tiling, tilingSize);

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != kVecBytes) {
        std::printf("[KK07] FATAL size mismatch\n");
        return 7;
    }

    uint8_t *ekHost, *dkHost, *hHost, *zHost, *dkKemHost, *wsNttHost, *gammaHost, *seedHost,
        *shakeHost;
    uint8_t *ekDev, *dkDev, *hDev, *zDev, *dkKemDev, *aHatDev, *sInDev, *eInDev, *rhoDev, *sNttDev,
        *eNttDev, *tHatDev, *gammaDev, *wsNttDev, *seedDev, *prfDev, *srcDev, *xDev, *lenDev,
        *shakeDev;

    CHECK_ACL(aclrtMallocHost((void **)(&ekHost), kEkBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&dkHost), kDkPkeBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&hHost), kHashBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&zHost), kHashBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&dkKemHost), kDkKemBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), kGammaBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&seedHost), kSeedPadBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&shakeHost), kShakeTilingBytes));

    CHECK_ACL(aclrtMalloc((void **)&ekDev, kEkBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dkDev, kDkPkeBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&hDev, kHashBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&zDev, kHashBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dkKemDev, kDkKemBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&aHatDev, kAHatBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sInDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&eInDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rhoDev, kRhoBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&sNttDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&eNttDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tHatDev, kVecBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&gammaDev, kGammaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsNttDev, wsFileSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&seedDev, kSeedPadBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&prfDev, kPrfBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&srcDev, kSrcBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&xDev, kXBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&lenDev, kLenBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&shakeDev, kShakeTilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));

    if (!HostLoadIoOnly(seedHost, wsNttHost, gammaHost, matMFileSize, kGammaBytes)) {
        return 11;
    }
    std::memcpy(shakeHost, &shakeTiling, kShakeTilingBytes);

    CHECK_ACL(aclrtMemcpy(seedDev, kSeedPadBytes, seedHost, kSeedPadBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, kGammaBytes, gammaHost, kGammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize, wsNttHost, wsFileSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(shakeDev, kShakeTilingBytes, shakeHost, kShakeTilingBytes,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(ekDev, kEkBytes, 0, kEkBytes));
    CHECK_ACL(aclrtMemset(dkDev, kDkPkeBytes, 0, kDkPkeBytes));
    CHECK_ACL(aclrtMemset(hDev, kHashBytes, 0, kHashBytes));
    CHECK_ACL(aclrtMemset(zDev, kHashBytes, 0, kHashBytes));
    CHECK_ACL(aclrtMemset(dkKemDev, kDkKemBytes, 0, kDkKemBytes));
    CHECK_ACL(aclrtMemset(aHatDev, kAHatBytes, 0, kAHatBytes));
    CHECK_ACL(aclrtMemset(sInDev, kVecBytes, 0, kVecBytes));
    CHECK_ACL(aclrtMemset(eInDev, kVecBytes, 0, kVecBytes));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes, 0, kRhoBytes));
    CHECK_ACL(aclrtMemset(sNttDev, kVecBytes, 0, kVecBytes));
    CHECK_ACL(aclrtMemset(eNttDev, kVecBytes, 0, kVecBytes));
    CHECK_ACL(aclrtMemset(tHatDev, kVecBytes, 0, kVecBytes));

    std::printf("[KK07] SIM fused kk_fused_1 begin (expect 1 launch; Alg.19)\n");
    ACLRT_LAUNCH_KERNEL(kk_fused_1)
    (kMixBlockDim, stream, ekDev, dkDev, hDev, zDev, dkKemDev, aHatDev, sInDev, eInDev, rhoDev,
     sNttDev, eNttDev, tHatDev, gammaDev, wsNttDev, seedDev, prfDev, srcDev, xDev, lenDev, shakeDev,
     tiling);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(ekHost, kEkBytes, ekDev, kEkBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(dkHost, kDkPkeBytes, dkDev, kDkPkeBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(hHost, kHashBytes, hDev, kHashBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(zHost, kHashBytes, zDev, kHashBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(dkKemHost, kDkKemBytes, dkKemDev, kDkKemBytes, ACL_MEMCPY_DEVICE_TO_HOST));

    ok = WriteFile("./output/ek_pke.bin", ekHost, kEkBytes);
    if (!ok) {
        return 53;
    }
    ok = WriteFile("./output/ek.bin", ekHost, kEkBytes);
    if (!ok) {
        return 54;
    }
    ok = WriteFile("./output/dk_pke.bin", dkHost, kDkPkeBytes);
    if (!ok) {
        return 55;
    }
    ok = WriteFile("./output/dk_kem.bin", dkKemHost, kDkKemBytes);
    if (!ok) {
        return 56;
    }
    ok = WriteFile("./output/h.bin", hHost, kHashBytes);
    if (!ok) {
        return 57;
    }
    ok = WriteFile("./output/z.bin", zHost, kHashBytes);
    if (!ok) {
        return 58;
    }
    std::printf("[KK07] SIM fused done (device Alg.19; no Host mid-sync)\n");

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
    CHECK_ACL(aclrtFree(seedDev));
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
    CHECK_ACL(aclrtFreeHost(seedHost));
    CHECK_ACL(aclrtFreeHost(shakeHost));
    CHECK_ACL(aclrtFreeHost(tiling));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    std::printf("[KK07] host_launch_count=%d (expect 1)\n", g_hostLaunchCount);
    if (g_hostLaunchCount != 1) {
        std::printf("[KK07] FATAL launch audit failed\n");
        return 99;
    }
    std::printf("[KK07] segments finished OK (KEM.KeyGen 1-launch full-device AscendC)\n");
    return 0;
}
