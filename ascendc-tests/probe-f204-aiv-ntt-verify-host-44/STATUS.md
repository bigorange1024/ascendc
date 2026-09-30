# STATUS — probe-f204-aiv-ntt-verify-host-44

| 项 | 值 |
|----|-----|
| capability | `C-DSA44-VERIFY-INTERNAL`（Host 波） |
| host | **PASS**（ACVP tg8 ×15 · accept=3 reject=12 · `bash run.sh` · 2026-09-30） |
| 顶层 tests_ok | **true**（Host+Device 齐；见 `probe-f204-aiv-ntt-verify-device-44`） |
| note | Verify_internal only；无 Alg.3；挂靠 C-DSA44-ROUNDING（/88）；禁改 87/65 verify；探针级不升 incubating/stable |
| updated | 2026-09-30 |
