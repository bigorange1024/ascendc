# STATUS — exp-fips204-mldsa-sign-aiv-ntt-87

| 项 | 值 |
|----|-----|
| customspec | [tex](exp-fips204-mldsa-sign-aiv-ntt-87-实现方案-customspec.tex) · [pdf](exp-fips204-mldsa-sign-aiv-ntt-87-实现方案-customspec.pdf) |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` · 核内 `RUN_ITERS` |
| 默认 | `MULTI_INST=1` · `RUN_ITERS=1` · `SIGN_NTT=aiv` |
| 正确性 | `RUN_ITERS=1` · ACVP golden |
| 吞吐 | `RUN_ITERS=1000` · ops/s=`(N×R)/(ΣTD×1e-6)`（与 44/65 incubating 同口径） |
| Host CPU（历史） | PASS · ACVP tg12 tc166 · `MULTI_INST=1` |
| SIM（历史） | tick **6572031** |
| NPU（历史 mi=1/40） | ΣTD ≈ 3118 / 3140 µs（`RUN_ITERS=1`） |

```bash
cd examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-87
MULTI_INST=1 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=1 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
MULTI_INST=40 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
```

更新：2026-10-01（加 `RUN_ITERS`）
