/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/kg_aiv_bodies.hpp
 * 角色：ML-KEM-1024 pke-keygen · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * KG16 · AIV 积木：Â∘ŝ̂+ê̂ → ByteEncode₁₂ → ek_pke‖ρ / dk_pke
 *
 * 数学契约对齐 FIPS 203 Alg.13 行 17–21 / RB-K03：
 *   t̂[p] = mod_q( Σ_j MultiplyNTTs(Â[p,j], ŝ̂[j]) + ê̂[p] )
 *   ek_pke = ByteEncode₁₂(t̂) ‖ ρ ； dk_pke = ByteEncode₁₂(ŝ̂)
 * Â 行主序 flat(p,j,*)=(p·k+j)·N（相对 Encrypt 的 Âᵀ 读法，此处不转置）。
 * 禁 GATE 4/8；业务写出仅 UB+DataCopy。
 */
#ifndef KG_AIV_BODIES_HPP
#define KG_AIV_BODIES_HPP

#include "kernel_operator.h"
#include "f203_mod_q/mod_q_vec.hpp"

namespace kg_aiv_bodies {

constexpr int32_t kQ = 3329;
constexpr int32_t kK = 4;
constexpr int32_t kN = 256;
constexpr uint32_t kBe12PolyBytes = 384U;
constexpr uint32_t kBe12VecBytes = 1536U;
constexpr uint32_t kRhoBytes = 32U;
constexpr uint32_t kEkBytes = 1568U;
constexpr uint32_t kDkBytes = 1536U;

__aicore__ inline int32_t ModQ64(int64_t x, int32_t q)
{
    const int64_t q64 = static_cast<int64_t>(q);
    int64_t r = x % q64;
    if (r < 0) {
        r += q64;
    }
    return static_cast<int32_t>(r);
}

/**
 * Alg.11 MultiplyNTTs：整 poly 128 对 BaseCaseMultiply。
 */
__aicore__ inline void MultiplyNttsOnUb(AscendC::LocalTensor<int32_t> &dst,
                                        AscendC::LocalTensor<int32_t> &a,
                                        AscendC::LocalTensor<int32_t> &b,
                                        AscendC::LocalTensor<int32_t> &gamma, int32_t n,
                                        int32_t q)
{
    const int32_t pairs = n / 2;
    for (int32_t i = 0; i < pairs; ++i) {
        const uint32_t i0 = static_cast<uint32_t>(2 * i);
        const uint32_t i1 = static_cast<uint32_t>(2 * i + 1);
        const int64_t a0 = static_cast<int64_t>(a.GetValue(i0));
        const int64_t a1 = static_cast<int64_t>(a.GetValue(i1));
        const int64_t b0 = static_cast<int64_t>(b.GetValue(i0));
        const int64_t b1 = static_cast<int64_t>(b.GetValue(i1));
        const int64_t g = static_cast<int64_t>(gamma.GetValue(static_cast<uint32_t>(i)));
        dst.SetValue(i0, ModQ64(a0 * b0 + a1 * b1 * g, q));
        dst.SetValue(i1, ModQ64(a0 * b1 + a1 * b0, q));
    }
}

/**
 * Alg.5 ByteEncode₁₂：2 系数 → 3 字节。
 */
__aicore__ inline void ByteEncode12Poly(AscendC::LocalTensor<uint8_t> &dst,
                                        const AscendC::LocalTensor<int32_t> &src)
{
    for (int32_t i = 0; i < kN / 2; ++i) {
        const int32_t v0 = src.GetValue(static_cast<uint32_t>(2 * i)) & 0xFFF;
        const int32_t v1 = src.GetValue(static_cast<uint32_t>(2 * i + 1)) & 0xFFF;
        dst.SetValue(static_cast<uint32_t>(3 * i + 0), static_cast<uint8_t>(v0 & 0xFF));
        dst.SetValue(static_cast<uint32_t>(3 * i + 1),
                     static_cast<uint8_t>(((v0 >> 8) & 0x0F) | ((v1 & 0x0F) << 4)));
        dst.SetValue(static_cast<uint32_t>(3 * i + 2), static_cast<uint8_t>((v1 >> 4) & 0xFF));
    }
}

/**
 * t̂ ← Â∘ŝ̂ + ê̂；ek←BE₁₂(t̂)‖ρ；dk←BE₁₂(ŝ̂)。
 * 仅 AIV0；前置：ŝ̂/ê̂ 已由 cube-ntt 写出；ρ 已由 Phase0 写出。
 */
__aicore__ inline void KgDotEncodeImpl(GM_ADDR ekOut, GM_ADDR dkOut, GM_ADDR aHat, GM_ADDR sNtt,
                                       GM_ADDR eNtt, GM_ADDR gammas, GM_ADDR rho, GM_ADDR tHatWs)
{
    const uint32_t nU = static_cast<uint32_t>(kN);
    const uint32_t pairs = nU / 2U;
    const uint32_t kn = static_cast<uint32_t>(kK) * nU;

    AscendC::GlobalTensor<int32_t> gmA;
    AscendC::GlobalTensor<int32_t> gmS;
    AscendC::GlobalTensor<int32_t> gmE;
    AscendC::GlobalTensor<int32_t> gmG;
    AscendC::GlobalTensor<int32_t> gmT;
    AscendC::GlobalTensor<uint8_t> gmRho;
    AscendC::GlobalTensor<uint8_t> gmEk;
    AscendC::GlobalTensor<uint8_t> gmDk;
    gmA.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(aHat),
                        static_cast<uint32_t>(kK) * static_cast<uint32_t>(kK) * nU);
    gmS.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(sNtt), kn);
    gmE.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(eNtt), kn);
    gmG.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(gammas), pairs);
    gmT.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(tHatWs), kn);
    gmRho.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(rho), kRhoBytes);
    gmEk.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(ekOut), kEkBytes);
    gmDk.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(dkOut), kDkBytes);

    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queIn;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queOut;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queBe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufA;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufS;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufG;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufProd;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufAcc;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufT1;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufT2;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufBe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufRho;

    pipe.InitBuffer(queIn, 1, kN * sizeof(int32_t));
    pipe.InitBuffer(queOut, 1, kN * sizeof(int32_t));
    pipe.InitBuffer(queBe, 1, kBe12PolyBytes);
    pipe.InitBuffer(bufA, kN * sizeof(int32_t));
    pipe.InitBuffer(bufS, kN * sizeof(int32_t));
    pipe.InitBuffer(bufG, static_cast<int32_t>(pairs) * static_cast<int32_t>(sizeof(int32_t)));
    pipe.InitBuffer(bufProd, kN * sizeof(int32_t));
    pipe.InitBuffer(bufAcc, kN * sizeof(int32_t));
    pipe.InitBuffer(bufT1, kN * sizeof(int32_t));
    pipe.InitBuffer(bufT2, kN * sizeof(int32_t));
    pipe.InitBuffer(bufBe, kBe12PolyBytes);
    pipe.InitBuffer(bufRho, kRhoBytes);

    AscendC::LocalTensor<int32_t> aL = bufA.Get<int32_t>();
    AscendC::LocalTensor<int32_t> sL = bufS.Get<int32_t>();
    AscendC::LocalTensor<int32_t> gL = bufG.Get<int32_t>();
    AscendC::LocalTensor<int32_t> prodL = bufProd.Get<int32_t>();
    AscendC::LocalTensor<int32_t> accL = bufAcc.Get<int32_t>();
    AscendC::LocalTensor<int32_t> t1 = bufT1.Get<int32_t>();
    AscendC::LocalTensor<int32_t> t2 = bufT2.Get<int32_t>();
    AscendC::LocalTensor<uint8_t> beL = bufBe.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> rhoL = bufRho.Get<uint8_t>();

    {
        AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
        AscendC::DataCopy(inL, gmG, pairs);
        queIn.EnQue(inL);
        inL = queIn.DeQue<int32_t>();
        AscendC::DataCopy(gL, inL, pairs);
        AscendC::PipeBarrier<PIPE_V>();
        queIn.FreeTensor(inL);
    }

    // ---------- t̂[p] = Σ_j Â[p,j]∘ŝ̂[j] + ê̂[p] ----------
    for (int32_t p = 0; p < kK; ++p) {
        AscendC::Duplicate(accL, static_cast<int32_t>(0), nU);
        AscendC::PipeBarrier<PIPE_V>();

        for (int32_t j = 0; j < kK; ++j) {
            const uint32_t aOff =
                (static_cast<uint32_t>(p) * static_cast<uint32_t>(kK) + static_cast<uint32_t>(j)) *
                nU;
            {
                AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
                AscendC::DataCopy(inL, gmA[aOff], nU);
                queIn.EnQue(inL);
                inL = queIn.DeQue<int32_t>();
                AscendC::DataCopy(aL, inL, nU);
                AscendC::PipeBarrier<PIPE_V>();
                queIn.FreeTensor(inL);
            }
            {
                AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
                AscendC::DataCopy(inL, gmS[static_cast<uint32_t>(j) * nU], nU);
                queIn.EnQue(inL);
                inL = queIn.DeQue<int32_t>();
                AscendC::DataCopy(sL, inL, nU);
                AscendC::PipeBarrier<PIPE_V>();
                queIn.FreeTensor(inL);
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            MultiplyNttsOnUb(prodL, aL, sL, gL, kN, kQ);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::Add(accL, accL, prodL, nU);
            AscendC::PipeBarrier<PIPE_V>();
        }

        // + ê̂[p]
        {
            AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
            AscendC::DataCopy(inL, gmE[static_cast<uint32_t>(p) * nU], nU);
            queIn.EnQue(inL);
            inL = queIn.DeQue<int32_t>();
            AscendC::DataCopy(sL, inL, nU); // 复用 sL 作 e 行
            AscendC::PipeBarrier<PIPE_V>();
            queIn.FreeTensor(inL);
        }
        AscendC::Add(accL, accL, sL, nU);
        AscendC::PipeBarrier<PIPE_V>();
#if defined(ASCENDC_CPU_DEBUG)
        f203_mod_q::mod_q_final_vec(accL, kQ, kN);
#else
        f203_mod_q::mod_q_final_vec(accL, kQ, t1, t2, kN);
#endif
        AscendC::PipeBarrier<PIPE_V>();

        {
            AscendC::LocalTensor<int32_t> outL = queOut.AllocTensor<int32_t>();
            AscendC::DataCopy(outL, accL, nU);
            queOut.EnQue(outL);
            outL = queOut.DeQue<int32_t>();
            AscendC::DataCopy(gmT[static_cast<uint32_t>(p) * nU], outL, nU);
            AscendC::PipeBarrier<PIPE_ALL>();
            queOut.FreeTensor(outL);
        }

        AscendC::PipeBarrier<PIPE_ALL>();
        ByteEncode12Poly(beL, accL);
        AscendC::PipeBarrier<PIPE_ALL>();
        {
            AscendC::LocalTensor<uint8_t> outB = queBe.AllocTensor<uint8_t>();
            AscendC::DataCopy(outB, beL, kBe12PolyBytes);
            queBe.EnQue(outB);
            outB = queBe.DeQue<uint8_t>();
            const uint32_t ekOff = static_cast<uint32_t>(p) * kBe12PolyBytes;
            AscendC::DataCopy(gmEk[ekOff], outB, kBe12PolyBytes);
            AscendC::PipeBarrier<PIPE_ALL>();
            queBe.FreeTensor(outB);
        }
    }

    // ρ → ek[1536:1568)
    AscendC::DataCopy(rhoL, gmRho, kRhoBytes);
    AscendC::PipeBarrier<PIPE_ALL>();
    {
        AscendC::LocalTensor<uint8_t> outB = queBe.AllocTensor<uint8_t>();
        AscendC::DataCopy(outB, rhoL, kRhoBytes);
        queBe.EnQue(outB);
        outB = queBe.DeQue<uint8_t>();
        AscendC::DataCopy(gmEk[kBe12VecBytes], outB, kRhoBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
        queBe.FreeTensor(outB);
    }

    // dk = BE₁₂(ŝ̂)
    for (int32_t j = 0; j < kK; ++j) {
        {
            AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
            AscendC::DataCopy(inL, gmS[static_cast<uint32_t>(j) * nU], nU);
            queIn.EnQue(inL);
            inL = queIn.DeQue<int32_t>();
            AscendC::DataCopy(sL, inL, nU);
            AscendC::PipeBarrier<PIPE_V>();
            queIn.FreeTensor(inL);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        ByteEncode12Poly(beL, sL);
        AscendC::PipeBarrier<PIPE_ALL>();
        {
            AscendC::LocalTensor<uint8_t> outB = queBe.AllocTensor<uint8_t>();
            AscendC::DataCopy(outB, beL, kBe12PolyBytes);
            queBe.EnQue(outB);
            outB = queBe.DeQue<uint8_t>();
            const uint32_t dkOff = static_cast<uint32_t>(j) * kBe12PolyBytes;
            AscendC::DataCopy(gmDk[dkOff], outB, kBe12PolyBytes);
            AscendC::PipeBarrier<PIPE_ALL>();
            queBe.FreeTensor(outB);
        }
    }
}

} // namespace kg_aiv_bodies

#endif
