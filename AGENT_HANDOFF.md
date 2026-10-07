# AGENT_HANDOFF

**日期**：2026-10-07  
**分支**：`main`（本地未推送改动：incubating AIV PackSig 回灌 + §5.2）  
**机时**：**不用了**（incubating AIV/Cube 与 stable AIV 顶层 NPU 矩阵均已采齐）

## ★ 当前真相

- **examples/ 顶层算子 27/27 NPU 测完**
  - stable AIV §5 · N=1/40
  - incubating Cube §5.1 · N=1/20
  - incubating AIV §5.2 · N=1/40（stamp `mldsa_aiv_fullchip_20261007T174439Z` + sign87 N=1 fix）
- incubating AIV Sign：PackSig 本地+`CopyWordsToGm` 已回灌（与 stable 同修）；**未 commit/push**（用户禁擅自推送）
- 探针积木用例不在本轮交付矩阵

## 下一任务

待用户指令（是否提交推送 / cube stable 晋级 / 其它）。
