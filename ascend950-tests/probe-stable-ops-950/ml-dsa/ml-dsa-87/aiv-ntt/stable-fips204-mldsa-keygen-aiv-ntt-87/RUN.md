# RUN — stable-fips204-mldsa-keygen-aiv-ntt-87

**customspec**：本目录 `*-实现方案-customspec.tex/.pdf`  
**baseline-registry**：`docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md`  
**来源**：`examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-87`

## 单核 / 满核（仅改配置）

| 档 | 命令 |
|----|------|
| 单核单用例 | `MULTI_INST=1 bash run.sh -r cpu\|sim\|npu -v <SOC>` 或 `--aiv 1` |
| 满核每核一例 | `MULTI_INST=40 bash run.sh -r npu -v Ascend910B3` 或 `--aiv 40`（按卡 AIV 数） |

`blockDim=MULTI_INST`；每 AIV 一份完整 keygen；**禁止**再改 AscendC 业务核。

## 默认验收

```bash
cd examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-keygen-aiv-ntt-87
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
# SIM 耗时长；交付门禁已在 incubating 跑过，stable 默认先 CPU，SIM 按需
```
