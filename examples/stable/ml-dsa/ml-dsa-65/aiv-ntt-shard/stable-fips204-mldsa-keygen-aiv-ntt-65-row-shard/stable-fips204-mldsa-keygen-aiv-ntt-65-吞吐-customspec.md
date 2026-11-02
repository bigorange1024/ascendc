# ML-DSA-65 Keygen · incubating aiv-ntt · 吞吐 customspec

**状态**：活跃（用户 2026-10-01：KeyGen/Sign/Verify 都要跑多次）  
**路径**：`examples/stable/ml-dsa/ml-dsa-65/aiv-ntt-shard/stable-fips204-mldsa-keygen-aiv-ntt-65-row-shard/`  
**来源**：`ascendc-tests/probe-f204-aiv-ntt-keygen-device-65` + MULTI_INST/RUN_ITERS

## 契约

| 变量 | 默认 | 含义 |
|------|------|------|
| `MULTI_INST` | 1 | `blockDim=N`；每 AIV 一份完整实例 |
| `RUN_ITERS` | 1 | **一次 launch 内**每实例串行次数 R |

- 正确性：`RUN_ITERS=1`，ACVP golden  
- 吞吐：`RUN_ITERS=1000`（建议）；KeyGen seed 按 N×R 展开；Verify 同输入循环 R  
- 指标：lean ΣTD → `op/s = (N×R) / (ΣTD×1e-6)`

## 禁令

- 不改业务核算法；Host 串行 `run.sh`×R **禁止**当作吞吐
