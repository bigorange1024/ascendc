# STATUS — exp-fips204-mldsa-keygen-aiv-ntt-87

| 项 | 值 |
|----|-----|
| customspec | [tex](exp-fips204-mldsa-keygen-aiv-ntt-87-实现方案-customspec.tex) · [pdf](exp-fips204-mldsa-keygen-aiv-ntt-87-实现方案-customspec.pdf) |
| 基线探针 | `ascendc-tests/probe-f204-aiv-ntt-keygen-device`（只读；已 vendor） |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=1` · `KEYGEN_MEM=gm` · Gather Wire V1 |
| Host CPU | **PASS** · ACVP tc0 · `MULTI_INST=1` 与 **`MULTI_INST=2`** |
| SIM | **PASS** · Total tick **4413478**（≈探针 Wire V1 4406339）· wall ≈744s |
| N-core 开关 | **仅** `MULTI_INST=N bash run.sh …`；**不改** AscendC 业务核 |

## 命令

```bash
cd examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-87
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4   # 配置即双 AIV，无需改码
SIM_DIRECT=1 MULTI_INST=1 bash run.sh -r sim -v Ascend910B4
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

