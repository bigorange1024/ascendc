/**
 * N=65536 的 RegTensor 负循环 NTT / INTT。28 个 AIV，阶段之间 SyncAll。
 *
 * 在流水线中的位置：阶段 5。蝶形配对、列融合和行的六级折叠次数都与阶段 4 相同。
 * 模数 q 由 Host launch 传入。加减、比较和 2*q 都用这个 q，不读 kFheQ。
 * 列蝶形 VF 内 Shoup 差 r 与写出前的和、差可以不在 [0,q)，StoreAlign 前折回。
 * stage 0 里 start%4==2 的差在写 GM 前再乘 stage 1 表第 1 号根；stage 1 蝶形改读 0 号槽。
 * 64 点行的六级在 StoreAlign 写回这一行之前仍最多折叠两次，GM 上仍是 [0,q)。
 * 行用整掩码 Gather 按表取对，比较掩码只交给 Select，不用 Scatter。
 * 端点对照 scripts/host_math_ntt_intt.py。正变换必须落在本次 q 的 [0,q)。
 * 表布局偏移见 include/fhe_ntt_tables.hpp，不随 q 改变。NiFHE 与 cann/crypto 不参与这条通过线。
 *
 * 背景：循环 NTT 拆成沿 j2 的 1024 点（整寄存器广播根）和沿 j1 的 64 点
 * （寄存器内 Gather/Scatter）。未采用：把 N^{-1} 折进蝶形，或改小 N。
 *
 * 同步：每个向量对在 MTE2、V、MTE3 之间用事件对隔开，不用 PIPE_ALL。
 * 上一次向量写进 UB 之后，下一次 Gather 前用 LocalMemBar<VEC_STORE, VEC_LOAD>。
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
// 列方向一次放进 UB 的最大组：length=512 时是 512*64 个 uint32，从 kUbTile 起。
// 2560+32768=35328 个 uint32，约 138 KiB。950PR 单 AIV 的 UB 约 248 KiB，留出余量用 192 KiB。
// length=1024 的整列是 256 KiB，放不进这块缓冲，那一级仍按对搬。
constexpr int kUbColTile = kUbTile;
constexpr int kUbColGroupMax = 512 * 64;
// 行的六级下标和根对每一行都相同。6 级 * 4 张表 * 64，预先放在列组缓冲上。
// 行 DIT 与列 DIT 不同时占用 kUbColTile。表从 2560 起，1536 个元素，到 4096 结束。
constexpr int kUbRowTabs = kUbColTile;
// 每级 64 个逆下标：位置 p 上的新值在 s[inv[p]] 或 t[inv[p]]。紧跟六级 isV，1 表示取 t。
constexpr int kUbRowInv = 4096;
constexpr int kUbRowIsV = 4096 + 6 * 64;
// 一行里 Gather 出来的 u、v，以及蝶形写出的 s、t。列的下一根缓冲和行不同时使用。
constexpr int kUbGatherU = kUbRow;
constexpr int kUbGatherV = kUbRow + 64;
constexpr int kUbPairS = kUbRev;
constexpr int kUbPairT = kUbRev + 64;
constexpr int kUbBytes = 192 * 1024;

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
// 标量 SetValue 写完逆下标之后，向量 LoadAlign / Gather 才能读。
// 来源：dav_3510 kernel_operator_vec_binary_scalar_impl.h 的 HardEvent::S_V。
__aicore__ inline void BarrierSV() { Barrier<HardEvent::S_V>(); }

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
 * 按元素下标从 src 收集 64 个数，整写到 dst。
 * 下标是元素序号，不是字节。掩码在本函数里新建，不用比较结果。
 * 上一次 StoreAlign 和这一次 Gather 之间用 VEC_STORE → VEC_LOAD 的 LocalMemBar。
 * 来源：dav_3510 头文件里的 Reg::LocalMemBar<VEC_STORE, VEC_LOAD> 与 UB Gather。
 */
__simd_vf__ inline void GatherStoreVF(__ubuf__ uint32_t* src, __ubuf__ uint32_t* idx,
                                      __ubuf__ uint32_t* dst)
{
    using namespace AscendC::Reg;
    LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
    MaskReg m = CreateMask<uint32_t>();
    RegTensor<uint32_t> ix, v;
    LoadAlign(ix, idx);
    Gather(v, src, ix, m);
    StoreAlign(dst, v, m);
}

/**
 * 一行 32 对蝶形，根按 lane 取，不广播。
 * u、v、w、ws 都是连续 64 个 uint32。只有前 32 个 lane 会按逆下标写回。
 * 折叠次数与列蝶形相同：r 不减 q，s 和 t 各最多减两次，写出在 [0,q)。
 * qMod 是 Host 传入的模数。未采用：Scatter，以及拿比较掩码去 StoreAlign。
 */
__simd_vf__ inline void RowButterflyVF(__ubuf__ uint32_t* u, __ubuf__ uint32_t* v,
                                       __ubuf__ uint32_t* w, __ubuf__ uint32_t* ws,
                                       __ubuf__ uint32_t* sDst, __ubuf__ uint32_t* tDst,
                                       uint32_t qMod)
{
    using namespace AscendC::Reg;
    LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
    MaskReg m = CreateMask<uint32_t>();
    MaskReg ge;
    RegTensor<uint32_t> u0, v0, wreg, wsreg, q, qm1;
    RegTensor<uint32_t> plo, phi, qlo, quot, qhi, r, twoq, gap;
    RegTensor<uint32_t> sRaw, sOnce, sOut, tRaw, tOnce, tOut, folded;
    LoadAlign(u0, u);
    LoadAlign(v0, v);
    LoadAlign(wreg, w);
    LoadAlign(wsreg, ws);
    Duplicate(q, qMod);
    Duplicate(qm1, qMod - 1u);
    Duplicate(twoq, qMod * 2u);
    Mull(plo, phi, v0, wreg, m);
    Mull(qlo, quot, v0, wsreg, m);
    Mull(qlo, qhi, quot, q, m);
    Sub(r, plo, qlo, m);
    Add(sRaw, u0, r, m);
    Sub(gap, twoq, r, m);
    Add(tRaw, u0, gap, m);
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, sRaw, qm1, m);
    Sub(folded, sRaw, q, m);
    Select(sOnce, folded, sRaw, ge);
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, sOnce, qm1, m);
    Sub(folded, sOnce, q, m);
    Select(sOut, folded, sOnce, ge);
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, tRaw, qm1, m);
    Sub(folded, tRaw, q, m);
    Select(tOnce, folded, tRaw, ge);
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, tOnce, qm1, m);
    Sub(folded, tOnce, q, m);
    Select(tOut, folded, tOnce, ge);
    // 比较掩码 ge 到这里为止。写出用新建的整掩码，64 个 lane 都写。
    MaskReg mStore = CreateMask<uint32_t>();
    StoreAlign(sDst, sOut, mStore);
    StoreAlign(tDst, tOut, mStore);
}

/**
 * 把 s[pair]、t[pair] 按逆下标放回 64 个位置。
 * isV 为 1 的位置取 t，为 0 的位置取 s。比较只产生 Select 的掩码。
 * 写回用另一条新建的整掩码。不调用 Scatter。
 */
__simd_vf__ inline void MergePairsVF(__ubuf__ uint32_t* sSrc, __ubuf__ uint32_t* tSrc,
                                     __ubuf__ uint32_t* inv, __ubuf__ uint32_t* isV,
                                     __ubuf__ uint32_t* dst)
{
    using namespace AscendC::Reg;
    LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
    MaskReg m = CreateMask<uint32_t>();
    MaskReg ge;
    RegTensor<uint32_t> ix, sv, tv, flag, zero, out;
    LoadAlign(ix, inv);
    Gather(sv, sSrc, ix, m);
    Gather(tv, tSrc, ix, m);
    LoadAlign(flag, isV);
    Duplicate(zero, 0u);
    Compare<uint32_t, AscendC::CMPMODE::GT>(ge, flag, zero, m);
    Select(out, tv, sv, ge);
    MaskReg mStore = CreateMask<uint32_t>();
    StoreAlign(dst, out, mStore);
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

    __aicore__ inline uint32_t CoreId() const
    {
        return static_cast<uint32_t>(AscendC::GetBlockIdx());
    }

    __aicore__ inline uint32_t CoreCount() const
    {
        return static_cast<uint32_t>(AscendC::GetBlockNum());
    }

    // 下标按核号取模。核数来自本次 launch，不写死在循环里。
    __aicore__ inline bool Mine(uint32_t index) const
    {
        return (index % CoreCount()) == CoreId();
    }

    // dav_3510 的 AIV-only SyncAll：硬件 cross-core，不读系统 workspace。
    // 每个阶段写出 GM 之后，所有核都要到达这里，下一段才能读。
    // 背景：列的下一级要读上一级写出的块，行要读点乘结果。未采用：某一核没活就 return。
    __aicore__ inline void CoreFence() const
    {
        AscendC::SyncAll();
    }

    __aicore__ inline void Run()
    {
        // 正变换：ψ 扭转 + ω 的二维 DIT，写出自然序求值。
        // 每个会写 GM 的阶段后面都有 CoreFence。28 个核的调用次数必须相同。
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

    // 按 1024 个 uint32 一段搬。1024 是 MoveBlocks 已经用过的长度。短段必须是 64 的倍数。
    __aicore__ inline void CopyGmToUb(int ubElem, const GlobalTensor<uint32_t>& gm, uint32_t gmElem,
                                      uint32_t n)
    {
        uint32_t done = 0;
        while (done < n) {
            uint32_t chunk = n - done;
            if (chunk > 1024u) {
                chunk = 1024u;
            }
            AscendC::DataCopy(ub_[ubElem + done], gm[gmElem + done], chunk);
            done += chunk;
        }
    }

    __aicore__ inline void CopyUbToGm(GlobalTensor<uint32_t>& gm, uint32_t gmElem, int ubElem,
                                      uint32_t n)
    {
        uint32_t done = 0;
        while (done < n) {
            uint32_t chunk = n - done;
            if (chunk > 1024u) {
                chunk = 1024u;
            }
            AscendC::DataCopy(gm[gmElem + done], ub_[ubElem + done], chunk);
            done += chunk;
        }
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
        // 64 段、每段 1024。各核按段号取模，写的区间不重叠。搬完再 SyncAll，读者才看得到。
        for (uint32_t block = CoreId(); block < (kFheN / 1024u); block += CoreCount()) {
            uint32_t off = block * 1024u;
            AscendC::DataCopy(ub_[kUbTile], src[off], 1024);
            BarrierMte2Mte3();
            AscendC::DataCopy(dst[off], ub_[kUbTile], 1024);
            BarrierMte3Mte2();
        }
        CoreFence();
    }

    __aicore__ inline void Twist(uint32_t wOff, uint32_t wsOff)
    {
        // 自然序：work[j] = in[j] · ψ^j。每步 64 lane，根表和系数同下标。
        // 1024 个 64 点块。块之间没有数据依赖，按块号分核。
        for (uint32_t block = CoreId(); block < (kFheN / kFheN1); block += CoreCount()) {
            uint32_t off = block * kFheN1;
            AscendC::DataCopy(ub_[kUbRow], inGm_[off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx], tableGm_[wOff + off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx + kFheN1], tableGm_[wsOff + off], kFheN1);
            BarrierMte2V();
            PointwiseVF(UbPtr(kUbRow), UbPtr(kUbIdx), UbPtr(kUbIdx + kFheN1), q_);
            StoreRange(workGm_, off, kUbRow, kFheN1);
        }
        CoreFence();
    }

    __aicore__ inline void BitrevColumns()
    {
        // 10 位逆序作用在 j2 上：整段 64 lane 一起搬到 rev[j2]。
        // 先落到 scratch，再拷回 work，避免原地覆盖还没读的块。
        LoadRange(kUbRev, tableGm_, kOffColRev, kFheN2);
        BarrierMte2S();
        for (uint32_t j2 = CoreId(); j2 < kFheN2; j2 += CoreCount()) {
            uint32_t dest = ub_.GetValue(kUbRev + j2);
            AscendC::DataCopy(ub_[kUbTile], workGm_[j2 * kFheN1], kFheN1);
            BarrierMte2Mte3();
            AscendC::DataCopy(scratchGm_[dest * kFheN1], ub_[kUbTile], kFheN1);
            BarrierMte3Mte2();
        }
        // 逆序写进 scratch 的位置互不相同。等全体写完，再搬回 work。
        CoreFence();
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
            // length<=512 的组整段留在 UB。一对蝶形不再单独进出 GM。
            // 根的全局 pair 序号不变：stage 1 仍读 0 号槽，stage 0 的 start%4==2 仍乘 w_next。
            // length=1024 放不进 192 KiB，维持按对搬运。
            if (length <= 512u) {
                uint32_t groups = kFheN2 / length;
                uint32_t nElem = length * kFheN1;
                for (uint32_t g = CoreId(); g < groups; g += CoreCount()) {
                    uint32_t start = g * length;
                    CopyGmToUb(kUbColTile, workGm_, start * kFheN1, nElem);
                    BarrierMte2V();
                    for (uint32_t j = 0; j < half; ++j) {
                        uint32_t pair = g * half + j;
                        uint32_t tw = (stage == 1) ? 0u : pair;
                        uint32_t w = ub_.GetValue(kUbTw + tw);
                        uint32_t ws = ub_.GetValue(kUbTws + tw);
                        uint32_t uLocal = j * kFheN1;
                        uint32_t vLocal = (j + half) * kFheN1;
                        ColButterflyVF(UbPtr(kUbColTile + uLocal), UbPtr(kUbColTile + vLocal),
                                       w, ws, q_);
                        if (stage == 0 && (start % 4u) == 2u) {
                            PointwiseVF(UbPtr(kUbColTile + vLocal), UbPtr(kUbColNextW),
                                        UbPtr(kUbColNextWs), q_);
                        }
                    }
                    BarrierVMte3();
                    CopyUbToGm(workGm_, start * kFheN1, kUbColTile, nElem);
                    BarrierMte3Mte2();
                }
            } else {
                uint32_t pair = 0;
                for (uint32_t start = 0; start < kFheN2; start += length) {
                    for (uint32_t j = 0; j < half; ++j, ++pair) {
                        uint32_t uBlock = start + j;
                        uint32_t vBlock = start + j + half;
                        uint32_t tw = (stage == 1) ? 0u : pair;
                        if (Mine(pair)) {
                            uint32_t w = ub_.GetValue(kUbTw + tw);
                            uint32_t ws = ub_.GetValue(kUbTws + tw);
                            AscendC::DataCopy(ub_[kUbU], workGm_[uBlock * kFheN1], kFheN1);
                            AscendC::DataCopy(ub_[kUbV], workGm_[vBlock * kFheN1], kFheN1);
                            BarrierMte2V();
                            ColButterflyVF(UbPtr(kUbU), UbPtr(kUbV), w, ws, q_);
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
            // 下一级要读本级写出的块。没分到对的核也要到达这里。
            CoreFence();
        }
    }

    __aicore__ inline void PointwiseBlocks(uint32_t wOff, uint32_t wsOff)
    {
        for (uint32_t block = CoreId(); block < (kFheN / kFheN1); block += CoreCount()) {
            uint32_t off = block * kFheN1;
            AscendC::DataCopy(ub_[kUbRow], workGm_[off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx], tableGm_[wOff + off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx + kFheN1], tableGm_[wsOff + off], kFheN1);
            BarrierMte2V();
            PointwiseVF(UbPtr(kUbRow), UbPtr(kUbIdx), UbPtr(kUbIdx + kFheN1), q_);
            StoreRange(workGm_, off, kUbRow, kFheN1);
        }
        CoreFence();
    }

    __aicore__ inline void RowDit(uint32_t wBase, uint32_t wsBase)
    {
        // 每一行 64 点。位逆序是对合，Gather 的下标就是 rev[j]，结果落在 lane j。
        // 背景：阶段 1 的 Scatter 用了被 Compare 盖掉的谓词，随机向量整行出错。
        // 这一级改成整掩码 Gather。比较掩码只进 Select。不调用 Scatter。
        // 未采用：再走标量 GetValue，以及把未折叠的 r 写回这一行。
        // 六级的根仍是本级 pair 槽。s、t 在写回前已经在 [0,q)。
        LoadRange(kUbIdx, tableGm_, kOffRowRev, kFheRowPad);
        for (uint32_t stage = 0; stage < kFheRowStages; ++stage) {
            int base = kUbRowTabs + static_cast<int>(stage) * static_cast<int>(kFheRowPad);
            AscendC::DataCopy(ub_[base], tableGm_[kOffRowU + stage * kFheRowPad], kFheRowPad);
            AscendC::DataCopy(ub_[base + 6 * static_cast<int>(kFheRowPad)],
                              tableGm_[kOffRowV + stage * kFheRowPad], kFheRowPad);
            AscendC::DataCopy(ub_[base + 12 * static_cast<int>(kFheRowPad)],
                              tableGm_[wBase + stage * kFheRowPad], kFheRowPad);
            AscendC::DataCopy(ub_[base + 18 * static_cast<int>(kFheRowPad)],
                              tableGm_[wsBase + stage * kFheRowPad], kFheRowPad);
        }
        BarrierMte2S();
        // 32 对盖住 0..63 每个位置一次。逆下标与行号无关，六级只建一次。
        for (uint32_t stage = 0; stage < kFheRowStages; ++stage) {
            int base = kUbRowTabs + static_cast<int>(stage) * static_cast<int>(kFheRowPad);
            int inv = kUbRowInv + static_cast<int>(stage) * static_cast<int>(kFheRowPad);
            int isv = kUbRowIsV + static_cast<int>(stage) * static_cast<int>(kFheRowPad);
            for (uint32_t pair = 0; pair < (kFheN1 / 2); ++pair) {
                uint32_t iu = ub_.GetValue(base + pair);
                uint32_t iv = ub_.GetValue(base + 6 * static_cast<int>(kFheRowPad) + pair);
                ub_.SetValue(inv + iu, pair);
                ub_.SetValue(inv + iv, pair);
                ub_.SetValue(isv + iu, 0u);
                ub_.SetValue(isv + iv, 1u);
            }
        }
        BarrierSV();
        // 1024 行彼此独立。六级在这一行的两块缓冲之间来回写，不经 GM。
        for (uint32_t k2 = CoreId(); k2 < kFheN2; k2 += CoreCount()) {
            AscendC::DataCopy(ub_[kUbRow], workGm_[k2 * kFheN1], kFheN1);
            BarrierMte2V();
            GatherStoreVF(UbPtr(kUbRow), UbPtr(kUbIdx), UbPtr(kUbU));
            int cur = kUbU;
            for (uint32_t stage = 0; stage < kFheRowStages; ++stage) {
                int base = kUbRowTabs + static_cast<int>(stage) * static_cast<int>(kFheRowPad);
                int nxt = (cur == kUbU) ? kUbV : kUbU;
                GatherStoreVF(UbPtr(cur), UbPtr(base), UbPtr(kUbGatherU));
                GatherStoreVF(UbPtr(cur), UbPtr(base + 6 * static_cast<int>(kFheRowPad)),
                              UbPtr(kUbGatherV));
                RowButterflyVF(UbPtr(kUbGatherU), UbPtr(kUbGatherV),
                               UbPtr(base + 12 * static_cast<int>(kFheRowPad)),
                               UbPtr(base + 18 * static_cast<int>(kFheRowPad)),
                               UbPtr(kUbPairS), UbPtr(kUbPairT), q_);
                MergePairsVF(UbPtr(kUbPairS), UbPtr(kUbPairT),
                             UbPtr(kUbRowInv + static_cast<int>(stage) * static_cast<int>(kFheRowPad)),
                             UbPtr(kUbRowIsV + static_cast<int>(stage) * static_cast<int>(kFheRowPad)),
                             UbPtr(nxt));
                cur = nxt;
            }
            BarrierVMte3();
            AscendC::DataCopy(workGm_[k2 * kFheN1], ub_[cur], kFheN1);
            BarrierMte3Mte2();
        }
        CoreFence();
    }

    __aicore__ inline void TransposeOut(GlobalTensor<uint32_t>& dst)
    {
        // slot[k2·64 + i1] = Y[i1·1024 + k2]。按 64 个 k2 一组转置后写出。
        // 16 组，每组 64 行。写出的自然序区间不重叠。
        uint32_t group = 0;
        for (uint32_t k2base = 0; k2base < kFheN2; k2base += kFheN1, ++group) {
            if (!Mine(group)) {
                continue;
            }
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
        CoreFence();
    }

    __aicore__ inline void CopyNaturalToWork(const GlobalTensor<uint32_t>& src)
    {
        MoveBlocks(src, workGm_);
    }

    __aicore__ inline void FinScale()
    {
        // scratch 上是自然序的未缩放逆循环和。乘上 N^{-1}·ψ^{-j} 后写到 inv。
        for (uint32_t block = CoreId(); block < (kFheN / kFheN1); block += CoreCount()) {
            uint32_t off = block * kFheN1;
            AscendC::DataCopy(ub_[kUbRow], scratchGm_[off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx], tableGm_[kOffFinW + off], kFheN1);
            AscendC::DataCopy(ub_[kUbIdx + kFheN1], tableGm_[kOffFinWs + off], kFheN1);
            BarrierMte2V();
            PointwiseVF(UbPtr(kUbRow), UbPtr(kUbIdx), UbPtr(kUbIdx + kFheN1), q_);
            StoreRange(invGm_, off, kUbRow, kFheN1);
        }
        CoreFence();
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
 * 28 AIV 入口。blockDim 由 Host 设为 kFheAivCount。每个核都进入 Run，不能提前 return。
 * GM：in/fwd/inv/work/scratch 各 N 个 uint32；tables 为 kFheTableElems。
 * q 是本次模数。2^27<q<2^28，由 Host 传入，核内算术不再读 kFheQ。
 */
extern "C" __global__ __aicore__ void fhe_negacyclic_ntt(GM_ADDR inGm, GM_ADDR fwdGm,
                                                         GM_ADDR invGm, GM_ADDR workGm,
                                                         GM_ADDR scratchGm, GM_ADDR tablesGm,
                                                         uint32_t q)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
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
