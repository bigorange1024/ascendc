# stable-fips204-mldsa-keygen-aiv-ntt-44-row-shard

ML-DSA-44 KeyGen · F205 V2 风格多核单用例分片（Host 多段 · 禁 SyncAll）。

| 开关 | 作用 |
|------|------|
| `DSA_KEYGEN_ROW_SHARD` | 按行分片（N≤4） |
| `DSA_KEYGEN_POLY_SHARD` | Â 的 16 poly 分片后再 matvec |
| `DSA_KEYGEN_PREP_SHARD` | ExpandS/NTT 多核（需配合上两者之一） |

**SIM 最优**：`POLY_SHARD=1 PREP_SHARD=1 MULTI_INST=16` → tick **609224**（基线 1564851 · **2.57×**）。

规格：[`*-实现方案-customspec.md`](stable-fips204-mldsa-keygen-aiv-ntt-44-row-shard-实现方案-customspec.md)
