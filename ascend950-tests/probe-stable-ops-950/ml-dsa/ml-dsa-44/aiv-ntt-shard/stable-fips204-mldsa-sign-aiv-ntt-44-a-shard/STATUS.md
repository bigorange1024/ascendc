# STATUS — stable-fips204-mldsa-sign-aiv-ntt-44-a-shard

| 项 | 值 |
|----|-----|
| 晋级 | 2026-11-02 · `#交付#` 自 incubating `exp-fips204-mldsa-sign-aiv-ntt-44-a-shard` **复制** → `aiv-ntt-shard/stable-fips204-mldsa-sign-aiv-ntt-44-a-shard`（未改既有 `aiv-ntt/` 业务树） |
| baseline-registry | [`docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md) |
| 参数 | ML-DSA-44 |
| 模式 | Â-poly 分片（F205 V2 Host multi-launch） |
| 派生 | baseline sign-44 + KeyGen POLY_SHARD 同构 |

```bash
# 基线
bash run.sh -r cpu -v Ascend910B4
# Â 预计算 + 16 核 ExpandA
DSA_SIGN_A_SHARD=1 MULTI_INST=16 bash run.sh -r cpu -v Ascend910B4
DSA_SIGN_A_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```
