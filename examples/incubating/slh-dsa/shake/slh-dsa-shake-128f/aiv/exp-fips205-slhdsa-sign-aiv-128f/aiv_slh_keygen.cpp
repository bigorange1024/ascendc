/**
 * @file aiv_slh_keygen.cpp
 * @brief AscendC AIV：SLH-DSA-SHAKE 六参数 KeyGen / WOTS / Sign / Verify。
 *
 * MULTI_INST=N → blockDim=N；BATCH_INST=K → 每 AIV 连续完成 K 份完整用例。
 * 总槽位数 T=N·K；AIV[bid] 处理 slot = bid·K + j（j=0..K-1）。
 *
 * Sign（K>1）：跨签名批 FORS_PRF + FORS auth/ForsNode；HT 仍按签名推进。
 * 缓冲按槽步进：key@128 · aux@160 · sig@kMaxSig · meta@32。
 */
#include "kernel_operator.h"
#include "slh_shake_keygen.hpp"

#include <cstdint>

namespace slh_shake {

__attribute__((noinline)) __aicore__ void ForsNodeCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *nodesOut,
                                                              uint32_t nodeStride, const uint32_t *iArr,
                                                              uint32_t z)
{
    if (K == 0U || K > kMaxBatchInst) {
        return;
    }
    const uint32_t n = ctxs[0].prm.n;
    uint8_t h[kMaxBatchInst][kMaxA][kN];
    int32_t p[kMaxBatchInst];
    uint32_t idx[kMaxBatchInst];
    uint8_t cur[kMaxBatchInst][kN];
    for (uint32_t j = 0; j < K; ++j) {
        p[j] = -1;
        idx[j] = iArr[j] << z;
    }
    const uint32_t leaves = 1U << z;
    /* ProcessInline 行距必须等于本次 msgBytes：F/PRF=64，HashH=80 */
    const uint32_t strideF = kForsPrfMsgF;
    const uint32_t strideH = kForsHMsg;

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * kForsHMsg));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();

    for (uint32_t leaf = 0; leaf < leaves; ++leaf) {
        for (uint32_t j = 0; j < K; ++j) {
            AdrsSetTreeIndex(ctxs[j], idx[j]);
            AdrsSetType(ctxs[j], ADRS_FORS_PRF);
            AdrsSetTreeHeight(ctxs[j], 0U);
            ForsHashFPackRow(xUb, j, strideF, ctxs[j].pk_seed, ctxs[j].adrs.u8, ctxs[j].sk_seed);
        }
        ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, kForsPrfMsgF);
        for (uint32_t j = 0; j < K; ++j) {
            for (uint32_t t = 0; t < n; ++t) {
                cur[j][t] = yUb.GetValue(j * n + t);
            }
            AdrsSetType(ctxs[j], ADRS_FORS_TREE);
            ForsHashFPackRow(xUb, j, strideF, ctxs[j].pk_seed, ctxs[j].adrs.u8, cur[j]);
        }
        ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, kForsPrfMsgF);

        for (uint32_t j = 0; j < K; ++j) {
            uint8_t *dst = (p[j] >= 0) ? h[j][p[j]] : (nodesOut + j * nodeStride);
            p[j]++;
            for (uint32_t t = 0; t < n; ++t) {
                dst[t] = yUb.GetValue(j * n + t);
            }
        }

        for (uint32_t kk = 0; (leaf >> kk) & 1U; ++kk) {
            for (uint32_t j = 0; j < K; ++j) {
                AdrsSetTreeHeight(ctxs[j], kk + 1U);
                AdrsSetTreeIndex(ctxs[j], idx[j] >> (kk + 1U));
                p[j]--;
                uint8_t *left = (p[j] > 0) ? h[j][p[j] - 1] : (nodesOut + j * nodeStride);
                const uint8_t *right = h[j][p[j]];
                ForsHashHPackRow(xUb, j, strideH, ctxs[j].pk_seed, ctxs[j].adrs.u8, left, right);
            }
            ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, kForsHMsg);
            for (uint32_t j = 0; j < K; ++j) {
                uint8_t *left = (p[j] > 0) ? h[j][p[j] - 1] : (nodesOut + j * nodeStride);
                for (uint32_t t = 0; t < n; ++t) {
                    left[t] = yUb.GetValue(j * n + t);
                }
            }
        }
        for (uint32_t j = 0; j < K; ++j) {
            idx[j]++;
        }
    }
}

__attribute__((noinline)) __aicore__ uint32_t ForsAssembleAuthCrossBatchK(Ctx *ctxs, uint32_t K,
                                                                          __gm__ uint8_t *const *forsGm,
                                                                          const uint8_t *secrets,
                                                                          const uint32_t *viAll)
{
    const uint32_t n = ctxs[0].prm.n;
    const uint32_t a = ctxs[0].prm.a;
    const uint32_t kTrees = ctxs[0].prm.k;
    uint8_t nodeTmp[kMaxBatchInst * kN];
    uint32_t iArr[kMaxBatchInst];
    uint32_t off = 0U;

    for (uint32_t i = 0; i < kTrees; ++i) {
        for (uint32_t j = 0; j < K; ++j) {
            const uint8_t *sec = secrets + (j * kTrees + i) * n;
            for (uint32_t t = 0; t < n; ++t) {
                forsGm[j][off + t] = sec[t];
            }
        }
        off += n;
        for (uint32_t hgt = 0; hgt < a; ++hgt) {
            for (uint32_t j = 0; j < K; ++j) {
                const uint32_t *vi = viAll + j * kMaxK;
                const uint32_t s = (vi[i] >> hgt) ^ 1U;
                iArr[j] = (i << (a - hgt)) + s;
            }
            ForsNodeCrossBatchK(ctxs, K, nodeTmp, n, iArr, hgt);
            for (uint32_t j = 0; j < K; ++j) {
                for (uint32_t t = 0; t < n; ++t) {
                    forsGm[j][off + t] = nodeTmp[j * n + t];
                }
            }
            off += n;
        }
    }
    return n * kTrees * (1U + a);
}

}  // namespace slh_shake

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

/* noinline：避免各 mode 大栈缓冲被内联进同一帧超过 AICore 32KB。 */
__attribute__((noinline)) __aicore__ void RunKeygenSlot(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig,
                                                         __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
                                                         slh_shake::ParamId id,
                                                         const slh_shake::Params &prm, uint32_t meta0,
                                                         uint32_t meta1, uint32_t meta2)
{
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
}

__attribute__((noinline)) __aicore__ void RunWotsSlot(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig,
                                                       __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
                                                       slh_shake::ParamId id,
                                                       const slh_shake::Params &prm, uint32_t n,
                                                       uint32_t meta0, uint32_t meta1, uint32_t meta2)
{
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
}

__attribute__((noinline)) __aicore__ void RunSignSlotSerial(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
    slh_shake::ParamId id, const slh_shake::Params &prm, uint32_t n, uint32_t msgLen, uint32_t meta0,
    uint32_t meta1, uint32_t meta2)
{
    uint8_t sk[slh_shake::kMaxSk];
    uint8_t msg[slh_shake::kMaxMsg];
    uint8_t addrnd[slh_shake::kMaxN];
    uint8_t r[slh_shake::kMaxN];
    /* 128 档 fors 最大按 kN；避免 kMaxN 把串行 Sign 顶破 32KB。 */
    uint8_t forsBuf[slh_shake::kMaxK * (1U + slh_shake::kMaxA) * slh_shake::kN];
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
}

/**
 * K>1 Sign：R/digest → 横切 FORS_PRF → 横切 FORS auth(ForsNode) → 逐份 HT。
 * 槽位指针已按 slot 基址传入（数组长度 = K）。
 */
/**
 * 批 Sign：按 tile≤kBatchTile 横切 FORS_PRF + auth，控制栈峰值。
 * secrets 仅覆盖一个 tile（默认 2），K=8 时分 4 轮。
 */
constexpr uint32_t kBatchTile = 2U;

__attribute__((noinline)) __aicore__ void RunSignBatchK(
    __gm__ uint8_t *gKeys[], __gm__ uint8_t *gSigs[], __gm__ uint8_t *gAuxs[],
    __gm__ uint32_t *gMetas[], slh_shake::ParamId id, const slh_shake::Params &prm, uint32_t n,
    uint32_t msgLen, uint32_t meta0, uint32_t meta1, uint32_t meta2, uint32_t K)
{
    uint8_t sk[kBatchTile][slh_shake::kMaxSk];
    uint8_t msg[kBatchTile][slh_shake::kMaxMsg];
    uint8_t addrnd[kBatchTile][slh_shake::kMaxN];
    uint8_t r[kBatchTile][slh_shake::kMaxN];
    uint8_t digests[kBatchTile * slh_shake::kMaxM];
    uint8_t secrets[kBatchTile * slh_shake::kMaxK * slh_shake::kN];
    uint32_t viAll[kBatchTile * slh_shake::kMaxK];
    uint8_t forsBuf[slh_shake::kMaxK * (1U + slh_shake::kMaxA) * slh_shake::kN];
    uint8_t pkFors[slh_shake::kMaxN];
    uint8_t sx[slh_shake::kMaxLen * slh_shake::kMaxN + slh_shake::kMaxHp * slh_shake::kMaxN];
    slh_shake::Ctx ctxs[kBatchTile];
    uint64_t iTree[kBatchTile];
    uint32_t iLeaf[kBatchTile];
    __gm__ uint8_t *tileKeys[kBatchTile];
    __gm__ uint8_t *tileSigs[kBatchTile];
    __gm__ uint8_t *tileAuxs[kBatchTile];
    __gm__ uint32_t *tileMetas[kBatchTile];
    __gm__ uint8_t *forsGm[kBatchTile];

    const uint32_t skB = slh_shake::SkBytes(prm);
    const uint32_t ml = (msgLen > slh_shake::kMaxMsg) ? slh_shake::kMaxMsg : msgLen;
    const uint32_t sxSz = slh_shake::XmssSigBytes(prm);

    for (uint32_t base = 0; base < K; base += kBatchTile) {
        uint32_t tile = K - base;
        if (tile > kBatchTile) {
            tile = kBatchTile;
        }
        for (uint32_t j = 0; j < tile; ++j) {
            tileKeys[j] = gKeys[base + j];
            tileSigs[j] = gSigs[base + j];
            tileAuxs[j] = gAuxs[base + j];
            tileMetas[j] = gMetas[base + j];
            forsGm[j] = tileSigs[j] + n;
            for (uint32_t i = 0; i < skB; ++i) {
                sk[j][i] = tileKeys[j][i];
            }
            for (uint32_t i = 0; i < ml; ++i) {
                msg[j][i] = tileAuxs[j][i];
            }
            for (uint32_t i = 0; i < n; ++i) {
                addrnd[j][i] = tileAuxs[j][slh_shake::kMaxMsg + i];
            }
            slh_shake::InitFromSk(ctxs[j], id, sk[j]);
            slh_shake::HashPrfMsg(ctxs[j], r[j], addrnd[j], msg[j], ml);
            slh_shake::HashHMsg(ctxs[j], digests + j * slh_shake::kMaxM, r[j], msg[j], ml);
            slh_shake::SplitDigest(ctxs[j], &iTree[j], &iLeaf[j], digests + j * slh_shake::kMaxM);
            slh_shake::AdrsZero(ctxs[j]);
            slh_shake::AdrsSetTreeAddress(ctxs[j], iTree[j]);
            slh_shake::AdrsSetTypeClearNotKp(ctxs[j], slh_shake::ADRS_FORS_TREE);
            slh_shake::AdrsSetKeyPair(ctxs[j], iLeaf[j]);
            GmWrite(tileSigs[j], r[j], n);
        }

        slh_shake::ForsPrfCrossBatchK(ctxs, digests, slh_shake::kMaxM, tile, secrets, viAll);
        const uint32_t forsSz =
            slh_shake::ForsAssembleAuthCrossBatchK(ctxs, tile, forsGm, secrets, viAll);

        for (uint32_t j = 0; j < tile; ++j) {
            GmRead(forsBuf, forsGm[j], forsSz);
            slh_shake::ForsPkFromSig(ctxs[j], pkFors, forsBuf, digests + j * slh_shake::kMaxM);
            uint32_t off = n + forsSz;
            for (uint32_t layer = 0; layer < prm.d; ++layer) {
                slh_shake::SignHtLayer(id, sk[j], pkFors, &iTree[j], &iLeaf[j], layer, sx);
                GmWrite(tileSigs[j] + off, sx, sxSz);
                off += sxSz;
            }
            WriteMetaSlot32(tileMetas[j], meta0, meta1, meta2, off);
        }
    }
}

__attribute__((noinline)) __aicore__ void RunVerifySlot(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
    slh_shake::ParamId id, const slh_shake::Params &prm, uint32_t n, uint32_t msgLen, uint32_t meta0,
    uint32_t meta1, uint32_t meta2)
{
    uint8_t pk[slh_shake::kMaxPk];
    uint8_t msg[slh_shake::kMaxMsg];
    uint8_t r[slh_shake::kMaxN];
    uint8_t forsBuf[slh_shake::kMaxK * (1U + slh_shake::kMaxA) * slh_shake::kN];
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
}
} // namespace

extern "C" __global__ __aicore__ void aiv_slh_keygen(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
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
    if (batchK > slh_shake::kMaxBatchInst) {
        batchK = slh_shake::kMaxBatchInst;
    }

    const uint32_t slot0 = bid * batchK;
    __gm__ uint8_t *gKey0 = reinterpret_cast<__gm__ uint8_t *>(keybuf) + slot0 * kKeyStride;
    __gm__ uint8_t *gSig0 =
        reinterpret_cast<__gm__ uint8_t *>(sigbuf) + slot0 * slh_shake::kMaxSig;
    __gm__ uint8_t *gAux0 = reinterpret_cast<__gm__ uint8_t *>(auxbuf) + slot0 * kAuxStride;
    __gm__ uint32_t *gMeta0 =
        reinterpret_cast<__gm__ uint32_t *>(meta) + slot0 * kMetaStrideWords;

    const uint32_t meta0 = gMeta0[0];
    const uint32_t meta1 = gMeta0[1];
    const uint32_t meta2 = gMeta0[2];
    const slh_shake::ParamId id = static_cast<slh_shake::ParamId>(meta0);
    const uint32_t mode = meta1;
    const uint32_t msgLen = meta2;
    const slh_shake::Params prm = slh_shake::GetParams(id);
    const uint32_t n = prm.n;

    if (mode == static_cast<uint32_t>(slh_shake::Mode::Sign) && batchK > 1U) {
        __gm__ uint8_t *gKeys[slh_shake::kMaxBatchInst];
        __gm__ uint8_t *gSigs[slh_shake::kMaxBatchInst];
        __gm__ uint8_t *gAuxs[slh_shake::kMaxBatchInst];
        __gm__ uint32_t *gMetas[slh_shake::kMaxBatchInst];
        for (uint32_t j = 0; j < batchK; ++j) {
            gKeys[j] = gKey0 + j * kKeyStride;
            gSigs[j] = gSig0 + j * slh_shake::kMaxSig;
            gAuxs[j] = gAux0 + j * kAuxStride;
            gMetas[j] = gMeta0 + j * kMetaStrideWords;
        }
        RunSignBatchK(gKeys, gSigs, gAuxs, gMetas, id, prm, n, msgLen, meta0, meta1, meta2, batchK);
        return;
    }

    for (uint32_t j = 0; j < batchK; ++j) {
        __gm__ uint8_t *gKey = gKey0 + j * kKeyStride;
        __gm__ uint8_t *gSig = gSig0 + j * slh_shake::kMaxSig;
        __gm__ uint8_t *gAux = gAux0 + j * kAuxStride;
        __gm__ uint32_t *gMeta = gMeta0 + j * kMetaStrideWords;

        if (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen)) {
            RunKeygenSlot(gKey, gSig, gAux, gMeta, id, prm, meta0, meta1, meta2);
        } else if (mode == static_cast<uint32_t>(slh_shake::Mode::Wots)) {
            RunWotsSlot(gKey, gSig, gAux, gMeta, id, prm, n, meta0, meta1, meta2);
        } else if (mode == static_cast<uint32_t>(slh_shake::Mode::Sign)) {
            RunSignSlotSerial(gKey, gSig, gAux, gMeta, id, prm, n, msgLen, meta0, meta1, meta2);
        } else if (mode == static_cast<uint32_t>(slh_shake::Mode::Verify)) {
            RunVerifySlot(gKey, gSig, gAux, gMeta, id, prm, n, msgLen, meta0, meta1, meta2);
        }
    }
}

#ifndef __CCE_KT_TEST__
extern "C" void aiv_slh_keygen_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,
                                uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta, uint32_t nCores,
                                uint32_t batchK)
{
    aiv_slh_keygen<<<blockDim, l2ctrl, stream>>>(keybuf, sigbuf, auxbuf, meta, nCores, batchK);
}
#endif
