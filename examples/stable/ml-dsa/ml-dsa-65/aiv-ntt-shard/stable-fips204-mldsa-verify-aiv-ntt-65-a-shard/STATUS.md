# STATUS — stable-fips204-mldsa-verify-aiv-ntt-65-a-shard

| 项 | 值 |
|----|-----|
| 晋级 | 2026-11-02 · `#交付#` 自 incubating `exp-fips204-mldsa-verify-aiv-ntt-65-a-shard` **复制** → `aiv-ntt-shard/stable-fips204-mldsa-verify-aiv-ntt-65-a-shard`（未改既有 `aiv-ntt/` 业务树） |
| baseline-registry | [`docs/specs/fips204-mldsa65-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa65-aiv-ntt-baseline-registry.md) |
| 参数 | ML-DSA-65 |
| 模式 | Â-poly 分片（F205 V2 Host multi-launch；禁 SyncAll） |
| 派生 | baseline verify-65 + Sign a-shard / KeyGen POLY_SHARD 同构 |
| 基线 Launch | `A_SHARD=0`：1 launch × `MULTI_INST` × `RUN_ITERS` |
| Â-shard | `DSA_VERIFY_A_SHARD=1`：Prep → Â-SHARD(N) → Body；slots=1；`MULTI_INST=N` 为分片核数 |
| Body matvec | runtime `useAhat=true` 读 `kWsAhat`（**不**依赖 `VERIFY_EXP_EXPANDA_PRE`） |

```bash
# 基线
bash run.sh -r cpu -v Ascend910B4
# Â 预计算 + 16 核 ExpandA
DSA_VERIFY_A_SHARD=1 MULTI_INST=16 bash run.sh -r cpu -v Ascend910B4
DSA_VERIFY_A_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```
