/**
 * @file kem_tail_device.hpp
 * @brief KEM KeyGen 尾段设备函数（AIV）：H(ek)+z → dk_kem（Alg.16）。
 *
 * 供 KK07 融合 MIX 在 DotEncode 后 AIV0 收尾直接调用，省掉独立 Host launch。
 * 背景（2026-09-14）：z 来自算子输入 dz.bin 的后 32B；删除设备 DerandZFromSeedD。
 * 未采用：设备内 SEED_Z 域分离 Derand。
 */
#pragma once

#include "kernel_operator.h"
#include "fips203_device_sha3.hpp"

namespace kem_tail_device {

/** ML-KEM-1024 PKE 公钥字节数（ByteEncode₁₂(t̂)‖ρ） */
constexpr uint32_t kEkBytes = 1568U;
/** ML-KEM-1024 PKE 私钥字节数（ByteEncode₁₂(ŝ)） */
constexpr uint32_t kDkPkeBytes = 1536U;
/** H / z 摘要长度 */
constexpr uint32_t kHashBytes = 32U;
/** liboqs 布局 dk_kem 总长 */
constexpr uint32_t kDkKemBytes = 3168U; // 1536+1568+32+32
/** dz = d‖z 总长；DataCopy 按 32B 对齐 */
constexpr uint32_t kDzBytes = 64U;
/** SHA3-256 mdlen */
constexpr int kSha3_256MdLen = 32;

/**
 * AIV 侧执行 KEM tail：读 ek/dk_pke/z ← dz[32:64] → 写 h/z/dk_kem。
 * 仅 AIV0 在融合 MIX 段2 完成后调用；不发 CrossCore。
 *
 * @param ekGm / dkPkeGm  [in]  ek_pke / dk_pke
 * @param dzGm            [in]  d‖z[64]（本函数只用后 32B = z）
 * @param hGm / zGm       [out] H(ek)[32] / z[32]（诊断落盘）
 * @param dkKemGm         [out] dk_kem[3168]=dk_pke‖ek‖H(ek)‖z
 */
__aicore__ inline void KemTailRun(GM_ADDR ekGm, GM_ADDR dkPkeGm, GM_ADDR dzGm, GM_ADDR hGm,
                                  GM_ADDR zGm, GM_ADDR dkKemGm)
{
    AscendC::GlobalTensor<uint8_t> gmEk;
    AscendC::GlobalTensor<uint8_t> gmDkPke;
    AscendC::GlobalTensor<uint8_t> gmDz;
    AscendC::GlobalTensor<uint8_t> gmH;
    AscendC::GlobalTensor<uint8_t> gmZ;
    AscendC::GlobalTensor<uint8_t> gmDkKem;
    gmEk.SetGlobalBuffer((__gm__ uint8_t *)ekGm, kEkBytes);
    gmDkPke.SetGlobalBuffer((__gm__ uint8_t *)dkPkeGm, kDkPkeBytes);
    gmDz.SetGlobalBuffer((__gm__ uint8_t *)dzGm, kDzBytes);
    gmH.SetGlobalBuffer((__gm__ uint8_t *)hGm, kHashBytes);
    gmZ.SetGlobalBuffer((__gm__ uint8_t *)zGm, kHashBytes);
    gmDkKem.SetGlobalBuffer((__gm__ uint8_t *)dkKemGm, kDkKemBytes);

    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queInEk;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queInDk;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> queInDz;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queOutH;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queOutZ;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> queOutChunk;
    pipe.InitBuffer(queInEk, 1, kEkBytes);
    pipe.InitBuffer(queInDk, 1, kDkPkeBytes);
    pipe.InitBuffer(queInDz, 1, kDzBytes);
    pipe.InitBuffer(queOutH, 1, kHashBytes);
    pipe.InitBuffer(queOutZ, 1, kHashBytes);
    pipe.InitBuffer(queOutChunk, 1, kEkBytes);

    AscendC::LocalTensor<uint8_t> ekLocal = queInEk.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> dkLocal = queInDk.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> dzLocal = queInDz.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> hLocal = queOutH.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> zLocal = queOutZ.AllocTensor<uint8_t>();
    AscendC::LocalTensor<uint8_t> chunkLocal = queOutChunk.AllocTensor<uint8_t>();

    // ---- 1) GM → UB：ek / dk_pke / dz ----
    AscendC::DataCopy(ekLocal, gmEk, kEkBytes);
    AscendC::DataCopy(dkLocal, gmDkPke, kDkPkeBytes);
    AscendC::DataCopy(dzLocal, gmDz, kDzBytes);
    AscendC::PipeBarrier<PIPE_ALL>();

    // ---- 2) H(ek)=SHA3-256 ----
    uint8_t ekStack[kEkBytes];
    for (uint32_t i = 0; i < kEkBytes; ++i) {
        ekStack[i] = ekLocal.GetValue(i);
    }
    uint8_t hStack[kHashBytes];
    F203SeDeviceKeccak::Sha3OneShot(hStack, kSha3_256MdLen, ekStack, kEkBytes);

    // ---- 3) z ← 输入 dz[32:64]（禁设备 DerandZ）----
    uint8_t zStack[kHashBytes];
    for (uint32_t i = 0; i < kHashBytes; ++i) {
        zStack[i] = dzLocal.GetValue(kHashBytes + i);
    }

    // ---- 4) h/z 写入 UB → 独立输出 GM ----
    for (uint32_t i = 0; i < kHashBytes; ++i) {
        hLocal.SetValue(i, hStack[i]);
        zLocal.SetValue(i, zStack[i]);
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gmH, hLocal, kHashBytes);
    AscendC::DataCopy(gmZ, zLocal, kHashBytes);

    // ---- 5) 拼 dk_kem：分段 UB+DataCopy（禁 GM SetValue）----
    // 5a) dk_kem[0:1536) ← dk_pke
    for (uint32_t i = 0; i < kDkPkeBytes; ++i) {
        chunkLocal.SetValue(i, dkLocal.GetValue(i));
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    {
        AscendC::GlobalTensor<uint8_t> gmSeg;
        gmSeg.SetGlobalBuffer((__gm__ uint8_t *)dkKemGm + 0, kDkPkeBytes);
        AscendC::DataCopy(gmSeg, chunkLocal, kDkPkeBytes);
    }

    // 5b) dk_kem[1536:3104) ← ek
    for (uint32_t i = 0; i < kEkBytes; ++i) {
        chunkLocal.SetValue(i, ekLocal.GetValue(i));
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    {
        AscendC::GlobalTensor<uint8_t> gmSeg;
        gmSeg.SetGlobalBuffer((__gm__ uint8_t *)dkKemGm + kDkPkeBytes, kEkBytes);
        AscendC::DataCopy(gmSeg, chunkLocal, kEkBytes);
    }

    // 5c) dk_kem[3104:3136) ← H(ek)；[3136:3168) ← z
    AscendC::PipeBarrier<PIPE_ALL>();
    {
        AscendC::GlobalTensor<uint8_t> gmSegH;
        gmSegH.SetGlobalBuffer((__gm__ uint8_t *)dkKemGm + kDkPkeBytes + kEkBytes, kHashBytes);
        AscendC::DataCopy(gmSegH, hLocal, kHashBytes);
        AscendC::GlobalTensor<uint8_t> gmSegZ;
        gmSegZ.SetGlobalBuffer((__gm__ uint8_t *)dkKemGm + kDkPkeBytes + kEkBytes + kHashBytes,
                               kHashBytes);
        AscendC::DataCopy(gmSegZ, zLocal, kHashBytes);
    }

    queInEk.FreeTensor(ekLocal);
    queInDk.FreeTensor(dkLocal);
    queInDz.FreeTensor(dzLocal);
    queOutH.FreeTensor(hLocal);
    queOutZ.FreeTensor(zLocal);
    queOutChunk.FreeTensor(chunkLocal);
}

} // namespace kem_tail_device
