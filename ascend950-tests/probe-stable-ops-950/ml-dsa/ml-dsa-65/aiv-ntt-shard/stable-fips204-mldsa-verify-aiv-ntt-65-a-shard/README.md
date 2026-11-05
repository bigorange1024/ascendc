# stable-fips204-mldsa-verify-aiv-ntt-65-a-shard

ML-DSA-65 Verify · Â 预计算 + 多核 ExpandA 分片（禁 SyncAll）。

| 开关 | 含义 |
|------|------|
| `DSA_VERIFY_A_SHARD=1` | Prep → Â-SHARD(N) → Body；`MULTI_INST=N` 为分片核数（单槽） |
| `DSA_VERIFY_A_SHARD=0`（默认） | 基线 1-launch × `MULTI_INST` × `RUN_ITERS` |

```bash
bash run.sh -r cpu -v Ascend910B4
DSA_VERIFY_A_SHARD=1 MULTI_INST=16 bash run.sh -r cpu -v Ascend910B4
DSA_VERIFY_A_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```
