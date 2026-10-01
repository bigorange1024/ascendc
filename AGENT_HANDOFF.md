# AGENT_HANDOFF

**日期**：2026-10-01  
**分支**：`main`  
**机时**：**不用了**

## ★ 当前真相

| T | 状态 | 备注 |
|---|------|------|
| incubating 44/65/87 KeyGen·Sign·Verify 吞吐 | **已落盘** | `MULTI_INST`×`RUN_ITERS`；1 launch×R |
| 公平 κ=1 对照 | 完成 | 44 tick 2598761 < 65 4465126 |

### 路径
- `examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-44/`
- `examples/incubating/ml-dsa/ml-dsa-65/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-65/`
- `examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-87/`（同口径 `RUN_ITERS`）

### 上机
```bash
MULTI_INST=1  RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
MULTI_INST=40 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
# ops/s = (N×R)/(ΣTD×1e-6)
```

### 纪律
- main only；无「提交/推送」禁 commit/push
