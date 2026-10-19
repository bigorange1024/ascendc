# AGENT_HANDOFF

**日期**：2026-10-19  
**分支**：`main` · tip `e8ad25d8`+  
**机时**：**要用**（2h 窗口内连跑 P2a 收尾 / hi-N / oneshot 对照；结束后改「不用了」）

## ★ 进行中 — P2a 吞吐向哈希（跨 203/204/205）

| 项 | 状态 |
|----|------|
| KPI | 单核独立 HashF/s |
| 探针 | `bridge_oneshot_shard` |
| 修复 | WriteCorePassSlot32 · 禁 AIV_ONLY subBlock 误杀 · kMaxCores=40 |
| NPU 闸门 | MI=1/5/7 **PASS** · corePass 全 1 |
| NPU lean | stamp `p2a_oneshot_shard_npu_20261019T115717Z` · N=7 η≈4.48 · ~1.61e6 HashF/s |
| 在跑 | hi-N 20/35/40 复测 + oneshot 每核完整 batch 对照 |
| 日志 | [`qa/2026-10/2026-10-19-P2a-多AIV分片OneShot-NPU.md`](qa/2026-10/2026-10-19-P2a-多AIV分片OneShot-NPU.md) |

## ★ 下一刀 — P2b（开闸条件已满足）

单核 `L∈{2,4}` Keccak-f SoA；对照 `L×PermuteFast`。SHA2 MB 已 kill，不先验乐观。

## ★ 当日完成 — SHAKE-192/256 横切（incubating）

闸门未过不晋级 · [`qa/2026-10/2026-10-19-SLH-DSA-SHAKE-192横切实验.md`](qa/2026-10/2026-10-19-SLH-DSA-SHAKE-192横切实验.md)

## ★ 机时纪律

问机状态首句只能「要用 / 不用了」。测完禁 keepalive。
