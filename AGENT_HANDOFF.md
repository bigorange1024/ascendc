# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `06d3dc25`+  
**机时**：**要用**（FIPS205 HT 多层 WOTS 分片 · 禁 keepalive）

## ★ 进行中 — HT d=22 WOTS 量级分片

| 项 | 计划 |
|----|------|
| 探针 | `wots_ht_d` / `wots_ht_d_shard`（d=22×leaf0 等价计算） |
| 目的 | 估「整签里可切 WOTS 大头」占比与多核 η |
| 对照 | Sign N1K1 ΣTD≈407195 µs |

## ★ 已收

sign_dispatch 包 ≈0.5% Sign；砖块分片绿。

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
