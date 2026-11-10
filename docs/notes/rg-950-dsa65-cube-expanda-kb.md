# ML-DSA-65 · Cube 双 AIV ExpandA · KB

**刷新**：2026-11-11  
**状态**：刀序 **B00→P01→B00d→H1 DONE** · **verdict=P3-S** · 停等 Director（FEEDBACK / 是否 H2·44·87）  
**机**：hidevlab-npu · Ascend950PR_9599 · CANN 9.1.0 · **NPU-only**（禁 CPU twin / SIM，用户令）

| 刀 | 结果 |
|----|------|
| C-S65-A-B00 | Host-Â ΣTD median **1606.83 µs**；VERIFY PASS；noisy 0.12% |
| C-S65-A-P01 | **PASS_PRE_GATE**；S_aiv=**44.95%**；S_cube_lo=**23.00%**；brick=959.983 µs |
| C-S65-A-B00d | **GO_H1**（NPU-only）；b00r=**1606.107**；deva=**2375.273**；delta=**769.166 µs**；S_dev=**32.38%**；H1_ceiling=**16.19%**；Â 对拍 PASS；kappa=1 |
| C-S65-A-H1 | **P3-S**；h1_median=**2009.291 µs**；e2e vs B00d=**+15.41%**；brick_reduction=**47.67%**（eff 0.953）；VERIFY PASS；Â 30720B 对拍 PASS；kappa=1 |

## H1 要点

- **载体**：`stable-fips204-mldsa-sign-cube-ntt-65` · flags `S65_DEV_EXPANDA=1` + `S65_EXPANDA_DUAL_AIV=1`
- **行分片**：AIV0 `rows[0,3)` / AIV1 `rows[3,6)` · 各 15 poly · **+1 SyncAll**（拒采环外）
- **对照基线**：**B00d 设备单 AIV**（唯一合法优化对照）
- **3×msprof H1**：2009.291 / 2011.099 / 2008.958 µs（noisy 0.11%）
- **用户硬约束（反复强调 · 必须遵守）**：
  1. **全部计算必须在 NPU 端到端完成**
  2. **I/O 仅算法标准输入/输出**（sk / msg / rnd → sig 等）
  3. **Â 是密钥路径中间量：严禁 Host 读入/写出 Â**（禁 `A_expand.bin` H2D 当生产路径；B00 Host-Â 只可作历史探针/份额估计，**不得**当生产默认或结案对照）
- **工程债（已修进 dual 路径）**：
  1. attempt1：unpack 后 ρ 只 flush 1 word → peer 读毒；改为整 workspace flush + 分片 Â flush
  2. attempt2：AIV1 半区全对，AIV0 末 poly coeff 254–255 仍 `0xA5`；`SignExpandARows` 标量 GM drain + SyncAll 后 lead `SignExpandAOnePoly(2,4)` 修补（**不**新增 SyncAll；时序略偏保守 ≈1/30 ExpandA）

## 证据

`docs/notes/evidence-950-cube-mc/c-s65-a-*`  
H1 主文件：`c-s65-a-h1-summary.txt` · `c-s65-a-h1-a-compare.txt` · `c-s65-a-h1-results.csv` · `c-s65-a-h1-verify-grep.txt` · `c-s65-a-h1-op_summary.csv` · `c-s65-a-h1-attempt1-blocked.txt` · `c-s65-a-h1-notes.md`

远端 run 目录：`ascend950-tests/probe-stable-ops-950/runs/c-s65-a-h1-20261110T/`

## 停点

- **不**进 H2 / 44 / 87，除非 Director 复批  
- **不**擅自 commit/push 生产默认翻旗  
- 服务器当前 **无在跑任务**；可释放，待下一刀再开
