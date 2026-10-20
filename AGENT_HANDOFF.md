# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `8c668741`+  
**机时**：**要用**（FIPS205 Sign 热路径分片/稀释 · 禁 keepalive）

## ★ 进行中 — FIPS205 实现优化（上机不停）

| 项 | 计划 |
|----|------|
| 1 | `sign_dispatch_shard`：同 launch 挂 WOTS+FORS 分片 |
| 2 | NPU lean vs `sign_dispatch` 单核 · 量热路径包加速 |
| 3 | 对照 incubating/stable Sign ΣTD · 估稀释 |
| 4 | 能接到 device 批的再接一刀；收口写 qa |

## ★ 已完成砖块

WOTS leaf0 shard η≈15.5 · FORS leaves shard η≈7.5 · P2b KILL

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
