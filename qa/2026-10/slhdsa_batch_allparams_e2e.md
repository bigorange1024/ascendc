# SLH-DSA BATCH_INST all-params e2e（2026-10-14）

## Scope

`{shake,sha2} × {128s,128f,192s,192f,256s,256f} × {keygen,sign,verify}` = **36 operators**.

Not SHAKE-128f-only.

## Results

| Gate | Result | Stamp |
|------|--------|-------|
| CPU corr N×K∈{1×1,1×8} | **72/72 PASS** | `slhdsa_batch_allparams_cpu_20261014T085544Z` |
| NPU corr+lean（首跑） | **108/108 PASS** (36/36) | `slhdsa_batch_allparams_20261014T090125Z` + retry `…T123810Z` |
| NPU 加固复测 | **108/108 PASS · 0 FAIL** | `slhdsa_batch_allparams_retest_20261015T005622Z` |

- corr: 1×1, 1×8
- lean ΣTD: 1×1, 1×8; keygen/verify also 40×1
- metric: Σ Task Duration (µs); `op/s=(N×K)/(ΣTD×1e-6)`; no host wall
- retest harden: lean tags use real `SLH_PARAM`（无 `slh_128f_*` 串台）；run.sh kernel 前 `mkdir` input/output

## Perf tables

写入现行唯一性能表 [`../pqc_operators_perf_910B3.md`](../pqc_operators_perf_910B3.md)：

- **§7 表 B** · SHAKE E2E `BATCH_INST` K=1 vs K=8
- **§8 表 B** · SHA2 E2E `BATCH_INST` K=1 vs K=8

## Artifacts

- `qa/2026-10/artifacts-slhdsa-batch-inst-allparams-retest-results.tsv`
- `qa/2026-10/artifacts-slhdsa-batch-inst-allparams-retest-coverage.md`
- `/opt/cursor/artifacts/slhdsa_batch_allparams_retest_20261015T005622Z/`
- `/opt/cursor/artifacts/slhdsa_batch_allparams_npu_20261014T090125Z/`（首跑）
