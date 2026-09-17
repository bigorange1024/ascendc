/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/enc_ek_decode_phase.hpp
 * 角色：ML-KEM-1024 pke-encrypt · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * EN16 · 设备侧 ek_pke 解码前缀（AscendC）
 *
 * Alg.14 输入 ek = ByteEncode₁₂(t̂)‖ρ：Decode → t̂、ρ。
 * 仅 AIV0 / subBlock0；须在 EncPrepPhaseBody 之前、首个 SyncAll 之外。
 * 禁止 Host DecodeEkPke 替代本路径。
 *
 * SIM：t̂ 经 LocalTensor + DataCopy 写 GM（禁 __gm__ int32 标量直写）。
 */
#pragma once

#include "kernel_operator.h"

namespace enc_ek_decode {

constexpr int32_t kEkBytes = 1568;
constexpr int32_t kEkTBytes = 1536;
constexpr int32_t kRhoBytes = 32;
constexpr int32_t kK = 4;
constexpr int32_t kN = 256;

__aicore__ inline uint32_t Align32(uint32_t x)
{
    return (x + 31U) & ~31U;
}

__aicore__ inline void WriteGmBytesViaUb(AscendC::GlobalTensor<uint8_t> &gm,
                                         AscendC::LocalTensor<uint8_t> &ub, const uint8_t *src,
                                         int32_t n)
{
    const uint32_t nAlign = Align32(static_cast<uint32_t>(n));
    for (uint32_t i = 0; i < nAlign; ++i) {
        ub.SetValue(i, 0);
    }
    for (int32_t i = 0; i < n; ++i) {
        ub.SetValue(static_cast<uint32_t>(i), src[i]);
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gm, ub, nAlign);
    AscendC::PipeBarrier<PIPE_ALL>();
}

/**
 * 设备 ek 解码：写 ρ、t̂ 到 GM。
 * @param ek_pke   [in]  1568B
 * @param rho_out  [out] 32B
 * @param t_pub_out [out] int32[K·N]
 */
__aicore__ inline void EncEkDecodePhaseBody(GM_ADDR ek_pke, GM_ADDR rho_out, GM_ADDR t_pub_out)
{
    AscendC::GlobalTensor<uint8_t> gmEk, gmRho;
    AscendC::GlobalTensor<int32_t> gmT;
    gmEk.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(ek_pke), kEkBytes);
    gmRho.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(rho_out), kRhoBytes);
    gmT.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(t_pub_out), kK * kN);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufEk;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufHash;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufPoly;

    const uint32_t ekUb = Align32(static_cast<uint32_t>(kEkBytes));
    const uint32_t hashUb = Align32(static_cast<uint32_t>(kRhoBytes));
    const uint32_t polyUb = Align32(static_cast<uint32_t>(kN * static_cast<int32_t>(sizeof(int32_t))));

    pipe.InitBuffer(bufEk, ekUb);
    pipe.InitBuffer(bufHash, hashUb);
    pipe.InitBuffer(bufPoly, polyUb);

    AscendC::LocalTensor<uint8_t> ekLocal = bufEk.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> hashLocal = bufHash.Get<uint8_t>();
    AscendC::LocalTensor<int32_t> polyLocal = bufPoly.Get<int32_t>();

    AscendC::DataCopy(ekLocal, gmEk, ekUb);
    AscendC::PipeBarrier<PIPE_ALL>();

    uint8_t ek[kEkBytes];
    for (int32_t i = 0; i < kEkBytes; ++i) {
        ek[i] = ekLocal.GetValue(static_cast<uint32_t>(i));
    }

    WriteGmBytesViaUb(gmRho, hashLocal, ek + kEkTBytes, kRhoBytes);

    for (int32_t p = 0; p < kK; ++p) {
        const uint8_t *row = ek + p * 384;
        for (int32_t i = 0; i < kN / 2; ++i) {
            const uint8_t b0 = row[3 * i + 0];
            const uint8_t b1 = row[3 * i + 1];
            const uint8_t b2 = row[3 * i + 2];
            polyLocal.SetValue(static_cast<uint32_t>(2 * i),
                               static_cast<int32_t>(b0) | (static_cast<int32_t>(b1 & 0x0F) << 8));
            polyLocal.SetValue(static_cast<uint32_t>(2 * i + 1),
                               static_cast<int32_t>(b1 >> 4) | (static_cast<int32_t>(b2) << 4));
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(gmT[p * kN], polyLocal, static_cast<uint32_t>(kN));
        AscendC::PipeBarrier<PIPE_ALL>();
    }
}

} // namespace enc_ek_decode
