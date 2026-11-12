/**
 * @file aiv_ntt_fwd.hpp
 * @brief Sign_internal 同 launch 内嵌 Gather 正向 NTT + Gather-INTT（融 f）。
 *
 * 背景：S4 仅嵌 C-DSA-AIV-NTT 正向；INTT 仍标量。C-DSA-AIV-INTT 探针已证明
 * 末层融 f=41978、无独立 N-pass，且 SIM tick ≈4.61× 优于标量。
 * 结论：单 TPipe 常驻 fwd+intt 表；热 poly 经 SetValue/GetValue（避 GM scratch）。
 * Wire V1：INTT 入口 Reduce32；Wire V2：INTT 出口 UB 驻留融 Add/Sub/Reduce32/Decompose。
 * 未采用：二次 launch；双 TPipe；独立算术 RoundTrip（微探针 ADOPT≠e2e）。
 *
 * 数学：fwd ≡ pqcrystals NTT（[0,q)）；intt ≡ invntt_tomont∘caddq（[0,q)）。
 */
#pragma once

#include "kernel_operator.h"
#include "params.hpp"

#include "vendor/aiv_ntt/generated/constants.hpp"
#include "vendor/aiv_ntt/include/modular.hpp"

#ifndef S65_R_U_POINTWISE_VF
#define S65_R_U_POINTWISE_VF 0
#endif
#ifndef S65_R_UB_EXPAND_VF
#define S65_R_UB_EXPAND_VF 0
#endif
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_U_POINTWISE_VF == 1)
#include "vf/pointwise_mont_muladd_vf.hpp"
#endif
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_UB_EXPAND_VF == 1)
#include "vf/expand_shake128_vf.hpp"
#endif

#include <cstdint>

namespace mldsa65_sign_device {

/**
 * Sign 内嵌 aiv-ntt 引擎（单 AIV · 单 TPipe · fwd Gather + intt Gather 融 f）。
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
        pipe.InitBuffer(sumBuf, 512);
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_U_POINTWISE_VF == 1)
        pipe.InitBuffer(pwABuf, 1024);
        pipe.InitBuffer(pwBBuf, 1024);
        pipe.InitBuffer(pwAccBuf, 1024);
#endif
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_UB_EXPAND_VF == 1)
        pipe.InitBuffer(keccakStateBuf, 256); // 64×u32
        pipe.InitBuffer(keccakTableBuf, ascend_pqc::kKeccakSingleTableWords * 4);
#endif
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
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_UB_EXPAND_VF == 1)
        {
            auto ktab = keccakTableBuf.Get<uint32_t>();
            ascend_pqc::s65_r_ub_expand::InitTables(ktab);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
#endif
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
     * Wire V2：PreReduce32 ⊕ INTT ⊕ Caddq ⊕ Decompose。
     * a1/a0 ← Decompose(Caddq(InvNTT(Reduce32(wHat))))。 950PR：向量 MlDsaDecompose 禁（系统性错）；本函数改为 INTT+Caddq 后标量 Decompose。
     */
    __aicore__ inline void InttPreReduce32CaddqDecompose(int32_t a1[kN], int32_t a0[kN], int32_t wHat[kN])
    {
        using namespace single_ntt;
        using AscendC::LocalTensor;
        // 950PR：向量 MlDsaDecompose 系统性错（非 Fix-D1；warm-up 无效）。保留 Gather-INTT+Caddq，Decompose 标量（γ₂=/32）。
        LocalTensor<int32_t> data;
        LocalTensor<int32_t> spare;
        InttRunFromStack(wHat, true, data, spare);
        auto ttmp = tBuf.Get<int32_t>();
        auto dtmp = diffBuf.Get<int32_t>();
        MlDsaCaddq(data, ttmp, dtmp, 128);
        MlDsaCaddq(data[128], ttmp, dtmp, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        constexpr int32_t kQ = 8380417;
        constexpr int32_t kAlpha = 2 * ((kQ - 1) / 32);
        for (int i = 0; i < kN; ++i) {
            int32_t a = data.GetValue(i);
            int32_t a1v = (a + 127) >> 7;
            a1v = (a1v * 1025 + (1 << 21)) >> 22;
            a1v &= 15;
            int32_t a0v = a - a1v * kAlpha;
            a0v -= (((kQ - 1) / 2 - a0v) >> 31) & kQ;
            a1[i] = a1v;
            a0[i] = a0v;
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

    /**
     * 本地 int32 字块经 UB→GM DataCopy 刷出（长度须 32B 对齐）。
     * 背景：多 AIV 下标量 `__gm__ uint8` 写 σ 会丢 32B 颗粒（MULTI_INST≥4）；
     * 与 KeyGen pk/sk 同修：业务输出改 MTE3 DataCopy。
     */
    __aicore__ inline void CopyWordsToGm(GM_ADDR dstGm, const int32_t *src, int nWords)
    {
        AscendC::GlobalTensor<int32_t> gt;
        AscendC::LocalTensor<int32_t> ub = dataBuf.Get<int32_t>();
        constexpr int kCap = 256; // dataBuf=1024B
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

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_U_POINTWISE_VF == 1)
    /**
     * S65-R-u：UB 累加器 += mont(a⊙b)。firstCol 时清零；flush 时写回栈 acc。
     * 跨列累加器驻留 UB，避免每列 GetValue（对齐 KEM R-u 驻留教训 / 拒 V2 RoundTrip）。
     */
    __aicore__ inline void PointwiseMontMulAdd(int32_t acc[kN], const int32_t a[kN],
                                               const int32_t b[kN], bool firstCol, bool flush)
    {
        auto ubA = pwABuf.Get<int32_t>();
        auto ubB = pwBBuf.Get<int32_t>();
        auto ubAcc = pwAccBuf.Get<int32_t>();
        for (int i = 0; i < kN; ++i) {
            ubA.SetValue(i, a[i]);
            ubB.SetValue(i, b[i]);
        }
        if (firstCol) {
            AscendC::Duplicate(ubAcc, 0, kN);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        ascend_pqc::s65_r_u_pointwise::PointwiseMontMulAdd(
            reinterpret_cast<__ubuf__ int32_t *>(ubA.GetPhyAddr()),
            reinterpret_cast<__ubuf__ int32_t *>(ubB.GetPhyAddr()),
            reinterpret_cast<__ubuf__ int32_t *>(ubAcc.GetPhyAddr()));
        AscendC::PipeBarrier<PIPE_ALL>();
        if (flush) {
            for (int i = 0; i < kN; ++i) {
                acc[i] = ubAcc.GetValue(i);
            }
        }
    }
#endif

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_UB_EXPAND_VF == 1)
    /**
     * S65-R-ub：SHAKE128(ρ‖nonce) → rej uniform，对齐标量 PolyUniform。
     * RejUniform 仍标量；置换 VF + 状态 UB 驻留。
     */
    __aicore__ inline void PolyUniformVf(int32_t a[kN], const uint8_t rho[32], uint16_t nonce)
    {
        uint8_t ext[34];
        for (int i = 0; i < 32; ++i) {
            ext[i] = rho[i];
        }
        ext[32] = static_cast<uint8_t>(nonce & 0xffU);
        ext[33] = static_cast<uint8_t>(nonce >> 8);

        auto st = keccakStateBuf.Get<uint32_t>();
        auto tab = keccakTableBuf.Get<uint32_t>();
        ascend_pqc::s65_r_ub_expand::Shake128AbsorbFinalize(st, tab, ext, 34);

        uint8_t buf[ascend_pqc::s65_r_ub_expand::kShake128Rate];
        unsigned ctr = 0;
        bool first = true;
        while (ctr < static_cast<unsigned>(kN)) {
            ascend_pqc::s65_r_ub_expand::Shake128SqueezeRate(buf, st, tab, first);
            first = false;
            // RejUniform 在 dsa_gm_sign.hpp；此处内联同构逻辑避免循环依赖。
            unsigned off = 0;
            while (off + 3U <= ascend_pqc::s65_r_ub_expand::kShake128Rate &&
                   ctr < static_cast<unsigned>(kN)) {
                uint32_t t = static_cast<uint32_t>(buf[off]) |
                             (static_cast<uint32_t>(buf[off + 1U]) << 8) |
                             (static_cast<uint32_t>(buf[off + 2U]) << 16);
                off += 3U;
                t &= 0x7FFFFFu;
                if (t < static_cast<uint32_t>(kQ)) {
                    a[ctr++] = static_cast<int32_t>(t);
                }
            }
        }
    }
#endif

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

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> dataBuf, packBuf, tBuf, termBuf, sBuf, diffBuf, sumBuf;
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_U_POINTWISE_VF == 1)
    AscendC::TBuf<AscendC::TPosition::VECCALC> pwABuf, pwBBuf, pwAccBuf;
#endif
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510) && (S65_R_UB_EXPAND_VF == 1)
    AscendC::TBuf<AscendC::TPosition::VECCALC> keccakStateBuf, keccakTableBuf;
#endif
    AscendC::TBuf<AscendC::TPosition::VECCALC> rootBuf, inttRootBuf, scaleBuf, mapBuf, inttMapBuf;
    bool ready_ = false;
};

/** 可选引擎句柄：scalar 后端为空操作。 */
struct SignNttOps {
#if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
    MlDsaAivNttFwd *fwd = nullptr;
    __gm__ int32_t *scratch = nullptr;
#endif
};

} // namespace mldsa65_sign_device
