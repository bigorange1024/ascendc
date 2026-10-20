/**
 * @file slh_keygen_leaf_shard.hpp
 * @brief KeyGen 顶层 XMSS：Host 两段 launch 分片（禁 SyncAll）。
 *
 * phase：20=KG_SHARD · 21=KG_REDUCE
 * SHARD：2^hp 叶 × owned WOTS chains → gSig@ChainBase
 * REDUCE：HashT/HashH→pk_root；写 pk‖sk（与 KeygenInternal 同布局）
 *
 * 叶数：128f/192f=8 · 256f=16；s 族 ≥256 须独立 workspace。
 */
#pragma once

namespace slh_sha2 {
namespace KeygenLeafShard {

constexpr uint32_t kPhaseShard = 20U;
constexpr uint32_t kPhaseReduce = 21U;
constexpr uint32_t kChainStride = 32U;

__aicore__ inline void LayoutFor(ParamId id, uint32_t *chainBase)
{
    switch (id) {
    case ParamId::Sha2_192f:
        *chainBase = 128U;
        break;
    case ParamId::Sha2_256f:
        *chainBase = 128U; /* 16×67×32=34304；kMaxSig 须≥34432 */
        break;
    case ParamId::Sha2_128s:
    case ParamId::Sha2_192s:
    case ParamId::Sha2_256s:
        /* 512/512/256 叶 · 与 Sign s workspace 同量级；kMaxSig 须抬高 */
        *chainBase = 128U;
        break;
    default:
        *chainBase = 128U; /* 128f: 8×35×32=8960 */
        break;
    }
}

__aicore__ inline bool IsKeygenShardPhase(uint32_t phase)
{
    return phase == kPhaseShard || phase == kPhaseReduce;
}

__aicore__ inline bool LayoutOk(ParamId id, const Params &prm)
{
    uint32_t cb = 0;
    LayoutFor(id, &cb);
    if (cb == 0U || prm.n != kN) {
        return false;
    }
    const uint32_t leaves = 1U << prm.hp;
    const uint32_t need = cb + leaves * Len(prm.n) * kChainStride;
    return need <= kMaxSig;
}

__aicore__ inline uint32_t ChainOff(uint32_t chainBase, uint32_t leafOrd, uint32_t chainIdx,
                                    uint32_t len)
{
    return chainBase + (leafOrd * len + chainIdx) * kChainStride;
}

__aicore__ inline void WriteChainRow(__gm__ uint8_t *gSig, uint32_t chainBase, uint32_t leafOrd,
                                     uint32_t chainIdx, uint32_t len, const uint8_t *row,
                                     AscendC::LocalTensor<uint32_t> &slotUb)
{
    const uint32_t n = kN;
    for (uint32_t w = 0; w < kChainStride / 4U; ++w) {
        slotUb.SetValue(static_cast<int32_t>(w), 0U);
    }
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t ww = i / 4U;
        const uint32_t sh = (i % 4U) * 8U;
        uint32_t v = slotUb.GetValue(static_cast<int32_t>(ww));
        v |= static_cast<uint32_t>(row[i]) << sh;
        slotUb.SetValue(static_cast<int32_t>(ww), v);
    }
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(
        reinterpret_cast<__gm__ uint32_t *>(gSig + ChainOff(chainBase, leafOrd, chainIdx, len)),
        kChainStride / 4U);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, slotUb, static_cast<int32_t>(kChainStride / 4U));
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void ReadChainRow(__gm__ uint8_t *gSig, uint32_t chainBase, uint32_t leafOrd,
                                    uint32_t chainIdx, uint32_t len, uint8_t *row,
                                    AscendC::LocalTensor<uint32_t> &slotUb)
{
    const uint32_t n = kN;
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(
        reinterpret_cast<__gm__ uint32_t *>(gSig + ChainOff(chainBase, leafOrd, chainIdx, len)),
        kChainStride / 4U);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(slotUb, gt, static_cast<int32_t>(kChainStride / 4U));
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t ww = i / 4U;
        const uint32_t sh = (i % 4U) * 8U;
        const uint32_t v = slotUb.GetValue(static_cast<int32_t>(ww));
        row[i] = static_cast<uint8_t>((v >> sh) & 0xffU);
    }
}

/** phase=KG_SHARD：顶层层 d−1 · 叶 0..2^hp−1 × owned chains。 */
__aicore__ inline uint32_t RunKgShard(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig, ParamId id,
                                      uint32_t nCores)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores) {
        return 1U;
    }
    Params prm = GetParams(id);
    uint32_t chainBase = 0;
    LayoutFor(id, &chainBase);
    if (!LayoutOk(id, prm)) {
        return 0U;
    }
    const uint32_t n = prm.n;
    const uint32_t len = Len(n);
    const uint32_t leaves = 1U << prm.hp;
    uint8_t seed3[kMaxSeedTriple];
    const uint32_t seedBytes = SeedTriple(prm);
    for (uint32_t i = 0; i < seedBytes; ++i) {
        seed3[i] = gKey[i];
    }
    Ctx c{};
    c.prm = prm;
    MemCpy(c.sk_seed, seed3, n);
    MemCpy(c.pk_seed, seed3 + 2U * n, n);
    BindSeeded(c);
    AdrsZero(c);
    AdrsSetLayer(c, c.prm.d - 1U);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    pipe.InitBuffer(slotBuf, kChainStride);
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

    const uint32_t w1 = kW - 1U;
    uint8_t row[kMaxN];
    for (uint32_t leaf = 0; leaf < leaves; ++leaf) {
        AdrsSetKeyPair(c, leaf);
        for (uint32_t k = bid; k < len; k += nCores) {
            AdrsSetChain(c, k);
            WotsChain(c, row, w1);
            WriteChainRow(gSig, chainBase, leaf, k, len, row, slotUb);
        }
    }
    return 1U;
}

/** phase=KG_REDUCE：读槽建根；写 pk@gSig · sk@gAux。仅 core0。 */
__aicore__ inline uint32_t RunKgReduce(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig,
                                       __gm__ uint8_t *gAux, ParamId id, uint32_t *outPkLen)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid != 0U) {
        return 1U;
    }
    Params prm = GetParams(id);
    uint32_t chainBase = 0;
    LayoutFor(id, &chainBase);
    if (!LayoutOk(id, prm)) {
        return 0U;
    }
    const uint32_t n = prm.n;
    const uint32_t len = Len(n);
    const uint32_t leaves = 1U << prm.hp;
    uint8_t seed3[kMaxSeedTriple];
    const uint32_t seedBytes = SeedTriple(prm);
    for (uint32_t i = 0; i < seedBytes; ++i) {
        seed3[i] = gKey[i];
    }
    Ctx c{};
    c.prm = prm;
    MemCpy(c.sk_seed, seed3, n);
    MemCpy(c.pk_seed, seed3 + 2U * n, n);
    BindSeeded(c);
    AdrsZero(c);
    AdrsSetLayer(c, c.prm.d - 1U);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    pipe.InitBuffer(slotBuf, kChainStride);
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

    uint8_t root[kMaxN];
    uint8_t h[kMaxHp][kMaxN];
    uint8_t tmp[kMaxLen * kMaxN];
    int p = -1;
    uint32_t i = 0U;
    for (uint32_t j = 0; j < leaves; ++j) {
        AdrsSetKeyPair(c, i);
        for (uint32_t k = 0; k < len; ++k) {
            ReadChainRow(gSig, chainBase, j, k, len, tmp + k * n, slotUb);
        }
        AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
        uint8_t *h0 = (p >= 0) ? h[p] : root;
        p++;
        HashT(c, h0, tmp, len * n);
        for (uint32_t kk = 0; (j >> kk) & 1U; ++kk) {
            AdrsSetTypeClear(c, ADRS_TREE);
            AdrsSetTreeHeight(c, kk + 1U);
            AdrsSetTreeIndex(c, i >> (kk + 1U));
            p--;
            h0 = (p >= 1) ? h[p - 1] : root;
            HashH(c, h0, h0, h[p]);
        }
        i++;
    }

    uint8_t pk[kMaxPk];
    uint8_t sk[kMaxSk];
    MemCpy(pk, c.pk_seed, n);
    MemCpy(pk + n, root, n);
    MemCpy(sk, seed3, n);
    MemCpy(sk + n, seed3 + n, n);
    MemCpy(sk + 2U * n, seed3 + 2U * n, n);
    MemCpy(sk + 3U * n, root, n);

    const uint32_t pkB = PkBytes(prm);
    const uint32_t skB = SkBytes(prm);
    for (uint32_t ii = 0; ii < pkB; ++ii) {
        gSig[ii] = pk[ii];
    }
    for (uint32_t ii = 0; ii < skB; ++ii) {
        gAux[ii] = sk[ii];
    }
    *outPkLen = pkB;
    return 1U;
}

}  // namespace KeygenLeafShard
}  // namespace slh_sha2
