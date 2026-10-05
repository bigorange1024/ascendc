# cube-ntt — ML-DSA-44（MIX · Cube NTT/INTT）

上级：[../INDEX.md](../INDEX.md)  
路线：`route=cube-ntt` · `KERNEL_TYPE_MIX_AIC_1_2` · 1 MIX≈1 用例  
CT：`docs/specs/closure-tables/T-MLDSA-CUBE-44-INCUBATING.yaml` · **44 三算子 CPU+SIM 齐**

| 算子 | 目录 | 状态 |
|------|------|------|
| KeyGen_internal | [exp-fips204-mldsa-keygen-cube-ntt-44](exp-fips204-mldsa-keygen-cube-ntt-44/) | CPU+SIM PASS · tick **1891996** |
| Sign_internal | [exp-fips204-mldsa-sign-cube-ntt-44](exp-fips204-mldsa-sign-cube-ntt-44/) | CPU+SIM PASS · tick **7472430** |
| Verify_internal | [exp-fips204-mldsa-verify-cube-ntt-44](exp-fips204-mldsa-verify-cube-ntt-44/) | CPU+SIM PASS · accept **2107661** / reject **2329200** |

验收：CPU+SIM ACVP；**无 NPU 门禁**；禁 stable。

更新：2026-10-05
