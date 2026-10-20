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
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD)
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
/* SyncAll→PK：pass 槽后还需 35×32B chain 槽 */
constexpr size_t kTilingBytes = SlhBridgeMultiCore::kWotsShardTilingBytes;
#elif defined(SLH_PROBE_BRIDGE_PROCESS) || defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_FORS_SHARD) || defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || \
    defined(SLH_PROBE_WOTS_HT_D_SHARD)
constexpr size_t kTilingBytes = SlhBridgeMultiCore::kTilingBytes;
#else
constexpr size_t kTilingBytes = sizeof(ShakeGeneralTilingData);
#endif

#if defined(SLH_PROBE_BRIDGE_PROCESS) || defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_WOTS_SHARD_PK) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD)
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

    ShakeGeneralTilingData tilingHost{};
    FillShakeTiling(&tilingHost, meta.batch, meta.maxMsgLen, meta.outLen, SHAKE256_RATE_BYTES);
#if defined(SLH_PROBE_BRIDGE_PROCESS)
    /* 多核 Process：沿用 FillShakeTiling 的 blockDim（batch=35 → 9） */
    tilingHost.reserved0 = 0U;
    tilingHost.reserved1 = 0U;
    tilingHost.reserved2 = 0U;
#elif defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || defined(SLH_PROBE_WOTS_SHARD) || \
    defined(SLH_PROBE_WOTS_SHARD_PK) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD)
    /* P2a / WOTS / FORS / sign_dispatch shard：MULTI_INST=N → N 个 AIV stride 分片 */
    tilingHost.blockDim = nInst;
    tilingHost.reserved0 = 0U;
    tilingHost.reserved1 = 0U;
    tilingHost.reserved2 = 0U;
#else
    /* bridge_oneshot：MULTI_INST=N → 每 AIV 各跑完整 batch */
    tilingHost.blockDim = nInst;
    tilingHost.reserved2 = 0U;
#endif

    std::cout << "[main] SLH-hash-batch batch=" << meta.batch << " maxMsgLen=" << meta.maxMsgLen
              << " outLen=" << meta.outLen << " blockDim=" << tilingHost.blockDim << " rate=" << tilingHost.rate
              << " MULTI_INST=" << nInst << " (UB self-check, no GM x/y)\n";

#ifdef __CCE_KT_TEST__
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    const uint32_t kCpuLaunchBlockDim = tilingHost.blockDim;
    uint8_t *tiling = static_cast<uint8_t *>(AscendC::GmAlloc(kTilingBytes));
    std::memset(tiling, 0, kTilingBytes);
    std::memcpy(tiling, &tilingHost, sizeof(tilingHost));
#if defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD)
    /* 未写核保持 0，便于 Host 判定漏跑 */
#endif

    ICPU_RUN_KF(slh_hash_batch, kCpuLaunchBlockDim, tiling);

    std::memcpy(&tilingHost, tiling, sizeof(tilingHost));
#if defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || defined(SLH_PROBE_BRIDGE_PROCESS) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_WOTS_SHARD_PK) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD)
    AggregateCorePass(&tilingHost, tiling, true);
#endif
    const uint32_t pass = tilingHost.reserved2;
    if (!WriteFile("./output/device_pass.bin", &pass, sizeof(pass))) {
        return 4;
    }
    AscendC::GmFree(tiling);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    uint8_t *tilingHostBuf = nullptr;
    uint8_t *tilingDev = nullptr;

    CHECK_ACL(aclrtMallocHost(reinterpret_cast<void **>(&tilingHostBuf), kTilingBytes));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void **>(&tilingDev), kTilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    std::memset(tilingHostBuf, 0, kTilingBytes);
    std::memcpy(tilingHostBuf, &tilingHost, sizeof(tilingHost));
    CHECK_ACL(aclrtMemcpy(tilingDev, kTilingBytes, tilingHostBuf, kTilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));

    slh_hash_batch_do(tilingHost.blockDim, nullptr, stream, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(tilingHostBuf, kTilingBytes, tilingDev, kTilingBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    std::memcpy(&tilingHost, tilingHostBuf, sizeof(tilingHost));
#if defined(SLH_PROBE_BRIDGE_ONESHOT_SHARD) || defined(SLH_PROBE_BRIDGE_PROCESS) || \
    defined(SLH_PROBE_WOTS_SHARD) || defined(SLH_PROBE_WOTS_SHARD_PK) || defined(SLH_PROBE_FORS_SHARD) || \
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD)
    AggregateCorePass(&tilingHost, tilingHostBuf, true);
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
    defined(SLH_PROBE_SIGN_DISPATCH_SHARD) || defined(SLH_PROBE_WOTS_HT_D_SHARD)
    std::cout << "[main] multi-core probe cores=" << tilingHost.reserved0
              << " core0_pass=" << tilingHost.reserved1 << "\n";
#endif
    return 0;
}
