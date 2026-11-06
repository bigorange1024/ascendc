/**
 * @file aiv_mldsa_keygen_gm.cpp
 * @brief KeyGen GM 入口：基线 / 行分片 / Â-poly 分片 / PREP-S 分片。
 *
 * phase：见 params.hpp。禁设备 SyncAll；分片汇合靠 Host 段间 sync。
 */
#include "dsa_gm_keygen.hpp"
#include "aiv_ntt_engine.hpp"
#include "params.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,
                                                          GM_ADDR workspace, uint32_t nInst,
                                                          uint32_t nIters, uint32_t phase)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);

    const bool shardPhase =
        phase == mldsa65_device::kPhasePrep || phase == mldsa65_device::kPhaseShard ||
        phase == mldsa65_device::kPhaseReduce || phase == mldsa65_device::kPhaseAPolyShard ||
        phase == mldsa65_device::kPhaseRowMatvec || phase == mldsa65_device::kPhasePrepSShard;

    if (shardPhase) {
        if (u >= nInst) {
            return;
        }
        GM_ADDR pkI = pk;
        GM_ADDR skI = sk;
        GM_ADDR wsI = workspace;
        __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
        mldsa65_device::MlDsaAivNttEngine ntt;
        ntt.Init(reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivRoots),
                 reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivMap),
                 reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivInttRoots),
                 reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivInttScale),
                 reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivInttMap));
        mldsa65_device::KeygenNttOps ops{};
        ops.ntt = &ntt;
        ops.scratch = ws + mldsa65_device::kWsScratch;

        if (phase == mldsa65_device::kPhasePrep) {
            if (u != 0U) {
                return;
            }
            // 若随后有 PrepSShard，此处仅写 seed；否则整段 PREP
            // Host 通过是否再 launch phase=6 区分；kernel 侧 Prep 始终整段，
            // PrepSeed 单独用：当 Host 先 launch Prep 且 prep_shard 时改为只 PrepSeed。
            // 约定：phase=1 + nIters==0xSEED 不可靠；改用：phase Prep 看 nIters 高位？
            // 更简：phase Prep 仅 PrepSeed；整段 PREP = PrepSeed launch + PrepSShard(N=1)
            // 为少改 Host 行分片路径：nIters==2 表示 seed-only；nIters==1 表示整段。
            if (nIters == 2U) {
                mldsa65_device::KeyGenPrepSeed(seed, wsI, ops);
            } else {
                mldsa65_device::KeyGenPrep(seed, wsI, ops);
            }
            return;
        }
        if (phase == mldsa65_device::kPhasePrepSShard) {
            mldsa65_device::KeyGenPrepSShard(wsI, ops, nInst);
            return;
        }
        if (phase == mldsa65_device::kPhaseShard) {
            mldsa65_device::KeyGenRowShard(wsI, ops, nInst);
            return;
        }
        if (phase == mldsa65_device::kPhaseAPolyShard) {
            mldsa65_device::KeyGenAPolyShard(wsI, nInst, ops);
            return;
        }
        if (phase == mldsa65_device::kPhaseRowMatvec) {
            mldsa65_device::KeyGenRowMatvecShard(wsI, ops, nInst);
            return;
        }
        mldsa65_device::KeyGenReduce(pkI, skI, wsI, ops);
        return;
    }

    if (u >= nInst || nIters == 0u) {
        return;
    }
    GM_ADDR pkI = pk + u * mldsa65_device::kPublicKeyBytes;
    GM_ADDR skI = sk + u * mldsa65_device::kSecretKeyBytes;
    GM_ADDR wsI = workspace + u * mldsa65_device::kWorkspaceBytes;

    if (nInst > 1U) {
        __gm__ uint32_t *wsTag = reinterpret_cast<__gm__ uint32_t *>(wsI);
        if (wsTag[0] == 0xC0FFEEu) {
            __gm__ uint8_t *p = reinterpret_cast<__gm__ uint8_t *>(pkI);
            p[0] = static_cast<uint8_t>(bid & 0xff);
            p[1] = static_cast<uint8_t>((bid >> 8) & 0xff);
            p[2] = static_cast<uint8_t>(nInst & 0xff);
            p[3] = 0x5A;
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
    }

    __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
    mldsa65_device::MlDsaAivNttEngine ntt;
    ntt.Init(reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivMap),
             reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivInttRoots),
             reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivInttScale),
             reinterpret_cast<GM_ADDR>(ws + mldsa65_device::kWsAivInttMap));
    mldsa65_device::KeygenNttOps ops{};
    ops.ntt = &ntt;
    ops.scratch = ws + mldsa65_device::kWsScratch;
    for (uint32_t r = 0; r < nIters; ++r) {
        GM_ADDR seedI = seed + (static_cast<uint64_t>(u) * nIters + r) * mldsa65_device::kSeedBytes;
        mldsa65_device::KeyGenInternal(seedI, pkI, skI, wsI, ops);
    }
}
