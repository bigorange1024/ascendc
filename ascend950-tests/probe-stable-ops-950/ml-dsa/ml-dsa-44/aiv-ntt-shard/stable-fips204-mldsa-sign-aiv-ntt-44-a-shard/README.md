# stable-fips204-mldsa-sign-aiv-ntt-44-a-shard

ML-DSA-44 Sign · Â 预计算 + 多核 ExpandA 分片（禁 SyncAll）。

| 开关 | 含义 |
|------|------|
| `DSA_SIGN_A_SHARD=1` | Prep → Â-SHARD(N) → Body；`MULTI_INST=N` 为分片核数（单槽） |

```bash
bash run.sh -r cpu -v Ascend910B4
DSA_SIGN_A_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```
