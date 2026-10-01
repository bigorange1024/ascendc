# STATUS — exp-fips204-mldsa-verify-aiv-ntt-65

| 项 | 值 |
|----|-----|
| 参数 | ML-DSA-65 |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` · 核内 `RUN_ITERS` |
| 正确性 | `RUN_ITERS=1` · ACVP golden；**liboqs RT** CPU 绿（N=1×3 + MI=2，2026-10-01） |
| 吞吐 | `RUN_ITERS=1000` · 1 launch × R；满核 `MULTI_INST=40` |
| NPU liboqs RT | **待**（机不可用）；入口见门禁 |
| registry | [`fips204-mldsa65-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa65-aiv-ntt-baseline-registry.md) |
| 门禁 | [`fips204-mldsa-incubating-liboqs-promotion-gate.md`](../../../../../../docs/specs/fips204-mldsa-incubating-liboqs-promotion-gate.md) |

```bash
MULTI_INST=1 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4
MLDSA_PARAM=65 CPU_TRIALS=1 SIM_TRIALS=0 bash ../../../../../../scripts/incubating_mldsa_liboqs_roundtrip.sh
MULTI_INST=1 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
MULTI_INST=40 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
```

更新：2026-10-01（liboqs CPU 闭环；加压不做）
