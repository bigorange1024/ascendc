# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（T_pipe 全矩阵 324/324 已写回表 7.3 与 CPU↔NPU 表 7.4/7.5/8.3/8.4）

## ★ 现行真相

- **1-launch**（KEM/DSA/SLH 无 shard）：主口径 = **ΣTD**；T_io 旁注。  
- **多-launch**（SLH 现行 = SHARD+预构造图）：主口径 = **T_pipe**；**表 7.3 在文末 §9 作最终结果**（只留图列；旧编排仅 TSV/日志）+ 表 7.4/7.5/8.3/8.4（CPU↔NPU）已刷新。  
  [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) · [`qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md`](qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md)。

## ★ 下一刀

1. （可选）Cube KeyGen N=20 lean ΣTD 补采  
3. 无其它强制上机任务
