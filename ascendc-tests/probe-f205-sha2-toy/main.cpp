/**
 * @file main.cpp
 * @brief Host：读 meta → 下发 sha2_toy → 落盘 device_pass.bin。
 */
#include "data_utils.h"
#include "sha2_tiling_data.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>

#ifndef __CCE_KT_TEST__
#include "acl/acl.h"
extern "C" void sha2_toy_do(uint32_t coreDim, void *l2ctrl, void *stream, uint8_t *tiling);
#else
#include "tikicpulib.h"
extern "C" __global__ __aicore__ void sha2_toy(GM_ADDR tiling);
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

static uint32_t ModeBlockDim(uint32_t batch)
{
#if defined(SHA2_MODE_AIV)
    const char *env = std::getenv("SHA2_BLOCK_DIM");
    uint32_t want = 8U;
    if (env != nullptr && env[0] != '\0') {
        want = static_cast<uint32_t>(std::strtoul(env, nullptr, 10));
    }
    if (want == 0U) {
        want = 1U;
    }
    return (want < batch) ? want : batch;
#else
    (void)batch;
    return 1U;
#endif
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

    Sha2ToyTilingData tilingHost{};
    tilingHost.batch = meta.batch;
    tilingHost.maxMsgLen = meta.maxMsgLen;
    tilingHost.outLen = meta.outLen;
    tilingHost.blockDim = ModeBlockDim(meta.batch);
    tilingHost.modeTag = 0U;
    tilingHost.reserved0 = 0U;
    tilingHost.reserved1 = 0U;
#if defined(SHA2_MODE_AIV)
    tilingHost.reserved2 = 1U; /* 失败核清零 */
#else
    tilingHost.reserved2 = 0U;
#endif

    const size_t tilingBytes = sizeof(Sha2ToyTilingData);
    std::cout << "[main] SHA2 toy batch=" << meta.batch << " maxMsgLen=" << meta.maxMsgLen
              << " outLen=" << meta.outLen << " blockDim=" << tilingHost.blockDim << "\n";

#ifdef __CCE_KT_TEST__
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *tiling = static_cast<uint8_t *>(AscendC::GmAlloc(tilingBytes));
    std::memcpy(tiling, &tilingHost, tilingBytes);
    ICPU_RUN_KF(sha2_toy, tilingHost.blockDim, tiling);
    std::memcpy(&tilingHost, tiling, tilingBytes);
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
    CHECK_ACL(aclrtMallocHost(reinterpret_cast<void **>(&tilingHostBuf), tilingBytes));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void **>(&tilingDev), tilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    std::memcpy(tilingHostBuf, &tilingHost, tilingBytes);
    CHECK_ACL(aclrtMemcpy(tilingDev, tilingBytes, tilingHostBuf, tilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));

    sha2_toy_do(tilingHost.blockDim, nullptr, stream, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(tilingHostBuf, tilingBytes, tilingDev, tilingBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    std::memcpy(&tilingHost, tilingHostBuf, tilingBytes);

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
        std::cerr << "[FAIL] device self-check reserved2=" << tilingHost.reserved2 << "\n";
        return 5;
    }
    return 0;
}
