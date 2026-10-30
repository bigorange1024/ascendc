# aiv-ntt — ML-DSA-87（纯 AIV · Gather NTT）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 204 **ML-DSA-87**（$(k,\ell)=(8,7)$）。  
路线：`route=aiv-ntt`（1-launch `AIV_ONLY`；`MULTI_INST` 多实例）。

| 算子 | 目录 | CPU ACVP | liboqs CPU RT |
|------|------|----------|---------------|
| KeyGen_internal | [exp-fips204-mldsa-keygen-aiv-ntt-87](exp-fips204-mldsa-keygen-aiv-ntt-87/) | PASS | 绿（N=1×3 + MI=2） |
| KeyGen ROW/POLY/PREP | [exp-fips204-mldsa-keygen-aiv-ntt-87-row-shard](exp-fips204-mldsa-keygen-aiv-ntt-87-row-shard/) | SIM **4.24×** | ACVP 绿 |
| Sign_internal | [exp-fips204-mldsa-sign-aiv-ntt-87](exp-fips204-mldsa-sign-aiv-ntt-87/) | PASS | 绿 |
| Sign Â-shard | [exp-fips204-mldsa-sign-aiv-ntt-87-a-shard](exp-fips204-mldsa-sign-aiv-ntt-87-a-shard/) | SIM **1.43×** | ACVP 绿 |
| Verify_internal | [exp-fips204-mldsa-verify-aiv-ntt-87](exp-fips204-mldsa-verify-aiv-ntt-87/) | PASS accept+reject | 绿 |
| Verify Â-shard | [exp-fips204-mldsa-verify-aiv-ntt-87-a-shard](exp-fips204-mldsa-verify-aiv-ntt-87-a-shard/) | SIM **1.47×** | ACVP 绿 |

**闭环**：[`scripts/incubating_mldsa_liboqs_roundtrip.sh`](../../../../../scripts/incubating_mldsa_liboqs_roundtrip.sh)  
**registry**：[`fips204-mldsa87-aiv-ntt-baseline-registry.md`](../../../../../docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md)  
**门禁**：[`fips204-mldsa-incubating-liboqs-promotion-gate.md`](../../../../../docs/specs/fips204-mldsa-incubating-liboqs-promotion-gate.md)  
**NPU RT**：PASS（2026-10-07 · N=1/40 lean · §5.2）；**加压**：不做。stable 已有交付树。

更新：2026-10-29
