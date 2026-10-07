# AGENT_HANDOFF

**日期**：2026-10-07  
**分支**：`main`  
**机时**：**不用了**

## ★ 当前真相

- **ML-DSA cube-ntt stable 晋级完成**：44/65/87 × KeyGen/Sign/Verify = 9 树
  - 路径：`examples/stable/ml-dsa/ml-dsa-{ps}/cube-ntt/stable-fips204-mldsa-{op}-cube-ntt-{ps}/`
  - CPU+SIM 矩阵 **24/24 PASS**（含 Verify reject）· stamp `mldsa_cube_stable_cpu_sim_20261007T190916Z`
  - 计划：[`docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md`](docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md)
- **examples/ 顶层**：stable AIV + stable Cube + incubating AIV/Cube 均已有正确性证据
- NPU 满核数字：AIV §5/§5.2 · Cube §5.1（incubating）；stable Cube NPU 复采待定

## 下一任务

待用户新命题（stable Cube NPU 复采 / 其它）。
