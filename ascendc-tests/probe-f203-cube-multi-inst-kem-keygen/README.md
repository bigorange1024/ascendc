# probe-f203-cube-multi-inst-kem-keygen

**T23** · ML-KEM-1024 KEM KeyGen · **cube-ntt** · 每 **AIC** 一份完整算子实例。

| 项 | 值 |
|----|-----|
| 模型 | `blockDim=N`（AIC 数）+ `GetBlockIdx()` 步进 |
| 满卡 | 910B3 量级 `MULTI_INST≤20` |
| 内并行 | 每 AIC 仍 1 Cube + 2 AIV 协作**该份**实例 |
| CBD | vendor shim：P1b 固定 `blockIdx=0`（避免多 AIC 跳过 prep） |
| 契约 | [`docs/notes/ML-KEM-满卡多实例吞吐模型.md`](../../docs/notes/ML-KEM-满卡多实例吞吐模型.md) |

```bash
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
MULTI_INST=20 bash run.sh -r npu -v Ascend910B3   # 满 20 AI Core
```
