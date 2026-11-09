/** R01 host：launch r01_keccak_micro，打印 cycles 与 brick_micro%。 */
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "acl/acl.h"
#include "aclrtlaunch_r01_keccak_micro.h"

static void check(aclError e, const char *what)
{
    if (e != ACL_SUCCESS) {
        std::fprintf(stderr, "[FAIL] %s acl=%d\n", what, static_cast<int>(e));
        std::exit(1);
    }
}

int main()
{
    check(aclInit(nullptr), "aclInit");
    int32_t dev = 0;
    const char *env = std::getenv("ASCEND_DEVICE_ID");
    if (env && *env) {
        dev = static_cast<int32_t>(std::atoi(env));
    }
    check(aclrtSetDevice(dev), "aclrtSetDevice");
    void *out = nullptr;
    check(aclrtMalloc(&out, 4 * sizeof(uint64_t), ACL_MEM_MALLOC_HUGE_FIRST), "malloc");
    check(aclrtMemset(out, 4 * sizeof(uint64_t), 0, 4 * sizeof(uint64_t)), "memset");
    aclrtStream stream;
    check(aclrtCreateStream(&stream), "stream");
    ACLRT_LAUNCH_KERNEL(r01_keccak_micro)(1, stream, out);
    check(aclrtSynchronizeStream(stream), "sync");
    uint64_t host[4] = {};
    check(aclrtMemcpy(host, sizeof(host), out, sizeof(host), ACL_MEMCPY_DEVICE_TO_HOST), "d2h");
    const double cs = static_cast<double>(host[0]);
    const double cv = static_cast<double>(host[1]);
    const double iters = static_cast<double>(host[2]);
    const double brick = (cs > 0.0) ? (cs - cv) / cs * 100.0 : 0.0;
    std::printf("[R01_MICRO] cycles_scalar=%.0f cycles_vf=%.0f iters=%.0f brick_micro_pct=%.2f version=%llu\n",
                cs, cv, iters, brick, static_cast<unsigned long long>(host[3]));
    if (brick >= 20.0) {
        std::printf("[PASS] brick_micro>=20\n");
    } else {
        std::printf("[FAIL] brick_micro<20\n");
    }
    aclrtDestroyStream(stream);
    aclrtFree(out);
    aclrtResetDevice(dev);
    aclFinalize();
    return (brick >= 20.0) ? 0 : 2;
}
