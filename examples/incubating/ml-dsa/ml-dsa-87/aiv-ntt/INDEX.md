# aiv-ntt — ML-DSA-87（纯 AIV · Gather NTT）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 204 **ML-DSA-87**（$(k,\ell)=(8,7)$）。  
路线：`route=aiv-ntt`（1-launch `AIV_ONLY`；`MULTI_INST` 多实例）。

自包含：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，依赖均在本 `exp-*` 目录。  
探针基线（只读，非编译依赖）：`ascendc-tests/probe-f204-aiv-ntt-{keygen,sign,verify}-device/`。

| 算子 | 目录 | customspec | CPU | MULTI_INST |
|------|------|------------|-----|------------|
| Alg.6 KeyGen_internal | [exp-fips204-mldsa-keygen-aiv-ntt-87](exp-fips204-mldsa-keygen-aiv-ntt-87/) | [tex](exp-fips204-mldsa-keygen-aiv-ntt-87/exp-fips204-mldsa-keygen-aiv-ntt-87-实现方案-customspec.tex) | PASS mi=1/2 | `MULTI_INST`×`RUN_ITERS` |
| Alg.7 Sign_internal | [exp-fips204-mldsa-sign-aiv-ntt-87](exp-fips204-mldsa-sign-aiv-ntt-87/) | [tex](exp-fips204-mldsa-sign-aiv-ntt-87/exp-fips204-mldsa-sign-aiv-ntt-87-实现方案-customspec.tex) | PASS mi=1 | `MULTI_INST`×`RUN_ITERS` |
| Alg.8 Verify_internal | [exp-fips204-mldsa-verify-aiv-ntt-87](exp-fips204-mldsa-verify-aiv-ntt-87/) | [tex](exp-fips204-mldsa-verify-aiv-ntt-87/exp-fips204-mldsa-verify-aiv-ntt-87-实现方案-customspec.tex) | PASS accept+reject；mi=2 | `MULTI_INST`×`RUN_ITERS` |

**N 核 / 吞吐**：`MULTI_INST=N RUN_ITERS=R bash run.sh`（1 launch × 每 AIV 串行 R 次；默认 N=1,R=1；满卡 N≤40，R 建议 1000）。**禁止**再改 AscendC 业务核。

更新：2026-10-01（KeyGen/Sign/Verify 均加 `RUN_ITERS`）
