/**
 * @file aiv_slh_keygen.cpp
 * @brief AscendC AIV：SLH-DSA-SHAKE internal 算子（编译面按 F205_INTERNAL_OP 裁剪）。
 *
 * MULTI_INST=N → blockDim=N；BATCH_INST=K → 每 AIV 连续完成 K 份完整用例。
 * 总槽位数 T=N·K；AIV[bid] 处理 slot = bid·K + j（j=0..K-1）。
 *
 * Sign（K>1）：跨签名批 FORS_PRF + FORS auth + HT/XmssNode + WotsSign + XmssPkFromSig。
 * KeyGen（K>1）：跨槽批 XmssNode（顶层 XMSS 根）。
 * Verify（K>1）：跨槽批 ForsPkFromSig + 逐层 XmssPkFromSig。
 * 缓冲按槽步进：key@128 · aux@160 · sig@kMaxSig · meta@32。
 */
#include "kernel_operator.h"
/* ------------------------------------------------------------------------- */
/* 950PR GM I/O：裸 `__gm__` 标量店对 Host 不可见（同 cube TraceMark）。     */
/* uint32×8 DataCopy；对齐用「base+offset」算术，禁把 `__gm__` 指针转整数。 */
/* ------------------------------------------------------------------------- */
__aicore__ inline void GmWriteAt(__gm__ uint8_t *base, uint32_t offset, const uint8_t *src,
                                 uint32_t n)
{
    /* base 须 32B 对齐（key/sig/aux/meta 槽基址）。 */
    if (n == 0U) {
        return;
    }
    constexpr uint32_t kWin = 32U;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kWin);
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    uint32_t done = 0U;
    while (done < n) {
        const uint32_t absOff = offset + done;
        const uint32_t mis = absOff & (kWin - 1U);
        const uint32_t winOff = absOff - mis;
        AscendC::GlobalTensor<uint32_t> gt;
        gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(base + winOff), 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(ub, gt, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        uint32_t chunk = kWin - mis;
        if (chunk > (n - done)) {
            chunk = n - done;
        }
        for (uint32_t i = 0; i < chunk; ++i) {
            const uint32_t bi = mis + i;
            const int32_t wi = static_cast<int32_t>(bi / 4U);
            const uint32_t sh = (bi % 4U) * 8U;
            uint32_t w = ub.GetValue(wi);
            w = (w & ~(static_cast<uint32_t>(0xFFU) << sh)) |
                (static_cast<uint32_t>(src[done + i]) << sh);
            ub.SetValue(wi, w);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(gt, ub, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        done += chunk;
    }
}

__aicore__ inline void GmReadAt(uint8_t *dst, __gm__ uint8_t *base, uint32_t offset, uint32_t n)
{
    if (n == 0U) {
        return;
    }
    constexpr uint32_t kWin = 32U;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kWin);
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    uint32_t done = 0U;
    while (done < n) {
        const uint32_t absOff = offset + done;
        const uint32_t mis = absOff & (kWin - 1U);
        const uint32_t winOff = absOff - mis;
        AscendC::GlobalTensor<uint32_t> gt;
        gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(base + winOff), 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(ub, gt, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        uint32_t chunk = kWin - mis;
        if (chunk > (n - done)) {
            chunk = n - done;
        }
        for (uint32_t i = 0; i < chunk; ++i) {
            const uint32_t bi = mis + i;
            const int32_t wi = static_cast<int32_t>(bi / 4U);
            const uint32_t sh = (bi % 4U) * 8U;
            const uint32_t w = ub.GetValue(wi);
            dst[done + i] = static_cast<uint8_t>((w >> sh) & 0xFFU);
        }
        done += chunk;
    }
}

__aicore__ inline void GmWrite(__gm__ uint8_t *dst, const uint8_t *src, uint32_t n)
{
    /* dst 为 32B 对齐槽基址。 */
    GmWriteAt(dst, 0U, src, n);
}

__aicore__ inline void GmRead(uint8_t *dst, __gm__ uint8_t *src, uint32_t n)
{
    GmReadAt(dst, src, 0U, n);
}

__aicore__ inline void GmFillZeroAt(__gm__ uint8_t *base, uint32_t offset, uint32_t n)
{
    if (n == 0U) {
        return;
    }
    constexpr uint32_t kWin = 32U;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kWin);
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    uint32_t done = 0U;
    while (done < n) {
        const uint32_t absOff = offset + done;
        const uint32_t mis = absOff & (kWin - 1U);
        const uint32_t winOff = absOff - mis;
        AscendC::GlobalTensor<uint32_t> gt;
        gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(base + winOff), 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(ub, gt, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        uint32_t chunk = kWin - mis;
        if (chunk > (n - done)) {
            chunk = n - done;
        }
        for (uint32_t i = 0; i < chunk; ++i) {
            const uint32_t bi = mis + i;
            const int32_t wi = static_cast<int32_t>(bi / 4U);
            const uint32_t sh = (bi % 4U) * 8U;
            uint32_t w = ub.GetValue(wi);
            w = w & ~(static_cast<uint32_t>(0xFFU) << sh);
            ub.SetValue(wi, w);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(gt, ub, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        done += chunk;
    }
}

__aicore__ inline void GmFillZero(__gm__ uint8_t *dst, uint32_t n)
{
    GmFillZeroAt(dst, 0U, n);
}

#include "f205_slhdsa_internal/device_msg.hpp"
#include "slh_shake_keygen.hpp"
#if defined(SLH_WOTS_LEAF_SHARD)
#include "slh_wots_leaf_shard_pk.hpp"
#endif
#if defined(SLH_XMSS_AUTH_SHARD)
#include "slh_xmss_auth_shard_pk.hpp"
#endif
#if defined(SLH_SIGN_AUTH_SHARD)
#include "slh_sign_auth_shard.hpp"
#endif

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
            GmWriteAt(forsGm[j] , off, sec, n);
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
                GmWriteAt(forsGm[j] , off, nodeTmp + j * n, n);
            }
            off += n;
        }
    }
    return n * kTrees * (1U + a);
}

__attribute__((noinline)) __aicore__ void XmssNodeCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *nodesOut,
                                                              uint32_t nodeStride, const uint32_t *iArr,
                                                              uint32_t z)
{
    if (K == 0U || K > kHtCrossTile) {
        return;
    }
    const uint32_t n = ctxs[0].prm.n;
    const uint32_t len = Len(n);
    if (n != kN || len != kWotsLen128) {
        /* B2 批路径仅 SHAKE-128；其它参数回退标量 */
        for (uint32_t j = 0; j < K; ++j) {
            XmssNode(ctxs[j], nodesOut + j * nodeStride, iArr[j], z);
        }
        return;
    }

    uint8_t h[kHtCrossTile][kMaxHp][kN];
    int32_t p[kHtCrossTile];
    uint32_t idx[kHtCrossTile];
    for (uint32_t j = 0; j < K; ++j) {
        p[j] = -1;
        idx[j] = iArr[j] << z;
    }
    const uint32_t leaves = 1U << z;
    const uint32_t fBatch = K * len;
    const uint32_t strideF = kForsPrfMsgF;
    const uint32_t strideH = kForsHMsg;
    const uint32_t strideT = kWotsMsgT128;
    const uint32_t w1 = kW - 1U;

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> chainBuf;
    const uint32_t xBytesF = kHtCrossFBatchMax * kForsPrfMsgF;
    const uint32_t xBytesT = kHtCrossTile * kWotsMsgT128;
    const uint32_t xBytes = (xBytesF > xBytesT) ? xBytesF : xBytesT;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(xBytes));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * kN));
    pipe.InitBuffer(chainBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> chainUb = chainBuf.Get<uint8_t>();

    for (uint32_t leaf = 0; leaf < leaves; ++leaf) {
        for (uint32_t j = 0; j < K; ++j) {
            AdrsSetKeyPair(ctxs[j], idx[j]);
        }

        uint32_t row = 0U;
        for (uint32_t j = 0; j < K; ++j) {
            for (uint32_t k = 0; k < len; ++k) {
                AdrsSetType(ctxs[j], ADRS_WOTS_PRF);
                AdrsSetChain(ctxs[j], k);
                AdrsSetTreeIndex(ctxs[j], 0U);
                ForsHashFPackRow(xUb, row, strideF, ctxs[j].pk_seed, ctxs[j].adrs.u8, ctxs[j].sk_seed);
                row++;
            }
        }
        ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, fBatch, kForsPrfMsgF);
        for (uint32_t i = 0; i < fBatch * n; ++i) {
            chainUb.SetValue(i, yUb.GetValue(i));
        }

        for (uint32_t step = 0; step < w1; ++step) {
            row = 0U;
            for (uint32_t j = 0; j < K; ++j) {
                for (uint32_t k = 0; k < len; ++k) {
                    AdrsSetType(ctxs[j], ADRS_WOTS_HASH);
                    AdrsSetChain(ctxs[j], k);
                    AdrsSetHashAddress(ctxs[j], step);
                    uint8_t m1[kN];
                    const uint32_t cbase = (j * len + k) * n;
                    for (uint32_t t = 0; t < n; ++t) {
                        m1[t] = chainUb.GetValue(cbase + t);
                    }
                    ForsHashFPackRow(xUb, row, strideF, ctxs[j].pk_seed, ctxs[j].adrs.u8, m1);
                    row++;
                }
            }
            ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, fBatch, kForsPrfMsgF);
            for (uint32_t i = 0; i < fBatch * n; ++i) {
                chainUb.SetValue(i, yUb.GetValue(i));
            }
        }

        for (uint32_t j = 0; j < K; ++j) {
            AdrsSetTypeClearNotKp(ctxs[j], ADRS_WOTS_PK);
            const uint32_t base = j * strideT;
            for (uint32_t t = 0; t < n; ++t) {
                xUb.SetValue(base + t, ctxs[j].pk_seed[t]);
            }
            for (uint32_t t = 0; t < 32U; ++t) {
                xUb.SetValue(base + n + t, ctxs[j].adrs.u8[t]);
            }
            const uint32_t cbase = j * len * n;
            for (uint32_t t = 0; t < len * n; ++t) {
                xUb.SetValue(base + n + 32U + t, chainUb.GetValue(cbase + t));
            }
        }
        ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, strideT);

        for (uint32_t j = 0; j < K; ++j) {
            uint8_t *dst = (p[j] >= 0) ? h[j][p[j]] : (nodesOut + j * nodeStride);
            p[j]++;
            for (uint32_t t = 0; t < n; ++t) {
                dst[t] = yUb.GetValue(j * n + t);
            }
        }

        for (uint32_t kk = 0; (leaf >> kk) & 1U; ++kk) {
            for (uint32_t j = 0; j < K; ++j) {
                AdrsSetTypeClear(ctxs[j], ADRS_TREE);
                AdrsSetTreeHeight(ctxs[j], kk + 1U);
                AdrsSetTreeIndex(ctxs[j], idx[j] >> (kk + 1U));
                p[j]--;
                uint8_t *left = (p[j] >= 1) ? h[j][p[j] - 1] : (nodesOut + j * nodeStride);
                const uint8_t *right = h[j][p[j]];
                ForsHashHPackRow(xUb, j, strideH, ctxs[j].pk_seed, ctxs[j].adrs.u8, left, right);
            }
            ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, kForsHMsg);
            for (uint32_t j = 0; j < K; ++j) {
                uint8_t *left = (p[j] >= 1) ? h[j][p[j] - 1] : (nodesOut + j * nodeStride);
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

__attribute__((noinline)) __aicore__ void WotsSignCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *sxOut,
                                                              uint32_t sxStride, const uint8_t *msgs,
                                                              uint32_t msgStride)
{
    if (K == 0U || K > kHtCrossTile) {
        return;
    }
    const uint32_t n = ctxs[0].prm.n;
    const uint32_t len = Len(n);
    if (n != kN || len != kWotsLen128) {
        for (uint32_t j = 0; j < K; ++j) {
            WotsSign(ctxs[j], sxOut + j * sxStride, msgs + j * msgStride);
        }
        return;
    }

    uint32_t vm[kHtCrossTile][kWotsLen128];
    uint32_t actJ[kHtCrossFBatchMax];
    uint32_t actK[kHtCrossFBatchMax];
    for (uint32_t j = 0; j < K; ++j) {
        WotsCsum(ctxs[j], vm[j], msgs + j * msgStride);
    }

    const uint32_t strideF = kForsPrfMsgF;
    const uint32_t fBatchAll = K * len;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> chainBuf;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * kForsPrfMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * kN));
    pipe.InitBuffer(chainBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * kN));
    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> chainUb = chainBuf.Get<uint8_t>();

    uint32_t row = 0U;
    for (uint32_t j = 0; j < K; ++j) {
        for (uint32_t k = 0; k < len; ++k) {
            AdrsSetType(ctxs[j], ADRS_WOTS_PRF);
            AdrsSetChain(ctxs[j], k);
            AdrsSetTreeIndex(ctxs[j], 0U);
            ForsHashFPackRow(xUb, row, strideF, ctxs[j].pk_seed, ctxs[j].adrs.u8, ctxs[j].sk_seed);
            row++;
        }
    }
    ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, fBatchAll, kForsPrfMsgF);
    for (uint32_t i = 0; i < fBatchAll * n; ++i) {
        chainUb.SetValue(i, yUb.GetValue(i));
    }
    for (uint32_t j = 0; j < K; ++j) {
        for (uint32_t k = 0; k < len; ++k) {
            if (vm[j][k] == 0U) {
                const uint32_t cbase = (j * len + k) * n;
                uint8_t *dst = sxOut + j * sxStride + k * n;
                for (uint32_t t = 0; t < n; ++t) {
                    dst[t] = chainUb.GetValue(cbase + t);
                }
            }
        }
    }

    const uint32_t w1 = kW - 1U;
    for (uint32_t step = 0; step < w1; ++step) {
        uint32_t nAct = 0U;
        for (uint32_t j = 0; j < K; ++j) {
            for (uint32_t k = 0; k < len; ++k) {
                if (vm[j][k] > step) {
                    actJ[nAct] = j;
                    actK[nAct] = k;
                    AdrsSetType(ctxs[j], ADRS_WOTS_HASH);
                    AdrsSetChain(ctxs[j], k);
                    AdrsSetHashAddress(ctxs[j], step);
                    uint8_t m1[kN];
                    const uint32_t cbase = (j * len + k) * n;
                    for (uint32_t t = 0; t < n; ++t) {
                        m1[t] = chainUb.GetValue(cbase + t);
                    }
                    ForsHashFPackRow(xUb, nAct, strideF, ctxs[j].pk_seed, ctxs[j].adrs.u8, m1);
                    nAct++;
                }
            }
        }
        if (nAct == 0U) {
            break;
        }
        ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, nAct, kForsPrfMsgF);
        for (uint32_t a = 0; a < nAct; ++a) {
            const uint32_t j = actJ[a];
            const uint32_t k = actK[a];
            const uint32_t cbase = (j * len + k) * n;
            for (uint32_t t = 0; t < n; ++t) {
                chainUb.SetValue(cbase + t, yUb.GetValue(a * n + t));
            }
            if (vm[j][k] == step + 1U) {
                uint8_t *dst = sxOut + j * sxStride + k * n;
                for (uint32_t t = 0; t < n; ++t) {
                    dst[t] = chainUb.GetValue(cbase + t);
                }
            }
        }
    }
}

__attribute__((noinline)) __aicore__ void XmssPkFromSigCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *roots,
                                                                   uint32_t rootStride, const uint32_t *idx,
                                                                   const uint8_t *sigs, uint32_t sigStride,
                                                                   const uint8_t *msgs, uint32_t msgStride)
{
    if (K == 0U || K > kHtCrossTile) {
        return;
    }
    const uint32_t n = ctxs[0].prm.n;
    const uint32_t len = Len(n);
    const uint32_t hp = ctxs[0].prm.hp;
    if (n != kN || len != kWotsLen128) {
        for (uint32_t j = 0; j < K; ++j) {
            XmssPkFromSig(ctxs[j], roots + j * rootStride, idx[j], sigs + j * sigStride,
                          msgs + j * msgStride);
        }
        return;
    }

    uint32_t vm[kHtCrossTile][kWotsLen128];
    uint32_t actJ[kHtCrossFBatchMax];
    uint32_t actK[kHtCrossFBatchMax];
    for (uint32_t j = 0; j < K; ++j) {
        WotsCsum(ctxs[j], vm[j], msgs + j * msgStride);
    }

    const uint32_t strideF = kForsPrfMsgF;
    const uint32_t strideH = kForsHMsg;
    const uint32_t strideT = kWotsMsgT128;
    const uint32_t w1 = kW - 1U;

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> chainBuf;
    const uint32_t xBytesF = kHtCrossFBatchMax * kForsPrfMsgF;
    const uint32_t xBytesT = kHtCrossTile * kWotsMsgT128;
    const uint32_t xBytes = (xBytesF > xBytesT) ? xBytesF : xBytesT;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(xBytes));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * kN));
    pipe.InitBuffer(chainBuf, ShakeXofUb::CeilAlign32(kHtCrossFBatchMax * kN));
    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> chainUb = chainBuf.Get<uint8_t>();

    for (uint32_t j = 0; j < K; ++j) {
        const uint8_t *sig = sigs + j * sigStride;
        for (uint32_t k = 0; k < len; ++k) {
            const uint32_t cbase = (j * len + k) * n;
            for (uint32_t t = 0; t < n; ++t) {
                chainUb.SetValue(cbase + t, sig[k * n + t]);
            }
        }
    }

    for (uint32_t rem = 0; rem < w1; ++rem) {
        uint32_t nAct = 0U;
        for (uint32_t j = 0; j < K; ++j) {
            for (uint32_t k = 0; k < len; ++k) {
                if ((w1 - vm[j][k]) > rem) {
                    actJ[nAct] = j;
                    actK[nAct] = k;
                    AdrsSetType(ctxs[j], ADRS_WOTS_HASH);
                    AdrsSetChain(ctxs[j], k);
                    AdrsSetHashAddress(ctxs[j], vm[j][k] + rem);
                    uint8_t m1[kN];
                    const uint32_t cbase = (j * len + k) * n;
                    for (uint32_t t = 0; t < n; ++t) {
                        m1[t] = chainUb.GetValue(cbase + t);
                    }
                    ForsHashFPackRow(xUb, nAct, strideF, ctxs[j].pk_seed, ctxs[j].adrs.u8, m1);
                    nAct++;
                }
            }
        }
        if (nAct == 0U) {
            break;
        }
        ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, nAct, kForsPrfMsgF);
        for (uint32_t a = 0; a < nAct; ++a) {
            const uint32_t cbase = (actJ[a] * len + actK[a]) * n;
            for (uint32_t t = 0; t < n; ++t) {
                chainUb.SetValue(cbase + t, yUb.GetValue(a * n + t));
            }
        }
    }

    for (uint32_t j = 0; j < K; ++j) {
        AdrsSetTypeClearNotKp(ctxs[j], ADRS_WOTS_PK);
        const uint32_t base = j * strideT;
        for (uint32_t t = 0; t < n; ++t) {
            xUb.SetValue(base + t, ctxs[j].pk_seed[t]);
        }
        for (uint32_t t = 0; t < 32U; ++t) {
            xUb.SetValue(base + n + t, ctxs[j].adrs.u8[t]);
        }
        const uint32_t cbase = j * len * n;
        for (uint32_t t = 0; t < len * n; ++t) {
            xUb.SetValue(base + n + 32U + t, chainUb.GetValue(cbase + t));
        }
    }
    ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, strideT);
    for (uint32_t j = 0; j < K; ++j) {
        uint8_t *root = roots + j * rootStride;
        for (uint32_t t = 0; t < n; ++t) {
            root[t] = yUb.GetValue(j * n + t);
        }
    }

    for (uint32_t hgt = 0; hgt < hp; ++hgt) {
        for (uint32_t j = 0; j < K; ++j) {
            AdrsSetTypeClear(ctxs[j], ADRS_TREE);
            AdrsSetTreeHeight(ctxs[j], hgt + 1U);
            AdrsSetTreeIndex(ctxs[j], idx[j] >> (hgt + 1U));
            uint8_t *root = roots + j * rootStride;
            const uint8_t *auth = sigs + j * sigStride + len * n + hgt * n;
            if (((idx[j] >> hgt) & 1U) == 0U) {
                ForsHashHPackRow(xUb, j, strideH, ctxs[j].pk_seed, ctxs[j].adrs.u8, root, auth);
            } else {
                ForsHashHPackRow(xUb, j, strideH, ctxs[j].pk_seed, ctxs[j].adrs.u8, auth, root);
            }
        }
        ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, kForsHMsg);
        for (uint32_t j = 0; j < K; ++j) {
            uint8_t *root = roots + j * rootStride;
            for (uint32_t t = 0; t < n; ++t) {
                root[t] = yUb.GetValue(j * n + t);
            }
        }
    }
}

__attribute__((noinline)) __aicore__ void SignHtLayerCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *pkFors,
                                                                 uint64_t *iTree, uint32_t *iLeaf,
                                                                 uint32_t layer, uint8_t *sxOut,
                                                                 uint32_t sxStride)
{
    if (K == 0U || K > kHtCrossTile) {
        return;
    }
    const uint32_t n = ctxs[0].prm.n;
    const uint32_t len = Len(n);
    const uint32_t hp = ctxs[0].prm.hp;
    uint8_t authNode[kHtCrossTile * kN];
    uint32_t iArr[kHtCrossTile];

    for (uint32_t j = 0; j < K; ++j) {
        AdrsZero(ctxs[j]);
        AdrsSetLayer(ctxs[j], layer);
        AdrsSetTreeAddress(ctxs[j], iTree[j]);
    }

    for (uint32_t hgt = 0; hgt < hp; ++hgt) {
        for (uint32_t j = 0; j < K; ++j) {
            iArr[j] = (iLeaf[j] >> hgt) ^ 1U;
        }
        XmssNodeCrossBatchK(ctxs, K, authNode, n, iArr, hgt);
        for (uint32_t j = 0; j < K; ++j) {
            uint8_t *auth = sxOut + j * sxStride + len * n + hgt * n;
            for (uint32_t t = 0; t < n; ++t) {
                auth[t] = authNode[j * n + t];
            }
        }
    }

    for (uint32_t j = 0; j < K; ++j) {
        AdrsSetTypeClearNotKp(ctxs[j], ADRS_WOTS_HASH);
        AdrsSetKeyPair(ctxs[j], iLeaf[j]);
    }
    WotsSignCrossBatchK(ctxs, K, sxOut, sxStride, pkFors, kMaxN);

    if (layer + 1U < ctxs[0].prm.d) {
        for (uint32_t j = 0; j < K; ++j) {
            AdrsSetTypeClearNotKp(ctxs[j], ADRS_WOTS_HASH);
            AdrsSetKeyPair(ctxs[j], iLeaf[j]);
        }
        /* pkFors 既是本层消息也是输出 root 缓冲 */
        XmssPkFromSigCrossBatchK(ctxs, K, pkFors, kMaxN, iLeaf, sxOut, sxStride, pkFors, kMaxN);
        for (uint32_t j = 0; j < K; ++j) {
            iLeaf[j] = static_cast<uint32_t>(iTree[j] & ((1U << ctxs[j].prm.hp) - 1U));
            iTree[j] >>= ctxs[j].prm.hp;
        }
    }
}

__attribute__((noinline)) __aicore__ void ForsPkFromSigCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *pks,
                                                                   uint32_t pkStride,
                                                                   __gm__ uint8_t *const *forsGm,
                                                                   const uint8_t *digests,
                                                                   uint32_t digestStride)
{
    if (K == 0U || K > kHtCrossTile) {
        return;
    }
    const uint32_t n = ctxs[0].prm.n;
    const uint32_t a = ctxs[0].prm.a;
    const uint32_t kTrees = ctxs[0].prm.k;
    if (n != kN) {
        uint8_t forsLocal[kMaxK * (1U + kMaxA) * kMaxN];
        const uint32_t forsSz = n * kTrees * (1U + a);
        for (uint32_t j = 0; j < K; ++j) {
            GmRead(forsLocal, forsGm[j], forsSz);
            ForsPkFromSig(ctxs[j], pks + j * pkStride, forsLocal, digests + j * digestStride);
        }
        return;
    }

    uint32_t vi[kHtCrossTile][kMaxK];
    uint8_t roots[kHtCrossTile * kMaxK * kN];
    uint8_t node[kHtCrossTile][kN];
    uint8_t m1[kN];
    uint8_t auth[kN];
    for (uint32_t j = 0; j < K; ++j) {
        Base2b(vi[j], digests + j * digestStride, a, kTrees);
    }

    const uint32_t strideF = kForsPrfMsgF;
    const uint32_t strideH = kForsHMsg;
    const uint32_t tMsg = n + 32U + kTrees * n;

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    const uint32_t xBytesF = kHtCrossTile * kForsHMsg;
    const uint32_t xBytesT = kHtCrossTile * (kN + 32U + kMaxK * kN);
    const uint32_t xBytes = (xBytesF > xBytesT) ? xBytesF : xBytesT;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(xBytes));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kHtCrossTile * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kHtCrossTile * kN));
    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();

    uint32_t forsOff = 0U;
    for (uint32_t i = 0; i < kTrees; ++i) {
        for (uint32_t j = 0; j < K; ++j) {
            const uint32_t idx0 = (i << a) + vi[j][i];
            AdrsSetTreeHeight(ctxs[j], 0U);
            AdrsSetTreeIndex(ctxs[j], idx0);
            GmReadAt(m1, forsGm[j], forsOff, n);
            ForsHashFPackRow(xUb, j, strideF, ctxs[j].pk_seed, ctxs[j].adrs.u8, m1);
        }
        ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, kForsPrfMsgF);
        for (uint32_t j = 0; j < K; ++j) {
            for (uint32_t t = 0; t < n; ++t) {
                node[j][t] = yUb.GetValue(j * n + t);
            }
        }
        forsOff += n;

        for (uint32_t hgt = 0; hgt < a; ++hgt) {
            for (uint32_t j = 0; j < K; ++j) {
                const uint32_t idx0 = (i << a) + vi[j][i];
                AdrsSetTreeHeight(ctxs[j], hgt + 1U);
                AdrsSetTreeIndex(ctxs[j], idx0 >> (hgt + 1U));
                GmReadAt(auth, forsGm[j], forsOff, n);
                if (((vi[j][i] >> hgt) & 1U) == 0U) {
                    ForsHashHPackRow(xUb, j, strideH, ctxs[j].pk_seed, ctxs[j].adrs.u8, node[j],
                                    auth);
                } else {
                    ForsHashHPackRow(xUb, j, strideH, ctxs[j].pk_seed, ctxs[j].adrs.u8, auth,
                                    node[j]);
                }
            }
            ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, kForsHMsg);
            for (uint32_t j = 0; j < K; ++j) {
                for (uint32_t t = 0; t < n; ++t) {
                    node[j][t] = yUb.GetValue(j * n + t);
                }
            }
            forsOff += n;
        }
        for (uint32_t j = 0; j < K; ++j) {
            uint8_t *dst = roots + (j * kTrees + i) * n;
            for (uint32_t t = 0; t < n; ++t) {
                dst[t] = node[j][t];
            }
        }
    }

    for (uint32_t j = 0; j < K; ++j) {
        AdrsSetTypeClearNotKp(ctxs[j], ADRS_FORS_ROOTS);
        const uint32_t base = j * tMsg;
        for (uint32_t t = 0; t < n; ++t) {
            xUb.SetValue(base + t, ctxs[j].pk_seed[t]);
        }
        for (uint32_t t = 0; t < 32U; ++t) {
            xUb.SetValue(base + n + t, ctxs[j].adrs.u8[t]);
        }
        const uint8_t *src = roots + j * kTrees * n;
        for (uint32_t t = 0; t < kTrees * n; ++t) {
            xUb.SetValue(base + n + 32U + t, src[t]);
        }
    }
    ForsShakeRunBatch(xUb, lenUb, yUb, stagingUb, K, tMsg);
    for (uint32_t j = 0; j < K; ++j) {
        uint8_t *pk = pks + j * pkStride;
        for (uint32_t t = 0; t < n; ++t) {
            pk[t] = yUb.GetValue(j * n + t);
        }
    }
}

}  // namespace slh_shake

namespace {
constexpr uint32_t kKeyStride = 128U;
constexpr uint32_t kAuxStride = 160U;
constexpr uint32_t kMetaStrideBytes = 32U;
constexpr uint32_t kMetaStrideWords = kMetaStrideBytes / 4U;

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

__aicore__ inline void ReadMetaWords(__gm__ uint32_t *gMeta, uint32_t out[4])
{
    /* 950PR：裸 __gm__ 标量读 meta 恒 0 → Sign/Verify mode 误判；须 DataCopy。 */
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, static_cast<uint32_t>(kMetaStrideBytes));
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(gMeta, kMetaStrideWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(ub, gt, static_cast<int32_t>(kMetaStrideWords));
    AscendC::PipeBarrier<PIPE_ALL>();
    out[0] = ub.GetValue(0);
    out[1] = ub.GetValue(1);
    out[2] = ub.GetValue(2);
    out[3] = ub.GetValue(3);
}

/* noinline：避免各 mode 大栈缓冲被内联进同一帧超过 AICore 32KB。 */
/* F205_FACE_WRAP:RunKeygenSlot */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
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
    GmRead(seed3, gKey, seedBytes);
    slh_shake::KeygenInternal(id, seed3, pk, sk);
    const uint32_t pkB = slh_shake::PkBytes(prm);
    const uint32_t skB = slh_shake::SkBytes(prm);
    GmWrite(gSig, pk, pkB);
    GmWrite(gAux, sk, skB);
    WriteMetaSlot32(gMeta, meta0, meta1, meta2, pkB);
}
#endif /* F205_INTERNAL_OP face */

constexpr uint32_t kKgVerTile = slh_shake::kHtCrossTile;

/* F205_FACE_WRAP:RunKeygenBatchK */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
__attribute__((noinline)) __aicore__ void RunKeygenBatchK(
    __gm__ uint8_t *gKeys[], __gm__ uint8_t *gSigs[], __gm__ uint8_t *gAuxs[],
    __gm__ uint32_t *gMetas[], slh_shake::ParamId id, const slh_shake::Params &prm, uint32_t meta0,
    uint32_t meta1, uint32_t meta2, uint32_t K)
{
    const uint32_t n = prm.n;
    /* 跨槽 XmssNode 批路径按 kN=16；其它 n 回退串行槽。 */
    if (n != slh_shake::kN) {
        for (uint32_t j = 0; j < K; ++j) {
            RunKeygenSlot(gKeys[j], gSigs[j], gAuxs[j], gMetas[j], id, prm, meta0, meta1, meta2);
        }
        return;
    }
    uint8_t seed3[kKgVerTile][slh_shake::kMaxSeedTriple];
    uint8_t pkRoot[kKgVerTile * slh_shake::kN];
    slh_shake::Ctx ctxs[kKgVerTile];
    uint32_t iArr[kKgVerTile];
    __gm__ uint8_t *tileKeys[kKgVerTile];
    __gm__ uint8_t *tileSigs[kKgVerTile];
    __gm__ uint8_t *tileAuxs[kKgVerTile];
    __gm__ uint32_t *tileMetas[kKgVerTile];

    const uint32_t seedBytes = slh_shake::SeedTriple(prm);
    const uint32_t pkB = slh_shake::PkBytes(prm);
    const uint32_t skB = slh_shake::SkBytes(prm);
    (void)id;
    (void)skB;

    for (uint32_t base = 0; base < K; base += kKgVerTile) {
        uint32_t tile = K - base;
        if (tile > kKgVerTile) {
            tile = kKgVerTile;
        }
        for (uint32_t j = 0; j < tile; ++j) {
            tileKeys[j] = gKeys[base + j];
            tileSigs[j] = gSigs[base + j];
            tileAuxs[j] = gAuxs[base + j];
            tileMetas[j] = gMetas[base + j];
            GmRead(seed3[j], tileKeys[j], seedBytes);
            ctxs[j].prm = prm;
            slh_shake::MemCpy(ctxs[j].sk_seed, seed3[j], n);
            slh_shake::MemCpy(ctxs[j].pk_seed, seed3[j] + 2U * n, n);
            slh_shake::MemSet0(ctxs[j].sk_prf, n);
            slh_shake::MemSet0(ctxs[j].pk_root, n);
            slh_shake::AdrsZero(ctxs[j]);
            slh_shake::AdrsSetLayer(ctxs[j], prm.d - 1U);
            iArr[j] = 0U;
        }
        slh_shake::XmssNodeCrossBatchK(ctxs, tile, pkRoot, slh_shake::kN, iArr, prm.hp);
        for (uint32_t j = 0; j < tile; ++j) {
            {
                uint8_t pkLoc[64];
                uint8_t skLoc[128];
                for (uint32_t i = 0; i < n; ++i) {
                    pkLoc[i] = ctxs[j].pk_seed[i];
                    pkLoc[n + i] = pkRoot[j * slh_shake::kN + i];
                    skLoc[i] = seed3[j][i];
                    skLoc[n + i] = seed3[j][n + i];
                    skLoc[2U * n + i] = seed3[j][2U * n + i];
                    skLoc[3U * n + i] = pkRoot[j * slh_shake::kN + i];
                }
                GmWrite(tileSigs[j], pkLoc, pkB);
                GmWrite(tileAuxs[j], skLoc, 4U * n);
            }
            WriteMetaSlot32(tileMetas[j], meta0, meta1, meta2, pkB);
        }
    }
}
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:RunWotsSlot */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
__attribute__((noinline)) __aicore__ void RunWotsSlot(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig,
                                                       __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
                                                       slh_shake::ParamId id,
                                                       const slh_shake::Params &prm, uint32_t n,
                                                       uint32_t meta0, uint32_t meta1, uint32_t meta2,
                                                       uint32_t nCores)
{
    uint8_t seed3[slh_shake::kMaxSeedTriple];
    uint8_t wots[slh_shake::kMaxN];
    const uint32_t seedBytes = slh_shake::SeedTriple(prm);
    GmRead(seed3, gKey, seedBytes);
#if defined(SLH_WOTS_LEAF_SHARD)
    /* meta 第 4 字 = phase（1=shard 2=pk）；Host 两段 launch，禁 SyncAll */
    uint32_t phaseW[4];
            ReadMetaWords(gMeta, phaseW);
            const uint32_t phase = phaseW[3];
    if (phase == slh_shake::WotsLeafShardPk::kPhaseShard ||
        phase == slh_shake::WotsLeafShardPk::kPhasePk) {
        slh_shake::Ctx c{};
        c.prm = slh_shake::GetParams(id);
        slh_shake::MemCpy(c.sk_seed, seed3, n);
        slh_shake::MemCpy(c.pk_seed, seed3 + 2U * n, n);
        slh_shake::AdrsZero(c);
        slh_shake::AdrsSetLayer(c, c.prm.d - 1U);
        slh_shake::AdrsSetKeyPair(c, 0U);
        uint32_t ok = 0U;
#if defined(SLH_XMSS_AUTH_SHARD)
        /* iLeaf=0 一层 XMSS auth（7 叶）；自检 vs 标量 XmssNode */
        ok = slh_shake::XmssAuthShardPk::RunXmssAuthShardPk(c, gSig, nCores, phase, 0U);
        if (phase == slh_shake::XmssAuthShardPk::kPhasePk) {
            {
            uint8_t okb = static_cast<uint8_t>(ok != 0U ? 1U : 0U);
            GmWrite(gAux, &okb, 1U);
        }
            if (ok != 0U) {
                WriteMetaSlot32(gMeta, meta0, meta1, meta2, c.prm.hp * n);
            }
        }
#else
        ok = slh_shake::WotsLeafShardPk::RunWotsLeaf0ShardPk(c, gSig, nCores, phase);
        if (phase == slh_shake::WotsLeafShardPk::kPhasePk && ok != 0U) {
            GmFillZeroAt(gSig , n, slh_shake::PkBytes(prm) - n);
            GmFillZero(gAux, slh_shake::SkBytes(prm));
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, n);
        }
#endif
        return;
    }
#else
    (void)nCores;
#endif
    slh_shake::WotsPkgenLeaf0(id, seed3, wots);
    GmWrite(gSig, wots, n);
        GmFillZeroAt(gSig , n, slh_shake::PkBytes(prm) - n);
        GmFillZero(gAux, slh_shake::SkBytes(prm));
    WriteMetaSlot32(gMeta, meta0, meta1, meta2, n);
}
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:RunSignAuthShardPhase */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)
#if defined(SLH_SIGN_AUTH_SHARD)
__attribute__((noinline)) __aicore__ void RunSignAuthShardPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
    slh_shake::ParamId id, uint32_t msgLen, uint32_t meta0, uint32_t meta1, uint32_t meta2,
    uint32_t nCores, uint32_t phase)
{
    using namespace slh_shake::SignAuthShard;
    if (phase == kPhaseFors) {
        if (RunFors(gKey, gSig, gAux, id, msgLen) == 0U) {
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);
        }
        return;
    }
    if (phase == kPhaseAuthShard) {
        (void)RunAuthShard(gKey, gSig, id, nCores);
        return;
    }
    if (phase == kPhaseAuthReduce) {
        uint32_t sigLen = 0U;
        const uint32_t ok = RunAuthReduce(gKey, gSig, id, &sigLen);
        if (ok != 0U && sigLen != 0U) {
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, sigLen);
        }
        return;
    }
}
#endif
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:RunSignSlotSerial */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)
/* 950PR：MainScalar 栈上限 32KB；forsBuf+sx 与内联 XmssNode/HashT 同帧会炸。分两段 noinline。 */
__attribute__((noinline)) __aicore__ uint32_t RunSignForsPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, slh_shake::ParamId id,
    const slh_shake::Params &prm, uint32_t n, uint32_t msgLen, uint8_t *pkFors, uint64_t *iTree,
    uint32_t *iLeaf)
{
    /*
     * 950PR：全量 forsBuf（256s=10560）与 ForsNode 同帧会栈溢出 → meta 变 0。
     * 按树 chunk[(1+a)·n]≤480B 流式 GmWrite，roots[k·n]≤704B 聚合成 pkFors。
     */
    uint8_t sk[slh_shake::kMaxSk];
    uint8_t msg[slh_shake::kMaxMsg];
    uint8_t addrnd[slh_shake::kMaxN];
    uint8_t r[slh_shake::kMaxN];
    uint8_t treeBuf[(1U + slh_shake::kMaxA) * slh_shake::kMaxN];
    uint8_t roots[slh_shake::kMaxK * slh_shake::kMaxN];
    uint8_t digest[slh_shake::kMaxM];
    uint32_t vi[slh_shake::kMaxK];
    const uint32_t skB = slh_shake::SkBytes(prm);
    GmRead(sk, gKey, skB);
    if (msgLen > slh_shake::kMaxMsg) {
        return 0U;
    }
    const uint32_t ml = msgLen;
    GmRead(msg, gAux, ml);
    GmReadAt(addrnd, gAux, slh_shake::kMaxMsg, n);

    slh_shake::Ctx c{};
    slh_shake::InitFromSk(c, id, sk);
    slh_shake::HashPrfMsg(c, r, addrnd, msg, ml);
    slh_shake::HashHMsg(c, digest, r, msg, ml);
    slh_shake::SplitDigest(c, iTree, iLeaf, digest);
    slh_shake::AdrsZero(c);
    slh_shake::AdrsSetTreeAddress(c, *iTree);
    slh_shake::AdrsSetTypeClearNotKp(c, slh_shake::ADRS_FORS_TREE);
    slh_shake::AdrsSetKeyPair(c, *iLeaf);

    const uint32_t a = c.prm.a;
    const uint32_t kTrees = c.prm.k;
    const uint32_t treeBytes = n * (1U + a);
    slh_shake::Base2b(vi, digest, a, kTrees);
    GmWrite(gSig, r, n);
    uint32_t off = n;
    for (uint32_t i = 0; i < kTrees; ++i) {
        slh_shake::AdrsSetTypeClearNotKp(c, slh_shake::ADRS_FORS_TREE);
        slh_shake::AdrsSetKeyPair(c, *iLeaf);
        slh_shake::ForsSignOneTree(c, treeBuf, i, vi[i]);
        GmWriteAt(gSig, off, treeBuf, treeBytes);
        slh_shake::AdrsSetTypeClearNotKp(c, slh_shake::ADRS_FORS_TREE);
        slh_shake::AdrsSetKeyPair(c, *iLeaf);
        slh_shake::ForsPkOneTree(c, roots + i * n, treeBuf, i, vi[i]);
        off += treeBytes;
    }
    slh_shake::AdrsSetTypeClearNotKp(c, slh_shake::ADRS_FORS_ROOTS);
    slh_shake::HashT(c, pkFors, roots, kTrees * n);
    return off;
}

__attribute__((noinline)) __aicore__ uint32_t RunSignHtPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, slh_shake::ParamId id, const slh_shake::Params &prm,
    uint8_t *pkFors, uint64_t *iTree, uint32_t *iLeaf, uint32_t head)
{
    uint8_t sk[slh_shake::kMaxSk];
    uint8_t sx[slh_shake::kMaxLen * slh_shake::kMaxN + slh_shake::kMaxHp * slh_shake::kMaxN];
    const uint32_t skB = slh_shake::SkBytes(prm);
    GmRead(sk, gKey, skB);
    const uint32_t sxSz = slh_shake::XmssSigBytes(prm);
    uint32_t off = head;
    for (uint32_t j = 0; j < prm.d; ++j) {
        slh_shake::SignHtLayer(id, sk, pkFors, iTree, iLeaf, j, sx);
        GmWriteAt(gSig, off, sx, sxSz);
        off += sxSz;
    }
    return off;
}

__attribute__((noinline)) __aicore__ void RunSignSlotSerial(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
    slh_shake::ParamId id, const slh_shake::Params &prm, uint32_t n, uint32_t msgLen, uint32_t meta0,
    uint32_t meta1, uint32_t meta2)
{
    uint8_t pkFors[slh_shake::kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0;
    const uint32_t head =
        RunSignForsPhase(gKey, gSig, gAux, id, prm, n, msgLen, pkFors, &iTree, &iLeaf);
    if (head == 0U) {
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);
        return;
    }
    const uint32_t off = RunSignHtPhase(gKey, gSig, id, prm, pkFors, &iTree, &iLeaf, head);
    WriteMetaSlot32(gMeta, meta0, meta1, meta2, off);
}
#endif /* F205_INTERNAL_OP face */

/**
 * K>1 Sign：R/digest → FORS_PRF/auth 横切 → HT/XmssNode 横切 → 逐份 WotsSign。
 * 槽位指针已按 slot 基址传入（数组长度 = K）。
 */
/**
 * 批 Sign：按 tile≤kBatchTile 横切 FORS + HT/XmssNode，控制栈峰值。
 * secrets 仅覆盖一个 tile（默认 2），K=8 时分 4 轮。
 */
constexpr uint32_t kBatchTile = slh_shake::kHtCrossTile; /* B3+：tile=4 */
/* 128 批路径：len=35·n=16；hp 按 kMaxHp 预留，避免 kMaxLen·kMaxN 撑爆 32KB 栈 */
constexpr uint32_t kSxBytes = slh_shake::kWotsLen128 * slh_shake::kN + slh_shake::kMaxHp * slh_shake::kN;

/* F205_FACE_WRAP:RunSignBatchK */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)
__attribute__((noinline)) __aicore__ void RunSignBatchK(
    __gm__ uint8_t *gKeys[], __gm__ uint8_t *gSigs[], __gm__ uint8_t *gAuxs[],
    __gm__ uint32_t *gMetas[], slh_shake::ParamId id, const slh_shake::Params &prm, uint32_t n,
    uint32_t msgLen, uint32_t meta0, uint32_t meta1, uint32_t meta2, uint32_t K)
{
    /* 跨签名批 Hash 路径按 kN=16；其它 n 回退串行槽（仍每核完成 K 份完整 σ）。 */
    if (n != slh_shake::kN) {
        for (uint32_t j = 0; j < K; ++j) {
            RunSignSlotSerial(gKeys[j], gSigs[j], gAuxs[j], gMetas[j], id, prm, n, msgLen, meta0,
                              meta1, meta2);
        }
        return;
    }
    uint8_t sk[kBatchTile][slh_shake::kMaxSk];
    uint8_t msg[kBatchTile][slh_shake::kMaxMsg];
    uint8_t addrnd[kBatchTile][slh_shake::kMaxN];
    uint8_t r[kBatchTile][slh_shake::kMaxN];
    uint8_t digests[kBatchTile * slh_shake::kMaxM];
    uint8_t secrets[kBatchTile * slh_shake::kMaxK * slh_shake::kN];
    uint32_t viAll[kBatchTile * slh_shake::kMaxK];
    /* 950PR：禁全量 forsBuf；ForsPk 按树从 GM 回读。 */
    uint8_t treeBuf[(1U + slh_shake::kMaxA) * slh_shake::kMaxN];
    uint8_t roots[slh_shake::kMaxK * slh_shake::kMaxN];
    uint8_t pkFors[kBatchTile * slh_shake::kMaxN];
    uint8_t sx[kBatchTile * kSxBytes];
    slh_shake::Ctx ctxs[kBatchTile];
    uint64_t iTree[kBatchTile];
    uint32_t iLeaf[kBatchTile];
    __gm__ uint8_t *tileKeys[kBatchTile];
    __gm__ uint8_t *tileSigs[kBatchTile];
    __gm__ uint8_t *tileAuxs[kBatchTile];
    __gm__ uint32_t *tileMetas[kBatchTile];
    __gm__ uint8_t *forsGm[kBatchTile];

    const uint32_t skB = slh_shake::SkBytes(prm);
    if (msgLen > slh_shake::kMaxMsg) {
        for (uint32_t j = 0; j < K; ++j) {
            WriteMetaSlot32(gMetas[j], meta0, meta1, meta2, 0U);
        }
        return;
    }
    const uint32_t ml = msgLen;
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
            GmRead(sk[j], tileKeys[j], skB);
            GmRead(msg[j], tileAuxs[j], ml);
            GmReadAt(addrnd[j], tileAuxs[j] , slh_shake::kMaxMsg, n);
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
            const uint32_t a = ctxs[j].prm.a;
            const uint32_t kTrees = ctxs[j].prm.k;
            const uint32_t treeBytes = n * (1U + a);
            const uint32_t *vi = viAll + j * slh_shake::kMaxK;
            uint32_t toff = 0U;
            for (uint32_t ti = 0; ti < kTrees; ++ti) {
                GmReadAt(treeBuf, forsGm[j], toff, treeBytes);
                slh_shake::AdrsSetTypeClearNotKp(ctxs[j], slh_shake::ADRS_FORS_TREE);
                slh_shake::AdrsSetKeyPair(ctxs[j], iLeaf[j]);
                slh_shake::ForsPkOneTree(ctxs[j], roots + ti * n, treeBuf, ti, vi[ti]);
                toff += treeBytes;
            }
            slh_shake::AdrsSetTypeClearNotKp(ctxs[j], slh_shake::ADRS_FORS_ROOTS);
            slh_shake::HashT(ctxs[j], pkFors + j * slh_shake::kMaxN, roots, kTrees * n);
            (void)forsSz;
        }

        uint32_t off = n + forsSz;
        for (uint32_t layer = 0; layer < prm.d; ++layer) {
            for (uint32_t j = 0; j < tile; ++j) {
                slh_shake::InitFromSk(ctxs[j], id, sk[j]);
            }
            slh_shake::SignHtLayerCrossBatchK(ctxs, tile, pkFors, iTree, iLeaf, layer, sx, kSxBytes);
            for (uint32_t j = 0; j < tile; ++j) {
                GmWriteAt(tileSigs[j] , off, sx + j * kSxBytes, sxSz);
            }
            off += sxSz;
        }
        for (uint32_t j = 0; j < tile; ++j) {
            WriteMetaSlot32(tileMetas[j], meta0, meta1, meta2, off);
        }
    }
}
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:RunVerifySlot */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 3)
__attribute__((noinline)) __aicore__ uint32_t RunVerifyForsPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, slh_shake::ParamId id,
    const slh_shake::Params &prm, uint32_t n, uint32_t msgLen, uint8_t *pkFors, uint64_t *iTree,
    uint32_t *iLeaf, uint32_t *offOut)
{
    /* 同 Sign：按树 GmRead，禁全量 forsBuf 与 ForsPk 同帧。 */
    uint8_t pk[slh_shake::kMaxPk];
    uint8_t msg[slh_shake::kMaxMsg];
    uint8_t r[slh_shake::kMaxN];
    uint8_t treeBuf[(1U + slh_shake::kMaxA) * slh_shake::kMaxN];
    uint8_t roots[slh_shake::kMaxK * slh_shake::kMaxN];
    uint8_t digest[slh_shake::kMaxM];
    uint32_t vi[slh_shake::kMaxK];
    const uint32_t pkB = slh_shake::PkBytes(prm);
    GmRead(pk, gKey, pkB);
    if (msgLen > slh_shake::kMaxMsg) {
        return 0U;
    }
    const uint32_t ml = msgLen;
    GmRead(msg, gAux, ml);
    GmRead(r, gSig, n);

    slh_shake::Ctx c{};
    slh_shake::InitFromPk(c, id, pk);
    slh_shake::HashHMsg(c, digest, r, msg, ml);
    slh_shake::SplitDigest(c, iTree, iLeaf, digest);
    slh_shake::AdrsZero(c);
    slh_shake::AdrsSetTreeAddress(c, *iTree);
    slh_shake::AdrsSetTypeClearNotKp(c, slh_shake::ADRS_FORS_TREE);
    slh_shake::AdrsSetKeyPair(c, *iLeaf);

    const uint32_t a = c.prm.a;
    const uint32_t kTrees = c.prm.k;
    const uint32_t treeBytes = n * (1U + a);
    slh_shake::Base2b(vi, digest, a, kTrees);
    uint32_t off = n;
    for (uint32_t i = 0; i < kTrees; ++i) {
        GmReadAt(treeBuf, gSig, off, treeBytes);
        slh_shake::AdrsSetTypeClearNotKp(c, slh_shake::ADRS_FORS_TREE);
        slh_shake::AdrsSetKeyPair(c, *iLeaf);
        slh_shake::ForsPkOneTree(c, roots + i * n, treeBuf, i, vi[i]);
        off += treeBytes;
    }
    slh_shake::AdrsSetTypeClearNotKp(c, slh_shake::ADRS_FORS_ROOTS);
    slh_shake::HashT(c, pkFors, roots, kTrees * n);
    *offOut = off;
    return 1U;
}

__attribute__((noinline)) __aicore__ uint32_t RunVerifyHtPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, slh_shake::ParamId id, const slh_shake::Params &prm,
    uint32_t n, uint8_t *node, uint64_t *iTree, uint32_t *iLeaf, uint32_t off)
{
    uint8_t pk[slh_shake::kMaxPk];
    uint8_t sx[slh_shake::kMaxLen * slh_shake::kMaxN + slh_shake::kMaxHp * slh_shake::kMaxN];
    const uint32_t pkB = slh_shake::PkBytes(prm);
    GmRead(pk, gKey, pkB);
    const uint32_t want = slh_shake::SigBytesFromParams(prm);
    const uint32_t sxSz = slh_shake::XmssSigBytes(prm);
    for (uint32_t j = 0; j < prm.d; ++j) {
        GmReadAt(sx, gSig, off, sxSz);
        slh_shake::VerifyHtLayer(id, pk, node, iTree, iLeaf, j, sx);
        off += sxSz;
    }
    slh_shake::Ctx c{};
    slh_shake::InitFromPk(c, id, pk);
    return (slh_shake::MemCmp(node, c.pk_root, n) == 0 && off == want) ? 1U : 0U;
}

__attribute__((noinline)) __aicore__ void RunVerifySlot(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, __gm__ uint32_t *gMeta,
    slh_shake::ParamId id, const slh_shake::Params &prm, uint32_t n, uint32_t msgLen, uint32_t meta0,
    uint32_t meta1, uint32_t meta2)
{
    uint8_t pkFors[slh_shake::kMaxN];
    uint8_t node[slh_shake::kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0;
    uint32_t off = 0;
    if (RunVerifyForsPhase(gKey, gSig, gAux, id, prm, n, msgLen, pkFors, &iTree, &iLeaf, &off) ==
        0U) {
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);
        return;
    }
    for (uint32_t i = 0; i < n; ++i) {
        node[i] = pkFors[i];
    }
    const uint32_t result =
        RunVerifyHtPhase(gKey, gSig, id, prm, n, node, &iTree, &iLeaf, off);
    WriteMetaSlot32(gMeta, meta0, meta1, meta2, result);
}
#endif /* F205_INTERNAL_OP face */

/* 128 批验签：sx 按 kSxBytes；tile≤kKgVerTile */
/* F205_FACE_WRAP:RunVerifyBatchK */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 3)
__attribute__((noinline)) __aicore__ void RunVerifyBatchK(
    __gm__ uint8_t *gKeys[], __gm__ uint8_t *gSigs[], __gm__ uint8_t *gAuxs[],
    __gm__ uint32_t *gMetas[], slh_shake::ParamId id, const slh_shake::Params &prm, uint32_t n,
    uint32_t msgLen, uint32_t meta0, uint32_t meta1, uint32_t meta2, uint32_t K)
{
    /* 跨槽 Fors/XmssPk 批路径按 kN=16；其它 n 回退串行槽。 */
    if (n != slh_shake::kN) {
        for (uint32_t j = 0; j < K; ++j) {
            RunVerifySlot(gKeys[j], gSigs[j], gAuxs[j], gMetas[j], id, prm, n, msgLen, meta0, meta1,
                          meta2);
        }
        return;
    }
    uint8_t pk[kKgVerTile][slh_shake::kMaxPk];
    uint8_t msg[kKgVerTile][slh_shake::kMaxMsg];
    uint8_t r[kKgVerTile][slh_shake::kN];
    uint8_t digests[kKgVerTile * slh_shake::kMaxM];
    uint8_t pkFors[kKgVerTile * slh_shake::kMaxN];
    uint8_t node[kKgVerTile * slh_shake::kMaxN];
    uint8_t sx[kKgVerTile * kSxBytes];
    slh_shake::Ctx ctxs[kKgVerTile];
    uint64_t iTree[kKgVerTile];
    uint32_t iLeaf[kKgVerTile];
    __gm__ uint8_t *forsGm[kKgVerTile];
    __gm__ uint8_t *tileKeys[kKgVerTile];
    __gm__ uint8_t *tileSigs[kKgVerTile];
    __gm__ uint8_t *tileAuxs[kKgVerTile];
    __gm__ uint32_t *tileMetas[kKgVerTile];

    const uint32_t pkB = slh_shake::PkBytes(prm);
    if (msgLen > slh_shake::kMaxMsg) {
        for (uint32_t j = 0; j < K; ++j) {
            WriteMetaSlot32(gMetas[j], meta0, meta1, meta2, 0U);
        }
        return;
    }
    const uint32_t ml = msgLen;
    const uint32_t want = slh_shake::SigBytesFromParams(prm);
    const uint32_t forsSz = n * prm.k * (1U + prm.a);
    const uint32_t sxSz = slh_shake::XmssSigBytes(prm);

    for (uint32_t base = 0; base < K; base += kKgVerTile) {
        uint32_t tile = K - base;
        if (tile > kKgVerTile) {
            tile = kKgVerTile;
        }
        for (uint32_t j = 0; j < tile; ++j) {
            tileKeys[j] = gKeys[base + j];
            tileSigs[j] = gSigs[base + j];
            tileAuxs[j] = gAuxs[base + j];
            tileMetas[j] = gMetas[base + j];
            forsGm[j] = tileSigs[j] + n;
            GmRead(pk[j], tileKeys[j], pkB);
            GmRead(msg[j], tileAuxs[j], ml);
            GmRead(r[j], tileSigs[j], n);
            slh_shake::InitFromPk(ctxs[j], id, pk[j]);
            slh_shake::HashHMsg(ctxs[j], digests + j * slh_shake::kMaxM, r[j], msg[j], ml);
            slh_shake::SplitDigest(ctxs[j], &iTree[j], &iLeaf[j], digests + j * slh_shake::kMaxM);
            slh_shake::AdrsZero(ctxs[j]);
            slh_shake::AdrsSetTreeAddress(ctxs[j], iTree[j]);
            slh_shake::AdrsSetTypeClearNotKp(ctxs[j], slh_shake::ADRS_FORS_TREE);
            slh_shake::AdrsSetKeyPair(ctxs[j], iLeaf[j]);
        }

        slh_shake::ForsPkFromSigCrossBatchK(ctxs, tile, pkFors, slh_shake::kMaxN, forsGm, digests,
                                            slh_shake::kMaxM);
        for (uint32_t j = 0; j < tile; ++j) {
            for (uint32_t i = 0; i < n; ++i) {
                node[j * slh_shake::kMaxN + i] = pkFors[j * slh_shake::kMaxN + i];
            }
        }

        uint32_t off = n + forsSz;
        for (uint32_t layer = 0; layer < prm.d; ++layer) {
            for (uint32_t j = 0; j < tile; ++j) {
                if (layer > 0U) {
                    iLeaf[j] = static_cast<uint32_t>(iTree[j] & ((1U << prm.hp) - 1U));
                    iTree[j] >>= prm.hp;
                }
                slh_shake::InitFromPk(ctxs[j], id, pk[j]);
                slh_shake::AdrsZero(ctxs[j]);
                slh_shake::AdrsSetLayer(ctxs[j], layer);
                slh_shake::AdrsSetTreeAddress(ctxs[j], iTree[j]);
                slh_shake::AdrsSetTypeClearNotKp(ctxs[j], slh_shake::ADRS_WOTS_HASH);
                slh_shake::AdrsSetKeyPair(ctxs[j], iLeaf[j]);
                GmReadAt(sx + j * kSxBytes, tileSigs[j] , off, sxSz);
            }
            slh_shake::XmssPkFromSigCrossBatchK(ctxs, tile, node, slh_shake::kMaxN, iLeaf, sx,
                                               kSxBytes, node, slh_shake::kMaxN);
            off += sxSz;
        }
        for (uint32_t j = 0; j < tile; ++j) {
            const uint32_t result =
                (slh_shake::MemCmp(node + j * slh_shake::kMaxN, ctxs[j].pk_root, n) == 0 &&
                 off == want)
                    ? 1U
                    : 0U;
            WriteMetaSlot32(tileMetas[j], meta0, meta1, meta2, result);
        }
    }
}
#endif /* F205_INTERNAL_OP face */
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

    uint32_t slot0 = bid * batchK;
#if defined(SLH_WOTS_LEAF_SHARD) || defined(SLH_SIGN_AUTH_SHARD)
    /* 分片相位：全核共享 slot0（仅 1 份 key/sig/meta）；先窥 meta[3] */
    {
        uint32_t peekW[4];
        ReadMetaWords(reinterpret_cast<__gm__ uint32_t *>(meta), peekW);
        const uint32_t phasePeek = peekW[3];
        bool share = false;
#if defined(SLH_WOTS_LEAF_SHARD)
        share = share || (phasePeek == slh_shake::WotsLeafShardPk::kPhaseShard ||
                          phasePeek == slh_shake::WotsLeafShardPk::kPhasePk);
#endif
#if defined(SLH_SIGN_AUTH_SHARD)
        share = share || slh_shake::SignAuthShard::IsSignAuthPhase(phasePeek);
#endif
        if (share) {
            slot0 = 0U;
        }
    }
#endif
    __gm__ uint8_t *gKey0 = reinterpret_cast<__gm__ uint8_t *>(keybuf) + slot0 * kKeyStride;
    __gm__ uint8_t *gSig0 =
        reinterpret_cast<__gm__ uint8_t *>(sigbuf) + slot0 * slh_shake::kMaxSig;
    __gm__ uint8_t *gAux0 = reinterpret_cast<__gm__ uint8_t *>(auxbuf) + slot0 * kAuxStride;
    __gm__ uint32_t *gMeta0 =
        reinterpret_cast<__gm__ uint32_t *>(meta) + slot0 * kMetaStrideWords;

    uint32_t metaW[4];
    ReadMetaWords(gMeta0, metaW);
    const uint32_t meta0 = metaW[0];
    const uint32_t meta1 = metaW[1];
    const uint32_t meta2 = metaW[2];
    const slh_shake::ParamId id = static_cast<slh_shake::ParamId>(meta0);
    const uint32_t mode = meta1;
    const uint32_t msgLen = meta2;

    /* Device runtime mode-gate removed: Host already pins F205_INTERNAL_OP and
     * compile-face strips other Run* paths. A CCE miscompile on SHA2 Sign auth-shard
     * NPU made the early-return gate corrupt HT layers (CPU twin unaffected). */
    const slh_shake::Params prm = slh_shake::GetParams(id);
    const uint32_t n = prm.n;

    /* F205_FACE_DISPATCH */
    if (batchK > 1U &&
#if defined(F205_INTERNAL_OP) && (F205_INTERNAL_OP == 0)
        (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen))
#elif defined(F205_INTERNAL_OP) && (F205_INTERNAL_OP == 2)
        (mode == static_cast<uint32_t>(slh_shake::Mode::Sign))
#elif defined(F205_INTERNAL_OP) && (F205_INTERNAL_OP == 3)
        (mode == static_cast<uint32_t>(slh_shake::Mode::Verify))
#else
        (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen) ||
         mode == static_cast<uint32_t>(slh_shake::Mode::Sign) ||
         mode == static_cast<uint32_t>(slh_shake::Mode::Verify))
#endif
        ) {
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
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
        if (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen)) {
            RunKeygenBatchK(gKeys, gSigs, gAuxs, gMetas, id, prm, meta0, meta1, meta2, batchK);
        }
#endif /* F205_INTERNAL_OP face */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)
        if (mode == static_cast<uint32_t>(slh_shake::Mode::Sign)) {
            RunSignBatchK(gKeys, gSigs, gAuxs, gMetas, id, prm, n, msgLen, meta0, meta1, meta2,
                          batchK);
        }
#endif /* F205_INTERNAL_OP face */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 3)
        if (mode == static_cast<uint32_t>(slh_shake::Mode::Verify)) {
            RunVerifyBatchK(gKeys, gSigs, gAuxs, gMetas, id, prm, n, msgLen, meta0, meta1, meta2,
                            batchK);
        }
#endif /* F205_INTERNAL_OP face */
        return;
    }

    /* F205_FACE_SERIAL */
    for (uint32_t j = 0; j < batchK; ++j) {
        __gm__ uint8_t *gKey = gKey0 + j * kKeyStride;
        __gm__ uint8_t *gSig = gSig0 + j * slh_shake::kMaxSig;
        __gm__ uint8_t *gAux = gAux0 + j * kAuxStride;
        __gm__ uint32_t *gMeta = gMeta0 + j * kMetaStrideWords;

#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
        if (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen)) {
            RunKeygenSlot(gKey, gSig, gAux, gMeta, id, prm, meta0, meta1, meta2);
        }
#endif /* F205_INTERNAL_OP face */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
        if (mode == static_cast<uint32_t>(slh_shake::Mode::Wots)) {
#if defined(SLH_WOTS_LEAF_SHARD)
            uint32_t phaseW[4];
            ReadMetaWords(gMeta, phaseW);
            const uint32_t phase = phaseW[3];
            if (phase == slh_shake::WotsLeafShardPk::kPhaseShard ||
                phase == slh_shake::WotsLeafShardPk::kPhasePk) {
                /* 分片：所有核共享 slot0（同一叶 chain 槽） */
                RunWotsSlot(gKey0, gSig0, gAux0, gMeta0, id, prm, n, meta0, meta1, meta2, nCores);
            } else
#endif
            {
                RunWotsSlot(gKey, gSig, gAux, gMeta, id, prm, n, meta0, meta1, meta2, nCores);
            }
        }
#endif /* F205_INTERNAL_OP face */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)
        if (mode == static_cast<uint32_t>(slh_shake::Mode::Sign)) {
#if defined(SLH_SIGN_AUTH_SHARD)
            uint32_t phaseW[4];
            ReadMetaWords(gMeta, phaseW);
            const uint32_t phase = phaseW[3];
            if (slh_shake::SignAuthShard::IsSignAuthPhase(phase)) {
                RunSignAuthShardPhase(gKey0, gSig0, gAux0, gMeta0, id, msgLen, meta0, meta1, meta2,
                                      nCores, phase);
            } else
#endif
            {
                RunSignSlotSerial(gKey, gSig, gAux, gMeta, id, prm, n, msgLen, meta0, meta1, meta2);
            }
        }
#endif /* F205_INTERNAL_OP face */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 3)
        if (mode == static_cast<uint32_t>(slh_shake::Mode::Verify)) {
            RunVerifySlot(gKey, gSig, gAux, gMeta, id, prm, n, msgLen, meta0, meta1, meta2);
        }
#endif /* F205_INTERNAL_OP face */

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
