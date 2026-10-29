# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（T_pipe 全矩阵 324/324 已写回表 7.3 与 CPU↔NPU 表 7.4/7.5/8.3/8.4）

## ★ 现行真相

- **1-launch**（KEM/DSA/SLH 无 shard）：主口径 = **ΣTD**；T_io 旁注。  
- **多-launch**（SLH SHARD/图）：主口径 = **T_pipe**；表 7.3 分片/图列 + **表 7.4/7.5/8.3/8.4（CPU↔NPU）** 已用 stamp `f205_tpipe_full_20261029T040054Z` 图 `T_pipe` 刷新（非 ΣTD 互比）。  
  [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) · [`qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md`](qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md)。

## ★ 下一刀

1. （可选）Cube KeyGen N=20 lean ΣTD 补采  
2. （可选）表 7.3 后续拆成「单核基线」与「分片/编排」两表  
3. 无其它强制上机任务
