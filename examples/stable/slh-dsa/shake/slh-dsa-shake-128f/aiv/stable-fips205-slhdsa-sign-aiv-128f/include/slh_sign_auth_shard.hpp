/**
 * @file slh_sign_auth_shard.hpp
 * @brief Sign HT auth 多 AIV：Host 相位 FORS / AUTH_SHARD / AUTH_REDUCE（禁 SyncAll）。
 *
 * GM：σ 体 [0, sigLen) · chain 槽 @ChainBase · 跨 launch 状态 @StateOff。
 * 布局按 ParamId（须落在 kMaxSig 内；256f 树须抬高 kMaxSig，见 params）。
 *
 * 旁路叶数 = (1<<hp)−1：128f/192f=7 · 256f=15 · s 族更大（另开 workspace）。
 */
#pragma once

/* 须在 slh_shake_keygen.hpp 之后 include（Ctx / SignForsPart / WotsSign）。 */

namespace slh_shake {
namespace SignAuthShard {

constexpr uint32_t kPhaseFors = 10U;
constexpr uint32_t kPhaseAuthShard = 11U;
constexpr uint32_t kPhaseAuthReduce = 12U;

constexpr uint32_t kChainStride = 32U;
/* 状态块按 kMaxN 对齐：n=16/24/32 均不踩 iTree（旧版 iTree@16 仅适用于 128f）。 */
constexpr uint32_t kStatePk = 0U;
constexpr uint32_t kStateITree = kMaxN;          /* 8 B */
constexpr uint32_t kStateILeaf = kMaxN + 8U;     /* 4 B */
constexpr uint32_t kStateLayer = kMaxN + 12U;    /* 4 B */
constexpr uint32_t kStateOff = kMaxN + 16U;      /* 4 B */
constexpr uint32_t kStateBytes = kMaxN + 20U;

/** 已测 128f 保留 20000/48000；192f/256f 紧贴 σ 体后对齐。 */
__aicore__ inline void LayoutFor(ParamId id, uint32_t *chainBase, uint32_t *stateOff)
{
    switch (id) {
    case ParamId::Shake192f:
        *chainBase = 36000U;
        *stateOff = 48000U;
        break;
    case ParamId::Shake256f:
        /* σ=49856 · 15×67×32=32160 → 链@50048 · 态@82208；kMaxSig≥82272 */
        *chainBase = 50048U;
        *stateOff = 82208U;
        break;
    case ParamId::Shake128s:
        /* σ=7856 · 511×35×32=572320 → 链@8192 · 态@580512；kMaxSig≥580576 */
        *chainBase = 8192U;
        *stateOff = 580512U;
        break;
    case ParamId::Shake192s:
        /* σ=16224 · 511×51×32=835392 → 链@16384 · 态@851776；kMaxSig≥851840 */
        *chainBase = 16384U;
        *stateOff = 851776U;
        break;
    case ParamId::Shake256s:
        /* σ=29792 · 255×67×32=547680 → 链@32768 · 态@580448；kMaxSig≥580512 */
        *chainBase = 32768U;
        *stateOff = 580448U;
        break;
    default: /* 128f */
        *chainBase = 20000U;
        *stateOff = 48000U;
        break;
    }
}

__aicore__ inline bool IsSignAuthPhase(uint32_t phase)
{
    return phase == kPhaseFors || phase == kPhaseAuthShard || phase == kPhaseAuthReduce;
}

__aicore__ inline bool LayoutOk(ParamId id, const Params &prm)
{
    uint32_t cb = 0, so = 0;
    LayoutFor(id, &cb, &so);
    if (cb == 0U || so == 0U) {
        return false;
    }
    const uint32_t leaves = (1U << prm.hp) - 1U;
    const uint32_t len = Len(prm.n);
    const uint32_t chainEnd = cb + leaves * len * kChainStride;
    return chainEnd <= so && (so + kStateBytes) <= kMaxSig && prm.n == kN;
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
    const uint32_t stride = kChainStride;
    for (uint32_t w = 0; w < stride / 4U; ++w) {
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
        stride / 4U);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, slotUb, static_cast<int32_t>(stride / 4U));
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void ReadChainRow(__gm__ uint8_t *gSig, uint32_t chainBase, uint32_t leafOrd,
                                    uint32_t chainIdx, uint32_t len, uint8_t *row,
                                    AscendC::LocalTensor<uint32_t> &slotUb)
{
    const uint32_t n = kN;
    const uint32_t stride = kChainStride;
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(
        reinterpret_cast<__gm__ uint32_t *>(gSig + ChainOff(chainBase, leafOrd, chainIdx, len)),
        stride / 4U);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(slotUb, gt, static_cast<int32_t>(stride / 4U));
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t ww = i / 4U;
        const uint32_t sh = (i % 4U) * 8U;
        const uint32_t v = slotUb.GetValue(static_cast<int32_t>(ww));
        row[i] = static_cast<uint8_t>((v >> sh) & 0xffU);
    }
}

__aicore__ inline void StateStore(__gm__ uint8_t *gSig, uint32_t stateOff, const uint8_t *pkFors,
                                  uint64_t iTree, uint32_t iLeaf, uint32_t layer, uint32_t off)
{
    __gm__ uint8_t *st = gSig + stateOff;
    for (uint32_t i = 0; i < kN; ++i) {
        st[kStatePk + i] = pkFors[i];
    }
    for (uint32_t i = 0; i < 8U; ++i) {
        st[kStateITree + i] = static_cast<uint8_t>((iTree >> (8U * i)) & 0xffU);
    }
    for (uint32_t i = 0; i < 4U; ++i) {
        st[kStateILeaf + i] = static_cast<uint8_t>((iLeaf >> (8U * i)) & 0xffU);
        st[kStateLayer + i] = static_cast<uint8_t>((layer >> (8U * i)) & 0xffU);
        st[kStateOff + i] = static_cast<uint8_t>((off >> (8U * i)) & 0xffU);
    }
}

__aicore__ inline void StateLoad(__gm__ uint8_t *gSig, uint32_t stateOff, uint8_t *pkFors,
                                 uint64_t *iTree, uint32_t *iLeaf, uint32_t *layer, uint32_t *off)
{
    __gm__ uint8_t *st = gSig + stateOff;
    for (uint32_t i = 0; i < kN; ++i) {
        pkFors[i] = st[kStatePk + i];
    }
    uint64_t t = 0;
    for (uint32_t i = 0; i < 8U; ++i) {
        t |= static_cast<uint64_t>(st[kStateITree + i]) << (8U * i);
    }
    *iTree = t;
    uint32_t leaf = 0, lay = 0, o = 0;
    for (uint32_t i = 0; i < 4U; ++i) {
        leaf |= static_cast<uint32_t>(st[kStateILeaf + i]) << (8U * i);
        lay |= static_cast<uint32_t>(st[kStateLayer + i]) << (8U * i);
        o |= static_cast<uint32_t>(st[kStateOff + i]) << (8U * i);
    }
    *iLeaf = leaf;
    *layer = lay;
    *off = o;
}

/** phase=FORS：写 R‖FORS，落状态 layer=0 / off=head。仅 core0。 */
__aicore__ inline uint32_t RunFors(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux,
                                   ParamId id, uint32_t msgLen)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid != 0U) {
        return 1U;
    }
    Params prm = GetParams(id);
    uint32_t chainBase = 0, stateOff = 0;
    LayoutFor(id, &chainBase, &stateOff);
    (void)chainBase;
    if (!LayoutOk(id, prm)) {
        return 0U;
    }
    const uint32_t n = prm.n;
    uint8_t sk[kMaxSk];
    uint8_t msg[kMaxMsg];
    uint8_t addrnd[kMaxN];
    uint8_t r[kMaxN];
    uint8_t forsBuf[kMaxK * (1U + kMaxA) * kMaxN];
    uint8_t pkFors[kMaxN];
    const uint32_t skB = SkBytes(prm);
    for (uint32_t i = 0; i < skB; ++i) {
        sk[i] = gKey[i];
    }
    if (msgLen > kMaxMsg) {
        return 0U;
    }
    const uint32_t ml = msgLen;
    for (uint32_t i = 0; i < ml; ++i) {
        msg[i] = gAux[i];
    }
    for (uint32_t i = 0; i < n; ++i) {
        addrnd[i] = gAux[kMaxMsg + i];
    }
    uint64_t iTree = 0;
    uint32_t iLeaf = 0;
    const uint32_t head =
        SignForsPart(id, sk, msg, ml, addrnd, r, forsBuf, pkFors, &iTree, &iLeaf);
    const uint32_t forsSz = head - n;
    for (uint32_t i = 0; i < n; ++i) {
        gSig[i] = r[i];
    }
    for (uint32_t i = 0; i < forsSz; ++i) {
        gSig[n + i] = forsBuf[i];
    }
    StateStore(gSig, stateOff, pkFors, iTree, iLeaf, 0U, head);
    return 1U;
}

/** phase=AUTH_SHARD：本层旁路叶 × owned chains → GM 槽。 */
__aicore__ inline uint32_t RunAuthShard(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig, ParamId id,
                                        uint32_t nCores)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores) {
        return 1U;
    }
    Params prm = GetParams(id);
    uint32_t chainBase = 0, stateOff = 0;
    LayoutFor(id, &chainBase, &stateOff);
    if (!LayoutOk(id, prm)) {
        return 0U;
    }
    const uint32_t n = prm.n;
    const uint32_t len = Len(n);
    uint8_t sk[kMaxSk];
    const uint32_t skB = SkBytes(prm);
    for (uint32_t i = 0; i < skB; ++i) {
        sk[i] = gKey[i];
    }
    uint8_t pkFors[kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0, layer = 0, off = 0;
    StateLoad(gSig, stateOff, pkFors, &iTree, &iLeaf, &layer, &off);
    (void)pkFors;
    (void)off;

    Ctx c{};
    InitFromSk(c, id, sk);
    AdrsZero(c);
    AdrsSetLayer(c, layer);
    AdrsSetTreeAddress(c, iTree);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    pipe.InitBuffer(slotBuf, kChainStride);
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

    const uint32_t hp = c.prm.hp;
    const uint32_t w1 = kW - 1U;
    const uint32_t idx = iLeaf;
    uint32_t leafOrd = 0U;
    uint8_t row[kMaxN];
    for (uint32_t j = 0; j < hp; ++j) {
        uint32_t i = ((idx >> j) ^ 1U) << j;
        const uint32_t leaves = 1U << j;
        for (uint32_t t = 0; t < leaves; ++t) {
            AdrsSetKeyPair(c, i);
            for (uint32_t k = bid; k < len; k += nCores) {
                AdrsSetChain(c, k);
                WotsChain(c, row, w1);
                WriteChainRow(gSig, chainBase, leafOrd, k, len, row, slotUb);
            }
            leafOrd++;
            i++;
        }
    }
    return 1U;
}

/**
 * phase=AUTH_REDUCE：读槽→auth → WotsSign → 写 sx@off；非末层 PkFromSig 更新状态。
 * 仅 core0；末层写完后 meta 由调用方写 sigLen。
 */
__aicore__ inline uint32_t RunAuthReduce(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig, ParamId id,
                                         uint32_t *outSigLen)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid != 0U) {
        return 1U;
    }
    Params prm = GetParams(id);
    uint32_t chainBase = 0, stateOff = 0;
    LayoutFor(id, &chainBase, &stateOff);
    if (!LayoutOk(id, prm)) {
        return 0U;
    }
    const uint32_t n = prm.n;
    const uint32_t len = Len(n);
    uint8_t sk[kMaxSk];
    const uint32_t skB = SkBytes(prm);
    for (uint32_t i = 0; i < skB; ++i) {
        sk[i] = gKey[i];
    }
    uint8_t pkFors[kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0, layer = 0, off = 0;
    StateLoad(gSig, stateOff, pkFors, &iTree, &iLeaf, &layer, &off);

    Ctx c{};
    InitFromSk(c, id, sk);
    AdrsZero(c);
    AdrsSetLayer(c, layer);
    AdrsSetTreeAddress(c, iTree);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    pipe.InitBuffer(slotBuf, kChainStride);
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

    const uint32_t hp = c.prm.hp;
    const uint32_t idx = iLeaf;
    uint8_t auth[kMaxHp * kMaxN];
    uint8_t h[kMaxHp][kMaxN];
    uint8_t tmp[kMaxLen * kMaxN];
    uint32_t leafOrd = 0U;
    for (uint32_t j = 0; j < hp; ++j) {
        uint32_t i = ((idx >> j) ^ 1U) << j;
        const uint32_t leaves = 1U << j;
        int p = -1;
        uint8_t *node = auth + j * n;
        for (uint32_t t = 0; t < leaves; ++t) {
            AdrsSetKeyPair(c, i);
            for (uint32_t k = 0; k < len; ++k) {
                ReadChainRow(gSig, chainBase, leafOrd, k, len, tmp + k * n, slotUb);
            }
            AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
            uint8_t *h0 = (p >= 0) ? h[p] : node;
            p++;
            HashT(c, h0, tmp, len * n);
            for (uint32_t kk = 0; (t >> kk) & 1U; ++kk) {
                AdrsSetTypeClear(c, ADRS_TREE);
                AdrsSetTreeHeight(c, kk + 1U);
                AdrsSetTreeIndex(c, i >> (kk + 1U));
                p--;
                h0 = (p >= 1) ? h[p - 1] : node;
                HashH(c, h0, h0, h[p]);
            }
            leafOrd++;
            i++;
        }
    }

    /* sx = WOTS sig ‖ auth */
    uint8_t sx[kMaxLen * kMaxN + kMaxHp * kMaxN];
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_HASH);
    AdrsSetKeyPair(c, idx);
    WotsSign(c, sx, pkFors);
    for (uint32_t i = 0; i < hp * n; ++i) {
        sx[len * n + i] = auth[i];
    }
    const uint32_t sxSz = len * n + hp * n;
    for (uint32_t i = 0; i < sxSz; ++i) {
        gSig[off + i] = sx[i];
    }
    off += sxSz;

    if (layer + 1U < c.prm.d) {
        XmssPkFromSig(c, pkFors, idx, sx, pkFors);
        iLeaf = static_cast<uint32_t>(iTree & ((1U << c.prm.hp) - 1U));
        iTree >>= c.prm.hp;
        layer++;
        StateStore(gSig, stateOff, pkFors, iTree, iLeaf, layer, off);
        *outSigLen = 0U; /* 未完成 */
    } else {
        StateStore(gSig, stateOff, pkFors, iTree, iLeaf, layer, off);
        *outSigLen = off;
    }
    return 1U;
}

}  // namespace SignAuthShard
}  // namespace slh_shake
