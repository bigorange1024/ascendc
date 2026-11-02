# ML-DSA-65 Sign_internal · incubating aiv-ntt · 吞吐 customspec

**状态**：活跃（用户 2026-10-01 授权写 incubating 吞吐用例）  
**路径**：`examples/stable/ml-dsa/ml-dsa-65/aiv-ntt-shard/stable-fips204-mldsa-sign-aiv-ntt-65-a-shard/`  
**来源**：`ascendc-tests/probe-f204-aiv-ntt-sign-device-65`（正确性已 Stop）+ MULTI_INST/RUN_ITERS

## 契约

| 变量 | 默认 | 含义 |
|------|------|------|
| `MULTI_INST` | 1 | `blockDim=N`；每 AIV 一份完整 Sign 实例 |
| `RUN_ITERS` | 1 | **一次 launch 内**每实例串行 Sign 次数 R |
| `ACVP_TC_ID` | 首向量 | 选 ACVP internal·det |

- 正确性：`RUN_ITERS=1`，rnd=0，对拍 `sig_golden`  
- 吞吐：`RUN_ITERS=1000`（建议），rnd 按实例×轮次展开；**跳过** ACVP golden  
- 指标：lean ΣTD → `op/s = (N×R) / (ΣTD×1e-6)`；`mean_µs = ΣTD/(N×R)`

## 禁令

- 不改 87 目录；不把本树当 stable  
- Host 串行 `run.sh`×R **禁止**当作吞吐
