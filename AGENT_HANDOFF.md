# AGENT_HANDOFF

**日期**：2026-10-06  
**分支**：`main`（push 后与 `origin/main` 同步）  
**机时**：**不用了**

## ★ 当前真相

- **cube-ntt incubating 三参数组全齐**（44 / 65 / 87 · KeyGen+Sign+Verify · CPU+SIM）
- CT 均 **Stop**；禁 stable / 禁 NPU 门禁
- **无现行 Write 刀**（待用户新命题：如 NPU / stable 晋级）
- 性能：`qa/active_metrics_summary.md` **A3b** 单表对照 aiv / cube Write / Δ tick / Δ% / cube 探针

## 87 证据

| 算子 | SIM tick |
|------|----------|
| KeyGen | **4797697** |
| Sign | **5019356** |
| Verify | accept **3547194** / reject **3485506** |

`/opt/cursor/artifacts/cube_*87_incubating_*.log`
