# SLH-DSA BATCH_INST all-params NPU retest (hardened)

- chain: `slhdsa_batch_allparams_retest_20261015T005622Z`
- harden: lean `SLH_PARAM_TAG` + run.sh mkdir-before-kernel
- scope: shake+sha2 × 6 params × KG/Sign/Ver = **36**
- result: **108/108 PASS**, **0 FAIL**, 36/36 ops

| op | corr | lean |
|----|------|------|
| `sha2-128f-keygen` | PASS | PASS |
| `sha2-128f-sign` | PASS | PASS |
| `sha2-128f-verify` | PASS | PASS |
| `sha2-128s-keygen` | PASS | PASS |
| `sha2-128s-sign` | PASS | PASS |
| `sha2-128s-verify` | PASS | PASS |
| `sha2-192f-keygen` | PASS | PASS |
| `sha2-192f-sign` | PASS | PASS |
| `sha2-192f-verify` | PASS | PASS |
| `sha2-192s-keygen` | PASS | PASS |
| `sha2-192s-sign` | PASS | PASS |
| `sha2-192s-verify` | PASS | PASS |
| `sha2-256f-keygen` | PASS | PASS |
| `sha2-256f-sign` | PASS | PASS |
| `sha2-256f-verify` | PASS | PASS |
| `sha2-256s-keygen` | PASS | PASS |
| `sha2-256s-sign` | PASS | PASS |
| `sha2-256s-verify` | PASS | PASS |
| `shake-128f-keygen` | PASS | PASS |
| `shake-128f-sign` | PASS | PASS |
| `shake-128f-verify` | PASS | PASS |
| `shake-128s-keygen` | PASS | PASS |
| `shake-128s-sign` | PASS | PASS |
| `shake-128s-verify` | PASS | PASS |
| `shake-192f-keygen` | PASS | PASS |
| `shake-192f-sign` | PASS | PASS |
| `shake-192f-verify` | PASS | PASS |
| `shake-192s-keygen` | PASS | PASS |
| `shake-192s-sign` | PASS | PASS |
| `shake-192s-verify` | PASS | PASS |
| `shake-256f-keygen` | PASS | PASS |
| `shake-256f-sign` | PASS | PASS |
| `shake-256f-verify` | PASS | PASS |
| `shake-256s-keygen` | PASS | PASS |
| `shake-256s-sign` | PASS | PASS |
| `shake-256s-verify` | PASS | PASS |
