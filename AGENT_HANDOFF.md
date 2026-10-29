# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（无强制上机；Cube KeyGen N20 ΣTD lean 可选补采）

## ★ 现行真相

- **ML-KEM / ML-DSA / SLH 1-launch** 算子性能主口径 = **Task Duration（ΣTD）**；T_io 旁注。  
- SLH：**表 7.1/7.2/8.1/8.2** 与 **表 7.3 单核列**已回滚 ΣTD，并标明 **1-launch**；**表 7.3 分片/图列仍 T_io**。  
  [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) · [`qa/2026-10/2026-10-29-SLH-1launch表回滚TaskDuration.md`](qa/2026-10/2026-10-29-SLH-1launch表回滚TaskDuration.md)。
- Cube KeyGen MULTI_INST 正确性已绿；N=20 ΣTD 标 †（09-29 lean，待补）。

## ★ 下一刀

1. （可选）有卡时补 Cube KeyGen N=20 lean ΣTD，去掉 †  
2. 无其它强制上机任务
