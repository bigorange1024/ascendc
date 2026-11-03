/**
 * ML-DSA 批处理设备/Host 组件（950）。
 * 隶属跨请求 batch 吞吐路线；勿与 910 aiv-ntt-shard 混读。
 */
#include "kernel_operator.h"
#include "../include/pqc/tiling.hpp"
#include "../include/pqc/sha3_tiling.hpp"
#include "batch_permutation.hpp"
#include "matrix_seed_init.hpp"
#include "mldsa_noise_eta17.hpp"
#pragma clang optimize off
// 【设备入口】mldsa_keygen_noise_s2_batch — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void
mldsa_keygen_noise_s2_batch(GM_ADDR workspace, GM_ADDR secretKey, PqcMldsaKeygenTiling t) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    if ASCEND_IS_AIC {
        return;
    }
    using namespace AscendC;
    using namespace ascend_pqc;
    TPipe pipe;
    TBuf<TPosition::VECCALC> stateB, tempB, rcB, seedB, polyB, denseB, countB, packedB, lutB;
    pipe.InitBuffer(stateB, 12800);
    pipe.InitBuffer(tempB, PQC_BATCH_TEMP_WORDS * 4);
    pipe.InitBuffer(rcB, 512);
    pipe.InitBuffer(seedB, PQC_MATRIX_VECTOR_INIT ? 1088 : 64);
    pipe.InitBuffer(polyB, 65536);
    pipe.InitBuffer(denseB, 1024);
    pipe.InitBuffer(countB, 256);
    pipe.InitBuffer(packedB, 128);
#if PQC_ETA_LUT
    pipe.InitBuffer(lutB, 256);
    for (uint32_t i = 0; i < 64; ++i)
        lutB.Get<uint32_t>().SetValue(i, i % 5);
#endif
    auto state = stateB.Get<uint32_t>(), temp = tempB.Get<uint32_t>(), rc = rcB.Get<uint32_t>(),
         cursors = countB.Get<uint32_t>();
#pragma nounroll
    for (uint32_t r = 0; r < 24; ++r) {
        rc.SetValue(2 * r, uint32_t(sha3::RoundConstants[r]));
        rc.SetValue(2 * r + 1, uint32_t(sha3::RoundConstants[r] >> 32));
    }
    const uint32_t per = t.k, tasks = t.batch * per, groups = (tasks + 63) / 64;
#pragma nounroll
    for (uint32_t group = GetBlockIdx(); group < groups; group += t.coreCount) {
        uint32_t first = group * 64, active = tasks - first < 64 ? tasks - first : 64;
        Duplicate(state, 0U, 3200);
        Duplicate(cursors, 0U, 64);
        PipeBarrier<PIPE_ALL>();
#if PQC_MATRIX_VECTOR_INIT
        const uint32_t firstReq = first / per, reqCount = (first % per + active + per - 1) / per;
#pragma nounroll
        for (uint32_t r = 0; r < reqCount; ++r) {
            GlobalTensor<uint32_t> seed;
            seed.SetGlobalBuffer((
                __gm__ uint32_t*) (workspace + uint64_t(firstReq + r) * kMldsaKeygenWorkspaceBytes +
                                   kMldsaKeygenSeedOffset + 32));
            DataCopy(seedB.Get<uint32_t>()[r * 16], seed, 16);
        }
        PipeBarrier<PIPE_ALL>();
        asc_vf_call<PqcNoiseSeedInit>((__ubuf__ uint32_t*) state.GetPhyAddr(),
                                      (__ubuf__ uint32_t*) seedB.Get<uint32_t>().GetPhyAddr(),
                                      first % per,
                                      per,
                                      active,
                                      true);
        PipeBarrier<PIPE_ALL>();
        EtaNonceBase((__ubuf__ uint32_t*) state.GetPhyAddr(), active, t.l);
        PipeBarrier<PIPE_ALL>();
#else
        int cached = -1;
#pragma nounroll
        for (uint32_t s = 0; s < active; ++s) {
            uint32_t req = (first + s) / per, nonce = (first + s) % per + t.l;
            if (cached != int(req)) {
                GlobalTensor<uint32_t> seed;
                seed.SetGlobalBuffer(
                    (__gm__ uint32_t*) (workspace + uint64_t(req) * kMldsaKeygenWorkspaceBytes +
                                        kMldsaKeygenSeedOffset + 32));
                DataCopy(seedB.Get<uint32_t>(), seed, 16);
                PipeBarrier<PIPE_ALL>();
                cached = req;
            }
#pragma nounroll
            for (uint32_t word = 0; word < 16; ++word)
                state.SetValue(word * 64 + s, seedB.Get<uint32_t>().GetValue(word));
            state.SetValue(16 * 64 + s, nonce | 0x1f0000U);
            state.SetValue(33 * 64 + s, 0x80000000U);
        }
#endif
        PipeBarrier<PIPE_ALL>();
        uint32_t remaining = active;
        auto* a = (__ubuf__ uint32_t*) state.GetPhyAddr();
        auto* b = (__ubuf__ uint32_t*) temp.GetPhyAddr();
        auto* c = (__ubuf__ uint32_t*) rc.GetPhyAddr();
        while (remaining) {
            PqcBatchPermutation(a, b, c);
            EtaReject(a,
                      (__ubuf__ int32_t*) polyB.Get<int32_t>().GetPhyAddr(),
                      (__ubuf__ uint32_t*) cursors.GetPhyAddr(),
                      active,
                      t.eta,
#if PQC_ETA_LUT
                      (__ubuf__ uint32_t*) lutB.Get<uint32_t>().GetPhyAddr()
#else
                      nullptr
#endif
            );
            PipeBarrier<PIPE_ALL>();
            remaining = 0;
#pragma nounroll
            for (uint32_t s = 0; s < active; ++s)
                if (cursors.GetValue(s) < 256)
                    ++remaining;
        }
#pragma nounroll
        for (uint32_t s = 0; s < active; ++s) {
            uint32_t req = (first + s) / per, nonce = (first + s) % per + t.l;
            EtaGatherPolynomial((__ubuf__ int32_t*) denseB.Get<int32_t>().GetPhyAddr(),
                                (__ubuf__ int32_t*) polyB.Get<int32_t>().GetPhyAddr(),
                                s);
            PipeBarrier<PIPE_ALL>();
            GlobalTensor<int32_t> out;
            out.SetGlobalBuffer((__gm__ int32_t*) (workspace +
                                                   uint64_t(req) * kMldsaKeygenWorkspaceBytes +
                                                   kMldsaKeygenS2Offset) +
                                (nonce - t.l) * 256);
            DataCopy(out, denseB.Get<int32_t>(), 256);
            EtaPack((__ubuf__ uint32_t*) packedB.Get<uint32_t>().GetPhyAddr(),
                    (__ubuf__ int32_t*) denseB.Get<int32_t>().GetPhyAddr(),
                    t.eta);
            PipeBarrier<PIPE_ALL>();
            GlobalTensor<uint32_t> sk;
            sk.SetGlobalBuffer((__gm__ uint32_t*) (secretKey + uint64_t(req) * t.secretKeyBytes +
                                                   128 + nonce * t.etaPackedBytes));
            DataCopy(sk, packedB.Get<uint32_t>(), t.etaPackedBytes / 4);
            PipeBarrier<PIPE_ALL>();
        }
    }
    Duplicate(state, 0U, 3200);
    Duplicate(temp, 0U, PQC_BATCH_TEMP_WORDS);
    Duplicate(seedB.Get<uint32_t>(), 0U, PQC_MATRIX_VECTOR_INIT ? 272 : 16);
    Duplicate(polyB.Get<int32_t>(), 0, 16384);
    Duplicate(denseB.Get<int32_t>(), 0, 256);
    Duplicate(cursors, 0U, 64);
    Duplicate(packedB.Get<uint32_t>(), 0U, 32);
    PipeBarrier<PIPE_ALL>();
#endif
}
