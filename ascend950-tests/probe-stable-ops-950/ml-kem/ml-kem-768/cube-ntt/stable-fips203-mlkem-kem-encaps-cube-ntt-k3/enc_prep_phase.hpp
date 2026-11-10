/**
 * EP07 · Phase0 prep 体（SampleNTT+CBD；r 由 FO 前缀写入）
 *
 * 供 enc_fused_1 MIX 前缀调用：仅 AIV0 执行；AIC/AIV1 空转；外层 SyncAll。
 * 禁 GATE 4/8；中间态仅写设备 GM。
 * 单 TPipe + 以 TBuf 为主，避免 CPU 孪生连续 TPipe 析构残留 event。
 */
#ifndef ENC_PREP_PHASE_HPP
#define ENC_PREP_PHASE_HPP

#ifndef C_E768_PROBE_CUT
#define C_E768_PROBE_CUT 0
#endif
// C-E768-H01：SampleNTT 按行 batch=k（对齐 CBD）；0=串行单 poly（基线）
#ifndef C_E768_H_SAMPLE_NTT_BATCH
#define C_E768_H_SAMPLE_NTT_BATCH 0
#endif

/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3/enc_prep_phase.hpp
 * 角色：ML-KEM-768 KEM Encaps（FIPS 203 Alg.17） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "shake_ub_helpers.hpp"
#include "shake_general_tiling_data.h"

namespace enc_sample_ns {

constexpr int32_t kQ = 3329;
constexpr uint32_t kRhoBytes = 32U;
/** ρ‖j‖i = 34B；Alg.7 absorb 消息。 */
constexpr uint32_t kMsgLen = 34U;
constexpr uint32_t kMsgRowBytes = ShakeXofUb::CeilAlign32(kMsgLen);
constexpr uint32_t kShake128Rate = 168U;
/** 固定 4×rate = 672B（504+168；不做 lazy tail while）。 */
constexpr uint32_t kXofBytes = 672U;
constexpr uint32_t kCandPairs = kXofBytes / 3U; // 224
constexpr uint32_t kN = 256U;

/**
 * Alg.7 line 6–7 + line 8–15（标量）：672B XOF → â[256]。
 */
__aicore__ inline void SampleNttOnePolyFromXof(AscendC::LocalTensor<int32_t> &aHat,
                                               uint32_t aBase,
                                               AscendC::LocalTensor<uint8_t> &xof,
                                               uint32_t xofBase, int32_t q)
{
    uint32_t filled = 0U;
    for (uint32_t t = 0; t < kCandPairs && filled < kN; ++t) {
        const uint32_t pos = xofBase + 3U * t;
        const uint32_t c0 = static_cast<uint32_t>(xof.GetValue(pos + 0U));
        const uint32_t c1 = static_cast<uint32_t>(xof.GetValue(pos + 1U));
        const uint32_t c2 = static_cast<uint32_t>(xof.GetValue(pos + 2U));
        const int32_t d1 = static_cast<int32_t>(c0 + 256U * (c1 & 0x0FU));
        const int32_t d2 = static_cast<int32_t>((c1 >> 4) + 16U * c2);
        if (d1 < q && filled < kN) {
            aHat.SetValue(aBase + filled, d1);
            ++filled;
        }
        if (d2 < q && filled < kN) {
            aHat.SetValue(aBase + filled, d2);
            ++filled;
        }
    }
    while (filled < kN) {
        aHat.SetValue(aBase + filled, 0);
        ++filled;
    }
}

}  // namespace

namespace enc_cbd_ns {

constexpr int32_t kQ = 3329;
constexpr uint32_t kRBytes = 32U;
constexpr uint32_t kEta = 2U;
constexpr uint32_t kPrfBytes = (kEta * 256U) / 4U;
constexpr uint32_t kShake256Rate = 136U;
constexpr uint32_t kMsgLen = 33U;
constexpr uint32_t kMsgRowBytes = ShakeXofUb::CeilAlign32(kMsgLen);

/**
 * Alg.8 SamplePolyCBD_η=2：PRF 行 → 256 个系数（负差 +q，∈[0,q)）。
 */
__aicore__ inline void SamplePolyCbdEta2Row(AscendC::LocalTensor<int32_t> &dst, uint32_t dstBase,
                                            AscendC::LocalTensor<uint8_t> &prf, uint32_t prfBase,
                                            int32_t q)
{
    for (uint32_t i = 0; i < 32U; ++i) {
        const uint32_t b0 = static_cast<uint32_t>(prf.GetValue(prfBase + 4U * i + 0U));
        const uint32_t b1 = static_cast<uint32_t>(prf.GetValue(prfBase + 4U * i + 1U));
        const uint32_t b2 = static_cast<uint32_t>(prf.GetValue(prfBase + 4U * i + 2U));
        const uint32_t b3 = static_cast<uint32_t>(prf.GetValue(prfBase + 4U * i + 3U));
        const uint32_t t = b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);
        const uint32_t d = (t & 0x55555555U) + ((t >> 1) & 0x55555555U);
        for (uint32_t j = 0; j < 8U; ++j) {
            const int32_t a = static_cast<int32_t>((d >> (4U * j + 0U)) & 0x3U);
            const int32_t b = static_cast<int32_t>((d >> (4U * j + 2U)) & 0x3U);
            int32_t c = a - b;
            while (c < 0) {
                c += q;
            }
            c %= q;
            dst.SetValue(dstBase + 8U * i + j, c);
        }
    }
}

}  // namespace

/**
 * CBD 一段：复用 Phase0 已 Init 的 UB 缓冲（禁止在此再构造 TPipe）。
 * @param dst GM 输出；nPolys∈[1,4]；nonceBase 起连续 nonce
 */
__aicore__ inline void EncPrepCbdPolysOnBuf(
    GM_ADDR dst, uint32_t nPolys, int32_t nonceBase, int32_t q, uint32_t nn,
    const uint8_t *rStack, AscendC::LocalTensor<uint8_t> &xUb,
    AscendC::LocalTensor<uint32_t> &lenUb, AscendC::LocalTensor<uint8_t> &yUb,
    AscendC::LocalTensor<uint8_t> &staging, AscendC::LocalTensor<int32_t> &polyOrOut)
{
    if (nPolys == 0U || nPolys > 4U) {
        return;
    }
    AscendC::GlobalTensor<int32_t> gmOut;
    gmOut.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(dst), nPolys * nn);

    const uint32_t xBytes = nPolys * enc_cbd_ns::kMsgRowBytes;
    for (uint32_t i = 0; i < xBytes; ++i) {
        xUb.SetValue(i, static_cast<uint8_t>(0));
    }
    AscendC::PipeBarrier<PIPE_ALL>();

    for (uint32_t row = 0; row < nPolys; ++row) {
        const uint8_t nonce = static_cast<uint8_t>(static_cast<uint32_t>(nonceBase) + row);
        ShakeXofUb::FillShakeRowUb(rStack, enc_cbd_ns::kRBytes, nonce, xUb,
                                   row * enc_cbd_ns::kMsgRowBytes);
        lenUb.SetValue(row, enc_cbd_ns::kMsgLen);
    }
    AscendC::PipeBarrier<PIPE_ALL>();

    ShakeGeneralTilingData shakeTiling;
    ShakeXofUb::FillShakeTilingUb(shakeTiling, nPolys, enc_cbd_ns::kMsgRowBytes,
                                 enc_cbd_ns::kPrfBytes, enc_cbd_ns::kShake256Rate);
    ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, staging, &shakeTiling);
    AscendC::PipeBarrier<PIPE_ALL>();

    for (uint32_t row = 0; row < nPolys; ++row) {
        enc_cbd_ns::SamplePolyCbdEta2Row(polyOrOut, row * nn, yUb, row * enc_cbd_ns::kPrfBytes, q);
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    // DataCopy：GM↔UB；随后须 Que/PipeBarrier，禁 MTE2 后立刻 Scalar GetValue
    AscendC::DataCopy(gmOut, polyOrOut, nPolys * nn);
    AscendC::PipeBarrier<PIPE_ALL>();
}

/**
 * C-E768-H02：仅 SampleNTT 行区间 [rowLo, rowHi) → Â（各 AIV 独占 TPipe/UB；GM 行不交叠）。
 * 调用前须 FO 已写 ρ 且跨核可见（FO 后 SyncAll）。
 */
__aicore__ inline void EncPrepSampleNttRows(GM_ADDR a_hat, GM_ADDR rho, int32_t k, int32_t n,
                                            int32_t q, uint32_t rowLo, uint32_t rowHi)
{
    if (k != 3 || n != 256 || q != enc_sample_ns::kQ) {
        return;
    }
    const uint32_t kk = static_cast<uint32_t>(k);
    const uint32_t nn = static_cast<uint32_t>(n);
    if (rowLo >= rowHi || rowHi > kk) {
        return;
    }
    const uint32_t aHatElems = kk * kk * nn;

    AscendC::GlobalTensor<int32_t> gmAHat;
    AscendC::GlobalTensor<uint8_t> gmRho;
    gmAHat.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(a_hat), aHatElems);
    gmRho.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(rho), enc_sample_ns::kRhoBytes);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufRho;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufShake;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufLen;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufXof;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufStaging;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufPoly;

    const uint32_t rhoUb = ShakeXofUb::CeilAlign32(enc_sample_ns::kRhoBytes);
    const uint32_t shakeBytes = enc_sample_ns::kMsgRowBytes;
    const uint32_t lenBytes = ShakeXofUb::CeilAlign32(static_cast<uint32_t>(sizeof(uint32_t)));
    pipe.InitBuffer(bufRho, rhoUb);
    pipe.InitBuffer(bufShake, shakeBytes);
    pipe.InitBuffer(bufLen, lenBytes);
    pipe.InitBuffer(bufXof, enc_sample_ns::kXofBytes);
    pipe.InitBuffer(bufStaging, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(bufPoly, nn * static_cast<uint32_t>(sizeof(int32_t)));

    AscendC::LocalTensor<uint8_t> rhoLocal = bufRho.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> xUb = bufShake.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = bufLen.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> yUb = bufXof.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> staging = bufStaging.Get<uint8_t>();
    AscendC::LocalTensor<int32_t> polyOrOut = bufPoly.Get<int32_t>();

    AscendC::DataCopy(rhoLocal, gmRho, rhoUb);
    AscendC::PipeBarrier<PIPE_ALL>();
    uint8_t rhoStack[enc_sample_ns::kRhoBytes];
    for (uint32_t i = 0; i < enc_sample_ns::kRhoBytes; ++i) {
        rhoStack[i] = rhoLocal.GetValue(i);
    }

    ShakeGeneralTilingData shakeTiling;
    ShakeXofUb::FillShakeTilingUb(shakeTiling, /*batch=*/1U, enc_sample_ns::kMsgRowBytes,
                                 enc_sample_ns::kXofBytes, enc_sample_ns::kShake128Rate);
    const uint32_t xBytesOne = enc_sample_ns::kMsgRowBytes;
    for (uint32_t rowI = rowLo; rowI < rowHi; ++rowI) {
        for (uint32_t colJ = 0; colJ < kk; ++colJ) {
            for (uint32_t z = 0; z < xBytesOne; ++z) {
                xUb.SetValue(z, static_cast<uint8_t>(0));
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            uint8_t prefix33[33];
            for (uint32_t b = 0; b < enc_sample_ns::kRhoBytes; ++b) {
                prefix33[b] = rhoStack[b];
            }
            prefix33[32] = static_cast<uint8_t>(colJ);
            ShakeXofUb::FillShakeRowUb(prefix33, 33U, static_cast<uint8_t>(rowI), xUb, 0U);
            lenUb.SetValue(0, enc_sample_ns::kMsgLen);
            AscendC::PipeBarrier<PIPE_ALL>();
            ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, staging, &shakeTiling);
            AscendC::PipeBarrier<PIPE_ALL>();
            enc_sample_ns::SampleNttOnePolyFromXof(polyOrOut, 0U, yUb, 0U, q);
            AscendC::PipeBarrier<PIPE_ALL>();
            const uint32_t gmOff = (rowI * kk + colJ) * nn;
            AscendC::DataCopy(gmAHat[gmOff], polyOrOut, nn);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }
}

/**
 * C-E768-H02：仅 CBD(y/e1/e2)。仅 AIV0；须 FO 已写 r。
 */
__aicore__ inline void EncPrepCbdOnly(GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR r,
                                      int32_t k, int32_t n, int32_t q, int32_t nonce0)
{
    if (k != 3 || n != 256 || q != enc_sample_ns::kQ) {
        return;
    }
    const uint32_t kk = static_cast<uint32_t>(k);
    const uint32_t nn = static_cast<uint32_t>(n);
    const uint32_t maxCbdPolys = kk;
    const uint32_t maxCbdElems = maxCbdPolys * nn;

    AscendC::GlobalTensor<uint8_t> gmR;
    gmR.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(r), enc_cbd_ns::kRBytes);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufR;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufShake;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufLen;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufPrf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufStaging;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufPolyOrOut;

    const uint32_t rUb = ShakeXofUb::CeilAlign32(enc_cbd_ns::kRBytes);
    const uint32_t shakeBytes = maxCbdPolys * enc_cbd_ns::kMsgRowBytes;
    const uint32_t lenBytes =
        ShakeXofUb::CeilAlign32(maxCbdPolys * static_cast<uint32_t>(sizeof(uint32_t)));
    const uint32_t prfBytes = maxCbdPolys * enc_cbd_ns::kPrfBytes;
    pipe.InitBuffer(bufR, rUb);
    pipe.InitBuffer(bufShake, shakeBytes);
    pipe.InitBuffer(bufLen, lenBytes);
    pipe.InitBuffer(bufPrf, prfBytes);
    pipe.InitBuffer(bufStaging, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(bufPolyOrOut, maxCbdElems * static_cast<uint32_t>(sizeof(int32_t)));

    AscendC::LocalTensor<uint8_t> rLocal = bufR.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> xUb = bufShake.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = bufLen.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> yUb = bufPrf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> staging = bufStaging.Get<uint8_t>();
    AscendC::LocalTensor<int32_t> polyOrOut = bufPolyOrOut.Get<int32_t>();

    AscendC::DataCopy(rLocal, gmR, rUb);
    AscendC::PipeBarrier<PIPE_ALL>();
    uint8_t rStack[enc_cbd_ns::kRBytes];
    for (uint32_t i = 0; i < enc_cbd_ns::kRBytes; ++i) {
        rStack[i] = rLocal.GetValue(i);
    }

    EncPrepCbdPolysOnBuf(y_out, kk, nonce0, q, nn, rStack, xUb, lenUb, yUb, staging, polyOrOut);
    EncPrepCbdPolysOnBuf(e1_out, kk, nonce0 + k, q, nn, rStack, xUb, lenUb, yUb, staging,
                         polyOrOut);
    EncPrepCbdPolysOnBuf(e2_out, 1U, nonce0 + 2 * k, q, nn, rStack, xUb, lenUb, yUb, staging,
                         polyOrOut);
}

/**
 * Phase0 体：采样 Â + CBD(y/e1/e2)。仅应由 AIV0 调用。
 * 单 TPipe 覆盖 SampleNTT + 三段 CBD，避免 MIX CPU 多 TPipe event 残留。
 */
__aicore__ inline void EncPrepPhaseBody(GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out,
                                        GM_ADDR e2_out, GM_ADDR rho, GM_ADDR r, int32_t k,
                                        int32_t n, int32_t q, int32_t nonce0)
{
    // 已锁：ML-KEM-768 K=3（勿保留 1024 的 k!=4 门禁，否则 SampleNTT/CBD 整段空返回 → c1 全零、c2=μ-only）
    if (k != 3 || n != 256 || q != enc_sample_ns::kQ) {
        return;
    }
    const uint32_t kk = static_cast<uint32_t>(k);
    const uint32_t nn = static_cast<uint32_t>(n);
    const uint32_t aHatElems = kk * kk * nn;
    // CBD 最大一批 = k polys（y/e1）；e2 仅 1 poly，复用同一 out 缓冲
    const uint32_t maxCbdPolys = kk;
    const uint32_t maxCbdElems = maxCbdPolys * nn;

    AscendC::GlobalTensor<int32_t> gmAHat;
    AscendC::GlobalTensor<uint8_t> gmRho;
    AscendC::GlobalTensor<uint8_t> gmR;
    gmAHat.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(a_hat), aHatElems);
    gmRho.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(rho), enc_sample_ns::kRhoBytes);
    gmR.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(r), enc_cbd_ns::kRBytes);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufRho;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufR;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufShake;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufLen;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufXofOrPrf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufStaging;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufPolyOrOut;

    const uint32_t rhoUb = ShakeXofUb::CeilAlign32(enc_sample_ns::kRhoBytes);
    const uint32_t rUb = ShakeXofUb::CeilAlign32(enc_cbd_ns::kRBytes);
    // shake 行：SampleNTT 按行 batch=k 与 CBD 最多 k 行取大
    const uint32_t shakeRowBytes = (enc_sample_ns::kMsgRowBytes > enc_cbd_ns::kMsgRowBytes)
                                       ? enc_sample_ns::kMsgRowBytes
                                       : enc_cbd_ns::kMsgRowBytes;
    const uint32_t shakeBytes = maxCbdPolys * shakeRowBytes;
    const uint32_t lenBytes =
        ShakeXofUb::CeilAlign32(maxCbdPolys * static_cast<uint32_t>(sizeof(uint32_t)));
    // XOF：H01 batch 时 k×672B；串行仍 672B；与 PRF k×128B 取大
#if C_E768_H_SAMPLE_NTT_BATCH == 1
    const uint32_t sampleXofBytes = maxCbdPolys * enc_sample_ns::kXofBytes;
#else
    const uint32_t sampleXofBytes = enc_sample_ns::kXofBytes;
#endif
    const uint32_t xofOrPrfBytes =
        (sampleXofBytes > maxCbdPolys * enc_cbd_ns::kPrfBytes)
            ? sampleXofBytes
            : (maxCbdPolys * enc_cbd_ns::kPrfBytes);
    const uint32_t polyOrOutBytes = maxCbdElems * static_cast<uint32_t>(sizeof(int32_t));

    pipe.InitBuffer(bufRho, rhoUb);
    pipe.InitBuffer(bufR, rUb);
    pipe.InitBuffer(bufShake, shakeBytes);
    pipe.InitBuffer(bufLen, lenBytes);
    pipe.InitBuffer(bufXofOrPrf, xofOrPrfBytes);
    pipe.InitBuffer(bufStaging, ShakeXofKernel::SHAKE_XOF_STAGING_BYTES);
    pipe.InitBuffer(bufPolyOrOut, polyOrOutBytes);

    AscendC::LocalTensor<uint8_t> rhoLocal = bufRho.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> rLocal = bufR.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> xUb = bufShake.Get<uint8_t>();
    AscendC::LocalTensor<uint32_t> lenUb = bufLen.Get<uint32_t>();
    AscendC::LocalTensor<uint8_t> yUb = bufXofOrPrf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> staging = bufStaging.Get<uint8_t>();
    AscendC::LocalTensor<int32_t> polyOrOut = bufPolyOrOut.Get<int32_t>();

    // -------- ρ / r 入 UB → 栈副本 --------
    AscendC::DataCopy(rhoLocal, gmRho, rhoUb);
    AscendC::DataCopy(rLocal, gmR, rUb);
    AscendC::PipeBarrier<PIPE_ALL>();

    uint8_t rhoStack[enc_sample_ns::kRhoBytes];
    uint8_t rStack[enc_cbd_ns::kRBytes];
    for (uint32_t i = 0; i < enc_sample_ns::kRhoBytes; ++i) {
        rhoStack[i] = rhoLocal.GetValue(i);
    }
    for (uint32_t i = 0; i < enc_cbd_ns::kRBytes; ++i) {
        rStack[i] = rLocal.GetValue(i);
    }

    // -------- SampleNTT(ρ)→Â --------
#if C_E768_H_SAMPLE_NTT_BATCH == 1
    // H01：按行 batch=k（一次 SHAKE 出整行 k 个 XOF，再拒样写 GM）
    {
        ShakeGeneralTilingData shakeTiling;
        ShakeXofUb::FillShakeTilingUb(shakeTiling, kk, enc_sample_ns::kMsgRowBytes,
                                     enc_sample_ns::kXofBytes, enc_sample_ns::kShake128Rate);
        const uint32_t xBytesRow = kk * enc_sample_ns::kMsgRowBytes;
        for (uint32_t rowI = 0; rowI < kk; ++rowI) {
            for (uint32_t z = 0; z < xBytesRow; ++z) {
                xUb.SetValue(z, static_cast<uint8_t>(0));
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            for (uint32_t colJ = 0; colJ < kk; ++colJ) {
                uint8_t prefix33[33];
                for (uint32_t b = 0; b < enc_sample_ns::kRhoBytes; ++b) {
                    prefix33[b] = rhoStack[b];
                }
                prefix33[32] = static_cast<uint8_t>(colJ);
                ShakeXofUb::FillShakeRowUb(prefix33, 33U, static_cast<uint8_t>(rowI), xUb,
                                          colJ * enc_sample_ns::kMsgRowBytes);
                lenUb.SetValue(colJ, enc_sample_ns::kMsgLen);
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, staging, &shakeTiling);
            AscendC::PipeBarrier<PIPE_ALL>();
            for (uint32_t colJ = 0; colJ < kk; ++colJ) {
                enc_sample_ns::SampleNttOnePolyFromXof(polyOrOut, colJ * nn, yUb,
                                                      colJ * enc_sample_ns::kXofBytes, q);
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            for (uint32_t colJ = 0; colJ < kk; ++colJ) {
                const uint32_t gmOff = (rowI * kk + colJ) * nn;
                AscendC::DataCopy(gmAHat[gmOff], polyOrOut[colJ * nn], nn);
                AscendC::PipeBarrier<PIPE_ALL>();
            }
        }
    }
#else
    // 基线：单 poly 串行（控 UB）
    {
        ShakeGeneralTilingData shakeTiling;
        ShakeXofUb::FillShakeTilingUb(shakeTiling, /*batch=*/1U, enc_sample_ns::kMsgRowBytes,
                                     enc_sample_ns::kXofBytes, enc_sample_ns::kShake128Rate);
        const uint32_t xBytesOne = enc_sample_ns::kMsgRowBytes;

        for (uint32_t rowI = 0; rowI < kk; ++rowI) {
            for (uint32_t colJ = 0; colJ < kk; ++colJ) {
                for (uint32_t z = 0; z < xBytesOne; ++z) {
                    xUb.SetValue(z, static_cast<uint8_t>(0));
                }
                AscendC::PipeBarrier<PIPE_ALL>();

                uint8_t prefix33[33];
                for (uint32_t b = 0; b < enc_sample_ns::kRhoBytes; ++b) {
                    prefix33[b] = rhoStack[b];
                }
                prefix33[32] = static_cast<uint8_t>(colJ);
                ShakeXofUb::FillShakeRowUb(prefix33, 33U, static_cast<uint8_t>(rowI), xUb, 0U);
                lenUb.SetValue(0, enc_sample_ns::kMsgLen);
                AscendC::PipeBarrier<PIPE_ALL>();

                ShakeXofUb::RunKernelShakeGeneralUb(xUb, lenUb, yUb, staging, &shakeTiling);
                AscendC::PipeBarrier<PIPE_ALL>();

                enc_sample_ns::SampleNttOnePolyFromXof(polyOrOut, 0U, yUb, 0U, q);
                AscendC::PipeBarrier<PIPE_ALL>();

                const uint32_t gmOff = (rowI * kk + colJ) * nn;
                AscendC::DataCopy(gmAHat[gmOff], polyOrOut, nn);
                AscendC::PipeBarrier<PIPE_ALL>();
            }
        }
    }
#endif

#if C_E768_PROBE_CUT == 6
    // C-E768-B02：FO+SampleNTT 后早退（跳过 CBD）；外层 SyncAll 仍由 caller 保证
    return;
#endif

    // -------- Prep CBD(r)→y / e1 / e2 --------
    EncPrepCbdPolysOnBuf(y_out, kk, nonce0, q, nn, rStack, xUb, lenUb, yUb, staging, polyOrOut);
    EncPrepCbdPolysOnBuf(e1_out, kk, nonce0 + k, q, nn, rStack, xUb, lenUb, yUb, staging,
                         polyOrOut);
    EncPrepCbdPolysOnBuf(e2_out, 1U, nonce0 + 2 * k, q, nn, rStack, xUb, lenUb, yUb, staging,
                         polyOrOut);
}

#endif // ENC_PREP_PHASE_HPP
