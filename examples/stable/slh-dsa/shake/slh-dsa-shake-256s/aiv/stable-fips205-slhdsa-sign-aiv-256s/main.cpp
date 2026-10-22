/**
 * @file main.cpp
 * @brief Host（FIPS 205 internal）：KeyGen_internal / Sign_internal / Verify_internal · SLH-DSA-SHAKE · MULTI_INST × BATCH_INST。
 *
 * MULTI_INST=N → blockDim=N（核数）
 * BATCH_INST=K → 每核 K 份完整用例；总槽 T=N·K
 * 缓冲按槽：key@128 · aux@160 · sig@49856 · meta@32
 */
#include "data_utils.h"
#include "f205_slhdsa_internal/host_io.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#ifndef __CCE_KT_TEST__
#include "acl/acl.h"
extern "C" void aiv_slh_keygen_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,
                                  uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta, uint32_t nCores,
                                  uint32_t batchK);
#else
#include "tikicpulib.h"
extern "C" __global__ __aicore__ void aiv_slh_keygen(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
                                                     GM_ADDR meta, uint32_t nCores, uint32_t batchK);
#endif

namespace {
constexpr size_t kKeyBytes = 128;
constexpr size_t kAuxBytes = 160;
constexpr size_t kMaxSig = 580512;
constexpr size_t kMetaBytes = 32;
constexpr uint32_t kMaxBatchInst = 8U;

struct ParamGeom {
    uint32_t n;
    uint32_t pk;
    uint32_t sk;
    uint32_t seed;
    uint32_t sig;
};

ParamGeom Geom(uint32_t id)
{
    static const ParamGeom g[] = {
        {16, 32, 64, 48, 7856},   // 128s
        {16, 32, 64, 48, 17088},  // 128f
        {24, 48, 96, 72, 16224},  // 192s
        {24, 48, 96, 72, 35664},  // 192f
        {32, 64, 128, 96, 29792}, // 256s
        {32, 64, 128, 96, 49856}, // 256f
    };
    if (id > 5U) {
        id = 0;
    }
    return g[id];
}

uint32_t ParseU32Env(const char *name, uint32_t def, uint32_t lo, uint32_t hi)
{
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') {
        return def;
    }
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || *end != '\0' || v < lo || v > hi) {
        std::fprintf(stderr, "[FATAL] %s invalid: %s (want %u..%u)\n", name, e, lo, hi);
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
const char *ParamName(uint32_t id)
{
    static const char *names[] = {"128s", "128f", "192s", "192f", "256s", "256f"};
    return (id <= 5U) ? names[id] : "?";
}
} // namespace

static bool EnvFlagOn(const char *name)
{
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') {
        return false;
    }
    return !(e[0] == '0' && e[1] == '\0') && std::strcmp(e, "OFF") != 0 && std::strcmp(e, "off") != 0;
}

static bool EnvFlagDefaultOn(const char *name, bool enabled)
{
    if (!enabled) {
        return false;
    }
    const char *e = std::getenv(name);
    return e == nullptr || e[0] == '\0' || EnvFlagOn(name);
}

static void SetMetaPhase(std::vector<uint8_t> &metaAll, uint32_t nSlots, uint32_t phase)
{
    for (uint32_t i = 0; i < nSlots; ++i) {
        std::memcpy(metaAll.data() + i * kMetaBytes + 12, &phase, sizeof(phase));
    }
}

/** 128f d=22；与 slh_params GetParams 对齐（Host 环层数）。 */
static uint32_t HtLayers(uint32_t paramId)
{
    static const uint32_t dTab[] = {7U, 22U, 7U, 22U, 8U, 17U};
    return (paramId <= 5U) ? dTab[paramId] : 22U;
}

int32_t main()
{
    const uint32_t nCores = ParseU32Env("MULTI_INST", 1U, 1U, 64U);
    const uint32_t batchK = ParseU32Env("BATCH_INST", 1U, 1U, kMaxBatchInst);
    const bool leafShardReq =
        EnvFlagOn("SLH_WOTS_LEAF_SHARD") || EnvFlagOn("SLH_XMSS_AUTH_SHARD");
    const bool xmssAuthShard = EnvFlagOn("SLH_XMSS_AUTH_SHARD");
    const bool signAuthShardReq = EnvFlagOn("SLH_SIGN_AUTH_SHARD");
    const bool graphOrch = EnvFlagDefaultOn("SLH_GRAPH_ORCH", signAuthShardReq);
    const bool asyncOrch = graphOrch || EnvFlagOn("SLH_ASYNC_ORCH");
    /* leaf/xmss/sign auth shard：数据槽=1（golden）；blockDim=nCores 分 chain */
    const uint32_t nSlots = (leafShardReq || signAuthShardReq) ? batchK : (nCores * batchK);
    const uint32_t blockDim = nCores;

    size_t rs = 0;
    std::vector<uint8_t> metaAll(kMetaBytes * nSlots, 0);
    if (!ReadFile("./input/meta.bin", rs, metaAll.data(), metaAll.size()) || rs != metaAll.size()) {
        std::fprintf(stderr,
                     "[FAIL] read input/meta.bin (want %zu B for slots=%u MULTI_INST=%u BATCH_INST=%u)\n",
                     metaAll.size(), nSlots, nCores, batchK);
        return 1;
    }
    uint32_t meta0[4] = {0, 0, 0, 0};
    std::memcpy(meta0, metaAll.data(), sizeof(meta0));
    const uint32_t mode = meta0[1];

#if defined(F205_INTERNAL_OP)
#if F205_INTERNAL_OP == 0
    if (!(mode == 0U || mode == 1U)) {
        std::fprintf(stderr, "[FAIL] this tree is KeyGen_internal only (got mode=%u)\n", mode);
        return 2;
    }
#elif F205_INTERNAL_OP == 2
    if (mode != 2U) {
        std::fprintf(stderr, "[FAIL] this tree is Sign_internal only (got mode=%u)\n", mode);
        return 2;
    }
#elif F205_INTERNAL_OP == 3
    if (mode != 3U) {
        std::fprintf(stderr, "[FAIL] this tree is Verify_internal only (got mode=%u)\n", mode);
        return 2;
    }
#endif
#endif
    const bool leafShard = leafShardReq && (mode == 1U);
    const bool signAuthShard = signAuthShardReq && (mode == 2U);
    if (leafShardReq && mode != 1U) {
        std::fprintf(stderr, "[FAIL] SLH_WOTS_LEAF_SHARD requires mode=wots\n");
        return 2;
    }
    if (signAuthShardReq && mode != 2U) {
        std::fprintf(stderr, "[FAIL] SLH_SIGN_AUTH_SHARD requires mode=sign\n");
        return 2;
    }
    const ParamGeom g = Geom(meta0[0]);
    const uint32_t htD = HtLayers(meta0[0]);

    if ((mode == 2U || mode == 3U) && !f205_slhdsa_internal::MsgLenOk(meta0[2])) {
        f205_slhdsa_internal::PrintIoError(f205_slhdsa_internal::IoError::BadMsgLen);
        return static_cast<int>(f205_slhdsa_internal::IoError::BadMsgLen);
    }

    std::vector<uint8_t> keyHost(kKeyBytes * nSlots, 0);
    std::vector<uint8_t> auxHost(kAuxBytes * nSlots, 0);
    std::vector<uint8_t> sigHost(kMaxSig * nSlots, 0);

    if (mode == 0 || mode == 1) {
        std::vector<uint8_t> seedsCompact(g.seed * nSlots, 0);
        if (!ReadFile("./input/seeds.bin", rs, seedsCompact.data(), seedsCompact.size()) ||
            rs != seedsCompact.size()) {
            std::fprintf(stderr, "[FAIL] seeds.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(keyHost.data() + i * kKeyBytes, seedsCompact.data() + i * g.seed, g.seed);
        }
    } else if (mode == 2) {
        std::vector<uint8_t> skCompact(g.sk * nSlots, 0);
        if (!ReadFile("./input/sk.bin", rs, skCompact.data(), skCompact.size()) ||
            rs != skCompact.size()) {
            std::fprintf(stderr, "[FAIL] sk.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(keyHost.data() + i * kKeyBytes, skCompact.data() + i * g.sk, g.sk);
        }
        const size_t maLen = 32U + g.n;
        std::vector<uint8_t> ma(maLen * nSlots, 0);
        if (!ReadFile("./input/msg_addrnd.bin", rs, ma.data(), ma.size()) || rs != ma.size()) {
            std::fprintf(stderr, "[FAIL] msg_addrnd.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(auxHost.data() + i * kAuxBytes, ma.data() + i * maLen, maLen);
        }
    } else if (mode == 3) {
        std::vector<uint8_t> pkCompact(g.pk * nSlots, 0);
        if (!ReadFile("./input/pk.bin", rs, pkCompact.data(), pkCompact.size()) ||
            rs != pkCompact.size()) {
            std::fprintf(stderr, "[FAIL] pk.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(keyHost.data() + i * kKeyBytes, pkCompact.data() + i * g.pk, g.pk);
        }
        const size_t ml = meta0[2];
        std::vector<uint8_t> msgCompact(ml * nSlots, 0);
        if (!ReadFile("./input/msg.bin", rs, msgCompact.data(), msgCompact.size()) ||
            rs != msgCompact.size()) {
            std::fprintf(stderr, "[FAIL] msg.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(auxHost.data() + i * kAuxBytes, msgCompact.data() + i * ml, ml);
        }
        std::vector<uint8_t> sigCompact(g.sig * nSlots, 0);
        if (!ReadFile("./input/sig.bin", rs, sigCompact.data(), sigCompact.size()) ||
            rs != sigCompact.size()) {
            std::fprintf(stderr, "[FAIL] sig.bin\n");
            return 1;
        }
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(sigHost.data() + i * kMaxSig, sigCompact.data() + i * g.sig, g.sig);
        }
    }

    std::printf("[main] SLH-DSA-SHAKE-%s AscendC · mode=%s ParamId=%u MULTI_INST=%u BATCH_INST=%u "
                "slots=%u leaf_shard=%u sign_auth_shard=%u ht_d=%u async_orch=%u graph_orch=%u\n",
                ParamName(meta0[0]), ModeName(mode), meta0[0], nCores, batchK, nSlots,
                leafShard ? 1U : 0U, signAuthShard ? 1U : 0U, htD, asyncOrch ? 1U : 0U,
                graphOrch ? 1U : 0U);

#ifdef __CCE_KT_TEST__
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *key = static_cast<uint8_t *>(AscendC::GmAlloc(kKeyBytes * nSlots));
    uint8_t *sig = static_cast<uint8_t *>(AscendC::GmAlloc(kMaxSig * nSlots));
    uint8_t *aux = static_cast<uint8_t *>(AscendC::GmAlloc(kAuxBytes * nSlots));
    uint8_t *meta = static_cast<uint8_t *>(AscendC::GmAlloc(kMetaBytes * nSlots));
    std::memcpy(key, keyHost.data(), kKeyBytes * nSlots);
    std::memcpy(aux, auxHost.data(), kAuxBytes * nSlots);
    std::memcpy(sig, sigHost.data(), kMaxSig * nSlots);
    if (signAuthShard) {
        constexpr uint32_t kPhaseFors = 10U;
        constexpr uint32_t kPhaseAuthShard = 11U;
        constexpr uint32_t kPhaseAuthReduce = 12U;
        SetMetaPhase(metaAll, nSlots, kPhaseFors);
        std::memcpy(meta, metaAll.data(), kMetaBytes * nSlots);
        ICPU_RUN_KF(aiv_slh_keygen, 1, key, sig, aux, meta, 1U, batchK);
        for (uint32_t layer = 0; layer < htD; ++layer) {
            SetMetaPhase(metaAll, nSlots, kPhaseAuthShard);
            std::memcpy(meta, metaAll.data(), kMetaBytes * nSlots);
            ICPU_RUN_KF(aiv_slh_keygen, blockDim, key, sig, aux, meta, nCores, batchK);
            SetMetaPhase(metaAll, nSlots, kPhaseAuthReduce);
            std::memcpy(meta, metaAll.data(), kMetaBytes * nSlots);
            ICPU_RUN_KF(aiv_slh_keygen, 1, key, sig, aux, meta, 1U, batchK);
        }
        std::printf("[main] sign_auth_shard Host loop OK (cpu twin, d=%u, launches=%u)\n", htD,
                    1U + htD * 2U);
    } else if (leafShard) {
        constexpr uint32_t kPhaseShard = 1U;
        constexpr uint32_t kPhasePk = 2U;
        SetMetaPhase(metaAll, nSlots, kPhaseShard);
        std::memcpy(meta, metaAll.data(), kMetaBytes * nSlots);
        ICPU_RUN_KF(aiv_slh_keygen, blockDim, key, sig, aux, meta, nCores, batchK);
        SetMetaPhase(metaAll, nSlots, kPhasePk);
        std::memcpy(meta, metaAll.data(), kMetaBytes * nSlots);
        ICPU_RUN_KF(aiv_slh_keygen, 1, key, sig, aux, meta, 1U, batchK);
        std::printf("[main] leaf_shard two-launch OK (cpu twin)\n");
    } else {
        std::memcpy(meta, metaAll.data(), kMetaBytes * nSlots);
        ICPU_RUN_KF(aiv_slh_keygen, blockDim, key, sig, aux, meta, nCores, batchK);
    }
    std::memcpy(metaAll.data(), meta, kMetaBytes * nSlots);
    std::memcpy(sigHost.data(), sig, kMaxSig * nSlots);
    std::memcpy(auxHost.data(), aux, kAuxBytes * nSlots);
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
    CHECK_ACL(aclrtMalloc((void **)&dKey, kKeyBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dSig, kMaxSig * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dAux, kAuxBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dMeta, kMetaBytes * nSlots, ACL_MEM_MALLOC_HUGE_FIRST));
    const size_t metaBytes = kMetaBytes * nSlots;
    const size_t phaseCount = 1U + 2U * htD;
    uint8_t *phaseMetaHost = nullptr;
    if (signAuthShard && asyncOrch) {
        CHECK_ACL(
            aclrtMallocHost(reinterpret_cast<void **>(&phaseMetaHost), phaseCount * metaBytes));
    }
    CHECK_ACL(aclrtMemcpy(dKey, kKeyBytes * nSlots, keyHost.data(), kKeyBytes * nSlots,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dAux, kAuxBytes * nSlots, auxHost.data(), kAuxBytes * nSlots,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dSig, kMaxSig * nSlots, sigHost.data(), kMaxSig * nSlots,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    /* T_io：input 已在设备 → output 回到 Host（含 launch/sync/段间 meta/最终 D2H） */
    auto tIo0 = std::chrono::steady_clock::now();
    uint32_t launches = 0U;
    uint32_t syncs = 0U;
    aclmdlRI graphModel = nullptr;
    long long graphSetupUs = 0;
    size_t metaStep = 0U;
    auto copyPhase = [&](uint32_t phase) -> aclError {
        SetMetaPhase(metaAll, nSlots, phase);
        if (!signAuthShard || !asyncOrch) {
            return aclrtMemcpy(dMeta, metaBytes, metaAll.data(), metaBytes,
                               ACL_MEMCPY_HOST_TO_DEVICE);
        }
        uint8_t *src = phaseMetaHost + metaStep * metaBytes;
        std::memcpy(src, metaAll.data(), metaBytes);
        ++metaStep;
        return aclrtMemcpyAsync(dMeta, metaBytes, src, metaBytes, ACL_MEMCPY_HOST_TO_DEVICE,
                                stream);
    };
    constexpr uint32_t kPhaseFors = 10U;
    constexpr uint32_t kPhaseAuthShard = 11U;
    constexpr uint32_t kPhaseAuthReduce = 12U;
    if (signAuthShard && graphOrch) {
        const auto graphSetup0 = std::chrono::steady_clock::now();
        CHECK_ACL(aclmdlRICaptureBegin(stream, ACL_MODEL_RI_CAPTURE_MODE_THREAD_LOCAL));
        CHECK_ACL(copyPhase(kPhaseFors));
        aiv_slh_keygen_do(1U, nullptr, stream, dKey, dSig, dAux, dMeta, 1U, batchK);
        ++launches;
        for (uint32_t layer = 0; layer < htD; ++layer) {
            CHECK_ACL(copyPhase(kPhaseAuthShard));
            aiv_slh_keygen_do(blockDim, nullptr, stream, dKey, dSig, dAux, dMeta, nCores, batchK);
            ++launches;
            CHECK_ACL(copyPhase(kPhaseAuthReduce));
            aiv_slh_keygen_do(1U, nullptr, stream, dKey, dSig, dAux, dMeta, 1U, batchK);
            ++launches;
        }
        CHECK_ACL(aclmdlRICaptureEnd(stream, &graphModel));
        graphSetupUs = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - graphSetup0)
                           .count();
        tIo0 = std::chrono::steady_clock::now();
        CHECK_ACL(aclmdlRIExecuteAsync(graphModel, stream));
        CHECK_ACL(aclrtSynchronizeStream(stream));
        syncs = 1U;
    } else if (signAuthShard) {
        CHECK_ACL(copyPhase(kPhaseFors));
        aiv_slh_keygen_do(1U, nullptr, stream, dKey, dSig, dAux, dMeta, 1U, batchK);
        ++launches;
        if (!asyncOrch) {
            CHECK_ACL(aclrtSynchronizeStream(stream));
            ++syncs;
        }
        for (uint32_t layer = 0; layer < htD; ++layer) {
            CHECK_ACL(copyPhase(kPhaseAuthShard));
            aiv_slh_keygen_do(blockDim, nullptr, stream, dKey, dSig, dAux, dMeta, nCores, batchK);
            ++launches;
            if (!asyncOrch) {
                CHECK_ACL(aclrtSynchronizeStream(stream));
                ++syncs;
            }
            CHECK_ACL(copyPhase(kPhaseAuthReduce));
            aiv_slh_keygen_do(1U, nullptr, stream, dKey, dSig, dAux, dMeta, 1U, batchK);
            ++launches;
            if (!asyncOrch) {
                CHECK_ACL(aclrtSynchronizeStream(stream));
                ++syncs;
            }
        }
        if (asyncOrch) {
            CHECK_ACL(aclrtSynchronizeStream(stream));
            ++syncs;
        }
        std::printf("[main] sign_auth_shard Host loop OK (npu, d=%u, launches=%u)\n", htD,
                    launches);
    } else if (leafShard) {
        constexpr uint32_t kPhaseShard = 1U;
        constexpr uint32_t kPhasePk = 2U;
        SetMetaPhase(metaAll, nSlots, kPhaseShard);
        CHECK_ACL(aclrtMemcpy(dMeta, kMetaBytes * nSlots, metaAll.data(), kMetaBytes * nSlots,
                              ACL_MEMCPY_HOST_TO_DEVICE));
        aiv_slh_keygen_do(blockDim, nullptr, stream, dKey, dSig, dAux, dMeta, nCores, batchK);
        ++launches;
        CHECK_ACL(aclrtSynchronizeStream(stream));
        ++syncs;
        SetMetaPhase(metaAll, nSlots, kPhasePk);
        CHECK_ACL(aclrtMemcpy(dMeta, kMetaBytes * nSlots, metaAll.data(), kMetaBytes * nSlots,
                              ACL_MEMCPY_HOST_TO_DEVICE));
        aiv_slh_keygen_do(1U, nullptr, stream, dKey, dSig, dAux, dMeta, 1U, batchK);
        ++launches;
        CHECK_ACL(aclrtSynchronizeStream(stream));
        ++syncs;
        std::printf("[main] leaf_shard two-launch OK (npu)\n");
    } else {
        CHECK_ACL(aclrtMemcpy(dMeta, kMetaBytes * nSlots, metaAll.data(), kMetaBytes * nSlots,
                              ACL_MEMCPY_HOST_TO_DEVICE));
        aiv_slh_keygen_do(blockDim, nullptr, stream, dKey, dSig, dAux, dMeta, nCores, batchK);
        ++launches;
        CHECK_ACL(aclrtSynchronizeStream(stream));
    }
    /* 仅回传标准输出：KeyGen=pk/sk；Sign=sig(+sig_len)；Verify=ok。计入 input-on-NPU→Host 可读耗时。 */
    if (mode == 0U || mode == 1U) {
        for (uint32_t i = 0; i < nSlots; ++i) {
            CHECK_ACL(aclrtMemcpy(sigHost.data() + i * kMaxSig, g.pk, dSig + i * kMaxSig, g.pk,
                                  ACL_MEMCPY_DEVICE_TO_HOST));
            CHECK_ACL(aclrtMemcpy(auxHost.data() + i * kAuxBytes, g.sk, dAux + i * kAuxBytes, g.sk,
                                  ACL_MEMCPY_DEVICE_TO_HOST));
        }
    } else if (mode == 2U) {
        for (uint32_t i = 0; i < nSlots; ++i) {
            CHECK_ACL(aclrtMemcpy(sigHost.data() + i * kMaxSig, g.sig, dSig + i * kMaxSig, g.sig,
                                  ACL_MEMCPY_DEVICE_TO_HOST));
            CHECK_ACL(aclrtMemcpy(metaAll.data() + i * kMetaBytes + 12, 4,
                                  dMeta + i * kMetaBytes + 12, 4, ACL_MEMCPY_DEVICE_TO_HOST));
        }
    } else if (mode == 3U) {
        for (uint32_t i = 0; i < nSlots; ++i) {
            CHECK_ACL(aclrtMemcpy(metaAll.data() + i * kMetaBytes + 12, 4,
                                  dMeta + i * kMetaBytes + 12, 4, ACL_MEMCPY_DEVICE_TO_HOST));
        }
    }
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), launches, syncs, signAuthShard ? 1U : 0U,
                asyncOrch ? 1U : 0U, graphOrch ? 1U : 0U, nCores);
    if (graphOrch) {
        std::printf("[graph_setup] us=%lld\n", graphSetupUs);
    }
    if (graphModel != nullptr) {
        CHECK_ACL(aclmdlRIDestroy(graphModel));
    }
    if (phaseMetaHost != nullptr) {
        CHECK_ACL(aclrtFreeHost(phaseMetaHost));
    }
    CHECK_ACL(aclrtFree(dKey));
    CHECK_ACL(aclrtFree(dSig));
    CHECK_ACL(aclrtFree(dAux));
    CHECK_ACL(aclrtFree(dMeta));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif

    if (mode == 0 || mode == 1) {
        std::vector<uint8_t> pkOut(g.pk * nSlots, 0);
        std::vector<uint8_t> skOut(g.sk * nSlots, 0);
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(pkOut.data() + i * g.pk, sigHost.data() + i * kMaxSig, g.pk);
            std::memcpy(skOut.data() + i * g.sk, auxHost.data() + i * kAuxBytes, g.sk);
        }
        WriteFile("./output/pk.bin", pkOut.data(), pkOut.size());
        WriteFile("./output/sk.bin", skOut.data(), skOut.size());
    } else if (mode == 2) {
        std::vector<uint8_t> sigOut(g.sig * nSlots, 0);
        for (uint32_t i = 0; i < nSlots; ++i) {
            uint32_t m3 = 0;
            std::memcpy(&m3, metaAll.data() + i * kMetaBytes + 12, 4);
            if (m3 == 0U) {
                std::fprintf(stderr, "[FAIL] slot%u Sign_internal rejected (sig_len=0, e.g. msg too long)\n", i);
                return 3;
            }
            if (m3 != g.sig) {
                std::fprintf(stderr, "[FAIL] slot%u sig_len=%u want=%u\n", i, m3, g.sig);
                return 3;
            }
            std::memcpy(sigOut.data() + i * g.sig, sigHost.data() + i * kMaxSig, g.sig);
        }
        WriteFile("./output/sig.bin", sigOut.data(), sigOut.size());
        WriteFile("./output/meta_out.bin", metaAll.data(), metaAll.size());
    } else if (mode == 3) {
        std::vector<uint8_t> vOut(4 * nSlots, 0);
        for (uint32_t i = 0; i < nSlots; ++i) {
            std::memcpy(vOut.data() + i * 4, metaAll.data() + i * kMetaBytes + 12, 4);
        }
        WriteFile("./output/verify.bin", vOut.data(), vOut.size());
        WriteFile("./output/ok.bin", vOut.data(), vOut.size());
    }
    if (xmssAuthShard) {
        const uint8_t match = auxHost.empty() ? 0 : auxHost[0];
        WriteFile("./output/auth_match.bin", &match, 1);
        if (match != 1U) {
            std::fprintf(stderr, "[FAIL] xmss auth shard self-check (aux[0]=%u)\n", match);
            return 5;
        }
        std::printf("[main] xmss_auth_shard self-check PASS (7 leaves vs scalar XmssNode)\n");
    }
    std::printf("[main] done mode=%s MULTI_INST=%u BATCH_INST=%u slots=%u\n", ModeName(mode), nCores,
                batchK, nSlots);
    return 0;
}
