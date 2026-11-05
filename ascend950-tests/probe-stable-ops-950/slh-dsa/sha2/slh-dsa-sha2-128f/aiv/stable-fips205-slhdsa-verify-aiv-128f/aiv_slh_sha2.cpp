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


#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)
__attribute__((noinline)) __aicore__ uint32_t Sha2SignForsPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, slh_sha2::ParamId id,
    const slh_sha2::Params &prm, uint32_t n, uint32_t msgLen, uint8_t *pkFors, uint64_t *iTree,
    uint32_t *iLeaf)
{
    /*
     * 950PR：全量 forsBuf（256s=10560）与 ForsNode 同帧会栈溢出 → meta 变 0。
     * 按树 chunk[(1+a)·n]≤480B 流式 GmWrite，roots[k·n]≤704B 聚合成 pkFors。
     */
    uint8_t sk[slh_sha2::kMaxSk];
    uint8_t msg[slh_sha2::kMaxMsg];
    uint8_t addrnd[slh_sha2::kMaxN];
    uint8_t r[slh_sha2::kMaxN];
    uint8_t treeBuf[(1U + slh_sha2::kMaxA) * slh_sha2::kMaxN];
    uint8_t roots[slh_sha2::kMaxK * slh_sha2::kMaxN];
    uint8_t digest[slh_sha2::kMaxM];
    uint32_t vi[slh_sha2::kMaxK];
    const uint32_t skB = slh_sha2::SkBytes(prm);
    GmRead(sk, gKey, skB);
    if (msgLen > slh_sha2::kMaxMsg) {
        return 0U;
    }
    const uint32_t ml = msgLen;
    GmRead(msg, gAux, ml);
    GmReadAt(addrnd, gAux, slh_sha2::kMaxMsg, n);

    slh_sha2::Ctx c{};
    slh_sha2::InitFromSk(c, id, sk);
    slh_sha2::HashPrfMsg(c, r, addrnd, msg, ml);
    slh_sha2::HashHMsg(c, digest, r, msg, ml);
    slh_sha2::SplitDigest(c, iTree, iLeaf, digest);
    slh_sha2::AdrsZero(c);
    slh_sha2::AdrsSetTreeAddress(c, *iTree);
    slh_sha2::AdrsSetTypeClearNotKp(c, slh_sha2::ADRS_FORS_TREE);
    slh_sha2::AdrsSetKeyPair(c, *iLeaf);

    const uint32_t a = c.prm.a;
    const uint32_t kTrees = c.prm.k;
    const uint32_t treeBytes = n * (1U + a);
    slh_sha2::Base2b(vi, digest, a, kTrees);
    GmWrite(gSig, r, n);
    uint32_t off = n;
    for (uint32_t i = 0; i < kTrees; ++i) {
        slh_sha2::AdrsSetTypeClearNotKp(c, slh_sha2::ADRS_FORS_TREE);
        slh_sha2::AdrsSetKeyPair(c, *iLeaf);
        slh_sha2::ForsSignOneTree(c, treeBuf, i, vi[i]);
        GmWriteAt(gSig, off, treeBuf, treeBytes);
        slh_sha2::AdrsSetTypeClearNotKp(c, slh_sha2::ADRS_FORS_TREE);
        slh_sha2::AdrsSetKeyPair(c, *iLeaf);
        slh_sha2::ForsPkOneTree(c, roots + i * n, treeBuf, i, vi[i]);
        off += treeBytes;
    }
    slh_sha2::AdrsSetTypeClearNotKp(c, slh_sha2::ADRS_FORS_ROOTS);
    slh_sha2::HashT(c, pkFors, roots, kTrees * n);
    return off;
}

__attribute__((noinline)) __aicore__ uint32_t Sha2SignHtPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, slh_sha2::ParamId id, const slh_sha2::Params &prm,
    uint8_t *pkFors, uint64_t *iTree, uint32_t *iLeaf, uint32_t head)
{
    uint8_t sk[slh_sha2::kMaxSk];
    uint8_t sx[slh_sha2::kMaxLen * slh_sha2::kMaxN + slh_sha2::kMaxHp * slh_sha2::kMaxN];
    GmRead(sk, gKey, slh_sha2::SkBytes(prm));
    const uint32_t sxSz = slh_sha2::XmssSigBytes(prm);
    uint32_t off = head;
    for (uint32_t j = 0; j < prm.d; ++j) {
        slh_sha2::SignHtLayer(id, sk, pkFors, iTree, iLeaf, j, sx);
        GmWriteAt(gSig, off, sx, sxSz);
        off += sxSz;
    }
    return off;
}
#endif

#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 3)
__attribute__((noinline)) __aicore__ uint32_t Sha2VerifyForsPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, __gm__ uint8_t *gAux, slh_sha2::ParamId id,
    const slh_sha2::Params &prm, uint32_t n, uint32_t msgLen, uint8_t *pkFors, uint64_t *iTree,
    uint32_t *iLeaf, uint32_t *offOut)
{
    /* 同 Sign：按树 GmRead，禁全量 forsBuf 与 ForsPk 同帧。 */
    uint8_t pk[slh_sha2::kMaxPk];
    uint8_t msg[slh_sha2::kMaxMsg];
    uint8_t r[slh_sha2::kMaxN];
    uint8_t treeBuf[(1U + slh_sha2::kMaxA) * slh_sha2::kMaxN];
    uint8_t roots[slh_sha2::kMaxK * slh_sha2::kMaxN];
    uint8_t digest[slh_sha2::kMaxM];
    uint32_t vi[slh_sha2::kMaxK];
    const uint32_t pkB = slh_sha2::PkBytes(prm);
    GmRead(pk, gKey, pkB);
    if (msgLen > slh_sha2::kMaxMsg) {
        return 0U;
    }
    const uint32_t ml = msgLen;
    GmRead(msg, gAux, ml);
    GmRead(r, gSig, n);

    slh_sha2::Ctx c{};
    slh_sha2::InitFromPk(c, id, pk);
    slh_sha2::HashHMsg(c, digest, r, msg, ml);
    slh_sha2::SplitDigest(c, iTree, iLeaf, digest);
    slh_sha2::AdrsZero(c);
    slh_sha2::AdrsSetTreeAddress(c, *iTree);
    slh_sha2::AdrsSetTypeClearNotKp(c, slh_sha2::ADRS_FORS_TREE);
    slh_sha2::AdrsSetKeyPair(c, *iLeaf);

    const uint32_t a = c.prm.a;
    const uint32_t kTrees = c.prm.k;
    const uint32_t treeBytes = n * (1U + a);
    slh_sha2::Base2b(vi, digest, a, kTrees);
    uint32_t off = n;
    for (uint32_t i = 0; i < kTrees; ++i) {
        GmReadAt(treeBuf, gSig, off, treeBytes);
        slh_sha2::AdrsSetTypeClearNotKp(c, slh_sha2::ADRS_FORS_TREE);
        slh_sha2::AdrsSetKeyPair(c, *iLeaf);
        slh_sha2::ForsPkOneTree(c, roots + i * n, treeBuf, i, vi[i]);
        off += treeBytes;
    }
    slh_sha2::AdrsSetTypeClearNotKp(c, slh_sha2::ADRS_FORS_ROOTS);
    slh_sha2::HashT(c, pkFors, roots, kTrees * n);
    *offOut = off;
    return 1U;
}

__attribute__((noinline)) __aicore__ uint32_t Sha2VerifyHtPhase(
    __gm__ uint8_t *gKey, __gm__ uint8_t *gSig, slh_sha2::ParamId id, const slh_sha2::Params &prm,
    uint32_t n, uint8_t *node, uint64_t *iTree, uint32_t *iLeaf, uint32_t off)
{
    uint8_t pk[slh_sha2::kMaxPk];
    uint8_t sx[slh_sha2::kMaxLen * slh_sha2::kMaxN + slh_sha2::kMaxHp * slh_sha2::kMaxN];
    GmRead(pk, gKey, slh_sha2::PkBytes(prm));
    const uint32_t want = slh_sha2::SigBytesFromParams(prm);
    const uint32_t sxSz = slh_sha2::XmssSigBytes(prm);
    for (uint32_t j = 0; j < prm.d; ++j) {
        GmReadAt(sx, gSig, off, sxSz);
        slh_sha2::VerifyHtLayer(id, pk, node, iTree, iLeaf, j, sx);
        off += sxSz;
    }
    slh_sha2::Ctx c{};
    slh_sha2::InitFromPk(c, id, pk);
    return (slh_sha2::MemCmp(node, c.pk_root, n) == 0 && off == want) ? 1U : 0U;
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
        uint32_t peekW[4];
        ReadMetaWords(reinterpret_cast<__gm__ uint32_t *>(meta), peekW);
        const uint32_t phasePeek = peekW[3];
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

    uint32_t metaW[4];
    ReadMetaWords(gMeta, metaW);
    const uint32_t meta0 = metaW[0];
    const uint32_t meta1 = metaW[1];
    const uint32_t meta2 = metaW[2];
    const slh_sha2::ParamId id = static_cast<slh_sha2::ParamId>(meta0);
    const uint32_t mode = meta1;
    const uint32_t msgLen = meta2;

    /* Device runtime mode-gate removed: Host already pins F205_INTERNAL_OP and
     * compile-face strips other Run* paths. A CCE miscompile on SHA2 Sign auth-shard
     * NPU made the early-return gate corrupt HT layers (CPU twin unaffected). */
    const slh_sha2::Params prm = slh_sha2::GetParams(id);
    const uint32_t n = prm.n;

/* F205_FACE_WRAP:sha2_keygen */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)
    if (mode == static_cast<uint32_t>(slh_sha2::Mode::Keygen)) {
        uint8_t seed3[slh_sha2::kMaxSeedTriple];
        uint8_t pk[slh_sha2::kMaxPk];
        uint8_t sk[slh_sha2::kMaxSk];
        const uint32_t seedBytes = slh_sha2::SeedTriple(prm);
        GmRead(seed3, gKey, seedBytes);
        slh_sha2::KeygenInternal(id, seed3, pk, sk);
        const uint32_t pkB = slh_sha2::PkBytes(prm);
        const uint32_t skB = slh_sha2::SkBytes(prm);
        GmWrite(gSig, pk, pkB);
    GmWrite(gAux, sk, skB);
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
        GmRead(seed3, gKey, seedBytes);
        slh_sha2::WotsPkgenLeaf0(id, seed3, wots);
        GmWrite(gSig, wots, n);
        GmFillZeroAt(gSig , n, slh_sha2::PkBytes(prm) - n);
        GmFillZero(gAux, slh_sha2::SkBytes(prm));
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, n);
        continue;
    }
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:sha2_sign */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)
    if (mode == static_cast<uint32_t>(slh_sha2::Mode::Sign)) {
        uint8_t pkFors[slh_sha2::kMaxN];
        uint64_t iTree = 0;
        uint32_t iLeaf = 0;
        const uint32_t head =
            Sha2SignForsPhase(gKey, gSig, gAux, id, prm, n, msgLen, pkFors, &iTree, &iLeaf);
        if (head == 0U) {
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);
            continue;
        }
        const uint32_t off = Sha2SignHtPhase(gKey, gSig, id, prm, pkFors, &iTree, &iLeaf, head);
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, off);
        continue;
    }
#endif /* F205_INTERNAL_OP face */

/* F205_FACE_WRAP:sha2_verify */
#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 3)
    if (mode == static_cast<uint32_t>(slh_sha2::Mode::Verify)) {
#if defined(SLH_VERIFY_WOTS_SHARD)
        uint32_t phaseW[4];
            ReadMetaWords(gMeta, phaseW);
            const uint32_t phase = phaseW[3];
        if (slh_sha2::VerifyWotsShard::IsVerifyShardPhase(phase)) {
            const uint32_t sigLen = slh_sha2::SigBytesFromParams(prm);
            RunVerifyWotsShardPhase(gKey0, gSig0, gAux0, gMeta0, id, msgLen, sigLen, meta0, meta1,
                                    meta2, nCores, phase);
            continue;
        }
#endif
        uint8_t pkFors[slh_sha2::kMaxN];
        uint8_t node[slh_sha2::kMaxN];
        uint64_t iTree = 0;
        uint32_t iLeaf = 0;
        uint32_t off = 0;
        if (Sha2VerifyForsPhase(gKey, gSig, gAux, id, prm, n, msgLen, pkFors, &iTree, &iLeaf,
                                &off) == 0U) {
            WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);
            continue;
        }
        for (uint32_t i = 0; i < n; ++i) {
            node[i] = pkFors[i];
        }
        const uint32_t result = Sha2VerifyHtPhase(gKey, gSig, id, prm, n, node, &iTree, &iLeaf, off);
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
