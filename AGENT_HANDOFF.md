# AGENT_HANDOFF

**日期**：2026-10-31  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**待用户安排**（910B3 shard NPU；950 复现另申请）

## ★ 现行真相

- SLH perf 主表：[`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md) · 表 9 = T_pipe。  
- **F204 多核单用例**：SIM 全矩阵收口 + **可行性成立**（KeyGen 强；Sign/Verify 中等）。  
  纪要 [`qa/2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md`](qa/2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md)。  
- **F203 KeyGen SampleNTT 多核单用例**：SIM **1.20 / 1.40 / 1.59×**（512@4 / 768@9 / 1024@16）；可行中等。  
  纪要 [`qa/2026-10/2026-10-31-FIPS203-MLKEM-KeyGen-SampleNTT分片-SIM.md`](qa/2026-10/2026-10-31-FIPS203-MLKEM-KeyGen-SampleNTT分片-SIM.md)。  
- **NPU 上机就绪（DSA）**：`dsa-shard` / `mldsa_shard_single_inst_npu.sh`  
- **第三方 950 批处理原型（仅 thirdparty 归档）**：`thirdparty/ascend950-pqc-batch/`

## ★ 下一刀

1. **用户安排 NPU**：`dsa-shard`；可选 KEM KeyGen A_SHARD T_io  
2. 写回 NPU 倍率；决定是否合入 stable  
3. 950 机到位后复现 `ascend950-pqc-batch`；交付迁移另议
