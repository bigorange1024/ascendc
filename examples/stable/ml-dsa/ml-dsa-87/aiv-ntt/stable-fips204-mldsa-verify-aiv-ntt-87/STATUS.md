# STATUS — stable-fips204-mldsa-verify-aiv-ntt-87

| 项 | 值 |
|----|-----|
| 晋级 | 2026-09-30 · 自 incubating `exp-fips204-mldsa-verify-aiv-ntt-87` **复制** |
| customspec | 本目录 `*-customspec.tex/.pdf` |
| baseline-registry | [`docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md) |
| Launch | 1 · `AIV_ONLY` · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=1`（单核单用例）；满核 `MULTI_INST≤40` / `--aiv N` · `VERIFY_EXP=baseline`（E2） |
| incubating 证据 | CPU+SIM PASS（exp STATUS；SIM tick ≈5171292 accept） |
| stable CPU | **PASS** · `MULTI_INST=1` 与 **`MULTI_INST=2`** · Ascend910B4 · accept |
| NPU | 待上机：`MULTI_INST=1` 与满核（≤40）各测 |

## 命令

```bash
cd examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-verify-aiv-ntt-87
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
# 上机
MULTI_INST=1 bash run.sh -r npu -v Ascend910B3
MULTI_INST=40 bash run.sh -r npu -v Ascend910B3
```

更新：2026-09-30
