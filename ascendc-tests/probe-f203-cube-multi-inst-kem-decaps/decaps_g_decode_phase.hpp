/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/decaps_g_decode_phase.hpp
 * 角色：ML-KEM-1024 kem-decaps · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * @file decaps_g_decode_phase.hpp
 * @brief DP07 · 设备侧 Decaps 中段：G(m'‖h)→(K'‖r') + ByteDecode₁₂(ek)→t̂；ρ←ek 尾。
 *
 * Alg.18：h/z 取自 dk_kem 切片（禁 Host 中途喂 G 产物）；仅 AIV0 / subBlock0。
 * 风格对齐 EP07 enc_fo_init（设备 SHA3 + UB+DataCopy），语义改为 Decaps（h 预存、不重算 H）。
 */
#pragma once

#include "kernel_operator.h"
#include "fips203_device_sha3.hpp"

namespace decaps_g_decode {

constexpr int32_t kDkKemBytes = 3168;
constexpr int32_t kDkPkeBytes = 1536;
constexpr int32_t kEkBytes = 1568;
constexpr int32_t kEkTBytes = 1536;
constexpr int32_t kHashBytes = 32;
constexpr int32_t kHOff = 3104; // dk_kem[3104:3136) = h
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
 * G(m'‖h) + DecodeEk：写 K'/r'/ρ/t̂。
 * @param dkKem   [in] dk_kem[3168]（含 ek‖h‖z）
 * @param mPrime  [in] m'[32]（Decrypt 产出）
 * @param kPrime  [out] K'[32]
 * @param rOut    [out] r'[32]
 * @param rhoOut  [out] ρ[32]
 * @param tPubOut [out] t̂[k·n] int32
 */
__aicore__ inline void DecapsGDecodePhaseBody(GM_ADDR dkKem, GM_ADDR mPrime, GM_ADDR kPrime,
                                              GM_ADDR rOut, GM_ADDR rhoOut, GM_ADDR tPubOut)
{
    AscendC::GlobalTensor<uint8_t> gmDk, gmM, gmKp, gmR, gmRho;
    AscendC::GlobalTensor<int32_t> gmT;
    gmDk.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(dkKem), kDkKemBytes);
    gmM.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(mPrime), kHashBytes);
    gmKp.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(kPrime), kHashBytes);
    gmR.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(rOut), kHashBytes);
    gmRho.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t *>(rhoOut), kHashBytes);
    gmT.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t *>(tPubOut), kK * kN);

    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufDk;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufHash;
    AscendC::TBuf<AscendC::TPosition::VECCALC> bufPoly;

    const uint32_t dkUb = Align32(static_cast<uint32_t>(kDkKemBytes));
    const uint32_t hashUb = Align32(static_cast<uint32_t>(kHashBytes));
    const uint32_t polyUb = Align32(static_cast<uint32_t>(kN * static_cast<int32_t>(sizeof(int32_t))));

    pipe.InitBuffer(bufDk, dkUb);
    pipe.InitBuffer(bufHash, hashUb);
    pipe.InitBuffer(bufPoly, polyUb);

    AscendC::LocalTensor<uint8_t> dkLocal = bufDk.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> hashLocal = bufHash.Get<uint8_t>();
    AscendC::LocalTensor<int32_t> polyLocal = bufPoly.Get<int32_t>();

    AscendC::DataCopy(dkLocal, gmDk, dkUb);
    AscendC::PipeBarrier<PIPE_ALL>();

    uint8_t dk[kDkKemBytes];
    for (int32_t i = 0; i < kDkKemBytes; ++i) {
        dk[i] = dkLocal.GetValue(static_cast<uint32_t>(i));
    }
    const uint8_t *ek = dk + kDkPkeBytes;
    const uint8_t *h = dk + kHOff;

    AscendC::DataCopy(hashLocal, gmM, hashUb);
    AscendC::PipeBarrier<PIPE_ALL>();
    uint8_t mh[64];
    for (int32_t i = 0; i < kHashBytes; ++i) {
        mh[i] = hashLocal.GetValue(static_cast<uint32_t>(i));
        mh[kHashBytes + i] = h[i];
    }

    uint8_t kr[64];
    F203SeDeviceKeccak::Sha3OneShot(kr, 64, mh, 64);

    WriteGmBytesViaUb(gmKp, hashLocal, kr, kHashBytes);
    WriteGmBytesViaUb(gmR, hashLocal, kr + kHashBytes, kHashBytes);
    WriteGmBytesViaUb(gmRho, hashLocal, ek + kEkTBytes, kHashBytes);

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

} // namespace decaps_g_decode
