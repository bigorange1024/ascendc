# AGENT_HANDOFF

**日期**：2026-10-29  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（无强制上机；Cube KeyGen N20 ΣTD lean 可选补采）

## ★ 现行真相

- **ML-KEM / ML-DSA 算子性能 = ΣTD**（§3–§6）；T_io 保留旁注。  
- **SLH 按实现分口径**（S0–S6）：无 shard · 1-launch → 算子本体可用 **ΣTD**；SHARD/多编排/图 → **必须 T_io**。  
- **SLH 表编号**：§7 **表 7.1–7.5**、§8 **表 8.1–8.4**（已废除 A/B/C.0 混称）。发布主栏 T_io 仍为 7.1/7.2/7.3 与 8.1/8.2。  
  [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) · [`qa/2026-10/2026-10-29-SLH性能口径为何仍用T_io.md`](qa/2026-10/2026-10-29-SLH性能口径为何仍用T_io.md)。
- Cube KeyGen MULTI_INST 正确性已绿；N=20 ΣTD 标 †（09-29 lean，待补）。

## ★ 下一刀

1. （可选）有卡时补 Cube KeyGen N=20 lean ΣTD，去掉 †  
2. 无其它强制上机任务
