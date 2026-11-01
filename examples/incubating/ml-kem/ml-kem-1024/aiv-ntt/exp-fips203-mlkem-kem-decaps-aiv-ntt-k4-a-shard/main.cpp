/**
 * @file main.cpp
 * @brief ML-KEM-1024 Decaps · 多核单用例 SampleNTT 分片 Host。
 *
 * KEM_DECAPS_A_SHARD=1 → Prep → AShard(N) → Body；MULTI_INST=N 为分片核数（单槽）。
 * 关闭时同 stable：每 AIV 一份完整 Decaps。
 */
#include "data_utils.h"
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <cstdio>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_decaps.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_decaps(GM_ADDR dkKemGm, GM_ADDR cGm, GM_ADDR rootsGm, GM_ADDR mapGm,
                           GM_ADDR invRootsGm, GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR sHatGm,
                           GM_ADDR uGm, GM_ADDR vGm, GM_ADDR uHatGm, GM_ADDR wHatGm, GM_ADDR wGm,
                           GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm, GM_ADDR aHatGm, GM_ADDR tHatGm,
                           GM_ADDR yHatGm, GM_ADDR cPrimeGm, GM_ADDR kGm, GM_ADDR metaGm,
                           uint32_t nCores, uint32_t phase);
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
constexpr size_t META_BYTES = 64;
constexpr uint32_t kPhaseFull = 0u;
constexpr uint32_t kPhasePrep = 1u;
constexpr uint32_t kPhaseAShard = 2u;
constexpr uint32_t kPhaseBody = 3u;

uint32_t ParseU32(const char *name, uint32_t def, uint32_t lo, uint32_t hi)
{
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') return def;
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || *end != '\0' || v < lo || v > hi) {
        std::printf("[FATAL] %s invalid: %s\n", name, e);
        std::exit(2);
    }
    return static_cast<uint32_t>(v);
}
bool FlagOn(const char *name)
{
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') return false;
    return std::strcmp(e, "1") == 0 || std::strcmp(e, "true") == 0 || std::strcmp(e, "ON") == 0 ||
           std::strcmp(e, "on") == 0;
}
#ifdef ASCENDC_CPU_DEBUG
void Launch(uint32_t blockDim, uint8_t *dk, uint8_t *c, uint8_t *roots, uint8_t *map, uint8_t *invR,
            uint8_t *invM, uint8_t *gamma, uint8_t *shat, uint8_t *u, uint8_t *v, uint8_t *uhat,
            uint8_t *what, uint8_t *w, uint8_t *y, uint8_t *e1, uint8_t *e2, uint8_t *ahat,
            uint8_t *that, uint8_t *yhat, uint8_t *cprime, uint8_t *kout, uint8_t *meta,
            uint32_t nCores, uint32_t phase)
{
    ICPU_RUN_KF(aiv_decaps, blockDim, dk, c, roots, map, invR, invM, gamma, shat, u, v, uhat, what,
                w, y, e1, e2, ahat, that, yhat, cprime, kout, meta, nCores, phase);
}
#else
void Launch(uint32_t blockDim, uint8_t *dk, uint8_t *c, uint8_t *roots, uint8_t *map, uint8_t *invR,
            uint8_t *invM, uint8_t *gamma, uint8_t *shat, uint8_t *u, uint8_t *v, uint8_t *uhat,
            uint8_t *what, uint8_t *w, uint8_t *y, uint8_t *e1, uint8_t *e2, uint8_t *ahat,
            uint8_t *that, uint8_t *yhat, uint8_t *cprime, uint8_t *kout, uint8_t *meta,
            uint32_t nCores, uint32_t phase, aclrtStream stream)
{
    ACLRT_LAUNCH_KERNEL(aiv_decaps)
    (blockDim, stream, dk, c, roots, map, invR, invM, gamma, shat, u, v, uhat, what, w, y, e1, e2,
     ahat, that, yhat, cprime, kout, meta, nCores, phase);
    CHECK_ACL(aclrtSynchronizeStream(stream));
}
#endif
}  // namespace

int32_t main()
{
    const bool aShard = FlagOn("KEM_DECAPS_A_SHARD");
    const uint32_t nInst = ParseU32("MULTI_INST", 1u, 1u, 64u);
    const uint32_t nSlots = aShard ? 1u : nInst;
    const uint32_t nCores = nInst;
    std::printf("[KEM_DECAPS_A_SHARD] %u\n", aShard ? 1u : 0u);
    std::printf("[MULTI_INST] N=%u slots=%u\n", nInst, nSlots);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    auto alloc = [](size_t n) -> uint8_t * {
        size_t sz = n > 1024 ? n : 1024;
        uint8_t *p = (uint8_t *)AscendC::GmAlloc(sz);
        std::memset(p, 0, sz);
        return p;
    };
    uint8_t *dk = alloc(DK_BYTES * nSlots);
    uint8_t *c = alloc(C_BYTES * nSlots);
    uint8_t *roots = alloc(ROOT_BYTES);
    uint8_t *map = alloc(MAP_BYTES);
    uint8_t *invRoots = alloc(ROOT_BYTES);
    uint8_t *invMap = alloc(MAP_BYTES);
    uint8_t *gamma = alloc(GAMMA_BYTES);
    uint8_t *shat = alloc(S_BYTES * nSlots);
    uint8_t *u = alloc(S_BYTES * nSlots);
    uint8_t *v = alloc(POLY * nSlots);
    uint8_t *uhat = alloc(S_BYTES * nSlots);
    uint8_t *what = alloc(POLY * nSlots);
    uint8_t *w = alloc(POLY * nSlots);
    uint8_t *y = alloc(S_BYTES * nSlots);
    uint8_t *e1 = alloc(S_BYTES * nSlots);
    uint8_t *e2 = alloc(POLY * nSlots);
    uint8_t *ahat = alloc(AHAT_BYTES * nSlots);
    uint8_t *that = alloc(S_BYTES * nSlots);
    uint8_t *yhat = alloc(S_BYTES * nSlots);
    uint8_t *cprime = alloc(C_BYTES * nSlots);
    uint8_t *kout = alloc(K_BYTES * nSlots);
    uint8_t *meta = alloc(META_BYTES * nSlots);

    size_t rs = 0;
    if (!ReadFile("./input/dk_kem.bin", rs, dk, DK_BYTES * nSlots) || rs != DK_BYTES * nSlots) return 1;
    if (!ReadFile("./input/c.bin", rs, c, C_BYTES * nSlots) || rs != C_BYTES * nSlots) return 2;
    if (!ReadFile("./input/roots.bin", rs, roots, ROOT_BYTES) || rs != ROOT_BYTES) return 3;
    if (!ReadFile("./input/indices.bin", rs, map, MAP_BYTES) || rs != MAP_BYTES) return 4;
    if (!ReadFile("./input/inv_roots.bin", rs, invRoots, ROOT_BYTES) || rs != ROOT_BYTES) return 5;
    if (!ReadFile("./input/inv_indices.bin", rs, invMap, MAP_BYTES) || rs != MAP_BYTES) return 6;
    if (!ReadFile("./input/gammas.bin", rs, gamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 7;

    if (aShard) {
        Launch(1, dk, c, roots, map, invRoots, invMap, gamma, shat, u, v, uhat, what, w, y, e1, e2,
               ahat, that, yhat, cprime, kout, meta, nCores, kPhasePrep);
        Launch(nCores, dk, c, roots, map, invRoots, invMap, gamma, shat, u, v, uhat, what, w, y, e1,
               e2, ahat, that, yhat, cprime, kout, meta, nCores, kPhaseAShard);
        Launch(1, dk, c, roots, map, invRoots, invMap, gamma, shat, u, v, uhat, what, w, y, e1, e2,
               ahat, that, yhat, cprime, kout, meta, nCores, kPhaseBody);
        std::printf("[main] A_SHARD multi-launch OK (cpu) nCores=%u\n", nCores);
    } else {
        Launch(nCores, dk, c, roots, map, invRoots, invMap, gamma, shat, u, v, uhat, what, w, y, e1,
               e2, ahat, that, yhat, cprime, kout, meta, nCores, kPhaseFull);
    }

    if (!WriteFile("./output/K.bin", kout, K_BYTES * nSlots)) return 8;
    AscendC::GmFree((void *)dk); AscendC::GmFree((void *)c); AscendC::GmFree((void *)roots);
    AscendC::GmFree((void *)map); AscendC::GmFree((void *)invRoots); AscendC::GmFree((void *)invMap);
    AscendC::GmFree((void *)gamma); AscendC::GmFree((void *)shat); AscendC::GmFree((void *)u);
    AscendC::GmFree((void *)v); AscendC::GmFree((void *)uhat); AscendC::GmFree((void *)what);
    AscendC::GmFree((void *)w); AscendC::GmFree((void *)y); AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2); AscendC::GmFree((void *)ahat); AscendC::GmFree((void *)that);
    AscendC::GmFree((void *)yhat); AscendC::GmFree((void *)cprime); AscendC::GmFree((void *)kout);
    AscendC::GmFree((void *)meta);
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

    uint8_t *hdk=nullptr,*hc=nullptr,*hroots=nullptr,*hmap=nullptr,*hinvR=nullptr,*hinvM=nullptr;
    uint8_t *hgamma=nullptr,*hk=nullptr,*hmeta=nullptr;
    uint8_t *ddk=nullptr,*dc=nullptr,*droots=nullptr,*dmap=nullptr,*dinvR=nullptr,*dinvM=nullptr;
    uint8_t *dgamma=nullptr,*dshat=nullptr,*du=nullptr,*dv=nullptr,*duhat=nullptr,*dwhat=nullptr;
    uint8_t *dw=nullptr,*dy=nullptr,*de1=nullptr,*de2=nullptr,*dahat=nullptr,*dthat=nullptr;
    uint8_t *dyhat=nullptr,*dcprime=nullptr,*dk=nullptr,*dmeta=nullptr;

    hostAlloc(DK_BYTES * nSlots, &hdk); hostAlloc(C_BYTES * nSlots, &hc);
    hostAlloc(ROOT_BYTES, &hroots); hostAlloc(MAP_BYTES, &hmap); hostAlloc(ROOT_BYTES, &hinvR);
    hostAlloc(MAP_BYTES, &hinvM); hostAlloc(GAMMA_BYTES, &hgamma); hostAlloc(K_BYTES * nSlots, &hk);
    hostAlloc(META_BYTES * nSlots, &hmeta);

    size_t rs = 0;
    if (!ReadFile("./input/dk_kem.bin", rs, hdk, DK_BYTES * nSlots) || rs != DK_BYTES * nSlots) return 1;
    if (!ReadFile("./input/c.bin", rs, hc, C_BYTES * nSlots) || rs != C_BYTES * nSlots) return 2;
    if (!ReadFile("./input/roots.bin", rs, hroots, ROOT_BYTES) || rs != ROOT_BYTES) return 3;
    if (!ReadFile("./input/indices.bin", rs, hmap, MAP_BYTES) || rs != MAP_BYTES) return 4;
    if (!ReadFile("./input/inv_roots.bin", rs, hinvR, ROOT_BYTES) || rs != ROOT_BYTES) return 5;
    if (!ReadFile("./input/inv_indices.bin", rs, hinvM, MAP_BYTES) || rs != MAP_BYTES) return 6;
    if (!ReadFile("./input/gammas.bin", rs, hgamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 7;

    devAlloc(DK_BYTES * nSlots, &ddk); devAlloc(C_BYTES * nSlots, &dc);
    devAlloc(ROOT_BYTES, &droots); devAlloc(MAP_BYTES, &dmap); devAlloc(ROOT_BYTES, &dinvR);
    devAlloc(MAP_BYTES, &dinvM); devAlloc(GAMMA_BYTES, &dgamma);
    devAlloc(S_BYTES * nSlots, &dshat); devAlloc(S_BYTES * nSlots, &du); devAlloc(POLY * nSlots, &dv);
    devAlloc(S_BYTES * nSlots, &duhat); devAlloc(POLY * nSlots, &dwhat); devAlloc(POLY * nSlots, &dw);
    devAlloc(S_BYTES * nSlots, &dy); devAlloc(S_BYTES * nSlots, &de1); devAlloc(POLY * nSlots, &de2);
    devAlloc(AHAT_BYTES * nSlots, &dahat); devAlloc(S_BYTES * nSlots, &dthat);
    devAlloc(S_BYTES * nSlots, &dyhat); devAlloc(C_BYTES * nSlots, &dcprime);
    devAlloc(K_BYTES * nSlots, &dk); devAlloc(META_BYTES * nSlots, &dmeta);

    CHECK_ACL(aclrtMemcpy(ddk, DK_BYTES * nSlots, hdk, DK_BYTES * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dc, C_BYTES * nSlots, hc, C_BYTES * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(droots, ROOT_BYTES, hroots, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dmap, MAP_BYTES, hmap, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvR, ROOT_BYTES, hinvR, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvM, MAP_BYTES, hinvM, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dgamma, GAMMA_BYTES, hgamma, GAMMA_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));

    uint32_t launches = 0u, syncs = 0u;
    const auto tIo0 = std::chrono::steady_clock::now();
    if (aShard) {
        Launch(1, ddk, dc, droots, dmap, dinvR, dinvM, dgamma, dshat, du, dv, duhat, dwhat, dw, dy,
               de1, de2, dahat, dthat, dyhat, dcprime, dk, dmeta, nCores, kPhasePrep, stream);
        launches++; syncs++;
        Launch(nCores, ddk, dc, droots, dmap, dinvR, dinvM, dgamma, dshat, du, dv, duhat, dwhat, dw,
               dy, de1, de2, dahat, dthat, dyhat, dcprime, dk, dmeta, nCores, kPhaseAShard, stream);
        launches++; syncs++;
        Launch(1, ddk, dc, droots, dmap, dinvR, dinvM, dgamma, dshat, du, dv, duhat, dwhat, dw, dy,
               de1, de2, dahat, dthat, dyhat, dcprime, dk, dmeta, nCores, kPhaseBody, stream);
        launches++; syncs++;
        std::printf("[main] A_SHARD multi-launch OK (sim/npu) nCores=%u\n", nCores);
    } else {
        Launch(nCores, ddk, dc, droots, dmap, dinvR, dinvM, dgamma, dshat, du, dv, duhat, dwhat, dw,
               dy, de1, de2, dahat, dthat, dyhat, dcprime, dk, dmeta, nCores, kPhaseFull, stream);
        launches++; syncs++;
    }
        const auto tPipe1 = std::chrono::steady_clock::now();
    CHECK_ACL(aclrtMemcpy(hk, K_BYTES * nSlots, dk, K_BYTES * nSlots, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs = std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), launches, syncs, aShard ? 1u : 0u, 0u, 0u, nCores);
    const auto tpipeUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tPipe1 - tIo0).count();
    std::printf("[T_pipe] us=%lld /* 首段编排→设备结果就绪；含中途调度；不含构图/最终D2H */\n",
                static_cast<long long>(tpipeUs));
    if (!WriteFile("./output/K.bin", hk, K_BYTES * nSlots)) return 8;

    CHECK_ACL(aclrtFree(ddk)); CHECK_ACL(aclrtFree(dc)); CHECK_ACL(aclrtFree(droots));
    CHECK_ACL(aclrtFree(dmap)); CHECK_ACL(aclrtFree(dinvR)); CHECK_ACL(aclrtFree(dinvM));
    CHECK_ACL(aclrtFree(dgamma)); CHECK_ACL(aclrtFree(dshat)); CHECK_ACL(aclrtFree(du));
    CHECK_ACL(aclrtFree(dv)); CHECK_ACL(aclrtFree(duhat)); CHECK_ACL(aclrtFree(dwhat));
    CHECK_ACL(aclrtFree(dw)); CHECK_ACL(aclrtFree(dy)); CHECK_ACL(aclrtFree(de1));
    CHECK_ACL(aclrtFree(de2)); CHECK_ACL(aclrtFree(dahat)); CHECK_ACL(aclrtFree(dthat));
    CHECK_ACL(aclrtFree(dyhat)); CHECK_ACL(aclrtFree(dcprime)); CHECK_ACL(aclrtFree(dk));
    CHECK_ACL(aclrtFree(dmeta));
    CHECK_ACL(aclrtFreeHost(hdk)); CHECK_ACL(aclrtFreeHost(hc)); CHECK_ACL(aclrtFreeHost(hroots));
    CHECK_ACL(aclrtFreeHost(hmap)); CHECK_ACL(aclrtFreeHost(hinvR)); CHECK_ACL(aclrtFreeHost(hinvM));
    CHECK_ACL(aclrtFreeHost(hgamma)); CHECK_ACL(aclrtFreeHost(hk)); CHECK_ACL(aclrtFreeHost(hmeta));
    CHECK_ACL(aclrtDestroyStream(stream)); CHECK_ACL(aclrtResetDevice(deviceId)); CHECK_ACL(aclFinalize());
#endif
    return 0;
}
