# AGENT_HANDOFF

**日期**：2026-10-08  
**分支**：`main`  
**机时**：本次上机已用完（HiDevLab `hidevlab-npu` · stamp `mldsa_stable_cube_fullchip_20261008T005836Z`）

## ★ 当前真相

- **ML-DSA cube-ntt stable 晋级 + NPU 复采完成**：44/65/87 × KeyGen/Sign/Verify = 9 树
  - 路径：`examples/stable/ml-dsa/ml-dsa-{ps}/cube-ntt/stable-fips204-mldsa-{op}-cube-ntt-{ps}/`
  - CPU+SIM **24/24** · NPU N=1/20 lean **18/18**
- **性能表（只看 stable）**：[`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md)
  - §5 真机单实例（AIV vs Cube）· §6 真机满核（AIV+Cube 同表，与 KEM §3/§4 同构）
  - incubating 数字已从表中撤出（原始 artifacts 仍保留）

## 下一任务

待用户新命题。
