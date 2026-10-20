# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `366fdb02`+  
**机时**：**不用了**（FORS leaves 分片 NPU 已收；禁 keepalive）

## ★ 完成 — FORS leaves 多 AIV 分片

| 项 | 状态 |
|----|------|
| 探针 | `fors_leaves_shard` · ProcessInline PRF+F |
| CPU | MI=1/5/7/33 **全绿** |
| NPU | MI=1/5/7/33 **全绿** · stamp `…T034843Z` |
| 峰值 | N=33 η≈**7.54** · fors_batch/s≈**35.8k** · ~HashF/s≈**2.36e6** |
| 日志 | [`qa/2026-10/2026-10-20-FORS-leaves-分片多AIV-NPU.md`](qa/2026-10/2026-10-20-FORS-leaves-分片多AIV-NPU.md) |

## ★ 完成 — WOTS leaf0 多 AIV 分片

| 项 | 状态 |
|----|------|
| 探针 | `wots_leaf0_shard` · ProcessInline |
| NPU | MI=1/5/7/35 **全绿** · 峰值 η≈15.5 · leaf0/s≈8.8k |
| 日志 | [`qa/2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md`](qa/2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md) |

## ★ 仍有效 — P2a Bridge / P2b KILL

见 2026-10-19 qa；P2b SoA 不重开。

## ★ 下一主线（冷）

203/204 独立批摸底；端到端 Sign 稀释后置。

## ★ 机时纪律

问机状态首句只能「要用 / 不用了」。测完禁 keepalive。
