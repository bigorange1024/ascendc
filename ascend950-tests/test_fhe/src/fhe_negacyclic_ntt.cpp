/**
 * N=65536 的 RegTensor 负循环 NTT / INTT。单 AIV，不跨核。
 *
 * 在流水线中的位置：阶段 5。蝶形配对、列融合和行的六级折叠次数都与阶段 4 相同。
 * 模数 q 由 Host launch 传入。加减、比较和 2*q 都用这个 q，不读 kFheQ。
 * 列蝶形 VF 内 Shoup 差 r 与写出前的和、差可以不在 [0,q)，StoreAlign 前折回。
 * stage 0 里 start%4==2 的差在写 GM 前再乘 stage 1 表第 1 号根；stage 1 蝶形改读 0 号槽。
 * 64 点行的六级在 SetValue 写回 kUbRow 前仍最多折叠两次，GM 上仍是 [0,q)。
 * 端点对照 scripts/host_math_ntt_intt.py。正变换必须落在本次 q 的 [0,q)。
 * 表布局偏移见 include/fhe_ntt_tables.hpp，不随 q 改变。NiFHE 与 cann/crypto 不参与这条通过线。
 *
 * 背景：循环 NTT 拆成沿 j2 的 1024 点（整寄存器广播根）和沿 j1 的 64 点
 * （寄存器内 Gather/Scatter）。未采用：把 N^{-1} 折进蝶形，或改小 N。
 *
 * 同步：每个向量对在 MTE2、V、MTE3 之间用事件对隔开，不用 PIPE_ALL。
 * 同一 UB 上 Scatter 之后用 LocalMemBar，再让下一次 Gather 读。
 */
#include "kernel_operator.h"
#include "fhe_ntt_tables.hpp"

#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510

using AscendC::GlobalTensor;
using AscendC::LocalTensor;
using AscendC::TBuf;
using AscendC::TPipe;
using AscendC::TPosition;
using AscendC::HardEvent;

// UB 分区（元素个数）。48 KiB 缓冲盖住这些窗口，远小于 950PR 单 AIV 的 UB。
constexpr int kUbU = 0;
constexpr int kUbV = 64;
constexpr int kUbRow = 128;
// 列 DIT 阶段 3 把下一级根铺在行缓冲上。kUbRow 到 kUbRev 有 128 个 uint32，
// 前 64 是 w_next，后 64 是它的 Shoup。列 DIT 与行 DIT 不同时占用这里。
constexpr int kUbColNextW = kUbRow;
constexpr int kUbColNextWs = kUbRow + 64;
constexpr int kUbRev = 256;
constexpr int kUbTw = 1280;
constexpr int kUbTws = 1792;
constexpr int kUbIdx = 2304;
constexpr int kUbTile = 2560;
constexpr int kUbTout = 6656;
constexpr int kUbBytes = 48 * 1024;

// 事件对：源 pipe 写完，目的 pipe 才读。固定用 0 号事件，每次都等完再发下一次。
// 来源：CANN 9.1 basic_api kernel_operator_block_sync_intf.h 的 SetFlag / WaitFlag。
template <HardEvent Event>
__aicore__ inline void Barrier()
{
    AscendC::SetFlag<Event>(0);
    AscendC::WaitFlag<Event>(0);
}
__aicore__ inline void BarrierMte2V() { Barrier<HardEvent::MTE2_V>(); }
__aicore__ inline void BarrierVMte3() { Barrier<HardEvent::V_MTE3>(); }
__aicore__ inline void BarrierMte3Mte2() { Barrier<HardEvent::MTE3_MTE2>(); }
__aicore__ inline void BarrierMte2Mte3() { Barrier<HardEvent::MTE2_MTE3>(); }
// 标量 GetValue 走 Scalar 口。MTE2 落 UB 之后等这条，再读表。
__aicore__ inline void BarrierMte2S() { Barrier<HardEvent::MTE2_S>(); }
// 标量 SetValue 写完 UB，MTE3 才能把它搬回 GM。
__aicore__ inline void BarrierSMte3() { Barrier<HardEvent::S_MTE3>(); }

/**
 * Shoup 乘：out = a·w (mod q)，w 与 w_shoup=floor(w·2^32/q) 按 lane 对齐。
 * 输入 a、w 都在 [0,q)。qMod 是 Host 传入的模数，满足 2^27<q<2^28。
 * 低 32 位差 r < q + q^2/2^32 < q+2^24 < 2q，所以写出前最多减一次 q。
 * 点乘这条不要加第二次。Mull 的 hi 就是乘积的高 32 位，也就是 >>32。
 * 算术用 qMod，不读 kFheQ。q-1 放进寄存器后再 Compare，不用 kFheQm1 立即数。
 */
__simd_callee__ inline void ShoupMulReg(AscendC::Reg::RegTensor<uint32_t>& out,
                                        AscendC::Reg::RegTensor<uint32_t>& a,
                                        AscendC::Reg::RegTensor<uint32_t>& w,
                                        AscendC::Reg::RegTensor<uint32_t>& ws,
                                        uint32_t qMod,
                                        AscendC::Reg::MaskReg& m)
{
    using namespace AscendC::Reg;
    RegTensor<uint32_t> plo, phi, qlo, qhi, quot, q, qm1, rlo, folded;
    MaskReg ge;
    // 本次模数铺满 lane。q-1 同样来自 qMod，比较对象是寄存器，不是立即数。
    Duplicate(q, qMod);
    Duplicate(qm1, qMod - 1u);
    // 真值差已证明在 [0, 2^32)。低 32 位的回绕减法就是这个差，高位不必再加回来。
    Mull(plo, phi, a, w, m);
    Mull(qlo, quot, a, ws, m);
    Mull(qlo, qhi, quot, q, m);
    // phi、qhi 只参与证明「差的高 32 位是 0」。低 32 位回绕减法已经是规范前的剩余。
    Sub(rlo, plo, qlo, m);
    // r < 2q。大于 q-1 就减一次 q。不要再减第二次。
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, rlo, qm1, m);
    Sub(folded, rlo, q, m);
    Select(out, folded, rlo, ge);
}

/**
 * 和、差折回 [0,q)。u、v 已经在 [0,q)，所以和小于 2q，差最多借一次 q。
 * 先写和。调用方必须让 sum 和 u 不是同一个寄存器，否则后面的差读到的是和。
 * qMod 是 Host 传入的模数。本函数当前没有调用方，模数来源仍与列蝶形一致，不读 kFheQ。
 */
__simd_callee__ inline void AddSubModReg(AscendC::Reg::RegTensor<uint32_t>& sum,
                                         AscendC::Reg::RegTensor<uint32_t>& diff,
                                         AscendC::Reg::RegTensor<uint32_t>& u,
                                         AscendC::Reg::RegTensor<uint32_t>& v,
                                         uint32_t qMod,
                                         AscendC::Reg::MaskReg& m)
{
    using namespace AscendC::Reg;
    RegTensor<uint32_t> q, qm1, folded, wrapped;
    MaskReg ge, lt;
    Duplicate(q, qMod);
    Duplicate(qm1, qMod - 1u);
    Add(sum, u, v, m);
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, sum, qm1, m);
    Sub(folded, sum, q, m);
    Select(sum, folded, sum, ge);
    Compare<uint32_t, AscendC::CMPMODE::LT>(lt, u, v, m);
    Sub(diff, u, v, m);
    Add(wrapped, diff, q, m);
    Select(diff, wrapped, diff, lt);
}

/**
 * 列蝶形：64 个 lane 共用同一个根 w。u、v 各是连续 64 个 uint32，都在 [0,q)。
 * 外壳把这两段 UB 写回 GM，供下一级 Shoup 使用，所以写出值必须在 [0,q)。
 *
 * 阶段 2：组内先留非规范剩余，只在 StoreAlign 前折回。
 * 不调用 ShoupMulReg / AddSubModReg：前者会把差 r 折进 [0,q)，后者只减一次 q。
 * qMod 是 Host 传入的模数，2^27<q<2^28，所以 2*q 放得进 uint32。
 * 低 32 位差 r < q + q^2/2^32 < q+2^24 < 2q。这里不要对 r 减 q。
 * 和 s=u+r < q + (q+2^24) = 2q+2^24 < 3q，也不溢出 uint32。
 * 差走 t=u+(2q-r)，避免 u-r 在 r>u 时 uint32 回绕。r<2q 所以 2q-r 不借位。
 * t < q+2q = 3q。r 大、u 小时 t 可以已经小于 q。折叠条件仍是大于 q-1 才减 q。
 * s 与 t 都小于 3q，所以各最多减两次 q 就落进 [0,q)。不要加第三次。
 * 和 s 与原来的 u 各占一个寄存器。阶段 1 共用时，差支路会读到和。
 * 未折叠的 r、以及写出前的 s、t 只留在寄存器里，不写 GM。
 */
__simd_vf__ inline void ColButterflyVF(__ubuf__ uint32_t* u, __ubuf__ uint32_t* v,
                                       uint32_t w, uint32_t ws, uint32_t qMod)
{
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<uint32_t>();
    MaskReg ge;
    // u0 活到 s、t 都算完。sRaw 不能写回 u0。
    RegTensor<uint32_t> u0, v0, wreg, wsreg, q, qm1;
    RegTensor<uint32_t> plo, phi, qlo, quot, qhi, r, twoq, gap;
    RegTensor<uint32_t> sRaw, sOnce, sOut, tRaw, tOnce, tOut, folded;
    LoadAlign(u0, u);
    LoadAlign(v0, v);
    Duplicate(wreg, w);
    Duplicate(wsreg, ws);
    // 模数、q-1、2*q 都从本次 qMod 来。2*q 在标量上算好再广播，q<2^28 时不溢出。
    Duplicate(q, qMod);
    Duplicate(qm1, qMod - 1u);
    Duplicate(twoq, qMod * 2u);
    // 低 32 位差 r。phi、qhi 只对应「差的高 32 位是 0」那条已有证明，不参与写出。
    Mull(plo, phi, v0, wreg, m);
    Mull(qlo, quot, v0, wsreg, m);
    Mull(qlo, qhi, quot, q, m);
    Sub(r, plo, qlo, m);
    // r 停在小于 2q 的非规范剩余。这里不要做「大于 q-1 就减 q」。
    // s=u+r。上界小于 3q，不溢出 uint32。
    Add(sRaw, u0, r, m);
    // t=u+(2q-r)。先减 r 再加 u。r<2q，2q-r 不借位，两步都不溢出。
    Sub(gap, twoq, r, m);
    Add(tRaw, u0, gap, m);
    // s 第一次折叠：大于寄存器里的 q-1 则减 q，否则保持。sRaw 仍是未折叠的和。
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, sRaw, qm1, m);
    Sub(folded, sRaw, q, m);
    Select(sOnce, folded, sRaw, ge);
    // s 第二次折叠。s<3q，减过一次后小于 2q，再减一次进入 [0,q)。不要加第三次。
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, sOnce, qm1, m);
    Sub(folded, sOnce, q, m);
    Select(sOut, folded, sOnce, ge);
    // t 同样两次。t 可能一开始就小于 q，第一次比较为假，不会多减。
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, tRaw, qm1, m);
    Sub(folded, tRaw, q, m);
    Select(tOnce, folded, tRaw, ge);
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, tOnce, qm1, m);
    Sub(folded, tOnce, q, m);
    Select(tOut, folded, tOnce, ge);
    // 只写折叠后的 s、t。二者在 [0,q)。r、sRaw、tRaw 不进这条 StoreAlign。
    StoreAlign(u, sOut, m);
    StoreAlign(v, tOut, m);
}

/**
 * 把一颗标量根和它的 Shoup 商铺满 64 个 lane。
 * PointwiseVF 按 lane 取根。列上这 64 个系数共用同一颗下一级根。
 * 只写 wDst、wsDst，不读多项式，也不改点乘本身。
 */
__simd_vf__ inline void BroadcastTwiddleVF(__ubuf__ uint32_t* wDst, __ubuf__ uint32_t* wsDst,
                                          uint32_t w, uint32_t ws)
{
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<uint32_t>();
    RegTensor<uint32_t> wv, wsv;
    Duplicate(wv, w);
    Duplicate(wsv, ws);
    StoreAlign(wDst, wv, m);
    StoreAlign(wsDst, wsv, m);
}

/** 点乘：每个 lane 自己的根。用于 ψ^j、ω^{k2·j1} 和逆变换写出时的 N^{-1}·ψ^{-j}。 */
__simd_vf__ inline void PointwiseVF(__ubuf__ uint32_t* a, __ubuf__ uint32_t* w,
                                    __ubuf__ uint32_t* ws, uint32_t qMod)
{
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<uint32_t>();
    RegTensor<uint32_t> av, wv, wsv, out;
    LoadAlign(av, a);
    LoadAlign(wv, w);
    LoadAlign(wsv, ws);
    // qMod 传给 Shoup。点乘仍只减一次 q，不改成列蝶形的两次折叠。
    ShoupMulReg(out, av, wv, wsv, qMod, m);
    StoreAlign(a, out, m);
}

/**
 * 把 64×64 的小块转置一行。tile 按 local_k 行、i1 列存放。
 * 取出的 64 个数是 Y[i1·1024 + k2base + t]，t=0..63，写到 dst 的连续 64 元。
 */
__simd_vf__ inline void TransposeLaneVF(__ubuf__ uint32_t* tile, __ubuf__ uint32_t* dst,
                                        uint32_t i1)
{
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<uint32_t>();
    RegTensor<uint32_t> lane, idx, v;
    Arange((RegTensor<int32_t>&) lane, int32_t(0));
    ShiftLefts(idx, lane, int16_t(6), m);
    Adds(idx, idx, i1, m);
    Gather(v, tile, idx, m);
    StoreAlign(dst, v, m);
}

class FheNegacyclicNtt {
public:
    __aicore__ inline void Init(GM_ADDR in, GM_ADDR fwd, GM_ADDR inv, GM_ADDR work,
                                GM_ADDR scratch, GM_ADDR tables, uint32_t q)
    {
        inGm_.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t*>(in));
        fwdGm_.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t*>(fwd));
        invGm_.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t*>(inv));
        workGm_.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t*>(work));
        scratchGm_.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t*>(scratch));
        tableGm_.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t*>(tables));
        // q 是本次 launch 的模数。后面的蝶形和点乘都读它，不读 kFheQ。
        q_ = q;
        pipe_.InitBuffer(buf_, kUbBytes);
        ub_ = buf_.Get<uint32_t>();
    }

    __aicore__ inline void Run()
    {
        // 正变换：ψ 扭转 + ω 的二维 DIT，写出自然序求值。
        Twist(kOffPsiW, kOffPsiWs);
        BitrevColumns();
        ColumnDit(kOffColW, kOffColWs);
        PointwiseBlocks(kOffPointW, kOffPointWs);
        RowDit(kOffRowW, kOffRowWs);
        TransposeOut(fwdGm_);

        // 逆变换从刚写出的求值再走一遍，根换成 ω^{-1}，最后乘 N^{-1}·ψ^{-j}。
        // 不覆盖 fwd，Host 可以同时对拍两端。
        CopyNaturalToWork(fwdGm_);
        BitrevColumns();
        ColumnDit(kOffInvColW, kOffInvColWs);
        PointwiseBlocks(kOffInvPointW, kOffInvPointWs);
        RowDit(kOffInvRowW, kOffInvRowWs);
        TransposeOut(scratchGm_);
        FinScale();
    }

private:
    __aicore__ inline __ubuf__ uint32_t* UbPtr(int elem)
    {
        return reinterpret_cast<__ubuf__ uint32_t*>(ub_.GetPhyAddr()) + elem;
    }

    __aicore__ inline void LoadRange(int ubElem, const GlobalTensor<uint32_t>& gm, int gmElem,
                                     int n)
    {
        AscendC::DataCopy(ub_[ubElem], gm[gmElem], n);
        BarrierMte2V();
    }

    __aicore__ inline void StoreRange(GlobalTensor<uint32_t>& gm, int gmElem, int ubElem, int n)
    {
        BarrierVMte3();
        AscendC::DataCopy(gm[gmElem], ub_[ubElem], n);
        BarrierMte3Mte2();
    }

    /** 纯搬运。中间没有向量指令，所以用 MTE2→MTE3，不经过 V。 */
    __aicore__ inline void MoveBlocks(const GlobalTensor<uint32_t>& src, GlobalTensor<uint32_t>& dst)
    {
        for (uint32_t off = 0; off < kFheN; off += 1024) {
            AscendC::DataCopy(ub_[kUbTile], src[off], 1024);
            BarrierMte2Mte3();
            AscendC::DataCopy(dst[off], ub_[kUbTile], 1024);
            BarrierMte3Mte2();
        }
    }

    __aicore__ inline void Twist(uint32_t wOff, uint32_t wsOff)
    {
        // 自然序：work[j] = in[j] · ψ^j。每步 64 lane，根表和系数同下标。
        for (uint32_t off = 0; off < kFheN; off += kFheN1) {
            AscendC::DataCopy(ub_[kUbRow], inGm_[off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx], tableGm_[wOff + off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx + kFheN1], tableGm_[wsOff + off], kFheN1);
            BarrierMte2V();
            PointwiseVF(UbPtr(kUbRow), UbPtr(kUbIdx), UbPtr(kUbIdx + kFheN1), q_);
            StoreRange(workGm_, off, kUbRow, kFheN1);
        }
    }

    __aicore__ inline void BitrevColumns()
    {
        // 10 位逆序作用在 j2 上：整段 64 lane 一起搬到 rev[j2]。
        // 先落到 scratch，再拷回 work，避免原地覆盖还没读的块。
        LoadRange(kUbRev, tableGm_, kOffColRev, kFheN2);
        BarrierMte2S();
        for (uint32_t j2 = 0; j2 < kFheN2; ++j2) {
            uint32_t dest = ub_.GetValue(kUbRev + j2);
            AscendC::DataCopy(ub_[kUbTile], workGm_[j2 * kFheN1], kFheN1);
            BarrierMte2Mte3();
            AscendC::DataCopy(scratchGm_[dest * kFheN1], ub_[kUbTile], kFheN1);
            BarrierMte3Mte2();
        }
        MoveBlocks(scratchGm_, workGm_);
    }

    __aicore__ inline void ColumnDit(uint32_t wBase, uint32_t wsBase)
    {
        // length 从 2 长到 1024。每一级 512 对，一对里 64 个 lane 共用一个根。
        // 根表的顺序就是 start、j 这层循环的顺序。
        //
        // 阶段 3 只融合 stage 0（length=2）和 stage 1（length=4）。正变换、逆变换都走这里，
        // 根从本次调用的 wBase/wsBase 读，不把整数根写死。
        // 跨轴的 ω^{k2·j1} 不在列蝶形里吸收，仍由后面的 PointwiseBlocks 显式点乘。
        // stage>=2 仍用 pair 下标，循环本身不拆。
        for (uint32_t stage = 0; stage < kFheColStages; ++stage) {
            uint32_t length = 2u << stage;
            uint32_t half = length >> 1;
            LoadRange(kUbTw, tableGm_, wBase + stage * kFheColPairs, kFheColPairs);
            LoadRange(kUbTws, tableGm_, wsBase + stage * kFheColPairs, kFheColPairs);
            BarrierMte2S();
            if (stage == 0) {
                // stage 1 表起点是 wBase + 1*kFheColPairs。0 号槽是 1，第 1 号槽是 w_next。
                // 这一级每个 j=1 槽都是同一颗根，读第 1 号即可。Shoup 在 wsBase 的同样偏移。
                // DataCopy 从对齐的表起点搬 64 个，再取下标 1。kUbTile 在列 DIT 里空着。
                uint32_t stage1 = wBase + 1u * kFheColPairs;
                uint32_t stage1s = wsBase + 1u * kFheColPairs;
                AscendC::DataCopy(ub_[kUbTile], tableGm_[stage1], kFheN1);
                AscendC::DataCopy(ub_[kUbTile + kFheN1], tableGm_[stage1s], kFheN1);
                BarrierMte2S();
                uint32_t wNext = ub_.GetValue(kUbTile + 1);
                uint32_t wsNext = ub_.GetValue(kUbTile + kFheN1 + 1);
                BroadcastTwiddleVF(UbPtr(kUbColNextW), UbPtr(kUbColNextWs), wNext, wsNext);
            }
            uint32_t pair = 0;
            for (uint32_t start = 0; start < kFheN2; start += length) {
                for (uint32_t j = 0; j < half; ++j, ++pair) {
                    uint32_t uBlock = start + j;
                    uint32_t vBlock = start + j + half;
                    // stage 1 的下一级根已经乘进 stage 0 的差支路。
                    // 所以这一级每一对都读本级表的 0 号槽（w=1 和它的 Shoup），
                    // 不能再用 pair 去取原来的 j=1 根，否则那一支差会被乘两次。
                    // stage 0 和 stage>=2 仍按 pair 取根。
                    uint32_t tw = (stage == 1) ? 0u : pair;
                    uint32_t w = ub_.GetValue(kUbTw + tw);
                    uint32_t ws = ub_.GetValue(kUbTws + tw);
                    AscendC::DataCopy(ub_[kUbU], workGm_[uBlock * kFheN1], kFheN1);
                    AscendC::DataCopy(ub_[kUbV], workGm_[vBlock * kFheN1], kFheN1);
                    BarrierMte2V();
                    ColButterflyVF(UbPtr(kUbU), UbPtr(kUbV), w, ws, q_);
                    // 只有 stage 0 且块起点 start%4==2 时，差（kUbV）再乘 w_next。
                    // 这一支是 length=4 里 j=1 的 v。和在 kUbU，不乘。
                    // ColButterflyVF 已把差折进 [0,q)。PointwiseVF 的 Shoup 只吃这个折叠结果，
                    // 不吃未折叠的 r。乘完仍在 [0,q)，然后才写 GM。
                    if (stage == 0 && (start % 4u) == 2u) {
                        PointwiseVF(UbPtr(kUbV), UbPtr(kUbColNextW), UbPtr(kUbColNextWs), q_);
                    }
                    BarrierVMte3();
                    AscendC::DataCopy(workGm_[uBlock * kFheN1], ub_[kUbU], kFheN1);
                    AscendC::DataCopy(workGm_[vBlock * kFheN1], ub_[kUbV], kFheN1);
                    BarrierMte3Mte2();
                }
            }
        }
    }

    __aicore__ inline void PointwiseBlocks(uint32_t wOff, uint32_t wsOff)
    {
        for (uint32_t off = 0; off < kFheN; off += kFheN1) {
            AscendC::DataCopy(ub_[kUbRow], workGm_[off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx], tableGm_[wOff + off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx + kFheN1], tableGm_[wsOff + off], kFheN1);
            BarrierMte2V();
            PointwiseVF(UbPtr(kUbRow), UbPtr(kUbIdx), UbPtr(kUbIdx + kFheN1), q_);
            StoreRange(workGm_, off, kUbRow, kFheN1);
        }
    }

    /**
     * 行方向一对蝶形的标量折叠。只给 RowDit 的六级用。
     * 输入 u、v、w 都在 [0,q)，ws = floor(w·2^32/q)。qMod 是 Host 传入的模数。
     * 输出 sOut、tOut 是写回 kUbRow 两个槽的值，必须在 [0,q)，下一级才能继续用这条 Shoup 证明。
     *
     * r 是 Shoup 的低 32 位差，不减 q。v,w ∈ [0,q) 且 2^27<q<2^28 时
     * r < q + q^2/2^32 < q+2^24 < 2q。
     * s = u+r < 3q，也不溢出 uint32。
     * t = u+(2q-r)。r < 2q 所以 2q-r 不借位。不走会回绕的 u-r。2*q 用 qMod 计算。
     * s 与 t 都小于 3q，写槽前各做最多两次「>= q 就减 q」。不要加第三次。
     *
     * 不用 Gather/Scatter：阶段 1 的向量行蝶形在随机向量上整行出错，行继续用标量下标读写 kUbRow。
     * 背景：与列蝶形同一套两次折叠。未采用：MulMod 那种返回前先减 q，以及把未折叠的 r 写进槽。
     */
    __aicore__ inline void RowPairFold(uint32_t u, uint32_t v, uint32_t w, uint32_t ws,
                                       uint32_t qMod, uint32_t& sOut, uint32_t& tOut) const
    {
        uint32_t quot = static_cast<uint32_t>((static_cast<uint64_t>(v) * ws) >> 32);
        uint64_t prod = static_cast<uint64_t>(v) * w;
        uint64_t sub = static_cast<uint64_t>(quot) * qMod;
        // 低 32 位差。已有证明高 32 位是 0。这里不减 q，r 停在小于 2q 的剩余。
        uint32_t r = static_cast<uint32_t>(prod - sub);
        // s=u+r。上界小于 3q，也小于 2^32。
        uint32_t s = u + r;
        // t=u+(2q-r)。先算 2q-r（不借位），再加 u。q<2^28，2*q 放得进 uint32。
        uint32_t gap = (qMod * 2u) - r;
        uint32_t t = u + gap;
        // 写槽前折叠。小于 3q，最多减两次。已经在 [0,q) 的比较为假，不会多减。
        if (s >= qMod) {
            s -= qMod;
        }
        if (s >= qMod) {
            s -= qMod;
        }
        if (t >= qMod) {
            t -= qMod;
        }
        if (t >= qMod) {
            t -= qMod;
        }
        sOut = s;
        tOut = t;
    }

    __aicore__ inline void RowDit(uint32_t wBase, uint32_t wsBase)
    {
        // 每一行 64 点。位逆序和六级蝶形在标量上做。
        // 背景：同一套 Gather/Scatter 行蝶形，单项式能过，随机向量有 158 行全错。
        // 列 DIT 的向量蝶形已经和 Host 逐点相同，所以只把行换成标量。
        // 未采用：继续在谓词被比较结果盖掉的情况下 Scatter。
        // 阶段 4：六级每一对都在写回 kUbRow 之前折进 [0,q)。根仍按本级 pair 下标取，不乘下一级行根。
        LoadRange(kUbIdx, tableGm_, kOffRowRev, kFheRowPad);
        BarrierMte2S();
        for (uint32_t k2 = 0; k2 < kFheN2; ++k2) {
            AscendC::DataCopy(ub_[kUbRow], workGm_[k2 * kFheN1], kFheN1);
            BarrierMte2S();
            // 位逆序经 kUbU 中转，避免原地覆盖还没读的 lane。
            for (uint32_t i = 0; i < kFheN1; ++i) {
                uint32_t value = ub_.GetValue(kUbRow + i);
                uint32_t dest = ub_.GetValue(kUbIdx + i);
                ub_.SetValue(kUbU + dest, value);
            }
            for (uint32_t i = 0; i < kFheN1; ++i) {
                ub_.SetValue(kUbRow + i, ub_.GetValue(kUbU + i));
            }
            for (uint32_t stage = 0; stage < kFheRowStages; ++stage) {
                AscendC::DataCopy(ub_[kUbTile], tableGm_[kOffRowU + stage * kFheRowPad], kFheRowPad);
                AscendC::DataCopy(ub_[kUbTile + kFheRowPad],
                                  tableGm_[kOffRowV + stage * kFheRowPad], kFheRowPad);
                AscendC::DataCopy(ub_[kUbTile + 2 * kFheRowPad],
                                  tableGm_[wBase + stage * kFheRowPad], kFheRowPad);
                AscendC::DataCopy(ub_[kUbTile + 3 * kFheRowPad],
                                  tableGm_[wsBase + stage * kFheRowPad], kFheRowPad);
                BarrierMte2S();
                // 32 对真实蝶形。表后面的 32 个填充不读。
                // 根的下标不变：本级表的 pair 槽。不用 Gather/Scatter。
                // SetValue 之前 s、t 已经在 [0,q)。未折叠的 r 不进 kUbRow。六级之后的 GM 写出仍是这一行。
                for (uint32_t pair = 0; pair < (kFheN1 / 2); ++pair) {
                    uint32_t iu = ub_.GetValue(kUbTile + pair);
                    uint32_t iv = ub_.GetValue(kUbTile + kFheRowPad + pair);
                    uint32_t w = ub_.GetValue(kUbTile + 2 * kFheRowPad + pair);
                    uint32_t ws = ub_.GetValue(kUbTile + 3 * kFheRowPad + pair);
                    uint32_t u = ub_.GetValue(kUbRow + iu);
                    uint32_t v = ub_.GetValue(kUbRow + iv);
                    uint32_t sum = 0;
                    uint32_t diff = 0;
                    RowPairFold(u, v, w, ws, q_, sum, diff);
                    ub_.SetValue(kUbRow + iu, sum);
                    ub_.SetValue(kUbRow + iv, diff);
                }
            }
            BarrierSMte3();
            AscendC::DataCopy(workGm_[k2 * kFheN1], ub_[kUbRow], kFheN1);
            BarrierMte3Mte2();
        }
    }

    __aicore__ inline void TransposeOut(GlobalTensor<uint32_t>& dst)
    {
        // slot[k2·64 + i1] = Y[i1·1024 + k2]。按 64 个 k2 一组转置后写出。
        for (uint32_t k2base = 0; k2base < kFheN2; k2base += kFheN1) {
            for (uint32_t local = 0; local < kFheN1; ++local) {
                AscendC::DataCopy(ub_[kUbTile + local * kFheN1],
                                  workGm_[(k2base + local) * kFheN1], kFheN1);
            }
            BarrierMte2V();
            for (uint32_t i1 = 0; i1 < kFheN1; ++i1) {
                TransposeLaneVF(UbPtr(kUbTile), UbPtr(kUbTout + i1 * kFheN1), i1);
            }
            BarrierVMte3();
            for (uint32_t i1 = 0; i1 < kFheN1; ++i1) {
                AscendC::DataCopy(dst[i1 * kFheN2 + k2base], ub_[kUbTout + i1 * kFheN1], kFheN1);
            }
            BarrierMte3Mte2();
        }
    }

    __aicore__ inline void CopyNaturalToWork(const GlobalTensor<uint32_t>& src)
    {
        MoveBlocks(src, workGm_);
    }

    __aicore__ inline void FinScale()
    {
        // scratch 上是自然序的未缩放逆循环和。乘上 N^{-1}·ψ^{-j} 后写到 inv。
        for (uint32_t off = 0; off < kFheN; off += kFheN1) {
            AscendC::DataCopy(ub_[kUbRow], scratchGm_[off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx], tableGm_[kOffFinW + off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx + kFheN1], tableGm_[kOffFinWs + off], kFheN1);
            BarrierMte2V();
            PointwiseVF(UbPtr(kUbRow), UbPtr(kUbIdx), UbPtr(kUbIdx + kFheN1), q_);
            StoreRange(invGm_, off, kUbRow, kFheN1);
        }
    }

    GlobalTensor<uint32_t> inGm_;
    GlobalTensor<uint32_t> fwdGm_;
    GlobalTensor<uint32_t> invGm_;
    GlobalTensor<uint32_t> workGm_;
    GlobalTensor<uint32_t> scratchGm_;
    GlobalTensor<uint32_t> tableGm_;
    // Host launch 传入的模数。列、行和点乘的加减都用它。
    uint32_t q_ = 0;
    TPipe pipe_;
    TBuf<TPosition::VECCALC> buf_;
    LocalTensor<uint32_t> ub_;
};

#endif

/**
 * 单 AIV 入口。blockDim 由 Host 设为 1。其它核直接返回，避免空等。
 * GM：in/fwd/inv/work/scratch 各 N 个 uint32；tables 为 kFheTableElems。
 * q 是本次模数。2^27<q<2^28，由 Host 传入，核内算术不再读 kFheQ。
 */
extern "C" __global__ __aicore__ void fhe_negacyclic_ntt(GM_ADDR inGm, GM_ADDR fwdGm,
                                                         GM_ADDR invGm, GM_ADDR workGm,
                                                         GM_ADDR scratchGm, GM_ADDR tablesGm,
                                                         uint32_t q)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (AscendC::GetBlockIdx() != 0) {
        return;
    }
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    FheNegacyclicNtt kernel;
    kernel.Init(inGm, fwdGm, invGm, workGm, scratchGm, tablesGm, q);
    kernel.Run();
#else
    (void)inGm;
    (void)fwdGm;
    (void)invGm;
    (void)workGm;
    (void)scratchGm;
    (void)tablesGm;
    (void)q;
#endif
}
