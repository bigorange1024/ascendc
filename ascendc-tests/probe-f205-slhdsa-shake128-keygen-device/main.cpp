/**
 * @file main.cpp
 * @brief Host：SLH-DSA-SHAKE-128s/f AscendC KeyGen/Sign/Verify 实验入口。
 */
#include "data_utils.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#ifndef __CCE_KT_TEST__
#include "acl/acl.h"
extern "C" void aiv_slh_keygen_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,
                                  uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta);
#else
#include "tikicpulib.h"
extern "C" __global__ __aicore__ void aiv_slh_keygen(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
                                                     GM_ADDR meta);
#endif

namespace {
constexpr size_t kKeyBytes = 64;
constexpr size_t kAuxBytes = 64; // msg[32]+addrnd[16] 或 sk[64]
constexpr size_t kMaxSig = 17088;
constexpr size_t kMetaBytes = 16; // 4×u32
const char *ModeName(uint32_t m)
{
    switch (m) {
    case 0:
        return "keygen";
    case 1:
        return "wots";
    case 2:
        return "sign";
    case 3:
        return "verify";
    default:
        return "?";
    }
}
} // namespace

int32_t main()
{
    size_t rs = 0;
    uint32_t metaHost[4] = {0, 0, 0, 0};
    if (!ReadFile("./input/meta.bin", rs, metaHost, sizeof(metaHost)) || rs != sizeof(metaHost)) {
        std::fprintf(stderr, "[FAIL] read input/meta.bin\n");
        return 1;
    }
    const uint32_t mode = metaHost[1];
    const size_t sigBytes = (metaHost[0] == 1U) ? 17088U : 7856U;

    std::vector<uint8_t> keyHost(kKeyBytes, 0);
    std::vector<uint8_t> auxHost(kAuxBytes, 0);
    std::vector<uint8_t> sigHost(kMaxSig, 0);

    if (mode == 0 || mode == 1) {
        if (!ReadFile("./input/seeds.bin", rs, keyHost.data(), 48) || rs != 48) {
            std::fprintf(stderr, "[FAIL] seeds.bin\n");
            return 1;
        }
    } else if (mode == 2) {
        if (!ReadFile("./input/sk.bin", rs, keyHost.data(), 64) || rs != 64) {
            std::fprintf(stderr, "[FAIL] sk.bin\n");
            return 1;
        }
        if (!ReadFile("./input/msg_addrnd.bin", rs, auxHost.data(), 48) || rs != 48) {
            std::fprintf(stderr, "[FAIL] msg_addrnd.bin\n");
            return 1;
        }
    } else if (mode == 3) {
        if (!ReadFile("./input/pk.bin", rs, keyHost.data(), 32) || rs != 32) {
            std::fprintf(stderr, "[FAIL] pk.bin\n");
            return 1;
        }
        if (!ReadFile("./input/msg.bin", rs, auxHost.data(), metaHost[2]) || rs != metaHost[2]) {
            std::fprintf(stderr, "[FAIL] msg.bin\n");
            return 1;
        }
        if (!ReadFile("./input/sig.bin", rs, sigHost.data(), sigBytes) || rs != sigBytes) {
            std::fprintf(stderr, "[FAIL] sig.bin\n");
            return 1;
        }
    }

    std::printf("[main] SLH-DSA-SHAKE-128%c AscendC · mode=%s ParamId=%u\n",
                metaHost[0] == 1U ? 'f' : 's', ModeName(mode), metaHost[0]);

#ifdef __CCE_KT_TEST__
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *key = static_cast<uint8_t *>(AscendC::GmAlloc(kKeyBytes));
    uint8_t *sig = static_cast<uint8_t *>(AscendC::GmAlloc(kMaxSig));
    uint8_t *aux = static_cast<uint8_t *>(AscendC::GmAlloc(kAuxBytes));
    uint8_t *meta = static_cast<uint8_t *>(AscendC::GmAlloc(kMetaBytes));
    std::memcpy(key, keyHost.data(), kKeyBytes);
    std::memcpy(aux, auxHost.data(), kAuxBytes);
    std::memcpy(sig, sigHost.data(), kMaxSig);
    std::memcpy(meta, metaHost, kMetaBytes);

    ICPU_RUN_KF(aiv_slh_keygen, 1, key, sig, aux, meta);

    std::memcpy(metaHost, meta, kMetaBytes);
    std::memcpy(sigHost.data(), sig, kMaxSig);
    std::memcpy(auxHost.data(), aux, kAuxBytes);
    AscendC::GmFree(key);
    AscendC::GmFree(sig);
    AscendC::GmFree(aux);
    AscendC::GmFree(meta);
#else
    CHECK_ACL(aclInit(nullptr));
    aclrtContext context;
    CHECK_ACL(aclrtCreateContext(&context, 0));
    aclrtStream stream;
    CHECK_ACL(aclrtCreateStream(&stream));
    uint8_t *dKey = nullptr;
    uint8_t *dSig = nullptr;
    uint8_t *dAux = nullptr;
    uint8_t *dMeta = nullptr;
    CHECK_ACL(aclrtMalloc((void **)&dKey, kKeyBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dSig, kMaxSig, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dAux, kAuxBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dMeta, kMetaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(dKey, kKeyBytes, keyHost.data(), kKeyBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dAux, kAuxBytes, auxHost.data(), kAuxBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dSig, kMaxSig, sigHost.data(), kMaxSig, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dMeta, kMetaBytes, metaHost, kMetaBytes, ACL_MEMCPY_HOST_TO_DEVICE));

    aiv_slh_keygen_do(1, nullptr, stream, dKey, dSig, dAux, dMeta);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(metaHost, kMetaBytes, dMeta, kMetaBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(sigHost.data(), kMaxSig, dSig, kMaxSig, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(auxHost.data(), kAuxBytes, dAux, kAuxBytes, ACL_MEMCPY_DEVICE_TO_HOST));

    CHECK_ACL(aclrtFree(dKey));
    CHECK_ACL(aclrtFree(dSig));
    CHECK_ACL(aclrtFree(dAux));
    CHECK_ACL(aclrtFree(dMeta));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtDestroyContext(context));
    CHECK_ACL(aclFinalize());
#endif

    if (mode == 0) {
        WriteFile("./output/pk.bin", sigHost.data(), 32);
        WriteFile("./output/sk.bin", auxHost.data(), 64);
    } else if (mode == 1) {
        WriteFile("./output/pk.bin", sigHost.data(), 32);
        WriteFile("./output/sk.bin", auxHost.data(), 64);
    } else if (mode == 2) {
        WriteFile("./output/sig.bin", sigHost.data(), metaHost[3]);
        WriteFile("./output/meta_out.bin", metaHost, sizeof(metaHost));
    } else if (mode == 3) {
        WriteFile("./output/verify.bin", &metaHost[3], sizeof(uint32_t));
    }
    std::printf("[main] done mode=%s meta3=%u\n", ModeName(mode), metaHost[3]);
    return 0;
}
