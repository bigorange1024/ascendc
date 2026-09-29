/**
 * @file decaps_g_decode_phase.hpp
 * @brief DP07 · 设备侧 Decaps 中段：G(m'‖h)→(K'‖r') + ByteDecode₁₂(ek)→t̂；ρ←ek 尾。
 *
 * Alg.18：h/z 取自 dk_kem 切片（禁 Host 中途喂 G 产物）；仅 AIV0 / subBlock0。
 * 风格对齐 EP07 enc_fo_init（设备 SHA3 + UB+DataCopy），语义改为 Decaps（h 预存、不重算 H）。
 */
#pragma once

/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k3/decaps_g_decode_phase.hpp
 * 角色：ML-KEM-768 KEM Decaps（FIPS 203 Alg.18） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "fips203_device_sha3.hpp"

namespace decaps_g_decode {

constexpr int32_t kDkKemBytes = 2400;
constexpr int32_t kDkPkeBytes = 1152;
constexpr int32_t kEkBytes = 1184;
constexpr int32_t kEkTBytes = 1152;
constexpr int32_t kHashBytes = 32;
/** h = dk_kem[dk_pke‖ek :] = [2336:2368)；勿留 1024 的 3104。 */
constexpr int32_t kHOff = 2336;
constexpr int32_t kK = 3;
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
    AscendC::// —— DataCopy：GM↔UB；随后须 Que/PipeBarrier，禁 MTE2 后立刻 Scalar GetValue ——
    DataCopy(gm, ub, nAlign);
    AscendC::PipeBarrier<PIPE_ALL>();
}

/**
 * G(m'‖h) + DecodeEk：写 K'/r'/ρ/t̂。
 * @param dkKem   [in] dk_kem[2400]（含 ek‖h‖z）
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
