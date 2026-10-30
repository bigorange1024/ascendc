# AGENT_HANDOFF

**日期**：2026-10-30  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**待用户安排**（上机脚本与 `[T_io]` 已就绪）

## ★ 现行真相

- SLH perf 主表：[`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md) · 表 9 = T_pipe。  
- **F204 多核单用例**：SIM 全矩阵收口 + **可行性成立**（KeyGen 强；Sign/Verify 中等）。  
  纪要 [`qa/2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md`](qa/2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md)。  
- **NPU 上机就绪**：[`qa/2026-10/2026-10-30-FIPS204-多核单用例-NPU上机就绪.md`](qa/2026-10/2026-10-30-FIPS204-多核单用例-NPU上机就绪.md)  
  - 入口：`bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard`  
  - 或：`bash scripts/hidevlab/mldsa_shard_single_inst_npu.sh`

## ★ 下一刀

1. **用户安排 NPU**：跑 `dsa-shard`（优先 KeyGen 44/87 T_io）  
2. 写回 NPU 倍率；决定是否合入 stable  
3. F203 SampleNTT 分片草图 / Ascend 950 另册
