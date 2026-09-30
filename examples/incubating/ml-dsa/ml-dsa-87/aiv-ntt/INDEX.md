# aiv-ntt — ML-DSA-87（纯 AIV · Gather NTT）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 204 **ML-DSA-87**（$(k,\ell)=(8,7)$）。  
路线：`route=aiv-ntt`（1-launch `AIV_ONLY`；`MULTI_INST` 多实例）。

自包含：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，依赖均在本 `exp-*` 目录。  
探针基线（只读，非编译依赖）：`ascendc-tests/probe-f204-aiv-ntt-{keygen,sign,verify}-device/`。

| 算子 | 目录 | customspec | CPU | MULTI_INST |
|------|------|------------|-----|------------|
| Alg.6 KeyGen_internal | [exp-fips204-mldsa-keygen-aiv-ntt-87](exp-fips204-mldsa-keygen-aiv-ntt-87/) | [tex](exp-fips204-mldsa-keygen-aiv-ntt-87/exp-fips204-mldsa-keygen-aiv-ntt-87-实现方案-customspec.tex) | PASS mi=1/2 | 仅 env |
| Alg.7 Sign_internal | [exp-fips204-mldsa-sign-aiv-ntt-87](exp-fips204-mldsa-sign-aiv-ntt-87/) | [tex](exp-fips204-mldsa-sign-aiv-ntt-87/exp-fips204-mldsa-sign-aiv-ntt-87-实现方案-customspec.tex) | PASS mi=1 | 仅 env |
| Alg.8 Verify_internal | [exp-fips204-mldsa-verify-aiv-ntt-87](exp-fips204-mldsa-verify-aiv-ntt-87/) | [tex](exp-fips204-mldsa-verify-aiv-ntt-87/exp-fips204-mldsa-verify-aiv-ntt-87-实现方案-customspec.tex) | PASS accept+reject；mi=2 | 仅 env |

**N 核**：`MULTI_INST=N bash run.sh -r …`（默认 1；满卡建议 ≤40）。**禁止**再改 AscendC 业务核。

**SIM 节奏（用户 2026-09-30）**：三算子 **各单次**、**串行**（禁并行）；齐后下午晋级 stable；NPU 与 stable 一并测。

| SIM | 状态 |
|-----|------|
| KeyGen | PASS tick 4413478 |
| Sign | PASS tick 6572031 |
| Verify | PASS tick 5171292（accept） |

**SIM 三算子已齐 → 可开 stable 晋级。**

更新：2026-09-30
