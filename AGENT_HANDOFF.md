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

主线清理已 push（`207c6ef4`）。下一刀：**ML-DSA NPU 连跑×30 抗卡死**（尤其 cube）——脚本 [`scripts/hidevlab/mldsa_npu_hang_stress.sh`](scripts/hidevlab/mldsa_npu_hang_stress.sh) 已备；**等你开机贴 READY** 再上机。