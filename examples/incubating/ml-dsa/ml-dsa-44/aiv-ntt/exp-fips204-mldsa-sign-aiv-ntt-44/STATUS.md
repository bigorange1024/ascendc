# STATUS — exp-fips204-mldsa-sign-aiv-ntt-44

| 项 | 值 |
|----|-----|
| 参数 | ML-DSA-44 |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` · 核内 `RUN_ITERS` |
| 正确性 | `RUN_ITERS=1` · ACVP golden |
| 吞吐 | `RUN_ITERS=1000` · 1 launch × R；满核 `MULTI_INST=40` |
| 来源探针 | `probe-f204-aiv-ntt-sign-device-44` |

```bash
bash run.sh -r cpu -v Ascend910B4
MULTI_INST=1 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
MULTI_INST=40 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
```

更新：2026-10-01
