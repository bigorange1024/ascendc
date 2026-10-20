/**
 * @file slh_sign_auth_shard_design.hpp
 * @brief Sign HT auth 多 AIV 分片 · 设计契约（实现中；禁设备 SyncAll）。
 *
 * 背景
 * ----
 * 探针 `wots_xmss_auth_shard`：154×leaf0 分片 N=35 → ΣTD≈14 ms（占旧整签 ~65%）。
 * 单 AIV `SLH_WOTS_PK_BATCH` 已接线：整签 407218→346208 µs（−15%）。
 * 本文件钉死多 AIV 进真签的 Host/Device 协议，避免再踩 SyncAll=507015。
 *
 * 数据依赖
 * --------
 * - HT 层间：pkFors / iTree / iLeaf 有依赖 → **层必须串行**。
 * - 一层内 auth：hp=3 → 旁路 XmssNode 共 1+2+4=7 叶，叶间独立。
 * - 叶内 35 链：可按 chain 下标跨 AIV 分片（对齐 `wots_leaf0_shard_pk`）。
 *
 * Host 协议（每层 XMSS，禁 SyncAll）
 * ----------------------------------
 * 对 layer = 0 .. d-1：
 *   1) phase=SHARD，blockDim=N：各核写本层 7 叶 × 分到的 chain 终值 → GM 槽
 *      （布局扩展：tiling | pass[40]×32 | chain[7][35]×32）
 *   2) aclrtSynchronizeStream（唯一跨核屏障）
 *   3) phase=REDUCE，blockDim=1：core0 读槽 → HashT 成叶 → HashH 拼 auth
 *      → WotsSign →（非末层）XmssPkFromSig 更新 pkFors/iTree/iLeaf
 * FORS 头仍可走现有单 launch（或后续再切）。
 *
 * 预期算术（叠在 WOTS_PK_BATCH=ON 基线 346 ms 上）
 * ------------------------------------------------
 * 旧 auth 大头 ~263 ms；批后假设仍占大部增益来源。
 * 若 7×22 叶 WOTS 达到探针 η≈19：auth 段 → ~14 ms 量级 →
 * 整签约 346 − (auth_after_batch) + 14 可再逼近探针「约 −60% vs 旧 407」上界。
 * Host 44 次 launch 税需实测；若税过大再合并「每层一 shard」为「跨层批 shard」。
 *
 * 开关（拟定）
 * ------------
 * SLH_SIGN_AUTH_SHARD=1 + MULTI_INST=N>1 → 走上述 Host 环；
 * N=1 回退标量/批 XmssNode（现路径）。
 *
 * 本头暂无符号定义；实现落主路径时再补 phase 常量与 GM 布局。
 */
#pragma once
