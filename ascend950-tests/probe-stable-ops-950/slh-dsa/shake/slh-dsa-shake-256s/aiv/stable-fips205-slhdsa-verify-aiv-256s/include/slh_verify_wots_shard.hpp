/**
 * @file slh_verify_wots_shard.hpp
 * @brief Verify HT：Host 相位 FORS / VF_SHARD / VF_REDUCE（禁 SyncAll）。
 *
 * 每层 XmssPkFromSig 的重活是 len 路 Chain(sig→pk)；跨核分片写 tmp 槽，
 * REDUCE 做 HashT + auth HashH，更新 node。
 *
 * GM：σ 只读 [0,sigLen) · chain 槽 @ChainBase（len×32）· 状态 @StateOff。
 */
#pragma once

namespace slh_shake {
namespace VerifyWotsShard {

constexpr uint32_t kPhaseFors = 30U;
constexpr uint32_t kPhaseVfShard = 31U;
constexpr uint32_t kPhaseVfReduce = 32U;
constexpr uint32_t kChainStride = 32U;
constexpr uint32_t kStateNode = 0U;
constexpr uint32_t kStateITree = kMaxN;
constexpr uint32_t kStateILeaf = kMaxN + 8U;
constexpr uint32_t kStateLayer = kMaxN + 12U;
constexpr uint32_t kStateOff = kMaxN + 16U; /* sx 在 σ 内偏移 */
constexpr uint32_t kStateBytes = kMaxN + 20U;

__aicore__ inline void LayoutFor(ParamId id, uint32_t *chainBase, uint32_t *stateOff)
{
    switch (id) {
    case ParamId::Shake192f:
        *chainBase = 36000U; /* after σ=35664; len=51×32=1632 */
        *stateOff = 38000U;
        break;
    case ParamId::Shake256f:
        *chainBase = 50048U;
        *stateOff = 52208U; /* 67×32=2144 */
        break;
    case ParamId::Shake128s:
        *chainBase = 10000U; /* after σ=7856; len=35×32 */
        *stateOff = 12000U;
        break;
    case ParamId::Shake192s:
        *chainBase = 18000U;
        *stateOff = 20000U;
        break;
    case ParamId::Shake256s:
        *chainBase = 32000U;
        *stateOff = 35000U;
        break;
    default: /* 128f σ=17088 */
        *chainBase = 20000U;
        *stateOff = 22000U;
        break;
    }
}

__aicore__ inline bool IsVerifyShardPhase(uint32_t phase)
{
    return phase == kPhaseFors || phase == kPhaseVfShard || phase == kPhaseVfReduce;
}

__aicore__ inline bool LayoutOk(ParamId id, const Params &prm)
{
    uint32_t cb = 0, so = 0;
    LayoutFor(id, &cb, &so);
    if (cb == 0U || prm.n != kN) {
        return false;
    }
    const uint32_t need = cb + Len(prm.n) * kChainStride;
    return need <= so && (so + kStateBytes) <= kMaxSig;
}

__aicore__ inline void StateStore(__gm__ uint8_t *gSig, uint32_t stateOff, const uint8_t *node,
                                  uint64_t iTree, uint32_t iLeaf, uint32_t layer, uint32_t off)
{
    __gm__ uint8_t *st = gSig + stateOff;
    for (uint32_t i = 0; i < kN; ++i) {
        st[kStateNode + i] = node[i];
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

__aicore__ inline void StateLoad(__gm__ uint8_t *gSig, uint32_t stateOff, uint8_t *node,
                                 uint64_t *iTree, uint32_t *iLeaf, uint32_t *layer, uint32_t *off)
{
    __gm__ uint8_t *st = gSig + stateOff;
    for (uint32_t i = 0; i < kN; ++i) {
        node[i] = st[kStateNode + i];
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

__aicore__ inline void WriteTmpRow(__gm__ uint8_t *gSig, uint32_t chainBase, uint32_t chainIdx,
                                   const uint8_t *row, AscendC::LocalTensor<uint32_t> &slotUb)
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
        reinterpret_cast<__gm__ uint32_t *>(gSig + chainBase + chainIdx * kChainStride),
        kChainStride / 4U);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, slotUb, static_cast<int32_t>(kChainStride / 4U));
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void ReadTmpRow(__gm__ uint8_t *gSig, uint32_t chainBase, uint32_t chainIdx,
                                  uint8_t *row, AscendC::LocalTensor<uint32_t> &slotUb)
{
    const uint32_t n = kN;
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(
        reinterpret_cast<__gm__ uint32_t *>(gSig + chainBase + chainIdx * kChainStride),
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

/** phase=FORS：VerifyForsPart；状态 layer=0 / off=head。仅 core0。σ 在 gSig。 */
__aicore__ inline uint32_t RunFors(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux,
                                   ParamId id, uint32_t msgLen, uint32_t sigLen)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid != 0U) {
        return 1U;
    }
    Params prm = GetParams(id);
    uint32_t chainBase = 0, stateOff = 0;
    LayoutFor(id, &chainBase, &stateOff);
    (void)chainBase;
    if (!LayoutOk(id, prm) || sigLen != SigBytesFromParams(prm)) {
        return 0U;
    }
    const uint32_t n = prm.n;
    uint8_t pk[kMaxPk];
    uint8_t msg[kMaxMsg];
    const uint32_t pkB = PkBytes(prm);
    for (uint32_t i = 0; i < pkB; ++i) {
        pk[i] = gKey[i];
    }
    if (msgLen > kMaxMsg) {
        return 0U;
    }
    const uint32_t ml = msgLen;
    for (uint32_t i = 0; i < ml; ++i) {
        msg[i] = gAux[i];
    }
    uint8_t pkFors[kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0;
    const uint32_t forsSz = n * prm.k * (1U + prm.a);
    /* ccec：VerifyForsPart 参数须 Local；先把 R‖FORS 从 GM 拷入栈 */
    uint8_t rLoc[kMaxN];
    uint8_t forsLoc[kMaxK * (1U + kMaxA) * kMaxN];
    for (uint32_t i = 0; i < n; ++i) {
        rLoc[i] = gSig[i];
    }
    for (uint32_t i = 0; i < forsSz; ++i) {
        forsLoc[i] = gSig[n + i];
    }
    (void)VerifyForsPart(id, pk, msg, ml, rLoc, forsLoc, pkFors, &iTree, &iLeaf);
    const uint32_t head = n + forsSz;
    StateStore(gSig, stateOff, pkFors, iTree, iLeaf, 0U, head);
    return 1U;
}

/** phase=VF_SHARD：本层 sx 的 owned Chain → tmp 槽。 */
__aicore__ inline uint32_t RunVfShard(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig, ParamId id,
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
    uint8_t pk[kMaxPk];
    for (uint32_t i = 0; i < PkBytes(prm); ++i) {
        pk[i] = gKey[i];
    }
    uint8_t node[kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0, layer = 0, off = 0;
    StateLoad(gSig, stateOff, node, &iTree, &iLeaf, &layer, &off);

    Ctx c{};
    InitFromPk(c, id, pk);
    if (layer > 0U) {
        /* iTree/iLeaf 已在上一 REDUCE 更新；与 VerifyHtLayer 首层特判对齐 */
    }
    AdrsZero(c);
    AdrsSetLayer(c, layer);
    AdrsSetTreeAddress(c, iTree);
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_HASH);
    AdrsSetKeyPair(c, iLeaf);

    const __gm__ uint8_t *sx = gSig + off;
    uint32_t vm[kMaxLen];
    WotsCsum(c, vm, node);
    const uint32_t t = kW - 1U;

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    pipe.InitBuffer(slotBuf, kChainStride);
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

    uint8_t row[kMaxN];
    for (uint32_t i = bid; i < len; i += nCores) {
        AdrsSetChain(c, i);
        /* Chain 从 sig 段续到 w-1 */
        uint8_t start[kMaxN];
        for (uint32_t b = 0; b < n; ++b) {
            start[b] = sx[i * n + b];
        }
        Chain(c, row, start, vm[i], t - vm[i]);
        WriteTmpRow(gSig, chainBase, i, row, slotUb);
    }
    return 1U;
}

/** phase=VF_REDUCE：HashT + auth → 更新 node；末层写 accept 到 meta 由调用方。 */
__aicore__ inline uint32_t RunVfReduce(__gm__ uint8_t *gKey, __gm__ uint8_t *gSig, ParamId id,
                                       uint32_t *outAccept)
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
    uint8_t pk[kMaxPk];
    for (uint32_t i = 0; i < PkBytes(prm); ++i) {
        pk[i] = gKey[i];
    }
    uint8_t node[kMaxN];
    uint64_t iTree = 0;
    uint32_t iLeaf = 0, layer = 0, off = 0;
    StateLoad(gSig, stateOff, node, &iTree, &iLeaf, &layer, &off);

    Ctx c{};
    InitFromPk(c, id, pk);
    AdrsZero(c);
    AdrsSetLayer(c, layer);
    AdrsSetTreeAddress(c, iTree);
    AdrsSetKeyPair(c, iLeaf);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> slotBuf;
    pipe.InitBuffer(slotBuf, kChainStride);
    AscendC::LocalTensor<uint32_t> slotUb = slotBuf.Get<uint32_t>();

    uint8_t tmp[kMaxLen * kMaxN];
    for (uint32_t i = 0; i < len; ++i) {
        ReadTmpRow(gSig, chainBase, i, tmp + i * n, slotUb);
    }
    AdrsSetTypeClearNotKp(c, ADRS_WOTS_PK);
    uint8_t root[kMaxN];
    HashT(c, root, tmp, len * n);

    const __gm__ uint8_t *sx = gSig + off;
    const __gm__ uint8_t *auth = sx + len * n;
    AdrsSetTypeClear(c, ADRS_TREE);
    uint32_t idx = iLeaf;
    for (uint32_t k = 0; k < c.prm.hp; ++k) {
        AdrsSetTreeHeight(c, k + 1U);
        AdrsSetTreeIndex(c, idx >> (k + 1U));
        uint8_t ab[kMaxN];
        for (uint32_t b = 0; b < n; ++b) {
            ab[b] = auth[k * n + b];
        }
        if (((idx >> k) & 1U) == 0U) {
            HashH(c, root, root, ab);
        } else {
            HashH(c, root, ab, root);
        }
    }
    MemCpy(node, root, n);
    off += XmssSigBytes(prm);

    if (layer + 1U < c.prm.d) {
        layer++;
        iLeaf = static_cast<uint32_t>(iTree & ((1U << c.prm.hp) - 1U));
        iTree >>= c.prm.hp;
        StateStore(gSig, stateOff, node, iTree, iLeaf, layer, off);
        *outAccept = 0U; /* 未完成 */
    } else {
        /* 与 pk_root 比较 */
        Ctx c2{};
        InitFromPk(c2, id, pk);
        uint32_t ok = 1U;
        for (uint32_t i = 0; i < n; ++i) {
            if (node[i] != c2.pk_root[i]) {
                ok = 0U;
                break;
            }
        }
        StateStore(gSig, stateOff, node, iTree, iLeaf, layer, off);
        *outAccept = ok;
    }
    return 1U;
}

}  // namespace VerifyWotsShard
}  // namespace slh_shake
