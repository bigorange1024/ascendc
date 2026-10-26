/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/…/main.cpp
 * 角色：ML-KEM-1024 pke-encrypt · 路线 aiv-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * @file main.cpp
 * @brief AE-E host：读 ek_pke|m|r + NTT 表 → aiv_encrypt 单 launch → output/c.bin。
 *
 * FIPS 203 Alg.14：随机性文件名为 r（禁生产路径 coins.bin）。
 * workspace（y/e1/e2/ahat/that/yhat）仅 GmAlloc，由设备写入；禁 ReadFile 喂采样中间态。
 * CPU：ICPU_RUN_KF + AIV_MODE；SIM：ACLRT_LAUNCH_KERNEL。禁 -r npu。
 */

/**
 * 【注释补强 · 2026-09-17 · Host 分段】
 * 算子：PKE Encrypt（FIPS 203 Alg.14） · aiv-ntt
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
#include "aclrtlaunch_aiv_encrypt.h"
#else
#include "tikicpulib.h"
#include <chrono>
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_encrypt(GM_ADDR ekGm, GM_ADDR rGm, GM_ADDR mGm, GM_ADDR rootsGm,
                            GM_ADDR mapGm, GM_ADDR invRootsGm, GM_ADDR invMapGm, GM_ADDR gammaGm,
                            GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm, GM_ADDR aHatGm,
                            GM_ADDR tHatGm, GM_ADDR yHatGm, GM_ADDR cGm);
#endif

namespace {
constexpr size_t K = 4;
constexpr size_t N = 256;
constexpr size_t POLY = N * sizeof(int32_t);
constexpr size_t Y_BYTES = K * POLY;
constexpr size_t E1_BYTES = K * POLY;
constexpr size_t E2_BYTES = POLY;
constexpr size_t AHAT_BYTES = K * K * POLY;
constexpr size_t THAT_BYTES = K * POLY;
constexpr size_t M_BYTES = 32;
constexpr size_t EK_BYTES = 1568;
constexpr size_t R_BYTES = 32;  // FIPS 203 Alg.14 随机性 r
constexpr size_t ROOT_BYTES = 1024 * sizeof(int32_t);
constexpr size_t MAP_BYTES = 1792 * sizeof(uint32_t);
constexpr size_t GAMMA_BYTES = 128 * sizeof(int32_t);
constexpr size_t YHAT_BYTES = K * POLY;
constexpr size_t C_BYTES = 1568;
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
    uint8_t *ek = alloc(EK_BYTES);
    uint8_t *r = alloc(R_BYTES);
    uint8_t *m = alloc(M_BYTES);
    uint8_t *roots = alloc(ROOT_BYTES);
    uint8_t *map = alloc(MAP_BYTES);
    uint8_t *invRoots = alloc(ROOT_BYTES);
    uint8_t *invMap = alloc(MAP_BYTES);
    uint8_t *gamma = alloc(GAMMA_BYTES);
    // workspace：零初始化，内容由设备采样/解码写入
    uint8_t *y = alloc(Y_BYTES);
    uint8_t *e1 = alloc(E1_BYTES);
    uint8_t *e2 = alloc(E2_BYTES);
    uint8_t *ahat = alloc(AHAT_BYTES);
    uint8_t *that = alloc(THAT_BYTES);
    uint8_t *yhat = alloc(YHAT_BYTES);
    uint8_t *c = alloc(C_BYTES);

    size_t rs = 0;
    // —— Host 读入：生产输入 + 静态 LUT ——
    if (!ReadFile("./input/ek_pke.bin", rs, ek, EK_BYTES) || rs != EK_BYTES) return 1;
    if (!ReadFile("./input/r.bin", rs, r, R_BYTES) || rs != R_BYTES) return 2;
    if (!ReadFile("./input/m.bin", rs, m, M_BYTES) || rs != M_BYTES) return 3;
    if (!ReadFile("./input/roots.bin", rs, roots, ROOT_BYTES) || rs != ROOT_BYTES) return 4;
    if (!ReadFile("./input/indices.bin", rs, map, MAP_BYTES) || rs != MAP_BYTES) return 5;
    if (!ReadFile("./input/inv_roots.bin", rs, invRoots, ROOT_BYTES) || rs != ROOT_BYTES) return 6;
    if (!ReadFile("./input/inv_indices.bin", rs, invMap, MAP_BYTES) || rs != MAP_BYTES) return 7;
    if (!ReadFile("./input/gammas.bin", rs, gamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 8;

    ICPU_RUN_KF(aiv_encrypt, blockDim, ek, r, m, roots, map, invRoots, invMap, gamma, y, e1, e2,
                ahat, that, yhat, c);

    // —— 落盘生产输出，供 verify_result.py ——
    if (!WriteFile("./output/c.bin", c, C_BYTES)) return 9;
    AscendC::GmFree((void *)ek);
    AscendC::GmFree((void *)r);
    AscendC::GmFree((void *)m);
    AscendC::GmFree((void *)roots);
    AscendC::GmFree((void *)map);
    AscendC::GmFree((void *)invRoots);
    AscendC::GmFree((void *)invMap);
    AscendC::GmFree((void *)gamma);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)ahat);
    AscendC::GmFree((void *)that);
    AscendC::GmFree((void *)yhat);
    AscendC::GmFree((void *)c);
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

    uint8_t *hek = nullptr, *hr = nullptr, *hm = nullptr;
    uint8_t *hroots = nullptr, *hmap = nullptr, *hinvR = nullptr, *hinvM = nullptr;
    uint8_t *hgamma = nullptr, *hc = nullptr;
    uint8_t *dek = nullptr, *dr = nullptr, *dm = nullptr;
    uint8_t *droots = nullptr, *dmap = nullptr, *dinvR = nullptr, *dinvM = nullptr;
    uint8_t *dgamma = nullptr, *dy = nullptr, *de1 = nullptr, *de2 = nullptr;
    uint8_t *dahat = nullptr, *dthat = nullptr, *dyhat = nullptr, *dc = nullptr;

    hostAlloc(EK_BYTES, &hek);
    hostAlloc(R_BYTES, &hr);
    hostAlloc(M_BYTES, &hm);
    hostAlloc(ROOT_BYTES, &hroots);
    hostAlloc(MAP_BYTES, &hmap);
    hostAlloc(ROOT_BYTES, &hinvR);
    hostAlloc(MAP_BYTES, &hinvM);
    hostAlloc(GAMMA_BYTES, &hgamma);
    hostAlloc(C_BYTES, &hc);

    devAlloc(EK_BYTES, &dek);
    devAlloc(R_BYTES, &dr);
    devAlloc(M_BYTES, &dm);
    devAlloc(ROOT_BYTES, &droots);
    devAlloc(MAP_BYTES, &dmap);
    devAlloc(ROOT_BYTES, &dinvR);
    devAlloc(MAP_BYTES, &dinvM);
    devAlloc(GAMMA_BYTES, &dgamma);
    // workspace
    devAlloc(Y_BYTES, &dy);
    devAlloc(E1_BYTES, &de1);
    devAlloc(E2_BYTES, &de2);
    devAlloc(AHAT_BYTES, &dahat);
    devAlloc(THAT_BYTES, &dthat);
    devAlloc(YHAT_BYTES, &dyhat);
    devAlloc(C_BYTES, &dc);

    size_t rs = 0;
    if (!ReadFile("./input/ek_pke.bin", rs, hek, EK_BYTES) || rs != EK_BYTES) return 1;
    if (!ReadFile("./input/r.bin", rs, hr, R_BYTES) || rs != R_BYTES) return 2;
    if (!ReadFile("./input/m.bin", rs, hm, M_BYTES) || rs != M_BYTES) return 3;
    if (!ReadFile("./input/roots.bin", rs, hroots, ROOT_BYTES) || rs != ROOT_BYTES) return 4;
    if (!ReadFile("./input/indices.bin", rs, hmap, MAP_BYTES) || rs != MAP_BYTES) return 5;
    if (!ReadFile("./input/inv_roots.bin", rs, hinvR, ROOT_BYTES) || rs != ROOT_BYTES) return 6;
    if (!ReadFile("./input/inv_indices.bin", rs, hinvM, MAP_BYTES) || rs != MAP_BYTES) return 7;
    if (!ReadFile("./input/gammas.bin", rs, hgamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 8;

    CHECK_ACL(aclrtMemcpy(dek, EK_BYTES, hek, EK_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dr, R_BYTES, hr, R_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dm, M_BYTES, hm, M_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(droots, ROOT_BYTES, hroots, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dmap, MAP_BYTES, hmap, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvR, ROOT_BYTES, hinvR, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvM, MAP_BYTES, hinvM, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dgamma, GAMMA_BYTES, hgamma, GAMMA_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(aiv_encrypt)
    (blockDim, stream, dek, dr, dm, droots, dmap, dinvR, dinvM, dgamma, dy, de1, de2, dahat, dthat,
     dyhat, dc);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(hc, C_BYTES, dc, C_BYTES, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, 1u);
    if (!WriteFile("./output/c.bin", hc, C_BYTES)) return 9;

    CHECK_ACL(aclrtFree(dek));
    CHECK_ACL(aclrtFree(dr));
    CHECK_ACL(aclrtFree(dm));
    CHECK_ACL(aclrtFree(droots));
    CHECK_ACL(aclrtFree(dmap));
    CHECK_ACL(aclrtFree(dinvR));
    CHECK_ACL(aclrtFree(dinvM));
    CHECK_ACL(aclrtFree(dgamma));
    CHECK_ACL(aclrtFree(dy));
    CHECK_ACL(aclrtFree(de1));
    CHECK_ACL(aclrtFree(de2));
    CHECK_ACL(aclrtFree(dahat));
    CHECK_ACL(aclrtFree(dthat));
    CHECK_ACL(aclrtFree(dyhat));
    CHECK_ACL(aclrtFree(dc));
    CHECK_ACL(aclrtFreeHost(hek));
    CHECK_ACL(aclrtFreeHost(hr));
    CHECK_ACL(aclrtFreeHost(hm));
    CHECK_ACL(aclrtFreeHost(hroots));
    CHECK_ACL(aclrtFreeHost(hmap));
    CHECK_ACL(aclrtFreeHost(hinvR));
    CHECK_ACL(aclrtFreeHost(hinvM));
    CHECK_ACL(aclrtFreeHost(hgamma));
    CHECK_ACL(aclrtFreeHost(hc));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
