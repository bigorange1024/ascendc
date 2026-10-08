# AGENT_HANDOFF

**日期**：2026-10-08  
**分支**：`main`  
**基线**：**`v1.0`**（见 [`docs/notes/v1.0-baseline.md`](docs/notes/v1.0-baseline.md)）  
**机时**：HiDevLab **仍开着**（DSA hang×30 + SLH NPU 矩阵均已跑完）

## ★ 当前真相

- KEM + ML-DSA **stable 交付齐**（CPU/SIM/NPU）；性能表：[`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) §1–§6
- **ML-DSA NPU 连跑×30**：cube `pass=9 hang=0` · aiv `pass=9 hang=0`
- **SLH-DSA NPU**：128s/f × keygen/sign/verify **6/6 PASS**；SHAKE toys **2/2 PASS**（实验，非交付）· [`qa/2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md`](qa/2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md)
- **TODO 打开项仅 2 条**（[`qa/TODO.md`](qa/TODO.md)）：T-pipeline · T-colleague-brief

## 下一任务

纪要/脚本本地 ahead（未 push）。机时是否还要用请用户说「不用了」再收。
