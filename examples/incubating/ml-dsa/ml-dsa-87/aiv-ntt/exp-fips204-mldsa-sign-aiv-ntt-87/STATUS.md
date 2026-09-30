# STATUS — exp-fips204-mldsa-sign-aiv-ntt-87

| 项 | 值 |
|----|-----|
| customspec | [tex](exp-fips204-mldsa-sign-aiv-ntt-87-实现方案-customspec.tex) · [pdf](exp-fips204-mldsa-sign-aiv-ntt-87-实现方案-customspec.pdf) |
| 基线探针 | `ascendc-tests/probe-f204-aiv-ntt-sign-device`（Wire V2 ADOPT） |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=1` · `SIGN_NTT=aiv` · Wire V2 INTT-exit fuse |
| Host CPU | **PASS** · ACVP tg12 tcId=166 · `MULTI_INST=1` |
| SIM | **PASS** · Total tick **6572031**（探针 Wire V2 6550017 同量级）· wall≈860s |
| N-core 开关 | **仅** `MULTI_INST=N`；业务核 `SignInternal` 不因 N 改写 |

```bash
cd examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-87
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
```

更新：2026-09-30
