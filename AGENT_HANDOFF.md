# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `c65b4ec2`  
**机时**：**不用了**（SyncAll 开销隔离已齐）

## ★ 本轮结论（讨论入口）

用 `SLH_WOTS_PK_BARRIER` 在同算量下隔离 SyncAll vs Host 两段：

| 对照（MI=1） | ΣTD (µs) | Δ vs fused-none |
|--------------|---------:|----------------:|
| none（融合无屏障） | 1711.8 | 0 |
| **soft SyncAll** | 1813.8 | **+102** |
| **host 两段** | 1745.4 | **+34** |
| hard SyncAll | FAIL 507015 | — |

软 SyncAll @MI=5 仍挂死。**结论：不用设备 SyncAll**；签内归约继续 Host 两段（更便宜且多核可用）。

纪要：[`qa/2026-10/2026-10-20-WOTS-SyncAll相对Host两段-开销隔离-NPU.md`](qa/2026-10/2026-10-20-WOTS-SyncAll相对Host两段-开销隔离-NPU.md)

## ★ 前序（仍有效）

WOTS_PK_BATCH 全参数 NPU 默认 ON：128f −11~−15%；192f −4.2%；256f −7.1%。见全参数总结。

## ★ 可选下一刀（未开）

- auth shard → stable  
- A+B（WOTS_PK + auth shard）同机  
- `BATCH_INST` K>1 吞吐另案

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
