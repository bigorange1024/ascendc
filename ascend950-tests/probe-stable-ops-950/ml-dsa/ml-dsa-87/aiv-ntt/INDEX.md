# aiv-ntt — ML-DSA-87 stable

上级：[../INDEX.md](../INDEX.md)  
**baseline-registry**：[`docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md`](../../../../../docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md)  
**晋级源**：`examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-*`（保留）

| 算子 | 目录 | 单核 | 满核 |
|------|------|------|------|
| KeyGen | [stable-fips204-mldsa-keygen-aiv-ntt-87](stable-fips204-mldsa-keygen-aiv-ntt-87/) | `MULTI_INST=1` / `--aiv 1` | `MULTI_INST=40` / `--aiv 40` |
| Sign | [stable-fips204-mldsa-sign-aiv-ntt-87](stable-fips204-mldsa-sign-aiv-ntt-87/) | 同上 | 同上 |
| Verify | [stable-fips204-mldsa-verify-aiv-ntt-87](stable-fips204-mldsa-verify-aiv-ntt-87/) | 同上 | 同上 |

语义：`blockDim=N` → N 个 AIV **各跑 1 份完整用例**（非单核串行×N）。换 N **不改** AscendC 业务核。

```bash
# 单核单用例
MULTI_INST=1 bash run.sh -r npu -v Ascend910B3
# 满核每核一例（按卡 AIV 数）
MULTI_INST=40 bash run.sh -r npu -v Ascend910B3
```

更新：2026-09-30
