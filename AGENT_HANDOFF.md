# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（本轮仅 CPU+SIM；无 NPU）

## ★ 现行真相

- **1-launch**（KEM/DSA/SLH 无 shard）：主口径 = **ΣTD**；T_io 旁注。  
- **多-launch**（SLH 现行 = SHARD+预构造图）：主口径 = **T_pipe**；**表 9（§9）为最终结果**；§7/§8 CPU↔NPU。  
  [`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md)。
- **F204 KeyGen 行分片**：`exp-…-44-row-shard` · CPU+SIM ACVP PASS。  
  **SIM tick（初步优化依据）**：基线 **1564851** → N2 **1208368**（−23%）→ N4 **931441**（−40% / **1.68×**）。  
  纪要 [`qa/2026-10/2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md`](qa/2026-10/2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md)。

## ★ 下一刀

1. （可选）KeyGen 行分片 **NPU** lean ΣTD + T_io（对照基线）  
2. 更细 Â 分片 / 压 PREP（SIM 上未吃满 N 倍）  
3. F203 SampleNTT 多 AIV 分片草图（T-f203-204-reuse-f205 Q1）
