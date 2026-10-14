# SLH-DSA BATCH_INST all-params e2e（2026-10-14）

## Scope

`{shake,sha2} × {128s,128f,192s,192f,256s,256f} × {keygen,sign,verify}` = **36 operators**.

Not SHAKE-128f-only.

## Results

| Gate | Result | Stamp |
|------|--------|-------|
| CPU corr N×K∈{1×1,1×8} | **72/72 PASS** | `slhdsa_batch_allparams_cpu_20261014T085544Z` |
| NPU corr+lean | **108/108 PASS** (36/36) | `slhdsa_batch_allparams_20261014T090125Z` + retry `…T123810Z` |

- corr: 1×1, 1×8
- lean ΣTD: 1×1, 1×8; keygen/verify also 40×1
- metric: Σ Task Duration (µs); `ops/s=(N×K)/(ΣTD×1e-6)`; no host wall

## Artifacts

- `/opt/cursor/artifacts/slhdsa_batch_allparams_npu_COVERAGE.md`
- `/opt/cursor/artifacts/slhdsa_batch_allparams_npu_20261014T090125Z/`
- `/opt/cursor/artifacts/slhdsa_batch_allparams_npu_lean_matrix.tsv`
