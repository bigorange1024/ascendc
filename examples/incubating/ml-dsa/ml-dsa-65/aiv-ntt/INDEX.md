# ml-dsa-65 / aiv-ntt

| 用例 | 说明 | liboqs CPU |
|------|------|------------|
| [exp-fips204-mldsa-keygen-aiv-ntt-65](exp-fips204-mldsa-keygen-aiv-ntt-65/) | KeyGen · MULTI_INST × RUN_ITERS | RT 绿 |
| [exp-fips204-mldsa-keygen-aiv-ntt-65-row-shard](exp-fips204-mldsa-keygen-aiv-ntt-65-row-shard/) | KeyGen **ROW/POLY/PREP 分片** · SIM poly+prep@16 **3.46×** | ACVP 绿 |
| [exp-fips204-mldsa-sign-aiv-ntt-65](exp-fips204-mldsa-sign-aiv-ntt-65/) | Sign · MULTI_INST × RUN_ITERS | RT 绿 |
| [exp-fips204-mldsa-sign-aiv-ntt-65-a-shard](exp-fips204-mldsa-sign-aiv-ntt-65-a-shard/) | Sign **Â-poly 分片** · SIM **1.28×** | ACVP 绿 |
| [exp-fips204-mldsa-verify-aiv-ntt-65](exp-fips204-mldsa-verify-aiv-ntt-65/) | Verify · MULTI_INST × RUN_ITERS | RT 绿 |
| [exp-fips204-mldsa-verify-aiv-ntt-65-a-shard](exp-fips204-mldsa-verify-aiv-ntt-65-a-shard/) | Verify **Â-poly 分片** · SIM **1.39×** | ACVP 绿 |

**闭环**：[`incubating_mldsa_liboqs_roundtrip.sh`](../../../../../scripts/incubating_mldsa_liboqs_roundtrip.sh) · registry [`fips204-mldsa65-aiv-ntt-baseline-registry.md`](../../../../../docs/specs/fips204-mldsa65-aiv-ntt-baseline-registry.md)  
**NPU RT**：PASS（2026-10-07 · N=1/40 lean · §5.2）；**加压**：不做。

更新：2026-10-29
