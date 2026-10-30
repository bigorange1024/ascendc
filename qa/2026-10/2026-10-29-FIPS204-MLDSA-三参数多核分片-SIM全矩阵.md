# 2026-10-29 · FIPS204 ML-DSA 三参数组 × 三算子多核分片 · SIM 全矩阵

关键字：**ROW/POLY/PREP_SHARD** · **DSA_SIGN_A_SHARD** · **DSA_VERIFY_A_SHARD** · F205 V2 Host multi-launch · SIM tick · **4.24×**

## 范围

| 参数 | KeyGen | Sign | Verify |
|------|--------|------|--------|
| 44 | [`…-44-row-shard`](../../examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard/) | [`…-44-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-44-a-shard/) | [`…-44-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-44-a-shard/) |
| 65 | [`…-65-row-shard`](../../examples/incubating/ml-dsa/ml-dsa-65/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-65-row-shard/) | [`…-65-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-65/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-65-a-shard/) | [`…-65-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-65/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-65-a-shard/) |
| 87 | [`…-87-row-shard`](../../examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-87-row-shard/) | [`…-87-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-87-a-shard/) | [`…-87-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-87-a-shard/) |

方法：禁 SyncAll；Host 段间 sync（Prep → Â-poly SHARD(N) → Body/REDUCE）。

## CPU ACVP（9/9 树 × base+ashard 全绿）

Sign/Verify 44/65/87 · base 与 `A_SHARD=1 MULTI_INST=16` 均 ACVP **PASS**。KeyGen 65/87 row-shard 同。

## KeyGen SIM · POLY+PREP N=16

| 参数 | 基线 N=1 | POLY+PREP N=16 | 倍率 |
|------|--------:|---------------:|-----:|
| 44 | **1564851** | **609224** | **2.57×** |
| 65 | **2755167** | **795351** | **3.46×** |
| 87 | **4586317** | **1082321** | **4.24×** |

TSV：`/opt/cursor/artifacts/mldsa-kg-sim-all.tsv` · 44 详表见 [`2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md`](2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md)

## Sign SIM · A_SHARD

| 参数 | 基线 | ashard N=1 | ashard N=4 | ashard N=16 | 最优倍率 |
|------|-----:|-----------:|-----------:|------------:|--------:|
| 44 | **6583072** | 5766721 | 5129181 | **4956682** | **1.33×** |
| 65 | **4451242** | — | — | **3468154** | **1.28×** |
| 87 | **6559202** | — | — | **4592227** | **1.43×** |

## Verify SIM · A_SHARD

| 参数 | 基线 | ashard N=16 | 倍率 |
|------|-----:|------------:|-----:|
| 44 | **2088375** | **1612374** | **1.29×** |
| 65 | **3442180** | **2475604** | **1.39×** |
| 87 | **4918994** | **3353334** | **1.47×** |

TSV：`mldsa{44,65,87}-sign-sim-matrix.tsv` · `mldsa-ver-sim-all.tsv`

## 读法

1. **KeyGen 收益最大**：K×L 越大 ExpandA+PREP 越吃核；87 达 **4.24×**。  
2. **Sign/Verify Â-shard ~1.3–1.5×**：Body/Verify 主体仍串行；ACVP det Sign 常 κ=0，单核预计算仅 ~1.14×，多核 ExpandA 再抬一点。  
3. 交付候选：KeyGen 默认 `POLY+PREP N=16`；Sign/Verify 默认 `A_SHARD=1 N=16`（正确性已绿）。  
4. NPU/T_io 未采（本窗口仅 CPU+SIM）。

## TODO

`T-f203-204-reuse-f205`：F204 三参数 × 三算子 **SIM 矩阵收口**；下一刀 NPU T_io / F203 同构。
