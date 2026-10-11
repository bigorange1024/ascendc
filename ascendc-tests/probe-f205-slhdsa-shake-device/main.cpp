/**
 * @file main.cpp
 * @brief Host：SLH-DSA-SHAKE-128s/f · MULTI_INST。
 *
 * MULTI_INST=N（默认 1）→ blockDim=N；每 AIV 一份完整用例。
 * 输入/输出按实例拼接：key@64 · aux@64 · sig@maxSig · meta@32。
 * meta 设备槽 32B（前 16B 为业务四字）；Host 读回时仍取每槽 offset+12 的 uint32。
 */
#include "data_utils.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#ifndef __CCE_KT_TEST__
#include "acl/acl.h"
extern "C" void aiv_slh_keygen_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,
                                  uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta, uint32_t nInst);
#else
#include "tikicpulib.h"
extern "C" __global__ __aicore__ void aiv_slh_keygen(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
                                                     GM_ADDR meta, uint32_t nInst);
#endif

namespace {
constexpr size_t kKeyBytes = 64;
constexpr size_t kAuxBytes = 64;
constexpr size_t kMaxSig = 17088;
/** 与设备 WriteMetaSlot32 对齐：每实例 32B meta 槽（前 16B 语义，后 16B 填 0）。 */
constexpr size_t kMetaBytes = 32;

uint32_t ParseMultiInst()
{
    const char *e = std::getenv("MULTI_INST");
    if (e == nullptr || e[0] == '\0') {
        return 1U;
    }
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || *end != '\0' || v < 1ul || v > 64ul) {
        std::fprintf(stderr, "[FATAL] MULTI_INST invalid: %s (want 1..64)\n", e);
        std::exit(2);
    }
    return static_cast<uint32_t>(v);
}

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
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;

    size_t rs = 0;
    std::vector<uint8_t> metaAll(kMetaBytes * nInst, 0);
    if (!ReadFile("./input/meta.bin", rs, metaAll.data(), metaAll.size()) || rs != metaAll.size()) {
        std::fprintf(stderr, "[FAIL] read input/meta.bin (want %zu B for MULTI_INST=%u)\n",
                     metaAll.size(), nInst);
        return 1;
    }
    uint32_t meta0[4] = {0, 0, 0, 0};
    std::memcpy(meta0, metaAll.data(), sizeof(meta0));
    const uint32_t mode = meta0[1];
    const size_t sigBytes = (meta0[0] == 1U) ? 17088U : 7856U;

    std::vector<uint8_t> keyHost(kKeyBytes * nInst, 0);
    std::vector<uint8_t> auxHost(kAuxBytes * nInst, 0);
    std::vector<uint8_t> sigHost(kMaxSig * nInst, 0);

    if (mode == 0 || mode == 1) {
        /* seeds 紧凑 48×N → 展开到 key stride 64 */
        std::vector<uint8_t> seedsCompact(48 * nInst, 0);
        if (!ReadFile("./input/seeds.bin", rs, seedsCompact.data(), seedsCompact.size()) ||
            rs != seedsCompact.size()) {
            std::fprintf(stderr, "[FAIL] seeds.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(keyHost.data() + i * kKeyBytes, seedsCompact.data() + i * 48, 48);
        }
    } else if (mode == 2) {
        if (!ReadFile("./input/sk.bin", rs, keyHost.data(), 64 * nInst) || rs != 64 * nInst) {
            std::fprintf(stderr, "[FAIL] sk.bin\n");
            return 1;
        }
        /* msg||addrnd 紧凑 48×N → aux stride 64 */
        std::vector<uint8_t> ma(48 * nInst, 0);
        if (!ReadFile("./input/msg_addrnd.bin", rs, ma.data(), ma.size()) || rs != ma.size()) {
            std::fprintf(stderr, "[FAIL] msg_addrnd.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(auxHost.data() + i * kAuxBytes, ma.data() + i * 48, 48);
        }
    } else if (mode == 3) {
        /* pk 紧凑 32×N → key stride 64；msg 紧凑 → aux stride 64；sig 紧凑 → sig stride max */
        std::vector<uint8_t> pkCompact(32 * nInst, 0);
        if (!ReadFile("./input/pk.bin", rs, pkCompact.data(), pkCompact.size()) ||
            rs != pkCompact.size()) {
            std::fprintf(stderr, "[FAIL] pk.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(keyHost.data() + i * kKeyBytes, pkCompact.data() + i * 32, 32);
        }
        const size_t ml = meta0[2];
        std::vector<uint8_t> msgCompact(ml * nInst, 0);
        if (!ReadFile("./input/msg.bin", rs, msgCompact.data(), msgCompact.size()) ||
            rs != msgCompact.size()) {
            std::fprintf(stderr, "[FAIL] msg.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(auxHost.data() + i * kAuxBytes, msgCompact.data() + i * ml, ml);
        }
        std::vector<uint8_t> sigCompact(sigBytes * nInst, 0);
        if (!ReadFile("./input/sig.bin", rs, sigCompact.data(), sigCompact.size()) ||
            rs != sigCompact.size()) {
            std::fprintf(stderr, "[FAIL] sig.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(sigHost.data() + i * kMaxSig, sigCompact.data() + i * sigBytes, sigBytes);
        }
    }

    std::printf("[main] SLH-DSA-SHAKE-128%c AscendC · mode=%s ParamId=%u MULTI_INST=%u\n",
                meta0[0] == 1U ? 'f' : 's', ModeName(mode), meta0[0], nInst);

#ifdef __CCE_KT_TEST__
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *key = static_cast<uint8_t *>(AscendC::GmAlloc(kKeyBytes * nInst));
    uint8_t *sig = static_cast<uint8_t *>(AscendC::GmAlloc(kMaxSig * nInst));
    uint8_t *aux = static_cast<uint8_t *>(AscendC::GmAlloc(kAuxBytes * nInst));
    uint8_t *meta = static_cast<uint8_t *>(AscendC::GmAlloc(kMetaBytes * nInst));
    std::memcpy(key, keyHost.data(), kKeyBytes * nInst);
    std::memcpy(aux, auxHost.data(), kAuxBytes * nInst);
    std::memcpy(sig, sigHost.data(), kMaxSig * nInst);
    std::memcpy(meta, metaAll.data(), kMetaBytes * nInst);

    ICPU_RUN_KF(aiv_slh_keygen, blockDim, key, sig, aux, meta, nInst);

    std::memcpy(metaAll.data(), meta, kMetaBytes * nInst);
    std::memcpy(sigHost.data(), sig, kMaxSig * nInst);
    std::memcpy(auxHost.data(), aux, kAuxBytes * nInst);
    AscendC::GmFree(key);
    AscendC::GmFree(sig);
    AscendC::GmFree(aux);
    AscendC::GmFree(meta);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    const char *devEnv = std::getenv("ASCEND_DEVICE_ID");
    if (devEnv != nullptr && devEnv[0] != '\0') {
        deviceId = static_cast<int32_t>(std::strtol(devEnv, nullptr, 10));
    }
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));
    uint8_t *dKey = nullptr;
    uint8_t *dSig = nullptr;
    uint8_t *dAux = nullptr;
    uint8_t *dMeta = nullptr;
    CHECK_ACL(aclrtMalloc((void **)&dKey, kKeyBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dSig, kMaxSig * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dAux, kAuxBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dMeta, kMetaBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(dKey, kKeyBytes * nInst, keyHost.data(), kKeyBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dAux, kAuxBytes * nInst, auxHost.data(), kAuxBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dSig, kMaxSig * nInst, sigHost.data(), kMaxSig * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dMeta, kMetaBytes * nInst, metaAll.data(), kMetaBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));

    aiv_slh_keygen_do(blockDim, nullptr, stream, dKey, dSig, dAux, dMeta, nInst);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(metaAll.data(), kMetaBytes * nInst, dMeta, kMetaBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(sigHost.data(), kMaxSig * nInst, dSig, kMaxSig * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(auxHost.data(), kAuxBytes * nInst, dAux, kAuxBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));

    CHECK_ACL(aclrtFree(dKey));
    CHECK_ACL(aclrtFree(dSig));
    CHECK_ACL(aclrtFree(dAux));
    CHECK_ACL(aclrtFree(dMeta));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif

    if (mode == 0 || mode == 1) {
        /* 紧凑落盘：每实例 pk[32]+ 拼到 pk.bin；sk 同理 */
        std::vector<uint8_t> pkOut(32 * nInst, 0);
        std::vector<uint8_t> skOut(64 * nInst, 0);
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(pkOut.data() + i * 32, sigHost.data() + i * kMaxSig, 32);
            std::memcpy(skOut.data() + i * 64, auxHost.data() + i * kAuxBytes, 64);
        }
        WriteFile("./output/pk.bin", pkOut.data(), pkOut.size());
        WriteFile("./output/sk.bin", skOut.data(), skOut.size());
    } else if (mode == 2) {
        std::vector<uint8_t> sigOut(sigBytes * nInst, 0);
        for (uint32_t i = 0; i < nInst; ++i) {
            uint32_t m3 = 0;
            std::memcpy(&m3, metaAll.data() + i * kMetaBytes + 12, 4);
            if (m3 != sigBytes) {
                std::fprintf(stderr, "[WARN] inst%u sig_len=%u want=%zu\n", i, m3, sigBytes);
            }
            std::memcpy(sigOut.data() + i * sigBytes, sigHost.data() + i * kMaxSig, sigBytes);
        }
        WriteFile("./output/sig.bin", sigOut.data(), sigOut.size());
        WriteFile("./output/meta_out.bin", metaAll.data(), metaAll.size());
    } else if (mode == 3) {
        /* 紧凑落盘：每实例取 meta 槽 word3（verify 结果）→ verify.bin 4×N */
        std::vector<uint8_t> vOut(4 * nInst, 0);
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(vOut.data() + i * 4, metaAll.data() + i * kMetaBytes + 12, 4);
        }
        WriteFile("./output/verify.bin", vOut.data(), vOut.size());
    }
    std::printf("[main] done mode=%s MULTI_INST=%u\n", ModeName(mode), nInst);
    return 0;
}
