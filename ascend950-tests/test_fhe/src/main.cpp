/**
 * Host：把四条自然序系数和旋转因子表送上 950，收回正变换与逆变换。
 *
 * 设备核是 src/fhe_negacyclic_ntt.cpp。本文件不算 NTT。
 * 对拍由 scripts/verify_fhe_ntt.py 对照 host_math_ntt_intt.py 的端点。
 * 逻辑设备号读 ASCEND_DEVICE_ID，这台 HiDevLab 上 npu-smi 只露出 0。
 * 模数读 FHE_Q，缺省 kFheQ。launch 把这个 q 传给核。输入输出在各自的 q 子目录。
 */
#include "data_utils.h"
#include "fhe_ntt_tables.hpp"
#include "aclrtlaunch_fhe_negacyclic_ntt.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

constexpr size_t kPolyBytes = static_cast<size_t>(kFheN) * sizeof(uint32_t);
constexpr size_t kTableBytes = static_cast<size_t>(kFheTableElems) * sizeof(uint32_t);

const char* kCases[] = {"all_zero", "one_half", "one_q_minus_one", "random"};

int DeviceId()
{
    const char* env = std::getenv("ASCEND_DEVICE_ID");
    if (env == nullptr || env[0] == '\0') {
        return 0;
    }
    return std::atoi(env);
}

// 本次 launch 的模数。缺省是头文件里的第一条素数。FHE_Q 覆盖它。
// 核内加减只用这个返回值。2^27<q<2^28，保证 2*q 放得进 uint32。
uint32_t ReadModulus()
{
    unsigned long value = kFheQ;
    const char* env = std::getenv("FHE_Q");
    if (env != nullptr && env[0] != '\0') {
        char* end = nullptr;
        value = std::strtoul(env, &end, 10);
        if (end == env || *end != '\0') {
            std::printf("FHE_Q 不是十进制整数\n");
            std::exit(2);
        }
    }
    if (value <= (1ul << 27) || value >= (1ul << 28)) {
        std::printf("FHE_Q=%lu 不在 (2^27, 2^28)\n", value);
        std::exit(2);
    }
    return static_cast<uint32_t>(value);
}

}  // namespace

int main()
{
    const int deviceId = DeviceId();
    const uint32_t q = ReadModulus();
    const std::string qName = std::to_string(q);
    const std::string inDir = std::string("./input/") + qName + "/";
    const std::string outDir = std::string("./output/") + qName + "/";
    CHECK_ACL(aclInit(nullptr));
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    uint8_t *hIn = nullptr, *hFwd = nullptr, *hInv = nullptr, *hTables = nullptr;
    CHECK_ACL(aclrtMallocHost(reinterpret_cast<void**>(&hIn), kPolyBytes));
    CHECK_ACL(aclrtMallocHost(reinterpret_cast<void**>(&hFwd), kPolyBytes));
    CHECK_ACL(aclrtMallocHost(reinterpret_cast<void**>(&hInv), kPolyBytes));
    CHECK_ACL(aclrtMallocHost(reinterpret_cast<void**>(&hTables), kTableBytes));
    if (!ReadFile(inDir + "tables.bin", hTables, kTableBytes)) {
        return 2;
    }

    uint8_t *dIn = nullptr, *dFwd = nullptr, *dInv = nullptr;
    uint8_t *dWork = nullptr, *dScratch = nullptr, *dTables = nullptr;
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&dIn), kPolyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&dFwd), kPolyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&dInv), kPolyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&dWork), kPolyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&dScratch), kPolyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&dTables), kTableBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(dTables, kTableBytes, hTables, kTableBytes, ACL_MEMCPY_HOST_TO_DEVICE));

    for (const char* name : kCases) {
        const std::string inPath = inDir + name + ".bin";
        if (!ReadFile(inPath, hIn, kPolyBytes)) {
            return 3;
        }
        CHECK_ACL(aclrtMemcpy(dIn, kPolyBytes, hIn, kPolyBytes, ACL_MEMCPY_HOST_TO_DEVICE));
        CHECK_ACL(aclrtMemset(dFwd, kPolyBytes, 0, kPolyBytes));
        CHECK_ACL(aclrtMemset(dInv, kPolyBytes, 0, kPolyBytes));
        CHECK_ACL(aclrtMemset(dWork, kPolyBytes, 0, kPolyBytes));
        CHECK_ACL(aclrtMemset(dScratch, kPolyBytes, 0, kPolyBytes));

        // 一次 launch：正变换写 fwd，逆变换写 inv。blockDim=1，只有 0 号 AIV 干活。
        // 最后一个参数是本次模数。核内算术用它，不读 kFheQ。
        ACLRT_LAUNCH_KERNEL(fhe_negacyclic_ntt)
        (1, stream, dIn, dFwd, dInv, dWork, dScratch, dTables, q);
        CHECK_ACL(aclrtSynchronizeStream(stream));

        CHECK_ACL(aclrtMemcpy(hFwd, kPolyBytes, dFwd, kPolyBytes, ACL_MEMCPY_DEVICE_TO_HOST));
        CHECK_ACL(aclrtMemcpy(hInv, kPolyBytes, dInv, kPolyBytes, ACL_MEMCPY_DEVICE_TO_HOST));
        const std::string fwdPath = outDir + name + "_fwd.bin";
        const std::string invPath = outDir + name + "_inv.bin";
        if (!WriteFile(fwdPath, hFwd, kPolyBytes) || !WriteFile(invPath, hInv, kPolyBytes)) {
            return 4;
        }
        std::printf("launch ok case=%s device=%d q=%u\n", name, deviceId, q);
    }

    CHECK_ACL(aclrtFree(dIn));
    CHECK_ACL(aclrtFree(dFwd));
    CHECK_ACL(aclrtFree(dInv));
    CHECK_ACL(aclrtFree(dWork));
    CHECK_ACL(aclrtFree(dScratch));
    CHECK_ACL(aclrtFree(dTables));
    CHECK_ACL(aclrtFreeHost(hIn));
    CHECK_ACL(aclrtFreeHost(hFwd));
    CHECK_ACL(aclrtFreeHost(hInv));
    CHECK_ACL(aclrtFreeHost(hTables));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
    return 0;
}
