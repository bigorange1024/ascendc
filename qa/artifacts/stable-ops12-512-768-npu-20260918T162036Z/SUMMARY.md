# stable Ops12 512/768 NPU ×5 + Σ Task Duration
- stamp: stable_ops12_512_768_npu_20260918T162036Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- policy: **build once** then SKIP_BUILD; correctness RUN_ROUNDS≤10; **no roundtrip this driver**（先正确性+Task Duration）
- perf: 每算子 1× lean msprof；主指标 e2e_compute_us = Σ Task Duration
- git: 766ea37 cursor/kem-2launch-sticky-1534

- **512-kg-cube** Alg.13 cube: **PASS** rounds=5/5 hang=0 host_wall=65s ΣTaskDuration=210.440 us (span=210.440, kernels=1)
- **512-enc-cube** Alg.14 cube: **PASS** rounds=5/5 hang=0 host_wall=72s ΣTaskDuration=252.180 us (span=252.180, kernels=1)
- **512-dec-cube** Alg.15 cube: **PASS** rounds=5/5 hang=0 host_wall=31s ΣTaskDuration=258.760 us (span=258.760, kernels=1)
- **512-kk-cube** Alg.16 cube: **PASS** rounds=5/5 hang=0 host_wall=71s ΣTaskDuration=262.120 us (span=262.120, kernels=1)
- **512-ep-cube** Alg.17 cube: **PASS** rounds=5/5 hang=0 host_wall=75s ΣTaskDuration=278.180 us (span=278.180, kernels=1)
- **512-dp-cube** Alg.18 cube: **PASS** rounds=5/5 hang=0 host_wall=120s ΣTaskDuration=540.760 us (span=540.760, kernels=1)
- **512-kg-aiv** Alg.13 aiv: **PASS** rounds=5/5 hang=0 host_wall=36s ΣTaskDuration=246.100 us (span=246.100, kernels=1)
- **512-enc-aiv** Alg.14 aiv: **PASS** rounds=5/5 hang=0 host_wall=39s ΣTaskDuration=480.760 us (span=480.760, kernels=1)
- **512-dec-aiv** Alg.15 aiv: **PASS** rounds=5/5 hang=0 host_wall=34s ΣTaskDuration=194.120 us (span=194.120, kernels=1)
- **512-kk-aiv** Alg.16 aiv: **PASS** rounds=5/5 hang=0 host_wall=37s ΣTaskDuration=277.300 us (span=277.300, kernels=1)
- **512-ep-aiv** Alg.17 aiv: **PASS** rounds=5/5 hang=0 host_wall=40s ΣTaskDuration=501.960 us (span=501.960, kernels=1)
- **512-dp-aiv** Alg.18 aiv: **PASS** rounds=5/5 hang=0 host_wall=48s ΣTaskDuration=726.980 us (span=726.980, kernels=1)
- **768-kg-cube** Alg.13 cube: **PASS** rounds=5/5 hang=0 host_wall=57s ΣTaskDuration=358.980 us (span=358.980, kernels=1)
- **768-enc-cube** Alg.14 cube: **PASS** rounds=5/5 hang=0 host_wall=73s ΣTaskDuration=388.180 us (span=388.180, kernels=1)
- **768-dec-cube** Alg.15 cube: **PASS** rounds=5/5 hang=0 host_wall=29s ΣTaskDuration=352.960 us (span=352.960, kernels=1)
- **768-kk-cube** Alg.16 cube: **PASS** rounds=5/5 hang=0 host_wall=70s ΣTaskDuration=433.300 us (span=433.300, kernels=1)
- **768-ep-cube** Alg.17 cube: **PASS** rounds=5/5 hang=0 host_wall=74s ΣTaskDuration=417.480 us (span=417.480, kernels=1)
- **768-dp-cube** Alg.18 cube: **PASS** rounds=5/5 hang=0 host_wall=119s ΣTaskDuration=786.800 us (span=786.800, kernels=1)
- **768-kg-aiv** Alg.13 aiv: **PASS** rounds=5/5 hang=0 host_wall=36s ΣTaskDuration=471.100 us (span=471.100, kernels=1)
- **768-enc-aiv** Alg.14 aiv: **PASS** rounds=5/5 hang=0 host_wall=39s ΣTaskDuration=790.760 us (span=790.760, kernels=1)
- **768-dec-aiv** Alg.15 aiv: **PASS** rounds=5/5 hang=0 host_wall=34s ΣTaskDuration=251.840 us (span=251.840, kernels=1)
- **768-kk-aiv** Alg.16 aiv: **PASS** rounds=5/5 hang=0 host_wall=37s ΣTaskDuration=509.360 us (span=509.360, kernels=1)
- **768-ep-aiv** Alg.17 aiv: **PASS** rounds=5/5 hang=0 host_wall=41s ΣTaskDuration=824.280 us (span=824.280, kernels=1)
- **768-dp-aiv** Alg.18 aiv: **PASS** rounds=5/5 hang=0 host_wall=47s ΣTaskDuration=1108.120 us (span=1108.120, kernels=1)
## Totals
pass=24 fail=0 hang=0 rounds=5
