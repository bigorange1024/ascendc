# AGENT_HANDOFF

**日期**：2026-10-08  
**分支**：`main`  
**基线**：**`v1.0`**（见 [`docs/notes/v1.0-baseline.md`](docs/notes/v1.0-baseline.md)）  
**机时**：HiDevLab **仍开着**（DSA hang×30 + SLH 正确性 + **SLH lean ΣTD** 均已跑完）

## ★ 当前真相

- KEM + ML-DSA **stable 交付齐**（CPU/SIM/NPU）；性能表：[`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) §1–§6
- **ML-DSA NPU 连跑×30**：cube/aiv 各 `pass=9 hang=0`
- **SLH-DSA NPU**：正确性 **6/6** + lean ΣTD **6/6**（msprof；禁 wall_sec）· [`qa/2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md`](qa/2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md)
- **SLH 探针**：主线仅 `probe-f205-slhdsa-shake-device`（`SLH_PARAM`×`SLH_MODE`）；Host smoke 已入 `history/`
- **TODO 打开项仅 2 条**（[`qa/TODO.md`](qa/TODO.md)）：T-pipeline · T-colleague-brief

## 下一任务

纪要/脚本本地 ahead（未 push）。机时是否还要用请用户说「不用了」再收。
