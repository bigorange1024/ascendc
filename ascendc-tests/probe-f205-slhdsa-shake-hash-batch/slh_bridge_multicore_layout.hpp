/**
 * @file slh_bridge_multicore_layout.hpp
 * @brief Bridge 多核 pass 槽布局（Host / Device 共用）。
 *
 * 背景：NPU/SIM 上标量 `__gm__ uint32` 写 corePass[bid] 仅 1/N 可见（其余保持 Host 初值 0）；
 * CPU 孪生无此问题。对齐 ML-DSA WriteOk / SLH WriteMetaSlot32：每核 **32B** DataCopy 槽。
 *
 * 布局：`[ShakeGeneralTilingData | pad→32B对齐 | corePassSlot[0..MaxCores) × 32B]`
 * 每槽 word0 = localPass（1=本核对拍通过）；其余填 0。
 */
#pragma once

#include "shake_general_tiling_data.h"

#include <cstddef>
#include <cstdint>

namespace SlhBridgeMultiCore {

/** 910B 满 AIV=40；N>本值时 Host 只汇前 kMaxCores → 假绿（P2a 曾踩） */
constexpr uint32_t kMaxCores = 40U;
constexpr uint32_t kPassStrideBytes = 32U;

/** tiling 头向上取整到 32B，保证首颗 pass 槽 GM 地址 ≡0 mod 32。 */
constexpr size_t kTilingHdrBytes =
    ((sizeof(ShakeGeneralTilingData) + (kPassStrideBytes - 1U)) / kPassStrideBytes) * kPassStrideBytes;

constexpr size_t kTilingBytes = kTilingHdrBytes + static_cast<size_t>(kMaxCores) * kPassStrideBytes;

/**
 * 第 i 核 pass 槽字节偏移。
 * 注意：勿在本头写 `__aicore__` 函数（Host g++ / 未含 kernel_operator 时不识别）；
 * Device 侧直接用 kTilingHdrBytes + bid * kPassStrideBytes（constexpr 常量可进核）。
 */
inline size_t PassSlotOffset(uint32_t coreIdx)
{
    return kTilingHdrBytes + static_cast<size_t>(coreIdx) * kPassStrideBytes;
}

/** WOTS leaf0 shard：pass 槽后再接 35×32B chain 终值槽（Host/Device 共用尺寸）。 */
constexpr uint32_t kWotsLen = 35U;
constexpr uint32_t kWotsChainStrideBytes = 32U;
constexpr size_t kWotsShardTilingBytes =
    kTilingBytes + static_cast<size_t>(kWotsLen) * kWotsChainStrideBytes;

/**
 * wots_leaf0_shard_pk：tiling.reserved0 = phase。
 * 0=单 launch 融合（shard→可选 SyncAll→ShakeT；见 SLH_WOTS_PK_BARRIER）；
 * 1=分片写 chain 槽；2=core0 ShakeT（Host 两段 launch 时段间 aclrtSynchronizeStream）。
 */
constexpr uint32_t kWotsPkPhaseFused = 0U;
constexpr uint32_t kWotsPkPhaseShard = 1U;
constexpr uint32_t kWotsPkPhasePk = 2U;

/** 软 SyncAll GM 旗：chain 槽后再接 MaxCores×32B（Host 须清 0）。 */
constexpr size_t kWotsSoftSyncOff = kWotsShardTilingBytes;
constexpr size_t kWotsSoftSyncBytes =
    static_cast<size_t>(kMaxCores) * kPassStrideBytes;
constexpr size_t kWotsShardPkTilingBytes = kWotsSoftSyncOff + kWotsSoftSyncBytes;

}  // namespace SlhBridgeMultiCore
