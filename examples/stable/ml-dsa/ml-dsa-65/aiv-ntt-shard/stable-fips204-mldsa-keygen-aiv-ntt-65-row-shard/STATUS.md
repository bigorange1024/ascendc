# STATUS — stable-fips204-mldsa-keygen-aiv-ntt-65-row-shard

| 项 | 值 |
|----|-----|
| 晋级 | 2026-11-02 · `#交付#` 自 incubating `exp-fips204-mldsa-keygen-aiv-ntt-65-row-shard` **复制** → `aiv-ntt-shard/stable-fips204-mldsa-keygen-aiv-ntt-65-row-shard`（未改既有 `aiv-ntt/` 业务树） |
| baseline-registry | [`docs/specs/fips204-mldsa65-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa65-aiv-ntt-baseline-registry.md) |
| 参数 | ML-DSA-65 |
| 模式 | ROW / POLY / PREP 分片（F205 V2） |
| 派生 | baseline keygen-65 + 44-shard Host 编排 |

```bash
DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```
