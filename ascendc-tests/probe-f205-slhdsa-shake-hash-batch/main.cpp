/*
 * @file main.cpp
 * @brief Host：E1 Bridge 探针 — 读 meta → 下发 slh_hash_batch → 回收 reserved2。
 */
#include "data_utils.h"
#include "shake_general_tiling_data.h"
#include "tiling_host.hpp"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>

#if defined(SLH_PROBE_BRIDGE_PROCESS) || defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_WOTS_SHARD_PK) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD) || defined(SLH_PROBE_WOTS_XMSS_AUTH_SHARD)
#include "slh_bridge_multicore_layout.hpp"
#endif

#ifndef __CCE_KT_TEST__
#include "acl/acl.h"
extern "C" void slh_hash_batch_do(uint32_t coreDim, void *l2ctrl, void *stream, uint8_t *tiling);
#else
#include "tikicpulib.h"
extern "C" __global__ __aicore__ void slh_hash_batch(GM_ADDR tiling);
#endif

struct CaseMeta {
    uint32_t batch;
    uint32_t maxMsgLen;
    uint32_t outLen;
};

#if defined(SLH_PROBE_WOTS_SHARD_PK)
/* pass 槽 + 35×32B chain 槽 + 软 SyncAll GM 旗区 */
constexpr size_t kTilingBytes = SlhBridgeMultiCore::kWotsShardPkTilingBytes;
#elif defined(SLH_PROBE_BRIDGE_PROCESS) || defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_FORS_SHARD) || defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || \
    defined(SLH_PROBE_WOTS_HT_D_SHARD) || defined(SLH_PROBE_WOTS_XMSS_AUTH_SHARD)
constexpr size_t kTilingBytes = SlhBridgeMultiCore::kTilingBytes;
#else
constexpr size_t kTilingBytes = sizeof(ShakeGeneralTilingData);
#endif

#if defined(SLH_PROBE_BRIDGE_PROCESS) || defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_WOTS_SHARD_PK) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD) || defined(SLH_PROBE_WOTS_XMSS_AUTH_SHARD)
/** 从 32B/核 pass 槽汇总 reserved0/1/2；打印 corePass（shard）。 */
static void AggregateCorePass(ShakeGeneralTilingData *tilingHost, const uint8_t *tilingBuf, bool print)
{
    const uint32_t bd = tilingHost->blockDim;
    uint32_t all = (bd > 0U) ? 1U : 0U;
    uint32_t core0 = 0U;
    if (print) {
        std::cout << "[main] shard corePass:";
    }
    for (uint32_t i = 0; i < bd && i < SlhBridgeMultiCore::kMaxCores; ++i) {
        uint32_t v = 0U;
        std::memcpy(&v, tilingBuf + SlhBridgeMultiCore::PassSlotOffset(i), sizeof(v));
        if (print) {
            std::cout << " " << v;
        }
        if (i == 0U) {
            core0 = v;
        }
        if (v != 1U) {
            all = 0U;
        }
    }
    if (print) {
        std::cout << "\n";
    }
    tilingHost->reserved2 = all;
    tilingHost->reserved1 = core0;
    tilingHost->reserved0 = bd;
}
#endif

static bool ReadMeta(CaseMeta *meta)
{
    size_t sz = 0;
    uint32_t buf[3] = {0, 0, 0};
    if (!ReadFile("./input/meta.bin", sz, buf, sizeof(buf)) || sz != sizeof(buf)) {
        return false;
    }
    meta->batch = buf[0];
    meta->maxMsgLen = buf[1];
    meta->outLen = buf[2];
    return meta->batch > 0 && meta->maxMsgLen > 0 && meta->outLen > 0;
}

#if defined(SLH_PROBE_WOTS_SHARD_PK)
/**
 * host：两段 launch（shard→Host sync→pk）。
 * none/soft/hard：单 launch fused（设备侧可选 SyncAll）。
 * SLH_HT_D>1：Host 循环多层（估 HT；层间无真消息依赖）。
 */
static bool RunWotsShardPkOnce(ShakeGeneralTilingData *tilingHost, uint8_t *tilingBuf, bool verbose,
#ifdef __CCE_KT_TEST__
                               uint8_t *tilingGm
#else
                               uint8_t *tilingDev, aclrtStream stream
#endif
)
{
    const uint32_t nShard = tilingHost->blockDim;

#if defined(SLH_WOTS_PK_BARRIER_HOST)
    /* —— Phase 1：分片写链 —— */
    tilingHost->reserved0 = SlhBridgeMultiCore::kWotsPkPhaseShard;
    tilingHost->reserved1 = 0U;
    tilingHost->reserved2 = 0U;
    std::memcpy(tilingBuf, tilingHost, sizeof(*tilingHost));
#ifdef __CCE_KT_TEST__
    std::memcpy(tilingGm, tilingBuf, kTilingBytes);
    ICPU_RUN_KF(slh_hash_batch, nShard, tilingGm);
    std::memcpy(tilingBuf, tilingGm, kTilingBytes);
#else
    CHECK_ACL(aclrtMemcpy(tilingDev, kTilingBytes, tilingBuf, kTilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    slh_hash_batch_do(nShard, nullptr, stream, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(tilingBuf, kTilingBytes, tilingDev, kTilingBytes, ACL_MEMCPY_DEVICE_TO_HOST));
#endif
    std::memcpy(tilingHost, tilingBuf, sizeof(*tilingHost));
    tilingHost->blockDim = nShard;
    AggregateCorePass(tilingHost, tilingBuf, verbose);
    if (tilingHost->reserved2 != 1U) {
        std::cerr << "[FAIL] phase-shard corePass not all 1\n";
        return false;
    }
    if (verbose) {
        std::cout << "[main] phase-shard OK → Host sync → phase-pk (blockDim=1) barrier=host\n";
    }

    /* —— Phase 2：core0 ShakeT —— */
    tilingHost->blockDim = 1U;
    tilingHost->reserved0 = SlhBridgeMultiCore::kWotsPkPhasePk;
    tilingHost->reserved1 = 0U;
    tilingHost->reserved2 = 0U;
    std::memcpy(tilingBuf, tilingHost, sizeof(*tilingHost));
#ifdef __CCE_KT_TEST__
    std::memcpy(tilingGm, tilingBuf, sizeof(*tilingHost));
    ICPU_RUN_KF(slh_hash_batch, 1U, tilingGm);
    std::memcpy(tilingBuf, tilingGm, kTilingBytes);
#else
    CHECK_ACL(aclrtMemcpy(tilingDev, sizeof(*tilingHost), tilingBuf, sizeof(*tilingHost),
                          ACL_MEMCPY_HOST_TO_DEVICE));
    slh_hash_batch_do(1U, nullptr, stream, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(tilingBuf, kTilingBytes, tilingDev, kTilingBytes, ACL_MEMCPY_DEVICE_TO_HOST));
#endif
    std::memcpy(tilingHost, tilingBuf, sizeof(*tilingHost));
    tilingHost->blockDim = nShard;
    AggregateCorePass(tilingHost, tilingBuf, verbose);
    return tilingHost->reserved2 == 1U;
#else
    /* fused：单 launch；软 SyncAll 区须清 0 */
    std::memset(tilingBuf, 0, kTilingBytes);
    tilingHost->blockDim = nShard;
    tilingHost->reserved0 = SlhBridgeMultiCore::kWotsPkPhaseFused;
    tilingHost->reserved1 = 0U;
    tilingHost->reserved2 = 0U;
    std::memcpy(tilingBuf, tilingHost, sizeof(*tilingHost));
    if (verbose) {
#if defined(SLH_WOTS_PK_BARRIER_SOFT)
        std::cout << "[main] fused launch barrier=soft MULTI_INST=" << nShard << "\n";
#elif defined(SLH_WOTS_PK_BARRIER_HARD)
        std::cout << "[main] fused launch barrier=hard MULTI_INST=" << nShard << "\n";
#else
        std::cout << "[main] fused launch barrier=none MULTI_INST=" << nShard << "\n";
#endif
    }
#ifdef __CCE_KT_TEST__
    std::memcpy(tilingGm, tilingBuf, kTilingBytes);
    ICPU_RUN_KF(slh_hash_batch, nShard, tilingGm);
    std::memcpy(tilingBuf, tilingGm, kTilingBytes);
#else
    CHECK_ACL(aclrtMemcpy(tilingDev, kTilingBytes, tilingBuf, kTilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    slh_hash_batch_do(nShard, nullptr, stream, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(tilingBuf, kTilingBytes, tilingDev, kTilingBytes, ACL_MEMCPY_DEVICE_TO_HOST));
#endif
    std::memcpy(tilingHost, tilingBuf, sizeof(*tilingHost));
    tilingHost->blockDim = nShard;
    AggregateCorePass(tilingHost, tilingBuf, verbose);
    return tilingHost->reserved2 == 1U;
#endif
}
#endif

int32_t main(int32_t argc, char *argv[])
{
    (void)argc;
    (void)argv;

    CaseMeta meta{};
    if (!ReadMeta(&meta)) {
        std::cerr << "[FAIL] read input/meta.bin\n";
        return 1;
    }

    uint32_t nInst = 1U;
    if (const char *e = std::getenv("MULTI_INST")) {
        char *end = nullptr;
        unsigned long v = std::strtoul(e, &end, 10);
        if (end != e && *end == '\0' && v >= 1ul && v <= 64ul) {
            nInst = static_cast<uint32_t>(v);
        }
    }

    uint32_t htD = 1U;
#if defined(SLH_PROBE_WOTS_SHARD_PK)
    if (const char *e = std::getenv("SLH_HT_D")) {
        char *end = nullptr;
        unsigned long v = std::strtoul(e, &end, 10);
        if (end != e && *end == '\0' && v >= 1ul && v <= 64ul) {
            htD = static_cast<uint32_t>(v);
        }
    }
#endif

    ShakeGeneralTilingData tilingHost{};
    FillShakeTiling(&tilingHost, meta.batch, meta.maxMsgLen, meta.outLen, SHAKE256_RATE_BYTES);
#if defined(SLH_PROBE_BRIDGE_PROCESS)
    tilingHost.reserved0 = 0U;
    tilingHost.reserved1 = 0U;
    tilingHost.reserved2 = 0U;
#elif defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || defined(SLH_PROBE_WOTS_SHARD) || \
    defined(SLH_PROBE_WOTS_SHARD_PK) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD) || defined(SLH_PROBE_WOTS_XMSS_AUTH_SHARD)
    tilingHost.blockDim = nInst;
    tilingHost.reserved0 = 0U;
    tilingHost.reserved1 = 0U;
    tilingHost.reserved2 = 0U;
#else
    tilingHost.blockDim = nInst;
    tilingHost.reserved2 = 0U;
#endif

    std::cout << "[main] SLH-hash-batch batch=" << meta.batch << " maxMsgLen=" << meta.maxMsgLen
              << " outLen=" << meta.outLen << " blockDim=" << tilingHost.blockDim << " rate=" << tilingHost.rate
              << " MULTI_INST=" << nInst << " SLH_HT_D=" << htD << " (UB self-check, no GM x/y)\n";

#ifdef __CCE_KT_TEST__
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *tiling = static_cast<uint8_t *>(AscendC::GmAlloc(kTilingBytes));
    std::memset(tiling, 0, kTilingBytes);
#if defined(SLH_PROBE_WOTS_SHARD_PK)
    uint8_t *tilingHostBuf = static_cast<uint8_t *>(std::malloc(kTilingBytes));
    std::memset(tilingHostBuf, 0, kTilingBytes);
    for (uint32_t layer = 0U; layer < htD; ++layer) {
        tilingHost.blockDim = nInst;
        const bool verbose = (htD == 1U) || (layer == 0U) || (layer + 1U == htD);
        if (htD > 1U) {
            std::cout << "[main] HT layer " << layer << "/" << htD << "\n";
        }
        if (!RunWotsShardPkOnce(&tilingHost, tilingHostBuf, verbose, tiling)) {
            std::cerr << "[FAIL] HT layer " << layer << " shard_pk\n";
            std::free(tilingHostBuf);
            AscendC::GmFree(tiling);
            return 5;
        }
    }
    std::free(tilingHostBuf);
#else
    std::memcpy(tiling, &tilingHost, sizeof(tilingHost));
    ICPU_RUN_KF(slh_hash_batch, tilingHost.blockDim, tiling);
    std::memcpy(&tilingHost, tiling, sizeof(tilingHost));
#if defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || defined(SLH_PROBE_BRIDGE_PROCESS) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD) || defined(SLH_PROBE_WOTS_XMSS_AUTH_SHARD)
    AggregateCorePass(&tilingHost, tiling, true);
#endif
#endif
    const uint32_t pass = tilingHost.reserved2;
    if (!WriteFile("./output/device_pass.bin", &pass, sizeof(pass))) {
        return 4;
    }
    AscendC::GmFree(tiling);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    if (const char *e = std::getenv("ASCEND_DEVICE_ID")) {
        char *end = nullptr;
        long v = std::strtol(e, &end, 10);
        if (end != e && *end == '\0' && v >= 0 && v <= 15) {
            deviceId = static_cast<int32_t>(v);
        }
    }
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    uint8_t *tilingHostBuf = nullptr;
    uint8_t *tilingDev = nullptr;

    CHECK_ACL(aclrtMallocHost(reinterpret_cast<void **>(&tilingHostBuf), kTilingBytes));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void **>(&tilingDev), kTilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    std::memset(tilingHostBuf, 0, kTilingBytes);

#if defined(SLH_PROBE_WOTS_SHARD_PK)
    for (uint32_t layer = 0U; layer < htD; ++layer) {
        tilingHost.blockDim = nInst;
        const bool verbose = (htD == 1U) || (layer == 0U) || (layer + 1U == htD);
        if (htD > 1U) {
            std::cout << "[main] HT layer " << layer << "/" << htD << "\n";
        }
        if (!RunWotsShardPkOnce(&tilingHost, tilingHostBuf, verbose, tilingDev, stream)) {
            std::cerr << "[FAIL] HT layer " << layer << " shard_pk\n";
            CHECK_ACL(aclrtFree(tilingDev));
            CHECK_ACL(aclrtFreeHost(tilingHostBuf));
            CHECK_ACL(aclrtDestroyStream(stream));
            CHECK_ACL(aclrtResetDevice(deviceId));
            CHECK_ACL(aclFinalize());
            return 5;
        }
    }
#else
    std::memcpy(tilingHostBuf, &tilingHost, sizeof(tilingHost));
    CHECK_ACL(aclrtMemcpy(tilingDev, kTilingBytes, tilingHostBuf, kTilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    slh_hash_batch_do(tilingHost.blockDim, nullptr, stream, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(tilingHostBuf, kTilingBytes, tilingDev, kTilingBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    std::memcpy(&tilingHost, tilingHostBuf, sizeof(tilingHost));
#if defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || defined(SLH_PROBE_BRIDGE_PROCESS) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD) || defined(SLH_PROBE_WOTS_XMSS_AUTH_SHARD)
    AggregateCorePass(&tilingHost, tilingHostBuf, true);
#endif
#endif

    const uint32_t pass = tilingHost.reserved2;
    if (!WriteFile("./output/device_pass.bin", &pass, sizeof(pass))) {
        return 4;
    }

    CHECK_ACL(aclrtFree(tilingDev));
    CHECK_ACL(aclrtFreeHost(tilingHostBuf));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif

    if (tilingHost.reserved2 != 1U) {
        std::cerr << "[FAIL] device UB self-check reserved2=" << tilingHost.reserved2
                  << " reserved0(cores)=" << tilingHost.reserved0
                  << " reserved1(core0)=" << tilingHost.reserved1 << "\n";
        return 5;
    }
#if defined(SLH_PROBE_BRIDGE_PROCESS) || defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_WOTS_SHARD_PK) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD) || defined(SLH_PROBE_WOTS_XMSS_AUTH_SHARD)
    std::cout << "[main] multi-core probe cores=" << tilingHost.reserved0
              << " core0_pass=" << tilingHost.reserved1 << "\n";
#endif
    return 0;
}
