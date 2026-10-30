# AGENT_HANDOFF

**日期**：2026-10-30  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**待用户安排**（910B3 shard NPU；950 复现另申请）

## ★ 现行真相

- SLH perf 主表：[`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md) · 表 9 = T_pipe。  
- **F204 多核单用例**：SIM 全矩阵收口 + **可行性成立**（KeyGen 强；Sign/Verify 中等）。  
  纪要 [`qa/2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md`](qa/2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md)。  
- **NPU 上机就绪**：[`qa/2026-10/2026-10-30-FIPS204-多核单用例-NPU上机就绪.md`](qa/2026-10/2026-10-30-FIPS204-多核单用例-NPU上机就绪.md)  
  - 入口：`bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard`  
  - 或：`bash scripts/hidevlab/mldsa_shard_single_inst_npu.sh`
- **第三方 950 批处理原型（仅 thirdparty 归档，未迁交付）**：  
  [`thirdparty/ascend950-pqc-batch/`](thirdparty/ascend950-pqc-batch/)  
  · 原作者授权可作交付物 · 待 950 远程机复现/分析  
  · 说明：`README.md` / `ORIGIN.md` · 快照 `dist/PQC.zip`

## ★ 下一刀

1. **用户安排 NPU**：跑 `dsa-shard`（优先 KeyGen 44/87 T_io）  
2. 写回 NPU 倍率；决定是否合入 stable  
3. 950 机到位后：在 `thirdparty/ascend950-pqc-batch/Ascend-PQC` 复现；交付迁移另议