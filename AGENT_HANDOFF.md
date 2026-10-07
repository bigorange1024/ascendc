# AGENT_HANDOFF

**日期**：2026-10-07  
**分支**：`main`  
**机时**：**不用了**（incubating Cube 单核+满核 18/18 已采齐并写回）

## ★ 当前真相

- **incubating Cube NPU MULTI_INST**：44/65/87 × KeyGen/Sign/Verify × N=1/20 = **18/18 PASS**
  - stamp：`mldsa_inc_cube_fullchip_20261007T161352Z`
  - 脚本：`scripts/hidevlab/mldsa_incubating_cube_fullchip_taskdur.sh`
  - 性能表：**§5.1** [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md)
  - 原始：[`qa/artifacts/2026-10-07-mldsa-inc-cube-fullchip/`](qa/artifacts/2026-10-07-mldsa-inc-cube-fullchip/)
- 修复已回灌 incubating：PackSig / KeyGenPack / WriteOk 本地+DataCopy；`ASCENDC_CASE_SUPPORTS_NPU=1`；`MULTI_INST` Host/device
- 探针 Cube 满核旁证：`mldsa_cube_fullchip_20261007T142902Z` · 18/18（与 incubating 差约 1–3%）
- AIV stable 满核 §5 · 探针 lean §6 仍有效

## 满核吞吐快览（incubating Cube · N=20 · ops/s）

| ps | KeyGen | Sign | Verify |
|----|-------:|-----:|-------:|
| 44 | 20989 | 5794 | 21784 |
| 65 | 13297 | 10689 | 15384 |
| 87 | 8709 | 7640 | 12851 |

## 下一任务

待用户新命题（stable 晋级 / 其它）。
