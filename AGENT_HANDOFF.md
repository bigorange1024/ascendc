# AGENT_HANDOFF

**日期**：2026-11-03  
**分支 / 封版**：**`main`** · annotated tag **`v2.0`**（见 [`docs/notes/v2.0-baseline.md`](docs/notes/v2.0-baseline.md)）；`v1.0` 不改写。  
**机时**：950PR / 910B3 **均可关机**（无 keepalive）。

## ★ 编程收口（v2.0）

- v1.0：KEM+DSA stable 端到端。  
- v2.0 增补：F205 stable · DSA `aiv-ntt-shard` → by-route **§7** · Ascend 950 批处理矩阵（正确性 36/36 · suite-all 144/144 · 注释/format · RegTensor VF）。  
- 已关：**T-pipeline**（不再做）· **T-mldsa-stable-shard-dirs**（不补 CPU/SIM）· **T-950pr-batch-annotate**。  
- **隔离**：950 ↔ 910 **勿混**；950 数 **禁止**填 by-route。

## ★ 下一刀 = 文档主线（`qa/TODO.md`）

| 优先级 | ID | 状态 |
|--------|-----|------|
| P1 | **T-colleague-brief** | 待定（做时连带 **T-f205-impl-doc**） |
| P2 | **T-f205-impl-doc** / **T-f203-204-reuse-f205** | 文档债 |

**暂缓 / 空**；无编程待拍板行。
