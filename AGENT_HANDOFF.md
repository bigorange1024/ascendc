# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（无强制上机；Cube KeyGen N20 ΣTD lean 可选补采）

## ★ 现行真相

- **ML-KEM / ML-DSA 算子性能 = ΣTD**（§3–§6）；**T_io 保留**旁注/TSV。  
  [`qa/2026-10/2026-10-28-ML-KEM算子性能口径回归ΣTD.md`](qa/2026-10/2026-10-28-ML-KEM算子性能口径回归ΣTD.md) · [`…ML-DSA…`](qa/2026-10/2026-10-28-ML-DSA算子性能口径回归ΣTD.md)。
- **SLH 对外仍 = Host `T_io`**（两模型 + 多编排；**不可**照搬 KEM/DSA 一律 ΣTD）。  
  [`qa/2026-10/2026-10-29-SLH性能口径为何仍用T_io.md`](qa/2026-10/2026-10-29-SLH性能口径为何仍用T_io.md) · `qa/pqc_operators_perf.md` 专条。
- Cube KeyGen MULTI_INST 正确性已绿；N=20 ΣTD 标 †（09-29 lean，待补）。

## ★ 下一刀

1. （可选）有卡时补 Cube KeyGen N=20 lean ΣTD，去掉 †  
2. 无其它强制上机任务
