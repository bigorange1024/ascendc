# STATUS — stable-fips204-mldsa-keygen-aiv-ntt-44-row-shard

| 项 | 值 |
|----|-----|
| 晋级 | 2026-11-02 · `#交付#` 自 incubating `exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard` **复制** → `aiv-ntt-shard/stable-fips204-mldsa-keygen-aiv-ntt-44-row-shard`（未改既有 `aiv-ntt/` 业务树） |
| baseline-registry | [`docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md) |
| 参数 | ML-DSA-44 |
| 模式 | ROW / POLY / PREP 分片（F205 V2 Host 多段 · 禁 SyncAll） |
| 正确性 | CPU+SIM ACVP 全档 PASS |
| **SIM 最优** | `POLY+PREP · N=16` · tick **609224**（基线 1564851 · **−61% / 2.57×**） |

## SIM tick 摘要

| 配置 | tick | 倍率 |
|------|-----:|-----:|
| 基线 | 1564851 | 1.00× |
| ROW N=4 | 931441 | 1.68× |
| ROW+PREP N=4 | 709118 | 2.21× |
| POLY N=16 | 841160 | 1.86× |
| **POLY+PREP N=16** | **609224** | **2.57×** |

```bash
DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```

更新：2026-10-29（poly+prep SIM 收口）
