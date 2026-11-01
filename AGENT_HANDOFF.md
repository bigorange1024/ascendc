# AGENT_HANDOFF

**日期**：2026-11-02  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（910B3 重测 A–E 已采齐并写回；未挂 keepalive）

## ★ 现行真相

- **性能表只认 910B3**。CANNLab 重测写回：[`qa/2026-11/2026-11-02-CANNLab-910B3重测-F203204作废清单.md`](qa/2026-11/2026-11-02-CANNLab-910B3重测-F203204作废清单.md)。  
- by-route §7（DSA shard）/ §8（KEM Â）已填；Â **不宜默认开**。  
- `_910B3` §4 Cube KeyGen 满核 ΣTD：**303.0 / 482.4 / 725.0** µs（N=20）。  
- 2026-11-01 HiDevLab 910B2 数仍仅作废对照。

## ★ 下一刀

1. 文档债：T-f205-impl-doc / T-f203-204-reuse-f205  
2. 若产品合入 DSA shard → stable：另开刀  
