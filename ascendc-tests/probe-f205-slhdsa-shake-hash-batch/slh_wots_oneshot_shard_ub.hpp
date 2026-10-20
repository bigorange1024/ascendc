/**
 * @file slh_wots_oneshot_shard_ub.hpp
 * @brief P2a→业务：WOTS+ leaf0 按 chain stride 分给 N 个 AIV；每核 OneShot PRF+15×F。
 *
 * GM 布局（接在 multicore pass 槽后）：chainSlot[k] × 32B（存 chain 终值 n=16，高位 0）。
 * SyncAll 后 AIV0 收齐做 ShakeT，对拍 kGoldenPk；各核写 corePass 槽。
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "slh_bridge_multicore_layout.hpp"
#include "slh_oneshot_shake.hpp"

#include "kernel_operator.h"

namespace SlhWotsOneShotShard {

constexpr uint32_t kN = 16U;
constexpr uint32_t kLen = 35U;
constexpr uint32_t kW1 = 15U;
constexpr uint32_t kAdrsWotsHash = 0U;
constexpr uint32_t kAdrsWotsPk = 1U;
constexpr uint32_t kAdrsWotsPrf = 5U;
constexpr uint32_t kChainStrideBytes = SlhBridgeMultiCore::kWotsChainStrideBytes;

/** pass 槽区之后：chain[0..34] 各 32B */
constexpr uint32_t kChainsGmOff = static_cast<uint32_t>(SlhBridgeMultiCore::kTilingBytes);

__aicore__ inline uint32_t Rev8Be32(uint32_t x)
{
    return ((x & 0xFF000000U) >> 24) | ((x & 0x00FF0000U) >> 8) |
           ((x & 0x0000FF00U) << 8) | ((x & 0x000000FFU) << 24);
}

__aicore__ inline void AdrsZero(uint8_t adrs[32])
{
    for (uint32_t i = 0; i < 32U; ++i) {
        adrs[i] = 0;
    }
}

__aicore__ inline void AdrsSetU32(uint8_t adrs[32], uint32_t word, uint32_t val)
{
    const uint32_t be = Rev8Be32(val);
    adrs[word * 4U + 0U] = static_cast<uint8_t>(be & 0xFFU);
    adrs[word * 4U + 1U] = static_cast<uint8_t>((be >> 8) & 0xFFU);
    adrs[word * 4U + 2U] = static_cast<uint8_t>((be >> 16) & 0xFFU);
    adrs[word * 4U + 3U] = static_cast<uint8_t>((be >> 24) & 0xFFU);
}

__aicore__ inline void ShakeF(uint8_t out[kN], const uint8_t pk_seed[kN], const uint8_t adrs[32],
                              const uint8_t m1[kN])
{
    uint8_t in[kN + 32U + kN];
    for (uint32_t i = 0; i < kN; ++i) {
        in[i] = pk_seed[i];
    }
    for (uint32_t i = 0; i < 32U; ++i) {
        in[kN + i] = adrs[i];
    }
    for (uint32_t i = 0; i < kN; ++i) {
        in[kN + 32U + i] = m1[i];
    }
    SlhOneShot::Shake256(out, kN, in, kN + 32U + kN);
}

__aicore__ inline void WriteBytes32Gm(__gm__ uint8_t *slotGm, const uint8_t src[32])
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kChainStrideBytes);
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    constexpr uint32_t kWords = kChainStrideBytes / 4U;
    for (uint32_t i = 0; i < kWords; ++i) {
        uint32_t w = 0U;
        w |= static_cast<uint32_t>(src[i * 4U + 0U]);
        w |= static_cast<uint32_t>(src[i * 4U + 1U]) << 8;
        w |= static_cast<uint32_t>(src[i * 4U + 2U]) << 16;
        w |= static_cast<uint32_t>(src[i * 4U + 3U]) << 24;
        ub.SetValue(static_cast<int32_t>(i), w);
    }
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(slotGm), kWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, ub, static_cast<int32_t>(kWords));
    AscendC::PipeBarrier<PIPE_ALL>();
}

__aicore__ inline void ReadBytes32Gm(uint8_t dst[32], __gm__ uint8_t *slotGm)
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kChainStrideBytes);
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    constexpr uint32_t kWords = kChainStrideBytes / 4U;
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t *>(slotGm), kWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(ub, gt, static_cast<int32_t>(kWords));
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < kWords; ++i) {
        const uint32_t w = ub.GetValue(static_cast<int32_t>(i));
        dst[i * 4U + 0U] = static_cast<uint8_t>(w & 0xFFU);
        dst[i * 4U + 1U] = static_cast<uint8_t>((w >> 8) & 0xFFU);
        dst[i * 4U + 2U] = static_cast<uint8_t>((w >> 16) & 0xFFU);
        dst[i * 4U + 3U] = static_cast<uint8_t>((w >> 24) & 0xFFU);
    }
}

/**
 * @param nCores tiling.blockDim
 * @param tilingBase GM 基址（含 pass 槽 + chain 槽）
 * @return localPass（AIV0 含 PK 对拍；其它核写完 chain 即 1）
 */
__aicore__ inline uint32_t RunLeaf0OneShotShard(uint32_t nCores, __gm__ uint8_t *tilingBase)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (nCores == 0U) {
        return 0U;
    }
    if (bid >= nCores) {
        return 1U;
    }

    uint8_t pk_seed[kN];
    uint8_t sk_seed[kN];
    for (uint32_t i = 0; i < kN; ++i) {
        sk_seed[i] = SlhWotsActive::kSkSeed[i];
        pk_seed[i] = SlhWotsActive::kPkSeed[i];
    }

    uint8_t adrs[32];
    AdrsZero(adrs);
    AdrsSetU32(adrs, 0U, SlhWotsActive::kLayer);
    AdrsSetU32(adrs, 5U, 0U);

    for (uint32_t k = bid; k < kLen; k += nCores) {
        uint8_t cur[kN];
        AdrsSetU32(adrs, 4U, kAdrsWotsPrf);
        AdrsSetU32(adrs, 6U, k);
        AdrsSetU32(adrs, 7U, 0U);
        ShakeF(cur, pk_seed, adrs, sk_seed);
        AdrsSetU32(adrs, 4U, kAdrsWotsHash);
        for (uint32_t j = 0; j < kW1; ++j) {
            AdrsSetU32(adrs, 7U, j);
            ShakeF(cur, pk_seed, adrs, cur);
        }
        uint8_t slot[32];
        for (uint32_t i = 0; i < 32U; ++i) {
            slot[i] = 0;
        }
        for (uint32_t i = 0; i < kN; ++i) {
            slot[i] = cur[i];
        }
        WriteBytes32Gm(tilingBase + kChainsGmOff + k * kChainStrideBytes, slot);
    }

    AscendC::SyncAll();

    if (bid != 0U) {
        return 1U;
    }

    /* AIV0：收齐 chain → ShakeT → 对拍 PK */
    uint8_t tmp[kN + 32U + kLen * kN];
    for (uint32_t i = 0; i < kN; ++i) {
        tmp[i] = pk_seed[i];
    }
    AdrsZero(adrs);
    AdrsSetU32(adrs, 0U, SlhWotsActive::kLayer);
    AdrsSetU32(adrs, 5U, 0U);
    AdrsSetU32(adrs, 4U, kAdrsWotsPk);
    AdrsSetU32(adrs, 6U, 0U);
    AdrsSetU32(adrs, 7U, 0U);
    for (uint32_t i = 0; i < 32U; ++i) {
        tmp[kN + i] = adrs[i];
    }
    for (uint32_t k = 0; k < kLen; ++k) {
        uint8_t slot[32];
        ReadBytes32Gm(slot, tilingBase + kChainsGmOff + k * kChainStrideBytes);
        for (uint32_t i = 0; i < kN; ++i) {
            tmp[kN + 32U + k * kN + i] = slot[i];
        }
    }
    uint8_t pk[kN];
    SlhOneShot::Shake256(pk, kN, tmp, kN + 32U + kLen * kN);
    for (uint32_t i = 0; i < kN; ++i) {
        if (pk[i] != SlhWotsActive::kGoldenPk[i]) {
            return 0U;
        }
    }
    return 1U;
}

}  // namespace SlhWotsOneShotShard
