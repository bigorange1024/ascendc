# aiv-ntt-shard — ML-DSA-44 stable（多核单用例）

上级：[../INDEX.md](../INDEX.md)  
**布局决策**：[`qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md`](../../../../../qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md)  
**baseline-registry**：[`docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md`](../../../../../docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md)  
**晋级源（保留）**：`examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-*-{row,a}-shard/`  
**非目标**：不改并列 [`../aiv-ntt/`](../aiv-ntt/INDEX.md) / [`../cube-ntt/`](../cube-ntt/INDEX.md) 业务树；不走 SLH 同目录双模。

| 算子 | 目录 | 分片 |
|------|------|------|
| KeyGen | [stable-fips204-mldsa-keygen-aiv-ntt-44-row-shard](stable-fips204-mldsa-keygen-aiv-ntt-44-row-shard/) | ROW / POLY / PREP |
| Sign | [stable-fips204-mldsa-sign-aiv-ntt-44-a-shard](stable-fips204-mldsa-sign-aiv-ntt-44-a-shard/) | Â-poly |
| Verify | [stable-fips204-mldsa-verify-aiv-ntt-44-a-shard](stable-fips204-mldsa-verify-aiv-ntt-44-a-shard/) | Â-poly |

```bash
# KeyGen 例（生产分片须显式开开关；默认与 incubating 一致可跑基线）
DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 MULTI_INST=16 bash run.sh -r cpu -v Ascend910B4
# Sign / Verify
DSA_SIGN_A_SHARD=1 MULTI_INST=16 bash run.sh -r cpu -v Ascend910B4
DSA_VERIFY_A_SHARD=1 MULTI_INST=16 bash run.sh -r cpu -v Ascend910B4
```

**NPU（910B3 · 交付主栏）**：by-route **[§7](../../../../../qa/pqc_operators_perf_by_route.md#7-ml-dsa--aiv-ntt-shard-stable)** · stamp `mldsa_shard_si_20261102T062402Z` · 18/18 PASS。本参数组 `T_pipe`@16（µs）：KeyGen **978** · Sign **2873** · Verify **1329**。**旧 incubating 表7已归档** → [daylog](../../../../../qa/2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)；勿与 1-launch ΣTD（`_910B3` §5/§6）混读。

更新：2026-11-02（`#交付#` 九树 + 910B3 §7 交叉链）
