# ML-DSA AIV 满核 lean ΣTD（stable · 2026-10-07）

- stamp: `mldsa_aiv_fullchip_20261007T115345Z`（+ Sign-44/65 N=40 lean 补采 `…_signfix_20261007T122648Z`）
- 脚本：`scripts/hidevlab/mldsa_aiv_fullchip_taskdur.sh`
- 口径：Σ Task Duration µs；ops/s = N/(ΣTD×1e-6)；η=T1/T40；禁 host wall
- Sign-44/65 N≥4 初测 golden FAIL（`PackSig` 标量 GM 写）→ 本地拼装 + `CopyWordsToGm` 修后 **N=1/4/40 PASS**（`SIGN_MI_FIX_DONE fail=0`）
- Cube 满核：尚无 MULTI_INST 脚手架，未测

| ps | op | N=1 µs | N=40 µs | η | ops/s | corr N=40 |
|----|----|-------:|--------:|--:|------:|-----------|
| 44 | keygen | 775.835 | 785.416 | 0.9878 | 50928 | PASS |
| 44 | sign | 3144.043 | 3159.943 | 0.9950 | 12658 | PASS（修后） |
| 44 | verify | 970.499 | 983.680 | 0.9866 | 40664 | PASS |
| 65 | keygen | 1331.406 | 1344.747 | 0.9901 | 29745 | PASS |
| 65 | sign | 2095.522 | 2112.842 | 0.9918 | 18932 | PASS（修后） |
| 65 | verify | 1578.491 | 1589.832 | 0.9929 | 25160 | PASS |
| 87 | keygen | 2134.062 | 2147.103 | 0.9939 | 18630 | PASS |
| 87 | sign | 3118.822 | 3136.623 | 0.9943 | 12753 | PASS |
| 87 | verify | 2413.048 | 2425.589 | 0.9948 | 16491 | PASS |
