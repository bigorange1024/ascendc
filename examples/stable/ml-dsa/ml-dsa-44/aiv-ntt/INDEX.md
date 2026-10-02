# aiv-ntt — ML-DSA-44 stable

上级：[../INDEX.md](../INDEX.md)  
**baseline-registry**：[`docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md`](../../../../../docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md)  
**晋级计划**：[`docs/notes/F204-ML-DSA-44-65-stable晋级计划.md`](../../../../../docs/notes/F204-ML-DSA-44-65-stable晋级计划.md)  
**晋级源**：`examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-*`（保留）

| 算子 | 目录 | 单核 | 满核 |
|------|------|------|------|
| KeyGen | [stable-fips204-mldsa-keygen-aiv-ntt-44](stable-fips204-mldsa-keygen-aiv-ntt-44/) | `MULTI_INST=1` | `MULTI_INST=40` |
| Sign | [stable-fips204-mldsa-sign-aiv-ntt-44](stable-fips204-mldsa-sign-aiv-ntt-44/) | 同上 | 同上 |
| Verify | [stable-fips204-mldsa-verify-aiv-ntt-44](stable-fips204-mldsa-verify-aiv-ntt-44/) | 同上 | 同上 |

写出审计（2026-10-02）：KeyGen pk/sk Local+DataCopy ✓；Verify WriteOk+stride ✓；Sign PackSig 标量写保留（另立命题）。

```bash
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
```

更新：2026-10-02
