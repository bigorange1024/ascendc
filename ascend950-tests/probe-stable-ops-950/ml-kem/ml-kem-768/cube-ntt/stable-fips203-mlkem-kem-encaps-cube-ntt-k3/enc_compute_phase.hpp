/**
 * EP07 · Phase1+ compute 体（NTT/Matvec/Dot/INTT/Pack）
 *
 * 设备内串级（禁 GATE 4/8；阶段间 SyncAll 在 Wait 环外）：
 *   NTT(y) → Matvec(读A[j,p]≡Âᵀ∘ŷ) → Dot → INTT(û) → INTT(v̂ pad) → +e1/e2 + μ←m → Pack→c
 * CrossCore 仅 cube-ntt 阶段复用 flag 1/2/3。
 * 调用约定：须已由 Phase0+SyncAll 写好 a_hat/y/e1/e2；本函数内 AIC/双 AIV 均进入。
 */
#ifndef ENC_COMPUTE_PHASE_HPP
#define ENC_COMPUTE_PHASE_HPP

#ifndef C_E768_PROBE_CUT
#define C_E768_PROBE_CUT 0
#endif

/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3/enc_compute_phase.hpp
 * 角色：ML-KEM-768 KEM Encaps（FIPS 203 Alg.17） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "enc_mmad_phase.hpp"
#include "enc_aiv_bodies.hpp"

namespace enc_compute_phase {

constexpr int32_t kQ = 3329;
constexpr int32_t kK = 3;
constexpr int32_t kN = 256;

/**
 * 经 UB 做逐系数 (x+y) mod q，写回 dst（可与 x 同缓冲）。
 * @param elems 系数个数（u: K·N；v: N）
 */
__aicore__ inline void EncAddModQGm(GM_ADDR dst, GM_ADDR x, GM_ADDR y, int32_t elems, int32_t q)
{
    const uint32_t nU = static_cast<uint32_t>(elems);
    AscendC::GlobalTensor<int32_t> gmD;
    AscendC::GlobalTensor<int32_t> gmX;
    AscendC::GlobalTensor<int32_t> gmY;
    gmD.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(dst), nU);
    gmX.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(x), nU);
    gmY.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(y), nU);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufX;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufY;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queIn;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queOut;
    pipe.InitBuffer(queIn, 1, nU * sizeof(int32_t));
    pipe.InitBuffer(queOut, 1, nU * sizeof(int32_t));
    pipe.InitBuffer(bufX, nU * sizeof(int32_t));
    pipe.InitBuffer(bufY, nU * sizeof(int32_t));

    AscendC::LocalTensor<int32_t> xL = bufX.Get<int32_t>();
    AscendC::LocalTensor<int32_t> yL = bufY.Get<int32_t>();
    {
        AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
        AscendC::// —— DataCopy：GM↔UB；随后须 Que/PipeBarrier，禁 MTE2 后立刻 Scalar GetValue ——
    DataCopy(inL, gmX, nU);
        queIn.EnQue(inL);
        inL = queIn.DeQue<int32_t>();
        AscendC::DataCopy(xL, inL, nU);
        queIn.FreeTensor(inL);
    }
    {
        AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
        AscendC::DataCopy(inL, gmY, nU);
        queIn.EnQue(inL);
        inL = queIn.DeQue<int32_t>();
        AscendC::DataCopy(yL, inL, nU);
        queIn.FreeTensor(inL);
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < nU; ++i) {
        int64_t s = static_cast<int64_t>(xL.GetValue(i)) + static_cast<int64_t>(yL.GetValue(i));
        s %= q;
        if (s < 0) {
            s += q;
        }
        xL.SetValue(i, static_cast<int32_t>(s));
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::LocalTensor<int32_t> outL = queOut.AllocTensor<int32_t>();
    AscendC::DataCopy(outL, xL, nU);
    queOut.EnQue(outL);
    outL = queOut.DeQue<int32_t>();
    AscendC::DataCopy(gmD, outL, nU);
    queOut.FreeTensor(outL);
}

/**
 * 将 src[n] 拷到 dst 首 poly，其余 (k-1)·n 清零（INTT(v̂) 垫成 bench=k）。
 */
__aicore__ inline void EncPadVHatGm(GM_ADDR dstPad, GM_ADDR vHat, int32_t k, int32_t n)
{
    const uint32_t nU = static_cast<uint32_t>(n);
    const uint32_t kn = static_cast<uint32_t>(k) * nU;
    AscendC::GlobalTensor<int32_t> gmD;
    AscendC::GlobalTensor<int32_t> gmV;
    gmD.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(dstPad), kn);
    gmV.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(vHat), nU);

    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queIn;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queOut;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(queIn, 1, nU * sizeof(int32_t));
    pipe.InitBuffer(queOut, 1, kn * sizeof(int32_t));
    pipe.InitBuffer(buf, kn * sizeof(int32_t));

    AscendC::LocalTensor<int32_t> pad = buf.Get<int32_t>();
    AscendC::Duplicate(pad, static_cast<int32_t>(0), kn);
    AscendC::PipeBarrier<PIPE_V>();
    {
        AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
        AscendC::DataCopy(inL, gmV, nU);
        queIn.EnQue(inL);
        inL = queIn.DeQue<int32_t>();
        AscendC::DataCopy(pad, inL, nU);
        queIn.FreeTensor(inL);
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::LocalTensor<int32_t> outL = queOut.AllocTensor<int32_t>();
    AscendC::DataCopy(outL, pad, kn);
    queOut.EnQue(outL);
    outL = queOut.DeQue<int32_t>();
    AscendC::DataCopy(gmD, outL, kn);
    queOut.FreeTensor(outL);
}

/**
 * Alg.14：m[32] → Decompress₁ → 就地加到 v[n]（half_q=(q+1)/2）。
 * 禁止 Host 预解压 μ 文件作为输入。
 */
__aicore__ inline void EncMuEmbedAddGm(GM_ADDR v, GM_ADDR m, int32_t n, int32_t q)
{
    const uint32_t nU = static_cast<uint32_t>(n);
    const int32_t halfQ = (q + 1) / 2;
    AscendC::GlobalTensor<int32_t> gmV;
    AscendC::GlobalTensor<uint8_t> gmM;
    gmV.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(v), nU);
    gmM.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(m), 32U);

    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queIn;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queOut;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufV;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufM;
    pipe.InitBuffer(queIn, 1, nU * sizeof(int32_t));
    pipe.InitBuffer(queOut, 1, nU * sizeof(int32_t));
    pipe.InitBuffer(bufV, nU * sizeof(int32_t));
    pipe.InitBuffer(bufM, 32);

    AscendC::LocalTensor<int32_t> vL = bufV.Get<int32_t>();
    AscendC::LocalTensor<uint8_t> mL = bufM.Get<uint8_t>();
    {
        AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
        AscendC::DataCopy(inL, gmV, nU);
        queIn.EnQue(inL);
        inL = queIn.DeQue<int32_t>();
        AscendC::DataCopy(vL, inL, nU);
        queIn.FreeTensor(inL);
    }
    AscendC::DataCopy(mL, gmM, 32);
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < nU; ++i) {
        const uint32_t byte = static_cast<uint32_t>(mL.GetValue(i / 8U));
        const int32_t bit = static_cast<int32_t>((byte >> (i % 8U)) & 1U);
        int64_t s = static_cast<int64_t>(vL.GetValue(i)) + static_cast<int64_t>(bit * halfQ);
        s %= q;
        if (s < 0) {
            s += q;
        }
        vL.SetValue(i, static_cast<int32_t>(s));
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::LocalTensor<int32_t> outL = queOut.AllocTensor<int32_t>();
    AscendC::DataCopy(outL, vL, nU);
    queOut.EnQue(outL);
    outL = queOut.DeQue<int32_t>();
    AscendC::DataCopy(gmV, outL, nU);
    queOut.FreeTensor(outL);
}

/** 拷贝 GM 首 poly：src[0:n) → dst[0:n)。 */
__aicore__ inline void EncCopyPoly0Gm(GM_ADDR dst, GM_ADDR src, int32_t n)
{
    const uint32_t nU = static_cast<uint32_t>(n);
    AscendC::GlobalTensor<int32_t> gmD;
    AscendC::GlobalTensor<int32_t> gmS;
    gmD.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(dst), nU);
    gmS.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(src), nU);
    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queIn;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queOut;
    pipe.InitBuffer(queIn, 1, nU * sizeof(int32_t));
    pipe.InitBuffer(queOut, 1, nU * sizeof(int32_t));
    AscendC::LocalTensor<int32_t> inL = queIn.AllocTensor<int32_t>();
    AscendC::DataCopy(inL, gmS, nU);
    queIn.EnQue(inL);
    inL = queIn.DeQue<int32_t>();
    AscendC::LocalTensor<int32_t> outL = queOut.AllocTensor<int32_t>();
    AscendC::DataCopy(outL, inL, nU);
    queIn.FreeTensor(inL);
    queOut.EnQue(outL);
    outL = queOut.DeQue<int32_t>();
    AscendC::DataCopy(gmD, outL, nU);
    queOut.FreeTensor(outL);
}

/**
 * L2 体：NTT→matvec→dot→INTT×2→加噪→pack。
 * AIC 与双 AIV 必须同时进入；阶段间 SyncAll 已在 Wait 环外。
 *
 * scratch 布局（字节，与 main 一致）：
 *   [0, vec)           sHat / ŷ
 *   [vec, 2vec)        uHat（INTT_u 后可复用为 vInttDst）
 *   [2vec, 2vec+poly)  vHat
 *   [2vec+poly, 3vec+poly) vPad（INTT_v src）
 *   [3vec+poly, 4vec+poly) uOut
 *   [4vec+poly, 4vec+2poly) vOut
 */
__aicore__ inline void EncComputePhaseBody(GM_ADDR c_out, GM_ADDR y_in, GM_ADDR a_hat, GM_ADDR t_pub,
                                        GM_ADDR gammas, GM_ADDR e1, GM_ADDR e2, GM_ADDR m,
                                        GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch,
                                        TilingData tiling)
{
    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t subBlockID = (int32_t)AscendC::GetSubBlockIdx();

    const int32_t k = kK;
    const int32_t n = kN;
    const int32_t q = kQ;
    const size_t polyBytes = static_cast<size_t>(n) * sizeof(int32_t);
    const size_t vecBytes = static_cast<size_t>(k) * polyBytes;

    GM_ADDR sHat = scratch;
    GM_ADDR uHat = scratch + vecBytes;
    GM_ADDR vHat = scratch + 2 * vecBytes;
    GM_ADDR vPad = scratch + 2 * vecBytes + polyBytes;
    GM_ADDR uOut = scratch + 2 * vecBytes + polyBytes + vecBytes;
    GM_ADDR vOut = scratch + 2 * vecBytes + polyBytes + vecBytes + vecBytes;
    // INTT(v) 的 dst：复用 uHat（此时 û 已写入 uOut）
    GM_ADDR vInttDst = uHat;

    // -------- Phase NTT(y)→ŷ --------
    enc_mmad_phase::RunCannNttPhase(sHat, y_in, ws_ntt, tiling);
    AscendC::SyncAll();
#if C_E768_PROBE_CUT == 2
    return;
#endif

    // -------- Phase Matvec + Dot（仅 AIV0）--------
    if (!AIC && subBlockID == 0) {
        EncMatvecRealImpl(uHat, a_hat, sHat, gammas, k, n, q);
        EncDotRealImpl(vHat, t_pub, sHat, gammas, k, n, q);
    }
    AscendC::SyncAll();
#if C_E768_PROBE_CUT == 3
    return;
#endif

    // -------- Phase INTT(û)→u --------
    enc_mmad_phase::RunCannNttPhase(uOut, uHat, ws_intt, tiling);
    AscendC::SyncAll();
#if C_E768_PROBE_CUT == 4
    return;
#endif

    // -------- Phase pad v̂ --------
    if (!AIC && subBlockID == 0) {
        EncPadVHatGm(vPad, vHat, k, n);
    }
    AscendC::SyncAll();

    // -------- Phase INTT(v̂ pad)→vInttDst（src/dst 分离）--------
    enc_mmad_phase::RunCannNttPhase(vInttDst, vPad, ws_intt, tiling);
    AscendC::SyncAll();

    // -------- Phase 取 poly0 + 加噪 + Pack --------
    if (!AIC && subBlockID == 0) {
        EncCopyPoly0Gm(vOut, vInttDst, n);
        EncAddModQGm(uOut, uOut, e1, k * n, q);
        EncAddModQGm(vOut, vOut, e2, n, q);
        EncMuEmbedAddGm(vOut, m, n, q);
        EncPackCompressRealImpl(c_out, uOut, vOut, k, n, q);
    }
}

} // namespace enc_compute_phase

#endif // ENC_COMPUTE_PHASE_HPP
