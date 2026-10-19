/**
 * @file slh_sign_batch_k.hpp
 * @brief 端到端 K 签名：跨签名批 Hash 服务多份完整 σ。
 *
 * 阶段 1：跨签名批 FORS_PRF（ProcessInline batch=K）。
 * 阶段 B1：跨签名批 FORS auth / ForsNode（同层 PRF+F+HashH，batch=K）。
 * 阶段 B2：跨签名批 HT/XmssNode（WOTS 全链 PRF+F 按 K·len 收批 + HashT/H）。
 * 阶段 B3：跨签名批 WotsSign + XmssPkFromSig（变长链按步稠密收批 + HashT/H）。
 *
 * 须在 namespace slh_shake 内、且已 include slh_fors_prf_batch.hpp 后引入。
 * 本树实验：批路径按 kN=24（SHAKE-192*）；tile=2 控制 WOTS 横切 UB。
 */
#pragma once

#include "kernel_operator.h"

#include <cstdint>

/** 单核端到端批签名上限（UB：K×kForsHMsg）。 */
constexpr uint32_t kMaxBatchInst = 8U;

/** HashH 消息：pk_seed || ADRS || m1 || m2 */
constexpr uint32_t kForsHMsg = kN + 32U + 2U * kN;  // n=24 → 104

/** SHAKE-192 WOTS len = Len(24)=51；名字沿用 kWotsLen128 以免改 aiv 引用点。 */
constexpr uint32_t kWotsLen128 = 51U;
constexpr uint32_t kWotsMsgT128 = kN + 32U + kWotsLen128 * kN;  // 1280
/** 192 横切：tile=2（tile=4 时 FBatch·Tmsg 偏大，先保守）。 */
constexpr uint32_t kHtCrossTile = 2U;
constexpr uint32_t kHtCrossFBatchMax = kHtCrossTile * kWotsLen128;  // 102

/** 按 stride 打包 HashF/PRF 行（pk||ADRS||m1）；stride ≥ kForsPrfMsgF。 */
__aicore__ inline void ForsHashFPackRow(AscendC::LocalTensor<uint8_t> &xUb, uint32_t row,
                                        uint32_t stride, const uint8_t pk_seed[kN],
                                        const uint8_t adrs[32], const uint8_t m1[kN])
{
    const uint32_t base = row * stride;
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + i, pk_seed[i]);
    }
    for (uint32_t i = 0; i < 32U; ++i) {
        xUb.SetValue(base + kN + i, adrs[i]);
    }
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + kN + 32U + i, m1[i]);
    }
}

__aicore__ inline void ForsHashHPackRow(AscendC::LocalTensor<uint8_t> &xUb, uint32_t row,
                                        uint32_t stride, const uint8_t pk_seed[kN],
                                        const uint8_t adrs[32], const uint8_t m1[kN],
                                        const uint8_t m2[kN])
{
    const uint32_t base = row * stride;
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + i, pk_seed[i]);
    }
    for (uint32_t i = 0; i < 32U; ++i) {
        xUb.SetValue(base + kN + i, adrs[i]);
    }
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + kN + 32U + i, m1[i]);
    }
    for (uint32_t i = 0; i < kN; ++i) {
        xUb.SetValue(base + kN + 32U + kN + i, m2[i]);
    }
}

__aicore__ inline void ForsShakeRunBatch(AscendC::LocalTensor<uint8_t> &xUb,
                                         AscendC::LocalTensor<uint32_t> &lenUb,
                                         AscendC::LocalTensor<uint8_t> &yUb,
                                         AscendC::LocalTensor<uint8_t> &stagingUb, uint32_t batch,
                                         uint32_t msgBytes)
{
    ShakeGeneralTilingData tiling{};
    ShakeXofUb::FillShakeTilingUb(tiling, batch, msgBytes, kN, SHAKE256_RATE_BYTES);
    tiling.blockDim = 1U;
    for (uint32_t b = 0; b < batch; ++b) {
        lenUb.SetValue(b, msgBytes);
    }
    ShakeXofUb::PipeAll();
    ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, stagingUb, &tiling);
    ShakeXofUb::PipeAll();
}

/**
 * 横切批算 K 份签名在全部 FORS 树上的 PRF。
 * secrets 布局：secrets[(j * kTrees + i) * n + t]，调用方保证容量 ≥ K·kTrees·n。
 */
__aicore__ inline void ForsPrfCrossBatchK(Ctx *ctxs, const uint8_t *digests, uint32_t digestStride,
                                          uint32_t K, uint8_t *secrets, uint32_t *viOut)
{
    const uint32_t n = ctxs[0].prm.n;
    const uint32_t a = ctxs[0].prm.a;
    const uint32_t kTrees = ctxs[0].prm.k;
    for (uint32_t j = 0; j < K; ++j) {
        Base2b(viOut + j * kMaxK, digests + j * digestStride, a, kTrees);
    }

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> lenBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stagingBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    pipe.InitBuffer(xBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * kForsPrfMsgF));
    pipe.InitBuffer(lenBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * static_cast<uint32_t>(sizeof(uint32_t))));
    pipe.InitBuffer(stagingBuf, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(yBuf, ShakeXofUb::CeilAlign32(kMaxBatchInst * kN));

    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = lenBuf.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> stagingUb = stagingBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();

    for (uint32_t i = 0; i < kTrees; ++i) {
        for (uint32_t j = 0; j < K; ++j) {
            const uint32_t *vi = viOut + j * kMaxK;
            AdrsSetTreeIndex(ctxs[j], (i << a) + vi[i]);
            AdrsSetType(ctxs[j], ADRS_FORS_PRF);
            AdrsSetTreeHeight(ctxs[j], 0U);
            ForsPrfPackRow(xUb, j, ctxs[j].pk_seed, ctxs[j].adrs.u8, ctxs[j].sk_seed);
        }
        ForsPrfRunBatch(xUb, lenUb, yUb, stagingUb, K);
        for (uint32_t j = 0; j < K; ++j) {
            const uint32_t base = (j * kTrees + i) * n;
            for (uint32_t t = 0; t < n; ++t) {
                secrets[base + t] = yUb.GetValue(j * n + t);
            }
        }
    }
}

/**
 * 跨 K 份签名并行走同一 ForsNode 形状（叶子数 2^z）：
 * 每片叶子：PRF(batch=K) + F(batch=K)；合并层：HashH(batch=K)。
 * nodesOut[j*nodeStride ..] ← 签名 j 的节点。
 * 定义在 aiv_slh_keygen.cpp（noinline，控栈）。
 */
__aicore__ void ForsNodeCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *nodesOut, uint32_t nodeStride,
                                    const uint32_t *iArr, uint32_t z);

/**
 * 用已批出的 secrets 拼 K 份 FORS 签名到 GM（secret ‖ auth），auth 经 ForsNodeCrossBatchK。
 * forsGm[j] 指向第 j 份签名的 FORS 起始（通常 sig+n）。
 * 返回单份 FORS 字节数。
 */
__aicore__ uint32_t ForsAssembleAuthCrossBatchK(Ctx *ctxs, uint32_t K, __gm__ uint8_t *const *forsGm,
                                                const uint8_t *secrets, const uint32_t *viAll);

/**
 * 跨 K 份签名并行走同一 XmssNode 形状（叶子数 2^z）：
 * 每叶：WOTS 全链 PRF/F（batch=K·len）+ HashT(batch=K)；合并层 HashH(batch=K)。
 */
__aicore__ void XmssNodeCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *nodesOut, uint32_t nodeStride,
                                    const uint32_t *iArr, uint32_t z);

/** 跨 K 批 WotsSign（PRF 全收批；F 按步仅收仍需前进的链）。 */
__aicore__ void WotsSignCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *sxOut, uint32_t sxStride,
                                    const uint8_t *msgs, uint32_t msgStride);

/** 跨 K 批 XmssPkFromSig（WotsPkFromSig 变长续链 + HashT + auth HashH）。 */
__aicore__ void XmssPkFromSigCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *roots, uint32_t rootStride,
                                         const uint32_t *idx, const uint8_t *sigs, uint32_t sigStride,
                                         const uint8_t *msgs, uint32_t msgStride);

/**
 * 一层 HT：跨 K 批 XmssNode + WotsSign；非末层再跨 K 批 XmssPkFromSig 更新 pkFors/iTree/iLeaf。
 * sxOut[j * sxStride ..] 写入第 j 份 XMSS 签名；pkFors 布局 pkFors[j * kMaxN]。
 */
__aicore__ void SignHtLayerCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *pkFors, uint64_t *iTree,
                                       uint32_t *iLeaf, uint32_t layer, uint8_t *sxOut,
                                       uint32_t sxStride);

/**
 * 跨 K 批 ForsPkFromSig：叶 HashF + auth HashH 按树横切；末尾 FORS_ROOTS HashT(batch=K)。
 * forsGm[j] 指向第 j 份 σ 的 FORS 段；调用前 ADRS 已设 tree/keypair。
 */
__aicore__ void ForsPkFromSigCrossBatchK(Ctx *ctxs, uint32_t K, uint8_t *pks, uint32_t pkStride,
                                         __gm__ uint8_t *const *forsGm, const uint8_t *digests,
                                         uint32_t digestStride);

/** 标量回退：用已批出的 secrets[j] 拼一份 FORS 签名（含 auth path）。 */
__aicore__ inline uint32_t ForsAssembleFromSecrets(Ctx &c, uint8_t *sf, const uint8_t *secretsRow,
                                                   const uint32_t *vi)
{
    const uint32_t n = c.prm.n;
    const uint32_t a = c.prm.a;
    const uint32_t kTrees = c.prm.k;
    for (uint32_t i = 0; i < kTrees; ++i) {
        MemCpy(sf, secretsRow + i * n, n);
        sf += n;
        for (uint32_t h = 0; h < a; ++h) {
            const uint32_t s = (vi[i] >> h) ^ 1U;
            ForsNode(c, sf, (i << (a - h)) + s, h);
            sf += n;
        }
    }
    return n * kTrees * (1U + a);
}
