# AGENT_HANDOFF

**日期**：2026-10-08  
**分支**：`main`  
**基线**：**`v1.0`**（见 [`docs/notes/v1.0-baseline.md`](docs/notes/v1.0-baseline.md)）  
**机时**：**不用了**

## ★ 当前真相

- KEM + ML-DSA **stable 交付齐**（CPU/SIM/NPU）；性能表：[`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) §1–§6
- **TODO 打开项仅 2 条**（[`qa/TODO.md`](qa/TODO.md)）：
  1. **T-pipeline**：单核多用例/流水（待研究，暂无思路；禁空转上机）
  2. **T-colleague-brief**：方法论文档化/讲义（待定）
- 性能表 / AscendC 查阅索引 = 长期维护，**不进 TODO**
- Decrypt hang / l18 / SHA3hp / WebViz / Cube Sign 满核 η 短期抠 → **不做**

## 下一任务

主线清理已在本地落地（待你授权再 push）：`add_custom`→`examples/`；停推 `graph-tests/`、`examples/{history,frozen}`、`ascendc-tests/{history,frozen}`；`ascendc-tests/` 本层**仅留 SHA3/SLH**；incubating 保留 Ops12/DSA，`ml-kem-1024` 下 6 个残留积木 `exp-*` 已迁 `examples/history/`。
