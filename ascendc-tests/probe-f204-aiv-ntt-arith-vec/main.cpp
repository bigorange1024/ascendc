/**
 * @file main.cpp
 * @brief Host：arith-vec 微探针（cpu / SIM_DIRECT sim）。
 */
#include "data_utils.h"

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_single_aiv_mldsa_arith.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void single_aiv_mldsa_arith(GM_ADDR input, GM_ADDR inputB, GM_ADDR output);
#endif

namespace {
constexpr size_t kN = 256;
constexpr size_t kPolyBytes = kN * sizeof(int32_t);
} // namespace

int32_t main()
{
    uint32_t blockDim = 1;
#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *inBuf = (uint8_t *)AscendC::GmAlloc(kPolyBytes);
    uint8_t *inBBuf = (uint8_t *)AscendC::GmAlloc(kPolyBytes);
    uint8_t *outBuf = (uint8_t *)AscendC::GmAlloc(kPolyBytes);
    size_t rs = 0;
    if (!ReadFile("./input/src.bin", rs, inBuf, kPolyBytes) || rs != kPolyBytes)
        return 1;
    if (!ReadFile("./input/src_b.bin", rs, inBBuf, kPolyBytes) || rs != kPolyBytes)
        return 2;
    ICPU_RUN_KF(single_aiv_mldsa_arith, blockDim, inBuf, inBBuf, outBuf);
    if (!WriteFile("./output/dst.bin", outBuf, kPolyBytes))
        return 3;
    (void)WriteFile("./output/dst_a0.bin", inBBuf, kPolyBytes);
    AscendC::GmFree((void *)inBuf);
    AscendC::GmFree((void *)inBBuf);
    AscendC::GmFree((void *)outBuf);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));
    uint8_t *inHost = nullptr, *inBHost = nullptr, *outHost = nullptr;
    uint8_t *inDevice = nullptr, *inBDevice = nullptr, *outDevice = nullptr;
    CHECK_ACL(aclrtMallocHost((void **)(&inHost), kPolyBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&inBHost), kPolyBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&outHost), kPolyBytes));
    size_t rs = 0;
    if (!ReadFile("./input/src.bin", rs, inHost, kPolyBytes) || rs != kPolyBytes)
        return 1;
    if (!ReadFile("./input/src_b.bin", rs, inBHost, kPolyBytes) || rs != kPolyBytes)
        return 2;
    CHECK_ACL(aclrtMalloc((void **)&inDevice, kPolyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&inBDevice, kPolyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&outDevice, kPolyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(inDevice, kPolyBytes, inHost, kPolyBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(inBDevice, kPolyBytes, inBHost, kPolyBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    ACLRT_LAUNCH_KERNEL(single_aiv_mldsa_arith)
    (blockDim, stream, inDevice, inBDevice, outDevice);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(outHost, kPolyBytes, outDevice, kPolyBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/dst.bin", outHost, kPolyBytes))
        return 3;
    // Decompose：a0 写回 inputB device → 落盘 dst_a0.bin
    CHECK_ACL(aclrtMemcpy(inBHost, kPolyBytes, inBDevice, kPolyBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    (void)WriteFile("./output/dst_a0.bin", inBHost, kPolyBytes);
    CHECK_ACL(aclrtFree(inDevice));
    CHECK_ACL(aclrtFree(inBDevice));
    CHECK_ACL(aclrtFree(outDevice));
    CHECK_ACL(aclrtFreeHost(inHost));
    CHECK_ACL(aclrtFreeHost(inBHost));
    CHECK_ACL(aclrtFreeHost(outHost));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
