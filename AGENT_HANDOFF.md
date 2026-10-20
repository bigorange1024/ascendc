# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `2d04db0b`+  
**机时**：**不用了**（FIPS205 热路径分片/稀释已收；禁 keepalive）

## ★ 完成 — FIPS205 Sign 热路径稀释（本轮收口）

| 项 | 状态 |
|----|------|
| 探针 | `sign_dispatch_shard`（WOTS+FORS 同 launch） |
| NPU | MI=1/5/7/35 **全绿** · η@35≈**18.1** |
| 稀释 | 单核包 ≈ **0.5%** 整签 ΣTD → **不能**靠这一包抬 Sign |
| Sign 基线 | N1K1 ΣTD=**407195** µs · tip 同机刷新 |
| 日志 | [`qa/2026-10/2026-10-20-FIPS205-Sign热路径分片稀释.md`](qa/2026-10/2026-10-20-FIPS205-Sign热路径分片稀释.md) |

## ★ 完成 — 砖块分片

| 砖 | 峰值 |
|----|------|
| WOTS leaf0 shard | N=35 η≈15.5 |
| FORS leaves shard | N=33 η≈7.54 |
| P2a Bridge / P2b | Bridge 绿 · **P2b KILL** |

## ★ 下一主线（冷）

1. **吞吐**：继续吃 `MULTI_INST×BATCH_INST`（已 ~100+ sig/s）  
2. **单签延迟**：device 内 WotsSign/Xmss 叶 **SyncAll 多 AIV**（另开；估 ~9% 上界）  
3. 203/204 同类独立批摸底（可选）

## ★ 机时纪律

问机状态首句只能「要用 / 不用了」。测完禁 keepalive。
