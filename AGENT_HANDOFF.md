# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `7441a95e`+  
**机时**：**不用了**（WOTS leaf0 分片 NPU 已收；禁 keepalive）

## ★ 完成 — WOTS leaf0 多 AIV 分片（P2a→业务）

| 项 | 状态 |
|----|------|
| 探针 | `wots_leaf0_shard` · ProcessInline |
| NPU | MI=1/5/7/35 **全绿** · stamp `…T030106Z` |
| 峰值 | N=35 η≈**15.5** · leaf0/s≈**8.8k** · ~HashF/s≈**4.94e6** |
| 日志 | [`qa/2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md`](qa/2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md) |

## ★ 仍有效 — P2a Bridge / P2b KILL

见 2026-10-19 qa；P2b SoA 不重开。

## ★ 下一主线（冷）

FORS 同层分片或 203/204 独立批摸底；端到端 Sign 稀释后置。

## ★ 机时纪律

问机状态首句只能「要用 / 不用了」。测完禁 keepalive。
