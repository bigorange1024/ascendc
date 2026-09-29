# probe-f203-aiv-multi-inst-kem-decaps-k2

**T23** · ML-KEM-512 KEM Decaps · **aiv-ntt** · 每 AIV 一份完整算子实例。

| 项 | 值 |
|----|-----|
| 模型 | `blockDim=N` + `GetBlockIdx()` 步进；**并行 N 实例** |
| 非目标 | 单核串行 ×N；改 stable 默认 `blockDim=1` |
| 满卡 | 910B3 量级 `MULTI_INST≤40` |
| 契约 | [`docs/notes/ML-KEM-满卡多实例吞吐模型.md`](../../docs/notes/ML-KEM-满卡多实例吞吐模型.md) |
| 源 | stable aiv-ntt Decaps（512）；本探针不晋级 stable |

```bash
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
# 有卡：
MULTI_INST=40 bash run.sh -r npu -v Ascend910B3
```

`cube-ntt` 满卡另案；本探针只锁 **AIV_ONLY** 形状。
