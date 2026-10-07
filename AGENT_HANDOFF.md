# AGENT_HANDOFF

**日期**：2026-10-06  
**分支**：`main`（与 `origin/main` 同步）  
**机时**：**不用了**

## ★ 当前真相

- **cube-ntt incubating 三参数组全齐**（44 / 65 / 87 · KeyGen+Sign+Verify · CPU+SIM）
- CT 均 **Stop**；禁 stable / 禁 NPU 门禁
- **无现行 Write 刀**（待用户新命题：如 NPU / stable 晋级）
- **性能表**：现行唯一 [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md)；旧全量台账在 [`docs/history/notes/qa-active-metrics-summary-2026-10.md`](docs/history/notes/qa-active-metrics-summary-2026-10.md)
- **TODO**：已刷；待定/待开工项（T2a/T3/T4/T12/T10/T13* 等）用户确认 **不做**

## 87 证据

| 算子 | SIM tick |
|------|----------|
| KeyGen | **4797697** |
| Sign | **5019356** |
| Verify | accept **3547194** / reject **3485506** |

`/opt/cursor/artifacts/cube_*87_incubating_*.log`
