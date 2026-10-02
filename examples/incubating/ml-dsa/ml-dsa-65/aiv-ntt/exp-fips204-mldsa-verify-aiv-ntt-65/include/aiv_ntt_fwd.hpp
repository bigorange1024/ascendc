/**
 * @file aiv_ntt_fwd.hpp
 * @brief Verify_internal 同 launch 内嵌 Gather 正向 NTT + Gather-INTT（融 f）。
 *
 * 背景：自 Sign-device Wire V2 适配；Verify V3 嵌 Gather NTT/INTT（VERIFY_NTT=aiv）；
 * V3b 主路径再嵌 InttPreReduce32CaddqUseHint（INTT 出口 UB 驻留融 Caddq+UseHint）。
 * C-DSA-AIV-INTT 已证末层融 f=41978、无独立 N-pass。单 TPipe 常驻 fwd+intt 表；
 * 热 poly 经 SetValue/GetValue（避 GM scratch）。
 * 未采用：二次 launch；双 TPipe；独立算术 RoundTrip；点积向量。
 *
 * 数学：fwd ≡ pqcrystals NTT（[0,q)）；intt ≡ invntt_tomont∘caddq（[0,q)）。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"
#include "verify_exp_config.hpp"

#include "vendor/aiv_ntt/generated/constants.hpp"
#include "vendor/aiv_ntt/include/modular.hpp"

#include <cstdint>

namespace mldsa65_verify_device {

/**
 * Verify 内嵌 aiv-ntt 引擎（单 AIV · 单 TPipe · fwd Gather + intt Gather 融 f）。
 * 前置：调用方在 kernel 入口 Init 一次；四类表已在 GM。
 */
class MlDsaAivNttFwd {
public:
    /**
     * 分配 UB 并载入 fwd roots/map + intt roots/scale/map。
     * @param rootsGm      int32[kDsaRootWords=3072]
     * @param indicesGm    uint32[kDsaMapWords=2048]
     * @param inttRootsGm  int32[3072]（末层 = f⊙zeta）
     * @param inttScaleGm  int32[384]（末层低半 f 的 3-limb）
     * @param inttMapGm    uint32[2048]
     */
    __aicore__ inline void Init(GM_ADDR rootsGm, GM_ADDR indicesGm, GM_ADDR inttRootsGm,
                                GM_ADDR inttScaleGm, GM_ADDR inttMapGm)
    {
        using namespace single_ntt;
        constexpr int rootWords = kDsaRootWords;
        constexpr int mapWords = kDsaMapWords;
        constexpr int scaleWords = 384;
        pipe.InitBuffer(dataBuf, 1024);
        pipe.InitBuffer(packBuf, 1024);
        pipe.InitBuffer(tBuf, 512);
        pipe.InitBuffer(termBuf, 512);
        pipe.InitBuffer(sBuf, 512);
        pipe.InitBuffer(diffBuf, 512);
        pipe.InitBuffer(sumBuf, 1024);
        pipe.InitBuffer(pwAlBuf, 1024);
        pipe.InitBuffer(pwAhBuf, 1024);
        pipe.InitBuffer(pwBlBuf, 1024);
        pipe.InitBuffer(pwBhBuf, 1024);
        pipe.InitBuffer(pwLlBuf, 1024);
        pipe.InitBuffer(pwCrossBuf, 1024);
        pipe.InitBuffer(pwHhBuf, 1024);
        pipe.InitBuffer(pwT0Buf, 1024);
        pipe.InitBuffer(rootBuf, rootWords * 4);
        pipe.InitBuffer(inttRootBuf, rootWords * 4);
        pipe.InitBuffer(scaleBuf, scaleWords * 4);
        pipe.InitBuffer(mapBuf, 16384);
        pipe.InitBuffer(inttMapBuf, 16384);

        auto rt = rootBuf.Get<int32_t>();
        auto irt = inttRootBuf.Get<int32_t>();
        auto sf = scaleBuf.Get<int32_t>();
        auto map = mapBuf.Get<uint32_t>();
        auto imap = inttMapBuf.Get<uint32_t>();

        AscendC::GlobalTensor<int32_t> zeta, inttZeta, scaleGm;
        AscendC::GlobalTensor<uint32_t> offsets, inttOffsets;
        zeta.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(rootsGm), rootWords);
        offsets.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(indicesGm), mapWords);
        inttZeta.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(inttRootsGm), rootWords);
        scaleGm.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(inttScaleGm), scaleWords);
        inttOffsets.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(inttMapGm), mapWords);

        AscendC::DataCopy(rt, zeta, rootWords);
        AscendC::DataCopy(map, offsets, mapWords);
        AscendC::DataCopy(irt, inttZeta, rootWords);
        AscendC::DataCopy(sf, scaleGm, scaleWords);
        AscendC::DataCopy(imap, inttOffsets, mapWords);
        AscendC::PipeBarrier<PIPE_ALL>();
        ready_ = true;
    }

    /**
     * 原地正向 NTT：栈 poly ↔ UB（SetValue/GetValue）。
     * @param a 长度 256 本地系数（与标量 NttInPlace 同契约）
     */
    __aicore__ inline void NttPoly(int32_t a[kN], __gm__ int32_t * /*scratchGm*/)
    {
        using namespace single_ntt;
        using AscendC::Gather;
        using AscendC::LocalTensor;

        LocalTensor<int32_t> data = dataBuf.Get<int32_t>();
        LocalTensor<int32_t> spare = packBuf.Get<int32_t>();
        auto rt = rootBuf.Get<int32_t>();
        auto map = mapBuf.Get<uint32_t>();

        for (int i = 0; i < kN; ++i) {
            data.SetValue(i, a[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();

        for (int stage = 0; stage < 8; ++stage) {
            if (stage == 0) {
                ButterflyFwd(data, data[128], rt, stage);
            } else {
                Gather(spare, data, map[(stage - 1) * 256], 0U, 256);
                ButterflyFwd(spare, spare[128], rt, stage);
                auto previous = data;
                data = spare;
                spare = previous;
            }
        }
        Gather(spare, data, map[7 * 256], 0U, 256);
        data = spare;
        AscendC::PipeBarrier<PIPE_ALL>();

        for (int i = 0; i < kN; ++i) {
            a[i] = data.GetValue(i);
        }
    }

    /**
     * 原地 Gather-INTT（融 f）：≡ Dilithium invntt_tomont ∘ caddq（[0,q)）。
     * 末层 ButterflyFused；核内禁止独立 N-pass mont(f*·)。
     */
    __aicore__ inline void InttPoly(int32_t a[kN], __gm__ int32_t * /*scratchGm*/)
    {
        InttPolyImpl(a, false);
    }

    /** 先向量 Reduce32（UB）再 Gather-INTT。 */
    __aicore__ inline void InttPolyPreReduce32(int32_t a[kN], __gm__ int32_t * /*scratchGm*/)
    {
        InttPolyImpl(a, true);
    }

    /**
     * Wire V2（Sign 同构）：PreReduce32 ⊕ INTT ⊕ Caddq ⊕ Decompose。
     * a1/a0 ← Decompose(Caddq(InvNTT(Reduce32(wHat))))；UB 驻留禁 RoundTrip。
     */
    __aicore__ inline void InttPreReduce32CaddqDecompose(int32_t a1[kN], int32_t a0[kN], int32_t wHat[kN])
    {
        using namespace single_ntt;
        using AscendC::LocalTensor;

        LocalTensor<int32_t> data;
        LocalTensor<int32_t> spare;
        InttRunFromStack(wHat, true, data, spare);

        auto s = sBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        auto ttmp = tBuf.Get<int32_t>();
        auto dtmp = diffBuf.Get<int32_t>();
        MlDsaCaddq(data, ttmp, dtmp, 128);
        MlDsaCaddq(data[128], ttmp, dtmp, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(spare, data, 256);
        AscendC::PipeBarrier<PIPE_ALL>();
        MlDsaDecompose(data, s, spare, ttmp, dtmp, 128);
        MlDsaDecompose(data[128], term, spare[128], ttmp, dtmp, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < 128; ++i) {
            a1[i] = data.GetValue(i);
            a0[i] = s.GetValue(i);
            a1[i + 128] = data.GetValue(i + 128);
            a0[i + 128] = term.GetValue(i);
        }
    }

    /**
     * Verify V3b：PreReduce32 ⊕ INTT ⊕ Caddq ⊕ UseHint。
     * w1 ← UseHint(Caddq(InvNTT(Reduce32(wHat))), hint)；UB 驻留至写出 w1。
     * hint[i]∈{0,1}（unpack_sig 后的 h 系数）；hint≠0 时按 a0 符号修正 a1。
     */
    __aicore__ inline void InttPreReduce32CaddqUseHint(int32_t w1[kN], int32_t wHat[kN],
                                                       const int32_t hint[kN])
    {
        using namespace single_ntt;
        using AscendC::LocalTensor;

        LocalTensor<int32_t> data;
        LocalTensor<int32_t> spare;
        InttRunFromStack(wHat, true, data, spare);

        auto s = sBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        auto ttmp = tBuf.Get<int32_t>();
        auto dtmp = diffBuf.Get<int32_t>();
        MlDsaCaddq(data, ttmp, dtmp, 128);
        MlDsaCaddq(data[128], ttmp, dtmp, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(spare, data, 256);
        AscendC::PipeBarrier<PIPE_ALL>();
        MlDsaDecompose(data, s, spare, ttmp, dtmp, 128);
        MlDsaDecompose(data[128], term, spare[128], ttmp, dtmp, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < 128; ++i) {
            int32_t a1Lo = data.GetValue(i);
            const int32_t a0Lo = s.GetValue(i);
            if (hint[i] != 0) {
                a1Lo = (a0Lo > 0) ? ((a1Lo + 1) & 15) : ((a1Lo - 1) & 15);
            }
            w1[i] = a1Lo;

            int32_t a1Hi = data.GetValue(i + 128);
            const int32_t a0Hi = term.GetValue(i);
            if (hint[i + 128] != 0) {
                a1Hi = (a0Hi > 0) ? ((a1Hi + 1) & 15) : ((a1Hi - 1) & 15);
            }
            w1[i + 128] = a1Hi;
        }
    }

    /** E6：ChkNorm 向量（Max\|a\| + lane）；返回 1=超界。 */
    __aicore__ inline int PolyChkNormVec(const int32_t a[kN], int32_t B)
    {
        auto data = dataBuf.Get<int32_t>();
        auto scratch = packBuf.Get<int32_t>();
        for (int i = 0; i < kN; ++i) {
            data.SetValue(i, a[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::Muls(scratch, data, -1, 256);
        AscendC::Max(scratch, data, scratch, 256);
        AscendC::PipeBarrier<PIPE_ALL>();
        if (B > (kQ - 1) / 8) {
            return 1;
        }
        for (int i = 0; i < kN; ++i) {
            if (scratch.GetValue(i) >= B) {
                return 1;
            }
        }
        return 0;
    }

    /** E5：PackW1 向量倾向（nibble Add；禁 Or）。 */
    __aicore__ inline void PolyW1PackVec(uint8_t *r, const int32_t a[kN])
    {
        auto data = dataBuf.Get<int32_t>();
        auto even = tBuf.Get<int32_t>();
        auto odd = termBuf.Get<int32_t>();
        for (int i = 0; i < kN; ++i) {
            data.SetValue(i, a[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < 128; ++i) {
            even.SetValue(i, data.GetValue(2 * i));
            odd.SetValue(i, data.GetValue(2 * i + 1));
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::ShiftLeft(odd, odd, 4, 128);
        AscendC::Add(even, even, odd, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < 128; ++i) {
            r[i] = static_cast<uint8_t>(even.GetValue(i) & 0xff);
        }
    }

    /** E3：V2-B = 标量 mont + 向量 Reduce32。 */
    __aicore__ inline void PointwiseMontV2B(int32_t c[kN], const int32_t a[kN], const int32_t b[kN])
    {
        using namespace single_ntt;
        auto data = dataBuf.Get<int32_t>();
        auto s = sBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        for (int i = 0; i < kN; ++i) {
            const int64_t prod = static_cast<int64_t>(a[i]) * static_cast<int64_t>(b[i]);
            int32_t t = static_cast<int32_t>(static_cast<int64_t>(static_cast<int32_t>(prod)) *
                                             static_cast<int64_t>(kQinv));
            t = static_cast<int32_t>((prod - static_cast<int64_t>(t) * kQ) >> 32);
            data.SetValue(i, t);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        MlDsaReduce32(data, s, term, 128);
        MlDsaReduce32(data[128], s, term, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < kN; ++i) {
            c[i] = data.GetValue(i);
        }
    }

    /**
     * E4：V2-A = 2-limb(11) 向量 Mul + lane int64 mont（禁截断 Mul 冒充 64 位积）。
     * 临时槽 pw* 在 Init 预分配。
     */
    __aicore__ inline void PointwiseMontV2A(int32_t c[kN], const int32_t a[kN], const int32_t b[kN])
    {
        constexpr int kLimbBits = 11;
        auto out = dataBuf.Get<int32_t>();
        auto aa = packBuf.Get<int32_t>();
        auto bb = sumBuf.Get<int32_t>();
        auto al = pwAlBuf.Get<int32_t>();
        auto ah = pwAhBuf.Get<int32_t>();
        auto bl = pwBlBuf.Get<int32_t>();
        auto bh = pwBhBuf.Get<int32_t>();
        auto ll = pwLlBuf.Get<int32_t>();
        auto cross = pwCrossBuf.Get<int32_t>();
        auto hh = pwHhBuf.Get<int32_t>();
        auto t0 = pwT0Buf.Get<int32_t>();
        for (int i = 0; i < kN; ++i) {
            aa.SetValue(i, a[i]);
            bb.SetValue(i, b[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::ShiftRight(ah, aa, kLimbBits, 256);
        AscendC::ShiftLeft(t0, ah, kLimbBits, 256);
        AscendC::Sub(al, aa, t0, 256);
        AscendC::ShiftRight(bh, bb, kLimbBits, 256);
        AscendC::ShiftLeft(t0, bh, kLimbBits, 256);
        AscendC::Sub(bl, bb, t0, 256);
        AscendC::Mul(ll, al, bl, 256);
        AscendC::Mul(t0, al, bh, 256);
        AscendC::Mul(al, ah, bl, 256);
        AscendC::Add(cross, t0, al, 256);
        AscendC::Mul(hh, ah, bh, 256);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < kN; ++i) {
            const int64_t p = static_cast<int64_t>(ll.GetValue(i)) +
                              (static_cast<int64_t>(cross.GetValue(i)) << kLimbBits) +
                              (static_cast<int64_t>(hh.GetValue(i)) << (2 * kLimbBits));
            int32_t t = static_cast<int32_t>(static_cast<int64_t>(static_cast<int32_t>(p)) *
                                             static_cast<int64_t>(kQinv));
            t = static_cast<int32_t>((p - static_cast<int64_t>(t) * kQ) >> 32);
            out.SetValue(i, t);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < kN; ++i) {
            c[i] = out.GetValue(i);
        }
    }

    /**
     * Wire V2：INTT ⊕ Add(addend) ⊕ Reduce32。
     * dst ← Reduce32(InvNTT(aHat)+addend)。
     */
    __aicore__ inline void InttAddReduce32(int32_t dst[kN], int32_t aHat[kN], const int32_t addend[kN])
    {
        using namespace single_ntt;
        using AscendC::LocalTensor;

        LocalTensor<int32_t> data;
        LocalTensor<int32_t> spare;
        InttRunFromStack(aHat, false, data, spare);

        auto s = sBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        for (int i = 0; i < kN; ++i) {
            spare.SetValue(i, addend[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::Add(data, data, spare, 256);
        AscendC::PipeBarrier<PIPE_ALL>();
        MlDsaReduce32(data, s, term, 128);
        MlDsaReduce32(data[128], s, term, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < kN; ++i) {
            dst[i] = data.GetValue(i);
        }
    }

    /**
     * Wire V2：INTT(aHat) 后 dst ← Reduce32(base − intt)。
     * 用于 w0 ← w0 − InvNTT(ĉ⊙ŝ2)。
     */
    __aicore__ inline void InttSubFromReduce32(int32_t dst[kN], const int32_t base[kN], int32_t aHat[kN])
    {
        using namespace single_ntt;
        using AscendC::LocalTensor;

        LocalTensor<int32_t> data;
        LocalTensor<int32_t> spare;
        InttRunFromStack(aHat, false, data, spare);

        auto s = sBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        for (int i = 0; i < kN; ++i) {
            spare.SetValue(i, base[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::Sub(spare, spare, data, 256);
        AscendC::PipeBarrier<PIPE_ALL>();
        MlDsaReduce32(spare, s, term, 128);
        MlDsaReduce32(spare[128], s, term, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < kN; ++i) {
            dst[i] = spare.GetValue(i);
        }
    }

    /**
     * Wire V2：INTT ⊕ 出口 Reduce32（UB 驻留）。
     * a ← Reduce32(InvNTT(a))。
     */
    __aicore__ inline void InttPostReduce32(int32_t a[kN])
    {
        using namespace single_ntt;
        using AscendC::LocalTensor;

        LocalTensor<int32_t> data;
        LocalTensor<int32_t> spare;
        InttRunFromStack(a, false, data, spare);

        auto s = sBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        MlDsaReduce32(data, s, term, 128);
        MlDsaReduce32(data[128], s, term, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < kN; ++i) {
            a[i] = data.GetValue(i);
        }
    }

    __aicore__ inline bool Ready() const { return ready_; }

private:
    __aicore__ inline void InttRunFromStack(int32_t a[kN], bool preReduce32,
                                           AscendC::LocalTensor<int32_t> &dataOut,
                                           AscendC::LocalTensor<int32_t> &spareOut)
    {
        using namespace single_ntt;
        using AscendC::Gather;
        using AscendC::LocalTensor;

        LocalTensor<int32_t> data = dataBuf.Get<int32_t>();
        LocalTensor<int32_t> spare = packBuf.Get<int32_t>();
        auto rt = inttRootBuf.Get<int32_t>();
        auto sf = scaleBuf.Get<int32_t>();
        auto map = inttMapBuf.Get<uint32_t>();
        auto s = sBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();

        for (int i = 0; i < kN; ++i) {
            data.SetValue(i, a[i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        if (preReduce32) {
            MlDsaReduce32(data, s, term, 128);
            MlDsaReduce32(data[128], s, term, 128);
            AscendC::PipeBarrier<PIPE_ALL>();
        }

        for (int stage = 0; stage < 8; ++stage) {
            Gather(spare, data, map[stage * 256], 0U, 256);
            auto previous = data;
            data = spare;
            spare = previous;
            if (stage == 7) {
                ButterflyFused(data, data[128], rt, sf, stage);
            } else {
                ButterflyGs(data, data[128], rt, stage);
            }
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        dataOut = data;
        spareOut = spare;
    }

    __aicore__ inline void InttPolyImpl(int32_t a[kN], bool preReduce32)
    {
        AscendC::LocalTensor<int32_t> data;
        AscendC::LocalTensor<int32_t> spare;
        InttRunFromStack(a, preReduce32, data, spare);
        for (int i = 0; i < kN; ++i) {
            a[i] = data.GetValue(i);
        }
    }

    __aicore__ inline void ButterflyFwd(AscendC::LocalTensor<int32_t> a, AscendC::LocalTensor<int32_t> b,
                                        AscendC::LocalTensor<int32_t> rt, int stage)
    {
        using namespace single_ntt;
        auto t = tBuf.Get<int32_t>();
        auto term = termBuf.Get<int32_t>();
        auto s = sBuf.Get<int32_t>();
        AscendC::Mul(t, b, rt[stage * 128], 128);
        MlDsaFold23(t, s, term, 128);
        for (int digit = 1; digit < 3; ++digit) {
            AscendC::Muls(t, t, 128, 128);
            AscendC::Mul(term, b, rt[digit * kDsaPlaneWords + stage * 128], 128);
            AscendC::Add(t, t, term, 128);
            MlDsaFold23(t, s, term, 128);
        }
        CanonicalizeSigned(t, s, term, 8380417, 128);
        AscendC::Sub(b, a, t, 128);
        AddModulusIfNegative(b, s, term, 8380417, 128);
        AscendC::Add(a, a, t, 128);
        SubtractModulusIfNeeded(a, s, 8380417, term, 128);
    }

    /** Gentleman–Sande：a ← canon(a+b)，b ← mul_fold3(a-b, zeta)。 */
    __aicore__ inline void ButterflyGs(AscendC::LocalTensor<int32_t> a, AscendC::LocalTensor<int32_t> b,
                                       AscendC::LocalTensor<int32_t> rt, int stage)
    {
        using namespace single_ntt;
        auto tt = tBuf.Get<int32_t>();
        auto tr = termBuf.Get<int32_t>();
        auto ss = sBuf.Get<int32_t>();
        auto diff = diffBuf.Get<int32_t>();
        AscendC::Sub(diff, a, b, 128);
        AscendC::Add(a, a, b, 128);
        AddModulusIfNegative(a, ss, tt, 8380417, 128);
        SubtractModulusIfNeeded(a, ss, 8380417, tt, 128);
        AscendC::Mul(tt, diff, rt[stage * 128], 128);
        MlDsaFold23(tt, ss, tr, 128);
        for (int digit = 1; digit < 3; ++digit) {
            AscendC::Muls(tt, tt, 128, 128);
            AscendC::Mul(tr, diff, rt[digit * kDsaPlaneWords + stage * 128], 128);
            AscendC::Add(tt, tt, tr, 128);
            MlDsaFold23(tt, ss, tr, 128);
        }
        CanonicalizeSigned(tt, ss, tr, 8380417, 128);
        AscendC::DataCopy(b, tt, 128);
    }

    /** 末层融 f：a ← mul(f,a+b)，b ← mul(f⊙zeta,a-b)。 */
    __aicore__ inline void ButterflyFused(AscendC::LocalTensor<int32_t> a, AscendC::LocalTensor<int32_t> b,
                                          AscendC::LocalTensor<int32_t> rt, AscendC::LocalTensor<int32_t> sf,
                                          int stage)
    {
        using namespace single_ntt;
        auto tt = tBuf.Get<int32_t>();
        auto tr = termBuf.Get<int32_t>();
        auto ss = sBuf.Get<int32_t>();
        auto diff = diffBuf.Get<int32_t>();
        auto sum = sumBuf.Get<int32_t>();
        AscendC::Add(sum, a, b, 128);
        AscendC::Sub(diff, a, b, 128);
        AscendC::Mul(tt, sum, sf[0], 128);
        MlDsaFold23(tt, ss, tr, 128);
        for (int digit = 1; digit < 3; ++digit) {
            AscendC::Muls(tt, tt, 128, 128);
            AscendC::Mul(tr, sum, sf[digit * 128], 128);
            AscendC::Add(tt, tt, tr, 128);
            MlDsaFold23(tt, ss, tr, 128);
        }
        CanonicalizeSigned(tt, ss, tr, 8380417, 128);
        AscendC::DataCopy(a, tt, 128);
        AscendC::Mul(tt, diff, rt[stage * 128], 128);
        MlDsaFold23(tt, ss, tr, 128);
        for (int digit = 1; digit < 3; ++digit) {
            AscendC::Muls(tt, tt, 128, 128);
            AscendC::Mul(tr, diff, rt[digit * kDsaPlaneWords + stage * 128], 128);
            AscendC::Add(tt, tt, tr, 128);
            MlDsaFold23(tt, ss, tr, 128);
        }
        CanonicalizeSigned(tt, ss, tr, 8380417, 128);
        AscendC::DataCopy(b, tt, 128);
    }

public:
    /**
     * 本地 int32 字块 → GM（UB DataCopy；长度须 32B 对齐）。
     * 用于 MULTI_INST 下可靠写 ok（4B 状态扩成 32B 槽）。
     */
    __aicore__ inline void CopyWordsToGm(GM_ADDR dstGm, const int32_t *src, int nWords)
    {
        AscendC::GlobalTensor<int32_t> gt;
        AscendC::LocalTensor<int32_t> ub = dataBuf.Get<int32_t>();
        constexpr int kCap = 256;
        int off = 0;
        while (off < nWords) {
            int n = nWords - off;
            if (n > kCap) {
                n = kCap;
            }
            for (int i = 0; i < n; ++i) {
                ub.SetValue(i, src[off + i]);
            }
            gt.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(dstGm) + off, n);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(gt, ub, n);
            AscendC::PipeBarrier<PIPE_ALL>();
            off += n;
        }
    }

private:
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> dataBuf, packBuf, tBuf, termBuf, sBuf, diffBuf, sumBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> pwAlBuf, pwAhBuf, pwBlBuf, pwBhBuf, pwLlBuf, pwCrossBuf, pwHhBuf,
        pwT0Buf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> rootBuf, inttRootBuf, scaleBuf, mapBuf, inttMapBuf;
    bool ready_ = false;
};

/** 可选引擎句柄：scalar 后端为空操作。 */
struct VerifyNttOps {
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    MlDsaAivNttFwd *fwd = nullptr;
    __gm__ int32_t *scratch = nullptr;
#endif
};

} // namespace mldsa65_verify_device
