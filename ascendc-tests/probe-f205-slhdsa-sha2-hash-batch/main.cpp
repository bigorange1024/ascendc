/**
 * @file main.cpp
 * @brief Host：读 meta → 下发 sha2_hash_batch → 落盘 device_pass.bin。
 */
#include "data_utils.h"
#include "sha2_tiling_data.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>

#ifndef __CCE_KT_TEST__
#include "acl/acl.h"
extern "C" void sha2_hash_batch_do(uint32_t coreDim, void *l2ctrl, void *stream, uint8_t *tiling);
#else
#include "tikicpulib.h"
extern "C" __global__ __aicore__ void sha2_hash_batch(GM_ADDR tiling);
#endif

struct CaseMeta {
    uint32_t batch;
    uint32_t maxMsgLen;
    uint32_t outLen;
};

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

int32_t main()
{
    CaseMeta meta{};
    if (!ReadMeta(&meta)) {
        std::cerr << "[FAIL] read input/meta.bin\n";
        return 1;
    }

    Sha2ToyTilingData tilingHost{};
    uint32_t nInst = 1U;
    if (const char *e = std::getenv("MULTI_INST")) {
        char *end = nullptr;
        unsigned long v = std::strtoul(e, &end, 10);
        if (end != e && *end == '\0' && v >= 1ul && v <= 64ul) {
            nInst = static_cast<uint32_t>(v);
        }
    }
    tilingHost.batch = meta.batch;
    tilingHost.maxMsgLen = meta.maxMsgLen;
    tilingHost.outLen = meta.outLen;
    tilingHost.blockDim = nInst;
    tilingHost.modeTag = 0U;
    tilingHost.reserved0 = 0U;
    tilingHost.reserved1 = 0U;
    tilingHost.reserved2 = 0U;

    std::cout << "[main] SLH-DSA-SHA2 Bridge-OneShot batch=" << meta.batch
              << " maxMsgLen=" << meta.maxMsgLen << " outLen=" << meta.outLen
              << " blockDim=" << nInst << " (HashF · ADRSc · state_seeded · 每核完整 batch)\n";

#ifdef __CCE_KT_TEST__
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *tiling = static_cast<uint8_t *>(AscendC::GmAlloc(sizeof(tilingHost)));
    std::memcpy(tiling, &tilingHost, sizeof(tilingHost));
    ICPU_RUN_KF(sha2_hash_batch, nInst, tiling);
    std::memcpy(&tilingHost, tiling, sizeof(tilingHost));
    AscendC::GmFree(tiling);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));
    uint8_t *dTiling = nullptr;
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void **>(&dTiling), sizeof(tilingHost),
                          ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(dTiling, sizeof(tilingHost), &tilingHost, sizeof(tilingHost),
                          ACL_MEMCPY_HOST_TO_DEVICE));
    sha2_hash_batch_do(nInst, nullptr, stream, dTiling);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(&tilingHost, sizeof(tilingHost), dTiling, sizeof(tilingHost),
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtFree(dTiling));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif

    const uint32_t pass = tilingHost.reserved2;
    if (!WriteFile("./output/device_pass.bin", &pass, sizeof(pass))) {
        return 4;
    }
    std::cout << "[main] device_pass=" << pass << "\n";
    return 0;
}
