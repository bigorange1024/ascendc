/**
 * @file aiv_slh_sha2.cpp
 * @brief AscendC AIV：SLH-DSA-SHA2 六参数 KeyGen / WOTS / Sign / Verify。
 *
 * MULTI_INST=N → blockDim=N；BATCH_INST=K → 每 AIV 连续完成 K 份完整用例。
 * 总槽 T=N·K；SHA2 批路径阶段 0：串行槽循环（跨槽 Hash 批后续）。
 * 缓冲按槽步进：key@128 · aux@160 · sig@kMaxSig · meta@32。
 *
 * meta 槽 32B：[0]=ParamId [1]=Mode [2]=msg_len [3]=out_len 或 verify 结果。
 * 写出用 WriteMetaSlot32（禁标量写 meta[3]）。
 *
 * Sign/Verify：σ 分段经 GM 吞吐，栈上仅 FORS + 单层 XMSS（σ_max=49856 > AICore 32KB）。
 */
#include "kernel_operator.h"
#include "f205_slhdsa_internal/device_msg.hpp"
#include "slh_sha2_keygen.hpp"
#if defined(SLH_VERIFY_WOTS_SHARD)
#include "slh_verify_wots_shard.hpp"
#endif

#include <cstdint>

namespace {
constexpr uint32_t kKeyStride = 128U;
constexpr uint32_t kAuxStride = 160U;
constexpr uint32_t kMetaStrideBytes = 32U;
constexpr uint32_t kMetaStrideWords = kMetaStrideBytes / 4U;

__aicore__ inline void GmWrite(__gm__ uint8_t *dst, const uint8_t *src, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        dst[i] = src[i];
    }
}

__aicore__ inline void GmRead(uint8_t *dst, __gm__ uint8_t *src, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        dst[i] = src[i];
    }
}

__aicore__ inline void WriteMetaSlot32(__gm__ uint32_t *gMeta, uint32_t w0, uint32_t w1, uint32_t w2,
                                       uint32_t w3)
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, static_cast<uint32_t>(kMetaStrideBytes));
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    ub.SetValue(0, w0);
    ub.SetValue(1, w1);
    ub.SetValue(2, w2);
    ub.SetValue(3, w3);
    for (uint32_t i = 4; i < kMetaStrideWords; ++i) {
        ub.SetValue(static_cast<int32_t>(i), 0U);
    }
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(gMeta, kMetaStrideWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, ub, static_cast<int32_t>(kMetaStrideWords));
    AscendC::PipeBarrier<PIPE_ALL>();
}
} // namespace

#if defined(SLH_VERIFY_WOTS_SHARD)
__attribute__((noinline)) __aicore__ void RunVerifyWotsShardPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
    slh_sha2::ParamId id, uint32_t msgLen, uint32_t sigLen, uint32_t meta0, uint32_t meta1,
    uint32_t meta2, uint32_t nCores, uint32_t phase)
{
    using namespace slh_sha2::VerifyWotsShard;
    if (phase == kPhaseFors) {
        if (RunFors(gKey, gSig, gAux, id, msgLen, sigLen) == 0U) {
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);
        }
        return;
    }
    if (phase == kPhaseVfShard) {
        (void)RunVfShard(gKey, gSig, id, nCores);
        return;
    }
    if (phase == kPhaseVfReduce) {
        uint32_t accept = 0U;
        const uint32_t ok = RunVfReduce(gKey, gSig, id, &accept);
        if (ok != 0U) {
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, accept);
        }
        return;
    }
}
#endif

extern "C" __global__ __aicore__ void aiv_slh_sha2(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
                                                   GM_ADDR meta, uint32_t nCores, uint32_t batchK)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (g_coreType == AscendC::AIC) {
        return;
    }
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores || batchK == 0U) {
        return;
    }
    if (batchK > 8U) {
        batchK = 8U;
    }

    uint32_t slot0 = bid * batchK;
#if defined(SLH_VERIFY_WOTS_SHARD)
    {
        __gm__ uint32_t *gMetaPeek = reinterpret_cast<__gm__ uint32_t *>(meta);
        const uint32_t phasePeek = gMetaPeek[3];
        if (slh_sha2::VerifyWotsShard::IsVerifyShardPhase(phasePeek)) {
            slot0 = 0U;
        }
    }
#endif
    __gm__ uint8_t *gKey0 = reinterpret_cast<__gm__ uint8_t *>(keybuf) + slot0 * kKeyStride;
    __gm__ uint8_t *gSig0 =
        reinterpret_cast<__gm__ uint8_t *>(sigbuf) + slot0 * slh_sha2::kMaxSig;
    __gm__ uint8_t *gAux0 = reinterpret_cast<__gm__ uint8_t *>(auxbuf) + slot0 * kAuxStride;
    __gm__ uint32_t *gMeta0 =
        reinterpret_cast<__gm__ uint32_t *>(meta) + slot0 * kMetaStrideWords;

    for (uint32_t j = 0; j < batchK; ++j) {
    __gm__ uint8_t *gKey = gKey0 + j * kKeyStride;
    __gm__ uint8_t *gSig = gSig0 + j * slh_sha2::kMaxSig;
    __gm__ uint8_t *gAux = gAux0 + j * kAuxStride;
    __gm__ uint32_t *gMeta = gMeta0 + j * kMetaStrideWords;

    const uint32_t meta0 = gMeta[0];
    const uint32_t meta1 = gMeta[1];
    const uint32_t meta2 = gMeta[2];
    const slh_sha2::ParamId id = static_cast<slh_sha2::ParamId>(meta0);
    const uint32_t mode = meta1;
    const uint32_t msgLen = meta2;

#if defined(F205_INTERNAL_OP)
    /* 按目录钉死单一算子：禁止用 meta mode 跨算子调用 */
#if F205_INTERNAL_OP == 0
    if (!(mode == static_cast<uint32_t>(slh_sha2::Mode::Keygen) ||
          mode == static_cast<uint32_t>(slh_sha2::Mode::Wots))) {
        return;
    }
#elif F205_INTERNAL_OP == 2
    if (mode != static_cast<uint32_t>(slh_sha2::Mode::Sign)) {
        return;
    }
#elif F205_INTERNAL_OP == 3
    if (mode != static_cast<uint32_t>(slh_sha2::Mode::Verify)) {
        return;
    }
#endif
#endif
    const slh_sha2::Params prm = slh_sha2::GetParams(id);
    const uint32_t n = prm.n;

/* F205_FACE_WRAP:sha2_keygen */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
    if (mode == static_cast<uint32_t>(slh_sha2::Mode::Keygen)) {
        uint8_t seed3[slh_sha2::kMaxSeedTriple];
        uint8_t pk[slh_sha2::kMaxPk];
        uint8_t sk[slh_sha2::kMaxSk];
        const uint32_t seedBytes = slh_sha2::SeedTriple(prm);
        for (uint32_t i = 0; i < seedBytes; ++i) {
            seed3[i] = gKey[i];
        }
        slh_sha2::KeygenInternal(id, seed3, pk, sk);
        const uint32_t pkB = slh_sha2::PkBytes(prm);
        const uint32_t skB = slh_sha2::SkBytes(prm);
        for (uint32_t i = 0; i < pkB; ++i) {
            gSig[i] = pk[i];
        }
        for (uint32_t i = 0; i < skB; ++i) {
            gAux[i] = sk[i];
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, pkB);
        continue;
    }
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:sha2_wots */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
    if (mode == static_cast<uint32_t>(slh_sha2::Mode::Wots)) {
        uint8_t seed3[slh_sha2::kMaxSeedTriple];
        uint8_t wots[slh_sha2::kMaxN];
        const uint32_t seedBytes = slh_sha2::SeedTriple(prm);
        for (uint32_t i = 0; i < seedBytes; ++i) {
            seed3[i] = gKey[i];
        }
        slh_sha2::WotsPkgenLeaf0(id, seed3, wots);
        for (uint32_t i = 0; i < n; ++i) {
            gSig[i] = wots[i];
        }
        for (uint32_t i = n; i < slh_sha2::PkBytes(prm); ++i) {
            gSig[i] = 0;
        }
        for (uint32_t i = 0; i < slh_sha2::SkBytes(prm); ++i) {
            gAux[i] = 0;
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, n);
        continue;
    }
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:sha2_sign */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)
    if (mode == static_cast<uint32_t>(slh_sha2::Mode::Sign)) {
        uint8_t sk[slh_sha2::kMaxSk];
        uint8_t msg[slh_sha2::kMaxMsg];
        uint8_t addrnd[slh_sha2::kMaxN];
        uint8_t r[slh_sha2::kMaxN];
        uint8_t forsBuf[slh_sha2::kMaxK * (1U + slh_sha2::kMaxA) * slh_sha2::kMaxN];
        uint8_t pkFors[slh_sha2::kMaxN];
        uint8_t sx[slh_sha2::kMaxLen * slh_sha2::kMaxN + slh_sha2::kMaxHp * slh_sha2::kMaxN];
        const uint32_t skB = slh_sha2::SkBytes(prm);
        for (uint32_t i = 0; i < skB; ++i) {
            sk[i] = gKey[i];
        }
        if (msgLen > slh_sha2::kMaxMsg) {
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);
            continue;
        }
        const uint32_t ml = msgLen;
        for (uint32_t i = 0; i < ml; ++i) {
            msg[i] = gAux[i];
        }
        for (uint32_t i = 0; i < n; ++i) {
            addrnd[i] = gAux[slh_sha2::kMaxMsg + i];
        }
        uint64_t iTree = 0;
        uint32_t iLeaf = 0;
        const uint32_t head =
            slh_sha2::SignForsPart(id, sk, msg, ml, addrnd, r, forsBuf, pkFors, &iTree, &iLeaf);
        const uint32_t forsSz = head - n;
        GmWrite(gSig, r, n);
        GmWrite(gSig + n, forsBuf, forsSz);
        const uint32_t sxSz = slh_sha2::XmssSigBytes(prm);
        uint32_t off = head;
        for (uint32_t j = 0; j < prm.d; ++j) {
            slh_sha2::SignHtLayer(id, sk, pkFors, &iTree, &iLeaf, j, sx);
            GmWrite(gSig + off, sx, sxSz);
            off += sxSz;
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, off);
        continue;
    }
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:sha2_verify */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 3)
    if (mode == static_cast<uint32_t>(slh_sha2::Mode::Verify)) {
#if defined(SLH_VERIFY_WOTS_SHARD)
        const uint32_t phase = gMeta[3];
        if (slh_sha2::VerifyWotsShard::IsVerifyShardPhase(phase)) {
            const uint32_t sigLen = slh_sha2::SigBytesFromParams(prm);
            RunVerifyWotsShardPhase(gKey0, gSig0, gAux0, gMeta0, id, msgLen, sigLen, meta0, meta1,
                                    meta2, nCores, phase);
            continue;
        }
#endif
        uint8_t pk[slh_sha2::kMaxPk];
        uint8_t msg[slh_sha2::kMaxMsg];
        uint8_t r[slh_sha2::kMaxN];
        uint8_t forsBuf[slh_sha2::kMaxK * (1U + slh_sha2::kMaxA) * slh_sha2::kMaxN];
        uint8_t pkFors[slh_sha2::kMaxN];
        uint8_t sx[slh_sha2::kMaxLen * slh_sha2::kMaxN + slh_sha2::kMaxHp * slh_sha2::kMaxN];
        uint8_t node[slh_sha2::kMaxN];
        const uint32_t pkB = slh_sha2::PkBytes(prm);
        for (uint32_t i = 0; i < pkB; ++i) {
            pk[i] = gKey[i];
        }
        if (msgLen > slh_sha2::kMaxMsg) {
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);
            continue;
        }
        const uint32_t ml = msgLen;
        for (uint32_t i = 0; i < ml; ++i) {
            msg[i] = gAux[i];
        }
        const uint32_t want = slh_sha2::SigBytesFromParams(prm);
        const uint32_t forsSz = n * prm.k * (1U + prm.a);
        GmRead(r, gSig, n);
        GmRead(forsBuf, gSig + n, forsSz);
        uint64_t iTree = 0;
        uint32_t iLeaf = 0;
        slh_sha2::VerifyForsPart(id, pk, msg, ml, r, forsBuf, pkFors, &iTree, &iLeaf);
        const uint32_t sxSz = slh_sha2::XmssSigBytes(prm);
        for (uint32_t i = 0; i < n; ++i) {
            node[i] = pkFors[i];
        }
        uint32_t off = n + forsSz;
        for (uint32_t j = 0; j < prm.d; ++j) {
            GmRead(sx, gSig + off, sxSz);
            slh_sha2::VerifyHtLayer(id, pk, node, &iTree, &iLeaf, j, sx);
            off += sxSz;
        }
        slh_sha2::Ctx c{};
        slh_sha2::InitFromPk(c, id, pk);
        const uint32_t result =
            (slh_sha2::MemCmp(node, c.pk_root, n) == 0 && off == want) ? 1U : 0U;
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, result);
        continue;
    }
#endif /* F205_INTERNAL_OP face */
    }
}

#ifndef __CCE_KT_TEST__
extern "C" void aiv_slh_sha2_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,
                                uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta, uint32_t nCores,
                                uint32_t batchK)
{
    aiv_slh_sha2<<<blockDim, l2ctrl, stream>>>(keybuf, sigbuf, auxbuf, meta, nCores, batchK);
}
#endif
