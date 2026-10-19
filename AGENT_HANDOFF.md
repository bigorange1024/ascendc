# AGENT_HANDOFF

**日期**：2026-10-19  
**分支**：`main` · tip `9800623a`+  
**机时**：**不用了**（P2a/P2b NPU 已收；禁 keepalive）

## ★ 完成 — P2a 多 AIV 分片（主路径）

| 项 | 状态 |
|----|------|
| 修复 | WriteCorePassSlot32 · 禁 AIV_ONLY subBlock 误杀 · kMaxCores=40 |
| NPU 闸门 | MI=1/5/7 **PASS** |
| lean 峰值 | N=7 η≈4.48 · ~1.61e6 HashF/s（共享 batch=35） |
| hi-N | 20/35/40 **PASS**（35 路满切 HashF/s≈1.61e6） |
| 满核对照 | oneshot N=40 · ~1.22e7 HashF/s（每核完整 batch，语义不同） |
| 日志 | [`qa/2026-10/2026-10-19-P2a-多AIV分片OneShot-NPU.md`](qa/2026-10/2026-10-19-P2a-多AIV分片OneShot-NPU.md) |

## ★ 完成 — P2b Keccak SoA · **KILL**

| 项 | 状态 |
|----|------|
| L=2/4 | corr 绿；vs_oneshot **0.44 / 0.36** |
| 结论 | 不加深；同 SHA2 MB |
| 日志 | [`qa/2026-10/2026-10-19-P2b-Keccak-SoA-MB.md`](qa/2026-10/2026-10-19-P2b-Keccak-SoA-MB.md) |

## ★ 下一主线（冷）

把 P2a 分片 HashF 填满手段接到 203/204 可复用边界（探针级）；不急开新机时。

## ★ 机时纪律

问机状态首句只能「要用 / 不用了」。测完禁 keepalive。
