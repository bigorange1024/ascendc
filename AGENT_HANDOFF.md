# AGENT_HANDOFF

**日期**：2026-11-02  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（HiDevLab 已关；等 **910B3** READY 再开重测）

## ★ 现行真相

- **性能表只认 Ascend 910B3**（[`pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md) · [`pqc_operators_perf_by_route.md`](qa/pqc_operators_perf_by_route.md)）。  
- **2026-11-01 HiDevLab = 910B2**（主人核对）→ 当日全部 NPU µs/**不作数**；清单见 [`qa/2026-11/2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md`](qa/2026-11/2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md)。  
- by-route §7/§8 **空置待采**；代码树全保留。  
- 重测脚本已备：[`scripts/hidevlab/remeasure_f203204_shard_910b3.sh`](scripts/hidevlab/remeasure_f203204_shard_910b3.sh)（启动前校验 npu-smi 含 910B3）。  
- KEM Â 脚本默认 SOC 已改回 **Ascend910B3**。

## ★ 下一刀

1. **P0**：910B3 READY → `bash scripts/hidevlab/remeasure_f203204_shard_910b3.sh`（步 A–E）  
2. 绿后写回 by-route §7/§8 +（E）盖 `_910B3` §4 †；关 TODO **T-remeasure-910b3**  
3. 文档债：T-f205-impl-doc / T-f203-204-reuse-f205  
