# AGENT_HANDOFF

**日期**：2026-10-28  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（无强制上机；Cube KeyGen N20 ΣTD lean 可选补采）

## ★ 现行真相

- **ML-KEM / ML-DSA 算子性能主口径 = ΣTD**（§3–§6 已回归）；**T_io 全部保留**旁注/TSV。说明见 `qa/pqc_operators_perf.md` 专条 + [`qa/2026-10/2026-10-28-ML-KEM算子性能口径回归ΣTD.md`](qa/2026-10/2026-10-28-ML-KEM算子性能口径回归ΣTD.md) · [`qa/2026-10/2026-10-28-ML-DSA算子性能口径回归ΣTD.md`](qa/2026-10/2026-10-28-ML-DSA算子性能口径回归ΣTD.md)。
- **SLH 仍 Host `T_io`**（多 launch）。
- Cube KeyGen MULTI_INST 正确性已绿（CBD 修）；N=20 ΣTD 标 †（09-29 lean，待补）。

## ★ 下一刀

1. （可选）有卡时补 Cube KeyGen N=20 lean ΣTD，去掉 †  
2. 无其它强制上机任务
