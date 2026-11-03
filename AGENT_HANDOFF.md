# AGENT_HANDOFF

**日期**：2026-11-03  
**分支 / 封版**：**`main`** · tag **`v2.0`**（[`docs/notes/v2.0-baseline.md`](docs/notes/v2.0-baseline.md)）；`v1.0` 不改写。  
**机时**：950PR / 910B3 **均可关机**。

## ★ 编程收口（v2.0）

- v1.0：KEM+DSA stable 端到端。  
- v2.0：+ F205 stable · DSA `aiv-ntt-shard` §7 · Ascend 950 批处理矩阵。  
- 已关：T-pipeline · T-mldsa-stable-shard-dirs · T-950pr-batch-annotate · **T-colleague-brief（方法论讲义停）**。  
- **隔离**：950 ↔ 910 **勿混**。

## ★ 文档改轨（用户钉 · 2026-11-03）

**停**：AI 方法论层新稿 / 同事向简化讲义（大版草案已有；skills 化后难单独衡量方法论价值）。  
**做**：**算法实现与优化**文档——计算流程、优化点、硬件组件调用（AIV/AIC/Cube、UB、`RegTensor`、分片、批处理等）。

真源：[`qa/TODO.md`](qa/TODO.md)。

## ★ 下一刀

| 优先级 | ID | 状态 |
|--------|-----|------|
| P1 | **T-algo-opt-docs** | 打开 · 现行文档主线 |
| P2 | **T-f205-impl-doc** | 实现/优化切片（挂主线） |
| P2 | **T-f203-204-reuse-f205** | 工程复用说明切片（挂主线） |

**暂缓 / 空**；无编程待拍板行。
