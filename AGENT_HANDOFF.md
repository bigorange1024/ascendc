# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（本轮仅 CPU+SIM）

## ★ 现行真相

- SLH perf 主表：[`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md) · 表 9 = T_pipe。  
- **F204 KeyGen 多核分片 SIM 收口**（`exp-…-44-row-shard`）：  
  基线 **1564851** → 最优 **POLY+PREP N=16 · 609224（−61% / 2.57×）**。  
  纪要 [`qa/2026-10/2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md`](qa/2026-10/2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md)。

## ★ 下一刀

1. KeyGen 最优档 **NPU** lean ΣTD + T_io（对照基线）  
2. Sign ExpandA/Mask 同构；或 F203 SampleNTT 分片草图  
3. Ascend 950 性能表另册
