# AGENT_HANDOFF

**日期**：2026-11-01  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（本轮仅文档：按路线性能表）

## ★ 现行真相

- **按路线性能表（推荐入口）**：[`qa/pqc_operators_perf_by_route.md`](qa/pqc_operators_perf_by_route.md) — 8 路线各一张表；代码全保留。  
- **910B3 详细源表**：[`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md)（stable ΣTD / SLH 表 9 `T_pipe`）。  
- **DSA 分片（incubating）**：910B2 `T_pipe`@16 正收益；推荐 N=16。  
- **KEM Â 分片（incubating）**：910B2 弱/零收益 → **不宜默认开**；树保留。  
- NPU 可测缺口（910B2）已收束；余下多为文档债（T-f205-impl-doc / T-f203-204-reuse-f205）。

## ★ 下一刀

1. 文档化：F205 / F203–204 套用 F205 实现原理（仅文档债）  
2. 若产品要合入 DSA shard → stable：另开刀（本轮未迁）  
3. 950 / 910B3 重测：用户点名再开
