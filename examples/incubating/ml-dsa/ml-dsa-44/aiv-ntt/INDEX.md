# ml-dsa-44 / aiv-ntt

| 用例 | 说明 | liboqs CPU |
|------|------|------------|
| [exp-fips204-mldsa-keygen-aiv-ntt-44](exp-fips204-mldsa-keygen-aiv-ntt-44/) | KeyGen · MULTI_INST × RUN_ITERS | RT 绿 |
| [exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard](exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard/) | KeyGen **ROW/POLY/PREP 分片** · SIM 最优 −61%/2.57× | ACVP 绿 |
| [exp-fips204-mldsa-sign-aiv-ntt-44](exp-fips204-mldsa-sign-aiv-ntt-44/) | Sign · MULTI_INST × RUN_ITERS | RT 绿 |
| [exp-fips204-mldsa-sign-aiv-ntt-44-a-shard](exp-fips204-mldsa-sign-aiv-ntt-44-a-shard/) | Sign **Â-poly 分片** · SIM **1.33×** | ACVP 绿 |
| [exp-fips204-mldsa-verify-aiv-ntt-44](exp-fips204-mldsa-verify-aiv-ntt-44/) | Verify · MULTI_INST × RUN_ITERS | RT 绿 |
| [exp-fips204-mldsa-verify-aiv-ntt-44-a-shard](exp-fips204-mldsa-verify-aiv-ntt-44-a-shard/) | Verify **Â-poly 分片** · SIM **1.29×** | ACVP 绿 |

**闭环**：[`incubating_mldsa_liboqs_roundtrip.sh`](../../../../../scripts/incubating_mldsa_liboqs_roundtrip.sh) · registry [`fips204-mldsa44-aiv-ntt-baseline-registry.md`](../../../../../docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md)  
**NPU RT**：PASS（2026-10-07 · N=1/40 lean · §5.2）；**加压**：不做。  
**行分片纪要**：[2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md](../../../../../qa/2026-10/2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md)

更新：2026-10-29
