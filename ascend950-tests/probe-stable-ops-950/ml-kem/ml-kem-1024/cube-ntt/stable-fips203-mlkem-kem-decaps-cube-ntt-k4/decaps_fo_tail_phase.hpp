/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/decaps_fo_tail_phase.hpp
 * 角色：ML-KEM-1024 kem-decaps · 路线 cube-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
/**
 * @file decaps_fo_tail_phase.hpp
 * @brief DP07 · Alg.18 FO 尾：equal(c,c') ? K' : J(z‖c)；UB+DataCopy 写 K。
 *
 * z = dk_kem[3136:3168)；禁 Host 预喂最终 K / 中途 memcmp。
 */
#pragma once

#include "kernel_operator.h"
#include "fips203_device_sha3.hpp"

namespace decaps_fo_tail {

constexpr uint32_t kCtBytes = 1568U;
constexpr uint32_t kHashHalf = 32U;
constexpr uint32_t kJInBytes = kHashHalf + kCtBytes; // 1600
constexpr int32_t kDkKemBytes = 3168;
constexpr int32_t kZOff = 3136;

__aicore__ inline uint32_t Align32(uint32_t x)
{
    return (x + 31U) & ~31U;
}

/**
 * FO 选路写最终 K。
 * @param cGm      原密文 c
 * @param cPrimeGm 重加密 c'
 * @param kPrimeGm K'
 * @param dkKem    dk_kem（取 z）
 * @param kOutGm   最终 K[32]
 */
__aicore__ inline void DecapsFoTailPhaseBody(GM_ADDR cGm, GM_ADDR cPrimeGm, GM_ADDR kPrimeGm,
                                             GM_ADDR dkKem, GM_ADDR kOutGm)
{
    AscendC::GlobalTensor<uint8_t> gmC, gmCp, gmKp, gmDk, gmK;
    gmC.SetGlobalBuffer((__gm__ uint8_t *)cGm, kCtBytes);
    gmCp.SetGlobalBuffer((__gm__ uint8_t *)cPrimeGm, kCtBytes);
    gmKp.SetGlobalBuffer((__gm__ uint8_t *)kPrimeGm, kHashHalf);
    gmDk.SetGlobalBuffer((__gm__ uint8_t *)dkKem, static_cast<uint32_t>(kDkKemBytes));
    gmK.SetGlobalBuffer((__gm__ uint8_t *)kOutGm, kHashHalf);

    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queC;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queCp;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queKp;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queDk;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queK;

    const uint32_t dkUb = Align32(static_cast<uint32_t>(kDkKemBytes));
    pipe.InitBuffer(queC, 1, kCtBytes);
    pipe.InitBuffer(queCp, 1, kCtBytes);
    pipe.InitBuffer(queKp, 1, kHashHalf);
    pipe.InitBuffer(queDk, 1, dkUb);
    pipe.InitBuffer(queK, 1, kHashHalf);

    AscendC::LocalTensor<uint8_t> cLocal = queC.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> cpLocal = queCp.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> kpLocal = queKp.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> dkLocal = queDk.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> kLocal = queK.AllocTensor<uint8_t>();

    AscendC::DataCopy(cLocal, gmC, kCtBytes);
    AscendC::DataCopy(cpLocal, gmCp, kCtBytes);
    AscendC::DataCopy(kpLocal, gmKp, kHashHalf);
    AscendC::DataCopy(dkLocal, gmDk, dkUb);
    AscendC::PipeBarrier<PIPE_ALL>();

    bool equal = true;
    for (uint32_t i = 0; i < kCtBytes; ++i) {
        if (cLocal.GetValue(i) != cpLocal.GetValue(i)) {
            equal = false;
            break;
        }
    }

    if (equal) {
        for (uint32_t i = 0; i < kHashHalf; ++i) {
            kLocal.SetValue(i, kpLocal.GetValue(i));
        }
    } else {
        uint8_t zc[kJInBytes];
        uint8_t jOut[kHashHalf];
        for (uint32_t i = 0; i < kHashHalf; ++i) {
            zc[i] = dkLocal.GetValue(static_cast<uint32_t>(kZOff) + i);
        }
        for (uint32_t i = 0; i < kCtBytes; ++i) {
            zc[kHashHalf + i] = cLocal.GetValue(i);
        }
        F203SeDeviceKeccak::Shake256OneShot(jOut, kHashHalf, zc, kJInBytes);
        for (uint32_t i = 0; i < kHashHalf; ++i) {
            kLocal.SetValue(i, jOut[i]);
        }
    }

    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gmK, kLocal, kHashHalf);

    queC.FreeTensor(cLocal);
    queCp.FreeTensor(cpLocal);
    queKp.FreeTensor(kpLocal);
    queDk.FreeTensor(dkLocal);
    queK.FreeTensor(kLocal);
}

} // namespace decaps_fo_tail
