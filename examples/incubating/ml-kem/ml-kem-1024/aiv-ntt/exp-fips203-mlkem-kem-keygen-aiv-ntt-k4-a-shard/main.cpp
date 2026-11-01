/**
 * @file main.cpp
 * @brief ML-KEM-1024 KeyGen · 多核单用例 SampleNTT 分片 Host。
 *
 * KEM_KEYGEN_A_SHARD=1 → Prep → AShard(N) → Body；MULTI_INST=N 为分片核数（单槽）。
 * 关闭时同 stable：每 AIV 一份完整 KeyGen。
 */
#include "data_utils.h"
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <cstdio>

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
                               GM_ADDR ekGm, GM_ADDR dkGm, GM_ADDR metaGm, uint32_t nCores,
                               uint32_t phase);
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
constexpr size_t META_BYTES = 128;
constexpr uint32_t kPhaseFull = 0u;
constexpr uint32_t kPhasePrep = 1u;
constexpr uint32_t kPhaseAShard = 2u;
constexpr uint32_t kPhaseBody = 3u;
constexpr uint32_t kPhaseCbdShard = 4u;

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
void Launch(uint32_t blockDim, uint8_t *dz, uint8_t *roots, uint8_t *map, uint8_t *invR, uint8_t *invM,
            uint8_t *gamma, uint8_t *ahat, uint8_t *s, uint8_t *e, uint8_t *shat, uint8_t *ehat,
            uint8_t *that, uint8_t *ek, uint8_t *dk, uint8_t *meta, uint32_t nCores, uint32_t phase)
{
    ICPU_RUN_KF(aiv_kem_keygen, blockDim, dz, roots, map, invR, invM, gamma, ahat, s, e, shat, ehat,
                that, ek, dk, meta, nCores, phase);
}
#else
void Launch(uint32_t blockDim, uint8_t *dz, uint8_t *roots, uint8_t *map, uint8_t *invR, uint8_t *invM,
            uint8_t *gamma, uint8_t *ahat, uint8_t *s, uint8_t *e, uint8_t *shat, uint8_t *ehat,
            uint8_t *that, uint8_t *ek, uint8_t *dk, uint8_t *meta, uint32_t nCores, uint32_t phase,
            aclrtStream stream)
{
    ACLRT_LAUNCH_KERNEL(aiv_kem_keygen)
    (blockDim, stream, dz, roots, map, invR, invM, gamma, ahat, s, e, shat, ehat, that, ek, dk, meta,
     nCores, phase);
    CHECK_ACL(aclrtSynchronizeStream(stream));
}
#endif
}  // namespace

int32_t main()
{
    const bool aShard = FlagOn("KEM_KEYGEN_A_SHARD");
    const bool cbdShard = FlagOn("KEM_KEYGEN_CBD_SHARD");
    const uint32_t nInst = ParseU32("MULTI_INST", 1u, 1u, 64u);
    if (cbdShard && !aShard) {
        std::printf("[FATAL] KEM_KEYGEN_CBD_SHARD requires KEM_KEYGEN_A_SHARD\n");
        return 2;
    }
    const uint32_t nSlots = aShard ? 1u : nInst;
    const uint32_t nCores = nInst;
    std::printf("[KEM_KEYGEN_A_SHARD] %u\n", aShard ? 1u : 0u);
    std::printf("[KEM_KEYGEN_CBD_SHARD] %u\n", cbdShard ? 1u : 0u);
    std::printf("[MULTI_INST] N=%u slots=%u\n", nInst, nSlots);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    auto alloc = [](size_t n) -> uint8_t * {
        size_t sz = n > 1024 ? n : 1024;
        uint8_t *p = (uint8_t *)AscendC::GmAlloc(sz);
        std::memset(p, 0, sz);
        return p;
    };
    uint8_t *dz = alloc(DZ_BYTES * nSlots);
    uint8_t *roots = alloc(ROOT_BYTES);
    uint8_t *map = alloc(MAP_BYTES);
    uint8_t *invRoots = alloc(ROOT_BYTES);
    uint8_t *invMap = alloc(MAP_BYTES);
    uint8_t *gamma = alloc(GAMMA_BYTES);
    uint8_t *ahat = alloc(AHAT_BYTES * nSlots);
    uint8_t *s = alloc(S_BYTES * nSlots);
    uint8_t *e = alloc(S_BYTES * nSlots);
    uint8_t *shat = alloc(S_BYTES * nSlots);
    uint8_t *ehat = alloc(S_BYTES * nSlots);
    uint8_t *that = alloc(S_BYTES * nSlots);
    uint8_t *ek = alloc(EK_BYTES * nSlots);
    uint8_t *dk = alloc(DK_BYTES * nSlots);
    uint8_t *meta = alloc(META_BYTES * nSlots);
    size_t rs = 0;
    if (!ReadFile("./input/dz.bin", rs, dz, DZ_BYTES * nSlots) || rs != DZ_BYTES * nSlots) return 1;
    if (!ReadFile("./input/roots.bin", rs, roots, ROOT_BYTES) || rs != ROOT_BYTES) return 2;
    if (!ReadFile("./input/indices.bin", rs, map, MAP_BYTES) || rs != MAP_BYTES) return 3;
    if (!ReadFile("./input/inv_roots.bin", rs, invRoots, ROOT_BYTES) || rs != ROOT_BYTES) return 4;
    if (!ReadFile("./input/inv_indices.bin", rs, invMap, MAP_BYTES) || rs != MAP_BYTES) return 5;
    if (!ReadFile("./input/gammas.bin", rs, gamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 6;
    if (aShard) {
        Launch(1, dz, roots, map, invRoots, invMap, gamma, ahat, s, e, shat, ehat, that, ek, dk, meta,
               nCores, kPhasePrep);
        Launch(nCores, dz, roots, map, invRoots, invMap, gamma, ahat, s, e, shat, ehat, that, ek, dk,
               meta, nCores, kPhaseAShard);
        if (cbdShard) {
            Launch(nCores, dz, roots, map, invRoots, invMap, gamma, ahat, s, e, shat, ehat, that, ek, dk,
                   meta, nCores, kPhaseCbdShard);
        }
        Launch(1, dz, roots, map, invRoots, invMap, gamma, ahat, s, e, shat, ehat, that, ek, dk, meta,
               nCores, kPhaseBody);
        std::printf("[main] A_SHARD multi-launch OK (cpu) nCores=%u cbd=%u\n", nCores, cbdShard ? 1u : 0u);
    } else {
        Launch(nCores, dz, roots, map, invRoots, invMap, gamma, ahat, s, e, shat, ehat, that, ek, dk,
               meta, nCores, kPhaseFull);
    }
    if (!WriteFile("./output/ek_kem.bin", ek, EK_BYTES * nSlots)) return 7;
    if (!WriteFile("./output/dk_kem.bin", dk, DK_BYTES * nSlots)) return 8;
    AscendC::GmFree((void *)dz); AscendC::GmFree((void *)roots); AscendC::GmFree((void *)map);
    AscendC::GmFree((void *)invRoots); AscendC::GmFree((void *)invMap); AscendC::GmFree((void *)gamma);
    AscendC::GmFree((void *)ahat); AscendC::GmFree((void *)s); AscendC::GmFree((void *)e);
    AscendC::GmFree((void *)shat); AscendC::GmFree((void *)ehat); AscendC::GmFree((void *)that);
    AscendC::GmFree((void *)ek); AscendC::GmFree((void *)dk); AscendC::GmFree((void *)meta);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));
    auto hostAlloc = [](size_t n, uint8_t **p) { CHECK_ACL(aclrtMallocHost((void **)p, n)); std::memset(*p, 0, n); };
    auto devAlloc = [](size_t n, uint8_t **p) { CHECK_ACL(aclrtMalloc((void **)p, n, ACL_MEM_MALLOC_HUGE_FIRST)); };
    uint8_t *hdz=nullptr,*hroots=nullptr,*hmap=nullptr,*hinvR=nullptr,*hinvM=nullptr,*hgamma=nullptr;
    uint8_t *hahat=nullptr,*hs=nullptr,*he=nullptr,*hshat=nullptr,*hehat=nullptr,*hthat=nullptr;
    uint8_t *hek=nullptr,*hdk=nullptr,*hmeta=nullptr;
    uint8_t *ddz=nullptr,*droots=nullptr,*dmap=nullptr,*dinvR=nullptr,*dinvM=nullptr,*dgamma=nullptr;
    uint8_t *dahat=nullptr,*ds=nullptr,*de=nullptr,*dshat=nullptr,*dehat=nullptr,*dthat=nullptr;
    uint8_t *dek=nullptr,*ddk=nullptr,*dmeta=nullptr;
    hostAlloc(DZ_BYTES * nSlots, &hdz);
    hostAlloc(ROOT_BYTES, &hroots); hostAlloc(MAP_BYTES, &hmap);
    hostAlloc(ROOT_BYTES, &hinvR); hostAlloc(MAP_BYTES, &hinvM); hostAlloc(GAMMA_BYTES, &hgamma);
    hostAlloc(AHAT_BYTES * nSlots, &hahat); hostAlloc(S_BYTES * nSlots, &hs); hostAlloc(S_BYTES * nSlots, &he);
    hostAlloc(S_BYTES * nSlots, &hshat); hostAlloc(S_BYTES * nSlots, &hehat); hostAlloc(S_BYTES * nSlots, &hthat);
    hostAlloc(EK_BYTES * nSlots, &hek); hostAlloc(DK_BYTES * nSlots, &hdk); hostAlloc(META_BYTES * nSlots, &hmeta);
    size_t rs = 0;
    if (!ReadFile("./input/dz.bin", rs, hdz, DZ_BYTES * nSlots) || rs != DZ_BYTES * nSlots) return 1;
    if (!ReadFile("./input/roots.bin", rs, hroots, ROOT_BYTES) || rs != ROOT_BYTES) return 2;
    if (!ReadFile("./input/indices.bin", rs, hmap, MAP_BYTES) || rs != MAP_BYTES) return 3;
    if (!ReadFile("./input/inv_roots.bin", rs, hinvR, ROOT_BYTES) || rs != ROOT_BYTES) return 4;
    if (!ReadFile("./input/inv_indices.bin", rs, hinvM, MAP_BYTES) || rs != MAP_BYTES) return 5;
    if (!ReadFile("./input/gammas.bin", rs, hgamma, GAMMA_BYTES) || rs != GAMMA_BYTES) return 6;
    devAlloc(DZ_BYTES * nSlots, &ddz); devAlloc(ROOT_BYTES, &droots); devAlloc(MAP_BYTES, &dmap);
    devAlloc(ROOT_BYTES, &dinvR); devAlloc(MAP_BYTES, &dinvM); devAlloc(GAMMA_BYTES, &dgamma);
    devAlloc(AHAT_BYTES * nSlots, &dahat); devAlloc(S_BYTES * nSlots, &ds); devAlloc(S_BYTES * nSlots, &de);
    devAlloc(S_BYTES * nSlots, &dshat); devAlloc(S_BYTES * nSlots, &dehat); devAlloc(S_BYTES * nSlots, &dthat);
    devAlloc(EK_BYTES * nSlots, &dek); devAlloc(DK_BYTES * nSlots, &ddk); devAlloc(META_BYTES * nSlots, &dmeta);
    CHECK_ACL(aclrtMemcpy(ddz, DZ_BYTES * nSlots, hdz, DZ_BYTES * nSlots, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(droots, ROOT_BYTES, hroots, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dmap, MAP_BYTES, hmap, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvR, ROOT_BYTES, hinvR, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvM, MAP_BYTES, hinvM, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dgamma, GAMMA_BYTES, hgamma, GAMMA_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    uint32_t launches = 0u, syncs = 0u;
    const auto tIo0 = std::chrono::steady_clock::now();
    if (aShard) {
        Launch(1, ddz, droots, dmap, dinvR, dinvM, dgamma, dahat, ds, de, dshat, dehat, dthat, dek, ddk,
               dmeta, nCores, kPhasePrep, stream); launches++; syncs++;
        Launch(nCores, ddz, droots, dmap, dinvR, dinvM, dgamma, dahat, ds, de, dshat, dehat, dthat, dek,
               ddk, dmeta, nCores, kPhaseAShard, stream); launches++; syncs++;
        if (cbdShard) {
            Launch(nCores, ddz, droots, dmap, dinvR, dinvM, dgamma, dahat, ds, de, dshat, dehat, dthat, dek,
                   ddk, dmeta, nCores, kPhaseCbdShard, stream); launches++; syncs++;
        }
        Launch(1, ddz, droots, dmap, dinvR, dinvM, dgamma, dahat, ds, de, dshat, dehat, dthat, dek, ddk,
               dmeta, nCores, kPhaseBody, stream); launches++; syncs++;
        std::printf("[main] A_SHARD multi-launch OK (sim/npu) nCores=%u cbd=%u\n", nCores,
                    cbdShard ? 1u : 0u);
    } else {
        Launch(nCores, ddz, droots, dmap, dinvR, dinvM, dgamma, dahat, ds, de, dshat, dehat, dthat, dek,
               ddk, dmeta, nCores, kPhaseFull, stream); launches++; syncs++;
    }
        const auto tPipe1 = std::chrono::steady_clock::now();
    CHECK_ACL(aclrtMemcpy(hek, EK_BYTES * nSlots, dek, EK_BYTES * nSlots, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(hdk, DK_BYTES * nSlots, ddk, DK_BYTES * nSlots, ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs = std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), launches, syncs, aShard ? 1u : 0u, 0u, 0u, nCores);
    const auto tpipeUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tPipe1 - tIo0).count();
    std::printf("[T_pipe] us=%lld /* 首段编排→设备结果就绪；含中途调度；不含构图/最终D2H */\n",
                static_cast<long long>(tpipeUs));
    if (!WriteFile("./output/ek_kem.bin", hek, EK_BYTES * nSlots)) return 7;
    if (!WriteFile("./output/dk_kem.bin", hdk, DK_BYTES * nSlots)) return 8;
    CHECK_ACL(aclrtFree(ddz)); CHECK_ACL(aclrtFree(droots)); CHECK_ACL(aclrtFree(dmap));
    CHECK_ACL(aclrtFree(dinvR)); CHECK_ACL(aclrtFree(dinvM)); CHECK_ACL(aclrtFree(dgamma));
    CHECK_ACL(aclrtFree(dahat)); CHECK_ACL(aclrtFree(ds)); CHECK_ACL(aclrtFree(de));
    CHECK_ACL(aclrtFree(dshat)); CHECK_ACL(aclrtFree(dehat)); CHECK_ACL(aclrtFree(dthat));
    CHECK_ACL(aclrtFree(dek)); CHECK_ACL(aclrtFree(ddk)); CHECK_ACL(aclrtFree(dmeta));
    CHECK_ACL(aclrtFreeHost(hdz)); CHECK_ACL(aclrtFreeHost(hroots)); CHECK_ACL(aclrtFreeHost(hmap));
    CHECK_ACL(aclrtFreeHost(hinvR)); CHECK_ACL(aclrtFreeHost(hinvM)); CHECK_ACL(aclrtFreeHost(hgamma));
    CHECK_ACL(aclrtFreeHost(hahat)); CHECK_ACL(aclrtFreeHost(hs)); CHECK_ACL(aclrtFreeHost(he));
    CHECK_ACL(aclrtFreeHost(hshat)); CHECK_ACL(aclrtFreeHost(hehat)); CHECK_ACL(aclrtFreeHost(hthat));
    CHECK_ACL(aclrtFreeHost(hek)); CHECK_ACL(aclrtFreeHost(hdk)); CHECK_ACL(aclrtFreeHost(hmeta));
    CHECK_ACL(aclrtDestroyStream(stream)); CHECK_ACL(aclrtResetDevice(deviceId)); CHECK_ACL(aclFinalize());
#endif
    return 0;
}
