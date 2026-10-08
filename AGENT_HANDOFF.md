# AGENT_HANDOFF

**日期**：2026-10-08  
**分支**：`main`  
**机时**：本次上机已用完（HiDevLab `hidevlab-npu` · stamp `mldsa_stable_cube_fullchip_20261008T005836Z`）

## ★ 当前真相

- **ML-DSA cube-ntt stable 晋级 + NPU 复采完成**：44/65/87 × KeyGen/Sign/Verify = 9 树
  - 路径：`examples/stable/ml-dsa/ml-dsa-{ps}/cube-ntt/stable-fips204-mldsa-{op}-cube-ntt-{ps}/`
  - CPU+SIM 矩阵 **24/24 PASS**（含 Verify reject）· stamp `mldsa_cube_stable_cpu_sim_20261007T190916Z`
  - NPU 单核+满核 N=20 lean ΣTD **18/18 PASS** · stamp `mldsa_stable_cube_fullchip_20261008T005836Z` · [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) **§5.1a**
  - 采集脚本：`scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh`
  - 计划：[`docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md`](docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md)
- **examples/ 顶层**：stable AIV + stable Cube + incubating AIV/Cube 均已有正确性 + NPU 数字
- NPU 满核数字：AIV §5/§5.2 · Cube **§5.1a（stable 主表）** / §5.1（incubating 旁证）· 单实例 §6

## 下一任务

待用户新命题。
