# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**要** — 开 CANNLab/HiDevLab 跑 `slhdsa_tpipe_full_matrix.sh`（采 `[T_pipe]`）

## ★ 现行真相

- **1-launch**（KEM/DSA/SLH 无 shard）：算子性能主口径 = **Task Duration（ΣTD）**；T_io 旁注。  
- **多-launch**（SLH SHARD/图）：新增 **T_pipe**（掐头去尾：首段编排→设备就绪；含中途调度；不含构图/最终 D2H）。Host 已打 `[T_pipe]`；**表 7.3 数字仍为旧 T_io，待重测后迁主栏**。  
  [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) · [`qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md`](qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md)。

## ★ 下一刀

1. **开服务器**跑 `scripts/cannlab/slhdsa_tpipe_full_matrix.sh`（324 行；`t_pipe_us` 非 NA）  
2. 用中位刷新表 7.3 分片/图列主栏 → **T_pipe**（T_io 旁列）  
3. （可选）Cube KeyGen N=20 lean ΣTD 补采
