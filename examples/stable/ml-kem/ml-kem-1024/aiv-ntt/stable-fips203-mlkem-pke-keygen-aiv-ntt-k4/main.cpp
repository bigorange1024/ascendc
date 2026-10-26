/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/…/main.cpp
 * 角色：ML-KEM-1024 pke-keygen · 路线 aiv-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * @file main.cpp
 * @brief AK-G host：读 d + NTT 表 → aiv_pke_keygen 单 launch → ek_pke|dk_pke。
 *
 * workspace（ahat/s/e/shat/ehat/that）仅 GmAlloc，由设备写入；禁 ReadFile 喂中间态。
 * CPU：ICPU_RUN_KF + AIV_MODE；SIM：ACLRT_LAUNCH_KERNEL。禁 -r npu（本战役）。
 */

/**
 * 【注释补强 · 2026-09-17 · Host 分段】
 * 算子：PKE KeyGen（FIPS 203 Alg.13） · aiv-ntt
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
#include "aclrtlaunch_aiv_pke_keygen.h"
#else
#include "tikicpulib.h"
#include <chrono>
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_pke_keygen(GM_ADDR dGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm,
                               GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR aHatGm, GM_ADDR sGm,
                               GM_ADDR eGm, GM_ADDR sHatGm, GM_ADDR eHatGm, GM_ADDR tHatGm,
                               GM_ADDR ekGm, GM_ADDR dkGm);
#endif

namespace {
constexpr size_t K = 4;
constexpr size_t N = 256;
constexpr size_t POLY = N * sizeof(int32_t);
constexpr size_t D_BYTES = 32;
constexpr size_t EK_BYTES = 1568;
constexpr size_t DK_BYTES = 1536;
constexpr size_t AHAT_BYTES = K * K * POLY;
constexpr size_t S_BYTES = K * POLY;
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
    uint8_t *d = alloc(D_BYTES);
    uint8_t *roots = alloc(ROOT_BYTES);
    uint8_t *map = alloc(MAP_BYTES);
    uint8_t *invRoots = alloc(ROOT_BYTES);
    uint8_t *invMap = alloc(MAP_BYTES);
    uint8_t *gamma = alloc(GAMMA_BYTES);
    uint8_t *ahat = alloc(AHAT_BYTES);
    uint8_t *s = alloc(S_BYTES);
    uint8_t *e = alloc(S_BYTES);
    uint8_t *shat = alloc(S_BYTES);
    uint8_t *ehat = alloc(S_BYTES);
    uint8_t *that = alloc(S_BYTES);
    uint8_t *ek = alloc(EK_BYTES);
    uint8_t *dk = alloc(DK_BYTES);

    size_t rs = 0;
    // —— Host 读入：生产输入 + 静态 LUT ——
    if (!ReadFile("./input/d.bin", rs, d, D_BYTES) || rs != D_BYTES) return 1;
    if (!ReadFile("./input/roots.bin", rs, roots, ROOT_BYTES) || rs != ROOT_BYTES) return 2;
    if (!ReadFile("./input/indices.bin", rs, map, MAP_BYTES) || rs != MAP_BYTES) return 3;
    if (!ReadFile("./input/inv_roots.bin", rs, invRoots, ROOT_BYTES) || rs != ROOT_BYTES) return 4;
    if (!ReadFile("./input/inv_indices.bin", rs, invMap, MAP_BYTES) || rs != MAP_BYTES) return 5;
    if (!ReadFile("./input/gammas.bin", rs, gamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 6;

    ICPU_RUN_KF(aiv_pke_keygen, blockDim, d, roots, map, invRoots, invMap, gamma, ahat, s, e, shat,
                ehat, that, ek, dk);

    // —— 落盘生产输出，供 verify_result.py ——
    if (!WriteFile("./output/ek_pke.bin", ek, EK_BYTES)) return 7;
    if (!WriteFile("./output/dk_pke.bin", dk, DK_BYTES)) return 8;
    AscendC::GmFree((void *)d);
    AscendC::GmFree((void *)roots);
    AscendC::GmFree((void *)map);
    AscendC::GmFree((void *)invRoots);
    AscendC::GmFree((void *)invMap);
    AscendC::GmFree((void *)gamma);
    AscendC::GmFree((void *)ahat);
    AscendC::GmFree((void *)s);
    AscendC::GmFree((void *)e);
    AscendC::GmFree((void *)shat);
    AscendC::GmFree((void *)ehat);
    AscendC::GmFree((void *)that);
    AscendC::GmFree((void *)ek);
    AscendC::GmFree((void *)dk);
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

    uint8_t *hd = nullptr, *hroots = nullptr, *hmap = nullptr, *hinvR = nullptr, *hinvM = nullptr;
    uint8_t *hgamma = nullptr, *hek = nullptr, *hdk = nullptr;
    uint8_t *dd = nullptr, *droots = nullptr, *dmap = nullptr, *dinvR = nullptr, *dinvM = nullptr;
    uint8_t *dgamma = nullptr, *dahat = nullptr, *ds = nullptr, *de = nullptr;
    uint8_t *dshat = nullptr, *dehat = nullptr, *dthat = nullptr, *dek = nullptr, *ddk = nullptr;

    hostAlloc(D_BYTES, &hd);
    hostAlloc(ROOT_BYTES, &hroots);
    hostAlloc(MAP_BYTES, &hmap);
    hostAlloc(ROOT_BYTES, &hinvR);
    hostAlloc(MAP_BYTES, &hinvM);
    hostAlloc(GAMMA_BYTES, &hgamma);
    hostAlloc(EK_BYTES, &hek);
    hostAlloc(DK_BYTES, &hdk);

    devAlloc(D_BYTES, &dd);
    devAlloc(ROOT_BYTES, &droots);
    devAlloc(MAP_BYTES, &dmap);
    devAlloc(ROOT_BYTES, &dinvR);
    devAlloc(MAP_BYTES, &dinvM);
    devAlloc(GAMMA_BYTES, &dgamma);
    devAlloc(AHAT_BYTES, &dahat);
    devAlloc(S_BYTES, &ds);
    devAlloc(S_BYTES, &de);
    devAlloc(S_BYTES, &dshat);
    devAlloc(S_BYTES, &dehat);
    devAlloc(S_BYTES, &dthat);
    devAlloc(EK_BYTES, &dek);
    devAlloc(DK_BYTES, &ddk);

    size_t rs = 0;
    if (!ReadFile("./input/d.bin", rs, hd, D_BYTES) || rs != D_BYTES) return 1;
    if (!ReadFile("./input/roots.bin", rs, hroots, ROOT_BYTES) || rs != ROOT_BYTES) return 2;
    if (!ReadFile("./input/indices.bin", rs, hmap, MAP_BYTES) || rs != MAP_BYTES) return 3;
    if (!ReadFile("./input/inv_roots.bin", rs, hinvR, ROOT_BYTES) || rs != ROOT_BYTES) return 4;
    if (!ReadFile("./input/inv_indices.bin", rs, hinvM, MAP_BYTES) || rs != MAP_BYTES) return 5;
    if (!ReadFile("./input/gammas.bin", rs, hgamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 6;

    CHECK_ACL(aclrtMemcpy(dd, D_BYTES, hd, D_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(droots, ROOT_BYTES, hroots, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dmap, MAP_BYTES, hmap, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvR, ROOT_BYTES, hinvR, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvM, MAP_BYTES, hinvM, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dgamma, GAMMA_BYTES, hgamma, GAMMA_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));

    // Host launch = 1
    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(aiv_pke_keygen)
    (blockDim, stream, dd, droots, dmap, dinvR, dinvM, dgamma, dahat, ds, de, dshat, dehat, dthat,
     dek, ddk);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(hek, EK_BYTES, dek, EK_BYTES, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(hdk, DK_BYTES, ddk, DK_BYTES, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, 1u);
    if (!WriteFile("./output/ek_pke.bin", hek, EK_BYTES)) return 7;
    if (!WriteFile("./output/dk_pke.bin", hdk, DK_BYTES)) return 8;

    CHECK_ACL(aclrtFree(dd));
    CHECK_ACL(aclrtFree(droots));
    CHECK_ACL(aclrtFree(dmap));
    CHECK_ACL(aclrtFree(dinvR));
    CHECK_ACL(aclrtFree(dinvM));
    CHECK_ACL(aclrtFree(dgamma));
    CHECK_ACL(aclrtFree(dahat));
    CHECK_ACL(aclrtFree(ds));
    CHECK_ACL(aclrtFree(de));
    CHECK_ACL(aclrtFree(dshat));
    CHECK_ACL(aclrtFree(dehat));
    CHECK_ACL(aclrtFree(dthat));
    CHECK_ACL(aclrtFree(dek));
    CHECK_ACL(aclrtFree(ddk));
    CHECK_ACL(aclrtFreeHost(hd));
    CHECK_ACL(aclrtFreeHost(hroots));
    CHECK_ACL(aclrtFreeHost(hmap));
    CHECK_ACL(aclrtFreeHost(hinvR));
    CHECK_ACL(aclrtFreeHost(hinvM));
    CHECK_ACL(aclrtFreeHost(hgamma));
    CHECK_ACL(aclrtFreeHost(hek));
    CHECK_ACL(aclrtFreeHost(hdk));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
