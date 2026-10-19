# SHAKE-192/256 cross-batch NPU lean
- stamp: slhdsa_crossbatch_192_256_20261019T074303Z
- HEAD: 79b781e4
- TREE=incubating · PAIRS=1:1 1:8 · msprof ΣTD

===== lean 192f keygen 2026-10-19T15:43:22+08:00 =====

### 192f keygen
# SLH-DSA-SHAKE-192f shake_192f_keygen · BATCH_INST lean Σ Task Duration
- stamp: lean_192f_keygen
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-keygen-aiv-192f SLH_MODE=keygen SLH_PARAM=192f
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_192f_shake_192f_keygen_N1_K1 | 1 | 1 | 1 | PASS | 26551.659 | 37.662 |
| slh_192f_shake_192f_keygen_N1_K8 | 1 | 8 | 8 | PASS | 198831.991 | 40.235 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T15:45:10+08:00
RESULT 192f_keygen PASS
===== lean 192f sign 2026-10-19T15:45:10+08:00 =====

### 192f sign
# SLH-DSA-SHAKE-192f shake_192f_sign · BATCH_INST lean Σ Task Duration
- stamp: lean_192f_sign
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-sign-aiv-192f SLH_MODE=sign SLH_PARAM=192f
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_192f_shake_192f_sign_N1_K1 | 1 | 1 | 1 | PASS | 689099.250 | 1.451 |
| slh_192f_shake_192f_sign_N1_K8 | 1 | 8 | 8 | PASS | 5289838.932 | 1.512 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T15:47:02+08:00
RESULT 192f_sign PASS
===== lean 192f verify 2026-10-19T15:47:02+08:00 =====

### 192f verify
# SLH-DSA-SHAKE-192f shake_192f_verify · BATCH_INST lean Σ Task Duration
- stamp: lean_192f_verify
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-verify-aiv-192f SLH_MODE=verify SLH_PARAM=192f
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_192f_shake_192f_verify_N1_K1 | 1 | 1 | 1 | PASS | 35682.174 | 28.025 |
| slh_192f_shake_192f_verify_N1_K8 | 1 | 8 | 8 | PASS | 289046.924 | 27.677 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T15:48:43+08:00
RESULT 192f_verify PASS
===== lean 256f keygen 2026-10-19T15:48:43+08:00 =====

### 256f keygen
# SLH-DSA-SHAKE-256f shake_256f_keygen · BATCH_INST lean Σ Task Duration
- stamp: lean_256f_keygen
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-keygen-aiv-256f SLH_MODE=keygen SLH_PARAM=256f
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_256f_shake_256f_keygen_N1_K1 | 1 | 1 | 1 | PASS | 74153.656 | 13.486 |
| slh_256f_shake_256f_keygen_N1_K8 | 1 | 8 | 8 | PASS | 527716.842 | 15.160 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T15:50:23+08:00
RESULT 256f_keygen PASS
===== lean 256f sign 2026-10-19T15:50:23+08:00 =====

### 256f sign
# SLH-DSA-SHAKE-256f shake_256f_sign · BATCH_INST lean Σ Task Duration
- stamp: lean_256f_sign
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-sign-aiv-256f SLH_MODE=sign SLH_PARAM=256f
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_256f_shake_256f_sign_N1_K1 | 1 | 1 | 1 | PASS | 1498068.767 | 0.668 |
| slh_256f_shake_256f_sign_N1_K8 | 1 | 8 | 8 | PASS | 11066077.178 | 0.723 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T15:52:28+08:00
RESULT 256f_sign PASS
===== lean 256f verify 2026-10-19T15:52:28+08:00 =====

### 256f verify
# SLH-DSA-SHAKE-256f shake_256f_verify · BATCH_INST lean Σ Task Duration
- stamp: lean_256f_verify
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-verify-aiv-256f SLH_MODE=verify SLH_PARAM=256f
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_256f_shake_256f_verify_N1_K1 | 1 | 1 | 1 | PASS | 38072.518 | 26.266 |
| slh_256f_shake_256f_verify_N1_K8 | 1 | 8 | 8 | PASS | 290987.467 | 27.493 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T15:54:11+08:00
RESULT 256f_verify PASS
===== lean 256s keygen 2026-10-19T15:54:11+08:00 =====

### 256s keygen
# SLH-DSA-SHAKE-256s shake_256s_keygen · BATCH_INST lean Σ Task Duration
- stamp: lean_256s_keygen
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-keygen-aiv-256s SLH_MODE=keygen SLH_PARAM=256s
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_256s_shake_256s_keygen_N1_K1 | 1 | 1 | 1 | PASS | 1186315.472 | 0.843 |
| slh_256s_shake_256s_keygen_N1_K8 | 1 | 8 | 8 | PASS | 8438405.893 | 0.948 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T15:56:08+08:00
RESULT 256s_keygen PASS
===== lean 256s sign 2026-10-19T15:56:08+08:00 =====

### 256s sign
# SLH-DSA-SHAKE-256s shake_256s_sign · BATCH_INST lean Σ Task Duration
- stamp: lean_256s_sign
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-sign-aiv-256s SLH_MODE=sign SLH_PARAM=256s
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_256s_shake_256s_sign_N1_K1 | 1 | 1 | 1 | PASS | 14108950.324 | 0.071 |
| slh_256s_shake_256s_sign_N1_K8 | 1 | 8 | 8 | PASS | 109010984.521 | 0.073 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T16:02:27+08:00
RESULT 256s_sign PASS
===== lean 256s verify 2026-10-19T16:02:27+08:00 =====

### 256s verify
# SLH-DSA-SHAKE-256s shake_256s_verify · BATCH_INST lean Σ Task Duration
- stamp: lean_256s_verify
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- case: exp-fips205-slhdsa-verify-aiv-256s SLH_MODE=verify SLH_PARAM=256s
- 口径：ΣTD µs；ops/s = (N×K)/(ΣTD×1e-6)；**禁 host wall**
- msprof=/home/developer/Ascend/cann-9.0.0/tools/profiler/bin/msprof

| tag | N | K | slots | status | ΣTD (µs) | ops/s |
|-----|---|---|------:|--------|---------:|------:|
| slh_256s_shake_256s_verify_N1_K1 | 1 | 1 | 1 | PASS | 18816.768 | 53.144 |
| slh_256s_shake_256s_verify_N1_K8 | 1 | 8 | 8 | PASS | 144867.789 | 55.223 |

## counts
- PASS=2 FAIL=0
- done 2026-10-19T16:04:41+08:00
RESULT 256s_verify PASS

## K8/K1 throughput ratios (N=1)
| param | op | K1 ops/s | K8 ops/s | ratio |
|-------|----|---------:|---------:|------:|
| shake-192f | keygen | 37.662 | 40.235 | **1.07×** |
| shake-192f | sign | 1.451 | 1.512 | **1.04×** |
| shake-192f | verify | 28.025 | 27.677 | **0.99×** |
| shake-256f | keygen | 13.486 | 15.160 | **1.12×** |
| shake-256f | sign | 0.668 | 0.723 | **1.08×** |
| shake-256f | verify | 26.266 | 27.493 | **1.05×** |
| shake-256s | keygen | 0.843 | 0.948 | **1.12×** |
| shake-256s | sign | 0.071 | 0.073 | **1.03×** |
| shake-256s | verify | 53.144 | 55.223 | **1.04×** |

## counts PASS=9 FAIL=0
- done 2026-10-19T16:04:41+08:00
