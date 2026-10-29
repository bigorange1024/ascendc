# STATUS — exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard

| 项 | 值 |
|----|-----|
| 参数 | ML-DSA-44 |
| 命题 | 套用 F205 V2：**单用例行分片**（PREP→SHARD→REDUCE · Host sync · 禁 SyncAll） |
| Launch | 基线 1×Full；分片 3×（1 + N + 1）· `AIV_ONLY` |
| customspec | [`exp-…-row-shard-实现方案-customspec.md`](exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard-实现方案-customspec.md) |
| SHAKE | `PermuteFast`（本实验相对原 KeyGen Chain） |

```bash
# 基线
bash run.sh -r cpu -v Ascend910B4
# 行分片 CPU / SIM
DSA_KEYGEN_ROW_SHARD=1 MULTI_INST=4 bash run.sh -r cpu -v Ascend910B4
DSA_KEYGEN_ROW_SHARD=1 MULTI_INST=4 bash run.sh -r sim -v Ascend910B4
```

更新：2026-10-29（新建实验树）
