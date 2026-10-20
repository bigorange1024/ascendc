# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip（FORS shard 进行中）  
**机时**：**要用**（FORS leaves 同层分片 NPU lean · 禁 keepalive）

## ★ 进行中 — FORS leaves 多 AIV 分片

| 项 | 状态 |
|----|------|
| 探针 | `fors_leaves_shard` · ProcessInline PRF+F |
| CPU | MI=1/5/7/33 **全绿** · corePass 全 1 |
| NPU | lean NS=1/5/7/33 上板中 |
| lean | `scripts/hidevlab/fors_leaves_shard_npu_lean.sh` |

## ★ 完成 — WOTS leaf0 多 AIV 分片

见 [`qa/2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md`](qa/2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md)。

## ★ 机时纪律

问机状态首句只能「要用 / 不用了」。测完禁 keepalive。
