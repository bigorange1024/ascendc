/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/…/main.cpp
 * 角色：ML-KEM-1024 kem-decaps · 路线 aiv-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * @file main.cpp
 * @brief AD-P host：读 dk_kem|c + NTT 表 → aiv_decaps 单 launch → K。
 *
 * Host launch=1；workspace 仅 GmAlloc。禁 mid Host 输入。
 */

/**
 * 【注释补强 · 2026-09-17 · Host 分段】
 * 算子：KEM Decaps（FIPS 203 Alg.18） · aiv-ntt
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
#include <cstring>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_decaps.h"
#else
#include "tikicpulib.h"
#include <chrono>
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_decaps(GM_ADDR dkKemGm, GM_ADDR cGm, GM_ADDR rootsGm, GM_ADDR mapGm,
                           GM_ADDR invRootsGm, GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR sHatGm,
                           GM_ADDR uGm, GM_ADDR vGm, GM_ADDR uHatGm, GM_ADDR wHatGm, GM_ADDR wGm,
                           GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm, GM_ADDR aHatGm, GM_ADDR tHatGm,
                           GM_ADDR yHatGm, GM_ADDR cPrimeGm, GM_ADDR kGm);
#endif

namespace {
constexpr size_t K = 4;
constexpr size_t N = 256;
constexpr size_t POLY = N * sizeof(int32_t);
constexpr size_t DK_BYTES = 3168;
constexpr size_t C_BYTES = 1568;
constexpr size_t K_BYTES = 32;
constexpr size_t S_BYTES = K * POLY;
constexpr size_t AHAT_BYTES = K * K * POLY;
constexpr size_t ROOT_BYTES = 1024 * sizeof(int32_t);
constexpr size_t MAP_BYTES = 1792 * sizeof(uint32_t);
constexpr size_t GAMMA_BYTES = 128 * sizeof(int32_t);
}  // namespace

int32_t main(int32_t argc, char *argv[])
{
    (void)argc;
    (void)argv;
    uint32_t blockDim = 1;

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    auto alloc = [](size_t n) -> uint8_t * {
        size_t sz = n > 1024 ? n : 1024;
        uint8_t *p = (uint8_t *)AscendC::GmAlloc(sz);
        std::memset(p, 0, sz);
        return p;
    };
    uint8_t *dk = alloc(DK_BYTES);
    uint8_t *c = alloc(C_BYTES);
    uint8_t *roots = alloc(ROOT_BYTES);
    uint8_t *map = alloc(MAP_BYTES);
    uint8_t *invRoots = alloc(ROOT_BYTES);
    uint8_t *invMap = alloc(MAP_BYTES);
    uint8_t *gamma = alloc(GAMMA_BYTES);
    uint8_t *shat = alloc(S_BYTES);
    uint8_t *u = alloc(S_BYTES);
    uint8_t *v = alloc(POLY);
    uint8_t *uhat = alloc(S_BYTES);
    uint8_t *what = alloc(POLY);
    uint8_t *w = alloc(POLY);
    uint8_t *y = alloc(S_BYTES);
    uint8_t *e1 = alloc(S_BYTES);
    uint8_t *e2 = alloc(POLY);
    uint8_t *ahat = alloc(AHAT_BYTES);
    uint8_t *that = alloc(S_BYTES);
    uint8_t *yhat = alloc(S_BYTES);
    uint8_t *cprime = alloc(C_BYTES);
    uint8_t *kout = alloc(K_BYTES);

    size_t rs = 0;
    // —— Host 读入：生产输入 + 静态 LUT ——
    if (!ReadFile("./input/dk_kem.bin", rs, dk, DK_BYTES) || rs != DK_BYTES) return 1;
    if (!ReadFile("./input/c.bin", rs, c, C_BYTES) || rs != C_BYTES) return 2;
    if (!ReadFile("./input/roots.bin", rs, roots, ROOT_BYTES) || rs != ROOT_BYTES) return 3;
    if (!ReadFile("./input/indices.bin", rs, map, MAP_BYTES) || rs != MAP_BYTES) return 4;
    if (!ReadFile("./input/inv_roots.bin", rs, invRoots, ROOT_BYTES) || rs != ROOT_BYTES) return 5;
    if (!ReadFile("./input/inv_indices.bin", rs, invMap, MAP_BYTES) || rs != MAP_BYTES) return 6;
    if (!ReadFile("./input/gammas.bin", rs, gamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 7;

    ICPU_RUN_KF(aiv_decaps, blockDim, dk, c, roots, map, invRoots, invMap, gamma, shat, u, v, uhat,
                what, w, y, e1, e2, ahat, that, yhat, cprime, kout);

    // —— 落盘生产输出，供 verify_result.py ——
    if (!WriteFile("./output/K.bin", kout, K_BYTES)) return 8;
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    auto hostAlloc = [](size_t n, uint8_t **p) {
        CHECK_ACL(aclrtMallocHost((void **)p, n));
        std::memset(*p, 0, n);
    };
    auto devAlloc = [](size_t n, uint8_t **p) {
        CHECK_ACL(aclrtMalloc((void **)p, n, ACL_MEM_MALLOC_HUGE_FIRST));
        CHECK_ACL(aclrtMemset(*p, n, 0, n));
    };

    uint8_t *hdk = nullptr, *hc = nullptr, *hroots = nullptr, *hmap = nullptr;
    uint8_t *hinvR = nullptr, *hinvM = nullptr, *hgamma = nullptr, *hk = nullptr;
    uint8_t *ddk = nullptr, *dc = nullptr, *droots = nullptr, *dmap = nullptr;
    uint8_t *dinvR = nullptr, *dinvM = nullptr, *dgamma = nullptr;
    uint8_t *dshat = nullptr, *du = nullptr, *dv = nullptr, *duhat = nullptr;
    uint8_t *dwhat = nullptr, *dw = nullptr, *dy = nullptr, *de1 = nullptr, *de2 = nullptr;
    uint8_t *dahat = nullptr, *dthat = nullptr, *dyhat = nullptr, *dcprime = nullptr, *dk = nullptr;

    hostAlloc(DK_BYTES, &hdk);
    hostAlloc(C_BYTES, &hc);
    hostAlloc(ROOT_BYTES, &hroots);
    hostAlloc(MAP_BYTES, &hmap);
    hostAlloc(ROOT_BYTES, &hinvR);
    hostAlloc(MAP_BYTES, &hinvM);
    hostAlloc(GAMMA_BYTES, &hgamma);
    hostAlloc(K_BYTES, &hk);

    devAlloc(DK_BYTES, &ddk);
    devAlloc(C_BYTES, &dc);
    devAlloc(ROOT_BYTES, &droots);
    devAlloc(MAP_BYTES, &dmap);
    devAlloc(ROOT_BYTES, &dinvR);
    devAlloc(MAP_BYTES, &dinvM);
    devAlloc(GAMMA_BYTES, &dgamma);
    devAlloc(S_BYTES, &dshat);
    devAlloc(S_BYTES, &du);
    devAlloc(POLY, &dv);
    devAlloc(S_BYTES, &duhat);
    devAlloc(POLY, &dwhat);
    devAlloc(POLY, &dw);
    devAlloc(S_BYTES, &dy);
    devAlloc(S_BYTES, &de1);
    devAlloc(POLY, &de2);
    devAlloc(AHAT_BYTES, &dahat);
    devAlloc(S_BYTES, &dthat);
    devAlloc(S_BYTES, &dyhat);
    devAlloc(C_BYTES, &dcprime);
    devAlloc(K_BYTES, &dk);

    size_t rs = 0;
    if (!ReadFile("./input/dk_kem.bin", rs, hdk, DK_BYTES) || rs != DK_BYTES) return 1;
    if (!ReadFile("./input/c.bin", rs, hc, C_BYTES) || rs != C_BYTES) return 2;
    if (!ReadFile("./input/roots.bin", rs, hroots, ROOT_BYTES) || rs != ROOT_BYTES) return 3;
    if (!ReadFile("./input/indices.bin", rs, hmap, MAP_BYTES) || rs != MAP_BYTES) return 4;
    if (!ReadFile("./input/inv_roots.bin", rs, hinvR, ROOT_BYTES) || rs != ROOT_BYTES) return 5;
    if (!ReadFile("./input/inv_indices.bin", rs, hinvM, MAP_BYTES) || rs != MAP_BYTES) return 6;
    if (!ReadFile("./input/gammas.bin", rs, hgamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 7;

    CHECK_ACL(aclrtMemcpy(ddk, DK_BYTES, hdk, DK_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dc, C_BYTES, hc, C_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(droots, ROOT_BYTES, hroots, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dmap, MAP_BYTES, hmap, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvR, ROOT_BYTES, hinvR, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvM, MAP_BYTES, hinvM, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dgamma, GAMMA_BYTES, hgamma, GAMMA_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(aiv_decaps)
    (blockDim, stream, ddk, dc, droots, dmap, dinvR, dinvM, dgamma, dshat, du, dv, duhat, dwhat, dw,
     dy, de1, de2, dahat, dthat, dyhat, dcprime, dk);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(hk, K_BYTES, dk, K_BYTES, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, 1u);
    if (!WriteFile("./output/K.bin", hk, K_BYTES)) return 8;

    CHECK_ACL(aclrtFree(ddk));
    CHECK_ACL(aclrtFree(dc));
    CHECK_ACL(aclrtFree(droots));
    CHECK_ACL(aclrtFree(dmap));
    CHECK_ACL(aclrtFree(dinvR));
    CHECK_ACL(aclrtFree(dinvM));
    CHECK_ACL(aclrtFree(dgamma));
    CHECK_ACL(aclrtFree(dshat));
    CHECK_ACL(aclrtFree(du));
    CHECK_ACL(aclrtFree(dv));
    CHECK_ACL(aclrtFree(duhat));
    CHECK_ACL(aclrtFree(dwhat));
    CHECK_ACL(aclrtFree(dw));
    CHECK_ACL(aclrtFree(dy));
    CHECK_ACL(aclrtFree(de1));
    CHECK_ACL(aclrtFree(de2));
    CHECK_ACL(aclrtFree(dahat));
    CHECK_ACL(aclrtFree(dthat));
    CHECK_ACL(aclrtFree(dyhat));
    CHECK_ACL(aclrtFree(dcprime));
    CHECK_ACL(aclrtFree(dk));
    CHECK_ACL(aclrtFreeHost(hdk));
    CHECK_ACL(aclrtFreeHost(hc));
    CHECK_ACL(aclrtFreeHost(hroots));
    CHECK_ACL(aclrtFreeHost(hmap));
    CHECK_ACL(aclrtFreeHost(hinvR));
    CHECK_ACL(aclrtFreeHost(hinvM));
    CHECK_ACL(aclrtFreeHost(hgamma));
    CHECK_ACL(aclrtFreeHost(hk));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
