# AGENT_HANDOFF

**日期**：2026-10-08  
**分支**：`main`  
**基线**：**`v1.0`**（见 [`docs/notes/v1.0-baseline.md`](docs/notes/v1.0-baseline.md)）  
**机时**：HiDevLab **仍开着**（cube×30 已跑完）

## ★ 当前真相

- KEM + ML-DSA **stable 交付齐**（CPU/SIM/NPU）；性能表：[`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) §1–§6
- **ML-DSA cube NPU 连跑×30**：`pass=9 fail=0 hang=0`（`mldsa_npu_hang_20261008T074700Z`）
- **TODO 打开项仅 2 条**（[`qa/TODO.md`](qa/TODO.md)）：T-pipeline · T-colleague-brief
- Decrypt hang / l18 / SHA3hp / WebViz / Cube Sign 满核 η 短期抠 → **不做**

## 下一任务

aiv-ntt ×30 连跑未做（同脚本 `ROUTES=aiv`）。本地 ahead：`b00b8d7b` + `177fafea`（脚本+纪要，未 push）。
