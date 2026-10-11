/**
 * @file aiv_slh_keygen.cpp
 * @brief AscendC AIV：SLH-DSA-SHAKE 六参数 KeyGen / WOTS / Sign / Verify。
 *
 * MULTI_INST：blockDim=N；AIV[bid] 跑第 bid 份完整用例（bid≥nInst 则 return）。
 * 缓冲按实例步进：key@128 · aux@160 · sig@kMaxSig · meta@32。
 *
 * meta 槽 32B：[0]=ParamId [1]=Mode [2]=msg_len [3]=out_len 或 verify 结果。
 * 写出用 WriteMetaSlot32（禁标量写 meta[3]）。
 *
 * Sign/Verify：σ 分段经 GM 吞吐，栈上仅 FORS + 单层 XMSS（σ_max=49856 > AICore 32KB）。
 */
#include "kernel_operator.h"
#include "slh_shake_keygen.hpp"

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

extern "C" __global__ __aicore__ void aiv_slh_keygen(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
                                                   GM_ADDR meta, uint32_t nInst)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (g_coreType == AscendC::AIC) {
        return;
    }
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nInst) {
        return;
    }

    __gm__ uint8_t *gKey = reinterpret_cast<__gm__ uint8_t *>(keybuf) + bid * kKeyStride;
    __gm__ uint8_t *gSig =
        reinterpret_cast<__gm__ uint8_t *>(sigbuf) + bid * slh_shake::kMaxSig;
    __gm__ uint8_t *gAux = reinterpret_cast<__gm__ uint8_t *>(auxbuf) + bid * kAuxStride;
    __gm__ uint32_t *gMeta =
        reinterpret_cast<__gm__ uint32_t *>(meta) + bid * kMetaStrideWords;

    const uint32_t meta0 = gMeta[0];
    const uint32_t meta1 = gMeta[1];
    const uint32_t meta2 = gMeta[2];
    const slh_shake::ParamId id = static_cast<slh_shake::ParamId>(meta0);
    const uint32_t mode = meta1;
    const uint32_t msgLen = meta2;
    const slh_shake::Params prm = slh_shake::GetParams(id);
    const uint32_t n = prm.n;

    if (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen)) {
        uint8_t seed3[slh_shake::kMaxSeedTriple];
        uint8_t pk[slh_shake::kMaxPk];
        uint8_t sk[slh_shake::kMaxSk];
        const uint32_t seedBytes = slh_shake::SeedTriple(prm);
        for (uint32_t i = 0; i < seedBytes; ++i) {
            seed3[i] = gKey[i];
        }
        slh_shake::KeygenInternal(id, seed3, pk, sk);
        const uint32_t pkB = slh_shake::PkBytes(prm);
        const uint32_t skB = slh_shake::SkBytes(prm);
        for (uint32_t i = 0; i < pkB; ++i) {
            gSig[i] = pk[i];
        }
        for (uint32_t i = 0; i < skB; ++i) {
            gAux[i] = sk[i];
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, pkB);
        return;
    }

    if (mode == static_cast<uint32_t>(slh_shake::Mode::Wots)) {
        uint8_t seed3[slh_shake::kMaxSeedTriple];
        uint8_t wots[slh_shake::kMaxN];
        const uint32_t seedBytes = slh_shake::SeedTriple(prm);
        for (uint32_t i = 0; i < seedBytes; ++i) {
            seed3[i] = gKey[i];
        }
        slh_shake::WotsPkgenLeaf0(id, seed3, wots);
        for (uint32_t i = 0; i < n; ++i) {
            gSig[i] = wots[i];
        }
        for (uint32_t i = n; i < slh_shake::PkBytes(prm); ++i) {
            gSig[i] = 0;
        }
        for (uint32_t i = 0; i < slh_shake::SkBytes(prm); ++i) {
            gAux[i] = 0;
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, n);
        return;
    }

    if (mode == static_cast<uint32_t>(slh_shake::Mode::Sign)) {
        uint8_t sk[slh_shake::kMaxSk];
        uint8_t msg[slh_shake::kMaxMsg];
        uint8_t addrnd[slh_shake::kMaxN];
        uint8_t r[slh_shake::kMaxN];
        uint8_t forsBuf[slh_shake::kMaxK * (1U + slh_shake::kMaxA) * slh_shake::kMaxN];
        uint8_t pkFors[slh_shake::kMaxN];
        uint8_t sx[slh_shake::kMaxLen * slh_shake::kMaxN + slh_shake::kMaxHp * slh_shake::kMaxN];
        const uint32_t skB = slh_shake::SkBytes(prm);
        for (uint32_t i = 0; i < skB; ++i) {
            sk[i] = gKey[i];
        }
        const uint32_t ml = (msgLen > slh_shake::kMaxMsg) ? slh_shake::kMaxMsg : msgLen;
        for (uint32_t i = 0; i < ml; ++i) {
            msg[i] = gAux[i];
        }
        for (uint32_t i = 0; i < n; ++i) {
            addrnd[i] = gAux[slh_shake::kMaxMsg + i];
        }
        uint64_t iTree = 0;
        uint32_t iLeaf = 0;
        const uint32_t head =
            slh_shake::SignForsPart(id, sk, msg, ml, addrnd, r, forsBuf, pkFors, &iTree, &iLeaf);
        const uint32_t forsSz = head - n;
        GmWrite(gSig, r, n);
        GmWrite(gSig + n, forsBuf, forsSz);
        const uint32_t sxSz = slh_shake::XmssSigBytes(prm);
        uint32_t off = head;
        for (uint32_t j = 0; j < prm.d; ++j) {
            slh_shake::SignHtLayer(id, sk, pkFors, &iTree, &iLeaf, j, sx);
            GmWrite(gSig + off, sx, sxSz);
            off += sxSz;
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, off);
        return;
    }

    if (mode == static_cast<uint32_t>(slh_shake::Mode::Verify)) {
        uint8_t pk[slh_shake::kMaxPk];
        uint8_t msg[slh_shake::kMaxMsg];
        uint8_t r[slh_shake::kMaxN];
        uint8_t forsBuf[slh_shake::kMaxK * (1U + slh_shake::kMaxA) * slh_shake::kMaxN];
        uint8_t pkFors[slh_shake::kMaxN];
        uint8_t sx[slh_shake::kMaxLen * slh_shake::kMaxN + slh_shake::kMaxHp * slh_shake::kMaxN];
        uint8_t node[slh_shake::kMaxN];
        const uint32_t pkB = slh_shake::PkBytes(prm);
        for (uint32_t i = 0; i < pkB; ++i) {
            pk[i] = gKey[i];
        }
        const uint32_t ml = (msgLen > slh_shake::kMaxMsg) ? slh_shake::kMaxMsg : msgLen;
        for (uint32_t i = 0; i < ml; ++i) {
            msg[i] = gAux[i];
        }
        const uint32_t want = slh_shake::SigBytesFromParams(prm);
        const uint32_t forsSz = n * prm.k * (1U + prm.a);
        GmRead(r, gSig, n);
        GmRead(forsBuf, gSig + n, forsSz);
        uint64_t iTree = 0;
        uint32_t iLeaf = 0;
        slh_shake::VerifyForsPart(id, pk, msg, ml, r, forsBuf, pkFors, &iTree, &iLeaf);
        const uint32_t sxSz = slh_shake::XmssSigBytes(prm);
        for (uint32_t i = 0; i < n; ++i) {
            node[i] = pkFors[i];
        }
        uint32_t off = n + forsSz;
        for (uint32_t j = 0; j < prm.d; ++j) {
            GmRead(sx, gSig + off, sxSz);
            slh_shake::VerifyHtLayer(id, pk, node, &iTree, &iLeaf, j, sx);
            off += sxSz;
        }
        slh_shake::Ctx c{};
        slh_shake::InitFromPk(c, id, pk);
        const uint32_t result =
            (slh_shake::MemCmp(node, c.pk_root, n) == 0 && off == want) ? 1U : 0U;
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, result);
        return;
    }
}

#ifndef __CCE_KT_TEST__
extern "C" void aiv_slh_keygen_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,
                                uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta, uint32_t nInst)
{
    aiv_slh_keygen<<<blockDim, l2ctrl, stream>>>(keybuf, sigbuf, auxbuf, meta, nInst);
}
#endif
