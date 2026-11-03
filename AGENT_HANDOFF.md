# AGENT_HANDOFF

**日期**：2026-11-03  
**分支 / 封版**：**`main`** · tag **`v2.0`**（[`docs/notes/v2.0-baseline.md`](docs/notes/v2.0-baseline.md)）；`v1.0` 不改写。  
**机时**：950PR / 910B3 **均可关机**。

## ★ 编程收口（v2.0）

- v1.0：KEM+DSA stable；v2.0：+ F205 · DSA shard §7 · 950 批处理。  
- 已关：T-pipeline · T-mldsa-stable-shard-dirs · T-950pr-batch-annotate · T-colleague-brief · **T-algo-opt-docs（已拆分）**。  
- **隔离**：950 ↔ 910 **勿混**。

## ★ 文档主线（用户钉）

**停**：方法论层讲义。  
**做**：**按算法分篇**写优化方法（流程 / 优化点 / 硬件组件）。  
**FIPS205 优先级最低**。

真源：[`qa/TODO.md`](qa/TODO.md)。

## ★ 下一刀

| 优先级 | ID | 状态 |
|--------|-----|------|
| P1 | **T-f203-opt-docs** | F203/ML-KEM 优化 · **独立成篇 · 先做** |
| P1 | **T-f204-opt-docs** | F204/ML-DSA 优化 · **独立成篇** |
| P2 | **T-f203-204-reuse-f205** | 短文：F203/F204 对 F205 套路复用 |
| P3 | **T-f205-impl-doc** | F205 · **最后做** |

**暂缓 / 空**；无编程待拍板行。
