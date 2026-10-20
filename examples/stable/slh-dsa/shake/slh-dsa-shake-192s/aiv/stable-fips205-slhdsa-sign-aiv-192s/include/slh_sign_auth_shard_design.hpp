/**
 * @file slh_sign_auth_shard_design.hpp
 * @brief Sign HT auth 多 AIV 分片 · 设计契约（实现：slh_sign_auth_shard.hpp）。
 *
 * 背景
 * ----
 * 探针 `wots_xmss_auth_shard`：154×leaf0 分片 N=35 → ΣTD≈14 ms（占旧整签 ~65%）。
 * 单 AIV `SLH_WOTS_PK_BATCH` 已接线：整签 407218→346208 µs（−15%）。
 * 7 叶垂直切片 η@35≈22.6。本契约钉死多 AIV 进真签的 Host/Device 协议（禁 SyncAll=507015）。
 *
 * 数据依赖
 * --------
 * - HT 层间：pkFors / iTree / iLeaf 有依赖 → **层必须串行**。
 * - 一层内 auth：hp=3 → 旁路 XmssNode 共 1+2+4=7 叶，叶间独立。
 * - 叶内 35 链：可按 chain 下标跨 AIV 分片。
 *
 * Host 协议（每层 XMSS，禁 SyncAll）
 * ----------------------------------
 * meta[3] 相位：10=FORS · 11=AUTH_SHARD · 12=AUTH_REDUCE
 *   0) phase=FORS，blockDim=1：SignForsPart → σ 头；状态写入 gSig@kSignStateOff
 *   对 layer = 0 .. d-1：
 *   1) phase=AUTH_SHARD，blockDim=N：7 叶 × owned chain → gSig@kSignChainBase
 *   2) aclrtSynchronizeStream（唯一跨核屏障）
 *   3) phase=AUTH_REDUCE，blockDim=1：HashT/HashH→auth → WotsSign → 写 sx；
 *      非末层 XmssPkFromSig 更新 pkFors/iTree/iLeaf/layer/off
 *
 * GM 布局（192s，kMaxSig=49856）
 * ------------------------------
 * σ 体 [0, 17088) · chain[7][35]×32 @20000 · state@48000（pkFors|iTree|iLeaf|layer|off）
 *
 * 开关
 * ----
 * SLH_SIGN_AUTH_SHARD=1 + MULTI_INST=N → Host 环；与 SLH_XMSS_AUTH_SHARD（wots 切片）分立。
 */
#pragma once

/* 符号定义见 slh_sign_auth_shard.hpp（须在 slh_shake_keygen.hpp 之后 include）。 */
