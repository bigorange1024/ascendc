# AGENT_HANDOFF

**日期**：2026-10-30  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（本轮仅 CPU+SIM）

## ★ 现行真相

- SLH perf 主表：[`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md) · 表 9 = T_pipe。  
- **F204 三参数×三算子多核分片 SIM 全矩阵收口**：  
  KeyGen POLY+PREP@16 **2.57/3.46/4.24×**；Sign A_SHARD@16 **1.33/1.28/1.43×**；Verify A_SHARD@16 **1.29/1.39/1.47×**。  
  纪要 [`qa/2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md`](qa/2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md)。

## ★ 下一刀

1. KeyGen 最优档 **NPU** lean ΣTD + T_io（对照基线；优先 44/87）  
2. Sign/Verify A_SHARD NPU；或 F203 SampleNTT 分片草图  
3. Ascend 950 性能表另册
