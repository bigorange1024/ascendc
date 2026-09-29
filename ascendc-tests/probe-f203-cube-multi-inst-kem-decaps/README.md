# probe-f203-cube-multi-inst-kem-decaps

**T23** · ML-KEM-1024 KEM Decaps · **cube-ntt** · 每 **AIC** 一份完整算子实例。

| 项 | 值 |
|----|-----|
| 模型 | `blockDim=N`（AIC 数）+ `GetBlockIdx()` 步进 |
| 满卡 | 910B3 量级 `MULTI_INST≤20` |
| I/O | packed `dk_kem`(3168×N) / `c`(1568×N) → `K`(32×N) |
| 内并行 | 每 AIC 仍 1 Cube + 2 AIV 协作**该份**实例 |

```bash
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
MULTI_INST=20 bash run.sh -r npu -v Ascend910B3
```
