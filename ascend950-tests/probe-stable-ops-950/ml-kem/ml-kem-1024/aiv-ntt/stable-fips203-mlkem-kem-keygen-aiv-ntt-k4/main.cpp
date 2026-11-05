/**
 * 【stable · MULTI_INST + T_io · 2026-10-26】
 * 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k4
 * 自 history T23 探针迁入：blockDim=N 每核/每 AIV 一份完整算子；默认 MULTI_INST=1。
 * 主口径：[T_io]（input 已在 NPU → 标准输出 Host 可读）；与 F205/DSA 对齐。
 */
/**
 * @file main.cpp
 * @brief T23 Host：MULTI_INST=N → blockDim=N；每 AIV 一份独立 KeyGen I/O。
 *
 * 禁 Host for-loop 串行 launch N 次。LUT 共享；dz/workspace/ek/dk 按实例打包。
 */
#include "data_utils.h"
#include <cstdlib>
#include <cstring>
#include <chrono>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_kem_keygen.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_kem_keygen(GM_ADDR dzGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm,
                               GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR aHatGm, GM_ADDR sGm,
                               GM_ADDR eGm, GM_ADDR sHatGm, GM_ADDR eHatGm, GM_ADDR tHatGm,
                               GM_ADDR ekGm, GM_ADDR dkGm, uint32_t nInst);
#endif

namespace {
constexpr size_t K = 4;
constexpr size_t N = 256;
constexpr size_t POLY = N * sizeof(int32_t);
constexpr size_t DZ_BYTES = 64;
constexpr size_t EK_BYTES = 1568;
constexpr size_t DK_BYTES = 3168;
constexpr size_t AHAT_BYTES = K * K * POLY;
constexpr size_t S_BYTES = K * POLY;
constexpr size_t ROOT_BYTES = 1024 * sizeof(int32_t);
constexpr size_t MAP_BYTES = 1792 * sizeof(uint32_t);
constexpr size_t GAMMA_BYTES = 128 * sizeof(int32_t);

uint32_t ParseMultiInst()
{
    const char *e = std::getenv("MULTI_INST");
    if (e == nullptr || e[0] == '\0') {
        return 1U;
    }
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || v == 0UL || v > 64UL) {
        std::printf("[FATAL] MULTI_INST invalid: %s (want 1..64)\n", e);
        std::exit(9);
    }
    return static_cast<uint32_t>(v);
}
}  // namespace

int32_t main(int32_t argc, char *argv[])
{
    (void)argc;
    (void)argv;
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 instance per AIV; parallel)\n", nInst, blockDim);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    auto alloc = [](size_t n) -> uint8_t * {
        size_t sz = n > 1024 ? n : 1024;
        uint8_t *p = (uint8_t *)AscendC::GmAlloc(sz);
        std::memset(p, 0, sz);
        return p;
    };
    uint8_t *dz = alloc(DZ_BYTES * nInst);
    uint8_t *roots = alloc(ROOT_BYTES);
    uint8_t *map = alloc(MAP_BYTES);
    uint8_t *invRoots = alloc(ROOT_BYTES);
    uint8_t *invMap = alloc(MAP_BYTES);
    uint8_t *gamma = alloc(GAMMA_BYTES);
    uint8_t *ahat = alloc(AHAT_BYTES * nInst);
    uint8_t *s = alloc(S_BYTES * nInst);
    uint8_t *e = alloc(S_BYTES * nInst);
    uint8_t *shat = alloc(S_BYTES * nInst);
    uint8_t *ehat = alloc(S_BYTES * nInst);
    uint8_t *that = alloc(S_BYTES * nInst);
    uint8_t *ek = alloc(EK_BYTES * nInst);
    uint8_t *dk = alloc(DK_BYTES * nInst);

    size_t rs = 0;
    if (!ReadFile("./input/dz.bin", rs, dz, DZ_BYTES * nInst) || rs != DZ_BYTES * nInst) {
        return 1;
    }
    if (!ReadFile("./input/roots.bin", rs, roots, ROOT_BYTES) || rs != ROOT_BYTES) {
        return 2;
    }
    if (!ReadFile("./input/indices.bin", rs, map, MAP_BYTES) || rs != MAP_BYTES) {
        return 3;
    }
    if (!ReadFile("./input/inv_roots.bin", rs, invRoots, ROOT_BYTES) || rs != ROOT_BYTES) {
        return 4;
    }
    if (!ReadFile("./input/inv_indices.bin", rs, invMap, MAP_BYTES) || rs != MAP_BYTES) {
        return 5;
    }
    if (!ReadFile("./input/gammas.bin", rs, gamma, GAMMA_BYTES) || rs != GAMMA_BYTES) {
        return 6;
    }

    ICPU_RUN_KF(aiv_kem_keygen, blockDim, dz, roots, map, invRoots, invMap, gamma, ahat, s, e, shat,
                ehat, that, ek, dk, nInst);

    if (!WriteFile("./output/ek_kem.bin", ek, EK_BYTES * nInst)) {
        return 7;
    }
    if (!WriteFile("./output/dk_kem.bin", dk, DK_BYTES * nInst)) {
        return 8;
    }
    AscendC::GmFree((void *)dz);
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
    const char *devEnv = std::getenv("ASCEND_DEVICE_ID");
    if (devEnv != nullptr && devEnv[0] != '\0') {
        deviceId = static_cast<int32_t>(std::atoi(devEnv));
    }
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

    uint8_t *hdz = nullptr, *hroots = nullptr, *hmap = nullptr, *hinvR = nullptr, *hinvM = nullptr;
    uint8_t *hgamma = nullptr, *hek = nullptr, *hdk = nullptr;
    uint8_t *ddz = nullptr, *droots = nullptr, *dmap = nullptr, *dinvR = nullptr, *dinvM = nullptr;
    uint8_t *dgamma = nullptr, *dahat = nullptr, *ds = nullptr, *de = nullptr;
    uint8_t *dshat = nullptr, *dehat = nullptr, *dthat = nullptr, *dek = nullptr, *ddk = nullptr;

    hostAlloc(DZ_BYTES * nInst, &hdz);
    hostAlloc(ROOT_BYTES, &hroots);
    hostAlloc(MAP_BYTES, &hmap);
    hostAlloc(ROOT_BYTES, &hinvR);
    hostAlloc(MAP_BYTES, &hinvM);
    hostAlloc(GAMMA_BYTES, &hgamma);
    hostAlloc(EK_BYTES * nInst, &hek);
    hostAlloc(DK_BYTES * nInst, &hdk);

    devAlloc(DZ_BYTES * nInst, &ddz);
    devAlloc(ROOT_BYTES, &droots);
    devAlloc(MAP_BYTES, &dmap);
    devAlloc(ROOT_BYTES, &dinvR);
    devAlloc(MAP_BYTES, &dinvM);
    devAlloc(GAMMA_BYTES, &dgamma);
    devAlloc(AHAT_BYTES * nInst, &dahat);
    devAlloc(S_BYTES * nInst, &ds);
    devAlloc(S_BYTES * nInst, &de);
    devAlloc(S_BYTES * nInst, &dshat);
    devAlloc(S_BYTES * nInst, &dehat);
    devAlloc(S_BYTES * nInst, &dthat);
    devAlloc(EK_BYTES * nInst, &dek);
    devAlloc(DK_BYTES * nInst, &ddk);

    size_t rs = 0;
    if (!ReadFile("./input/dz.bin", rs, hdz, DZ_BYTES * nInst) || rs != DZ_BYTES * nInst) {
        return 1;
    }
    if (!ReadFile("./input/roots.bin", rs, hroots, ROOT_BYTES) || rs != ROOT_BYTES) {
        return 2;
    }
    if (!ReadFile("./input/indices.bin", rs, hmap, MAP_BYTES) || rs != MAP_BYTES) {
        return 3;
    }
    if (!ReadFile("./input/inv_roots.bin", rs, hinvR, ROOT_BYTES) || rs != ROOT_BYTES) {
        return 4;
    }
    if (!ReadFile("./input/inv_indices.bin", rs, hinvM, MAP_BYTES) || rs != MAP_BYTES) {
        return 5;
    }
    if (!ReadFile("./input/gammas.bin", rs, hgamma, GAMMA_BYTES) || rs != GAMMA_BYTES) {
        return 6;
    }

    CHECK_ACL(aclrtMemcpy(ddz, DZ_BYTES * nInst, hdz, DZ_BYTES * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(droots, ROOT_BYTES, hroots, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dmap, MAP_BYTES, hmap, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvR, ROOT_BYTES, hinvR, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvM, MAP_BYTES, hinvM, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dgamma, GAMMA_BYTES, hgamma, GAMMA_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));

    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(aiv_kem_keygen)
    (blockDim, stream, ddz, droots, dmap, dinvR, dinvM, dgamma, dahat, ds, de, dshat, dehat, dthat,
     dek, ddk, nInst);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(hek, EK_BYTES * nInst, dek, EK_BYTES * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(hdk, DK_BYTES * nInst, ddk, DK_BYTES * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    if (!WriteFile("./output/ek_kem.bin", hek, EK_BYTES * nInst)) {
        return 7;
    }
    if (!WriteFile("./output/dk_kem.bin", hdk, DK_BYTES * nInst)) {
        return 8;
    }

    CHECK_ACL(aclrtFree(ddz));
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
    CHECK_ACL(aclrtFreeHost(hdz));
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
