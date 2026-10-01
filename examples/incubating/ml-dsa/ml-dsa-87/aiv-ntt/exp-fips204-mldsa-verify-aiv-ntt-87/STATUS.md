# STATUS — exp-fips204-mldsa-verify-aiv-ntt-87

| 项 | 值 |
|----|-----|
| customspec | [tex](exp-fips204-mldsa-verify-aiv-ntt-87-实现方案-customspec.tex) · [pdf](exp-fips204-mldsa-verify-aiv-ntt-87-实现方案-customspec.pdf) |
| 基线探针 | `ascendc-tests/probe-f204-aiv-ntt-verify-device`（E2 fuse 默认） |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=1` · `VERIFY_NTT=aiv` · `VERIFY_EXP=baseline` |
| Host CPU | **PASS** · accept tc169 · reject tc166 · `MULTI_INST=1` 与 **`MULTI_INST=2`（accept）** |
| SIM | **PASS** · accept tick **5171292**（探针 E2 5061929 同量级）· wall≈762s · `VERIFY_EXP=baseline` |
| N-core 开关 | **仅** `MULTI_INST=N`；业务核 `VerifyInternal` 不因 N 改写 |

```bash
cd examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-87
VERIFY_EXP=baseline MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
VERIFY_TC=reject VERIFY_EXP=baseline bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 VERIFY_EXP=baseline bash run.sh -r cpu -v Ascend910B4
```

更新：2026-09-30

## 吞吐（2026-10-01）

| 项 | 值 |
|----|-----|
| Launch | **1** · `blockDim=MULTI_INST` · 核内 `RUN_ITERS` |
| 正确性 | `RUN_ITERS=1` |
| 吞吐 | `RUN_ITERS=1000` · ops/s=`(N×R)/(ΣTD×1e-6)` |

```bash
MULTI_INST=1 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
MULTI_INST=40 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
```

