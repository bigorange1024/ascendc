# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（T_pipe 全矩阵 324/324 已写回表 9 与 CPU↔NPU 表 7.3/7.4/8.3/8.4）

## ★ 现行真相

- **1-launch**（KEM/DSA/SLH 无 shard）：主口径 = **ΣTD**；T_io 旁注。  
- **多-launch**（SLH 现行 = SHARD+预构造图）：主口径 = **T_pipe**；**表 9（§9）为最终结果**；§7 CPU↔NPU = 表 7.3/7.4，§8 = 8.3/8.4；旧编排仅 TSV/日志。  
  [`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md) · [`qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md`](qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md)。

## ★ 下一刀

1. （可选）Cube KeyGen N=20 lean ΣTD 补采  
2. Ascend 950 性能表另册（`pqc_operators_perf_950.md`），勿与 910B3 混写  
3. 无其它强制上机任务
